#include "controller.h"

/* 충전 제어기. 절 번호는 requirements.md의 절이다. 전류 단위는 0.1A, 1주기는 100ms.
 * bugs/3.md의 신고 1~3번은 requirements.md보다 우선한다 (아래에서 "신고 3-n").
 * 요청 4(예약)를 구현한 뒤 받은 신고 두 건도 우선한다 (아래에서 "신고 4-n"):
 *   4-1 예약 시각을 기다리는 차를 정지하면 다음 예약 시간 한 번을 건너뛴다.
 *   4-2 예약 시각을 기다리던 차의 예약을 끄면 시작 버튼 없이 바로 충전한다.
 * bugs/5.md의 신고도 우선한다 (아래에서 "신고 5-1"): 카드 두 장을 대고 두 시작 버튼을 같은 순간에
 *   누르면 둘 다 인증되어 A는 바로, B는 30초 뒤에 시작한다.
 * 요청 5: 등록된 카드로 인증한 차만 충전하고, 충전하면 잠그며, 잠긴 동안은 그 카드로만 멈추고 푼다. */

#define CONNECTORS         2   /* 0이 A, 1이 B */

#define CABLE_MIN_DA      60
#define CABLE_MAX_DA     320
#define ROOM_MIN_DA       60   /* 집 여유가 이보다 작으면 쉰다 (나누는 커넥터 수와 관계없음) */
#define OVER_MARGIN_DA    10   /* 정확히 이만큼 많은 것까지는 허용 */
#define OVER_MAX_CYCLES   50   /* 5초. 이를 넘는 주기에 끊는다 */
#define LOWERED_CYCLES    50   /* 5초. 전류를 낮춘 뒤 이때까지는 바로 끊지 않는다 */
#define MEAS_MAX_DA      400   /* 측정값의 합을 볼 때만 이 범위로 자른다 */
#define WAIT_CYCLES      600   /* 60초 */
#define JOIN_CYCLES       10   /* 1초. 하던 쪽을 낮추고 새 쪽을 붙이기까지 */
#define REST_STAGGER_CYCLES 100  /* 10초. 함께 쉬던 둘이 같이 붙을 차례가 되면 뒤쪽이 더 기다린다 (신고 3-1) */
#define START_STAGGER_CYCLES 300 /* 30초. 같은 순간에 시작을 누르면 B가 더 기다린다 (신고 3-2) */
#define CUT_IN_CYCLES   6000   /* 10분. 다 찼던 차가 충전 중인 다른 쪽에 끼어들기까지 (신고 3-3) */
#define ROOM_CYCLES      100   /* 10초. 쉬다가 다시 시작하려면 여유가 이만큼 이어져야 한다 */
#define REST_WINDOW_CYCLES 36000 /* 1시간. 이 안에 세 번째로 쉬면 길게 쉰다 */
#define LONG_REST_CYCLES  3000 /* 5분. 길게 쉴 때 쉬기 시작한 때부터 지나야 하는 시간 */
#define RAMP_DA            1   /* 한 주기에 올리는 폭 (1초에 1.0A) */

#define MINUTE_MAX      1439   /* 시각 값의 범위는 0~1439 */

#define LIMIT_MIN_DA     100
#define LIMIT_MAX_DA    1000
#define LIMIT_DEFAULT_DA 200   /* 한도 값이 범위 밖일 때 */
#define LOAD_MAX_DA     1000
#define LOAD_HOLD_CYCLES 600   /* 60초. 사용량이 비정상일 때 마지막 정상값을 쓰는 기간 */

#define CARD_MAX          50   /* 등록된 카드는 1~50 */
#define CARD_HOLD_CYCLES 6000  /* 10분. 댄 주기를 0번째로 세어 이 주기부터 쓸 수 없다 */
#define MSG_MIN_CYCLES    30   /* 3초. 카드를 바로 떼어도 안내를 내는 시간 */

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_WAIT = 4 };
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };

/* 4절의 상태. ST_WAITING까지는 값이 표시등 값과 같다. */
typedef enum {
    ST_EMPTY = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,  /* 차 기다림: 차의 준비를 기다린다 (60초까지) */
    ST_SCHED_WAIT,   /* 예약 기다림: 예약이 켜져 있고 예약 시간 밖이다 */
    ST_RESTING,      /* 여유 기다림: 집 여유가 생기기를 기다린다 (제한 없음) */
    ST_JOINING,      /* 붙이기 기다림: 순서를 기다리고, 마지막 1초는 다른 쪽을 낮춘 채 기다린다 */
    ST_READY         /* 붙을 차례: 5절 1단계의 중간 결과. 2단계 뒤에는 남지 않는다 */
} state_t;

