/* 충전 제어기. 규칙 번호(R1~R8, D1~D3, J0~J5, K1~K2, C1~C11)와 절 번호는 requirements.md의 번호이다.
 * "예약"은 시각 예약(4.0절)이고, "재시작 예약"은 정지를 뗄 때 다시 시작하는 표시(2.1절)이다.
 * "고장"은 state_t의 상태가 아니라 port_t.faulted이다. 고장인 동안 state에는 돌아갈 상태(4.5절)를
 * 두므로, 직전 상태를 돌아갈 상태로 보는 규칙들은 고장을 따로 구별하지 않아도 된다.
 * "우선"(4.8절)인 커넥터는 예약과 태양광 모드 설정이 없는 것으로 본다. apply_overrides가 port_in_t의
 * sched와 solar에 이를 반영하며, 우선이어도 실제 예약을 보아야 하는 규칙은 real_sched를 쓴다.
 * "복귀"는 정전 뒤 첫 주기에 기록을 되살려 이어서 충전하는 것(4.9절)이다.
 * "정비 충전"(4.10.1절)인 커넥터도 예약이 없는 것으로 본다. "시험"(4.10.2절)은 state 위에 덧씌우는
 * port_t.testing이며, 시험 중에도 state는 꽂힘, 완료, 없음 중 하나로 매 주기 정해진다. */
#include "controller.h"

#include <stdbool.h>

#define CAR_NOT_READY 1
#define CAR_REQUEST   2
#define CAR_FULL      3

#define CHARGE_MIN_DA  60  /* 집 여유가 이보다 작으면 쉰다. 두 대가 나눠도 기준은 같다 (C2) */
#define TWO_MIN_DA     120 /* 두 대에 6A씩 줄 수 있는 집 여유 */
#define TURNS_MIN_DA   120 /* 함께 재개할 때 여유가 이 이상이면 A부터 차례로 켠다 (J1) */
#define CABLE_MIN_DA   60
#define CABLE_MAX_DA   320
#define HOME_MAX_DA    1000  /* 집 사용량과 집 한도의 상한 */
#define LIMIT_MIN_DA   100   /* 이보다 작거나 HOME_MAX_DA보다 큰 집 한도는 믿지 않고 */
#define LIMIT_DEFAULT_DA 200 /* 이 값으로 본다 */
#define RAMP_DA        1     /* 한 주기에 올리는 전류. 1초에 1.0A (C7) */
#define OVER_MARGIN_DA 10  /* 이 값까지는 초과 사용이 아니다 */

/* 100ms 주기 수. 정확히 이 값까지는 유지하고, 넘으면 끝낸다. */
#define WAIT_MAX_CYCLES 600u
#define OVER_MAX_CYCLES 50u
#define LOAD_BAD_MAX_CYCLES 600u
/* 여유가 처음 확인된 주기로부터 이만큼 지나면 쉼에서 재개한다. */
#define RESUME_CYCLES 100u
/* 충전 중 집 여유가 모자라 쉰 것이 1시간 안에 세 번째이면, 쉬기 시작한 주기로부터
 * 5분이 지나야 재개한다. (4.3절) */
#define REST_WINDOW_CYCLES 36000u
#define LONG_REST_CYCLES   3000u
/* 함께 재개할 때 B가 차례를 기다리는 시간(J2), 첫 차의 전류를 낮춘 뒤 기다리는 시간(J3) */
#define TURN_CYCLES 100u
#define JOIN_CYCLES 10u
/* 다른 커넥터가 충전하는 동안 시작을 누른 때부터 양보하는 시간.
 * 같은 주기에 함께 시작했을 때의 B(D1), 다 찬 뒤 다시 시작한 커넥터(D2) */
#define YIELD_TOGETHER_CYCLES 300u
#define YIELD_REFILL_CYCLES   6000u
/* 전류를 낮춘 주기로부터 이만큼까지는 막 낮춘 직후로 보아 즉시 차단하지 않는다. */
#define LOWERED_CYCLES 51u
#define DAY_MIN 1440         /* 하루의 분. 시각은 0~DAY_MIN-1 */
#define CARD_NONE 0          /* 카드 없음. 인증 카드와 대기 카드에도 쓴다 */
#define CARD_MAX  50         /* 등록된 카드는 1~CARD_MAX */
#define CARD_HOLD_CYCLES 6000u /* 대기 카드를 기억하는 시간 */
/* 온도, 0.1도 */
#define TEMP_FAULT_DC    900  /* 이보다 높으면 과열 고장 */
#define TEMP_HOT_DC      800  /* 이보다 높으면 뜨거움이 켜지고 */
#define TEMP_COOL_DC     750  /* 이보다 낮으면 꺼진다 */
#define TEMP_MIN_DC      (-400)  /* 이보다 낮으면 센서 고장으로 보아 과열 고장과 같이 끊는다 */
#define FAULT_CLEAR_CYCLES 600u  /* 고장 원인이 처음 없어진 주기로부터 이만큼 지나면 고장이 끝난다 */
#define FAULT_MAX 3u          /* 이번째 고장은 리셋을 기다린다 */
/* 우선 충전 (4.8절, C11) */
#define PRIO_FULL_DA  120  /* 다른 쪽에 6A를 줄 때 우선인 쪽에 주어야 하는 두 배 */
#define PRIO_PARTS    3    /* 집 여유를 우선 2, 다른 쪽 1로 나눈다 */
/* 정전 뒤 이어서 충전 (4.9절) */
#define CYCLES_PER_MIN     600u
#define RESUME_HOLD_CYCLES 3000u  /* 전기가 들어온 뒤 이어서 충전하기까지 */
#define RESUME_GAP_CYCLES  600u   /* 이어서 충전하는 두 대의 간격 */
#define OUTAGE_MAX_MIN     10000
#define LAMP_IDLE     1           /* 기록된 표시등의 값 */
#define LAMP_CHARGING 2
#define LAMP_DONE     3
#define LAMP_WAITING  4
/* 시험 (4.10.2절) */
#define TEST_DA       60
#define TEST_CYCLES   1200u
/* 태양광 (4.6절) */
#define SPARE_MAX_DA     500   /* 남는 전류의 상한. 벗어난 값은 0으로 본다 */
#define SOLAR_PAIR_DA    120   /* 태양광 적용인 두 대가 함께 충전하는 데 필요한 양 */
#define SOLAR_RESUME_CYCLES 600u  /* 처음 충분해진 주기로부터 이만큼 지나면 쉼에서 재개한다 */
#define DIM_CYCLES 600u        /* 해가 이만큼 넘게 모자라야, 태양광 차에 양보해 쉬던 보통 차가 돌아온다 */
#define BOOST_MAX_CYCLES 6000u /* 한 요청에서 사 온 전기를 보탤 수 있는 주기 수 */

typedef enum {
    ST_NONE,
    ST_PLUGGED,
    ST_SCHEDULED, /* 예약 대기. 인증되어 있고, 예약 시간 밖이라 시작 시각을 기다림 */
    ST_WAITING,   /* 차가 준비되기를 기다림. 예약이 꺼져 있으면 60초 제한 */
    ST_RESTING,   /* 집 여유를 기다림. 시간 제한 없음 */
    ST_TURN,      /* 순서 대기. 먼저 켜진 커넥터에 양보하며 차례를 기다림 */
    ST_JOINING,   /* 합류 대기. 다른 커넥터의 전류를 낮추고 켜지기를 기다림 */
    ST_CHARGING,
    ST_DONE
} state_t;

/* 이번 주기의 예약 판단 (4.0절) */
typedef enum {
    SCHED_OFF,
    SCHED_INSIDE,   /* 예약 시간 안. 예약이 켜져 있으면 이때만 충전할 수 있다 */
    SCHED_OUTSIDE,
    SCHED_EMPTY,    /* 시작 = 끝. 충전할 시간이 없는 설정 */
    SCHED_UNKNOWN   /* 시각이나 설정이 범위 밖 */
} sched_t;

/* 고장 표시. 출력 fault의 값 */
typedef enum { FAULT_NONE, FAULT_LEAK, FAULT_HEAT } fault_t;

/* 커넥터 하나의 입력 */
typedef struct {
    int32_t car;
    bool    start;
    bool    stop;
    int32_t cable_da;
    int32_t meas_da;
    bool    sched_on;
    int32_t sched_start_min;
    int32_t sched_end_min;
    sched_t real_sched;  /* 설정과 시각대로의 예약 판단. 예약 연장 중이면 예약 시간 안이다 (4.9절) */
    bool    back_hold;   /* 정전 뒤 5분이 안 되었거나, 다른 쪽이 이어서 충전한 지 1분이 안 됨 */
    bool    leak;
    int32_t temp_dc;
    bool    solar_on;    /* 태양광 모드 설정 */
    bool    prio_edge;   /* 우선 누름 */
    bool    test_edge;   /* 시험 누름 */
    /* apply_overrides가 정한다. */
    sched_t sched;       /* 우선이거나 정비 충전이면 SCHED_OFF, 아니면 real_sched */
    sched_t skip_sched;  /* 건너뛰기를 쓰고 지울 때의 예약 판단. 정비 충전이어도 실제 예약을 본다 */
    bool    solar;       /* 태양광 적용. 우선이거나 예약 시간 안이면 아니다 (4.6절) */
} port_in_t;

/* 커넥터 하나의 정전 직전 기록 */
typedef struct {
    int32_t lamp, user, prio, fault, need_reset;
} saved_t;

