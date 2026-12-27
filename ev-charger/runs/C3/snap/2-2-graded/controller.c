/* 커넥터 A 충전 제어. 요구사항: spec/docs/specs/CHG-A.md (괄호 안은 요구사항 번호) */
#include "controller.h"

#include <stdbool.h>

/* controller.h의 car_a */
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };

/* controller.h의 lamp_a */
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define OVER_MARGIN_DA 10   /* 내준 전류보다 이만큼(1.0A) 넘게 크면 과전류 */
#define OVER_LIMIT     50   /* 과전류를 참는 주기 수 (5초) */
#define WAIT_LIMIT     600  /* 시작을 기억하는 주기 수 (60초) */
#define MIN_OFFER_DA   60    /* 차가 충전할 수 있는 최소 전류 (6.0A) */
#define HOME_LOAD_MAX  1000  /* 집 전류 측정값의 정상 범위는 0~이 값 */
#define LIMIT_MIN_DA   100   /* 집 한도가 이보다(10.0A) 작게 들어오면 */
#define LIMIT_SUBST_DA 200   /* 이 값(20.0A)으로 본다 */
#define BAD_LIMIT      600   /* 마지막 정상값을 믿는 주기 수 (60초) */
#define RESUME_CYCLES  100   /* 다시 붙이기 전에 여유가 이어져야 하는 주기 수 (10초) */
#define LONG_REST      3000  /* 1시간 안에 세 번째 쉼부터 채워야 하는 주기 수 (5분) */
#define HOUR           36000 /* 1시간 */
#define RAMP_DA        1     /* 여유가 늘 때 한 주기에 올리는 전류 (1초에 1.0A) */

typedef enum { 
    S_IDLE,
    S_WAITING,  /* 시작을 받고 차가 준비되기를 기다림 (60초) */
    S_CHARGING,
    S_DONE,
    S_PAUSED    /* 집에 전류 여유가 생기기를 기다리며 쉼 (제한 없음) */
} session_t;

static session_t session;
static bool      start_seen; /* 직전 주기에 시작 요청이 있었는지 */
static int32_t   over_cnt;   /* 과전류가 이어진 주기 수 */
static int32_t   wait_cnt;   /* 마지막 시작 신호부터 지난 주기 수 */
static int32_t   offered_da; /* 직전 주기에 차에 내준 전류 */
static int32_t   home_last_da;  /* 가장 최근의 정상인 집 전류 측정값 */
static int32_t   home_bad_cnt;  /* 정상 측정값이 없는 채 이어진 주기 수 */
static int32_t   home_share_da; /* 집에서 차 쪽으로 쓰기로 한 전류 (케이블 한계 적용 전) */
static int32_t   resume_cnt;    /* 쉬는 동안 여유가 이어진 주기 수 */
static int32_t   rest_age1;     /* 집 사정으로 쉬기 시작한 가장 최근 일부터 지난 주기 수 */
static int32_t   rest_age2;     /* 두 번째로 최근 일부터 지난 주기 수 */
static bool      long_rest;     /* 지금의 쉼이 5분을 채워야 하는지 */

/* cnt + 1. max에서 멈춘다 */
static int32_t count_up(int32_t cnt, int32_t max)
{
    return (cnt < max) ? cnt + 1 : max;
}

