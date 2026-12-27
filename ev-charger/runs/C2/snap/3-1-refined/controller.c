/* 전기차 충전기 제어기 (커넥터 1개). 요구사항: spec/docs/specs/EVC-CON.md
 * 담당자가 확인한 버그 신고 가운데 문서와 다른 것은 신고를 따른다:
 *   - 집 한도 입력이 10.0A보다 작으면 한도를 20.0A로 본다 (D-053을 대신한다)
 *   - 충전하다가 쉬는 중에 시작 버튼을 누르면 신청을 취소한다 (EVC-002, D-061을 대신한다) */
#include "controller.h"
#include <stdbool.h>

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_DARK = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define OVER_MARGIN_DA    10   /* 내준 전류보다 1.0A 넘게 많으면 과전류 */
#define OVER_LIMIT_STEPS  50   /* 5초. 이를 넘긴 주기에 끊는다 */
#define WAIT_LIMIT_STEPS  600  /* 60초. 이를 넘긴 주기에 신청을 취소한다 */
#define MIN_OFFER_DA      60   /* 6A. 집 여유가 이보다 작으면 쉰다 */
#define HOME_LIMIT_MIN_DA 100  /* 10.0A. 집 한도 입력이 이보다 작으면 믿지 않는다 */
#define HOME_LIMIT_ALT_DA 200  /* 20.0A. 그때 대신 쓰는 집 한도 */
#define HOME_LOAD_MAX_DA  1000 /* 집 전류 센서의 정상 범위는 0~100.0A */
#define BAD_LIMIT_STEPS   600  /* 60초. 마지막 정상값을 믿는 시간 */
#define HOLD_STEPS        100  /* 10초. 여유가 이만큼 이어져야 다시 붙인다 */
#define REST_WINDOW_STEPS 36000 /* 1시간. 이 안에 세 번째로 쉬면 길게 쉰다 */
#define LONG_REST_STEPS   3000 /* 5분. 길게 쉬는 시간 */
#define RAMP_DA           1    /* 충전 중에는 주기마다 0.1A씩(1초에 1.0A) 올린다 */

/* 모두 직전 주기가 끝났을 때의 값 */
typedef struct {
    bool session;       /* 충전 신청이 살아 있다 */
    bool relay;         /* 릴레이가 붙어 있다 */
    bool start_held;    /* 시작 버튼이 눌려 있었다 */
    bool stopped;       /* 충전 중에 정지로 멈췄고 정지 버튼이 아직 눌려 있다 */
    int32_t offer_da;   /* 내준 전류 */
    int32_t over_count; /* 과전류가 이어진 주기 수 */
    int32_t wait_count; /* 차가 준비되기를 기다린 주기 수 */
    int32_t car;        /* 차의 상태 */
    bool paused;        /* 충전하다가 집 전기가 모자라 쉬는 중이다 */
    bool long_rest;     /* 가장 최근의 쉼이 1시간 안에 세 번째 이상이었다 */
    int32_t last_load_da; /* 마지막 정상 집 전류 */
    int32_t bad_count;  /* 마지막 정상값부터 지난 주기 수 */
    int32_t hold_count; /* 다시 붙이기까지 남은 주기 수 */
    int32_t rest_age1;  /* 이 차가 여유가 모자라 쉬기 시작한 때부터 지난 주기 수 */
    int32_t rest_age2;  /* 그 바로 앞 번에 쉬기 시작한 때부터 지난 주기 수 */
    int32_t room_da;    /* 차에 쓸 수 있는 집 여유. 충전 중에는 천천히 오른다 */
} state_t;

/* 전원이 들어올 때 이미 눌려 있던 시작 버튼은 시작이 아니므로 start_held는 참으로 둔다.
 * 집 전류의 정상값을 받은 적이 없고, 쉰 적도 없다. */
#define INITIAL_STATE { \
    .start_held = true, \
    .car = CAR_NONE, \
    .bad_count = BAD_LIMIT_STEPS + 1, \
    .rest_age1 = REST_WINDOW_STEPS + 1, \
    .rest_age2 = REST_WINDOW_STEPS + 1 \
}
static const state_t INITIAL = INITIAL_STATE;
static state_t s = INITIAL_STATE;

/* limit을 넘긴 뒤에는 더 세지 않는다 (넘침 방지). */
static int32_t count_up(int32_t count, int32_t limit)
{
    return count > limit ? count : count + 1;
}

static int32_t min_i32(int32_t a, int32_t b)
{
    return a < b ? a : b;
}

