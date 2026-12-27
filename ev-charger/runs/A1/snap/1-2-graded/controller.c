#include "controller.h"

#define CAR_NONE     0
#define CAR_CHARGE   2
#define CAR_FULL     3

#define LAMP_OFF      0
#define LAMP_PLUGGED  1
#define LAMP_CHARGING 2
#define LAMP_DONE     3
#define LAMP_WAITING  4

#define OFFER_MIN_DA  60    /* 이보다 낮으면 차가 제대로 충전하지 못한다 */
#define OFFER_MAX_DA  320   /* 출력 offer_a_da의 상한 */
#define OVER_MARGIN_DA 10   /* 측정 오차로 보고 봐주는 폭 */
#define OVER_TICKS     10   /* 과전류가 이만큼(1초) 이어지면 끊는다 */

typedef struct {
    uint8_t session;     /* 시작 버튼을 눌러 충전이 허락된 상태 */
    uint8_t done;        /* 다 찼음. 차를 뽑거나 다시 시작할 때까지 유지 */
    uint8_t start_prev;  /* 지난 주기의 시작 버튼 */
    uint8_t over_ticks;  /* 과전류가 이어진 주기 수 */
} conn_t;

static conn_t conn_a = { 0, 0, 1, 0 };

void ctrl_init(void)
{
    conn_a.session = 0;
    conn_a.done = 0;
    /* 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것으로 치지 않는다. */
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
        c->session = 0;     /* 같은 주기에 누른 시작보다 정지가 우선 */
    } else if (pressed) {
        c->session = 1;
        c->done = 0;
    }

    charging = c->session && in->car_a == CAR_CHARGE && limit >= OFFER_MIN_DA;

    /* 차가 알려 준 한도를 무시하고 케이블이 버티는 값보다 많이 쓰면 끊는다. */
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
