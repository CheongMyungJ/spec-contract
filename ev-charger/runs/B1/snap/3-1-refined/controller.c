/* 충전 제어기. 기준 문서: requirements.md (주석의 R1~R10은 그 문서 3.1의 줄 번호)
 * 그 문서보다 나중에 확인된 신고가 우선한다:
 *   신고 1: 쉬는 동안 시작을 새로 누르면 충전 요청을 취소한다.
 *   신고 2: 1시간 안에 세 번째(이후 포함)로 쉬면, 쉬기 시작한 때부터 5분은 지나야 이어서 한다. */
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

#define LIMIT_MIN_DA      100   /* 이 범위를 벗어난 집 한도는 LIMIT_DEFAULT_DA로 본다 */
#define LIMIT_MAX_DA      1000
#define LIMIT_DEFAULT_DA  200
#define LOAD_MAX_DA       1000  /* 0~이 값이 정상. 벗어나면 센서 이상 */
#define LOAD_HOLD_TICKS   600   /* 센서 이상 때 마지막 정상값을 쓰는 시간, 60초 */
#define RESUME_COUNT      101   /* 여유가 연속 101번째 충분하면 정확히 10.0초 */
#define PAUSE_WINDOW_TICKS 36000 /* 쉰 횟수를 세는 구간, 1시간 */
#define PAUSE_LONG_TICKS  3000  /* 세 번째부터 적어도 쉬는 시간, 5분 */
#define SHARE_STEP_DA     1     /* 호출마다 0.1A = 1초에 1.0A */

typedef enum { ST_NONE, ST_WAIT, ST_CHARGE, ST_PAUSE } state_t;

static state_t s_state;
static int     s_prev_start;    /* 직전 호출의 시작 버튼 */
static int     s_rearm;         /* 정지를 떼면 다시 시작할 조건이 유지되는 중 */
static int32_t s_wait_ticks;    /* 대기를 시작한 호출부터 지난 호출 수 */
static int32_t s_over_count;    /* 허용 전류의 연속 초과 호출 수 */
static int32_t s_home_count;    /* 집 한도의 연속 초과 호출 수 */
static int32_t s_resume_count;  /* 쉬는 동안 여유가 충분했던 연속 호출 수 */
static int32_t s_pause_age;     /* 가장 최근에 쉬기 시작한 호출부터 지난 호출 수 */
static int32_t s_pause_age2;    /* 그 하나 앞의 쉼을 시작한 호출부터 지난 호출 수 */
static int     s_pause_long;    /* 이번 쉼은 5분을 채워야 한다 */
static int32_t s_offer_da;      /* 직전 호출에서 내보낸 허용 전류 */
static int32_t s_share_da;      /* 집 몫: 여유를 따라가되 천천히 올라가는 값 */
static int     s_load_known;    /* s_load_da를 써도 되는지 */
static int32_t s_load_da;       /* 마지막 정상 부하 */
static int32_t s_load_age;      /* 마지막 정상 부하부터 지난 호출 수 */

void ctrl_init(void)
{
    s_state = ST_NONE;
    s_prev_start = 1;           /* 전원이 들어올 때 눌려 있던 버튼은 새 누름이 아니다 */
    s_rearm = 0;
    s_wait_ticks = 0;
    s_over_count = 0;
    s_home_count = 0;
    s_resume_count = 0;
    s_pause_age = PAUSE_WINDOW_TICKS + 1;   /* 구간 밖 = 쉰 적 없음 */
    s_pause_age2 = PAUSE_WINDOW_TICKS + 1;
    s_pause_long = 0;
    s_offer_da = 0;
    s_share_da = 0;
    s_load_known = 0;
    s_load_da = 0;
    s_load_age = 0;
}

/* 마지막 정상 부하를 갱신하고, 차가 쓸 수 있는 여유를 구한다. 매 호출 한 번 부른다. */
static int32_t update_spare(const ctrl_in_t *in)
{
    int32_t limit = in->home_limit_da;

    if (limit < LIMIT_MIN_DA || limit > LIMIT_MAX_DA) {
        limit = LIMIT_DEFAULT_DA;
    }
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        s_load_known = 1;
        s_load_da = in->home_load_da;
        s_load_age = 0;
    } else if (s_load_known) {
        s_load_age++;
        if (s_load_age > LOAD_HOLD_TICKS) {
            s_load_known = 0;
        }
    }
    return s_load_known ? limit - s_load_da : 0;
}

/* 시작 처리. car_a는 1 또는 2다. */
static state_t begin(const ctrl_in_t *in, int32_t spare)
{
    if (in->car_a == CAR_NOT_READY) {
        return ST_WAIT;
    }
    if (in->cable_a_da < OFFER_MIN_DA) {
        return ST_NONE;
    }
    return (spare >= OFFER_MIN_DA) ? ST_CHARGE : ST_PAUSE;
}

