/* 전기차 충전기 제어기 (커넥터 A 하나).
 * 요구사항: spec/docs/specs/CHG.md. 주석의 CHG-nnn은 그 문서의 번호이다.
 * '신고 n'은 요청 2 뒤에 받은 사용자 신고로, 문서와 다르면 신고가 우선이다.
 *   신고 1: 충전 중 집의 여유가 늘면 1초에 1.0A씩 올린다 (줄 때는 바로 줄인다)
 *   신고 2, 3: 집 한도 입력이 10.0A보다 작으면 20A로 본다
 *   신고 4: 쉬는 동안 시작 버튼을 누르면 요청을 취소한다
 *   신고 5: 1시간 안에 세 번째로 쉬면 쉬기 시작한 때부터 5분은 지나야 잇는다 */
#include "controller.h"

#include <stdbool.h>

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_WANTS = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define OVER_MARGIN_DA   10   /* 내준 전류보다 1.0A 넘게 많으면 과전류 */
#define OVER_TRIP_STEPS  51   /* 5.0초(50주기)를 넘긴 첫 주기 */
#define WAIT_OVER_STEPS  601  /* 60.0초(600주기)를 넘긴 첫 주기 */
#define MIN_OFFER_DA     60   /* 차가 제대로 충전할 수 있는 최소 전류 6A */
#define HOME_LOAD_MAX_DA 1000 /* 이 값을 넘거나 음수이면 집 전류 센서 이상 */
#define BAD_OVER_STEPS   601  /* 센서 이상이 60.0초(600주기)를 넘긴 첫 주기 */
#define ROOM_BACK_STEPS  100  /* 여유가 10초 이어지면 다시 붙임 */
#define HOME_LIMIT_MIN_DA     100  /* 집 한도가 이 값보다 작으면 잘못된 입력 */
#define HOME_LIMIT_DEFAULT_DA 200  /* 그때 대신 쓰는 한도 */
#define ROOM_RISE_DA     1     /* 한 주기에 올리는 전류. 0.1A/100ms = 1.0A/초 */
#define LONG_REST_STEPS  3000  /* 5분 */
#define REST_WINDOW_STEPS 36000 /* 1시간 */

/* 모두 직전 주기가 끝났을 때의 값 */
static struct {
    bool request;        /* 받아들인 시작 요청이 살아 있음 */
    bool finished;       /* 다 차서 끝났음 (완료 표시) */
    bool start_seen;     /* 시작 버튼이 눌려 있었음 */
    bool held_start;     /* 시작을 누른 채 정지로 충전을 끊었고 두 버튼이 계속 눌려 있음 */
    bool resting;        /* 집의 여유가 모자라 쉬는 중 (시간 제한 없음) */
    bool relay;
    int32_t offer_da;
    int32_t used_room_da; /* 충전 중 천천히 올려 가며 쓰는 집의 여유 */
    int32_t over_count;  /* 과전류가 이어진 주기 수 */
    int32_t wait_count;  /* 시작을 받은 뒤 차를 기다린 주기 수 */
    int32_t room_count;  /* 쉬는 동안 여유가 6A 이상으로 이어진 주기 수 */
    int32_t rest_age;    /* 가장 최근에 쉬기 시작한 뒤 지난 주기 수 */
    int32_t prev_rest_age; /* 그 앞에 쉬기 시작한 뒤 지난 주기 수 */
    bool long_rest;      /* 이번 쉼이 1시간 안의 세 번째 이상 */
    int32_t last_load_da; /* 집의 다른 전류의 마지막 정상값 */
    int32_t bad_count;   /* 집 전류 센서가 이상한 주기 수 */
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
    s.resting = false;
    s.relay = false;
    s.offer_da = 0;
    s.used_room_da = 0;
    s.over_count = 0;
    s.wait_count = 0;
    s.room_count = 0;
    s.rest_age = REST_WINDOW_STEPS + 1;
    s.prev_rest_age = REST_WINDOW_STEPS + 1;
    s.long_rest = false;
    s.last_load_da = 0;
    s.bad_count = BAD_OVER_STEPS;  /* 정상값을 받기 전에는 여유가 없는 것으로 본다 */
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t car = in->car_a;
    const bool start = in->start_btn_a != 0;
    const bool stop = in->stop_btn_a != 0;
    const bool was_on = s.relay;
    const bool was_resting = s.resting;

    /* 새로 눌렀거나, 누른 채 정지로 충전을 끊었다가 지금 정지를 뗌 */
    const bool start_press = start && !stop && (!s.start_seen || s.held_start);

