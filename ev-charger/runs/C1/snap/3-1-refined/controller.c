/* 커넥터 하나의 충전 제어. 요구사항: spec/docs/specs/EVC-CHG.md (CHG-xxx) */
#include "controller.h"

#include <stdbool.h>

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_DARK = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define STEP_MS         100
#define WAIT_LIMIT_MS   60000 /* 차가 준비되기를 기다리는 시간 */
#define OVER_LIMIT_MS   5000  /* 초과 전류를 봐주는 시간. 넘으면 끊는다 */
#define OVER_MARGIN_DA  10    /* 허용 전류보다 이만큼까지 많은 것은 괜찮다 */
#define MIN_OFFER_DA    60    /* 차가 제대로 충전할 수 있는 최소 전류 */
#define RAMP_DA         1     /* 충전 중 한 주기에 올리는 전류 (1초에 1.0A) */
#define LIMIT_MIN_DA    100   /* 집 한도가 이보다 작으면 잘못된 값으로 본다 */
#define LIMIT_FALLBACK_DA 200 /* 그때 대신 쓰는 집 한도 */
#define LOAD_MAX_DA     1000  /* 집 전류 정상값의 최댓값 */
#define BAD_LIMIT_MS    60000 /* 집 전류의 마지막 정상값을 믿는 시간 */
#define BAD_NEVER_MS    (BAD_LIMIT_MS + STEP_MS)
#define ROOM_HOLD_MS    10000 /* 쉬던 충전을 이으려면 여유가 이어져야 하는 시간 */
#define LONG_REST_MS    300000  /* 1시간 안에 세 번째로 쉰 때부터 쉬어야 하는 시간 */
#define REST_WINDOW_MS  3600000 /* 쉰 횟수를 세는 1시간 */
#define REST_NEVER_MS   (REST_WINDOW_MS + STEP_MS)

/* 다음 주기까지 기억하는 값. 이름은 spec/docs/dictionary.md와 같다. */
typedef struct {
    bool relay;
    int32_t offer_da;
    int32_t lamp;
    bool pending;         /* 차가 준비되기를 기다리는 시작 요청이 있음 */
    int32_t wait_ms;      /* 그 요청을 받은 뒤 흐른 시간 */
    int32_t over_ms;      /* 초과 전류가 끊이지 않고 이어진 시간 */
    bool start_held;      /* 직전 주기의 버튼 값 */
    bool stop_held;
    bool hold_live;       /* 누르고 있는 시작을 정지를 떼는 순간 쓸 수 있음 */
    bool need_press;      /* 초과 전류나 준비 안 됨으로 끊겨, 정지를 뗀 뒤 새로 눌러야 함 */
    bool paused;          /* 시작을 받았으나 집의 여유가 없어 쉬고 있음 */
    bool been_on;         /* 지금 이어지는 충전에서 전기가 통한 적이 있음 */
    bool long_rest;       /* 이번 쉼은 5분도 채워야 이을 수 있음 */
    int32_t room_ms;      /* 쉬는 동안 여유가 끊이지 않고 이어진 시간 */
    int32_t last_load_da; /* 집 전류의 마지막 정상값 */
    int32_t bad_ms;       /* 그 정상값을 읽은 뒤 흐른 시간 */
    int32_t pause_age_ms;      /* 가장 최근에 충전하다가 쉬기 시작한 뒤 흐른 시간 */
    int32_t prev_pause_age_ms; /* 그 바로 앞에 쉬기 시작한 뒤 흐른 시간 */
} state_t;

/* CHG-016. start_held가 참이라 전원이 들어올 때 눌려 있던 시작은 새로 누른 것이 아니다.
 * ctrl_init 전에 ctrl_step이 불려도 같은 상태이도록 정적 초깃값으로도 쓴다. */
#define STATE_INIT { .lamp = LAMP_DARK, .start_held = true, .bad_ms = BAD_NEVER_MS, \
                     .pause_age_ms = REST_NEVER_MS, .prev_pause_age_ms = REST_NEVER_MS }

static state_t s = STATE_INIT;

void ctrl_init(void)
{
    static const state_t init = STATE_INIT;
    s = init;
}

static int32_t min_i32(int32_t a, int32_t b)
{
    return a < b ? a : b;
}

/* 한 주기를 더하되 limit에서 멈춘다. */
static int32_t tick(int32_t ms, int32_t limit)
{
    return min_i32(ms + STEP_MS, limit);
}