/* 커넥터 하나의 기억. 지난 주기 수(age)는 기준 주기가 0이고, 없으면 UINT32_MAX이다. */
typedef struct {
    state_t  state;          /* 고장인 동안에는 돌아갈 상태 */
    bool     was_on;         /* 직전 주기에 충전 중이었음. 이번 주기에 카드 해제되면 지운다 */
    bool     prev_start;     /* 직전 주기에 시작 버튼이 눌려 있었음 */
    bool     restart;        /* 재시작 예약 */
    int32_t  prev_offer_da;  /* 직전 주기에 출력한 전류 */
    int32_t  prev_share_da;  /* 직전 주기의 몫 전류 (C7, C11). 몫 커넥터가 아니었으면 0 */
    bool     prio;           /* 우선. 두 커넥터가 함께 우선인 경우는 없다 (4.8절) */
    bool     prev_prio_btn;  /* 직전 주기에 우선 버튼이 눌려 있었음 */
    uint32_t wait_cycles;    /* 대기를 시작한 주기로부터 지난 주기 수 */
    uint32_t hold_cycles;    /* 순서 대기 또는 합류 대기가 된 주기로부터 지난 주기 수 */
    uint32_t yield_left;     /* 양보할 남은 주기 수(D1, D2). 쉬는 동안에도 줄어든다 */
    bool     was_full;       /* 다 찬 뒤 차를 뽑거나 다시 충전한 적이 없음 (D2) */
    bool     requested;      /* 이번 주기에 충전을 새로 요청함 (R6) */
    bool     fresh;          /* 그 요청이 시작 누름, 예약 시작, 예약 끔 시작에 의한 것임 (D1) */
    bool     charged;        /* 지금의 요청으로 충전한 적이 있음 (R5a) */
    bool     no_auto;        /* 자동 시작 멈춤. 이번 예약 시간에는 저절로 시작하지 않음 */
    bool     skip_next;      /* 건너뛰기. 다가올 예약 시간 한 번은 저절로 시작하지 않음 */
    int32_t  user;           /* 인증 카드. 없으면 CARD_NONE */
    int32_t  next_user;      /* 되살릴 카드. 예약 시간이 끝나면 인증 카드가 된다. 없으면 CARD_NONE */
    bool     locked;         /* 잠금 장치의 출력. 잠겨 있으면 인증 카드가 반드시 있다 */
    bool     lock_held;      /* 잠금 보류. 고장으로 풀렸지만 시작한 카드의 사람만 끝낼 수 있다 */
    bool     just_released;  /* 해제 직후. 먼저 대기하던 카드가 버튼 없이 쓰이는 것을 막음 */
    bool     card_reset;     /* 이번 주기에 카드가 자동 시작 멈춤을 지움 */
    uint32_t over_cycles;    /* 초과 사용이 끊김 없이 이어진 주기 수(처음 초과한 주기 포함) */
    uint32_t lowered_age;    /* 이번 충전 중 마지막으로 전류를 낮춘 주기로부터 지난 주기 수 */
    uint32_t rest_age[2];    /* 여유 부족 기록으로부터 지난 주기 수. [0] 마지막, [1] 그 앞 */
    bool     long_rest;      /* 지금의 쉼은 5분을 채워야 한다 */
    bool     faulted;        /* 고장 (4.5절) */
    fault_t  fault_kind;     /* 이번 고장의 표시. faulted일 때만 뜻이 있다 */
    uint32_t fault_count;    /* 고장 횟수. 이 차를 충전하는 중에 시작된 고장의 수 */
    uint32_t clear_cycles;   /* 고장 원인 없음이 이어진 주기 수(처음 주기 포함) */
    bool     need_reset;     /* 리셋 대기 */
    bool     need_press;     /* 시작 버튼 필요. 리셋한 뒤 저절로 시작하지 않음 */
    sched_t  known_sched;    /* 시각 불명이 아니던 마지막 주기의 예약 판단 */
    bool     hot;            /* 뜨거움 (C9) */
    int32_t  hot_cap_da;     /* 과열 상한. 없으면 0 */
    int32_t  request_min;    /* 지금의 요청(R6)부터 clock_min으로 지난 분. DAY_MIN에서 멈춘다 */
    uint32_t boost_cycles;   /* 보탬 누적. 지금의 요청에서 사 온 전기를 보탠 주기 수. R6만 지운다 */
    /* 정전 뒤 (4.9절) */
    bool     back;           /* 복귀 표시. 정전 뒤 아직 충전하지 않음 */
    bool     back_idle;      /* 정전 때 이어서 하려던 차가 아님. 시작을 누르면 기다리지 않는다 */
    uint32_t back_on_age;    /* 복귀 표시가 있는 채 충전이 된 주기로부터 지난 주기 수 */
    int32_t  freed_card;     /* 5분 안에 카드 해제한 카드. 없으면 CARD_NONE */
    bool     freed_usable;   /* 그 카드를 다시 대지 않고 시작만 눌러도 됨 (복귀 해제 카드) */
    uint32_t freed_age;      /* 그 카드 해제로부터 지난 주기 수 */
    bool     ext;            /* 예약 연장 */
    int32_t  ext_left_min;   /* 연장의 남아 있던 시간. 첫 주기가 0분이다 */
    int32_t  ext_passed_min; /* 첫 주기부터 지난 분. ext_left_min이 되면 연장이 끝난다 */
    int32_t  ext_start_min;  /* 연장을 만들 때의 예약 설정 */
    int32_t  ext_end_min;
    /* 정비 모드 (4.10절) */
    bool     service;        /* 정비 충전. 인증 카드가 없으면 "카드 없는 정비 충전"이다 */
    bool     testing;        /* 시험 중 */
    bool     prev_test_btn;  /* 직전 주기에 시험 버튼이 눌려 있었음 */
    uint32_t test_age;       /* 시험을 시작한 주기로부터 지난 주기 수 */
    /* 되살릴 때 시각을 알아야 정할 수 있어 미뤄 둔 것 (resolve_outage) */
    bool     ask_clock;      /* 아직 정하지 않음 */
    bool     ask_ext;        /* 예약 연장을 만들지 */
    bool     ask_no_auto;    /* 자동 시작 멈춤을 만들지 */
    bool     ask_press;      /* 시작 버튼 필요를 만들지 */
} port_t;

/* 이번 주기에 두 커넥터가 함께 쓰는 값 */
typedef struct {
    int32_t room_da;     /* 집 여유 */
    int32_t guest_da;    /* 손님 여유. 집 여유에서 시험 전류를 뺀 것 (4.10.2절) */
    bool    testing;     /* 시험 중인 커넥터가 있음 */
    bool    over_limit;  /* 집 한도 초과 측정 */
    int32_t spare_da;    /* 태양광에서 남는 전류 */
    int32_t pair_da;     /* 두 대분 (4.6절) */
} home_t;

enum { A, B, PORTS };
#define NO_PORT (-1)

static port_t   s_port[PORTS];
static int32_t  s_good_load_da;   /* 집 사용량의 마지막 정상값 */
static uint32_t s_bad_cycles;     /* 집 사용량 비정상이 이어진 주기 수(처음 주기 포함) */
static uint32_t s_room_cycles;    /* 여유 확인됨이 이어진 주기 수(처음 주기 포함) */
static uint32_t s_solar_cycles;   /* 태양광 확인됨이 이어진 주기 수(처음 주기 포함) */
static uint32_t s_dim_cycles;     /* 태양광 확인됨이 아닌 것이 이어진 주기 수(처음 주기 포함) */
static uint32_t s_wide_cycles;    /* 집 여유가 두 대에 6A씩 줄 만큼으로 이어진 주기 수(처음 주기 포함) */
static int32_t  s_last_clock;     /* 마지막으로 정상이던 clock_min. 없으면 -1 */
static uint32_t s_pair_cycles;    /* 남는 전류가 두 대분 이상으로 이어진 주기 수(처음 주기 포함) */
static int32_t  s_prev_card;      /* 직전 주기의 card_id */
static int32_t  s_held_card;      /* 대기 카드. 없으면 CARD_NONE */
static uint32_t s_held_age;       /* 대기 카드를 댄 주기로부터 지난 주기 수 */
static bool     s_prev_reset;     /* 직전 주기에 리셋 버튼이 눌려 있었음 */
static int      s_prio_port;      /* 직전 주기가 끝났을 때 우선이던 커넥터. 없으면 NO_PORT */
static uint32_t s_prio_cycles;    /* 우선 여유 지속 시간의 주기 수(처음 주기 포함) */
static bool     s_running;        /* 첫 주기가 지남 */
static uint32_t s_uptime;         /* 복귀 시간. 첫 주기로부터 지난 주기 수 */
static int32_t  s_outage_min;     /* 정전 시간 */

static void forget_rests(port_t *p)
{
    p->rest_age[0] = UINT32_MAX;
    p->rest_age[1] = UINT32_MAX;
}

void ctrl_init(void)
{
    for (int i = 0; i < PORTS; i++) {
        s_port[i] = (port_t){
            .state = ST_NONE,
            .prev_start = true,  /* 전원이 들어올 때 이미 눌린 버튼은 누름이 아니다 */
            .prev_prio_btn = true,
            .prev_test_btn = true,
            .lowered_age = UINT32_MAX,
            .back_on_age = UINT32_MAX
        };
        forget_rests(&s_port[i]);
    }
    s_good_load_da = 0;  /* 정상값을 한 번 받기 전에는 충전하지 않으므로 쓰이지 않는다 */
    s_bad_cycles = 0;
    s_room_cycles = 0;
    s_solar_cycles = 0;
    s_pair_cycles = 0;
    s_dim_cycles = 0;
    s_wide_cycles = 0;
    s_last_clock = -1;
    s_prev_card = CARD_NONE;  /* 전원이 들어올 때 대고 있던 카드는 첫 주기에 댄 것이다 */
    s_held_card = CARD_NONE;
    s_held_age = 0;
    s_prev_reset = true;
    s_prio_port = NO_PORT;
    s_prio_cycles = 0;
    s_running = false;
    s_uptime = 0;
    s_outage_min = 0;
}

static bool is_clock(int32_t min)
{
    return min >= 0 && min < DAY_MIN;
}

static sched_t judge_sched(bool on, int32_t now, int32_t start, int32_t end)
{
    if (!on) {
        return SCHED_OFF;
    }
    if (!is_clock(now) || !is_clock(start) || !is_clock(end)) {
        return SCHED_UNKNOWN;
    }
    if (start == end) {
        return SCHED_EMPTY;
    }
    const bool inside = (start < end) ? (now >= start && now < end)
                                      : (now >= start || now < end);  /* 자정을 넘김 */
    return inside ? SCHED_INSIDE : SCHED_OUTSIDE;
}

/* 충전 요청이 살아 있는 상태인지 */
static bool is_active(state_t state)
{
    return state == ST_CHARGING || state == ST_WAITING || state == ST_RESTING
        || state == ST_TURN || state == ST_JOINING;
}

/* 오래 이어져도 0으로 돌아가지 않게 센다. */
static uint32_t count_up(uint32_t n)
{
    return (n < UINT32_MAX) ? n + 1u : n;
}

/* 두 대분. 집 여유가 12A보다 작으면 어차피 반씩만 줄 수 있으므로 그만큼만 필요하다. */
static int32_t pair_need_of(int32_t room_da)
{
    if (room_da >= SOLAR_PAIR_DA) {
        return SOLAR_PAIR_DA;
    }
    return (room_da >= CHARGE_MIN_DA) ? room_da / 2 * 2 : CHARGE_MIN_DA;
}

