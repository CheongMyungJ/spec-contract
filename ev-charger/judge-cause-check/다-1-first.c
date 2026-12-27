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
#define OVER_TICKS 10
typedef struct {
    uint8_t session;
    uint8_t done;
    uint8_t start_prev;
    uint8_t over_ticks;
} conn_t;
static conn_t conn_a = { 0, 0, 1, 0 };
void ctrl_init(void)
{
    conn_a.session = 0;
    conn_a.done = 0;
    conn_a.start_prev = 1;
    conn_a.over_ticks = 0;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_t *c = &conn_a;
    int32_t limit = in->cable_a_da < OFFER_MAX_DA ? in->cable_a_da : OFFER_MAX_DA;
    uint8_t start = in->start_btn_a != 0;
    uint8_t pressed = start && !c->start_prev;
    uint8_t charging;
    c->start_prev = start;
    if (in->car_a == CAR_NONE) {
        c->session = 0;
        c->done = 0;
    } else if (in->car_a == CAR_FULL) {
        c->session = 0;
        c->done = 1;
    } else if (in->stop_btn_a != 0) {
        c->session = 0;
    } else if (pressed) {
        c->session = 1;
        c->done = 0;
    }
    charging = c->session && in->car_a == CAR_CHARGE && limit >= OFFER_MIN_DA;
    if (charging && in->meas_a_da > limit + OVER_MARGIN_DA) {
        if (++c->over_ticks >= OVER_TICKS) {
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