/* waiting: 차의 준비나 집의 여유를 기다리는 중 */
static int32_t lamp_for(int32_t car, bool relay, bool waiting, int32_t prev_lamp)
{
    switch (car) {
    case CAR_FULL:
        return LAMP_DONE;                                   /* CHG-011 */
    case CAR_REQUEST:
        if (relay) {
            return LAMP_CHARGING;                           /* CHG-012 */
        }
        return waiting ? LAMP_WAITING : LAMP_PLUGGED;       /* CHG-013, 027 */
    case CAR_NOT_READY:
        if (waiting) {
            return LAMP_WAITING;                            /* CHG-013 */
        }
        return prev_lamp == LAMP_DONE ? LAMP_DONE : LAMP_PLUGGED; /* CHG-014, 015 */
    default:
        return LAMP_DARK;                                   /* CHG-010 */
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const state_t p = s; /* 직전 주기의 값 */
    const int32_t car = in->car_a;
    const bool start = in->start_btn_a != 0;
    const bool stop = in->stop_btn_a != 0;
    const bool not_ready = car == CAR_NOT_READY;
    const bool plugged_not_full = not_ready || car == CAR_REQUEST;

    /* 집의 여유 (CHG-033, 039, 040). 이상한 값은 아주 클 수 있어 범위부터 본다. */
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        s.last_load_da = in->home_load_da;
        s.bad_ms = 0;
    } else {
        s.bad_ms = tick(p.bad_ms, BAD_NEVER_MS);
    }
    /* 버그 신고: 10.0A보다 작은 집 한도는 20A로 본다. 이전 문서(D-060 등)보다 우선한다. */
    const int32_t limit_da = in->home_limit_da < LIMIT_MIN_DA ? LIMIT_FALLBACK_DA
                                                             : in->home_limit_da;
    const int32_t room_da = limit_da - s.last_load_da;
    const bool room_ok = s.bad_ms <= BAD_LIMIT_MS && room_da >= MIN_OFFER_DA;

    /* 초과 전류 (CHG-025, 026). 측정값은 직전 주기에 허용한 전류와 견준다. */
    const bool over_draw = p.relay && in->meas_a_da > p.offer_da + OVER_MARGIN_DA;
    s.over_ms = over_draw ? p.over_ms + STEP_MS : 0;
    const bool over_cut = s.over_ms > OVER_LIMIT_MS;

    /* 시작 요청: 새로 눌렀거나, 정지로 멈춘 뒤 계속 누른 채 정지를 막 떼었다. */
    const bool start_press = start && !p.start_held;
    const bool start_req = start && !stop && !over_cut &&
                           (start_press || (p.stop_held && p.hold_live));

    /* 쉬던 충전을 이을 기준과 버튼으로 취소 (CHG-035, 041, 042, 049) */
    s.room_ms = p.paused && room_ok ? tick(p.room_ms, ROOM_HOLD_MS) : 0;
    const bool resume_ok = room_ok && s.room_ms >= ROOM_HOLD_MS &&
                           (!p.long_rest || p.pause_age_ms + STEP_MS >= LONG_REST_MS);
    const bool rest_cancel = p.paused && (stop || (start_press && p.been_on));

    /* 정지 버튼이 아닌 까닭으로 이번 주기에 끝났는지. 정지가 함께 눌려 있어도 같다. */
    const bool wait_due = p.pending && p.wait_ms + STEP_MS >= WAIT_LIMIT_MS;
    const bool cut_other = over_cut || (not_ready && p.relay && !start_req);
    const bool ended_other = cut_other || (not_ready && wait_due && !start_req);

    /* 릴레이와 쉼 (CHG-001, 003~006, 017, 018, 033~036, 048, 049).
     * 충전을 원하는 요청은 기준을 채우면 통하고 못 채우면 쉰다. 쉬던 요청은 기준이 더 엄하다. */
    const bool wants = car == CAR_REQUEST && !stop && !over_cut && !rest_cancel &&
                       (start_req || p.relay || p.pending || p.paused);
    s.relay = wants && (p.paused ? resume_ok : room_ok);
    s.paused = (wants && !s.relay) || (p.paused && not_ready && !rest_cancel);
    s.been_on = s.relay || (s.paused && p.been_on); /* CHG-047 */

    /* 허용 전류 (CHG-007~009, 037, 050). 내릴 때는 바로, 충전 중 올릴 때는 천천히. */
    s.offer_da = 0;
    if (s.relay) {
        s.offer_da = min_i32(in->cable_a_da, room_da);
        if (p.relay) {
            s.offer_da = min_i32(s.offer_da, p.offer_da + RAMP_DA);
        }
    }

    /* 1시간 안에 충전하다가 쉰 횟수 (CHG-043~046, 051) */
    const bool charge_rest = s.paused && p.relay;
    if (car == CAR_NONE) {
        s.pause_age_ms = REST_NEVER_MS;
        s.prev_pause_age_ms = REST_NEVER_MS;
    } else if (charge_rest) {
        s.pause_age_ms = 0;
        s.prev_pause_age_ms = tick(p.pause_age_ms, REST_NEVER_MS);
    } else {
        s.pause_age_ms = tick(p.pause_age_ms, REST_NEVER_MS);
        s.prev_pause_age_ms = tick(p.prev_pause_age_ms, REST_NEVER_MS);
    }
    s.long_rest = charge_rest ? p.prev_pause_age_ms + STEP_MS <= REST_WINDOW_MS
                              : s.paused && p.paused && p.long_rest;

    /* 준비되지 않은 차의 시작 요청 기억 (CHG-003, 020~024) */
    s.pending = not_ready && !stop && !p.paused &&
                (start_req || (p.pending && !wait_due));
    s.wait_ms = (s.pending && !start_req) ? p.wait_ms + STEP_MS : 0;

    /* 누르고 있는 시작을 정지를 떼는 순간 쓸 수 있는지 (CHG-028, 029) */
    const bool usable_press = start_press && !(stop && p.need_press);
    s.hold_live = start && plugged_not_full && !ended_other && !rest_cancel &&
                  (usable_press || p.hold_live);

    /* 새로 눌러야 하는 상태 (CHG-030~032) */
    if (cut_other) {
        s.need_press = true;
    } else if (start_req || !plugged_not_full) {
        s.need_press = false;
    }

    s.lamp = lamp_for(car, s.relay, s.pending || s.paused, p.lamp);
    s.start_held = start; /* CHG-002 */
    s.stop_held = stop;   /* CHG-019 */

    out->relay_a = s.relay ? 1 : 0;
    out->offer_a_da = s.offer_da;
    out->lamp_a = s.lamp;
}