/* 집 전체의 값과, 상태와 관계없이 재는 시간들을 갱신한다. 상태를 정하기 전에 매 주기 한 번 부른다. */
static home_t update_home(const ctrl_in_t *in)
{
    const bool load_ok = in->home_load_da >= 0 && in->home_load_da <= HOME_MAX_DA;
    const bool limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= HOME_MAX_DA;
    const int32_t limit = limit_ok ? in->home_limit_da : LIMIT_DEFAULT_DA;
    home_t home;

    if (load_ok) {
        s_good_load_da = in->home_load_da;
        s_bad_cycles = 0;
    } else {
        s_bad_cycles = count_up(s_bad_cycles);
    }

    home.room_da = limit - s_good_load_da;
    home.guest_da = home.room_da;  /* 시험이 있으면 update_tests가 고친다 */
    home.testing = false;
    home.over_limit = s_port[A].was_on && s_port[B].was_on
                   && (int64_t)in->meas_a_da + in->meas_b_da > home.room_da;
    s_room_cycles = (load_ok && home.room_da >= CHARGE_MIN_DA) ? count_up(s_room_cycles) : 0u;

    const bool spare_ok = in->solar_spare_da >= 0 && in->solar_spare_da <= SPARE_MAX_DA;
    home.spare_da = spare_ok ? in->solar_spare_da : 0;
    home.pair_da = pair_need_of(home.room_da);
    s_solar_cycles = (home.spare_da >= CHARGE_MIN_DA) ? count_up(s_solar_cycles) : 0u;
    s_dim_cycles = (home.spare_da < CHARGE_MIN_DA) ? count_up(s_dim_cycles) : 0u;
    s_wide_cycles = (load_ok && home.room_da >= TWO_MIN_DA) ? count_up(s_wide_cycles) : 0u;
    s_pair_cycles = (home.spare_da >= home.pair_da) ? count_up(s_pair_cycles) : 0u;
    return home;
}

static bool is_cable_ok(int32_t cable_da)
{
    return cable_da >= CABLE_MIN_DA && cable_da <= CABLE_MAX_DA;
}

static bool is_start_edge(const port_t *p, const port_in_t *in)
{
    return in->start && !p->prev_start;
}

/* 카드 없는 정비 충전 (4.10.1절). 잠겨 있어도 풀 카드가 없으므로 누구나 멈출 수 있다. */
static bool is_cardless_service(const port_t *p)
{
    return p->service && p->user == CARD_NONE;
}

/* 시작한 카드로만 끝낼 수 있는지. requirements.md 4장의 "잠김" */
static bool is_held(const port_t *p)
{
    return (p->locked && !is_cardless_service(p)) || p->lock_held;
}

/* 인증 유효 */
static bool is_authorized(const port_t *p)
{
    return p->user != CARD_NONE || p->service;
}

static bool is_registered(int32_t card)
{
    return card > CARD_NONE && card <= CARD_MAX;
}

static int32_t card_msg_of(int32_t card)
{
    if (card == CARD_NONE) {
        return 0;
    }
    return is_registered(card) ? 1 : 2;
}

static void reset_auto(port_t *p)
{
    p->no_auto = false;
    p->skip_next = false;
    p->ask_no_auto = false;
    p->card_reset = true;
}

/* 예약 연장을 없앤다. 이번 주기의 예약 판단은 이미 끝났으므로 다음 주기부터 달라진다. */
static void drop_ext(port_t *p)
{
    p->ext = false;
    p->ask_ext = false;
}

/* 카드 해제. 직전 상태를 꽂힘으로 보게 하여 이번 주기에 충전이 끝난다. */
static void release_port(port_t *p, sched_t sched)
{
    if (sched == SCHED_INSIDE && is_active(p->state)) {
        p->next_user = p->user;
    }
    if (p->back && s_uptime < RESUME_HOLD_CYCLES) {
        p->freed_card = p->user;  /* 이 카드로 다시 인증하면 예약 연장도 이어진다 */
        p->freed_usable = true;
        p->freed_age = 0;
    } else {
        drop_ext(p);
    }
    reset_auto(p);
    p->user = CARD_NONE;
    p->locked = false;
    p->lock_held = false;
    p->was_on = false;
    p->restart = false;
    p->prio = false;  /* 같은 주기에 다른 카드로 새로 시작하더라도 우선은 이어지지 않는다 */
    p->service = false;
    p->just_released = true;
    p->state = ST_PLUGGED;
}

static void authorize(port_t *p, int32_t card)
{
    reset_auto(p);
    if (p->freed_card != CARD_NONE && p->freed_card != card) {
        drop_ext(p);
    }
    p->freed_card = CARD_NONE;
    p->user = card;
    p->next_user = CARD_NONE;
    p->just_released = false;
}

/* 4.0.1절 0번. 예약 시간이 끝나면 멈춘 사람의 인증을 되살리고, 예약을 끄면 잊는다. */
static void restore_user(port_t *p, sched_t sched)
{
    if (sched == SCHED_OFF) {
        p->next_user = CARD_NONE;
    } else if (sched == SCHED_OUTSIDE && p->next_user != CARD_NONE) {
        authorize(p, p->next_user);
    }
}

/* 등록된 카드를 새로 댐 (4.0.1절 1번). 두 커넥터가 같은 카드이면 각각에 적용한다. */
static void tap_card(int32_t card, const port_in_t in[PORTS])
{
    bool in_use = false;
    bool stopping = false;  /* 이 카드로 잠긴 커넥터를 끝냄 */

    for (int i = 0; i < PORTS; i++) {
        stopping = stopping || (s_port[i].user == card && is_held(&s_port[i]));
    }
    for (int i = 0; i < PORTS; i++) {
        port_t *p = &s_port[i];
        if (p->user == card) {
            /* 충전을 끝내려고 댄 카드로 기다리던 다른 쪽이 시작되지 않게 함께 끝낸다. */
            if (is_held(p) || (stopping && is_active(p->state))) {
                release_port(p, in[i].real_sched);
            } else {
                reset_auto(p);  /* 재확인 */
            }
            in_use = true;
        }
    }
    if (in_use) {
        return;
    }
    s_held_card = card;
    s_held_age = 0;
    for (int i = 0; i < PORTS; i++) {
        s_port[i].just_released = false;
        s_port[i].freed_usable = false;
    }
}

/* 대기 카드를 이 커넥터에 쓸 수 있는지. with_button이면 시작 누름으로(3번), 아니면 버튼 없이(4번) */
static bool can_take_card(const port_t *p, const port_in_t *in, bool with_button)
{
    if (p->faulted || p->user != CARD_NONE || p->service || p->testing || in->stop || !is_cable_ok(in->cable_da)
        || (in->car != CAR_NOT_READY && in->car != CAR_REQUEST)) {
        return false;
    }
    if (with_button) {
        return is_start_edge(p, in) && in->real_sched != SCHED_EMPTY && in->real_sched != SCHED_UNKNOWN;
    }
    return in->real_sched == SCHED_INSIDE && !p->just_released && !p->need_press;
}

/* 대기 카드가 없을 때, 시작 누름에 복귀 해제 카드를 쓴다 (4.9절). */
static void use_freed_cards(const port_in_t in[PORTS])
{
    for (int i = 0; i < PORTS; i++) {
        port_t *p = &s_port[i];
        if (p->freed_card != CARD_NONE && p->freed_usable && can_take_card(p, &in[i], true)) {
            authorize(p, p->freed_card);
        }
    }
}

/* 대기 카드를 쓸 수 있는 커넥터에 쓴다. 둘 다 쓸 수 있으면 버튼으로는 둘 다, 버튼 없이는 A이다. */
static void use_held_card(const port_in_t in[PORTS], bool with_button)
{
    bool used = false;

    if (s_held_card == CARD_NONE) {
        return;
    }
    for (int i = 0; i < PORTS && (with_button || !used); i++) {
        if (can_take_card(&s_port[i], &in[i], with_button)) {
            authorize(&s_port[i], s_held_card);
            used = true;
        }
    }
    if (used) {
        s_held_card = CARD_NONE;
    }
}

static bool is_car_present(int32_t car)
{
    return car >= CAR_NOT_READY && car <= CAR_FULL;
}

/* 차 없음 정리 (4.0.1절). 차를 뽑으면 그 주기에 인증과 잠금이 끝나, 같은 주기에 댄 카드도 새 카드이다. */
static void forget_card(port_t *p)
{
    p->user = CARD_NONE;
    p->next_user = CARD_NONE;
    p->freed_card = CARD_NONE;
    p->locked = false;
    p->lock_held = false;
}

static void expire_freed_card(port_t *p)
{
    p->freed_age = count_up(p->freed_age);
    if (p->freed_card != CARD_NONE && p->freed_age > CARD_HOLD_CYCLES) {
        p->freed_card = CARD_NONE;
        drop_ext(p);
    }
}

/* 직전 주기부터 시계로 지난 분. 시각이 비정상인 동안은 건너뛰고, 자정은 넘어간 것으로 본다. */
static int32_t minutes_passed(int32_t clock_min)
{
    if (!is_clock(clock_min)) {
        return 0;
    }
    const int32_t passed = (s_last_clock < 0) ? 0 : (clock_min - s_last_clock + DAY_MIN) % DAY_MIN;
    s_last_clock = clock_min;
    return passed;
}

/* bugs/7.md 1번. 충전한 적이 있으면 잠겨 있거나 잠금 보류이므로 해당하지 않는다. */
static void expire_request(port_t *p, const port_in_t *in, int32_t passed_min)
{
    p->request_min = (passed_min < DAY_MIN - p->request_min) ? p->request_min + passed_min : DAY_MIN;
    if (p->request_min >= DAY_MIN && in->solar && in->real_sched == SCHED_OFF
        && is_active(p->state) && !is_held(p) && !p->service) {
        p->user = CARD_NONE;
        p->state = ST_PLUGGED;
    }
}