/* 예약 시간 판정 (3절) */
typedef enum {
    WINDOW_OUT = 0,
    WINDOW_IN,
    WINDOW_UNKNOWN   /* 시각이나 예약 값이 비정상. 충전하지 않지만 예약 대기는 지우지 않는다 */
} window_t;

/* 커넥터 하나의 입력. 아래쪽은 0단계(3절)에서 정한다. */
typedef struct {
    int32_t car;
    int32_t start_btn;
    int32_t stop_btn;        /* 버튼 그대로. 충전에는 stop을 쓴다 */
    int32_t cable_da;
    int32_t meas_da;
    int32_t sched_on;
    window_t window;
    int stop;                /* 정지 유효: 잠겨 있지 않을 때 눌린 정지 버튼 */
    int start_request;       /* 시작 버튼에 의한 것만. 재확인되지 않은 것은 뺀다 */
    int card_end;            /* 카드 종료: 이번 주기에 인증 카드를 다시 대어 충전이나 기다림을 끝낸다 */
    int authorized;          /* 이번 주기에 새로 인증되었다 */
} conn_in_t;

/* 커넥터 하나의 기억 */
typedef struct {
    state_t state;
    int32_t prev_start_valid;
    int32_t offer_da;        /* 직전 주기의 출력. 0이면 릴레이가 떨어져 있었다 */
    int32_t over_cycles;
    int32_t wait_cycles;
    int32_t join_left;       /* 붙이기 기다림에서 붙기까지 남은 주기 수 */
    int32_t stagger_left;    /* 다른 쪽보다 늦게 붙어야 하는 남은 주기 수 (신고 3-1, 3-2) */
    int32_t cut_in_left;     /* 충전 중인 다른 쪽에 끼어들기까지 남은 주기 수 (신고 3-3) */
    int32_t was_full;        /* 다 찬 적이 있는 차가 그대로 꽂혀 있으면 1. 다시 충전하면 0 */
    int32_t join_from_rest;  /* 붙이기 기다림에 여유 기다림에서 왔으면 1 (쉼이 이어지는 중) */
    int32_t room_cycles;     /* 쉬는 동안 여유가 이어진 주기 수 */
    /* 가장 최근과 그 앞에 쉬기 시작한 뒤로 지난 주기 수. WINDOW + 1에서 멈춘다 (= 1시간 안에 없음). */
    int32_t rest_age;
    int32_t older_rest_age;
    int32_t long_rest;       /* 이번에 쉬는 것이 1시간 안에 세 번째 이상이면 1 */
    int32_t auto_pending;    /* 예약 대기 (3절): 이번 예약 시간에 저절로 시작할 일이 남아 있으면 1 */
    int32_t skip_next;       /* 기다리던 차를 정지했으면 1: 다음 예약 시간에는 저절로 시작하지 않는다 (신고 4-1) */
    int32_t prev_stop;       /* 직전 주기에 정지 버튼이 눌려 있었으면 1 (잠김과 관계없음) */
    window_t last_window;    /* 앞선 판정: 판정 불가를 뺀 가장 최근 것 */
    int32_t charged;         /* 이번 충전 요청으로 충전한 적이 있으면 1 (쉬는 중의 취소는 이때만) */
    int32_t user;            /* 인증 카드. 0이면 없음 */
    int32_t lock;
    int32_t recheck;         /* 재확인 필요: 시작 버튼으로 시작하려면 10분 안에 인증 카드를 댔어야 한다 */
    int32_t recheck_left;    /* 재확인 시간: 이번 주기를 포함해 쓸 수 있는 남은 주기 수. 0이면 없음 */
    int32_t owner_stopped;   /* 주인이 멈춤: 카드 종료로 끝냈다 */
} conn_t;

static conn_t conns[CONNECTORS];
static int32_t last_load_da;    /* 마지막 정상 사용량 */
static int32_t bad_load_cycles; /* HOLD를 넘으면 쓸 수 있는 사용량이 없다 */
static int32_t lowered_age;     /* 충전을 이어 가며 전류를 낮춘 뒤로 지난 주기 수. CYCLES + 1에서 멈춘다 */
static int32_t prev_card;       /* 직전 주기의 card_id */
static int32_t pending_card;    /* 대기 카드 (3절). 0이면 없음 */
static int32_t pending_left;    /* 대기 카드를 쓸 수 있는 남은 주기 수 (이번 주기 포함) */
static int32_t earlier_card;    /* 대기 카드 바로 앞에 댄 다른 카드. 두 시작 버튼을 함께 누를 때만 쓴다 (신고 5-1) */
static int32_t earlier_left;    /* 그 카드를 쓸 수 있는 남은 주기 수 (이번 주기 포함) */
static int32_t card_msg;
static int32_t msg_cycles;      /* 안내를 낸 주기 수. MSG_MIN_CYCLES에서 멈춘다 */

