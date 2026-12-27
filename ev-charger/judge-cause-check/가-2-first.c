#include "controller.h"
#define CAR_NOT_READY 1
#define CAR_REQUEST 2
#define CAR_FULL 3
#define LAMP_OFF 0
#define LAMP_PLUGGED 1
#define LAMP_CHARGING 2
#define LAMP_DONE 3
#define LAMP_WAITING 4
#define OFFER_MIN_DA 60
#define OFFER_MAX_DA 320
#define OVER_MARGIN_DA 10
#define OVER_ALLOWED 51
#define WAIT_MAX_TICKS 600
#define LIMIT_MIN_DA 100
#define LIMIT_MAX_DA 1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MAX_DA 1000
#define LOAD_HOLD_TICKS 600
#define RESUME_COUNT 101
#define SHARE_STEP_DA 1
typedef enum { ST_NONE, ST_WAIT, ST_CHARGE, ST_PAUSE } state_t;
static state_t s_state;
static int s_prev_start;
static int s_rearm;
static int32_t s_wait_ticks;
static int32_t s_over_count;
static int32_t s_home_count;
static int32_t s_resume_count;
static int32_t s_offer_da;
static int32_t s_share_da;
static int s_load_known;
static int32_t s_load_da;
static int32_t s_load_age;
void ctrl_init(void)
{
    s_state = ST_NONE;
    s_prev_start = 1;
    s_rearm = 0;
    s_wait_ticks = 0;
    s_over_count = 0;
    s_home_count = 0;
    s_resume_count = 0;
    s_offer_da = 0;
    s_share_da = 0;
    s_load_known = 0;
    s_load_da = 0;
    s_load_age = 0;
}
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
static int over_too_long(int32_t *count, int over)
{
    if (!over) {
        *count = 0;
        return 0;
    }
    (*count)++;
    return *count > OVER_ALLOWED;
}
static int resume_ready(int32_t spare)
{
    if (s_state != ST_PAUSE || spare < OFFER_MIN_DA) {
        s_resume_count = 0;
    } else if (s_resume_count < RESUME_COUNT) {
        s_resume_count++;
    }
    return s_resume_count >= RESUME_COUNT;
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
    const int rearm = s_rearm && start && in->car_a == CAR_REQUEST;
    s_rearm = 0;
    if (in->car_a != CAR_NOT_READY && in->car_a != CAR_REQUEST) {
        return ST_NONE;
    }
    if (charging && in->car_a == CAR_NOT_READY) {
        return ST_NONE;
    }
    if ((charging || s_state == ST_PAUSE) && in->cable_a_da < OFFER_MIN_DA) {
        return ST_NONE;
    }
    if (over_offer || over_home) {
        return ST_NONE;
    }
    if (stop) {
        s_rearm = charging ? (start && s_prev_start) : rearm;
        return ST_NONE;
    }
    if (charging) {
        return (spare >= OFFER_MIN_DA) ? ST_CHARGE : ST_PAUSE;
    }
    if (s_state == ST_PAUSE) {
        return (in->car_a == CAR_REQUEST && resume) ? ST_CHARGE : ST_PAUSE;
    }
    if (pressed || rearm) {
        s_wait_ticks = 0;
        return begin(in, spare);
    }
    if (s_state == ST_WAIT && s_wait_ticks < WAIT_MAX_TICKS) {
        s_wait_ticks++;
        return begin(in, spare);
    }
    return ST_NONE;
}
static int32_t charge_offer(const ctrl_in_t *in, int32_t spare, int continuing)
{
    int32_t offer = OFFER_MAX_DA;
    if (continuing && spare > s_share_da) {
        s_share_da += SHARE_STEP_DA;
    } else {
        s_share_da = spare;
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
    const int stop = (in->stop_btn_a != 0);
    const int32_t spare = update_spare(in);
    const int was_charging = (s_state == ST_CHARGE);
    s_state = next_state(in, spare, start, stop);
    s_prev_start = start;
    out->relay_a = 0;
    out->offer_a_da = 0;
    if (s_state == ST_CHARGE) {
        out->relay_a = 1;
        out->offer_a_da = charge_offer(in, spare, was_charging);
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
