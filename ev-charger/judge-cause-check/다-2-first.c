#include "controller.h"
#define CAR_NONE 0
#define CAR_CHARGE 2
#define CAR_FULL 3
#define LAMP_OFF 0
#define LAMP_PLUGGED 1
#define LAMP_CHARGING 2
#define LAMP_DONE 3
#define LAMP_WAITING 4
#define OFFER_MIN_DA 60
#define OFFER_MAX_DA 320
#define OVER_MARGIN_DA 10
#define OVER_TICKS 50
#define HOME_MAX_DA 1000
#define WAIT_TICKS 600
typedef struct {
    uint8_t session;
    uint8_t started;
    uint8_t done;
    uint8_t start_prev;
    uint8_t stop_prev;
    uint8_t held_stop;
    uint8_t over_ticks;
    uint16_t wait_ticks;
    uint8_t offer_pos;
    int16_t offers[OVER_TICKS];
} conn_t;
static conn_t conn_a = { .start_prev = 1 };
void ctrl_init(void)
{
    conn_a = (conn_t){ .start_prev = 1 };
}
static int32_t home_room(const ctrl_in_t *in)
{
    if (in->home_load_da < 0 || in->home_load_da > HOME_MAX_DA ||
        in->home_limit_da < 0 || in->home_limit_da > HOME_MAX_DA)
        return 0;
    return in->home_limit_da - in->home_load_da;
}
static int32_t record_offer(conn_t *c, int32_t offer)
{
    int32_t peak = 0;
    uint8_t i;
    c->offers[c->offer_pos] = (int16_t)offer;
    c->offer_pos = (uint8_t)((c->offer_pos + 1) % OVER_TICKS);
    for (i = 0; i < OVER_TICKS; i++)
        if (c->offers[i] > peak)
            peak = c->offers[i];
    return peak;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_t *c = &conn_a;
    int32_t cable = in->cable_a_da < OFFER_MAX_DA ? in->cable_a_da : OFFER_MAX_DA;
    int32_t room = home_room(in);
    int32_t limit = cable < room ? cable : room;
    int32_t peak;
    uint8_t start = in->start_btn_a != 0;
    uint8_t stop = in->stop_btn_a != 0;
    uint8_t pressed;
    uint8_t charging;
    if (!start || in->car_a == CAR_NONE)
        c->held_stop = 0;
    pressed = start && (!c->start_prev || (c->held_stop && c->stop_prev && !stop));
    c->start_prev = start;
    c->stop_prev = stop;
    if (in->car_a == CAR_NONE) {
        c->session = 0;
        c->done = 0;
    } else if (in->car_a == CAR_FULL) {
        c->session = 0;
        c->done = 1;
    } else if (stop) {
        if (c->session && start)
            c->held_stop = 1;
        c->session = 0;
    } else {
        if (c->session && in->car_a != CAR_CHARGE) {
            if (c->started || ++c->wait_ticks >= WAIT_TICKS)
                c->session = 0;
        }
        if (in->car_a == CAR_CHARGE)
            c->wait_ticks = 0;
        if (pressed) {
            if (!c->session)
                c->started = 0;
            c->session = 1;
            c->done = 0;
            c->wait_ticks = 0;
        }
    }
    charging = c->session && in->car_a == CAR_CHARGE && limit >= OFFER_MIN_DA;
    if (charging)
        c->started = 1;
    peak = record_offer(c, charging ? limit : 0);
    if (charging && (in->meas_a_da > cable + OVER_MARGIN_DA || in->meas_a_da > room)) {
        if (c->over_ticks <= OVER_TICKS)
            c->over_ticks++;
        if (c->over_ticks > OVER_TICKS && in->meas_a_da > peak) {
            c->session = 0;
            charging = 0;
            c->over_ticks = 0;
        }
    } else {
        c->over_ticks = 0;
    }
    out->relay_a = charging;
    out->offer_a_da = charging ? limit : 0;
    if (in->car_a == CAR_NONE)
        out->lamp_a = LAMP_OFF;
    else if (charging)
        out->lamp_a = LAMP_CHARGING;
    else if (c->done)
        out->lamp_a = LAMP_DONE;
    else if (c->session)
        out->lamp_a = LAMP_WAITING;
    else
        out->lamp_a = LAMP_PLUGGED;
}