void ctrl_init(void)
{
    s = INITIAL;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const state_t prev = s;
    const bool start = in->start_btn_a != 0;
    const bool stop = in->stop_btn_a != 0;
    const bool can_charge = in->car_a == CAR_NOT_READY || in->car_a == CAR_REQUEST;

    /* 새로 눌렀거나, 충전 중에 정지로 멈췄다가 시작 버튼이 눌린 채 정지 버튼을 뗐다. */
    const bool start_press = start && !stop && (!prev.start_held || prev.stopped);

    /* EVC-006 */
    const bool over = prev.relay && in->meas_a_da > prev.offer_da + OVER_MARGIN_DA;
    s.over_count = over ? count_up(prev.over_count, OVER_LIMIT_STEPS) : 0;
    const bool over_trip = s.over_count > OVER_LIMIT_STEPS;

    /* EVC-028, 029: 센서가 이상하면 마지막 정상값을 60초까지 쓴다. */
    const bool home_bad = in->home_load_da < 0 || in->home_load_da > HOME_LOAD_MAX_DA;
    if (!home_bad) {
        s.last_load_da = in->home_load_da;
    }
    s.bad_count = home_bad ? count_up(prev.bad_count, BAD_LIMIT_STEPS) : 0;
    const bool load_unknown = s.bad_count > BAD_LIMIT_STEPS;
    const int32_t home_limit = in->home_limit_da < HOME_LIMIT_MIN_DA ? HOME_LIMIT_ALT_DA : in->home_limit_da;
    const int32_t home_room = home_limit - s.last_load_da;
    const bool is_short = load_unknown || home_room < MIN_OFFER_DA;

    /* EVC-021: 집 전기를 기다리는 시간은 세지 않는다. */
    const bool waiting = prev.session && prev.car == CAR_NOT_READY && !prev.paused && !start_press;
    s.wait_count = waiting ? count_up(prev.wait_count, WAIT_LIMIT_STEPS) : 0;
    const bool wait_over = s.wait_count > WAIT_LIMIT_STEPS;

    /* EVC-002~005, 007, 020, 022: 끝내는 조건이 시작보다 우선한다.
     * 단, 차가 멈춘 바로 그 주기에 새로 시작했으면 새 신청으로 받는다. */
    const bool car_paused = prev.relay && in->car_a == CAR_NOT_READY && !start_press;
    const bool rest_cancel = prev.paused && start_press; /* 버그 신고: 쉬는 중의 시작은 취소 */
    s.session = (prev.session || start_press)
             && can_charge && !stop && !over_trip && !wait_over && !car_paused && !rest_cancel;

    /* EVC-026, 027 */
    if (!s.session) {
        s.hold_count = 0;
    } else if (is_short) {
        s.hold_count = HOLD_STEPS;
    } else if (prev.hold_count > 0) {
        s.hold_count = prev.hold_count - 1;
    }

    /* EVC-030~032: 여유가 모자라 쉰 것만 센다. 센서 때문에 쉰 것은 세지 않는다. */
    const bool rest_start = prev.relay && is_short && in->car_a == CAR_REQUEST && !stop && !over_trip;
    const bool lack_rest = rest_start && !load_unknown;
    if (in->car_a == CAR_NONE) {
        s.rest_age1 = REST_WINDOW_STEPS + 1;
        s.rest_age2 = REST_WINDOW_STEPS + 1;
        s.long_rest = false;
    } else {
        s.rest_age1 = count_up(prev.rest_age1, REST_WINDOW_STEPS);
        s.rest_age2 = count_up(prev.rest_age2, REST_WINDOW_STEPS);
        if (lack_rest) {
            s.long_rest = s.rest_age2 <= REST_WINDOW_STEPS;
            s.rest_age2 = s.rest_age1;
            s.rest_age1 = 0;
        }
    }
    const bool rest_block = s.long_rest && s.rest_age1 < LONG_REST_STEPS;

    /* EVC-010, 019 */
    s.relay = s.session && in->car_a == CAR_REQUEST
           && !is_short && s.hold_count == 0 && !rest_block;

    /* EVC-011~013, 035, 036: 줄일 때와 새로 붙일 때는 바로, 충전 중에 늘릴 때는 천천히 */
    if (!s.relay) {
        s.room_da = 0;
    } else if (prev.relay) {
        s.room_da = min_i32(home_room, prev.room_da + RAMP_DA);
    } else {
        s.room_da = home_room;
    }
    s.offer_da = s.relay ? min_i32(in->cable_a_da, s.room_da) : 0;

    /* EVC-033, 034 */
    s.paused = s.session && !s.relay && (rest_start || prev.paused);

    /* EVC-023, 001 */
    s.stopped = stop && can_charge && (prev.stopped || (prev.relay && !over_trip));
    s.start_held = start;
    s.car = in->car_a;

    out->relay_a = s.relay ? 1 : 0;
    out->offer_a_da = s.offer_da;

    /* EVC-014~018 */
    if (in->car_a == CAR_FULL) {
        out->lamp_a = LAMP_DONE;
    } else if (!can_charge) {
        out->lamp_a = LAMP_DARK;
    } else if (s.relay) {
        out->lamp_a = LAMP_CHARGING;
    } else if (s.session) {
        out->lamp_a = LAMP_WAITING;
    } else {
        out->lamp_a = LAMP_PLUGGED;
    }
}