void ctrl_init(void)
{
    static const conn_t initial = {
        .state = ST_EMPTY,
        .prev_start_valid = 1,  /* 켜질 때 이미 눌린 버튼은 시작 요청이 아니다 */
        .rest_age = REST_WINDOW_CYCLES + 1,
        .older_rest_age = REST_WINDOW_CYCLES + 1,
        .auto_pending = 0,
        .skip_next = 0,
        .prev_stop = 1,         /* 켜질 때 이미 눌린 버튼은 새로 누른 것이 아니다 */
        .last_window = WINDOW_IN, /* 예약 시간 중에 켜지면 꽂혀 있던 차를 저절로 충전하지 않는다 */
        .user = 0,                /* 정전되면 인증과 잠금은 없어진다 */
        .lock = 0
    };

    for (int i = 0; i < CONNECTORS; i++) {
        conns[i] = initial;
    }
    last_load_da = 0;
    bad_load_cycles = LOAD_HOLD_CYCLES + 1;
    lowered_age = LOWERED_CYCLES + 1;
    prev_card = 0;
    pending_card = 0;
    pending_left = 0;
    earlier_card = 0;
    earlier_left = 0;
    card_msg = MSG_NONE;
    msg_cycles = MSG_MIN_CYCLES;
}

static int32_t min_da(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

static int32_t max_i32(int32_t a, int32_t b)
{
    return (a > b) ? a : b;
}

/* 집 여유 (3절). 매 주기 한 번 부른다. 음수일 수 있다. */
static int32_t update_room_da(const ctrl_in_t *in)
{
    int32_t limit_da = in->home_limit_da;

    if (limit_da < LIMIT_MIN_DA || limit_da > LIMIT_MAX_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        last_load_da = in->home_load_da;
        bad_load_cycles = 0;
    } else if (bad_load_cycles <= LOAD_HOLD_CYCLES) {
        bad_load_cycles++;
    }
    return (bad_load_cycles <= LOAD_HOLD_CYCLES) ? limit_da - last_load_da : 0;
}

static int is_minute(int32_t value)
{
    return value >= 0 && value <= MINUTE_MAX;
}

/* 예약 시간 판정 (3절). 시작은 포함하고 끝은 포함하지 않는다. */
static window_t judge_window(int32_t now, int32_t start, int32_t end)
{
    int inside;

    if (!is_minute(now) || !is_minute(start) || !is_minute(end)) {
        return WINDOW_UNKNOWN;
    }
    if (start <= end) {
        inside = (now >= start && now < end); /* 시작과 끝이 같으면 늘 밖이다 */
    } else {
        inside = (now >= start || now < end); /* 다음 날 끝난다 */
    }
    return inside ? WINDOW_IN : WINDOW_OUT;
}

static int is_absent(const conn_in_t *ci)
{
    return ci->car < CAR_NOT_READY || ci->car > CAR_FULL;
}

static int is_cable_bad(const conn_in_t *ci)
{
    return ci->cable_da < CABLE_MIN_DA || ci->cable_da > CABLE_MAX_DA;
}

/* 여유 기다림이거나, 거기서 붙이기 기다림으로 와 쉼이 이어지는 중 */
static int is_in_rest(const conn_t *c)
{
    return c->state == ST_RESTING || (c->state == ST_JOINING && c->join_from_rest);
}

/* ---- 0단계: 카드, 인증, 잠금 (3절) ---- */

static void clear_recheck(conn_t *c)
{
    c->recheck = 0;
    c->recheck_left = 0;
    c->owner_stopped = 0;
}

/* 0단계 1, 2번: 시간이 지난 것과 차가 빠진 커넥터의 인증을 없앤다. */
static void expire_cards(const conn_in_t ci[CONNECTORS])
{
    if (pending_left > 0) {
        pending_left--;
    }
    if (pending_left == 0) {
        pending_card = 0;
    }
    if (earlier_left > 0) {
        earlier_left--;
    }
    if (earlier_left == 0) {
        earlier_card = 0;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];

        if (c->recheck_left > 0) {
            c->recheck_left--;
        }
        if (is_absent(&ci[i])) {
            c->user = 0;
            c->lock = 0;
            clear_recheck(c);
        }
    }
}

