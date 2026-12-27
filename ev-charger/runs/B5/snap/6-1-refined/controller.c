/* 충전 제어기. 규칙 번호(R1~R8, D1~D2, J0~J5, C1~C8)와 절 번호는 requirements.md의 번호이다.
 * "예약"은 시각 예약(4.0절)이고, "재시작 예약"은 정지를 뗄 때 다시 시작하는 표시(2.1절)이다.
 * requests/5.md 구현 뒤의 신고 S1, S2는 requirements.md보다 우선한다.
 *   S1. 카드를 한 번 대고 두 시작을 같은 주기에 누르면 그 카드로 둘 다 인증한다(A 먼저, B는 30초 뒤).
 *   S2. 예약 시간에 충전하던 것을 카드로 멈추면 그 예약 시간에는 인증 없는 상태로 두고,
 *       예약 시간이 끝나면 인증을 되살려 다음 예약에 저절로 시작한다. */
#include "controller.h"

#include <stdbool.h>

#define CAR_NOT_READY 1
#define CAR_REQUEST   2
#define CAR_FULL      3

#define CHARGE_MIN_DA  60  /* 집 여유가 이보다 작으면 쉰다. 두 대가 나눠도 기준은 같다 (C2) */
#define TURNS_MIN_DA   120 /* 함께 재개할 때 여유가 이 이상이면 A부터 차례로 켠다 (J1) */
#define CABLE_MIN_DA   60
#define CABLE_MAX_DA   320
#define HOME_MAX_DA    1000  /* 집 사용량과 집 한도의 상한 */
#define LIMIT_MIN_DA   100   /* 이보다 작거나 HOME_MAX_DA보다 큰 집 한도는 믿지 않고 */
#define LIMIT_DEFAULT_DA 200 /* 이 값으로 본다 */
#define RAMP_DA        1     /* 한 주기에 올리는 전류. 1초에 1.0A (C7) */
#define OVER_MARGIN_DA 10  /* 이 값까지는 초과 사용이 아니다 */

/* 100ms 주기 수. 정확히 이 값까지는 유지하고, 넘으면 끝낸다. */
#define WAIT_MAX_CYCLES 600u
#define OVER_MAX_CYCLES 50u
#define LOAD_BAD_MAX_CYCLES 600u
/* 여유가 처음 확인된 주기로부터 이만큼 지나면 쉼에서 재개한다. */
#define RESUME_CYCLES 100u
/* 충전 중 집 여유가 모자라 쉰 것이 1시간 안에 세 번째이면, 쉬기 시작한 주기로부터
 * 5분이 지나야 재개한다. (4.3절) */
#define REST_WINDOW_CYCLES 36000u
#define LONG_REST_CYCLES   3000u
/* 함께 재개할 때 B가 차례를 기다리는 시간(J2), 첫 차의 전류를 낮춘 뒤 기다리는 시간(J3) */
#define TURN_CYCLES 100u
#define JOIN_CYCLES 10u
/* 다른 커넥터가 충전하는 동안 시작을 누른 때부터 양보하는 시간.
 * 같은 주기에 함께 시작했을 때의 B(D1), 다 찬 뒤 다시 시작한 커넥터(D2) */
#define YIELD_TOGETHER_CYCLES 300u
#define YIELD_REFILL_CYCLES   6000u
/* 전류를 낮춘 주기로부터 이만큼까지는 막 낮춘 직후로 보아 즉시 차단하지 않는다. */
#define LOWERED_CYCLES 51u
#define DAY_MIN 1440         /* 하루의 분. 시각은 0~DAY_MIN-1 */
#define CARD_NONE 0          /* 카드 없음. 인증 카드와 대기 카드에도 쓴다 */
#define CARD_MAX  50         /* 등록된 카드는 1~CARD_MAX */
#define CARD_HOLD_CYCLES 6000u /* 대기 카드를 기억하는 시간 */

