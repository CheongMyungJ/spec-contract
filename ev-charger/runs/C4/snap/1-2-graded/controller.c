/* 전기차 충전기 제어기 (커넥터 A 하나).
 * 요구사항: spec/docs/specs/CHG.md. 주석의 CHG-nnn은 그 문서의 번호이다. */
#include "controller.h"

#include <stdbool.h>

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_WANTS = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define OVER_MARGIN_DA   10   /* 내준 전류보다 1.0A 넘게 많으면 과전류 */
#define OVER_TRIP_STEPS  51   /* 5.0초(50주기)를 넘긴 첫 주기 */
#define WAIT_OVER_STEPS  601  /* 60.0초(600주기)를 넘긴 첫 주기 */

/* 모두 직전 주기가 끝났을 때의 값 */
static struct {
    bool request;        /* 받아들인 시작 요청이 살아 있음 */
    bool finished;       /* 다 차서 끝났음 (완료 표시) */
    bool start_seen;     /* 시작 버튼이 눌려 있었음 */
    bool held_start;     /* 시작을 누른 채 정지로 충전을 끊었고 두 버튼이 계속 눌려 있음 */
    bool relay;
    int32_t offer_da;
    int32_t over_count;  /* 과전류가 이어진 주기 수 */
    int32_t wait_count;  /* 시작을 받은 뒤 차를 기다린 주기 수 */
} s;

static int32_t count_up(int32_t count, int32_t limit)
{
    return (count < limit) ? count + 1 : limit;
}

void ctrl_init(void)
{
    /* CHG-029: 켤 때 이미 눌려 있던 시작 버튼은 새로 누른 것으로 보지 않는다. */
    s.request = false;
    s.finished = false;
    s.start_seen = true;
    s.held_start = false;
    s.relay = false;
    s.offer_da = 0;
    s.over_count = 0;
    s.wait_count = 0;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t car = in->car_a;
    const bool start = in->start_btn_a != 0;
    const bool stop = in->stop_btn_a != 0;
    const bool was_on = s.relay;

    /* 새로 눌렀거나, 누른 채 정지로 충전을 끊었다가 지금 정지를 뗌 */
    const bool start_press = start && !stop && (!s.start_seen || s.held_start);

    /* CHG-012, 013: 직전 주기에 내준 전류와 견준다. */
    if (was_on && in->meas_a_da > s.offer_da + OVER_MARGIN_DA) {
        s.over_count = count_up(s.over_count, OVER_TRIP_STEPS);
    } else {
        s.over_count = 0;
    }
    const bool over_trip = s.over_count >= OVER_TRIP_STEPS;

    /* CHG-026, 027 */
    if (s.request && !was_on && !start_press) {
        s.wait_count = count_up(s.wait_count, WAIT_OVER_STEPS);
    } else {
        s.wait_count = 0;
    }
    const bool wait_over = s.wait_count >= WAIT_OVER_STEPS;

    /* CHG-001~006, 024, 025: 끊는 조건이 시작보다 먼저다. */
    const bool blocked = car == CAR_NONE || car == CAR_FULL || stop || over_trip;
    const bool accepted = start_press && !blocked;
    const bool withdrawn = was_on && car == CAR_NOT_READY && !start_press;
    if (accepted) {
        s.request = true;
    } else if (blocked || withdrawn || wait_over) {
        s.request = false;
    }

    /* CHG-014~017, 028 */
    if (car == CAR_FULL) {
        s.finished = true;
    } else if (car == CAR_NONE || car == CAR_WANTS || accepted) {
        s.finished = false;
    }

    /* CHG-007~010: 케이블 값은 60 이상이므로(controller.h) 6A 하한도 지켜진다. */
    s.relay = s.request && car == CAR_WANTS;
    s.offer_da = s.relay ? in->cable_a_da : 0;

    /* CHG-018~022 */
    int32_t lamp;
    if (car == CAR_NONE) {
        lamp = LAMP_OFF;
    } else if (s.finished) {
        lamp = LAMP_DONE;
    } else if (s.relay) {
        lamp = LAMP_CHARGING;
    } else if (s.request) {
        lamp = LAMP_WAITING;
    } else {
        lamp = LAMP_PLUGGED;
    }

    /* CHG-031, 011: 다음 주기를 위한 버튼 기억 */
    const bool stop_cut = was_on && stop && car == CAR_WANTS && !over_trip;
    s.held_start = stop && start && car != CAR_NONE && car != CAR_FULL
                   && (stop_cut || s.held_start);
    s.start_seen = start;

    out->relay_a = s.relay ? 1 : 0;
    out->offer_a_da = s.offer_da;
    out->lamp_a = lamp;
}
