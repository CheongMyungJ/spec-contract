/* 충전 제어기. 기준 문서: requirements.md (주석의 R1~R10은 그 문서 3.1의 줄 번호) */
#include "controller.h"

#define CAR_NOT_READY     1
#define CAR_REQUEST       2
#define CAR_FULL          3

#define LAMP_OFF          0
#define LAMP_PLUGGED      1
#define LAMP_CHARGING     2
#define LAMP_DONE         3
#define LAMP_WAITING      4

#define OFFER_MIN_DA      60    /* 6A */
#define OFFER_MAX_DA      320   /* 32A */
#define OVER_MARGIN_DA    10    /* 1.0A */
#define OVER_ALLOWED      51    /* 연속 초과 51번째가 정확히 5.0초. 그다음에 끊는다 */
#define WAIT_MAX_TICKS    600   /* 60초 */

typedef enum { ST_NONE, ST_WAIT, ST_CHARGE } state_t;

static state_t s_state;
static int     s_prev_start;    /* 직전 호출의 시작 버튼 */
static int     s_rearm;         /* 정지를 떼면 다시 시작할 조건이 유지되는 중 */
static int32_t s_wait_ticks;    /* 대기를 시작한 호출부터 지난 호출 수 */
static int32_t s_over_count;    /* 연속 초과 호출 수 */
static int32_t s_offer_da;      /* 직전 호출에서 내보낸 허용 전류 */

void ctrl_init(void)
{
    s_state = ST_NONE;
    s_prev_start = 1;           /* 전원이 들어올 때 눌려 있던 버튼은 새 누름이 아니다 */
    s_rearm = 0;
    s_wait_ticks = 0;
    s_over_count = 0;
    s_offer_da = 0;
}

/* 시작 처리. car_a는 1 또는 2다. */
static state_t begin(const ctrl_in_t *in)
{
    if (in->car_a == CAR_NOT_READY) {
        return ST_WAIT;
    }
    return (in->cable_a_da >= OFFER_MIN_DA) ? ST_CHARGE : ST_NONE;
}

/* 과전류가 5초 넘게 이어졌으면 1. 매 호출 한 번 부른다. */
static int overcurrent(const ctrl_in_t *in)
{
    if (s_state != ST_CHARGE || in->meas_a_da <= s_offer_da + OVER_MARGIN_DA) {
        s_over_count = 0;
        return 0;
    }
    s_over_count++;
    return s_over_count > OVER_ALLOWED;
}

static state_t next_state(const ctrl_in_t *in, int start, int stop)
{
    const int pressed = start && !s_prev_start;
    const int over = overcurrent(in);
    /* 시작을 계속 누르고 차가 계속 충전을 요구하는 동안만 유지된다 */
    const int rearm = s_rearm && start && in->car_a == CAR_REQUEST;

    s_rearm = 0;

    if (in->car_a != CAR_NOT_READY && in->car_a != CAR_REQUEST) {
        return ST_NONE;                                 /* R1, R2 */
    }
    if (s_state == ST_CHARGE &&
        (in->car_a == CAR_NOT_READY || in->cable_a_da < OFFER_MIN_DA || over)) {
        return ST_NONE;                                 /* R3, R4, R5 */
    }
    if (stop) {                                         /* R6 */
        s_rearm = (s_state == ST_CHARGE) ? (start && s_prev_start) : rearm;
        return ST_NONE;
    }
    if (s_state == ST_CHARGE) {
        return ST_CHARGE;                               /* R7 */
    }
    if (pressed || rearm) {                             /* R8 */
        s_wait_ticks = 0;
        return begin(in);
    }
    if (s_state == ST_WAIT && s_wait_ticks < WAIT_MAX_TICKS) {
        s_wait_ticks++;                                 /* R9 */
        return begin(in);
    }
    return ST_NONE;                                     /* R10 */
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int start = (in->start_btn_a == 1);
    const int stop = (in->stop_btn_a != 0);             /* 이상한 값이면 끊는 쪽으로 */

    s_state = next_state(in, start, stop);
    s_prev_start = start;

    out->relay_a = 0;
    out->offer_a_da = 0;
    if (s_state == ST_CHARGE) {
        out->relay_a = 1;
        out->offer_a_da = (in->cable_a_da < OFFER_MAX_DA) ? in->cable_a_da : OFFER_MAX_DA;
        out->lamp_a = LAMP_CHARGING;
    } else if (s_state == ST_WAIT) {
        out->lamp_a = LAMP_WAITING;
    } else if (in->car_a == CAR_FULL) {
        out->lamp_a = LAMP_DONE;
    } else if (in->car_a == CAR_NOT_READY || in->car_a == CAR_REQUEST) {
        out->lamp_a = LAMP_PLUGGED;
    } else {
        out->lamp_a = LAMP_OFF;
    }
    s_offer_da = out->offer_a_da;
}