typedef enum {
    ST_NONE,
    ST_PLUGGED,
    ST_SCHEDULED, /* 예약 대기. 인증되어 있고, 예약 시간 밖이라 시작 시각을 기다림 */
    ST_WAITING,   /* 차가 준비되기를 기다림. 예약이 꺼져 있으면 60초 제한 */
    ST_RESTING,   /* 집 여유를 기다림. 시간 제한 없음 */
    ST_TURN,      /* 순서 대기. 먼저 켜진 커넥터에 양보하며 차례를 기다림 */
    ST_JOINING,   /* 합류 대기. 다른 커넥터의 전류를 낮추고 켜지기를 기다림 */
    ST_CHARGING,
    ST_DONE
} state_t;

/* 이번 주기의 예약 판단 (4.0절) */
typedef enum {
    SCHED_OFF,
    SCHED_INSIDE,   /* 예약 시간 안. 예약이 켜져 있으면 이때만 충전할 수 있다 */
    SCHED_OUTSIDE,
    SCHED_EMPTY,    /* 시작 = 끝. 충전할 시간이 없는 설정 */
    SCHED_UNKNOWN   /* 시각이나 설정이 범위 밖 */
} sched_t;

/* 커넥터 하나의 입력 */
typedef struct {
    int32_t car;
    bool    start;
    bool    stop;
    int32_t cable_da;
    int32_t meas_da;
    sched_t sched;
} port_in_t;

/* 커넥터 하나의 기억. 지난 주기 수(age)는 기준 주기가 0이고, 없으면 UINT32_MAX이다. */
typedef struct {
    state_t  state;
    bool     prev_start;     /* 직전 주기에 시작 버튼이 눌려 있었음 */
    bool     restart;        /* 재시작 예약 */
    int32_t  prev_offer_da;  /* 직전 주기에 출력한 전류 */
    uint32_t wait_cycles;    /* 대기를 시작한 주기로부터 지난 주기 수 */
    uint32_t hold_cycles;    /* 순서 대기 또는 합류 대기가 된 주기로부터 지난 주기 수 */
    uint32_t yield_left;     /* 양보할 남은 주기 수(D1, D2). 쉬는 동안에도 줄어든다 */
    bool     was_full;       /* 다 찬 뒤 차를 뽑거나 다시 충전한 적이 없음 (D2) */
    bool     requested;      /* 이번 주기에 충전을 새로 요청함 (R6) */
    bool     fresh;          /* 그 요청이 시작 누름, 예약 시작, 예약 끔 시작에 의한 것임 (D1) */
    bool     charged;        /* 지금의 요청으로 충전한 적이 있음 (R5a) */
    bool     no_auto;        /* 자동 시작 멈춤. 이번 예약 시간에는 저절로 시작하지 않음 */
    bool     skip_next;      /* 건너뛰기. 다가올 예약 시간 한 번은 저절로 시작하지 않음 */
    int32_t  user;           /* 인증 카드. 없으면 CARD_NONE */
    int32_t  next_user;      /* 예약 시간이 끝나면 되살릴 인증 카드 (S2). 없으면 CARD_NONE */
    bool     locked;         /* 잠김. 잠겨 있으면 인증 카드가 반드시 있다 */
    bool     pulled;         /* 차 빠짐. 잠긴 채 차가 없어진 적이 있음 */
    bool     just_released;  /* 해제 직후. 먼저 대기하던 카드가 버튼 없이 쓰이는 것을 막음 */
    bool     card_reset;     /* 이번 주기에 카드가 자동 시작 멈춤을 지움 */
    uint32_t over_cycles;    /* 초과 사용이 끊김 없이 이어진 주기 수(처음 초과한 주기 포함) */
    uint32_t lowered_age;    /* 이번 충전 중 마지막으로 전류를 낮춘 주기로부터 지난 주기 수 */
    uint32_t rest_age[2];    /* 여유 부족 기록으로부터 지난 주기 수. [0] 마지막, [1] 그 앞 */
    bool     long_rest;      /* 지금의 쉼은 5분을 채워야 한다 */
} port_t;

/* 이번 주기에 두 커넥터가 함께 쓰는 값 */
typedef struct {
    int32_t room_da;     /* 집 여유 */
    bool    over_limit;  /* 집 한도 초과 측정 */
} home_t;

enum { A, B, PORTS };

