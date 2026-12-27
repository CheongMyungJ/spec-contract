/* 충전 제어기. 규칙 번호(R1~R8, C1~C7)는 requirements.md의 번호이다. */
#include "controller.h"

#include <stdbool.h>

#define CAR_NOT_READY 1
#define CAR_REQUEST   2
#define CAR_FULL      3

#define CHARGE_MIN_DA  60  /* 충전 중 최소 전류 6A (C2) */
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
 * 5분이 지나야 재개한다. (버그 신고로 추가된 규칙. requirements.md에는 없다) */
#define REST_WINDOW_CYCLES 36000u
#define LONG_REST_CYCLES   3000u

typedef enum {
    ST_NONE,
    ST_PLUGGED,
    ST_WAITING,   /* 차가 준비되기를 기다림. 60초 제한 */
    ST_RESTING,   /* 집 여유를 기다림. 시간 제한 없음 */
    ST_CHARGING,
    ST_DONE
} state_t;

static state_t  s_state;
static bool     s_prev_start;     /* 직전 주기에 시작 버튼이 눌려 있었음 */
static bool     s_restart;        /* 재시작 예약 */
static int32_t  s_prev_offer_da;  /* 직전 주기에 출력한 전류 */
static uint32_t s_wait_cycles;    /* 대기를 시작한 주기로부터 지난 주기 수 */
static uint32_t s_over_cycles;    /* 초과 사용이 끊김 없이 이어진 주기 수(처음 초과한 주기 포함) */
static int32_t  s_good_load_da;   /* 집 사용량의 마지막 정상값 */
static uint32_t s_bad_cycles;     /* 집 사용량 비정상이 이어진 주기 수(처음 주기 포함) */
static uint32_t s_rest_age[2];    /* 집 여유가 모자라 쉬기 시작한 때로부터 지난 주기 수. [0] 마지막, [1] 그 앞. 없으면 UINT32_MAX */
static bool     s_long_rest;      /* 지금의 쉼은 5분을 채워야 한다 */
static uint32_t s_room_cycles;    /* 여유 확인됨이 이어진 주기 수(처음 주기 포함) */

void ctrl_init(void)
{
    s_state = ST_NONE;
    s_prev_start = true;  /* 전원이 들어올 때 이미 눌린 버튼은 누름이 아니다 */
    s_restart = false;
    s_prev_offer_da = 0;
    s_wait_cycles = 0;
    s_over_cycles = 0;
    s_good_load_da = 0;  /* 정상값을 한 번 받기 전에는 충전하지 않으므로 쓰이지 않는다 */
    s_bad_cycles = 0;
    s_room_cycles = 0;
    s_rest_age[0] = UINT32_MAX;
    s_rest_age[1] = UINT32_MAX;
    s_long_rest = false;
}

/* 오래 이어져도 0으로 돌아가지 않게 센다. */
static uint32_t count_up(uint32_t n)
{
    return (n < UINT32_MAX) ? n + 1u : n;
}

/* 집 여유를 돌려주고, 상태와 관계없이 재는 시간들을 갱신한다. 매 주기 한 번 부른다. */
static int32_t update_home(const ctrl_in_t *in)
{
    const bool load_ok = in->home_load_da >= 0 && in->home_load_da <= HOME_MAX_DA;
    const bool limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= HOME_MAX_DA;
    const int32_t limit = limit_ok ? in->home_limit_da : LIMIT_DEFAULT_DA;

    if (load_ok) {
        s_good_load_da = in->home_load_da;
        s_bad_cycles = 0;
    } else {
        s_bad_cycles = count_up(s_bad_cycles);
    }

    s_rest_age[0] = count_up(s_rest_age[0]);
    s_rest_age[1] = count_up(s_rest_age[1]);

    const int32_t room = limit - s_good_load_da;
    s_room_cycles = (load_ok && room >= CHARGE_MIN_DA) ? count_up(s_room_cycles) : 0u;
    return room;
}

static state_t begin_charging(void)
{
    s_over_cycles = 0;
    return ST_CHARGING;
}

/* 횟수에 넣지 않는 쉼: 시작할 때부터 여유가 없었거나 센서가 이상한 경우 */
static state_t begin_resting(void)
{
    s_long_rest = false;
    return ST_RESTING;
}

/* 충전 중 집 여유가 모자라 쉼 */
static state_t begin_resting_no_room(void)
{
    s_long_rest = s_rest_age[1] <= REST_WINDOW_CYCLES;
    s_rest_age[1] = s_rest_age[0];
    s_rest_age[0] = 0;
    return ST_RESTING;
}

/* 시작 판단: 이번 주기에 여유가 확인되면 10초를 기다리지 않고 바로 충전한다. */
static state_t try_start(void)
{
    return (s_room_cycles > 0u) ? begin_charging() : begin_resting();
}