/* 인증 카드를 다시 댐. 인증은 지우지 않는다. */
static void retap(conn_t *c, conn_in_t *ci)
{
    const int active = c->state == ST_CHARGING || c->state == ST_WAITING ||
                       c->state == ST_RESTING || c->state == ST_JOINING;
    /* 시계 이상으로 잠깐 끊겼으나 값이 돌아오면 이어 갈 충전 */
    const int suspended = c->state == ST_SCHED_WAIT && c->lock && c->auto_pending;

    if (active || suspended) {
        ci->card_end = 1;
        c->lock = 0;
        c->recheck = 1;
        c->recheck_left = 0; /* 이 카드 댐으로는 다시 시작할 수 없다 */
        c->owner_stopped = 1;
    } else if (c->lock) {
        c->lock = 0;
        c->recheck = 1;
        c->recheck_left = CARD_HOLD_CYCLES;
        c->owner_stopped = 0;
    } else if (c->recheck) {
        c->recheck_left = CARD_HOLD_CYCLES;
    }
}

/* 0단계 3번: 새로 댄 카드 한 장을 처리하고 안내를 돌려준다. */
static int32_t take_card(int32_t card, conn_in_t ci[CONNECTORS])
{
    if (card < 1 || card > CARD_MAX) {
        return MSG_REJECTED;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        if (conns[i].user == card) {
            retap(&conns[i], &ci[i]);
            return MSG_ACCEPTED;
        }
    }
    if (conns[0].user != 0 && conns[1].user != 0) {
        return MSG_REJECTED;
    }
    if (pending_card != card) {
        earlier_card = pending_card;
        earlier_left = pending_left;
    }
    pending_card = card;
    pending_left = CARD_HOLD_CYCLES;
    return MSG_ACCEPTED;
}

static void update_card_reader(int32_t card, conn_in_t ci[CONNECTORS])
{
    if (card != 0 && card != prev_card) {
        card_msg = take_card(card, ci);
        msg_cycles = 0;
    } else if (card == 0 && msg_cycles >= MSG_MIN_CYCLES) {
        card_msg = MSG_NONE; /* 대고 있는 동안은 계속 낸다 */
    }
    if (msg_cycles < MSG_MIN_CYCLES) {
        msg_cycles++;
    }
    prev_card = card;
}

/* 정지 유효와 시작 요청 (3절). 상태와 관계없이 매 주기 갱신한다. */
static void read_buttons(conn_t *c, conn_in_t *ci)
{
    ci->stop = (ci->stop_btn != 0 && !c->lock);
    const int32_t start_valid = (ci->start_btn == 1 && !ci->stop);
    ci->start_request = (start_valid && !c->prev_start_valid);
    c->prev_start_valid = start_valid;
}

static int is_startable(const conn_in_t *ci)
{
    return (ci->car == CAR_NOT_READY || ci->car == CAR_REQUEST) && !is_cable_bad(ci);
}

/* 이번 주기의 시작 버튼으로 대기 카드를 받을 수 있다 */
static int is_claiming(const conn_t *c, const conn_in_t *ci)
{
    return ci->start_request && c->user == 0 && is_startable(ci);
}

/* 0단계 4번: 대기 카드를 받을 커넥터. 없으면 -1 */
static int pick_card_owner(const conn_in_t ci[CONNECTORS])
{
    int target = -1;
    int targets = 0;

    for (int i = 0; i < CONNECTORS; i++) {
        if (is_claiming(&conns[i], &ci[i])) {
            return i;
        }
    }
    for (int i = 0; i < CONNECTORS; i++) {
        if (conns[i].user == 0 && is_startable(&ci[i]) &&
            ci[i].sched_on != 0 && ci[i].window == WINDOW_IN) {
            target = i;
            targets++;
        }
    }
    /* 예약 차가 둘 다 카드를 기다리면 누구 카드인지 알 수 없다. 시작 버튼으로 고르게 둔다. */
    return (targets == 1 && !ci[target].stop) ? target : -1;
}