static port_t   s_port[PORTS];
static int32_t  s_good_load_da;   /* 집 사용량의 마지막 정상값 */
static uint32_t s_bad_cycles;     /* 집 사용량 비정상이 이어진 주기 수(처음 주기 포함) */
static uint32_t s_room_cycles;    /* 여유 확인됨이 이어진 주기 수(처음 주기 포함) */
static int32_t  s_prev_card;      /* 직전 주기의 card_id */
static int32_t  s_held_card;      /* 대기 카드. 없으면 CARD_NONE */
static uint32_t s_held_age;       /* 대기 카드를 댄 주기로부터 지난 주기 수 */

static void forget_rests(port_t *p)
{
    p->rest_age[0] = UINT32_MAX;
    p->rest_age[1] = UINT32_MAX;
}

void ctrl_init(void)
{
    for (int i = 0; i < PORTS; i++) {
        s_port[i] = (port_t){
            .state = ST_NONE,
            .prev_start = true,  /* 전원이 들어올 때 이미 눌린 버튼은 누름이 아니다 */
            .lowered_age = UINT32_MAX
        };
        forget_rests(&s_port[i]);
    }
    s_good_load_da = 0;  /* 정상값을 한 번 받기 전에는 충전하지 않으므로 쓰이지 않는다 */
    s_bad_cycles = 0;
    s_room_cycles = 0;
    s_prev_card = CARD_NONE;  /* 전원이 들어올 때 대고 있던 카드는 첫 주기에 댄 것이다 */
    s_held_card = CARD_NONE;
    s_held_age = 0;
}

static bool is_clock(int32_t min)
{
    return min >= 0 && min < DAY_MIN;
}

static sched_t judge_sched(int32_t on, int32_t now, int32_t start, int32_t end)
{
    if (on == 0) {
        return SCHED_OFF;
    }
    if (!is_clock(now) || !is_clock(start) || !is_clock(end)) {
        return SCHED_UNKNOWN;
    }
    if (start == end) {
        return SCHED_EMPTY;
    }
    const bool inside = (start < end) ? (now >= start && now < end)
                                      : (now >= start || now < end);  /* 자정을 넘김 */
    return inside ? SCHED_INSIDE : SCHED_OUTSIDE;
}

/* 충전 요청이 살아 있는 상태인지 */
static bool is_active(state_t state)
{
    return state == ST_CHARGING || state == ST_WAITING || state == ST_RESTING
        || state == ST_TURN || state == ST_JOINING;
}

/* 오래 이어져도 0으로 돌아가지 않게 센다. */
static uint32_t count_up(uint32_t n)
{
    return (n < UINT32_MAX) ? n + 1u : n;
}

/* 집 전체의 값과, 상태와 관계없이 재는 시간들을 갱신한다. 상태를 정하기 전에 매 주기 한 번 부른다. */
static home_t update_home(const ctrl_in_t *in)
{
    const bool load_ok = in->home_load_da >= 0 && in->home_load_da <= HOME_MAX_DA;
    const bool limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= HOME_MAX_DA;
    const int32_t limit = limit_ok ? in->home_limit_da : LIMIT_DEFAULT_DA;
    home_t home;

    if (load_ok) {
        s_good_load_da = in->home_load_da;
        s_bad_cycles = 0;
    } else {
        s_bad_cycles = count_up(s_bad_cycles);
    }

    home.room_da = limit - s_good_load_da;
    home.over_limit = s_port[A].state == ST_CHARGING && s_port[B].state == ST_CHARGING
                   && (int64_t)in->meas_a_da + in->meas_b_da > home.room_da;
    s_room_cycles = (load_ok && home.room_da >= CHARGE_MIN_DA) ? count_up(s_room_cycles) : 0u;
    return home;
}

static bool is_cable_ok(int32_t cable_da)
{
    return cable_da >= CABLE_MIN_DA && cable_da <= CABLE_MAX_DA;
}

static bool is_start_edge(const port_t *p, const port_in_t *in)
{
    return in->start && !p->prev_start;
}

