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
#define OVER_TICKS     50   /* 과전류가 이 시간(5초)을 넘겨 이어지면 끊는다 */
#define HOME_MAX_DA  1000   /* 집 전류 입력의 정상 범위 상한 */
#define WAIT_TICKS     600  /* 차가 이 시간(60초) 안에 준비되지 않으면 요청을 취소한다 */

typedef struct {
    uint8_t session;     /* 시작 버튼을 눌러 충전이 허락된 상태 */
    uint8_t started;     /* 이번 요청으로 전기를 준 적이 있음 */
    uint8_t done;        /* 다 찼음. 차를 뽑거나 다시 시작할 때까지 유지 */
    uint8_t start_prev;  /* 지난 주기의 시작 버튼 */
    uint8_t stop_prev;   /* 지난 주기의 정지 버튼 */
    uint8_t held_stop;   /* 시작 버튼을 누른 채 정지로 멈췄고, 시작을 아직 떼지 않음 */
    uint8_t over_ticks;  /* 과전류가 이어진 주기 수 */
    uint16_t wait_ticks; /* 차가 준비되기를 이어서 기다린 주기 수 */
    uint8_t offer_pos;   /* offers에 다음으로 쓸 자리 */
    int16_t offers[OVER_TICKS]; /* 최근 5초 동안 내보낸 전류 */
} conn_t;

static conn_t conn_a = { .start_prev = 1 };

void ctrl_init(void)
{
    /* 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것으로 치지 않는다. */
    conn_a = (conn_t){ .start_prev = 1 };
}

/* 집 전체 한도에서 다른 전기 제품 몫을 뺀, 차가 써도 되는 전류.
 * 입력이 정상 범위를 벗어나면 여유를 알 수 없으므로 없는 것으로 본다. */
static int32_t home_room(const ctrl_in_t *in)
{
    if (in->home_load_da < 0 || in->home_load_da > HOME_MAX_DA ||
        in->home_limit_da < 0 || in->home_limit_da > HOME_MAX_DA)
        return 0;
    return in->home_limit_da - in->home_load_da;
}

/* 이번 주기의 전류를 기록하고 최근 5초 중 가장 컸던 값을 돌려준다. */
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
    /* 시작을 누른 채 정지로 멈췄다면 정지를 떼는 순간도 시작을 누른 것으로 친다. */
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
        c->session = 0;     /* 같은 주기에 누른 시작보다 정지가 우선 */
    } else {
        if (c->session && in->car_a != CAR_CHARGE) {
            /* 충전하다 요구를 거두면 바로, 아직 준비가 안 된 차는 60초 뒤에 취소 */
            if (c->started || ++c->wait_ticks >= WAIT_TICKS)
                c->session = 0;
        }
        if (in->car_a == CAR_CHARGE)
            c->wait_ticks = 0;  /* 준비된 차가 전류 여유를 기다리는 시간은 세지 않는다 */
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

    /* 차가 알려 준 전류를 무시해 케이블이나 집 전체의 한도를 5초 넘게 넘기면 끊는다.
     * 집 한도에는 봐주는 폭이 없다. 다만 전류를 계속 줄여 가는 중이라 차가 조금 늦게
     * 따라오는 것은(최근 5초 안에 내준 값 이하) 무시한 것으로 치지 않는다. */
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
