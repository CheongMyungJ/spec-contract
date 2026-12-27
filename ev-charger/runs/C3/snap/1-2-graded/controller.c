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

typedef enum { S_IDLE, S_WAITING, S_CHARGING, S_DONE } session_t;

static session_t session;
static bool      start_seen; /* 직전 주기에 시작 요청이 있었는지 */
static int32_t   over_cnt;   /* 과전류가 이어진 주기 수 */
static int32_t   wait_cnt;   /* 마지막 시작 신호부터 지난 주기 수 */
static int32_t   offered_da; /* 직전 주기에 차에 내준 전류 */

void ctrl_init(void)
{
    session = S_IDLE;
    start_seen = true; /* 전원이 들어올 때 이미 눌려 있는 버튼은 시작이 아니다 (CHG-019) */
    over_cnt = 0;
    wait_cnt = 0;
    offered_da = 0;
}

static session_t next_session(int32_t car, bool stop, bool start_press)
{
    const bool overcut = over_cnt > OVER_LIMIT;

    if (car == CAR_FULL) {
        return S_DONE;                                   /* CHG-005 */
    }
    if ((car != CAR_NOT_READY && car != CAR_REQUEST) || stop) {
        return S_IDLE;                                   /* CHG-006, 007 */
    }
    if (start_press) {                                   /* CHG-001, 002 */
        return (car == CAR_REQUEST && !overcut) ? S_CHARGING : S_WAITING;
    }
    if (session == S_WAITING && wait_cnt <= WAIT_LIMIT) { /* CHG-003, 004, 024 */
        return (car == CAR_REQUEST) ? S_CHARGING : S_WAITING;
    }
    if (session == S_CHARGING && car == CAR_REQUEST && !overcut) {
        return S_CHARGING;                               /* CHG-008, 022, 023 */
    }
    return S_IDLE;                                       /* CHG-009 */
}

static int32_t lamp_for(int32_t car)
{
    switch (session) {
    case S_CHARGING: return LAMP_CHARGING;
    case S_WAITING:  return LAMP_WAITING;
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

    /* 과전류 시간 세기 (CHG-020) */
    if (session == S_CHARGING && in->meas_a_da > offered_da + OVER_MARGIN_DA) {
        if (over_cnt <= OVER_LIMIT) {
            over_cnt++;
        }
    } else {
        over_cnt = 0;
    }

    /* 기다린 시간 세기 (CHG-025) */
    if (session == S_WAITING && !start_press) {
        if (wait_cnt <= WAIT_LIMIT) {
            wait_cnt++;
        }
    } else {
        wait_cnt = 0;
    }

    session = next_session(in->car_a, stop, start_press);

    out->relay_a = (session == S_CHARGING) ? 1 : 0;               /* CHG-010 */
    out->offer_a_da = (session == S_CHARGING) ? in->cable_a_da : 0; /* CHG-011~013 */
    out->lamp_a = lamp_for(in->car_a);                            /* CHG-014~018 */

    offered_da = out->offer_a_da;
    start_seen = start_ask;                                       /* CHG-019 */
}