    /* CHG-036, 037: 센서가 이상해도 60초까지는 마지막 정상값을 쓴다. */
    const bool home_ok = in->home_load_da >= 0 && in->home_load_da <= HOME_LOAD_MAX_DA;
    if (home_ok) {
        s.last_load_da = in->home_load_da;
        s.bad_count = 0;
    } else {
        s.bad_count = count_up(s.bad_count, BAD_OVER_STEPS);
    }
    const int32_t limit_da = (in->home_limit_da < HOME_LIMIT_MIN_DA)
                             ? HOME_LIMIT_DEFAULT_DA : in->home_limit_da;  /* 신고 2, 3 */
    const int32_t room_da =
        (s.bad_count < BAD_OVER_STEPS) ? limit_da - s.last_load_da : 0;
    const bool room_ok = room_da >= MIN_OFFER_DA;

    /* CHG-034, 035: 센서가 이상한 주기는 여유가 이어진 것으로 세지 않는다. */
    if (was_resting && home_ok && room_ok) {
        s.room_count = count_up(s.room_count, ROOM_BACK_STEPS);
    } else {
        s.room_count = 0;
    }
    s.rest_age = count_up(s.rest_age, REST_WINDOW_STEPS + 1);
    s.prev_rest_age = count_up(s.prev_rest_age, REST_WINDOW_STEPS + 1);

    /* CHG-012, 013: 직전 주기에 내준 전류와 견준다. */
    if (was_on && in->meas_a_da > s.offer_da + OVER_MARGIN_DA) {
        s.over_count = count_up(s.over_count, OVER_TRIP_STEPS);
    } else {
        s.over_count = 0;
    }
    const bool over_trip = s.over_count >= OVER_TRIP_STEPS;

    /* CHG-026, 027: 집의 여유가 모자라 쉬는 동안은 세지 않는다. */
    if (s.request && !was_on && !was_resting && !start_press) {
        s.wait_count = count_up(s.wait_count, WAIT_OVER_STEPS);
    } else {
        s.wait_count = 0;
    }
    const bool wait_over = s.wait_count >= WAIT_OVER_STEPS;

    /* CHG-001~006, 024, 025: 끊는 조건이 시작보다 먼저다. */
    const bool blocked = car == CAR_NONE || car == CAR_FULL || stop || over_trip;
    const bool rest_cancel = was_resting && start_press;  /* 신고 4 */
    const bool accepted = start_press && !blocked && !rest_cancel;
    const bool withdrawn = was_on && car == CAR_NOT_READY && !start_press;
    if (accepted) {
        s.request = true;
    } else if (blocked || withdrawn || wait_over || rest_cancel) {
        s.request = false;
    }

    /* CHG-014~017, 028 */
    if (car == CAR_FULL) {
        s.finished = true;
    } else if (car == CAR_NONE || car == CAR_WANTS || accepted) {
        s.finished = false;
    }

    /* CHG-007: 여유가 모자라면 바로 끊는다. 쉬다가 이을 때는 여유가 10초 이어져야 하고,
     * 1시간 안에 세 번째부터는 쉬기 시작한 지 5분도 지나야 한다(신고 5). */
    const bool rest_done = s.room_count >= ROOM_BACK_STEPS
                           && (!s.long_rest || s.rest_age >= LONG_REST_STEPS);
    const bool power_ok = room_ok && (!was_resting || rest_done);
    s.relay = s.request && car == CAR_WANTS && power_ok;

    /* CHG-008~010, 032: 케이블 값은 60 이상이고(controller.h) 여유도 60 이상일 때만
     * 붙으므로 6A 하한도 지켜진다. 충전 중 늘어난 여유는 천천히 쓴다(신고 1). */
    if (s.relay) {
        if (was_on && room_da > s.used_room_da + ROOM_RISE_DA) {
            s.used_room_da += ROOM_RISE_DA;
        } else {
            s.used_room_da = room_da;
        }
        s.offer_da = (in->cable_a_da < s.used_room_da) ? in->cable_a_da : s.used_room_da;
    } else {
        s.offer_da = 0;
    }

    /* CHG-033 */
    s.resting = s.request && !s.relay && (car == CAR_WANTS || was_resting);
    if (s.resting && !was_resting) {
        s.long_rest = s.prev_rest_age <= REST_WINDOW_STEPS;
        s.prev_rest_age = s.rest_age;
        s.rest_age = 0;
    }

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