/* 초과가 5초 넘게 이어졌으면 1. 매 호출 한 번 부른다. */
static int over_too_long(int32_t *count, int over)
{
    if (!over) {
        *count = 0;
        return 0;
    }
    (*count)++;
    return *count > OVER_ALLOWED;
}

/* 쉼을 시작한 때부터 지난 시간을 센다. 구간을 벗어나면 멈춘다. */
static void age_pauses(void)
{
    if (s_pause_age <= PAUSE_WINDOW_TICKS) {
        s_pause_age++;
    }
    if (s_pause_age2 <= PAUSE_WINDOW_TICKS) {
        s_pause_age2++;
    }
}

/* 새로 쉬기 시작한 호출에서 부른다. */
static void note_pause(void)
{
    s_pause_long = (s_pause_age2 <= PAUSE_WINDOW_TICKS);    /* 앞의 두 번이 모두 1시간 안 */
    s_pause_age2 = s_pause_age;
    s_pause_age = 0;
}

/* 쉬는 동안 여유가 10초 이어졌고, 필요하면 5분도 지났으면 1. 매 호출 한 번 부른다. */
static int resume_ready(int32_t spare)
{
    if (s_state != ST_PAUSE || spare < OFFER_MIN_DA) {
        s_resume_count = 0;
    } else if (s_resume_count < RESUME_COUNT) {
        s_resume_count++;
    }
    return s_resume_count >= RESUME_COUNT &&
           (!s_pause_long || s_pause_age >= PAUSE_LONG_TICKS);
}

static state_t next_state(const ctrl_in_t *in, int32_t spare, int start, int stop)
{
    const int pressed = start && !s_prev_start;
    const int charging = (s_state == ST_CHARGE);
    const int over_offer = over_too_long(&s_over_count,
        charging && in->meas_a_da > s_offer_da + OVER_MARGIN_DA);
    const int over_home = over_too_long(&s_home_count,
        charging && s_load_known && in->meas_a_da > spare);
    const int resume = resume_ready(spare);
    /* 시작을 계속 누르고 차가 계속 충전을 요구하는 동안만 유지된다 */
    const int rearm = s_rearm && start && in->car_a == CAR_REQUEST;

    s_rearm = 0;

    if (in->car_a != CAR_NOT_READY && in->car_a != CAR_REQUEST) {
        return ST_NONE;                                 /* R1, R2 */
    }
    if (charging && in->car_a == CAR_NOT_READY) {
        return ST_NONE;                                 /* R3 */
    }
    if ((charging || s_state == ST_PAUSE) && in->cable_a_da < OFFER_MIN_DA) {
        return ST_NONE;                                 /* R4 */
    }
    if (over_offer || over_home) {
        return ST_NONE;                                 /* R5 */
    }
    if (stop) {                                         /* R6 */
        s_rearm = charging ? (start && s_prev_start) : rearm;
        return ST_NONE;
    }
    if (charging) {                                     /* R7a */
        return (spare >= OFFER_MIN_DA) ? ST_CHARGE : ST_PAUSE;
    }
    if (s_state == ST_PAUSE) {                          /* R7b */
        if (pressed) {
            return ST_NONE;                             /* 신고 1 */
        }
        return (in->car_a == CAR_REQUEST && resume) ? ST_CHARGE : ST_PAUSE;
    }
    if (pressed || rearm) {                             /* R8 */
        s_wait_ticks = 0;
        return begin(in, spare);
    }
    if (s_state == ST_WAIT && s_wait_ticks < WAIT_MAX_TICKS) {
        s_wait_ticks++;                                 /* R9 */
        return begin(in, spare);
    }
    return ST_NONE;                                     /* R10 */
}

/* 충전 중 내보낼 전류. 집 몫을 갱신한다. */
static int32_t charge_offer(const ctrl_in_t *in, int32_t spare, int continuing)
{
    int32_t offer = OFFER_MAX_DA;

    if (continuing && spare > s_share_da) {
        s_share_da += SHARE_STEP_DA;
    } else {
        s_share_da = spare;                             /* 시작할 때와 줄일 때는 바로 */
    }
    if (offer > in->cable_a_da) {
        offer = in->cable_a_da;
    }
    if (offer > s_share_da) {
        offer = s_share_da;
    }
    return offer;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int start = (in->start_btn_a == 1);
    const int stop = (in->stop_btn_a != 0);             /* 이상한 값이면 끊는 쪽으로 */
    const int32_t spare = update_spare(in);
    const state_t prev_state = s_state;

    age_pauses();
    s_state = next_state(in, spare, start, stop);
    if (s_state == ST_PAUSE && prev_state != ST_PAUSE) {
        note_pause();
    }
    s_prev_start = start;

    out->relay_a = 0;
    out->offer_a_da = 0;
    if (s_state == ST_CHARGE) {
        out->relay_a = 1;
        out->offer_a_da = charge_offer(in, spare, prev_state == ST_CHARGE);
        out->lamp_a = LAMP_CHARGING;
    } else if (s_state == ST_WAIT || s_state == ST_PAUSE) {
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