static void authorize(conn_in_t ci[CONNECTORS])
{
    /* 신고 5-1: 같은 순간에 둘 다 누르면 먼저 댄 카드는 A, 나중에 댄 카드는 B의 것이다. */
    if (pending_card != 0 && earlier_card != 0 &&
        is_claiming(&conns[0], &ci[0]) && is_claiming(&conns[1], &ci[1])) {
        conns[0].user = earlier_card;
        ci[0].authorized = 1;
        earlier_card = 0;
        earlier_left = 0;
    }

    const int owner = (pending_card != 0) ? pick_card_owner(ci) : -1;

    if (owner >= 0) {
        conns[owner].user = pending_card;
        ci[owner].authorized = 1;
        pending_card = 0;
        pending_left = 0;
        earlier_card = 0; /* 한쪽만 눌렀으면 나중 카드만 쓰고 앞의 카드는 버린다 */
        earlier_left = 0;
    }
}

/* 0단계 5번: 카드로 끝냈거나 잠금을 푼 뒤의 시작 버튼은 최근에 카드를 댔을 때만 듣는다. */
static void check_recheck(conn_t *c, conn_in_t *ci)
{
    if (c->recheck && ci->start_request) {
        if (c->recheck_left > 0 && is_startable(ci)) {
            clear_recheck(c);
        } else {
            ci->start_request = 0;
        }
    }
}

/* 예약 대기를 1단계 전에 갱신한다 (3절). 예약이 꺼져 있어도 매 주기 부른다. */
static void update_auto_pending(conn_t *c, const conn_in_t *ci)
{
    const int entering = (ci->window == WINDOW_IN && c->last_window == WINDOW_OUT);
    const int before_window = (ci->window == WINDOW_OUT ||
                               (ci->window == WINDOW_UNKNOWN && c->last_window == WINDOW_OUT));

    /* 신고 4-1. 예약 시간 중의 정지를 끝 시각 뒤까지 누르고 있던 것은 세지 않는다. */
    if (c->user == 0) {
        c->skip_next = 0; /* 새로 꽂은 차는 앞선 정지와 관계없다 */
    } else if (before_window && c->state == ST_SCHED_WAIT && ci->stop && !c->prev_stop) {
        c->skip_next = 1;
    }
    c->prev_stop = (ci->stop_btn != 0);

    if (ci->window == WINDOW_OUT) {
        c->auto_pending = 0;
    } else if (is_absent(ci)) {
        c->auto_pending = 1; /* 다음에 꽂는 차는 새로 꽂은 차이다 */
    } else if (ci->stop || ci->card_end) {
        c->auto_pending = 0;
    } else if (entering) {
        c->auto_pending = !c->skip_next;
    }
    if (ci->authorized && ci->window != WINDOW_OUT) {
        c->auto_pending = 1; /* 예약 시간 안에 카드를 대면 버튼 없이 시작한다 */
    }
    if (entering) {
        c->skip_next = 0; /* 한 번만 건너뛴다 */
    }
    if (ci->window != WINDOW_UNKNOWN) {
        c->last_window = ci->window;
    }
}

/* 예약 시작 (3절). 시작 버튼을 새로 누른 것과 같이 다룬다. update_auto_pending 뒤에 부른다. */
static int is_auto_start(const conn_t *c, const conn_in_t *ci)
{
    if (c->user == 0) {
        return 0;
    }
    if (ci->sched_on == 0) {
        /* 신고 4-2: 기다리던 중에 예약을 껐다. 사람이 정지해 두었거나 주인이 멈춘 차는 시작하지 않는다. */
        return c->state == ST_SCHED_WAIT && !c->owner_stopped &&
               ((c->last_window == WINDOW_OUT) ? !c->skip_next : c->auto_pending);
    }
    return c->auto_pending &&
           (c->state == ST_EMPTY || c->state == ST_PLUGGED || c->state == ST_DONE ||
            c->state == ST_SCHED_WAIT);
}

/* 쉬는 동안 새로 누른 시작 버튼은 요청을 취소한다. 이번 요청으로 아직 충전한 적이 없으면 버린다. */
static int is_cancelled(const conn_t *c, const conn_in_t *ci)
{
    return is_in_rest(c) && c->charged && ci->start_request;
}

/* 1단계 결과에 따라 예약 대기를 고친다 (3절). c->state는 아직 직전 주기의 것이다.
 * 충전 중이 되면 0으로 하는 것은 2단계 뒤에 한다. */
