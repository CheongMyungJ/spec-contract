/* 무작위 입력으로 돌리며 매 주기 spec/의 모든 계약과 성질을 대조한다.
   안쪽 저장값도 보려고 controller.c를 그대로 끼워 넣는다 */
#include "../controller.c"
#include <stdio.h>
#include <stdlib.h>

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define FDIV(a, b) ((a) >= 0 ? (a) / (b) : -((-(a) + (b) - 1) / (b)))
#include "contracts.inc"

static uint64_t seed;
static uint32_t rnd(uint32_t n)
{
    seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
    return (uint32_t)(seed >> 20) % n;
}
static bool one_in(uint32_t n) { return rnd(n) == 0; }

static void snapshot(const ctrl_in_t *in, const ctrl_out_t *out)
{
#define IN(f) cur.f = in->f;
#define BOTH(M) M(a) M(b)
#define PER(x) IN(car_##x) IN(start_btn_##x) IN(stop_btn_##x) IN(cable_##x##_da) IN(meas_##x##_da) \
    IN(sched_on_##x) IN(sched_start_##x##_min) IN(sched_end_##x##_min) \
    cur.relay_##x = out->relay_##x; cur.offer_##x##_da = out->offer_##x##_da; \
    cur.lamp_##x = out->lamp_##x; cur.session_##x = conn_##x.session; \
    cur.start_seen_##x = conn_##x.start_seen; cur.over_cnt_##x = conn_##x.over_cnt; \
    cur.wait_cnt_##x = conn_##x.wait_cnt; cur.join_cnt_##x = conn_##x.join_cnt; \
    cur.hold_cnt_##x = conn_##x.hold_cnt; cur.resume_cnt_##x = conn_##x.resume_cnt; \
    cur.follow_##x##_da = conn_##x.follow_da; cur.rest_age1_##x = conn_##x.rest_age1; \
    cur.rest_age2_##x = conn_##x.rest_age2; cur.long_rest_##x = conn_##x.long_rest; \
    cur.was_full_##x = conn_##x.was_full; cur.sched_spent_##x = conn_##x.sched_spent; \
    cur.sched_prev_##x = conn_##x.sched_prev; cur.sched_ready_##x = conn_##x.sched_ready; \
    cur.user_##x = out->user_##x; cur.lock_##x = out->lock_##x; \
    cur.auth_cnt_##x = conn_##x.auth_cnt; cur.booked_##x = conn_##x.booked; \
    cur.self_stop_##x = conn_##x.self_stop; cur.tap_age_##x = conn_##x.tap_age; \
    IN(leak_##x) IN(temp_##x##_dc) \
    cur.fault_##x = out->fault_##x; cur.need_reset_##x = out->need_reset_##x; \
    cur.fault_cnt_##x = conn_##x.fault_cnt; cur.safe_cnt_##x = conn_##x.safe_cnt; \
    cur.fault_rest_##x = conn_##x.fault_rest; cur.sched_miss_##x = conn_##x.sched_miss; \
    cur.hot_##x = conn_##x.hot; cur.heat_lim_##x##_da = conn_##x.heat_lim_da;
    BOTH(PER)
    IN(home_limit_da) IN(home_load_da) IN(clock_min) IN(card_id) IN(reset_btn)
    cur.reset_seen = reset_seen;
    cur.card_msg = out->card_msg;
    cur.card_seen = reader.seen;
    cur.msg_cnt = reader.msg_cnt;
    cur.pend_card = reader.pend;
    cur.pend_cnt = reader.pend_cnt;
    cur.home_last_da = home_last_da;
    cur.home_bad_cnt = home_bad_cnt;
    cur.home_share_da = home_share_da;
}

static int32_t pick_meas(int32_t offer)
{
    switch (rnd(8)) {
    case 0: return (int32_t)rnd(401);
    case 1: return MIN(offer + 10, 400);
    case 2: return MIN(offer + 11, 400);
    case 3: return 60;
    default: return offer - (offer > 0 ? (int32_t)rnd(2) : 0);
    }
}
static int32_t pick_car(void)
{
    static const int32_t v[] = { 0, 1, 1, 2, 2, 2, 2, 2, 3 };
    return v[rnd(9)];
}
static int32_t pick_load(int32_t limit)
{
    const int32_t use = limit < 100 ? 200 : limit;
    int32_t v;
    switch (rnd(8)) {
    case 0: return -1;
    case 1: return one_in(2) ? INT32_MIN : INT32_MAX;
    case 2: v = use - 60; break;
    case 3: v = use - 59; break;
    case 4: v = use - 120 + (int32_t)rnd(2); break;
    case 5: return (int32_t)rnd(1002);
    default: v = (int32_t)rnd((uint32_t)use); break;
    }
    return MAX(v, 0);
}
/* 주인 카드, 몇 장뿐인 등록된 카드, 등록되지 않은 카드 */
static int32_t pick_card(const ctrl_out_t *out)
{
    static const int32_t v[] = { 1, 5, 6, 7, 50, 51, 98, 99 };
    switch (rnd(4)) {
    case 0: return out->user_a;
    case 1: return out->user_b;
    default: return v[rnd(8)];
    }
}
/* 경계 앞뒤의 온도. 식은 값이 잦다 */
static int32_t pick_temp(void)
{
    static const int32_t v[] = { 250, 250, 749, 750, 751, 800, 801, 850, 900, 901, -400, 1500 };
    return v[rnd(12)];
}
static int32_t pick_cable(void) { return one_in(2) ? 320 : 60 + (int32_t)rnd(261); }

/* 다 찼던 차가 충전 중인 상대 옆에서 차례를 기다리다가 둘이 함께 쉬었다 잇는 드문 일을 되풀이한다 */
static void force_refill(ctrl_in_t *in, long i)
{
    const long t = i % 3000;
    const bool on_a = i / 3000 % 2 == 0;
    const int32_t car = t >= 100 && t < 400 ? 3 : 2;

    in->car_a = on_a ? car : 2;
    in->car_b = on_a ? 2 : car;
    in->start_btn_a = t == (on_a ? 500 : 150);
    in->start_btn_b = t == (on_a ? 150 : 500);
    in->stop_btn_a = in->stop_btn_b = in->sched_on_a = in->sched_on_b = 0;
    in->home_limit_da = 400;
    in->home_load_da = t >= 700 && t < 750 ? 400 : 0;
    in->meas_a_da = in->meas_b_da = 0;
}

int main(int argc, char **argv)
{
    /* 실행 번호 [from, to). 번호가 씨앗이라 나눠 돌려도 결과가 같다 */
    const long from = argc > 2 ? atol(argv[1]) : 0, to = argc > 2 ? atol(argv[2]) : 2000;
    long steps = 0;

    for (long e = from; e < to; e++) {
        static const uint32_t RATE[] = { 3, 20, 200, 2000, 20000 };
        ctrl_in_t in = { 0 };
        ctrl_out_t out = { 0 };
        /* 입력 종류마다 바뀌는 잦기를 따로 골라 짧은 일과 10분, 1시간짜리 일을 모두 만든다 */
        seed = 0x9E3779B97F4A7C15u * (uint64_t)(e + 1);
        const uint32_t r_car = RATE[rnd(5)], r_btn = RATE[rnd(5)], r_stop = RATE[1 + rnd(4)];
        const uint32_t r_load = RATE[rnd(5)], r_meas = RATE[rnd(5)], r_clk = RATE[1 + rnd(4)];
        const uint32_t r_cfg = RATE[2 + rnd(3)];
        const uint32_t r_card = RATE[rnd(5)], r_lift = one_in(2) ? 3 : 200;
        /* 고장과 온도는 절반의 판에서만. 고장은 짧게도 길게도 이어진다 */
        const bool refill = e % 50 == 0;
        const bool harsh = !refill && one_in(2);
        const uint32_t r_leak = RATE[1 + rnd(4)], r_dry = one_in(2) ? 3 : 200;
        const uint32_t r_temp = RATE[1 + rnd(4)], r_reset = RATE[1 + rnd(3)];
        const bool calm = one_in(2), good_load = one_in(2);
        const long len = r_car > 200 || r_stop > 200 ? 45000 : 5000;

        in.home_limit_da = 400;
        in.cable_a_da = in.cable_b_da = 320;
        in.car_a = in.car_b = 2;
        in.sched_on_a = (int32_t)rnd(2); in.sched_on_b = (int32_t)rnd(2);
        in.sched_start_a_min = in.sched_start_b_min = 1380;
        in.sched_end_a_min = in.sched_end_b_min = 420;
        in.clock_min = 1379;
        in.temp_a_dc = harsh ? pick_temp() : 250;
        in.temp_b_dc = harsh ? pick_temp() : 250;
        ctrl_init();
        snapshot(&in, &out);
        for (long i = 0; i < len; i++, steps++) {
            old = cur;
            if (one_in(r_car)) in.car_a = pick_car();
            if (one_in(r_car)) in.car_b = pick_car();
            if (one_in(r_btn)) in.start_btn_a = !in.start_btn_a;
            if (one_in(r_btn)) in.start_btn_b = one_in(3) ? in.start_btn_a : !in.start_btn_b;
            in.stop_btn_a = in.stop_btn_a ? !one_in(3) : one_in(r_stop);
            in.stop_btn_b = in.stop_btn_b ? !one_in(3) : one_in(r_stop);
            if (in.card_id != 0 ? one_in(r_lift) : one_in(r_card)) {
                in.card_id = in.card_id != 0 && !one_in(4) ? 0 : pick_card(&out);
            }
            /* 카드가 드문 판에서도 충전이 이어지게, 카드 없는 차에는 가끔 새 카드를 댄다 */
            if (in.card_id == 0 && one_in(50)
                && ((in.car_a != 0 && out.user_a == 0) || (in.car_b != 0 && out.user_b == 0))) {
                in.card_id = 1 + (int32_t)rnd(50);
            }
            if (one_in(r_load)) in.home_load_da = good_load ? (int32_t)rnd(400) : pick_load(in.home_limit_da);
            if (calm) { in.meas_a_da = out.offer_a_da; in.meas_b_da = out.offer_b_da; }
            if (!calm || one_in(5000)) {
                if (calm || one_in(r_meas)) in.meas_a_da = pick_meas(out.offer_a_da);
                if (calm || one_in(r_meas)) in.meas_b_da = pick_meas(out.offer_b_da);
            }
            if (one_in(r_clk)) {
                const int32_t t[] = { (in.clock_min + 1) % 1440, in.sched_start_a_min,
                                      in.sched_end_a_min, in.sched_end_b_min, (int32_t)rnd(1440) };
                in.clock_min = t[rnd(5)];
            }
            if (one_in(r_cfg)) {
                switch (rnd(6)) {
                case 0: in.sched_on_a = !in.sched_on_a; break;
                case 1: in.sched_on_b = !in.sched_on_b; break;
                case 2: in.sched_start_a_min = (int32_t)rnd(1440); break;
                case 3: in.sched_end_b_min = one_in(3) ? in.sched_start_b_min : (int32_t)rnd(1440); break;
                case 4: in.cable_a_da = pick_cable(); in.cable_b_da = pick_cable(); break;
                default: in.home_limit_da = one_in(2) ? 400 : (int32_t)rnd(1001); break;
                }
            }
            if (refill) force_refill(&in, i);
            if (harsh) {
                if (in.leak_a ? one_in(r_dry) : one_in(r_leak)) in.leak_a = !in.leak_a;
                if (in.leak_b ? one_in(r_dry) : one_in(r_leak)) in.leak_b = !in.leak_b;
                if (one_in(r_temp)) in.temp_a_dc = pick_temp();
                if (one_in(r_temp)) in.temp_b_dc = pick_temp();
                in.reset_btn = in.reset_btn ? !one_in(3) : one_in(r_reset);
            }
            ctrl_step(&in, &out);
            snapshot(&in, &out);
            const int bad = check_rules();
            if (bad >= 0) {
                printf("실패: %s, %ld번째 실행 %ld주기\n", RULE[bad], e, i);
                return 1;
            }
        }
    }
    /* 조건이 한 번도 맞지 않은 계약. run.sh가 모든 조각에서 그런 것만 골라 실패로 본다 */
    for (int i = 0; i < N_RULE; i++) {
        if (hit[i] == 0) { fprintf(stderr, "%s\n", RULE[i]); }
    }
    printf("계약과 성질 %d개, %ld주기 대조 통과\n", N_RULE, steps);
    return 0;
}