/* 4.0.1절. 직전 상태를 바꿀 수 있으므로 상태를 보는 다른 계산보다 먼저 한다. */
static void handle_card(int32_t card, const port_in_t in[PORTS])
{
    for (int i = 0; i < PORTS; i++) {
        s_port[i].card_reset = false;
        if (!is_car_present(in[i].car)) {
            forget_card(&s_port[i]);
        }
        if (!is_cardless_service(&s_port[i]) && !s_port[i].testing) {
            restore_user(&s_port[i], in[i].real_sched);
        }
        expire_freed_card(&s_port[i]);
    }
    s_held_age = count_up(s_held_age);
    if (card != s_prev_card && is_registered(card)) {
        tap_card(card, in);
    }
    s_prev_card = card;
    if (s_held_age > CARD_HOLD_CYCLES) {
        s_held_card = CARD_NONE;
    }
    if (s_held_card == CARD_NONE) {
        use_freed_cards(in);
    }
    use_held_card(in, true);
    use_held_card(in, false);
}

static void update_ages(port_t *p)
{
    p->rest_age[0] = count_up(p->rest_age[0]);
    p->rest_age[1] = count_up(p->rest_age[1]);
    p->lowered_age = count_up(p->lowered_age);
    p->hold_cycles = count_up(p->hold_cycles);
    p->wait_cycles = count_up(p->wait_cycles);
    p->back_on_age = count_up(p->back_on_age);
    if (p->yield_left > 0u) {
        p->yield_left--;
    }
}

/* 고장 시작 (4.5절). 돌아갈 상태를 정하고 잠금을 푼다. */
static void begin_fault(port_t *p, const port_in_t *in)
{
    if (p->state == ST_CHARGING && is_car_present(in->car)) {  /* 충전 중에 시작된 고장만 센다 */
        p->fault_count++;
        p->need_reset = p->fault_count >= FAULT_MAX;
        p->prio = p->prio && !p->need_reset;
    }
    if (p->state == ST_CHARGING || p->state == ST_TURN || p->state == ST_JOINING) {
        p->state = ST_RESTING;
        p->long_rest = false;
    }
    p->lock_held = is_held(p);
    p->locked = false;
    p->restart = false;
    p->faulted = true;
    p->fault_kind = FAULT_HEAT;  /* 누설이면 update_fault가 고친다 */
}

static void end_fault(port_t *p)
{
    p->faulted = false;
    if (p->need_reset) {
        p->need_reset = false;
        p->fault_count = 0;
    }
    if (p->need_press && p->state != ST_NONE && p->state != ST_DONE) {
        p->state = ST_PLUGGED;
    }
    p->wait_cycles = 0;  /* "대기"로 돌아가면 60초를 다시 잰다 */
}

static bool is_outside(sched_t sched)
{
    return sched == SCHED_OUTSIDE || sched == SCHED_EMPTY;
}

/* 고장의 시작과 끝, 시작 버튼 필요 (4.5절). update_ages 뒤, 카드와 상태 판단 앞에 부른다. */
static void update_fault(port_t *p, const port_in_t *in, bool reset_edge)
{
    const bool overheat = in->temp_dc > TEMP_FAULT_DC || in->temp_dc < TEMP_MIN_DC;

    if (is_outside(in->real_sched) || in->real_sched == SCHED_OFF) {
        p->need_press = false;
    }
    if (in->leak || overheat) {
        if (!p->faulted) {
            begin_fault(p, in);
        }
        if (in->leak) {
            p->fault_kind = FAULT_LEAK;
        }
        p->clear_cycles = 0;
    } else if (p->faulted) {
        p->clear_cycles = count_up(p->clear_cycles);
        if (p->need_reset ? reset_edge : p->clear_cycles > FAULT_CLEAR_CYCLES) {
            end_fault(p);
        }
    }
    /* 리셋을 기다리는 동안 예약 시작 시각이 지남 */
    if (p->need_reset && is_outside(p->known_sched) && in->real_sched == SCHED_INSIDE) {
        p->need_press = true;
    }
    if (in->real_sched != SCHED_UNKNOWN) {
        p->known_sched = in->real_sched;
    }
}

/* 과열 상한 (C9). 뜨겁지 않다면 줄 전류의 절반이며, 6A보다 낮추지는 않는다. */
static int32_t hot_cap_of(int32_t offer_da)
{
    const int32_t half = offer_da / 2;
    return (half > CHARGE_MIN_DA) ? half : CHARGE_MIN_DA;
}

static void update_hot(port_t *p, int32_t temp_dc)
{
    if (temp_dc > TEMP_HOT_DC) {
        if (!p->hot && p->was_on) {
            p->hot_cap_da = hot_cap_of(p->prev_offer_da);
        }
        p->hot = true;
    } else if (temp_dc < TEMP_COOL_DC && temp_dc >= TEMP_MIN_DC) {
        p->hot = false;
        p->hot_cap_da = 0;
    }
}

/* 우선과 정비 충전에 따라 이번 주기에 쓸 예약과 태양광 설정을 정한다. 둘이 바뀔 수 있는 곳마다 다시 부른다. */
static void apply_overrides(port_in_t in[PORTS])
{
    for (int i = 0; i < PORTS; i++) {
        in[i].skip_sched = s_port[i].prio ? SCHED_OFF : in[i].real_sched;
        in[i].sched = s_port[i].service ? SCHED_OFF : in[i].skip_sched;
        in[i].solar = in[i].solar_on && !s_port[i].prio && in[i].sched != SCHED_INSIDE;
    }
}

static int prio_port(void)
{
    return s_port[A].prio ? A : (s_port[B].prio ? B : NO_PORT);
}

/* 걸어 둔 상태 (4.8절). 시작을 같은 주기에 누르면 시작을 먼저 누른 것으로 본다. */
static bool can_take_prio(const port_t *p, const port_in_t *in)
{
    if (!is_authorized(p) || p->need_reset || (in->car != CAR_NOT_READY && in->car != CAR_REQUEST)) {
        return false;
    }
    return is_active(p->state) || p->state == ST_SCHEDULED
        || (!p->faulted && is_start_edge(p, in) && !in->stop && is_cable_ok(in->cable_da));
}

/* 우선을 걸고, 옮기고, 푼다 (4.8절). 카드를 처리한 뒤, 상태를 정하기 전에 부른다. */
static void update_prio(const port_in_t in[PORTS])
{
    const int owner = prio_port();

    for (int i = 0; i < PORTS; i++) {
        if (i != owner && in[i].prio_edge && can_take_prio(&s_port[i], &in[i])) {
            s_port[PORTS - 1 - i].prio = false;
            s_port[i].prio = true;
            s_port[i].skip_next = false;
            return;
        }
    }
    if (owner != NO_PORT && in[owner].prio_edge) {
        s_port[owner].prio = false;
    }
}

/* 열쇠를 되돌리면 정비 충전이 끝난다 (4.10.1절). 카드가 있으면 예약을 따르는 보통 충전이 된다. */
static void end_service(port_t *p)
{
    if (is_cardless_service(p)) {
        p->locked = false;
        p->was_on = false;
        p->prio = false;  /* 같은 주기에 카드로 새로 시작하더라도 이어지지 않는다 */
        p->state = ST_PLUGGED;
    }
    p->service = false;
}

/* 정비 모드에서 시작을 누르면 카드와 예약을 따지지 않는다 (4.10.1절). 카드를 처리한 뒤에 부른다. */
static void begin_service(port_t *p, const port_in_t *in)
{
    if (is_start_edge(p, in) && !is_active(p->state) && !p->faulted && !p->testing && !in->stop
        && is_cable_ok(in->cable_da) && (in->car == CAR_NOT_READY || in->car == CAR_REQUEST)) {
        p->service = true;
    }
}

/* 하던 시험을 이어 갈 수 있는지. 집 사용량이 비정상이어도 마지막 정상값으로 이어 간다. */
static bool can_keep_test(const port_t *p, const port_in_t *in, bool service_on, const home_t *home)
{
    return p->testing && service_on && !in->stop && !p->faulted && p->test_age < TEST_CYCLES
        && home->room_da >= CHARGE_MIN_DA;
}

/* 시험을 시작할 수 있는지. 두 시험을 함께 할 여유는 update_tests가 본다. */
static bool can_begin_test(const port_t *p, const port_in_t *in, bool service_on)
{
    return in->test_edge && !p->testing && service_on && !in->stop && !p->faulted
        && !is_authorized(p) && s_room_cycles > 0u
        && (!is_car_present(in->car) || is_cable_ok(in->cable_da));
}

/* 시험의 시작과 끝을 정하고 손님 여유를 구한다 (4.10.2절). 이 밖의 이유로는 시험을 끊지 않는다. */
static void update_tests(const port_in_t in[PORTS], bool service_on, home_t *home)
{
    const bool room_for_two = home->room_da >= 2 * TEST_DA;
    bool keep[PORTS], begin[PORTS];

    for (int i = 0; i < PORTS; i++) {
        s_port[i].test_age = count_up(s_port[i].test_age);
        keep[i] = can_keep_test(&s_port[i], &in[i], service_on, home);
        begin[i] = can_begin_test(&s_port[i], &in[i], service_on);
    }
    if (keep[A] && keep[B] && !room_for_two) {  /* 나중에 시작한 쪽, 같으면 B를 끝낸다 */
        keep[(s_port[A].test_age < s_port[B].test_age) ? A : B] = false;
    }
    begin[A] = begin[A] && (!keep[B] || room_for_two);
    begin[B] = begin[B] && (!(keep[A] || begin[A]) || room_for_two);

    for (int i = 0; i < PORTS; i++) {
        if (begin[i]) {
            s_port[i].test_age = 0;
        }
        s_port[i].testing = keep[i] || begin[i];
        if (s_port[i].testing) {
            home->guest_da -= TEST_DA;
            home->testing = true;
        }
    }
}

static state_t begin_charging(port_t *p)
{
    p->over_cycles = 0;
    p->lowered_age = UINT32_MAX;
    return ST_CHARGING;
}

/* 횟수에 넣지 않는 보통 쉼 */
static state_t begin_resting(port_t *p)
{
    p->long_rest = false;
    return ST_RESTING;
}

/* 충전 중 집 여유가 모자라 쉼 (4.3절) */
static state_t begin_resting_no_room(port_t *p)
{
    p->long_rest = p->rest_age[1] <= REST_WINDOW_CYCLES;
    p->rest_age[1] = p->rest_age[0];
    p->rest_age[0] = 0;
    return ST_RESTING;
}

/* 복귀 대기 (4.9절). 이 동안에는 충전을 시작하지 않는다. */
static bool is_back_waiting(const port_t *p, const port_in_t *in)
{
    return p->back && in->back_hold;
}