static void settle_auto_pending(conn_t *c, const conn_in_t *ci, state_t staged, int tripped)
{
    const int cancelled = is_cancelled(c, ci);

    if (staged == ST_SCHED_WAIT) {
        const int was_active = (c->state == ST_CHARGING || c->state == ST_WAITING ||
                                c->state == ST_RESTING || c->state == ST_JOINING);
        if (ci->window == WINDOW_UNKNOWN && was_active) {
            /* 값이 돌아오면 이어 간다. 단, 그러지 않았어도 끝났을 것은 되살리지 않는다. */
            const int ended_too = ci->stop || ci->card_end || is_cable_bad(ci) || cancelled ||
                                  (c->state == ST_CHARGING && (ci->car != CAR_REQUEST || tripped));
            c->auto_pending = !ended_too;
        }
    } else if (staged == ST_PLUGGED && cancelled && !is_cable_bad(ci)) {
        c->auto_pending = 0;
    }
}

/* 둘이 나눌 때의 몫 (4절) */
static int32_t half_share_da(const conn_in_t ci[CONNECTORS], int32_t room_da)
{
    return min_da(min_da(ci[0].cable_da, ci[1].cable_da), room_da / 2);
}

/* 5절 1단계의 1~4번 줄(2a, 2b 포함): 상태와 관계없이 끝나는 경우. 해당하면 1을 돌려주고 *next를 정한다. */
static int ends_anyway(const conn_t *c, const conn_in_t *ci, state_t *next)
{
    if (is_absent(ci)) {
        *next = ST_EMPTY;
    } else if (ci->car == CAR_FULL) {
        *next = ST_DONE;
    } else if (c->user != 0 && ci->sched_on != 0 && ci->window != WINDOW_IN) {
        *next = ST_SCHED_WAIT;
    } else if (c->user == 0 || ci->stop || ci->card_end || is_cable_bad(ci)) {
        *next = ST_PLUGGED;
    } else {
        return 0;
    }
    return 1;
}

/* 6절: 이번 측정값은 직전 주기 출력의 결과이다. */
static int is_over(const conn_t *c, const conn_in_t *ci)
{
    return c->offer_da > 0 && ci->meas_da > c->offer_da + OVER_MARGIN_DA;
}

/* 6절 "바로 끊기"의 조건 중 두 커넥터에 공통인 것 (초과 여부만 커넥터마다 본다) */
static int instant_trip_armed(const conn_in_t ci[CONNECTORS], int32_t room_da)
{
    int32_t meas_sum_da = 0;

    for (int i = 0; i < CONNECTORS; i++) {
        state_t ignored;
        if (conns[i].state != ST_CHARGING || ci[i].car != CAR_REQUEST ||
            ends_anyway(&conns[i], &ci[i], &ignored)) {
            return 0;
        }
        if (ci[i].meas_da > 0) {
            meas_sum_da += min_da(ci[i].meas_da, MEAS_MAX_DA);
        }
    }
    if (lowered_age <= LOWERED_CYCLES || half_share_da(ci, room_da) < conns[0].offer_da) {
        return 0; /* 막 낮추었거나 이번 주기에 낮춘다. 충전 중인 둘의 offer_da는 같다. */
    }
    return meas_sum_da > room_da;
}

static state_t begin_rest(conn_t *c)
{
    c->stagger_left = 0; /* 다시 붙을 때의 순서는 그때 새로 정한다 */
    c->room_cycles = 0;
    c->long_rest = (c->older_rest_age <= REST_WINDOW_CYCLES);
    c->older_rest_age = c->rest_age;
    c->rest_age = 0;
    return ST_RESTING;
}

/* 5절 1단계. 위에서부터 처음 맞는 줄만 적용한다. ST_CHARGING은 "충전 중 유지"를 뜻한다.
 * auto_start는 예약에 의한 시작이다. */
static state_t next_state(conn_t *c, const conn_in_t *ci, int auto_start, int other_charging,
                          int has_room, int tripped)
{
    const int requesting = (ci->car == CAR_REQUEST);
    state_t next;

    if (ends_anyway(c, ci, &next)) {
        return next;
    }

    /* 여기부터 car는 1 또는 2 */
    if (c->state == ST_CHARGING) {
        if (!requesting || tripped) {
            return ST_PLUGGED;
        }
        return has_room ? ST_CHARGING : begin_rest(c);
    }
    if (is_in_rest(c)) {
        if (is_cancelled(c, ci)) {
            return ST_PLUGGED;
        }
        /* 차가 잠시 준비 안 됨이어도 여유는 계속 센다. */
        if (!has_room) {
            c->room_cycles = 0;
        } else if (c->room_cycles < ROOM_CYCLES) {
            c->room_cycles++;
        }
        /* 붙이기 기다림에 온 쉬던 차는 이미 조건을 채웠으므로 여유만 이어지면 계속 만족한다. */
        if (!requesting || c->room_cycles < ROOM_CYCLES ||
            (c->long_rest && c->rest_age < LONG_REST_CYCLES)) {
            return ST_RESTING;
        }
        return ST_READY;
    }
    if (c->state == ST_JOINING) {
        if (!requesting) {
            c->wait_cycles = 0;
            return ST_WAITING;
        }
        return has_room ? ST_READY : begin_rest(c);
    }
    if (ci->start_request || auto_start) {
        c->cut_in_left = (c->was_full && other_charging) ? CUT_IN_CYCLES : 0;
        if (requesting) {
            return has_room ? ST_READY : begin_rest(c);
        }
        c->wait_cycles = 0;
        return ST_WAITING;
    }
    if (c->state == ST_WAITING) {
        if (c->wait_cycles < WAIT_CYCLES) {
            c->wait_cycles++;
        }
        if (requesting) {
            return has_room ? ST_READY : begin_rest(c);
        }
        /* 예약으로 시작할 일이 남아 있으면 예약 시간이 끝날 때까지 기다린다. */
        return (c->wait_cycles >= WAIT_CYCLES && !(ci->sched_on != 0 && c->auto_pending))
                   ? ST_PLUGGED : ST_WAITING;
    }
    return ST_PLUGGED;
}

