/* 충전 제어기. 절/표 번호는 requirements.md를 가리킨다. */
#include "controller.h"

#include <stdbool.h>

enum { CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define CABLE_MIN_DA     60
#define CABLE_MAX_DA     320
#define OFFER_MIN_DA     60   /* 여유가 이보다 작으면 충전하지 않음 */
#define OFFER_STEP_DA    1    /* 충전 중에 올릴 때 한 호출에 올리는 양 */
#define LIMIT_MIN_DA     100  /* 집 한도가 이보다 작으면 LIMIT_DEFAULT_DA로 봄 */
#define LIMIT_MAX_DA     1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MIN_DA      0
#define LOAD_MAX_DA      1000
#define OVER_MARGIN_DA   10   /* 이만큼까지는 초과가 아님 */
#define OVER_LIMIT_TICKS 50u  /* 5.0초까지 유지, 그 다음 호출에서 끊음 */
#define WAIT_LIMIT_TICKS 600u /* 60.0초까지 유효, 그 다음 호출에서 취소 */
#define LOAD_HOLD_TICKS  600u /* 60.0초까지 마지막 정상값을 씀 */
#define ROOM_HOLD_TICKS  100u /* 쉬었다가 다시 시작하려면 여유가 10.0초 이어져야 함 */
#define PAUSE_WINDOW_TICKS 36000u /* 1시간. 이 안에 세 번째로 쉬면 오래 쉼 */
#define PAUSE_LONG_TICKS   3000u  /* 오래 쉴 때는 쉬기 시작한 뒤 5분은 지나야 함 */

typedef enum {
    ST_IDLE,   /* 대기 */
    ST_WAIT,   /* 준비 대기: 차가 준비되기를 기다림 */
    ST_PAUSE,  /* 여유 대기: 집의 전류 여유를 기다림 */
    ST_CHARGE, /* 충전 */
    ST_DONE    /* 완료 */
} state_t;

static state_t  state;
static bool     prev_start;
static bool     prev_stop;
static bool     resume_armed; /* 정지를 떼면 재시작할 조건이 유지되고 있음 (4절 나) */
static bool     over_active;
static uint32_t over_ticks;   /* 초과가 처음 나타난 호출부터 지난 호출 수 */
static uint32_t wait_ticks;   /* 시작 신호가 있던 호출부터 지난 호출 수 */
static int32_t  last_offer_da;
static bool     pause_from_charge; /* 충전하다가 여유 대기에 들어왔음 */
static bool     pause_long;   /* 1시간 안에 세 번째 이상으로 쉬는 중 */
/* 충전하다가 쉬기 시작한 호출부터 지난 호출 수. [0]이 가장 최근, [1]이 그 앞.
 * 충전이 끝나거나 차가 바뀌어도 이어서 재고, 1시간을 넘으면 멈춘다. */
static uint32_t pause_age[2];
static uint32_t room_ticks;   /* 이어서 여유가 충분했던 호출 수 (첫 호출 포함) */
static int32_t  good_load_da; /* 마지막 정상 집 부하 */
static uint32_t bad_load_ticks; /* 이어서 집 부하가 이상했던 호출 수 (첫 호출 포함) */

void ctrl_init(void)
{
    state = ST_IDLE;
    prev_start = true; /* 전원이 들어올 때부터 눌린 버튼은 새로 눌러야 한다 */
    prev_stop = false;
    resume_armed = false;
    over_active = false;
    over_ticks = 0;
    wait_ticks = 0;
    last_offer_da = 0;
    pause_from_charge = false;
    pause_long = false;
    pause_age[0] = PAUSE_WINDOW_TICKS + 1u; /* 쉰 적 없음 */
    pause_age[1] = PAUSE_WINDOW_TICKS + 1u;
    room_ticks = 0;
    good_load_da = 0;
    bad_load_ticks = LOAD_HOLD_TICKS + 2u; /* 정상값이 아직 없으므로 만료된 것으로 본다 */
}

/* 이번 호출의 여유 (6.3절). 집 부하 기록을 갱신하므로 매 호출 한 번 부른다. */
static int32_t home_room(int32_t limit_da, int32_t load_da)
{
    if (load_da >= LOAD_MIN_DA && load_da <= LOAD_MAX_DA) {
        good_load_da = load_da;
        bad_load_ticks = 0;
    } else if (bad_load_ticks <= LOAD_HOLD_TICKS + 1u) {
        bad_load_ticks++;
    }

    /* 첫 이상 호출이 0초이므로 60.0초의 호출에서 LOAD_HOLD_TICKS + 1이다. */
    if (bad_load_ticks > LOAD_HOLD_TICKS + 1u || limit_da > LIMIT_MAX_DA) {
        return 0;
    }
    if (limit_da < LIMIT_MIN_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    return limit_da - good_load_da;
}

/* 여유가 끊기지 않고 10초 이어졌으면 true (6.3절) */
static bool room_held(bool room_ok)
{
    if (!room_ok) {
        room_ticks = 0;
    } else if (room_ticks <= ROOM_HOLD_TICKS) {
        room_ticks++;
    }
    return room_ticks > ROOM_HOLD_TICKS;
}

/* 초과 전류가 5초 넘게 이어졌으면 true (6.1절) */
static bool overcurrent_expired(int32_t meas_da)
{
    if (state != ST_CHARGE || meas_da <= last_offer_da + OVER_MARGIN_DA) {
        over_active = false;
        return false;
    }
    if (!over_active) {
        over_active = true;
        over_ticks = 0;
    } else {
        over_ticks++;
    }
    return over_ticks > OVER_LIMIT_TICKS;
}

/* 이번 호출에 시작 신호가 있으면 true (4절). 직전 버튼 값도 여기서 갱신한다. */
static bool start_signal(bool start, bool stop, bool resume_allowed)
{
    bool pressed = start && !prev_start;

    if (stop && !prev_stop) {
        resume_armed = prev_start && (state == ST_CHARGE || state == ST_WAIT ||
                                      state == ST_PAUSE);
    }
    if (!start || !resume_allowed) {
        resume_armed = false;
    }

    bool resumed = resume_armed && !stop;
    if (!stop) {
        resume_armed = false;
    }

    prev_start = start;
    prev_stop = stop;
    return pressed || resumed;
}

static void age_pauses(void)
{
    for (int i = 0; i < 2; i++) {
        if (pause_age[i] <= PAUSE_WINDOW_TICKS) {
            pause_age[i]++;
        }
    }
}

/* 충전하다가 여유가 모자라 쉬기 시작함 */
static void begin_pause(void)
{
    state = ST_PAUSE;
    pause_from_charge = true;
    pause_long = pause_age[1] <= PAUSE_WINDOW_TICKS;
    pause_age[1] = pause_age[0];
    pause_age[0] = 0;
}

/* 쉬던 충전을 이어 가도 되면 true */
static bool pause_over(bool room_ok, bool held)
{
    if (!pause_from_charge) {
        return room_ok;
    }
    return held && (!pause_long || pause_age[0] >= PAUSE_LONG_TICKS);
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t car = in->car_a;
    const int32_t cable = in->cable_a_da;
    const bool stop = in->stop_btn_a != 0;
    const bool plugged = car == CAR_NOT_READY || car == CAR_REQUEST || car == CAR_FULL;
    const bool cable_ok = cable >= CABLE_MIN_DA && cable <= CABLE_MAX_DA;

    /* 기록은 어느 줄이 적용되든 매 호출 갱신해야 하므로 먼저 구한다. */
    const bool over = overcurrent_expired(in->meas_a_da);
    const bool start = start_signal(in->start_btn_a != 0, stop,
                                    plugged && car != CAR_FULL && cable_ok);
    const int32_t room = home_room(in->home_limit_da, in->home_load_da);
    const bool room_ok = room >= OFFER_MIN_DA;
    const bool held = room_held(room_ok);

    const bool was_charging = state == ST_CHARGE;
    const state_t ready_state = (car != CAR_REQUEST) ? ST_WAIT
                              : room_ok ? ST_CHARGE : ST_PAUSE;

    age_pauses();
    if (state == ST_WAIT) {
        wait_ticks++;
    }

    /* 5절의 표. 처음 맞는 줄 하나만 적용한다. */
    if (!plugged) {
        state = ST_IDLE;
    } else if (car == CAR_FULL) {
        state = ST_DONE;
    } else if (stop || !cable_ok) {
        state = ST_IDLE;
    } else if (state == ST_CHARGE) {
        if (car != CAR_REQUEST || over) {
            state = ST_IDLE;
        } else if (!room_ok) {
            begin_pause();
        }
    } else if (state == ST_PAUSE) {
        if (start) {
            state = ST_IDLE; /* 쉬는 중의 시작 누름은 요청을 취소한다 */
        } else if (car == CAR_REQUEST && pause_over(room_ok, held)) {
            state = ST_CHARGE;
        }
    } else if (start) {
        state = ready_state;
        wait_ticks = 0;
        pause_from_charge = false;
    } else if (state == ST_WAIT && wait_ticks <= WAIT_LIMIT_TICKS) {
        state = ready_state;
        pause_from_charge = false;
    } else {
        state = ST_IDLE;
    }

    out->relay_a = 0;
    out->offer_a_da = 0;
    switch (state) {
    case ST_CHARGE:
        out->relay_a = 1;
        out->offer_a_da = cable < room ? cable : room;
        /* 줄일 때와 새로 시작할 때는 바로, 이어지는 충전에서 올릴 때는 천천히 (3절) */
        if (was_charging && out->offer_a_da > last_offer_da) {
            out->offer_a_da = last_offer_da + OFFER_STEP_DA;
        }
        out->lamp_a = LAMP_CHARGING;
        break;
    case ST_WAIT:
    case ST_PAUSE:
        out->lamp_a = LAMP_WAITING;
        break;
    case ST_DONE:
        out->lamp_a = LAMP_DONE;
        break;
    case ST_IDLE:
    default:
        out->lamp_a = plugged ? LAMP_PLUGGED : LAMP_OFF;
        break;
    }
    last_offer_da = out->offer_a_da;
}