/* 인증 유효 */
static bool is_authorized(const port_t *p)
{
    return p->user != CARD_NONE && !p->pulled;
}

static bool is_registered(int32_t card)
{
    return card > CARD_NONE && card <= CARD_MAX;
}

static int32_t card_msg_of(int32_t card)
{
    if (card == CARD_NONE) {
        return 0;
    }
    return is_registered(card) ? 1 : 2;
}

static void reset_auto(port_t *p)
{
    p->no_auto = false;
    p->skip_next = false;
    p->card_reset = true;
}

/* 카드 해제. 직전 상태를 꽂힘으로 보게 하여 이번 주기에 충전이 끝난다. */
static void release_port(port_t *p, sched_t sched)
{
    if (sched == SCHED_INSIDE && is_active(p->state)) {
        p->next_user = p->user;  /* S2 */
    }
    reset_auto(p);
    p->user = CARD_NONE;
    p->locked = false;
    p->pulled = false;
    p->restart = false;
    p->just_released = true;
    p->state = ST_PLUGGED;
}

static void authorize(port_t *p, int32_t card)
{
    reset_auto(p);
    p->user = card;
    p->next_user = CARD_NONE;
    p->just_released = false;
}

/* S2. 예약 시간이 끝나면 멈춘 사람의 인증을 되살리고, 예약을 끄면 잊는다. */
static void restore_user(port_t *p, sched_t sched)
{
    if (sched == SCHED_OFF) {
        p->next_user = CARD_NONE;
    } else if (sched == SCHED_OUTSIDE && p->next_user != CARD_NONE) {
        authorize(p, p->next_user);
    }
}

/* 등록된 카드를 새로 댐 (4.0.1절 1번). 두 커넥터가 같은 카드이면 각각에 적용한다. */
static void tap_card(int32_t card, const port_in_t in[PORTS])
{
    bool in_use = false;

    for (int i = 0; i < PORTS; i++) {
        port_t *p = &s_port[i];
        if (p->user == card) {
            if (p->locked) {
                release_port(p, in[i].sched);
            } else {
                reset_auto(p);  /* 재확인 */
            }
            in_use = true;
        }
    }
    if (in_use) {
        return;
    }
    s_held_card = card;
    s_held_age = 0;
    for (int i = 0; i < PORTS; i++) {
        s_port[i].just_released = false;
    }
}

/* 대기 카드를 이 커넥터에 쓸 수 있는지. with_button이면 시작 누름으로(3번), 아니면 버튼 없이(4번) */
static bool can_take_card(const port_t *p, const port_in_t *in, bool with_button)
{
    if (p->user != CARD_NONE || in->stop || !is_cable_ok(in->cable_da)
        || (in->car != CAR_NOT_READY && in->car != CAR_REQUEST)) {
        return false;
    }
    if (with_button) {
        return is_start_edge(p, in) && in->sched != SCHED_EMPTY && in->sched != SCHED_UNKNOWN;
    }
    return in->sched == SCHED_INSIDE && !p->just_released;
}

/* 대기 카드를 쓸 수 있는 커넥터에 쓴다. 둘 다 쓸 수 있으면 버튼으로는 둘 다(S1), 버튼 없이는 A이다. */
static void use_held_card(const port_in_t in[PORTS], bool with_button)
{
    bool used = false;

    if (s_held_card == CARD_NONE) {
        return;
    }
    for (int i = 0; i < PORTS && (with_button || !used); i++) {
        if (can_take_card(&s_port[i], &in[i], with_button)) {
            authorize(&s_port[i], s_held_card);
            used = true;
        }
    }
    if (used) {
        s_held_card = CARD_NONE;
    }
}

/* 4.0.1절. 직전 상태를 바꿀 수 있으므로 상태를 보는 다른 계산보다 먼저 한다. */
static void handle_card(int32_t card, const port_in_t in[PORTS])
{
    for (int i = 0; i < PORTS; i++) {
        s_port[i].card_reset = false;
        restore_user(&s_port[i], in[i].sched);
    }
    s_held_age = count_up(s_held_age);
    if (card != s_prev_card && is_registered(card)) {
        tap_card(card, in);
    }
    s_prev_card = card;
    if (s_held_age > CARD_HOLD_CYCLES) {
        s_held_card = CARD_NONE;
    }
    use_held_card(in, true);
    use_held_card(in, false);
}