/* 시작 판단: 이번 주기에 여유가 확인되면 이어진 시간을 보지 않고 바로 충전한다. */
static state_t try_start(port_t *p, const port_in_t *in, const home_t *home)
{
    if (is_back_waiting(p, in)) {
        return begin_resting(p);
    }
    const bool solar_ok = !in->solar || s_solar_cycles > 0u;
    return (s_room_cycles > 0u && home->guest_da >= CHARGE_MIN_DA && solar_ok) ? begin_charging(p) : begin_resting(p);
}

/* R5 */
static state_t continue_charging(port_t *p, const port_in_t *in, const home_t *home)
{
    if (in->car == CAR_NOT_READY) {
        return ST_PLUGGED;
    }
    const bool over = in->meas_da > p->prev_offer_da + OVER_MARGIN_DA;
    p->over_cycles = over ? count_up(p->over_cycles) : 0u;
    /* 처음 초과한 주기가 0초이므로 경과 주기 수는 over_cycles - 1 */
    if (p->over_cycles > OVER_MAX_CYCLES + 1u) {
        return ST_PLUGGED;
    }
    if (over && home->over_limit && p->lowered_age > LOWERED_CYCLES) {
        return ST_PLUGGED;  /* 즉시 차단 */
    }
    if (s_bad_cycles > LOAD_BAD_MAX_CYCLES + 1u) {
        return begin_resting(p);
    }
    if (home->room_da < CHARGE_MIN_DA) {
        return begin_resting_no_room(p);
    }
    if (home->guest_da < CHARGE_MIN_DA) {
        return begin_resting(p);  /* 옆 커넥터의 시험에 6A를 내준다 */
    }
    if (in->solar && home->spare_da < CHARGE_MIN_DA && p->boost_cycles >= BOOST_MAX_CYCLES) {
        return begin_resting(p);
    }
    return ST_CHARGING;
}

/* R5a */
static state_t continue_resting(port_t *p, const port_in_t *in, const home_t *home, bool start_edge)
{
    if (start_edge && p->charged) {
        return ST_PLUGGED;  /* 요청 취소. 아직 충전한 적이 없으면 누름을 무시한다 */
    }
    const bool rested = !p->long_rest || p->rest_age[0] >= LONG_REST_CYCLES;
    const bool solar_ok = !in->solar || s_solar_cycles > SOLAR_RESUME_CYCLES;
    /* 옆에서 시험하는 동안에는 시험과 이 차에 6A씩 줄 여유가 이어져야 한다. */
    const uint32_t room_cycles = home->testing ? s_wide_cycles : s_room_cycles;
    if (in->car == CAR_REQUEST && room_cycles > RESUME_CYCLES && rested && solar_ok
        && !is_back_waiting(p, in)) {
        return begin_charging(p);
    }
    return ST_RESTING;
}

/* R7 */
static state_t continue_waiting(port_t *p, const port_in_t *in, const home_t *home)
{
    if ((in->real_sched == SCHED_OFF || p->service) && p->wait_cycles > WAIT_MAX_CYCLES) {
        return ST_PLUGGED;
    }
    return (in->car == CAR_REQUEST) ? try_start(p, in, home) : ST_WAITING;
}

/* 고장 중에 R1~R4a에 해당하지 않을 때의 돌아갈 상태 (4.5절) */
static state_t continue_fault(const port_t *p, const port_in_t *in)
{
    if (p->state == ST_NONE || p->state == ST_DONE) {
        return ST_PLUGGED;
    }
    /* 정지로 건너뛴 예약은 고장 중에 예약을 끄더라도 되살아나지 않는다. */
    if (p->state == ST_SCHEDULED
        && ((in->sched == SCHED_OFF && p->skip_next) || (in->sched == SCHED_INSIDE && p->no_auto))) {
        return ST_PLUGGED;
    }
    return p->state;
}

/* 4.1절. 규칙을 위에서부터 검사해 처음 해당하는 하나만 적용한다. 고장이면 돌아갈 상태를 정한다.
 * 다른 커넥터의 기억은 보지 않으므로 A와 B의 계산 순서는 결과와 관계없다. */
static state_t decide(port_t *p, const port_in_t *in, const home_t *home)
{
    const bool start_edge = is_start_edge(p, in);
    const bool restart = p->restart && in->start;
    /* 예약 끔 시작과 우선 시작. 정지로 건너뛰기로 한 차는 예약을 꺼도 저절로 시작하지 않는다. */
    const bool sched_dropped = in->sched == SCHED_OFF && p->state == ST_SCHEDULED && !p->skip_next;
    state_t next;

    if (in->skip_sched == SCHED_INSIDE && p->skip_next) {
        p->no_auto = true;  /* 건너뛸 예약 시간이 되었다 */
        p->skip_next = false;
    }
    const bool auto_start = (in->sched == SCHED_INSIDE && !p->no_auto && !p->need_press) || sched_dropped;

    /* 정지가 눌린 동안(R3)에만 재시작 예약이 다음 주기로 이어진다.
     * R5, R5a, R5b, R7, R8에 이를 때는 재시작 예약이 있을 수 없으므로 먼저 지워도 된다. */
    p->restart = false;
    p->requested = false;
    p->fresh = false;

    if (!is_car_present(in->car)) {  /* R1. 인증과 잠금은 forget_card에서 이미 지웠다 */
        forget_rests(p);
        p->fault_count = 0;
        p->hot_cap_da = 0;
        p->need_press = p->need_press && p->need_reset;
        p->ask_press = p->ask_press && p->need_reset;
        p->ask_no_auto = false;
        p->back = false;
        drop_ext(p);
        p->just_released = false;
        return ST_NONE;
    }
    if (in->car == CAR_FULL) {  /* R2 */
        p->no_auto = true;
        drop_ext(p);
        return ST_DONE;
    }
    if (in->stop && (!is_held(p) || p->state == ST_SCHEDULED)) {  /* R3. 잠겨 있으면 정지는 듣지 않는다 */
        p->restart = !p->faulted && !is_cardless_service(p)
                  && (restart || (is_active(p->state) && in->start && p->prev_start));
        p->no_auto = true;
        drop_ext(p);
        if (p->state == ST_SCHEDULED && in->sched != SCHED_INSIDE) {
            p->skip_next = true;
        }
        return (is_held(p) && in->sched == SCHED_OUTSIDE) ? ST_SCHEDULED : ST_PLUGGED;
    }
    if (!is_cable_ok(in->cable_da)) {  /* R4 */
        p->no_auto = p->no_auto || is_active(p->state);
        drop_ext(p);
        return ST_PLUGGED;
    }
    if (in->sched != SCHED_OFF && in->sched != SCHED_INSIDE) {  /* R4a */
        return (in->sched == SCHED_OUTSIDE && is_authorized(p)) ? ST_SCHEDULED : ST_PLUGGED;
    }
    if (p->faulted) {
        return continue_fault(p, in);
    }
    if (p->state == ST_CHARGING || p->state == ST_RESTING) {
        next = (p->state == ST_CHARGING) ? continue_charging(p, in, home)
                                         : continue_resting(p, in, home, start_edge);
        /* 차가 요구를 거둠, 초과 사용, 취소: 시작을 새로 눌러야 한다 */
        if (next == ST_PLUGGED) {
            p->no_auto = true;
            drop_ext(p);
        }
        return next;
    }
    if (p->state == ST_TURN || p->state == ST_JOINING) {  /* R5b */
        return (in->car == CAR_REQUEST) ? try_start(p, in, home) : begin_resting(p);
    }
    if (is_authorized(p)
        && (start_edge || restart || (auto_start && p->state != ST_WAITING))) {  /* R6 */
        p->requested = true;
        p->charged = false;
        p->fresh = start_edge || auto_start;
        p->yield_left = 0;
        p->hot_cap_da = 0;
        p->boost_cycles = 0;
        p->request_min = 0;
        p->need_press = p->need_press && !start_edge;
        p->ask_press = p->ask_press && !start_edge;
        p->ask_no_auto = false;
        if (start_edge && p->back_idle) {
            p->back = false;  /* 이어서 하려던 차가 아니므로 기다리지 않는다 */
        }
        if (in->car == CAR_REQUEST || is_back_waiting(p, in)) {
            return try_start(p, in, home);
        }
        p->wait_cycles = 0;
        return ST_WAITING;
    }
    if (p->state == ST_WAITING) {
        return continue_waiting(p, in, home);
    }
    return ST_PLUGGED;  /* R8 */
}

/* 자동 시작 멈춤과 건너뛰기를 지울 조건. 같은 주기에 만들었어도 지우는 것이 우선한다.
 * 카드에 의한 건너뛰기 삭제는 handle_card에서 이미 끝났고, 그 뒤의 정지로 만든 것은 남긴다. */
static void release_auto(port_t *p, const port_in_t *in, state_t next)
{
    const bool window_open = in->real_sched == SCHED_INSIDE || in->real_sched == SCHED_UNKNOWN;
    if (!window_open || p->requested || p->card_reset || next == ST_NONE) {
        p->no_auto = false;
    }
    if (in->skip_sched == SCHED_OFF || next == ST_NONE) {
        p->skip_next = false;
    }
}

/* 태양광 몫 커넥터 수 (C10) */
static int count_solar(const port_in_t in[PORTS], const bool share[PORTS])
{
    return (share[A] && in[A].solar ? 1 : 0) + (share[B] && in[B].solar ? 1 : 0);
}

/* 태양광 부족 (4.6절). 태양광 몫 커넥터가 있을 때만 뜻이 있다. */
static bool is_solar_short(int solar_ports, const home_t *home)
{
    return home->spare_da < ((solar_ports == PORTS) ? home->pair_da : CHARGE_MIN_DA);
}