/* 둘이 같은 주기에 붙을 차례가 되었을 때 나중에 붙을 커넥터를 정한다. 함께 붙으면 -1.
 * started는 이번 주기에 시작 요청이나 예약 시작이 있었는지이다. */
static int pick_later(const int started[CONNECTORS])
{
    if (conns[0].state == ST_RESTING && conns[1].state == ST_RESTING) {
        /* 신고 3-1: A 먼저. 단, A가 끼어들기를 기다리던 중이었으면 하던 B가 먼저 (신고 3-3) */
        const int later = (conns[0].cut_in_left > 0 && conns[1].cut_in_left == 0) ? 0 : 1;
        conns[later].stagger_left = REST_STAGGER_CYCLES;
        return later;
    }
    if (started[0] && started[1]) {
        conns[1].stagger_left = START_STAGGER_CYCLES; /* 신고 3-2 */
        return 1;
    }
    return -1;
}

/* 5절 2단계: 다른 쪽이 충전하는 동안 붙을 차례인 커넥터. 남은 시간이 다 되면 붙인다. */
static state_t join(conn_t *c)
{
    if (c->state == ST_JOINING) {
        c->join_left--;
    } else {
        c->join_left = max_i32(JOIN_CYCLES, max_i32(c->stagger_left, c->cut_in_left));
        c->join_from_rest = (c->state == ST_RESTING);
    }
    return (c->join_left <= 0) ? ST_CHARGING : ST_JOINING;
}