static void update_ages(port_t *p)
{
    p->rest_age[0] = count_up(p->rest_age[0]);
    p->rest_age[1] = count_up(p->rest_age[1]);
    p->lowered_age = count_up(p->lowered_age);
    p->hold_cycles = count_up(p->hold_cycles);
    if (p->yield_left > 0u) {
        p->yield_left--;
    }
}

static state_t begin_charging(port_t *p)
{
    p->over_cycles = 0;
    p->lowered_age = UINT32_MAX;
    return ST_CHARGING;
}

/* 횟수에 넣지 않는 보통 쉼 */
static state_t begin_resting(port_t *p)
{
    p->long_rest = false;
    return ST_RESTING;
}

/* 충전 중 집 여유가 모자라 쉼 (4.3절) */
static state_t begin_resting_no_room(port_t *p)
{
    p->long_rest = p->rest_age[1] <= REST_WINDOW_CYCLES;
    p->rest_age[1] = p->rest_age[0];
    p->rest_age[0] = 0;
    return ST_RESTING;
}

/* 시작 판단: 이번 주기에 여유가 확인되면 10초를 기다리지 않고 바로 충전한다. */
static state_t try_start(port_t *p)
{
    return (s_room_cycles > 0u) ? begin_charging(p) : begin_resting(p);
}

/* R5 */
static state_t continue_charging(port_t *p, const port_in_t *in, const home_t *home)
{
    if (in->car == CAR_NOT_READY) {
        return ST_PLUGGED;
    }
    const bool over = in->meas_da > p->prev_offer_da + OVER_MARGIN_DA;
    p->over_cycles = over ? count_up(p->over_cycles) : 0u;
    /* 처음 초과한 주기가 0초이므로 경과 주기 수는 over_cycles - 1 */
    if (p->over_cycles > OVER_MAX_CYCLES + 1u) {
        return ST_PLUGGED;
    }
    if (over && home->over_limit && p->lowered_age > LOWERED_CYCLES) {
        return ST_PLUGGED;  /* 즉시 차단 */
    }
    if (s_bad_cycles > LOAD_BAD_MAX_CYCLES + 1u) {
        return begin_resting(p);
    }
    if (home->room_da < CHARGE_MIN_DA) {
        return begin_resting_no_room(p);
    }
    return ST_CHARGING;
}

/* R5a */
static state_t continue_resting(port_t *p, const port_in_t *in, bool start_edge)
{
    if (start_edge && p->charged) {
        return ST_PLUGGED;  /* 요청 취소. 아직 충전한 적이 없으면 누름을 무시한다 */
    }
    const bool rested = !p->long_rest || p->rest_age[0] >= LONG_REST_CYCLES;
    if (in->car == CAR_REQUEST && s_room_cycles > RESUME_CYCLES && rested) {
        return begin_charging(p);
    }
    return ST_RESTING;
}

/* R7 */
static state_t continue_waiting(port_t *p, const port_in_t *in)
{
    p->wait_cycles = count_up(p->wait_cycles);
    if (in->sched == SCHED_OFF && p->wait_cycles > WAIT_MAX_CYCLES) {
        return ST_PLUGGED;
    }
    return (in->car == CAR_REQUEST) ? try_start(p) : ST_WAITING;
}

/* 4.1절. 규칙을 위에서부터 검사해 처음 해당하는 하나만 적용한다.
 * 다른 커넥터의 기억은 보지 않으므로 A와 B의 계산 순서는 결과와 관계없다. */