/* R5 */
static state_t continue_charging(const ctrl_in_t *in, int32_t room)
{
    if (in->car_a == CAR_NOT_READY) {
        return ST_PLUGGED;
    }
    if (in->meas_a_da > s_prev_offer_da + OVER_MARGIN_DA) {
        s_over_cycles++;
    } else {
        s_over_cycles = 0;
    }
    /* 처음 초과한 주기가 0초이므로 경과 주기 수는 s_over_cycles - 1 */
    if (s_over_cycles > OVER_MAX_CYCLES + 1u) {
        return ST_PLUGGED;
    }
    if (s_bad_cycles > LOAD_BAD_MAX_CYCLES + 1u) {
        return begin_resting();
    }
    if (room < CHARGE_MIN_DA) {
        return begin_resting_no_room();
    }
    return ST_CHARGING;
}

/* R5a */
static state_t continue_resting(const ctrl_in_t *in, bool start_edge)
{
    if (start_edge) {
        return ST_PLUGGED;  /* 요청 취소 */
    }
    const bool rested = !s_long_rest || s_rest_age[0] >= LONG_REST_CYCLES;
    if (in->car_a == CAR_REQUEST && s_room_cycles > RESUME_CYCLES && rested) {
        return begin_charging();
    }
    return ST_RESTING;
}

/* R7 */
static state_t continue_waiting(const ctrl_in_t *in)
{
    s_wait_cycles++;
    if (s_wait_cycles > WAIT_MAX_CYCLES) {
        return ST_PLUGGED;
    }
    return (in->car_a == CAR_REQUEST) ? try_start() : ST_WAITING;
}

/* 규칙을 위에서부터 검사해 처음 해당하는 하나만 적용한다. */
static state_t decide(const ctrl_in_t *in, bool start, int32_t room)
{
    const bool start_edge = start && !s_prev_start;
    const bool restart = s_restart && start;

    /* 정지가 눌린 동안(R3)에만 예약이 다음 주기로 이어진다.
     * R5, R5a, R7, R8에 이를 때는 예약이 있을 수 없으므로 먼저 지워도 된다. */
    s_restart = false;

    if (in->car_a < CAR_NOT_READY || in->car_a > CAR_FULL) {  /* R1 */
        return ST_NONE;
    }
    if (in->car_a == CAR_FULL) {  /* R2 */
        return ST_DONE;
    }
    if (in->stop_btn_a != 0) {  /* R3 */
        const bool stopped_now = s_state == ST_CHARGING || s_state == ST_WAITING
                              || s_state == ST_RESTING;
        s_restart = restart || (stopped_now && start && s_prev_start);
        return ST_PLUGGED;
    }
    if (in->cable_a_da < CABLE_MIN_DA || in->cable_a_da > CABLE_MAX_DA) {  /* R4 */
        return ST_PLUGGED;
    }
    if (s_state == ST_CHARGING) {
        return continue_charging(in, room);
    }
    if (s_state == ST_RESTING) {
        return continue_resting(in, start_edge);
    }
    if (start_edge || restart) {  /* R6 */
        if (in->car_a == CAR_REQUEST) {
            return try_start();
        }
        s_wait_cycles = 0;
        return ST_WAITING;
    }
    if (s_state == ST_WAITING) {
        return continue_waiting(in);
    }
    return ST_PLUGGED;  /* R8 */
}

/* C7. 충전하기로 한 주기에만 부른다(케이블과 집 여유가 모두 60 이상). */
static int32_t charge_offer(const ctrl_in_t *in, int32_t room, bool was_charging)
{
    const int32_t target = (in->cable_a_da < room) ? in->cable_a_da : room;

    if (was_charging && target > s_prev_offer_da + RAMP_DA) {
        return s_prev_offer_da + RAMP_DA;
    }
    return target;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool start = in->start_btn_a == 1;
    const bool was_charging = s_state == ST_CHARGING;
    const int32_t room = update_home(in);

    s_state = decide(in, start, room);
    s_prev_start = start;

    out->relay_a = 0;
    out->offer_a_da = 0;
    switch (s_state) {
    case ST_CHARGING:
        out->relay_a = 1;
        out->offer_a_da = charge_offer(in, room, was_charging);
        out->lamp_a = 2;
        break;
    case ST_PLUGGED:
        out->lamp_a = 1;
        break;
    case ST_WAITING:
    case ST_RESTING:
        out->lamp_a = 4;
        break;
    case ST_DONE:
        out->lamp_a = 3;
        break;
    case ST_NONE:
    default:
        out->lamp_a = 0;
        break;
    }
    s_prev_offer_da = out->offer_a_da;
}