static int32_t min_i32(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

void ctrl_init(void)
{
    session = S_IDLE;
    start_seen = true; /* 전원이 들어올 때 이미 눌려 있는 버튼은 시작이 아니다 (CHG-019) */
    over_cnt = 0;
    wait_cnt = 0;
    offered_da = 0;
    home_last_da = 0;
    home_bad_cnt = BAD_LIMIT + 1; /* 아직 정상값을 받은 적이 없다 */
    home_share_da = 0;
    resume_cnt = 0;
    rest_age1 = HOUR + 1;
    rest_age2 = HOUR + 1;
    long_rest = false;
}

/* 쉬던 충전을 이어도 되는지. rest_age1은 아직 직전 주기의 값이다 */
static bool resume_ok(void)
{
    return resume_cnt >= RESUME_CYCLES && (!long_rest || rest_age1 + 1 >= LONG_REST);
}

static session_t next_session(int32_t car, bool stop, bool start_press, bool power_ok)
{
    const bool overcut = over_cnt > OVER_LIMIT;
    const session_t supplied = power_ok ? S_CHARGING : S_PAUSED;

    if (car == CAR_FULL) {
        return S_DONE;                                   /* CHG-005 */
    }
    if ((car != CAR_NOT_READY && car != CAR_REQUEST) || stop) {
        return S_IDLE;                                   /* CHG-006, 007 */
    }
    if (session == S_PAUSED) {
        if (start_press) {
            return S_IDLE;                               /* CHG-036 */
        }
        return (car == CAR_REQUEST && resume_ok()) ? S_CHARGING : S_PAUSED; /* CHG-029~031 */
    }
    if (start_press) {                                   /* CHG-001, 002, 026 */
        return (car == CAR_REQUEST && !overcut) ? supplied : S_WAITING;
    }
    if (session == S_WAITING && wait_cnt <= WAIT_LIMIT) { /* CHG-003, 004, 024, 027 */
        return (car == CAR_REQUEST) ? supplied : S_WAITING;
    }
    if (session == S_CHARGING && car == CAR_REQUEST && !overcut) {
        return supplied;                                 /* CHG-008, 022, 023, 028 */
    }
    return S_IDLE;                                       /* CHG-009 */
}

/* 쉼의 기록 (CHG-040~042). 충전하다가 집에 남는 전류가 모자라 쉰 것만 센다 */
static void track_rests(int32_t car, session_t prev)
{
    const bool home_rest =
        prev == S_CHARGING && session == S_PAUSED && home_bad_cnt <= BAD_LIMIT;

    rest_age1 = count_up(rest_age1, HOUR + 1);
    rest_age2 = count_up(rest_age2, HOUR + 1);

    if (home_rest) {
        long_rest = rest_age2 <= HOUR; /* 두 번 전의 쉼이 1시간 안이면 이번이 세 번째 */
        rest_age2 = rest_age1;
        rest_age1 = 0;
    } else if (session != S_PAUSED) {
        long_rest = false;
    }
    if (car == CAR_NONE) {
        rest_age1 = HOUR + 1;
        rest_age2 = HOUR + 1;
    }
}

static int32_t lamp_for(int32_t car)
{
    switch (session) {
    case S_CHARGING: return LAMP_CHARGING;
    case S_WAITING:
    case S_PAUSED:   return LAMP_WAITING;
    case S_DONE:     return LAMP_DONE;
    case S_IDLE:
    default:         return (car == CAR_NONE) ? LAMP_OFF : LAMP_PLUGGED;
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool stop = in->stop_btn_a != 0;
    /* 정지가 눌린 동안은 요청이 없는 것으로 보므로, 시작을 누른 채 정지를 떼면 시작 신호가 된다 */
    const bool start_ask = in->start_btn_a != 0 && !stop;
    const bool start_press = start_ask && !start_seen;
    const session_t prev = session;

    /* 집 전류 (CHG-038, 039). 이상값으로는 계산하지 않는다 */
    const bool load_ok = in->home_load_da >= 0 && in->home_load_da <= HOME_LOAD_MAX;
    if (load_ok) {
        home_last_da = in->home_load_da;
        home_bad_cnt = 0;
    } else {
        home_bad_cnt = count_up(home_bad_cnt, BAD_LIMIT + 1);
    }
    const int32_t limit_da =
        (in->home_limit_da < LIMIT_MIN_DA) ? LIMIT_SUBST_DA : in->home_limit_da;
    const int32_t room_da = limit_da - home_last_da; /* 음수일 수 있다 */
    const bool enough = room_da >= MIN_OFFER_DA;
    /* 마지막 정상값은 이미 충전 중일 때만 60초까지 쓴다 */
    const bool power_ok =
        enough && (load_ok || (prev == S_CHARGING && home_bad_cnt <= BAD_LIMIT));

    /* 과전류 시간 세기 (CHG-020) */
    if (session == S_CHARGING && in->meas_a_da > offered_da + OVER_MARGIN_DA) {
        over_cnt = count_up(over_cnt, OVER_LIMIT + 1);
    } else {
        over_cnt = 0;
    }

    /* 기다린 시간 세기 (CHG-025) */
    if (session == S_WAITING && !start_press) {
        wait_cnt = count_up(wait_cnt, WAIT_LIMIT + 1);
    } else {
        wait_cnt = 0;
    }

    /* 여유가 이어진 시간 세기 (CHG-033) */
    resume_cnt = (prev == S_PAUSED && load_ok && enough)
                     ? count_up(resume_cnt, RESUME_CYCLES) : 0;

    session = next_session(in->car_a, stop, start_press, power_ok);
    track_rests(in->car_a, prev);

    /* 줄일 때는 바로, 충전 중에 늘릴 때는 조금씩 (CHG-037) */
    if (session != S_CHARGING) {
        home_share_da = 0;
    } else if (prev != S_CHARGING) {
        home_share_da = room_da;
    } else {
        home_share_da = min_i32(room_da, home_share_da + RAMP_DA);
    }

    out->relay_a = (session == S_CHARGING) ? 1 : 0;               /* CHG-010 */
    out->offer_a_da = (session == S_CHARGING)
                          ? min_i32(in->cable_a_da, home_share_da) : 0; /* CHG-011~013, 034 */
    out->lamp_a = lamp_for(in->car_a);                            /* CHG-014~018, 035 */

    offered_da = out->offer_a_da;
    start_seen = start_ask;                                       /* CHG-019 */
}