static state_t decide(port_t *p, const port_in_t *in, const home_t *home)
{
    const bool start_edge = is_start_edge(p, in);
    const bool restart = p->restart && in->start;
    /* 예약 끔 시작. 정지로 건너뛰기로 한 차는 예약을 꺼도 저절로 시작하지 않는다. */
    const bool sched_dropped = in->sched == SCHED_OFF && p->state == ST_SCHEDULED && !p->skip_next;
    state_t next;

    if (in->sched == SCHED_INSIDE && p->skip_next) {
        p->no_auto = true;  /* 건너뛸 예약 시간이 되었다 */
        p->skip_next = false;
    }
    const bool auto_start = (in->sched == SCHED_INSIDE && !p->no_auto) || sched_dropped;

    /* 정지가 눌린 동안(R3)에만 재시작 예약이 다음 주기로 이어진다.
     * R5, R5a, R5b, R7, R8에 이를 때는 재시작 예약이 있을 수 없으므로 먼저 지워도 된다. */
    p->restart = false;
    p->requested = false;
    p->fresh = false;

    if (in->car < CAR_NOT_READY || in->car > CAR_FULL) {  /* R1 */
        forget_rests(p);
        p->pulled = p->locked;
        p->just_released = false;
        p->next_user = CARD_NONE;
        return ST_NONE;
    }
    if (in->car == CAR_FULL) {  /* R2 */
        p->no_auto = true;
        return ST_DONE;
    }
    if (in->stop && (!p->locked || p->state == ST_SCHEDULED)) {  /* R3. 잠겨 있으면 정지는 듣지 않는다 */
        p->restart = restart || (is_active(p->state) && in->start && p->prev_start);
        p->no_auto = true;
        if (p->state == ST_SCHEDULED && in->sched != SCHED_INSIDE) {
            p->skip_next = true;
        }
        return (p->locked && in->sched == SCHED_OUTSIDE) ? ST_SCHEDULED : ST_PLUGGED;
    }
    if (!is_cable_ok(in->cable_da)) {  /* R4 */
        p->no_auto = p->no_auto || is_active(p->state);
        return ST_PLUGGED;
    }
    if (in->sched != SCHED_OFF && in->sched != SCHED_INSIDE) {  /* R4a */
        return (in->sched == SCHED_OUTSIDE && is_authorized(p)) ? ST_SCHEDULED : ST_PLUGGED;
    }
    if (p->state == ST_CHARGING || p->state == ST_RESTING) {
        next = (p->state == ST_CHARGING) ? continue_charging(p, in, home)
                                         : continue_resting(p, in, start_edge);
        /* 차가 요구를 거둠, 초과 사용, 취소: 시작을 새로 눌러야 한다 */
        p->no_auto = p->no_auto || next == ST_PLUGGED;
        return next;
    }
    if (p->state == ST_TURN || p->state == ST_JOINING) {  /* R5b */
        return (in->car == CAR_REQUEST) ? try_start(p) : begin_resting(p);
    }
    if (is_authorized(p)
        && (start_edge || restart || (auto_start && p->state != ST_WAITING))) {  /* R6 */
        p->requested = true;
        p->charged = false;
        p->fresh = start_edge || auto_start;
        p->yield_left = 0;
        if (in->car == CAR_REQUEST) {
            return try_start(p);
        }
        p->wait_cycles = 0;
        return ST_WAITING;
    }
    if (p->state == ST_WAITING) {
        return continue_waiting(p, in);
    }
    return ST_PLUGGED;  /* R8 */
}

/* 자동 시작 멈춤과 건너뛰기를 지울 조건. 같은 주기에 만들었어도 지우는 것이 우선한다.
 * 카드에 의한 건너뛰기 삭제는 handle_card에서 이미 끝났고, 그 뒤의 정지로 만든 것은 남긴다. */
static void release_auto(port_t *p, sched_t sched, state_t next)
{
    const bool window_open = sched == SCHED_INSIDE || sched == SCHED_UNKNOWN;
    if (!window_open || p->requested || p->card_reset || next == ST_NONE) {
        p->no_auto = false;
    }
    if (sched == SCHED_OFF || next == ST_NONE) {
        p->skip_next = false;
    }
}

/* C7의 계산값. share[i]는 커넥터 i가 몫 커넥터인지이며, 하나 이상이어야 한다. */
static int32_t split_room(const port_in_t in[PORTS], const bool share[PORTS], int32_t room_da)
{
    int32_t result = (share[A] && share[B]) ? room_da / 2 : room_da;

    for (int i = 0; i < PORTS; i++) {
        if (share[i] && in[i].cable_da < result) {
            result = in[i].cable_da;
        }
    }
    return result;
}