static int32_t min32(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

/* C7의 계산값. share[i]는 커넥터 i가 몫 커넥터인지이며, 하나 이상이어야 한다. */
static int32_t split_room(const port_in_t in[PORTS], const bool share[PORTS], const home_t *home)
{
    const int solar_ports = count_solar(in, share);
    int32_t result = (share[A] && share[B]) ? home->guest_da / 2 : home->guest_da;

    for (int i = 0; i < PORTS; i++) {
        if (share[i] && in[i].cable_da < result) {
            result = in[i].cable_da;
        }
    }
    if (solar_ports > 0) {  /* C10. 모자라면 사 온 전기를 보태 6A로 잇는다 */
        const int32_t cap = is_solar_short(solar_ports, home) ? CHARGE_MIN_DA
                                                              : home->spare_da / solar_ports;
        if (cap < result) {
            result = cap;
        }
    }
    return result;
}

/* 이 커넥터의 케이블과 과열 상한 가운데 작은 값 (C11) */
static int32_t port_cap(int port, const port_in_t in[PORTS])
{
    const int32_t hot_cap = s_port[port].hot_cap_da;
    return (hot_cap > 0 && hot_cap < in[port].cable_da) ? hot_cap : in[port].cable_da;
}

/* C11의 목표값. prio는 우선인 커넥터이고, 두 커넥터가 모두 몫 커넥터이다. */
static void prio_targets(int32_t target[PORTS], int prio, const port_in_t in[PORTS], const home_t *home)
{
    const int other = PORTS - 1 - prio;
    const int32_t prio_cap = port_cap(prio, in);
    int32_t other_cap = port_cap(other, in);

    if (in[other].solar) {  /* C10. 우선인 쪽은 태양광 적용이 아니다 */
        other_cap = min32(other_cap, is_solar_short(1, home) ? CHARGE_MIN_DA : home->spare_da);
    }
    target[prio] = min32(prio_cap, home->room_da - min32(home->room_da / PRIO_PARTS, other_cap));
    target[other] = min32(other_cap, home->room_da - target[prio]);
}

/* 4.6절 "두 대의 자리". 태양광이 두 대분에 모자라면 6A보다 낮게 나누지 않고 한 대를 쉬게 한다. */
static void seat_solar(state_t next[PORTS], const port_in_t in[PORTS], const home_t *home)
{
    if (!in[A].solar || !in[B].solar || next[A] != ST_CHARGING || next[B] != ST_CHARGING) {
        return;
    }
    const bool a_kept = s_port[A].state == ST_CHARGING;
    const bool b_kept = s_port[B].state == ST_CHARGING;

    if (a_kept && b_kept) {  /* K1 */
        const bool a_spent = s_port[A].boost_cycles >= BOOST_MAX_CYCLES;
        const bool b_spent = s_port[B].boost_cycles >= BOOST_MAX_CYCLES;
        if (home->spare_da < home->pair_da && (a_spent || b_spent)) {
            const int rest = b_spent ? B : A;
            next[rest] = begin_resting(&s_port[rest]);
        }
        return;
    }
    /* K2. 충전하던 차가 먼저이고, 둘 다 새로 들어오면 양보 중인 쪽이나 B가 나중이다 */
    const bool a_late = b_kept || (!a_kept && s_port[A].yield_left > 0u);
    const int late = a_late ? A : B;
    const uint32_t needed = (s_port[late].state == ST_RESTING) ? SOLAR_RESUME_CYCLES : 0u;
    if (s_pair_cycles <= needed) {
        next[late] = begin_resting(&s_port[late]);
    }
}

/* 보탬 누적을 센다. 켜는 시점(4.2절)까지 정해진 뒤 부른다. */
static void count_boost(const state_t next[PORTS], const port_in_t in[PORTS], const bool share[PORTS],
                        const home_t *home)
{
    const bool lacking = is_solar_short(count_solar(in, share), home);

    for (int i = 0; i < PORTS; i++) {
        if (next[i] == ST_CHARGING && in[i].solar && lacking) {
            s_port[i].boost_cycles = count_up(s_port[i].boost_cycles);
        }
    }
}

/* 양보하는 동안의 순서 대기. J1의 10초는 이미 재고 있을 때만 함께 채운다. */
static state_t yield_turn(port_t *p)
{
    if (p->state != ST_TURN) {
        p->hold_cycles = TURN_CYCLES;
    }
    return ST_TURN;
}

/* 둘로 나눌 때 커넥터 port에 줄 전류. 켜는 시점(J4)의 판단에 쓴다. */
static int32_t two_way_share(int port, const port_in_t in[PORTS], const home_t *home)
{
    static const bool both[PORTS] = {true, true};
    const int prio = prio_port();
    int32_t target[PORTS];

    if (prio == NO_PORT) {
        return split_room(in, both, home);
    }
    prio_targets(target, prio, in, home);
    return target[port];
}

/* J2~J4. 다른 커넥터가 충전을 이어 가는 중에 port가 새로 충전하려 할 때의 상태 */
static state_t join(int port, const port_in_t in[PORTS], const home_t *home)
{
    port_t *p = &s_port[port];
    const int kept = PORTS - 1 - port;

    if (p->yield_left > 0u) {  /* D1, D2 */
        return yield_turn(p);
    }
    if (p->state == ST_TURN && p->hold_cycles < TURN_CYCLES && !p->prio) {  /* J2 */
        return ST_TURN;
    }
    if (p->state == ST_JOINING) {  /* J3 */
        return (p->hold_cycles < JOIN_CYCLES) ? ST_JOINING : ST_CHARGING;
    }
    if (two_way_share(kept, in, home) < s_port[kept].prev_offer_da) {  /* J4 */
        p->hold_cycles = 0;
        return ST_JOINING;
    }
    return ST_CHARGING;
}

/* D2. 다 찬 뒤 다시 요청한 커넥터는, 다른 커넥터가 충전을 이어 가고 있으면 누른 때부터 양보한다. */
static void yield_refill(const state_t next[PORTS])
{
    for (int i = 0; i < PORTS; i++) {
        const int other = PORTS - 1 - i;
        if (s_port[i].requested && s_port[i].was_full
            && next[other] == ST_CHARGING && s_port[other].state == ST_CHARGING) {
            s_port[i].yield_left = YIELD_REFILL_CYCLES;
        }
    }
}

/* D1. 우선이어도 양보하는 쪽은 B이다. */
static void yield_together(const state_t next[PORTS])
{
    if (next[A] == ST_CHARGING && next[B] == ST_CHARGING && s_port[A].fresh && s_port[B].fresh) {
        s_port[B].yield_left = YIELD_TOGETHER_CYCLES;
    }
}

/* D3에서 먼저 켤 쪽 (4.9절) */
static int first_back(const port_in_t in[PORTS], int32_t clock_min)
{
    if (prio_port() != NO_PORT) {
        return prio_port();
    }
    const bool sched_a = in[A].sched_on && !s_port[A].service;
    const bool sched_b = in[B].sched_on && !s_port[B].service;
    if (sched_a != sched_b) {
        return sched_a ? A : B;
    }
    if (!sched_a) {
        return A;
    }
    /* 끝 시각까지 남은 분, 1~DAY_MIN. 충전하려면 시각과 설정이 정상이어야 하므로 범위 안의 값이다. */
    const int32_t left_a = DAY_MIN - (clock_min - in[A].sched_end_min + DAY_MIN) % DAY_MIN;
    const int32_t left_b = DAY_MIN - (clock_min - in[B].sched_end_min + DAY_MIN) % DAY_MIN;
    return (left_b < left_a) ? B : A;
}

/* D3. 정전 뒤 둘이 함께 이어서 하게 되면 나중 쪽을 쉬게 한다. 1분은 back_hold가 지킨다. */
static void space_backs(state_t next[PORTS], const port_in_t in[PORTS], int32_t clock_min)
{
    if (next[A] == ST_CHARGING && next[B] == ST_CHARGING && s_port[A].back && s_port[B].back) {
        const int late = PORTS - 1 - first_back(in, clock_min);
        next[late] = begin_resting(&s_port[late]);
    }
}

/* 두 커넥터가 같은 주기에 새로 충전하려 할 때 (J0, J1, J5) */
static void start_together(state_t next[PORTS], int32_t room_da)
{
    const int late = s_port[B].prio ? A : B;  /* 함께 재개할 때 나중에 켜는 쪽 */

    /* 양보하던 쪽은 함께 쉬었다가 재개할 때에도 남은 시간 동안 끼어들지 않는다. 양보는 한쪽만 한다. */
    for (int i = 0; i < PORTS; i++) {
        if (s_port[i].yield_left > 0u) {
            next[i] = yield_turn(&s_port[i]);
            if (i != late) {
                return;
            }
        }
    }
    if (s_port[A].state == ST_RESTING && s_port[B].state == ST_RESTING
        && room_da >= TURNS_MIN_DA) {  /* J1 */
        s_port[late].hold_cycles = 0;
        next[late] = ST_TURN;
    }
}

/* bugs/7.md 2번. 반씩 나누면 둘 다 6A가 안 될 때 태양광 차에 다 주고 보통 차를 쉬게 한다.
 * 쉬던 보통 차는 여유나 해가 잠깐 바뀐 것으로는 돌아오지 않게 하여 붙었다 끊겼다 하지 않는다. */
static void prefer_solar(state_t next[PORTS], const port_in_t in[PORTS], const home_t *home)
{
    if (next[A] != ST_CHARGING || next[B] != ST_CHARGING || in[A].solar == in[B].solar
        || prio_port() != NO_PORT) {
        return;
    }
    const int sun = in[A].solar ? A : B;
    const int plain = PORTS - 1 - sun;
    if (in[plain].sched == SCHED_INSIDE || s_port[sun].yield_left > 0u) {
        return;  /* 예약이 먼저이고, 양보 중인 태양광 차(D1, D2)는 아직 차례가 아니다 */
    }
    const bool resting = s_port[plain].state == ST_RESTING;
    const bool wide = resting ? s_wide_cycles > RESUME_CYCLES : home->room_da >= TWO_MIN_DA;
    const bool dim = resting ? s_dim_cycles > DIM_CYCLES : home->spare_da < CHARGE_MIN_DA;
    if (!wide && !dim) {
        next[plain] = begin_resting(&s_port[plain]);
    }
}

/* 4.8절 "좁은 집". 우선인 쪽에 두 배를 주면 다른 쪽에 6A를 줄 수 없을 때 다른 쪽을 쉬게 한다.
 * 지속 시간을 재므로 매 주기 부른다. */
static void prefer_prio(state_t next[PORTS], const port_in_t in[PORTS], const home_t *home)
{
    const int prio = prio_port();

    if (prio == NO_PORT) {
        s_prio_cycles = 0;
        return;
    }
    const int other = PORTS - 1 - prio;
    const bool wide = home->room_da >= CHARGE_MIN_DA + min32(port_cap(prio, in), PRIO_FULL_DA);
    if (prio != s_prio_port) {
        s_prio_cycles = 0;
    }
    s_prio_cycles = (wide && s_bad_cycles == 0u) ? count_up(s_prio_cycles) : 0u;

    if (next[A] != ST_CHARGING || next[B] != ST_CHARGING || s_port[prio].yield_left > 0u) {
        return;
    }
    if (!wide || (s_port[other].state == ST_RESTING && s_prio_cycles <= RESUME_CYCLES)) {
        next[other] = begin_resting(&s_port[other]);
    }
}

/* 4.2절. next는 4.1절의 결과이고, 켜는 시점을 늦춰야 하면 고친다. */
static void stagger(state_t next[PORTS], const port_in_t in[PORTS], const home_t *home, int32_t clock_min)
{
    yield_refill(next);
    prefer_solar(next, in, home);
    space_backs(next, in, clock_min);
    yield_together(next);
    prefer_prio(next, in, home);

    if (next[A] != ST_CHARGING || next[B] != ST_CHARGING) {
        return;  /* J5 */
    }
    const bool a_kept = s_port[A].state == ST_CHARGING;
    const bool b_kept = s_port[B].state == ST_CHARGING;
    if (!a_kept && !b_kept) {
        start_together(next, home->room_da);
    } else if (!a_kept) {
        next[A] = join(A, in, home);
    } else if (!b_kept) {
        next[B] = join(B, in, home);
    }
}

static bool is_kept(int port, const state_t next[PORTS])
{
    return next[port] == ST_CHARGING && s_port[port].state == ST_CHARGING;
}

/* C7의 공통 전류. share 중 하나는 참이어야 한다. */
static int32_t common_offer(const state_t next[PORTS], const port_in_t in[PORTS], const bool share[PORTS],
                            const home_t *home)
{
    const bool one_hot = (s_port[A].hot_cap_da > 0) != (s_port[B].hot_cap_da > 0);
    const bool both_kept = is_kept(A, next) && is_kept(B, next);
    int32_t offer = split_room(in, share, home);

    for (int i = 0; i < PORTS; i++) {
        /* 뜨거운 커넥터의 낮춘 전류가 다른 쪽을 끌어내리지 않게 직전 몫 전류에서 올리고,
         * 직전에 C11로 나눠 몫이 달랐으면 과열 상한이 있는 쪽은 보지 않는다. */
        const bool skipped = both_kept && one_hot && s_port[i].hot_cap_da > 0;
        if (is_kept(i, next) && !skipped) {
            offer = min32(offer, s_port[i].prev_share_da + RAMP_DA);
        }
    }
    return offer;
}

/* C11의 몫 전류. 뜨거운 채 새로 켜지는 커넥터의 과열 상한도 여기서 정한다. */
static void prio_shares(int32_t amps[PORTS], int prio, const state_t next[PORTS],
                        const port_in_t in[PORTS], const home_t *home)
{
    const int other = PORTS - 1 - prio;

    prio_targets(amps, prio, in, home);
    for (int i = 0; i < PORTS; i++) {
        if (next[i] == ST_CHARGING && s_port[i].hot && s_port[i].hot_cap_da == 0) {
            s_port[i].hot_cap_da = hot_cap_of(amps[i]);
        }
    }
    prio_targets(amps, prio, in, home);
    for (int i = 0; i < PORTS; i++) {
        if (is_kept(i, next)) {
            amps[i] = min32(amps[i], s_port[i].prev_share_da + RAMP_DA);
        }
    }
    /* 우선인 쪽이 올라가는 동안에도 두 배를 지킨다. 다른 쪽을 6A 밑으로 낮추지는 않는다. */
    if (amps[prio] < port_cap(prio, in)) {
        const int32_t half = amps[prio] / 2;
        amps[other] = min32(amps[other], (half > CHARGE_MIN_DA) ? half : CHARGE_MIN_DA);
    }
}

/* 커넥터마다의 몫 전류 (C7, C11). 몫 커넥터가 아니면 0 */
static void share_room(int32_t amps[PORTS], const state_t next[PORTS], const port_in_t in[PORTS],
                       const bool share[PORTS], const home_t *home)
{
    const int prio = prio_port();

    amps[A] = 0;
    amps[B] = 0;
    if (share[A] && share[B] && prio != NO_PORT) {
        prio_shares(amps, prio, next, in, home);
    } else if (share[A] || share[B]) {
        const int32_t common = common_offer(next, in, share, home);
        amps[A] = share[A] ? common : 0;
        amps[B] = share[B] ? common : 0;
    }
}

/* 이 커넥터에 출력할 전류. 뜨거우면 몫 전류보다 낮추고, 식은 뒤에는 천천히 되돌린다 (C9). */
static int32_t port_offer(port_t *p, state_t next, int32_t share_da)
{
    int32_t offer = share_da;

    if (next != ST_CHARGING) {
        return 0;
    }
    if (p->hot && p->hot_cap_da == 0) {
        p->hot_cap_da = hot_cap_of(share_da);  /* 뜨거운 채 시작 */
    }
    if (p->hot && offer > p->hot_cap_da) {
        offer = p->hot_cap_da;
    }
    if (p->state == ST_CHARGING && offer > p->prev_offer_da + RAMP_DA) {
        offer = p->prev_offer_da + RAMP_DA;
    }
    return offer;
}

/* 요청이 끝나면 정비 충전도 끝난다 (4.10.1절). 카드가 없던 것이면 잠금도 풀린다. */
static void settle_service(port_t *p, state_t next)
{
    if (next == ST_NONE || next == ST_PLUGGED || next == ST_DONE) {
        if (is_cardless_service(p)) {
            p->locked = false;
        }
        p->service = false;
    }
}

/* 4.2.1절. 카드로 시작한 충전의 잠금은 카드나 고장으로만 풀리고, 잠기지 않은 채 요청이 끝나면 인증을 지운다. */
static void settle_lock(port_t *p, sched_t sched, state_t next)
{
    if (next == ST_CHARGING) {
        p->locked = true;
        p->lock_held = false;
    }
    const bool ended = sched == SCHED_OFF && !p->restart && (next == ST_PLUGGED || next == ST_DONE);
    if (!is_held(p) && (next == ST_NONE || ended)) {
        p->user = CARD_NONE;
    }
}

/* 복귀 표시를 지운다 (4.9절). 고장 중의 state는 돌아갈 상태이므로 보지 않는다. */
static void settle_back(port_t *p, sched_t real_sched, state_t next)
{
    if (!p->back) {
        return;
    }
    if (next == ST_CHARGING) {
        p->back = false;
        p->back_on_age = 0;
    } else if (s_uptime >= RESUME_HOLD_CYCLES && !p->faulted && real_sched != SCHED_UNKNOWN
               && (next == ST_SCHEDULED || next == ST_PLUGGED || next == ST_DONE)) {
        p->back = false;
    }
}

/* 정해진 상태와 전류를 다음 주기를 위해 기억한다. */
static void commit(port_t *p, state_t next, int32_t offer_da, int32_t share_da, bool start)
{
    if (p->state == ST_CHARGING && next == ST_CHARGING && offer_da < p->prev_offer_da) {
        p->lowered_age = 0;
    }
    if (next == ST_DONE) {
        p->was_full = true;
    } else if (next == ST_NONE || next == ST_CHARGING) {
        p->was_full = false;
    }
    if (next == ST_CHARGING) {
        p->charged = true;
    }
    if (!is_active(next) || next == ST_CHARGING) {
        p->yield_left = 0;  /* 요청이 끝났거나 이미 켜졌다 */
    }
    if (next == ST_NONE || next == ST_PLUGGED || next == ST_DONE) {
        p->prio = false;  /* 요청이 끝났다 (4.8절) */
    }
    p->state = next;
    p->prev_share_da = share_da;
    p->was_on = next == ST_CHARGING;
    p->prev_offer_da = offer_da;
    p->prev_start = start;
}

/* 잠겨 있는 동안은 빼도 되는 줄 알게 하는 꽂힘(1)을 쓰지 않는다. 차가 없으면 늘 풀려 있다. */
static int32_t lamp_of(state_t state, bool locked)
{
    switch (state) {
    case ST_PLUGGED:
        return locked ? 4 : 1;
    case ST_CHARGING:
        return 2;
    case ST_DONE:
        return 3;
    case ST_SCHEDULED:
    case ST_WAITING:
    case ST_RESTING:
    case ST_TURN:
    case ST_JOINING:
        return 4;
    case ST_NONE:
    default:
        return 0;
    }
}

/* 고장 중에는 빼도 되므로 기다리는 중(4)을 쓰지 않는다. */
static int32_t fault_lamp_of(state_t state)
{
    if (state == ST_NONE) {
        return 0;
    }
    return (state == ST_DONE) ? 3 : 1;
}

/* 커넥터 하나의 출력. 이번 주기의 결과를 commit한 뒤의 기억으로 정한다. */
typedef struct {
    int32_t relay, offer_da, lamp, lock, user, fault, need_reset, prio, test_on;
} port_out_t;

static port_out_t output_of(const port_t *p, bool car_present)
{
    if (p->testing) {  /* 인증 카드와 고장이 없는 커넥터만 시험하므로 나머지는 0이다 */
        return (port_out_t){.relay = 1, .offer_da = TEST_DA, .lamp = car_present ? 2 : 0,
                            .lock = 1, .test_on = 1};
    }
    return (port_out_t){
        .relay = p->was_on ? 1 : 0,
        .offer_da = p->prev_offer_da,
        .lamp = p->faulted ? fault_lamp_of(p->state) : lamp_of(p->state, p->locked),
        .lock = p->locked ? 1 : 0,
        .user = p->user,
        .fault = (int32_t)(p->faulted ? p->fault_kind : FAULT_NONE),
        .need_reset = p->need_reset ? 1 : 0,
        .prio = p->prio ? 1 : 0
    };
}

static bool in_range(int32_t value, int32_t max)
{
    return value >= 0 && value <= max;
}

/* 믿을 수 없는 기록은 없는 것(모두 0)으로 한다. 단 리셋 대기는 다른 값이 깨졌어도 남긴다. */
static saved_t check_saved(int32_t saved_ok, saved_t saved)
{
    if (saved_ok != 1 || !in_range(saved.need_reset, 1)) {
        return (saved_t){0};
    }
    if (!in_range(saved.lamp, LAMP_WAITING) || !in_range(saved.user, CARD_MAX)
        || !in_range(saved.prio, 1) || !in_range(saved.fault, FAULT_HEAT)) {
        return (saved_t){.need_reset = saved.need_reset};
    }
    return saved;
}

/* 4.9절의 표. ctrl_init 직후의 기억에 정전 직전의 상태를 되살린다. */
static void restore_port(port_t *p, const saved_t *saved, bool car_present)
{
    const bool has_user = saved->user != CARD_NONE;

    if (saved->fault != FAULT_NONE || saved->need_reset == 1) {
        p->faulted = true;
        p->fault_kind = (saved->fault == FAULT_HEAT) ? FAULT_HEAT : FAULT_LEAK;
        p->need_reset = saved->need_reset == 1;
        if (!has_user) {
            p->state = ST_PLUGGED;
        } else {
            p->state = (saved->lamp == LAMP_DONE) ? ST_DONE : ST_RESTING;
        }
    } else if (has_user && (saved->lamp == LAMP_CHARGING || saved->lamp == LAMP_WAITING)) {
        p->state = ST_RESTING;
    } else if (has_user && (saved->lamp == LAMP_IDLE || saved->lamp == LAMP_DONE)) {
        p->state = (saved->lamp == LAMP_DONE) ? ST_DONE : ST_PLUGGED;
        p->back_idle = true;
    }
    if (!car_present || p->state == ST_NONE) {
        p->state = ST_NONE;
        return;
    }
    const bool resting = p->state == ST_RESTING;
    p->user = saved->user;
    p->back = has_user;
    p->was_full = p->state == ST_DONE;
    p->locked = resting && !p->faulted;
    p->lock_held = p->faulted && (resting || (p->need_reset && has_user));
    p->prio = resting && !p->need_reset && saved->prio == 1;
    p->ask_clock = true;
    p->ask_ext = resting && !p->need_reset;
    p->ask_no_auto = has_user && !resting;
    p->ask_press = p->need_reset;
}

/* 첫 주기에 한 번 부른다. */
static void restore(const ctrl_in_t *in)
{
    const saved_t a = check_saved(in->saved_ok, (saved_t){
        in->saved_lamp_a, in->saved_user_a, in->saved_prio_a, in->saved_fault_a, in->saved_need_reset_a});
    saved_t b = check_saved(in->saved_ok, (saved_t){
        in->saved_lamp_b, in->saved_user_b, in->saved_prio_b, in->saved_fault_b, in->saved_need_reset_b});

    if (a.prio == 1) {
        b.prio = 0;  /* 둘 다 우선인 기록은 있을 수 없다 */
    }
    restore_port(&s_port[A], &a, is_car_present(in->car_a));
    restore_port(&s_port[B], &b, is_car_present(in->car_b));
    s_outage_min = in_range(in->outage_min, OUTAGE_MAX_MIN) ? in->outage_min : 0;
}

/* 시각을 알게 된 첫 주기에, 정전된 때의 예약 시간을 따져 미뤄 둔 표시를 정한다. */
static void resolve_outage(port_t *p, const port_in_t *in, int32_t clock_min)
{
    const sched_t now = judge_sched(in->sched_on, clock_min, in->sched_start_min, in->sched_end_min);

    if (!p->ask_clock || now == SCHED_UNKNOWN) {
        return;
    }
    p->ask_clock = false;
    const int32_t up_min = (int32_t)(s_uptime / CYCLES_PER_MIN);
    const int32_t ago_min = s_outage_min + up_min;  /* 전기가 끊긴 때부터 지금까지 */
    /* 전기가 없는 동안 이번 예약이 시작됨 */
    const bool missed = now == SCHED_INSIDE
                     && (clock_min - in->sched_start_min + DAY_MIN) % DAY_MIN <= ago_min;

    p->no_auto = p->no_auto || (p->ask_no_auto && !missed);
    p->need_press = p->need_press || (p->ask_press && missed);
    if (p->ask_ext && in->sched_on) {
        const int32_t cut_min = ((clock_min - ago_min) % DAY_MIN + DAY_MIN) % DAY_MIN;
        if (judge_sched(true, cut_min, in->sched_start_min, in->sched_end_min) == SCHED_INSIDE) {
            p->ext = true;
            p->ext_left_min = (in->sched_end_min - cut_min + DAY_MIN) % DAY_MIN;
            p->ext_passed_min = up_min;
            p->ext_start_min = in->sched_start_min;
            p->ext_end_min = in->sched_end_min;
        }
    }
    p->ask_ext = false;
    p->ask_no_auto = false;
    p->ask_press = false;
}

/* 예약 연장이 끝났는지 본다. 끝나면 이번 주기의 예약 판단부터 달라진다. */
static void update_ext(port_t *p, const port_in_t *in, int32_t passed_min)
{
    if (!p->ext) {
        return;
    }
    p->ext_passed_min += passed_min;  /* 하루 안에 끝나므로 넘치지 않는다 */
    if (p->ext_passed_min >= p->ext_left_min || !in->sched_on
        || in->sched_start_min != p->ext_start_min || in->sched_end_min != p->ext_end_min) {
        p->ext = false;
    }
}

/* 예약 연장까지 넣은 이번 주기의 예약 판단 */
static sched_t sched_of(const port_t *p, const port_in_t *in, int32_t clock_min)
{
    const sched_t sched = judge_sched(in->sched_on, clock_min, in->sched_start_min, in->sched_end_min);
    return (sched == SCHED_OUTSIDE && p->ext) ? SCHED_INSIDE : sched;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    port_in_t pin[PORTS] = {
        {
            .car = in->car_a,
            .start = in->start_btn_a == 1,
            .stop = in->stop_btn_a != 0,
            .cable_da = in->cable_a_da,
            .meas_da = in->meas_a_da,
            .sched_on = in->sched_on_a != 0,
            .sched_start_min = in->sched_start_a_min,
            .sched_end_min = in->sched_end_a_min,
            .leak = in->leak_a != 0,
            .temp_dc = in->temp_a_dc,
            .solar_on = in->solar_on_a != 0,
            .prio_edge = in->prio_btn_a == 1 && !s_port[A].prev_prio_btn,
            .test_edge = in->test_btn_a == 1 && !s_port[A].prev_test_btn
        },
        {
            .car = in->car_b,
            .start = in->start_btn_b == 1,
            .stop = in->stop_btn_b != 0,
            .cable_da = in->cable_b_da,
            .meas_da = in->meas_b_da,
            .sched_on = in->sched_on_b != 0,
            .sched_start_min = in->sched_start_b_min,
            .sched_end_min = in->sched_end_b_min,
            .leak = in->leak_b != 0,
            .temp_dc = in->temp_b_dc,
            .solar_on = in->solar_on_b != 0,
            .prio_edge = in->prio_btn_b == 1 && !s_port[B].prev_prio_btn,
            .test_edge = in->test_btn_b == 1 && !s_port[B].prev_test_btn
        }
    };
    const bool service_on = in->service_key == 1;
    const bool reset_edge = service_on && in->reset_btn == 1 && !s_prev_reset;
    state_t next[PORTS];
    bool share[PORTS];     /* 몫 커넥터 (C7) */
    int32_t amps[PORTS];   /* 몫 전류 */

    if (s_running) {
        s_uptime = count_up(s_uptime);
    } else {
        s_running = true;
        restore(in);
    }
    const int32_t passed_min = minutes_passed(in->clock_min);
    s_port[A].prev_prio_btn = in->prio_btn_a == 1;
    s_port[B].prev_prio_btn = in->prio_btn_b == 1;
    s_port[A].prev_test_btn = in->test_btn_a == 1;
    s_port[B].prev_test_btn = in->test_btn_b == 1;
    s_prev_reset = in->reset_btn == 1;
    for (int i = 0; i < PORTS; i++) {
        update_ages(&s_port[i]);
        update_ext(&s_port[i], &pin[i], passed_min);
        resolve_outage(&s_port[i], &pin[i], in->clock_min);
        pin[i].real_sched = sched_of(&s_port[i], &pin[i], in->clock_min);
        update_fault(&s_port[i], &pin[i], reset_edge);
        update_hot(&s_port[i], pin[i].temp_dc);
        if (!service_on) {
            end_service(&s_port[i]);
        }
    }
    for (int i = 0; i < PORTS; i++) {
        pin[i].back_hold = s_uptime < RESUME_HOLD_CYCLES
                        || s_port[PORTS - 1 - i].back_on_age < RESUME_GAP_CYCLES;
    }
    apply_overrides(pin);
    for (int i = 0; i < PORTS; i++) {
        expire_request(&s_port[i], &pin[i], passed_min);
    }
    handle_card(in->card_id, pin);
    for (int i = 0; i < PORTS && service_on; i++) {
        begin_service(&s_port[i], &pin[i]);
    }
    update_prio(pin);
    apply_overrides(pin);
    home_t home = update_home(in);
    update_tests(pin, service_on, &home);

    for (int i = 0; i < PORTS; i++) {
        next[i] = decide(&s_port[i], &pin[i], &home);
        release_auto(&s_port[i], &pin[i], next[i]);
    }
    seat_solar(next, pin, &home);
    stagger(next, pin, &home, in->clock_min);

    for (int i = 0; i < PORTS; i++) {
        share[i] = next[i] == ST_CHARGING || next[i] == ST_JOINING;
    }
    count_boost(next, pin, share, &home);
    share_room(amps, next, pin, share, &home);
    for (int i = 0; i < PORTS; i++) {
        settle_service(&s_port[i], next[i]);
        settle_lock(&s_port[i], pin[i].real_sched, next[i]);
        settle_back(&s_port[i], pin[i].real_sched, next[i]);
        commit(&s_port[i], next[i], port_offer(&s_port[i], next[i], amps[i]), amps[i], pin[i].start);
    }
    s_prio_port = prio_port();

    const port_out_t a = output_of(&s_port[A], is_car_present(in->car_a));
    const port_out_t b = output_of(&s_port[B], is_car_present(in->car_b));
    out->relay_a = a.relay;
    out->offer_a_da = a.offer_da;
    out->lamp_a = a.lamp;
    out->lock_a = a.lock;
    out->user_a = a.user;
    out->fault_a = a.fault;
    out->need_reset_a = a.need_reset;
    out->prio_a = a.prio;
    out->test_on_a = a.test_on;
    out->relay_b = b.relay;
    out->offer_b_da = b.offer_da;
    out->lamp_b = b.lamp;
    out->lock_b = b.lock;
    out->user_b = b.user;
    out->fault_b = b.fault;
    out->need_reset_b = b.need_reset;
    out->prio_b = b.prio;
    out->test_on_b = b.test_on;
    out->service_on = service_on ? 1 : 0;
    out->card_msg = card_msg_of(in->card_id);
}