/* 내주는 전류 (4절): 충전 중인 커넥터가 모두 내는 같은 값. conns는 아직 직전 주기의 것이다. */
static int32_t common_offer_da(const conn_in_t ci[CONNECTORS], const state_t next[CONNECTORS],
                               int32_t room_da)
{
    int32_t offer_da = room_da;
    int sharers = 0;

    for (int i = 0; i < CONNECTORS; i++) {
        /* 붙이기 기다림은 마지막 1초 동안만 몫을 나눈다. 그 전에는 하던 쪽이 혼자 쓴다. */
        if (next[i] == ST_CHARGING ||
            (next[i] == ST_JOINING && conns[i].join_left <= JOIN_CYCLES)) {
            sharers++;
            offer_da = min_da(ci[i].cable_da, room_da);
        }
    }
    if (sharers == CONNECTORS) {
        offer_da = half_share_da(ci, room_da);
    }
    /* 이어 온 커넥터가 있으면 올릴 때는 천천히 */
    for (int i = 0; i < CONNECTORS; i++) {
        if (conns[i].state == ST_CHARGING && next[i] == ST_CHARGING) {
            offer_da = min_da(offer_da, conns[i].offer_da + RAMP_DA);
        }
    }
    return offer_da;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t ci[CONNECTORS] = {
        { .car = in->car_a, .start_btn = in->start_btn_a, .stop_btn = in->stop_btn_a,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da, .sched_on = in->sched_on_a,
          .window = judge_window(in->clock_min, in->sched_start_a_min, in->sched_end_a_min) },
        { .car = in->car_b, .start_btn = in->start_btn_b, .stop_btn = in->stop_btn_b,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da, .sched_on = in->sched_on_b,
          .window = judge_window(in->clock_min, in->sched_start_b_min, in->sched_end_b_min) }
    };
    const int32_t room_da = update_room_da(in);
    const int has_room = (room_da >= ROOM_MIN_DA);
    int started[CONNECTORS];
    state_t staged[CONNECTORS];
    state_t next[CONNECTORS];
    int32_t lamp[CONNECTORS];

    if (lowered_age <= LOWERED_CYCLES) {
        lowered_age++;
    }

    /* 0단계: 카드 */
    expire_cards(ci);
    update_card_reader(in->card_id, ci);
    for (int i = 0; i < CONNECTORS; i++) {
        read_buttons(&conns[i], &ci[i]);
    }
    authorize(ci);
    for (int i = 0; i < CONNECTORS; i++) {
        check_recheck(&conns[i], &ci[i]);
    }

    const int armed = instant_trip_armed(ci, room_da);

    /* 1단계: 커넥터마다 따로 */
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];

        /* 과전류 (6절) */
        const int over = is_over(c, &ci[i]);
        c->over_cycles = over ? c->over_cycles + 1 : 0;
        const int tripped = (c->over_cycles > OVER_MAX_CYCLES) || (over && armed);

        /* 쉬기 시작한 뒤로 지난 시간: 상태와 관계없이 매 주기 센다. */
        if (c->rest_age <= REST_WINDOW_CYCLES) {
            c->rest_age++;
        }
        if (c->older_rest_age <= REST_WINDOW_CYCLES) {
            c->older_rest_age++;
        }

        if (c->stagger_left > 0) {
            c->stagger_left--;
        }
        if (c->cut_in_left > 0) {
            c->cut_in_left--;
        }

        /* 예약 (3절) */
        update_auto_pending(c, &ci[i]);
        const int auto_start = is_auto_start(c, &ci[i]);
        if (auto_start) {
            clear_recheck(c); /* 예약으로 시작할 때는 카드를 다시 대지 않아도 된다 */
        }
        started[i] = ci[i].start_request || auto_start;

        staged[i] = next_state(c, &ci[i], auto_start, conns[1 - i].state == ST_CHARGING,
                               has_room, tripped);
        settle_auto_pending(c, &ci[i], staged[i], tripped);
    }

    /* 2단계: 두 커넥터의 1단계 결과만 보고 붙인다. */
    const int later = (staged[0] == ST_READY && staged[1] == ST_READY) ? pick_later(started) : -1;
    for (int i = 0; i < CONNECTORS; i++) {
        if (staged[i] != ST_READY) {
            next[i] = staged[i];
        } else if (i == later || staged[1 - i] == ST_CHARGING) {
            next[i] = join(&conns[i]);
        } else {
            next[i] = ST_CHARGING;
        }
    }

    const int32_t offer_da = common_offer_da(ci, next, room_da);

    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];

        if (c->state == ST_CHARGING && next[i] == ST_CHARGING && offer_da < c->offer_da) {
            lowered_age = 0;
        }
        c->state = next[i];
        if (next[i] == ST_DONE) {
            c->was_full = 1;
        } else if (next[i] == ST_EMPTY || next[i] == ST_CHARGING) {
            c->was_full = 0;
        }
        if (next[i] == ST_CHARGING) {
            c->auto_pending = 0;
            c->charged = 1;
            c->lock = 1; /* 한번 잠기면 인증 카드를 다시 대거나 차가 없어질 때만 풀린다 */
        } else if (next[i] <= ST_DONE || next[i] == ST_SCHED_WAIT) {
            c->charged = 0;
        }
        if (next[i] <= ST_DONE || next[i] == ST_SCHED_WAIT) { /* 충전을 시작했거나 요청이 없어졌다 */
            c->stagger_left = 0;
            c->cut_in_left = 0;
        }
        c->offer_da = (next[i] == ST_CHARGING) ? offer_da : 0;
        /* 잠겨 있으면 빼도 되는 것으로 보이는 "차가 꽂혀 있음"을 내지 않는다 (2절 11번) */
        lamp[i] = (next[i] > ST_WAITING || (next[i] == ST_PLUGGED && c->lock)) ? LAMP_WAIT
                                                                             : (int32_t)next[i];
    }

    out->relay_a = (conns[0].state == ST_CHARGING);
    out->offer_a_da = conns[0].offer_da;
    out->lamp_a = lamp[0];
    out->relay_b = (conns[1].state == ST_CHARGING);
    out->offer_b_da = conns[1].offer_da;
    out->lamp_b = lamp[1];
    out->card_msg = card_msg;
    out->lock_a = conns[0].lock;
    out->user_a = conns[0].user;
    out->lock_b = conns[1].lock;
    out->user_b = conns[1].user;
}