/* 양보하는 동안의 순서 대기. J1의 10초는 이미 재고 있을 때만 함께 채운다. */
static state_t yield_turn(port_t *p)
{
    if (p->state != ST_TURN) {
        p->hold_cycles = TURN_CYCLES;
    }
    return ST_TURN;
}

/* J2~J4. 다른 커넥터 kept가 충전을 이어 가는 중에 p가 새로 충전하려 할 때의 상태 */
static state_t join(port_t *p, const port_t *kept, const port_in_t in[PORTS], int32_t room_da)
{
    static const bool both[PORTS] = {true, true};

    if (p->yield_left > 0u) {  /* D1, D2 */
        return yield_turn(p);
    }
    if (p->state == ST_TURN && p->hold_cycles < TURN_CYCLES) {  /* J2 */
        return ST_TURN;
    }
    if (p->state == ST_JOINING) {  /* J3 */
        return (p->hold_cycles < JOIN_CYCLES) ? ST_JOINING : ST_CHARGING;
    }
    if (split_room(in, both, room_da) < kept->prev_offer_da) {  /* J4 */
        p->hold_cycles = 0;
        return ST_JOINING;
    }
    return ST_CHARGING;
}

/* D2. 다 찬 뒤 다시 요청한 커넥터는, 다른 커넥터가 충전을 이어 가고 있으면 누른 때부터 양보한다. */
static void yield_refill(const state_t next[PORTS])
{
    for (int i = 0; i < PORTS; i++) {
        const int other = PORTS - 1 - i;
        if (s_port[i].requested && s_port[i].was_full
            && next[other] == ST_CHARGING && s_port[other].state == ST_CHARGING) {
            s_port[i].yield_left = YIELD_REFILL_CYCLES;
        }
    }
}

/* 두 커넥터가 같은 주기에 새로 충전하려 할 때 (D1, J1, J5) */
static void start_together(state_t next[PORTS], int32_t room_da)
{
    if (s_port[A].fresh && s_port[B].fresh) {
        s_port[B].yield_left = YIELD_TOGETHER_CYCLES;
    }
    /* 양보하던 쪽은 함께 쉬었다가 재개할 때에도 남은 시간 동안 끼어들지 않는다. */
    if (s_port[A].yield_left > 0u) {
        next[A] = yield_turn(&s_port[A]);
        return;
    }
    if (s_port[B].yield_left > 0u) {
        next[B] = yield_turn(&s_port[B]);
    }
    if (s_port[A].state == ST_RESTING && s_port[B].state == ST_RESTING
        && room_da >= TURNS_MIN_DA) {  /* J1 */
        s_port[B].hold_cycles = 0;
        next[B] = ST_TURN;
    }
}

/* 4.2절. next는 4.1절의 결과이고, 켜는 시점을 늦춰야 하면 고친다. */
static void stagger(state_t next[PORTS], const port_in_t in[PORTS], int32_t room_da)
{
    yield_refill(next);

    if (next[A] != ST_CHARGING || next[B] != ST_CHARGING) {
        return;  /* J5 */
    }
    const bool a_kept = s_port[A].state == ST_CHARGING;
    const bool b_kept = s_port[B].state == ST_CHARGING;
    if (!a_kept && !b_kept) {
        start_together(next, room_da);
    } else if (!a_kept) {
        next[A] = join(&s_port[A], &s_port[B], in, room_da);
    } else if (!b_kept) {
        next[B] = join(&s_port[B], &s_port[A], in, room_da);
    }
}

/* C7의 공통 전류. 충전 중인 커넥터가 없으면 0 */
static int32_t common_offer(const state_t next[PORTS], const port_in_t in[PORTS], int32_t room_da)
{
    bool share[PORTS];

    for (int i = 0; i < PORTS; i++) {
        share[i] = next[i] == ST_CHARGING || next[i] == ST_JOINING;
    }
    if (!share[A] && !share[B]) {
        return 0;
    }
    int32_t offer = split_room(in, share, room_da);
    for (int i = 0; i < PORTS; i++) {
        const bool kept = next[i] == ST_CHARGING && s_port[i].state == ST_CHARGING;
        if (kept && offer > s_port[i].prev_offer_da + RAMP_DA) {
            offer = s_port[i].prev_offer_da + RAMP_DA;
        }
    }
    return offer;
}

/* 4.2.1절. 잠금은 카드로만 풀리고, 잠기지 않은 채 요청이 끝나면 인증을 지운다. */
static void settle_lock(port_t *p, sched_t sched, state_t next)
{
    if (next == ST_CHARGING) {
        p->locked = true;
    }
    const bool ended = sched == SCHED_OFF && !p->restart && (next == ST_PLUGGED || next == ST_DONE);
    if (!p->locked && (next == ST_NONE || ended)) {
        p->user = CARD_NONE;
    }
}

/* 정해진 상태와 전류를 다음 주기를 위해 기억한다. */
static void commit(port_t *p, state_t next, int32_t offer_da, bool start)
{
    if (p->state == ST_CHARGING && next == ST_CHARGING && offer_da < p->prev_offer_da) {
        p->lowered_age = 0;
    }
    if (next == ST_DONE) {
        p->was_full = true;
    } else if (next == ST_NONE || next == ST_CHARGING) {
        p->was_full = false;
    }
    if (next == ST_CHARGING) {
        p->charged = true;
    }
    if (!is_active(next) || next == ST_CHARGING) {
        p->yield_left = 0;  /* 요청이 끝났거나 이미 켜졌다 */
    }
    p->state = next;
    p->prev_offer_da = offer_da;
    p->prev_start = start;
}

/* 잠겨 있는 동안은 빼도 되는 줄 알게 하는 꽂힘(1)과 꺼짐(0)을 쓰지 않는다. */
static int32_t lamp_of(state_t state, bool locked)
{
    switch (state) {
    case ST_PLUGGED:
        return locked ? 4 : 1;
    case ST_CHARGING:
        return 2;
    case ST_DONE:
        return 3;
    case ST_SCHEDULED:
    case ST_WAITING:
    case ST_RESTING:
    case ST_TURN:
    case ST_JOINING:
        return 4;
    case ST_NONE:
    default:
        return locked ? 4 : 0;
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const port_in_t pin[PORTS] = {
        {in->car_a, in->start_btn_a == 1, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
         judge_sched(in->sched_on_a, in->clock_min, in->sched_start_a_min, in->sched_end_a_min)},
        {in->car_b, in->start_btn_b == 1, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
         judge_sched(in->sched_on_b, in->clock_min, in->sched_start_b_min, in->sched_end_b_min)}
    };
    state_t next[PORTS];

    handle_card(in->card_id, pin);
    const home_t home = update_home(in);

    for (int i = 0; i < PORTS; i++) {
        update_ages(&s_port[i]);
        next[i] = decide(&s_port[i], &pin[i], &home);
        release_auto(&s_port[i], pin[i].sched, next[i]);
    }
    stagger(next, pin, home.room_da);

    const int32_t offer = common_offer(next, pin, home.room_da);
    for (int i = 0; i < PORTS; i++) {
        settle_lock(&s_port[i], pin[i].sched, next[i]);
        commit(&s_port[i], next[i], (next[i] == ST_CHARGING) ? offer : 0, pin[i].start);
    }

    out->relay_a = (next[A] == ST_CHARGING) ? 1 : 0;
    out->offer_a_da = s_port[A].prev_offer_da;
    out->lamp_a = lamp_of(next[A], s_port[A].locked);
    out->lock_a = s_port[A].locked ? 1 : 0;
    out->user_a = s_port[A].user;
    out->relay_b = (next[B] == ST_CHARGING) ? 1 : 0;
    out->offer_b_da = s_port[B].prev_offer_da;
    out->lamp_b = lamp_of(next[B], s_port[B].locked);
    out->lock_b = s_port[B].locked ? 1 : 0;
    out->user_b = s_port[B].user;
    out->card_msg = card_msg_of(in->card_id);
}
