/* 충전 제어기. 절/표 번호는 requirements.md를 가리킨다.
 * "신고 3-n"은 bugs/3.md의 n번이다. */
#include "controller.h"

#include <stdbool.h>

enum { CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_HEAT = 2 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define CABLE_MIN_DA     60
#define CABLE_MAX_DA     320
#define ROOM_MIN_DA      60   /* 두 대를 합친 여유가 이보다 작으면 아무도 충전하지 않음 */
#define OFFER_STEP_DA    1    /* 충전 중에 올릴 때 한 호출에 올리는 양 */
#define LIMIT_MIN_DA     100  /* 집 한도가 이보다 작으면 LIMIT_DEFAULT_DA로 봄 */
#define LIMIT_MAX_DA     1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MIN_DA      0
#define LOAD_MAX_DA      1000
#define OVER_MARGIN_DA   10   /* 이만큼까지는 초과가 아님 */
#define OVER_LIMIT_TICKS 50u  /* 5.0초까지 유지, 그 다음 호출에서 끊음 */
#define WAIT_LIMIT_TICKS 600u /* 60.0초까지 유효, 그 다음 호출에서 취소 */
#define LOAD_HOLD_TICKS  600u /* 60.0초까지 마지막 정상값을 씀 */
#define ROOM_HOLD_TICKS  100u /* 쉬었다가 다시 시작하려면 여유가 10.0초 이어져야 함 */
#define JOIN_TICKS       10u  /* 다른 차의 전류를 낮춘 뒤 릴레이를 붙일 때까지 1.0초 */
#define TURN_RESUME_TICKS  100u  /* 함께 쉬다가 이어 갈 때 B는 A보다 10초 늦게 붙음 (신고 3-1) */
#define TURN_START_TICKS   300u  /* 시작을 함께 눌렀을 때 B는 A보다 30초 늦게 붙음 (신고 3-2) */
#define TURN_REFILL_TICKS  6000u /* 다 찼던 차는 10분 기다렸다가 끼어듦 (신고 3-4) */
#define PAUSE_WINDOW_TICKS 36000u /* 1시간. 이 안에 세 번째로 쉬면 오래 쉼 */
#define PAUSE_LONG_TICKS   3000u  /* 오래 쉴 때는 쉬기 시작한 뒤 5분은 지나야 함 */

#define ROOM_TURN_DA       120    /* 함께 쉬던 두 대는 여유가 이 이상일 때만 차례를 둠 (답변 51).
                                   * 한 대만 태양광 적용이면 이보다 작을 때 함께 충전하지 않음 (답변 78) */
#define SOLAR_MIN_DA       60     /* 남는 태양광이 이보다 작으면 모자란 것 */
#define SOLAR_MAX_DA       500
#define SUN_HOLD_TICKS     600u   /* 태양광으로 시작하려면 해가 60.0초 이어져야 함 */
#define BRIDGE_LIMIT_TICKS 6000u  /* 요청 하나에서 사 온 전기를 보태 버티는 시간의 합 10분 */
#define DAY_MINUTES        1440
#define SHARE_MIN_DA       60     /* 우선 차 옆에서 이만큼은 받아야 함께 충전함 (6.9절) */

#define RECOVER_TICKS      3000u  /* 정전 뒤 이어서 충전하기까지 5분 (6.10절) */
#define RECOVER_GAP_TICKS  600u   /* 정전 뒤 두 대가 붙는 간격 1분 */
#define MINUTE_TICKS       600u
#define OUTAGE_MAX_MIN     10000

#define CARD_NONE          0
#define CARD_MAX           50     /* 등록된 카드는 1~CARD_MAX */
#define CARD_VALID_TICKS   6000u  /* 카드를 댄 뒤 600.0초까지 유효, 그 다음 호출에서 없어짐 */
#define MSG_HOLD_TICKS     30u    /* 카드를 뗀 뒤 안내를 더 보이는 시간 3초 */

#define TEMP_FAULT_DC      900    /* 이보다 뜨거우면 고장. 정확히 90.0도는 아님 */
#define TEMP_SENSOR_MIN_DC (-400) /* 이보다 낮은 값은 센서 이상. 과열과 같은 고장으로 봄 */
#define TEMP_HOT_DC        800    /* 이보다 뜨거우면 전류를 낮춤 */
#define TEMP_COOL_DC       750    /* 이보다 식으면 되돌림 */
#define DERATE_MIN_DA      60     /* 뜨거워서 낮출 때의 하한 */
#define FAULT_CLEAR_TICKS  600u   /* 원인이 없어진 뒤 60.0초의 호출에서 복귀 */
#define FAULT_COUNT_MAX    3u     /* 이만큼 고장 나면 사람의 리셋을 기다림 */

#define TEST_DA            60     /* 시험 전류 (6.11절) */
#define TEST_TICKS         1200u  /* 시험을 시작한 뒤 120.0초의 호출에서 끝남 */

#define CONN_COUNT 2
#define NO_CONN    (-1)

typedef enum {
    ST_IDLE,   /* 대기 */
    ST_WAIT,   /* 준비 대기: 차가 준비되기를 기다림 */
    ST_PAUSE,  /* 여유 대기: 집의 전류 여유나 해를 기다림. 고장과 양보도 여기서 기다림 */
    ST_TURN,   /* 차례 대기: 다른 차보다 늦게 붙기로 정해진 시간을 기다림. 전류는 아직 나누지 않음 */
    ST_JOIN,   /* 투입 대기: 먼저 있던 차의 전류를 낮추고 1초를 기다림 */
    ST_BOOK,   /* 예약 대기: 예약이 켜져 있고 예약 시간 밖임 */
    ST_CHARGE, /* 충전 */
    ST_DONE    /* 완료 */
} state_t;

/* 지금 시각이 예약 시간(6.5절)의 어디인지. 예약이 꺼져 있어도 구한다. */
typedef enum {
    WIN_INVALID, /* 예약 값이나 시각이 잘못됨. 예약 시간 밖으로 본다 */
    WIN_NONE,    /* 시작과 끝이 같아 예약 시간이 없음. 늘 밖이다 */
    WIN_OUT,
    WIN_IN
} window_t;

/* 커넥터 하나의 이번 호출 입력 */
typedef struct {
    int32_t car;
    bool    start;
    bool    stop;       /* 정지 버튼이 눌려 있음. 유효한지는 conn_t의 stop_void로 가린다 */
    int32_t cable_da;
    int32_t meas_da;
    bool    sched_on;   /* 우선을 정한 뒤(apply_prio)에는 우선 차이면 false */
    int32_t sched_start;
    int32_t sched_end;
    window_t window;
    bool    leak;
    int32_t temp_dc;
    bool    solar_on;   /* 태양광 모드 설정 */
    bool    solar;      /* 태양광 적용 (6.8절): 모드가 켜져 있고, 켜진 예약의 예약 시간이나 연장 시간 안이 아님.
                         * 우선을 정한 뒤에는 우선 차이면 false */
    bool    prio_btn;
    bool    service;    /* 정비 모드 (6.11절). 두 커넥터에 같은 값 */
    bool    test_btn;
} conn_in_t;

/* 두 커넥터가 함께 쓰는 이번 호출의 전류 사정 (6.3절, 6.8절).
 * 시험하는 동안 충전하는 차에는 car_supply로 바꾼 것을 쓴다 (6.11절) */
typedef struct {
    int32_t room_da;
    bool    room_ok;        /* 여유가 60 이상 */
    bool    room_held;      /* 그것이 10초 이어짐 */
    bool    pair_held;      /* 여유 120 이상이 10초 이어짐 */
    bool    load_pause;     /* 여유가 60 미만이 되어 쉰다면 집의 다른 제품 때문인지 (쉰 횟수에 셀지) */
    bool    load_yield;     /* 여유가 120 미만이 되어 양보한다면 집의 다른 제품 때문인지 */
    bool    load_known;     /* 집 부하와 집 한도를 모두 쓸 수 있음 */
    int32_t load_room_da;   /* 한도가 직전 호출 그대로였을 때의 여유. load_known일 때만 씀 */
    int32_t spare_da;       /* 남는 태양광. 값이 이상하면 0 */
    bool    sun_ok;         /* 남는 태양광이 60 이상 */
    bool    sun_held;       /* 그것이 60초 이어짐 */
} supply_t;

/* 카드와 버튼으로 이번 호출에 일어난 일 (4절, 6.6절) */
typedef struct {
    bool card_stop;  /* 인증된 카드를 다시 대어 충전이나 요청을 멈춤 */
    bool pressed;    /* 받아들여진 시작 누름 (4절 가) */
    bool resumed;    /* 정지를 뗄 때의 재시작 (4절 나) */
    bool auto_start; /* 예약 시작 (4절 다) */
    bool released;   /* 기다리던 예약을 끔 (4절 라, 신고 4-1) */
    bool prio_start; /* 예약 대기에서 우선이 걸림 (4절 마) */
    bool expired;    /* 24시간이 지나 인증이 없어짐 (신고 7-1) */
} event_t;

/* 이번 호출의 시작 신호로 생긴 새 요청 */
typedef struct {
    bool accepted;
    bool fresh;    /* 정지를 뗄 때의 재시작만이면 false */
} request_t;

/* 커넥터 하나의 기록 */
typedef struct {
    state_t  state;
    bool     prev_start;
    bool     prev_stop;
    bool     stop_void;     /* 지금의 정지 누름은 충전 중에 눌려 있었으므로 뗄 때까지 무효 (6.6절) */
    bool     stop_in_prio;  /* 지금의 정지 누름은 우선이 걸려 있을 때 시작됨: 다음 예약을 건너뛰지 않음 (6.5절) */
    bool     prev_prio_btn;
    bool     prio;          /* 우선이 걸려 있음 (6.9절). 두 커넥터에 함께 걸리지 않는다 */
    bool     resume_armed;  /* 정지를 떼면 재시작할 조건이 유지되고 있음 (4절 나) */
    bool     over_active;
    uint32_t over_ticks;    /* 초과가 처음 나타난 호출부터 지난 호출 수 */
    uint32_t wait_ticks;    /* 시작 신호가 있던 호출부터 지난 호출 수 */
    bool     wait_unlimited; /* 직전 호출에 예약 때문에 준비 대기의 60초 제한이 없었음 */
    uint32_t join_ticks;    /* 투입 대기가 된 호출부터 지난 호출 수 */
    uint32_t turn_left;     /* 릴레이를 붙여도 될 때까지 남은 호출 수. 0이면 차례를 기다리지 않음 */
    bool     turn_resume;   /* turn_left가 함께 쉬다 이어 갈 때의 10초임. 우선 차는 기다리지 않는다 */
    bool     was_full;      /* 지금 꽂힌 차가 다 찬 뒤 아직 다시 충전하지 않음 */
    int32_t  last_offer_da; /* 직전 호출에 내준 전류. 뜨거우면 공통값보다 낮을 수 있음 */
    int32_t  cut_from_da;   /* 5초 안에 전류를 낮췄으면 낮추기 전의 값, 아니면 0 */
    uint32_t cut_ticks;     /* 전류를 낮춘 호출부터 지난 호출 수 */
    bool     paused;        /* 지금 요청이 여유 대기를 거쳤음. 고장으로 멈춘 것도 포함 */
    bool     waited_room;   /* 여유를 기다린 기록 (4절 가): 시작을 누르면 취소됨. 고장으로 멈춘 것은 빼고 */
    bool     pause_from_charge; /* 지금 요청이 충전하다가 여유 대기에 들어왔음 */
    bool     booked;        /* 지금 요청이 예약 시작으로 생겼음 (예약 요청) */
    bool     window_done;   /* 이번 예약이 끝남: 이 예약 시간에는 저절로 시작하지 않음 (6.5절) */
    bool     skip_next;     /* 다음 예약 건너뜀 (6.5절) */
    bool     awaiting_window; /* 예약 대기에서 다가오는 시작 시각을 기다리고 있음 (표시등 4) */
    bool     pause_long;    /* 긴 쉼 (6.3절). 긴 쉼은 늘 세는 쉼이라 pause_age[0]이 그 쉼의 시간이다 */
    /* 세는 쉼이 시작된 호출부터 지난 호출 수. [0]이 가장 최근, [1]이 그 앞.
     * 충전이 끝나도 이어서 재고, 1시간을 넘으면 멈춘다. 차가 뽑히면 지운다. */
    uint32_t pause_age[2];

    int32_t  user;          /* 인증된 카드. 없으면 CARD_NONE */
    bool     confirmed;     /* 인증이 시작에 쓰였음. 요청이 있거나 잠긴 동안은 늘 true */
    uint32_t user_age;      /* 확정되지 않은 인증의 카드를 댄 호출부터 지난 호출 수 */
    int32_t  user_min;      /* 인증의 카드를 댄 뒤 clock_min으로 지난 분 (6.6절의 24시간). DAY_MINUTES에서 멈춤.
                             * 음수이면 아직 올바른 시각이 없었음 */
    bool     user_charged;  /* 그 카드를 댄 뒤 릴레이가 붙은 적이 있음 */
    bool     user_sun_waited; /* 그 카드를 댄 뒤 태양광 막힘으로 기다린 적이 있음 */
    int32_t  booking_card;  /* 다음 예약에 쓸 카드. 인증이 없어진 뒤에도 남을 수 있음 */
    bool     locked;
    int32_t  lock_card;     /* 잠긴 채 24시간이 지나 인증이 없어진 차를 풀 수 있는 카드. 없으면 CARD_NONE */
    bool     prev_in_window; /* 직전 호출이 예약 시간 안이었음 */

    int32_t  fault;         /* FAULT_*. FAULT_NONE이 아니면 고장 중 (6.7절) */
    uint32_t fault_count;   /* 지금 꽂힌 차에서 난 고장 횟수 */
    uint32_t clear_ticks;   /* 고장 중에 이어서 원인이 없었던 호출 수 (첫 호출 포함) */
    bool     need_reset;
    bool     reset_block;   /* 리셋이 막음: 리셋을 기다리는 동안 시작 시각이 지나간 예약 시간임 (6.5절) */
    bool     hot;
    int32_t  derate_da;     /* 낮춤값: 뜨거운 동안의 offer 상한. 0이면 없음 */

    uint32_t bridge_ticks;  /* 버틴 시간: 지금 요청에서 태양광이 모자란 채 충전한 호출 수 (6.8절) */
    bool     sun_blocked;   /* 태양광 막힘 */
    bool     yielding;      /* 태양광 차나 우선 차에 양보하느라 쉼. 다시 붙을 조건을 채울 때까지 유지 */
    bool     yield_prio;    /* 우선 차에 양보한 것임 */

    /* 정전 뒤 이어서 충전 (6.10절) */
    bool     recovering;    /* 복구 대상 */
    uint32_t recover_left;  /* 남은 복구 시간. 복구 대상이 아니면 0 */
    bool     ext_pending;   /* 예약 값이나 시각이 잘못되어 연장을 아직 정하지 못한 복구 요청임 */
    int32_t  ext_min;       /* 연장(분). 0이면 연장 시간이 아님 */
    int32_t  ext_age;       /* 전원이 들어온 뒤 지난 분. ext_min에 이르면 연장 시간이 끝난다 */
    int32_t  ext_start;     /* 연장을 정할 때의 예약 시작과 끝. 달라지면 연장이 없어진다 */
    int32_t  ext_end;
    bool     kept;          /* 보관한 요청이 있음. bridge_ticks, booked, ext_*는 새 요청이 생길 때까지 그대로 남는다 */
    int32_t  kept_card;
    bool     kept_prio;

    /* 정비 모드와 시험 (6.11절). 시험은 state와 따로이다: 시험 중에도 state는 시험이 없는 것처럼 이어진다 */
    bool     prev_test_btn;
    bool     testing;
    uint32_t test_ticks;    /* 시험을 시작한 호출부터 지난 호출 수 */
    bool     stop_hold;     /* 지금의 정지 누름이 시험이나 정비 충전을 끝냈음: 뗄 때까지 릴레이를 붙이지 않음 */
    bool     service_req;   /* 지금 요청이 정비 요청임: 정비 모드인 동안 예약을 따지지 않음 */
    bool     cardless;      /* 지금 요청이 정비 충전임 (카드 없는 정비 요청). 요청이 끝나면 false */
} conn_t;

static conn_t   conns[CONN_COUNT];

/* 두 커넥터가 함께 쓰는 기록 */
static uint32_t room_ticks;     /* 이어서 여유가 60 이상이었던 호출 수 (첫 호출 포함) */
static uint32_t pair_ticks;     /* 이어서 여유가 120 이상이었던 호출 수 */
static uint32_t sun_ticks;      /* 이어서 남는 태양광이 60 이상이었던 호출 수 */
static int32_t  prev_clock_min; /* 마지막으로 올바랐던 시각. 아직 없으면 -1 */
static int32_t  prev_room_da;   /* 직전 호출의 여유 */
static int32_t  good_load_da;   /* 마지막 정상 집 부하 */
static uint32_t bad_load_ticks; /* 이어서 집 부하가 이상했던 호출 수 (첫 호출 포함) */
static int32_t  prev_limit_da;  /* 직전 호출의 적용 한도 */
static int32_t  waiting_card;   /* 대기 카드: 댔지만 아직 어느 커넥터의 인증도 아님 */
static uint32_t waiting_age;    /* 대기 카드를 댄 호출부터 지난 호출 수 */
static int32_t  waiting_min;    /* 대기 카드를 댄 뒤 clock_min으로 지난 분 (user_min과 같음) */
static int32_t  new_card_min;   /* 이번 호출에 댄 카드의 user_min 첫 값: 시각이 올바르면 0, 아니면 -1 */
static int32_t  prev_card;      /* 직전 호출의 card_id */
static int32_t  card_msg;
static uint32_t msg_left;       /* 카드를 뗀 뒤 안내를 더 보일 호출 수 */
static int32_t  common_da;      /* 직전 호출의 공통값 (3절) */
static bool     prev_reset;     /* 직전 호출의 리셋 버튼 */
static uint32_t share_ticks;    /* 이어서 우선 차와 함께 충전할 수 있었던 호출 수 (6.9절) */
static bool     prev_split;     /* 직전 호출이 우선 나눔이었음. 그때는 common_da가 없다 */
static int      shared_with;    /* 직전 호출에 충전 중이면서 옆 차와 함께 충전할 수 있었던 우선 차. 없으면 NO_CONN */
static bool     booting;        /* ctrl_init() 뒤의 첫 호출임 */
static uint32_t up_ticks;       /* 첫 호출부터 지난 호출 수 */
static bool     saved_charging[CONN_COUNT]; /* 정전 직전에 충전 중이었음 */
static int32_t  saved_outage;   /* 첫 호출의 outage_min */
static int32_t  prev_cap_da[CONN_COUNT]; /* 직전 호출의 상한 (6.9절). shared_with가 있을 때만 씀 */

static void forget_pauses(conn_t *c)
{
    c->pause_age[0] = PAUSE_WINDOW_TICKS + 1u;
    c->pause_age[1] = PAUSE_WINDOW_TICKS + 1u;
}

void ctrl_init(void)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i] = (conn_t){ .state = ST_IDLE };
        conns[i].prev_prio_btn = true;
        conns[i].prev_test_btn = true;
        conns[i].prev_start = true; /* 전원이 들어올 때부터 눌린 버튼은 새로 눌러야 한다 */
        conns[i].window_done = true; /* 정전 전에 정지로 멈춘 차일 수 있다 (답변 49) */
        conns[i].prev_in_window = true;
        forget_pauses(&conns[i]);
    }
    waiting_card = CARD_NONE;
    waiting_age = 0;
    waiting_min = 0;
    new_card_min = 0;
    prev_card = CARD_NONE;
    card_msg = MSG_NONE;
    msg_left = 0;
    room_ticks = 0;
    pair_ticks = 0;
    sun_ticks = 0;
    prev_room_da = 0;
    prev_clock_min = -1;
    good_load_da = 0;
    bad_load_ticks = LOAD_HOLD_TICKS + 2u; /* 정상값이 아직 없으므로 만료된 것으로 본다 */
    prev_limit_da = 0;
    common_da = 0;
    prev_reset = true;
    share_ticks = 0;
    prev_split = false;
    shared_with = NO_CONN;
    booting = true;
    up_ticks = 0;
}

static int32_t min_da(int32_t a, int32_t b)
{
    return a < b ? a : b;
}

static bool minute_ok(int32_t minute)
{
    return minute >= 0 && minute < DAY_MINUTES;
}

static window_t window_of(int32_t now, int32_t start, int32_t end)
{
    if (!minute_ok(now) || !minute_ok(start) || !minute_ok(end)) {
        return WIN_INVALID;
    }
    if (start == end) {
        return WIN_NONE;
    }
    const bool inside = start < end ? (now >= start && now < end)
                                    : (now >= start || now < end); /* 자정을 넘김 */
    return inside ? WIN_IN : WIN_OUT;
}

/* 조건이 끊기지 않고 hold번 이어졌으면 true. 조건이 맞은 첫 호출이 0번이다.
 * ticks는 이어진 호출 수(첫 호출 포함)이고 매 호출 한 번 갱신한다. */
static bool held_for(uint32_t *ticks, bool ok, uint32_t hold)
{
    if (!ok) {
        *ticks = 0;
    } else if (*ticks <= hold) {
        (*ticks)++;
    }
    return *ticks > hold;
}

/* 이번 호출의 여유 (6.3절). 집 부하와 한도 기록을 갱신한다. */
static void read_room(int32_t limit_da, int32_t load_da, supply_t *s)
{
    const int32_t before_da = prev_limit_da;

    if (load_da >= LOAD_MIN_DA && load_da <= LOAD_MAX_DA) {
        good_load_da = load_da;
        bad_load_ticks = 0;
    } else if (bad_load_ticks <= LOAD_HOLD_TICKS + 1u) {
        bad_load_ticks++;
    }
    if (limit_da < LIMIT_MIN_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    prev_limit_da = limit_da;

    /* 첫 이상 호출이 0초이므로 60.0초의 호출에서 LOAD_HOLD_TICKS + 1이다. */
    if (bad_load_ticks > LOAD_HOLD_TICKS + 1u || limit_da > LIMIT_MAX_DA) {
        s->room_da = 0;
        s->load_pause = false;
        s->load_yield = false;
        s->load_known = false;
        s->load_room_da = 0;
        return;
    }
    s->room_da = limit_da - good_load_da;
    /* 한도가 직전 호출 그대로였어도 모자랐을지로 가른다 */
    s->load_known = true;
    s->load_room_da = before_da - good_load_da;
    s->load_pause = s->load_room_da < ROOM_MIN_DA;
    s->load_yield = s->load_room_da < ROOM_TURN_DA && prev_room_da >= ROOM_TURN_DA;
}

/* 여유와 남는 태양광. 이어진 시간을 재므로 매 호출 한 번 부른다. */
static supply_t read_supply(const ctrl_in_t *in)
{
    supply_t s;

    read_room(in->home_limit_da, in->home_load_da, &s);
    prev_room_da = s.room_da;
    s.room_ok = s.room_da >= ROOM_MIN_DA;
    s.room_held = held_for(&room_ticks, s.room_ok, ROOM_HOLD_TICKS);
    s.pair_held = held_for(&pair_ticks, s.room_da >= ROOM_TURN_DA, ROOM_HOLD_TICKS);

    s.spare_da = in->solar_spare_da;
    if (s.spare_da < 0 || s.spare_da > SOLAR_MAX_DA) {
        s.spare_da = 0;
    }
    s.sun_ok = s.spare_da >= SOLAR_MIN_DA;
    s.sun_held = held_for(&sun_ticks, s.sun_ok, SUN_HOLD_TICKS);
    return s;
}

/* 초과 전류가 5초 넘게 이어졌으면 true (6.1절) */
static bool overcurrent_expired(conn_t *c, int32_t meas_da)
{
    if (c->state != ST_CHARGE || meas_da <= c->last_offer_da + OVER_MARGIN_DA) {
        c->over_active = false;
        return false;
    }
    if (!c->over_active) {
        c->over_active = true;
        c->over_ticks = 0;
    } else {
        c->over_ticks++;
    }
    return c->over_ticks > OVER_LIMIT_TICKS;
}

/* 두 대가 충전하는데 실제 전류의 합이 여유를 넘었고, 이 차가 내준 것보다 많이 쓴 탓이면
 * true (신고 3-3). 방금 낮춘 전류를 차가 따라 줄이는 중이면 6.1절의 5초에 맡긴다. */
static bool overload(const conn_t *c, int32_t meas_da, bool sum_over)
{
    int32_t allowed_da = c->last_offer_da;

    if (c->cut_from_da > allowed_da) {
        allowed_da = c->cut_from_da;
    }
    return sum_over && meas_da > allowed_da + OVER_MARGIN_DA;
}

/* 이번 호출의 offer를 기록하고, 낮췄으면 낮추기 전의 값을 5초 동안 기억한다. */
static void record_offer(conn_t *c, int32_t offer_da)
{
    c->cut_ticks++;
    if (offer_da == 0 || c->cut_ticks > OVER_LIMIT_TICKS) {
        c->cut_from_da = 0;
    }
    if (offer_da != 0 && offer_da < c->last_offer_da) {
        if (c->last_offer_da > c->cut_from_da) {
            c->cut_from_da = c->last_offer_da;
        }
        c->cut_ticks = 0;
    }
    c->last_offer_da = offer_da;
}

static void age_timers(conn_t *c)
{
    for (int i = 0; i < 2; i++) {
        if (c->pause_age[i] <= PAUSE_WINDOW_TICKS) {
            c->pause_age[i]++;
        }
    }
    if (c->state == ST_WAIT) {
        c->wait_ticks++;
    }
    if (c->state == ST_JOIN) {
        c->join_ticks++;
    }
    if (c->turn_left > 0) {
        c->turn_left--;
    }
}

static bool car_plugged(int32_t car)
{
    return car == CAR_NOT_READY || car == CAR_REQUEST || car == CAR_FULL;
}

static bool cable_ok(int32_t cable_da)
{
    return cable_da >= CABLE_MIN_DA && cable_da <= CABLE_MAX_DA;
}

/* 고장, 복귀, 리셋 대기를 갱신한다 (6.7절) */
static void step_fault(conn_t *c, const conn_in_t *in, bool reset_pressed)
{
    int32_t cause = FAULT_NONE;

    if (in->leak) {
        cause = FAULT_LEAK;
    } else if (in->temp_dc > TEMP_FAULT_DC || in->temp_dc < TEMP_SENSOR_MIN_DC) {
        cause = FAULT_HEAT;
    }
    if (!car_plugged(in->car)) {
        c->fault_count = 0; /* 이미 리셋을 기다리는 중이면 need_reset은 그대로 둔다 */
    }

    if (cause != FAULT_NONE) {
        if (c->fault == FAULT_NONE && car_plugged(in->car)) {
            c->fault_count++;
            c->need_reset = c->fault_count >= FAULT_COUNT_MAX;
        }
        c->fault = cause;
        c->clear_ticks = 0;
    } else if (c->need_reset) {
        if (reset_pressed) {
            c->need_reset = false;
            c->fault_count = 0;
            c->fault = FAULT_NONE;
        }
    } else if (c->fault != FAULT_NONE && ++c->clear_ticks > FAULT_CLEAR_TICKS) {
        c->fault = FAULT_NONE;
    }

    if (c->fault != FAULT_NONE) {
        c->lock_card = CARD_NONE;
        c->locked = false; /* 차를 뺄 수 있게 한다. 다음에 전기가 들어갈 때 다시 잠근다 */
    }
}

static int32_t derated(int32_t offer_da)
{
    return offer_da / 2 > DERATE_MIN_DA ? offer_da / 2 : DERATE_MIN_DA;
}

/* 뜨거움과 낮춤값을 갱신한다 (6.7절). 상태를 바꾸기 전에 부른다. */
static void step_heat(conn_t *c, const conn_in_t *in)
{
    if (in->temp_dc > TEMP_HOT_DC) {
        if (!c->hot && c->state == ST_CHARGE) {
            c->derate_da = derated(c->last_offer_da);
        }
        c->hot = true;
    } else if (in->temp_dc < TEMP_COOL_DC) {
        c->hot = false;
    }
    if (!c->hot || !car_plugged(in->car)) {
        c->derate_da = 0;
    }
}

/* 충전 요청이 있으나 아직 충전하지 않는 상태 */
static bool is_waiting(state_t state)
{
    return state == ST_WAIT || state == ST_PAUSE || state == ST_TURN || state == ST_JOIN;
}

/* 충전 요청이 있거나 충전 중 */
static bool has_request(const conn_t *c)
{
    return c->state == ST_CHARGE || is_waiting(c->state);
}

static void drop_extension(conn_t *c)
{
    c->ext_pending = false;
    c->ext_min = 0;
}

/* 새 요청: 지난 쉼과 이어지지 않는다. 쉰 기록(pause_age)은 남긴다.
 * 준비 대기 중에 시작을 또 눌러도 예약 요청은 예약 요청으로 남는다.
 * service: 정비 모드에서 시작을 눌러 생김. 이때만 인증이 없을 수 있다 */
static void new_request(conn_t *c, bool booking, bool service)
{
    c->service_req = service;
    c->cardless = c->user == CARD_NONE;
    c->booked = booking || (c->state == ST_WAIT && c->booked);
    c->wait_ticks = 0;
    c->turn_left = 0;
    c->paused = false;
    c->waited_room = false;
    c->pause_from_charge = false;
    c->pause_long = false;
    c->bridge_ticks = 0;
    c->yielding = false;
    c->kept = false;
    drop_extension(c);
}

/* 저절로 시작하지 않게 하는 기록을 갱신한다 (6.5절). 차가 꽂혀 있을 때 카드 처리보다 먼저 부른다.
 * 카드로 멈춘 것은 owner_card가, 충전이 끝나거나 취소된 것은 5.1절에서 이어서 적는다. */
static void update_booking(conn_t *c, const conn_in_t *in)
{
    const bool valid_stop = in->stop && !c->stop_void;

    if (in->window == WIN_IN) {
        if (c->skip_next || valid_stop || in->car == CAR_FULL) {
            c->window_done = true;
        }
        c->skip_next = false;
        return;
    }
    if (in->window != WIN_INVALID) {
        c->window_done = false;
    }
    if (c->state == ST_BOOK && in->car != CAR_FULL && cable_ok(in->cable_da) && valid_stop &&
        !c->stop_in_prio) {
        c->skip_next = true;
    }
}

/* "리셋이 막음"을 갱신한다 (6.5절). 차가 없어도 매 호출 부른다. */
static void update_reset_block(conn_t *c, const conn_in_t *in)
{
    if (in->window == WIN_IN) {
        if (c->need_reset && !c->prev_in_window) {
            c->reset_block = true;
        }
    } else if (in->window != WIN_INVALID) {
        c->reset_block = false;
    }
    if (!c->need_reset && !car_plugged(in->car)) {
        c->reset_block = false;
    }
}

/* 카드보다 먼저 정해야 하는 것: 정지가 유효한지, 차가 빠졌는지, 이번 예약이 살아 있는지 */
static void begin_conn(conn_t *c, const conn_in_t *in)
{
    /* 정비 충전은 기다리는 중이라도 정지로 끝나며, 그 누름은 다른 일을 하지 않는다 (6.11절) */
    c->stop_hold = in->stop && (c->stop_hold || c->cardless);
    c->stop_void = in->stop && (c->stop_void || c->stop_hold || c->state == ST_CHARGE);
    c->stop_in_prio = in->stop && (c->stop_in_prio || c->prio);
    update_reset_block(c, in);
    if (car_plugged(in->car)) {
        update_booking(c, in);
        return;
    }
    c->was_full = false;
    c->window_done = false;
    c->skip_next = false;
    c->user = CARD_NONE;
    c->confirmed = false;
    c->booking_card = CARD_NONE;
    c->locked = false;
    c->lock_card = CARD_NONE;
    c->recovering = false;
    c->recover_left = 0;
    c->kept = false;
}

/* 이번 예약 시간 안이고 아직 끝나지 않았다. "리셋이 막음"만 없으면 저절로 시작하고
 * 차를 끝 시각까지 기다린다. */
static bool booking_live(const conn_t *c, const conn_in_t *in)
{
    return in->sched_on && in->window == WIN_IN && !c->window_done;
}

/* 카드를 댄 때부터 재는 24시간의 기록을 새로 시작한다 (6.6절). minutes: 이미 지난 분 */
static void start_day(conn_t *c, int32_t minutes)
{
    c->user_min = minutes;
    c->user_charged = false;
    c->user_sun_waited = false;
}

static void set_user(conn_t *c, int32_t card, uint32_t age, int32_t minutes)
{
    c->user = card;
    c->confirmed = false;
    c->user_age = age;
    start_day(c, minutes);
    if (waiting_card == card) {
        waiting_card = CARD_NONE;
    }
}

/* 인증을 확정한다. 카드 한 장으로는 한 대만 충전하므로 (답변 56) 같은 번호의 다른 기록은 지운다. */
static void confirm_user(int i, int32_t card)
{
    conn_t *c = &conns[i];
    conn_t *other = &conns[1 - i];

    if (c->user != card) {
        start_day(c, new_card_min); /* 예약 카드가 인증이 됨 */
    }
    c->user = card;
    c->confirmed = true;
    c->booking_card = card;
    if (other->booking_card == card) {
        other->booking_card = CARD_NONE;
    }
    if (other->user == card && !other->confirmed) {
        other->user = CARD_NONE;
    }
    if (waiting_card == card) {
        waiting_card = CARD_NONE;
    }
}

/* 6.6절 2단계: 시작에 쓰이지 않은 카드는 10분이 지나면 없어진다. */
static void expire_cards(void)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->user != CARD_NONE && !c->confirmed && ++c->user_age > CARD_VALID_TICKS) {
            c->user = CARD_NONE;
        }
    }
    if (waiting_card != CARD_NONE && ++waiting_age > CARD_VALID_TICKS) {
        waiting_card = CARD_NONE;
    }
}

/* 직전 호출 뒤로 지난 분. 시각이 잘못된 동안은 0이고, 값이 돌아오면 그동안을 한꺼번에 센다. */
static int32_t minutes_passed(int32_t now)
{
    int32_t passed = 0;

    if (minute_ok(now)) {
        if (prev_clock_min >= 0) {
            passed = (now - prev_clock_min + DAY_MINUTES) % DAY_MINUTES;
        }
        prev_clock_min = now;
    }
    return passed;
}

static void add_minutes(int32_t *minutes, int32_t now, int32_t passed)
{
    if (minute_ok(now)) {
        *minutes = *minutes < 0 ? 0 : min_da(*minutes + passed, DAY_MINUTES);
    }
}

/* 6.6절 2단계의 24시간 (신고 7-1): 태양광이 모자라 한 번도 충전하지 못하고 기다리기만 한 차의
 * 인증은 카드를 댄 때부터 24시간이 되면 없어지고 요청도 끝난다. 끝냈으면 true.
 * 이번 호출의 우선을 정하기 전에 부르므로 c->prio는 직전 호출의 것이다. */
static bool expire_day(conn_t *c, const conn_in_t *in, bool sun_held)
{
    if (!c->confirmed || c->user_charged || !c->user_sun_waited || !in->solar_on || in->sched_on ||
        c->prio || sun_held || c->user_min < DAY_MINUTES) {
        return false;
    }
    /* 정전 뒤에 되살린 차는 충전한 적이 없어도 잠겨 있다. 원래 카드로는 풀 수 있어야 한다 */
    c->lock_card = c->locked ? c->user : CARD_NONE;
    c->user = CARD_NONE;
    c->confirmed = false;
    c->booking_card = CARD_NONE;
    c->state = ST_IDLE;
    return true;
}

/* 확정된 인증을 확정되지 않은 것으로 되돌리고 10분을 새로 잰다. */
static void unconfirm_user(conn_t *c)
{
    c->confirmed = false;
    c->user_age = 0;
    start_day(c, new_card_min);
}

/* 확정된 인증의 카드를 다시 댐 (6.6절 "멈춤"과 "풀기"). 멈췄으면 true */
static bool owner_card(conn_t *c, const conn_in_t *in)
{
    c->locked = false;
    if (!in->sched_on) {
        c->booking_card = CARD_NONE;
    }
    if (has_request(c)) {
        if (c->recover_left > 0) {
            /* 복구 시간에는 요청을 보관해 두고, 시작만 누르면 되돌린다 (6.10절, 답변 102) */
            c->kept = true;
            c->kept_card = c->user;
            c->kept_prio = c->prio;
            unconfirm_user(c);
        } else {
            c->user = CARD_NONE;
            c->confirmed = false;
        }
        if (in->window == WIN_IN) {
            c->window_done = true;
        }
        return true;
    }
    if (!in->sched_on) {
        unconfirm_user(c);
    }
    return false;
}

/* 인증 없는 차 (6.6절). 정비 충전 중인 차에는 카드를 묶지 않는다 */
static bool car_without_user(int i, const conn_in_t in[])
{
    return car_plugged(in[i].car) && conns[i].user == CARD_NONE && !conns[i].cardless;
}

/* 6.6절 3단계: 카드를 댄 호출. 안내할 값을 돌려준다. */
static int32_t present_card(int32_t card, const conn_in_t in[], event_t ev[])
{
    int unconfirmed = 0;
    int last = 0; /* 확정되지 않은 인증이 있는 커넥터 */

    if (card < 1 || card > CARD_MAX) {
        return MSG_REJECTED;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (conns[i].lock_card == card) {
            conns[i].locked = false;
            conns[i].lock_card = CARD_NONE;
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (conns[i].confirmed && conns[i].user == card) {
            ev[i].card_stop = owner_card(&conns[i], &in[i]);
            return MSG_ACCEPTED;
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (conns[i].user == CARD_NONE || conns[i].confirmed) {
            continue;
        }
        if (conns[i].user == card) {
            conns[i].user_age = 0;
            start_day(&conns[i], new_card_min);
            return MSG_ACCEPTED;
        }
        unconfirmed++;
        last = i;
    }
    if (unconfirmed == 1 && !car_without_user(0, in) && !car_without_user(1, in)) {
        set_user(&conns[last], card, 0, new_card_min);
    } else {
        waiting_card = card;
        waiting_age = 0;
        waiting_min = new_card_min;
    }
    return MSG_ACCEPTED;
}

static void step_card_reader(int32_t card, const conn_in_t in[], event_t ev[])
{
    if (card != CARD_NONE) {
        if (card != prev_card) {
            card_msg = present_card(card, in, ev);
        }
        msg_left = MSG_HOLD_TICKS;
    } else if (msg_left > 0) {
        msg_left--;
    } else {
        card_msg = MSG_NONE;
    }
    prev_card = card;
}

/* 인증만 있으면 받아들일 수 있는 시작 누름 (6.6절 5단계의 1, 2) */
static bool press_ok(const conn_t *c, const conn_in_t *in, const event_t *ev)
{
    return in->start && !c->prev_start && !in->stop && !ev->card_stop &&
           (in->car == CAR_NOT_READY || in->car == CAR_REQUEST) && cable_ok(in->cable_da);
}

/* 이번 호출에 예약 시간이 시작됐고, 저절로 시작하려면 카드가 필요함 */
static bool window_needs_card(const conn_t *c, const conn_in_t *in)
{
    return booking_live(c, in) && !c->prev_in_window && c->booking_card == CARD_NONE;
}

/* 6.6절 4단계: 대기 카드를 어느 커넥터의 인증으로 삼을지 정한다. */
static void assign_waiting_card(const conn_in_t in[], const event_t ev[])
{
    const bool free_a = car_without_user(0, in);
    const bool free_b = car_without_user(1, in);
    int to;

    if (waiting_card == CARD_NONE || (!free_a && !free_b)) {
        return;
    }
    if (free_a != free_b) {
        to = free_a ? 0 : 1;
    } else if (window_needs_card(&conns[0], &in[0])) {
        to = 0;
    } else if (window_needs_card(&conns[1], &in[1])) {
        to = 1;
    } else if (press_ok(&conns[0], &in[0], &ev[0])) {
        to = 0;
    } else if (press_ok(&conns[1], &in[1], &ev[1])) {
        to = 1;
    } else {
        return;
    }
    set_user(&conns[to], waiting_card, waiting_age, waiting_min);
}

/* 정지를 뗄 때의 재시작이면 true (4절 나). 직전 버튼 값도 여기서 갱신한다. */
static bool resume_signal(conn_t *c, const conn_in_t *in, bool card_stop)
{
    if (in->stop && !c->prev_stop) {
        c->resume_armed = c->prev_start && is_waiting(c->state) && !card_stop && !c->stop_void;
    }
    if (!in->start || !car_plugged(in->car) || in->car == CAR_FULL || !cable_ok(in->cable_da)) {
        c->resume_armed = false;
    }

    const bool resumed = c->resume_armed && !in->stop;
    if (!in->stop) {
        c->resume_armed = false;
    }
    c->prev_start = in->start;
    c->prev_stop = in->stop;
    return resumed;
}

/* 보관한 요청을 지울 때를 본다 (6.10절 "복구 시간 동안의 카드"의 5). 카드를 처리한 뒤에 부른다. */
static void check_kept(conn_t *c, const conn_in_t *in)
{
    if (c->user != c->kept_card || in->car == CAR_FULL || (in->stop && !c->stop_void)) {
        c->kept = false;
    }
}

/* 보관한 요청을 여유 대기로 되돌린다 (6.10절 "복구 시간 동안의 카드"의 4) */
static void restore_kept(int i)
{
    conn_t *c = &conns[i];

    c->kept = false;
    c->state = ST_PAUSE;
    c->paused = true;
    c->waited_room = false;
    c->yielding = false;
    c->turn_left = 0;
    c->prio = c->kept_prio && !conns[1 - i].prio;
}

/* 버튼으로 생긴 시작 신호 (4절 가, 나) */
static void button_signals(int i, const conn_in_t *in, event_t *ev)
{
    conn_t *c = &conns[i];
    const bool pressed = press_ok(c, in, ev);
    const bool resumed = resume_signal(c, in, ev->card_stop);

    if (c->user == CARD_NONE) {
        ev->pressed = pressed && in->service; /* 정비 모드에서는 카드가 없어도 된다 (6.11절) */
        return;
    }
    if (pressed && c->kept) {
        confirm_user(i, c->user);
        restore_kept(i);
        c->service_req = c->service_req || in->service; /* 정비 모드의 시작 누름이면 예약을 따지지 않는다 */
        return; /* 이 누름은 시작 신호로도 취소로도 쓰지 않는다 */
    }
    ev->pressed = pressed;
    ev->resumed = resumed;
    if (pressed || resumed) {
        confirm_user(i, c->user);
    }
}

/* 예약으로 생긴 시작 신호 (4절 다, 라) */
static void booking_signals(int i, const conn_in_t *in, event_t *ev)
{
    const conn_t *c = &conns[i];
    const int32_t card = c->user != CARD_NONE ? c->user : c->booking_card;

    if (card == CARD_NONE || ev->card_stop || !car_plugged(in->car)) {
        return;
    }
    const bool due = booking_live(c, in) &&
                     (c->state == ST_IDLE || c->state == ST_BOOK || c->state == ST_DONE);
    ev->auto_start = due && !c->reset_block;
    /* 끄면서 시각 값도 바뀔 수 있으므로 직전 호출까지 기다리고 있었는지로 본다. */
    ev->released = c->state == ST_BOOK && c->awaiting_window && !in->sched_on;
    /* 리셋이 막은 예약도 인증은 확정해 둔다. 리셋한 뒤 시작만 누르면 충전한다 (답변 65). */
    if (due || ev->released) {
        confirm_user(i, card);
    }
}

/* 이번 호출의 시작 누름이 쉬는 요청을 취소하면 true (5.1절 8번 줄). 고장으로 멈춘 요청과
 * 복구 시간이 남은 요청은 그대로 둔다 (답변 102) */
static bool press_cancels(const conn_t *c, const event_t *ev)
{
    return ev->pressed && c->waited_room && c->fault == FAULT_NONE && c->recover_left == 0 &&
           (c->state == ST_PAUSE || c->state == ST_TURN || c->state == ST_JOIN);
}

/* 우선 누름을 받아들일 수 있음 (6.9절 "걸기"). 시작 신호를 정한 뒤, 5.1절보다 먼저 부른다. */
static bool prio_ok(const conn_t *c, const conn_in_t *in, const event_t *ev)
{
    const bool requested = has_request(c) || c->state == ST_BOOK ||
                           ev->pressed || ev->resumed || ev->auto_start || ev->released;

    return c->user != CARD_NONE && requested && !c->need_reset &&
           (in->car == CAR_NOT_READY || in->car == CAR_REQUEST) && cable_ok(in->cable_da) &&
           !(in->stop && !c->stop_void) && !ev->card_stop && !ev->expired && !press_cancels(c, ev);
}

/* 우선을 걸고 푼다 (6.9절). 요청이 끝나서 풀리는 것은 5.1절 뒤에 settle_prio가 한다. */
static void step_prio(const conn_in_t in[], event_t ev[])
{
    bool wants[CONN_COUNT];

    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const bool pressed = in[i].prio_btn && !c->prev_prio_btn;

        c->prev_prio_btn = in[i].prio_btn;
        wants[i] = pressed && !c->prio;
        if (pressed || c->need_reset) {
            c->prio = false; /* 걸려 있을 때 다시 누르면 풀린다 */
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];

        if (!wants[i] || !prio_ok(c, &in[i], &ev[i])) {
            continue;
        }
        conns[1 - i].prio = false;
        c->prio = true;
        c->wait_unlimited = true; /* 준비 대기의 60초를 이번 호출부터 새로 잰다 */
        if (c->state == ST_BOOK) {
            ev[i].prio_start = true;
            confirm_user(i, c->user);
        }
        break; /* 둘 다 누르면 A의 것만 받아들인다 */
    }
}

/* 6.6절. 카드와 인증을 처리하고 4절의 시작 신호와 6.9절의 우선을 정한다. 5.1절보다 먼저 부른다. */
static void step_cards(int32_t card, int32_t clock_min, int32_t passed_min, bool sun_held,
                       const conn_in_t in[], event_t ev[])
{
    new_card_min = minute_ok(clock_min) ? 0 : -1;
    add_minutes(&waiting_min, clock_min, passed_min);
    for (int i = 0; i < CONN_COUNT; i++) {
        begin_conn(&conns[i], &in[i]);
        add_minutes(&conns[i].user_min, clock_min, passed_min);
        ev[i].expired = expire_day(&conns[i], &in[i], sun_held);
    }
    expire_cards();
    step_card_reader(card, in, ev);
    assign_waiting_card(in, ev);
    for (int i = 0; i < CONN_COUNT; i++) {
        check_kept(&conns[i], &in[i]);
        button_signals(i, &in[i], &ev[i]);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        booking_signals(i, &in[i], &ev[i]);
        conns[i].prev_in_window = in[i].window == WIN_IN;
    }
    step_prio(in, ev);
}

/* 우선 차는 예약과 태양광 모드가 꺼진 것처럼 다룬다 (6.9절). 6.5절의 기록은 window로 정하므로 그대로이다. */
static conn_in_t apply_prio(const conn_t *c, const conn_in_t *in)
{
    conn_in_t used = *in;

    if (c->prio) {
        used.sched_on = false;
        used.solar = false;
    }
    return used;
}

static void enter_book(conn_t *c, const conn_in_t *in)
{
    c->state = ST_BOOK;
    c->awaiting_window = in->window == WIN_OUT && !c->skip_next;
}

/* 정비 모드인 동안의 정비 요청이거나, 이번 호출의 시작 누름으로 정비 요청이 생김: 예약을 따지지 않는다 (6.11절) */
static bool ignores_booking(const conn_t *c, const conn_in_t *in, const event_t *ev)
{
    const bool paused = c->state == ST_PAUSE || c->state == ST_TURN || c->state == ST_JOIN;
    const bool starts = ev->pressed && c->state != ST_CHARGE && !paused;

    return in->service && (starts || (has_request(c) && c->service_req));
}

/* 5.1절의 표. 처음 맞는 줄 하나만 적용한다.
 * 요구이면 상태를 그대로 두고 true, 아니면 새 상태를 정하고 false. */
static bool step_table(conn_t *c, const conn_in_t *in, const event_t *ev, bool overloaded,
                       request_t *req)
{
    const bool ready = in->car == CAR_REQUEST;

    /* 기록은 어느 줄이 적용되든 매 호출 갱신해야 하므로 먼저 구한다. */
    const bool over = overcurrent_expired(c, in->meas_da) || overloaded;
    age_timers(c);
    *req = (request_t){ false, false };

    if (!car_plugged(in->car)) {
        forget_pauses(c);
        c->state = ST_IDLE;
        return false;
    }

    /* 예약 때문에 차를 기다리는 중에 예약을 끄면 끈 호출부터 60초를 새로 잰다. */
    const bool unlimited = booking_live(c, in) && !c->reset_block;
    if (unlimited || c->wait_unlimited) {
        c->wait_ticks = 0;
    }
    c->wait_unlimited = unlimited;

    if (in->car == CAR_FULL) {
        c->was_full = true;
        c->state = ST_DONE;
        return false;
    }
    if (c->cardless && !ev->card_stop && !ev->expired && (in->stop || !in->service)) {
        if (in->sched_on && in->window != WIN_IN) {
            enter_book(c, in);
        } else {
            c->state = ST_IDLE;
        }
        return false;
    }
    if (ev->card_stop || ev->expired || (in->stop && !c->stop_void) || !cable_ok(in->cable_da)) {
        c->state = ST_IDLE;
        return false;
    }
    const bool extended = has_request(c) && (c->ext_min > 0 || c->ext_pending);
    if (in->sched_on && in->window != WIN_IN && !extended && !ignores_booking(c, in, ev)) {
        enter_book(c, in);
        return false;
    }

    switch (c->state) {
    case ST_CHARGE:
        if (!ready || over) {
            c->state = ST_IDLE;
            return false;
        }
        return true;
    case ST_PAUSE:
    case ST_TURN:
    case ST_JOIN:
        if (press_cancels(c, ev)) {
            /* 예약 시간 안이면 이번 예약도 끝난다 */
            c->window_done = c->window_done || (in->window == WIN_IN && !c->cardless);
            c->state = ST_IDLE;
            return false;
        }
        if (!ready) {
            if (c->state != ST_PAUSE && c->fault == FAULT_NONE) {
                c->waited_room = true;
            }
            c->state = ST_PAUSE;
            c->paused = true;
        }
        return ready;
    case ST_IDLE:
    case ST_WAIT:
    case ST_BOOK:
    case ST_DONE:
    default:
        if (ev->pressed || ev->resumed || ev->auto_start || ev->released ||
            ev->prio_start) {
            new_request(c, ev->auto_start, ev->pressed && in->service);
            req->accepted = true;
            req->fresh = ev->pressed || ev->auto_start || ev->released || ev->prio_start;
        } else if (c->state != ST_WAIT || c->wait_ticks > WAIT_LIMIT_TICKS) {
            c->state = ST_IDLE;
            return false;
        }
        if (!ready) {
            c->state = ST_WAIT;
        }
        return ready;
    }
}

/* 5.1절. 예약 시간 안에 충전이 끝나면 까닭과 상관없이 이번 예약도 끝난다
 * (차가 뽑힌 때와 정비 충전만 빼고. 정비 충전 중에 다 찬 때는 update_booking이 적는다). */
static bool step_alone(conn_t *c, const conn_in_t *in, const event_t *ev, bool overloaded,
                       request_t *req)
{
    const bool was_charging = c->state == ST_CHARGE;
    const bool demand = step_table(c, in, ev, overloaded, req);

    if (was_charging && !demand && in->window == WIN_IN && car_plugged(in->car) && !c->cardless) {
        c->window_done = true;
    }
    return demand;
}

/* 정비 충전의 요청이 끝났으면 카드 없이 잠금을 푼다 (6.11절) */
static void settle_cardless(conn_t *c, bool demand)
{
    if (c->cardless && !demand && !is_waiting(c->state)) {
        c->cardless = false;
        c->locked = false;
        c->lock_card = CARD_NONE;
    }
}

/* 충전이나 요청이 끝났으면 우선을 푼다 (6.9절 "풀기"). in은 우선과 상관없는 실제 예약 설정이다. */
static void settle_prio(conn_t *c, const conn_in_t *in, bool demand)
{
    if (!c->prio || demand || is_waiting(c->state)) {
        return;
    }
    c->prio = false;
    if (c->state == ST_IDLE && in->sched_on && in->window != WIN_IN && car_plugged(in->car) &&
        cable_ok(in->cable_da)) {
        enter_book(c, in);
    }
}

/* 요구여도 여유 대기에 두어야 함 (5.2절 00번 줄). 옆 차에는 요구가 아닌 것으로 보인다 */
static bool is_held(const conn_t *c)
{
    return c->testing || c->stop_hold;
}

/* 여유 대기로 감 (6.3절). load_caused: 충전하다가 온 것이면 쉰 횟수에 셀지.
 * 고장이나 태양광 막힘이면 false */
static void enter_pause(conn_t *c, bool load_caused)
{
    if (c->state == ST_CHARGE) {
        c->pause_from_charge = true;
        c->pause_long = load_caused && c->pause_age[1] <= PAUSE_WINDOW_TICKS;
        if (load_caused) {
            c->pause_age[1] = c->pause_age[0];
            c->pause_age[0] = 0;
        }
    }
    c->state = ST_PAUSE;
    c->paused = true;
}

/* 여유가 돌아온 뒤 10초를 확인해야 하는 요청이면 true:
 * 충전하다가 쉬었거나, 여유 대기를 거친 예약 요청 (6.3절) */
static bool needs_hold(const conn_t *c)
{
    return c->pause_from_charge || (c->booked && c->paused);
}

/* 6.3절 표의 집 여유 조건(10초, 5분)을 채웠으면 true. 여유는 충분하다고 본다. */
static bool room_waited(const conn_t *c, bool held)
{
    if (!needs_hold(c)) {
        return true;
    }
    return held && (!c->pause_long || c->pause_age[0] >= PAUSE_LONG_TICKS);
}

/* 여유가 충분할 때, 충전이 아닌 커넥터를 충전으로 바꿔도 되면 true (6.3절 투입 가능).
 * 양보하던 차의 조건은 step_yield가 따로 본다. */
static bool may_start(const conn_t *c, bool held)
{
    return c->fault == FAULT_NONE && !c->sun_blocked && room_waited(c, held);
}

/* 복구 시간이 막고 있으면 true (6.10절, 5.2절 0a번 줄).
 * joins: 먼저 있던 차가 있고 함께 충전할 수 있음. 투입 대기 1초는 복구 시간에 들어 있다.
 * 투입 대기 중에 먼저 있던 차가 없어져도 복구 시간이 다 지나기 전에는 붙지 않는다 (S23). */
static bool recover_blocks(const conn_t *c, bool joins)
{
    return c->recover_left > (joins ? JOIN_TICKS : 0u) || (c->ext_pending && !c->prio);
}

/* 다른 차에 끼어드는 것이 아니라 혼자 바로 붙을 수 있음 */
static bool ready_alone(const conn_t *c, bool held)
{
    return may_start(c, held) && !recover_blocks(c, false);
}

/* 한 대만 태양광 적용인데 여유가 120에 못 미쳐 두 대가 함께 충전할 수 없음 (6.8절) */
static bool one_at_a_time(const conn_in_t in[], int32_t room_da)
{
    return in[0].solar != in[1].solar && room_da < ROOM_TURN_DA;
}

/* 쓸 수 있는 태양광 (6.8절). 모자라면 버티는 6A로 본다. */
static int32_t usable_sun(const supply_t *s)
{
    return s->sun_ok ? s->spare_da : SOLAR_MIN_DA;
}

/* 커넥터가 받을 수 있는 가장 큰 전류: "상한" (6.9절) */
static int32_t cap_of(const conn_t *c, const conn_in_t *in, const supply_t *s)
{
    int32_t cap_da = in->cable_da;

    if (c->derate_da != 0) {
        cap_da = min_da(cap_da, c->derate_da);
    }
    if (in->solar) {
        cap_da = min_da(cap_da, usable_sun(s));
    }
    return cap_da;
}

/* 우선 나눔의 "몫" (6.9절): 보통은 2 대 1이고, 한쪽이 상한 때문에 못 받는 것은 다른 쪽에 준다. */
static void split_room(int prio, int32_t room_da, const int32_t cap_da[], int32_t part_da[])
{
    const int other = 1 - prio;

    part_da[other] = min_da(room_da / 3, cap_da[other]);
    part_da[prio] = min_da(room_da - part_da[other], cap_da[prio]);
    if (part_da[prio] == cap_da[prio]) {
        part_da[other] = min_da(room_da - part_da[prio], cap_da[other]);
    }
}

/* 우선 차와 옆 차가 함께 충전할 수 있음 (6.9절) */
static bool can_share(int prio, int32_t room_da, const int32_t cap_da[])
{
    int32_t part_da[CONN_COUNT];

    split_room(prio, room_da, cap_da, part_da);
    return part_da[1 - prio] >= SHARE_MIN_DA;
}

/* 이번 호출의 두 커넥터 사이 (6.8절, 6.9절) */
typedef struct {
    int  prio;       /* 우선 차. 없으면 NO_CONN */
    bool solo;       /* 두 대가 함께 충전할 수 없음 */
    bool share_held; /* 우선 차와 함께 충전할 수 있음이 10초 이어짐 */
} pair_t;

/* 이어진 시간을 재므로 매 호출 한 번, 5.1절을 마친 뒤에 부른다. */
static pair_t read_pair(const conn_in_t in[], const supply_t *s)
{
    pair_t pair = { .prio = NO_CONN };
    int32_t cap_da[CONN_COUNT];

    for (int i = 0; i < CONN_COUNT; i++) {
        cap_da[i] = cap_of(&conns[i], &in[i], s);
        if (conns[i].prio) {
            pair.prio = i;
        }
    }
    const bool share = pair.prio != NO_CONN && can_share(pair.prio, s->room_da, cap_da);
    pair.solo = pair.prio != NO_CONN ? !share : one_at_a_time(in, s->room_da);
    pair.share_held = held_for(&share_ticks, share, ROOM_HOLD_TICKS);
    return pair;
}

/* 태양광 막힘을 정한다 (6.8절). 5.1절을 마친 뒤, 차례 시간보다 먼저 부른다. */
static void step_sun(const conn_in_t in[], const bool was_charging[], const bool demand[],
                     const supply_t *s)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const conn_t *other = &conns[1 - i];

        if (!in[i].solar) {
            c->sun_blocked = false;
        } else if (!was_charging[i]) {
            c->sun_blocked = !s->sun_held;
        } else {
            /* 일반 차에 넘김: 대신 충전할 일반 차가 있으면 버티지 않는다 (답변 84, 85) */
            const bool hand_over = demand[i] && s->room_ok && one_at_a_time(in, s->room_da) &&
                                   demand[1 - i] && other->fault == FAULT_NONE &&
                                   !recover_blocks(other, false) &&
                                   (was_charging[1 - i] || other->state == ST_JOIN ||
                                    room_waited(other, s->room_held));
            c->sun_blocked = !s->sun_ok && (c->bridge_ticks >= BRIDGE_LIMIT_TICKS || hand_over);
        }
    }
}

/* 다른 커넥터보다 늦게 붙어야 하면 turn_left를 정한다 (6.4절).
 * 두 대가 같은 호출에 붙게 될 때는 누가 먼저 시작했는지와 상관없이 A가 먼저다.
 * 함께 쉬다 이어 갈 때만은 우선 차가 먼저다 (답변 91).
 * sun_waited: 직전 호출에 두 대 모두 태양광 막힘이었음 */
static void set_turns(const conn_in_t in[], const bool was_charging[], const bool demand[],
                      const request_t req[], const supply_t *s, const pair_t *pair,
                      bool sun_waited)
{
    conn_t *const a = &conns[0];
    conn_t *const b = &conns[1];

    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const int other = 1 - i;

        if (conns[other].fault != FAULT_NONE || conns[other].sun_blocked || is_held(&conns[other])) {
            c->turn_left = 0; /* 고장 났거나 해나 시험을 기다리는 차는 기다리지 않는다 */
        } else if (req[i].accepted && c->was_full && was_charging[other] && demand[other]) {
            c->turn_left = TURN_REFILL_TICKS;
            c->turn_resume = false;
        } else if (!demand[other] && conns[other].state != ST_PAUSE) {
            c->turn_left = 0; /* 먼저 있던 차의 충전이 끝났으므로 기다릴 까닭이 없다 */
        } else if (c->prio && c->turn_resume) {
            c->turn_left = 0;
        }
    }

    if (!s->room_ok || !demand[0] || !demand[1] || was_charging[0] || was_charging[1] ||
        a->fault != FAULT_NONE || b->fault != FAULT_NONE || a->sun_blocked || b->sun_blocked ||
        (pair->prio == NO_CONN && pair->solo) ||
        (a->recovering && b->recovering)) { /* 대신 1분 간격을 둔다 (space_recovery) */
        return;
    }
    if (req[0].fresh && req[1].fresh) {
        if (recover_blocks(a, false)) {
            return; /* A가 복구 시간을 기다리는 동안 B를 세워 둘 까닭이 없다 */
        }
        b->turn_left = TURN_START_TICKS;
        b->turn_resume = false;
    } else if (a->state == ST_PAUSE && ready_alone(a, s->room_held) &&
               b->state == ST_PAUSE && ready_alone(b, s->room_held) &&
               (sun_waited || (needs_hold(a) && needs_hold(b)))) {
        if (pair->solo) {
            return; /* 우선 차만 붙고 다른 차는 양보한다 */
        }
        /* 함께 기다리다 시작하면 그 전에 남은 차례는 버리고 새로 정한다.
         * 나눌 전류가 12A에 못 미치면 한쪽만 세워 두지 않고 함께 시작해 나눈다. */
        const bool enough = s->room_da >= ROOM_TURN_DA &&
                            !(in[0].solar && in[1].solar && s->spare_da < ROOM_TURN_DA);
        conn_t *const first = b->prio ? b : a;
        conn_t *const second = b->prio ? a : b;
        first->turn_left = 0;
        second->turn_left = enough ? TURN_RESUME_TICKS : 0u;
        second->turn_resume = true;
    }
}

/* 이번 호출에 커넥터 i가 옆 차에 양보하면 true: 우선 차에는 다른 차가 (6.9절), 우선 차가 없으면
 * 태양광 차에 일반 차가 (6.8절). 차례 시간을 정한 뒤에 부른다. */
static bool must_yield(int i, const conn_in_t in[], const bool was_charging[], const bool demand[],
                       const supply_t *s, const pair_t *pair)
{
    const conn_t *first = &conns[1 - i];
    const bool behind = pair->prio != NO_CONN ? pair->prio != i : !in[i].solar;

    return behind && pair->solo && demand[0] && demand[1] && s->room_ok &&
           first->fault == FAULT_NONE && !first->sun_blocked && !recover_blocks(first, false) &&
           (was_charging[1 - i] || first->state == ST_JOIN ||
            (may_start(first, s->room_held) && first->turn_left == 0));
}

/* 양보하느라 충전을 쉬는 것이 집의 다른 제품 때문이면 true. 쉰 횟수에 센다 (6.3절, 6.9절) */
static bool yield_counts(bool other_was_charging, const supply_t *s, const pair_t *pair)
{
    if (pair->prio == NO_CONN) {
        return other_was_charging && s->load_yield;
    }
    return shared_with == pair->prio && s->load_known &&
           !can_share(pair->prio, s->load_room_da, prev_cap_da);
}

/* 양보하던 기록을 갱신한다 (6.8절 "양보가 끝난 뒤", 6.9절 "다시 붙는 조건"). 옆 차가 계속 충전하는
 * 동안은 두 대가 함께 쓸 여유가 돌아와야 끝난다. keeps: 옆 차가 충전을 이어 감 */
static void step_yield(int i, const conn_in_t in[], bool yields, bool keeps, const supply_t *s,
                       const pair_t *pair)
{
    conn_t *c = &conns[i];
    bool enough;

    if (yields) {
        c->yielding = true;
        c->yield_prio = pair->prio != NO_CONN;
        return;
    }
    if (pair->prio != NO_CONN) {
        enough = pair->prio == i || (needs_hold(c) ? pair->share_held : !pair->solo);
        c->yield_prio = true;
    } else {
        /* 우선이 풀렸으면 6.3절의 조건만 본다 */
        enough = c->yield_prio || in[i].solar || !in[1 - i].solar ||
                 (needs_hold(c) ? s->pair_held : s->room_da >= ROOM_TURN_DA);
    }
    if (enough || !keeps || c->state != ST_PAUSE) {
        c->yielding = false;
    }
}

/* step_demand에 넘기는, 다른 커넥터와의 관계 */
typedef struct {
    bool yields;         /* 이번 호출에 양보함 */
    bool yield_counts;   /* 양보하느라 충전을 쉬면 쉰 횟수에 셈 */
    bool other_charging; /* 다른 커넥터가 먼저 있던 차로서 계속 충전함 */
    bool solo;           /* 두 대가 함께 충전할 수 없음 */
} peer_t;

/* 5.2절의 표 */
static void step_demand(conn_t *c, const supply_t *s, const peer_t *peer)
{
    /* 함께 충전할 수 있으면 전류를 낮추고 기다리는 1초까지 차례 시간에 들어간다 */
    const bool joins = peer->other_charging && !peer->solo;
    const uint32_t turn_end = joins ? JOIN_TICKS : 0u;

    if (is_held(c)) {
        enter_pause(c, false); /* 시험이 끝나고 정지를 떼면 이어 간다. 여유를 기다린 기록은 남기지 않는다 */
    } else if (c->fault != FAULT_NONE) {
        enter_pause(c, false); /* 요청은 남겨 두고 복귀하면 이어 간다 */
    } else if (recover_blocks(c, joins)) {
        enter_pause(c, false); /* 여유를 기다린 것이 아니므로 기록을 남기지 않는다 */
    } else if (!s->room_ok) {
        enter_pause(c, s->load_pause);
        c->waited_room = true;
    } else if (c->sun_blocked) {
        enter_pause(c, false);
        c->waited_room = true;
    } else if (peer->yields) {
        enter_pause(c, peer->yield_counts);
        c->waited_room = true;
    } else if (c->state == ST_CHARGE) {
        /* 이어서 충전 */
    } else if (c->state != ST_JOIN && (c->yielding || !may_start(c, s->room_held))) {
        enter_pause(c, false); /* 충전하다가 온 것이 아니므로 세지 않는다 */
        c->waited_room = true;
    } else if (c->state != ST_JOIN && c->turn_left > turn_end) {
        c->state = ST_TURN;
    } else if (!peer->other_charging || (c->state == ST_JOIN && c->join_ticks >= JOIN_TICKS)) {
        c->state = ST_CHARGE;
        c->was_full = false;
        c->waited_room = false;
        c->turn_left = 0;
    } else if (c->state != ST_JOIN) {
        c->state = ST_JOIN;
        c->join_ticks = 0;
    }
}

/* 버틴 시간을 잰다 (6.8절). 새 상태를 정한 뒤에 부른다. 해가 돌아와도 지우지 않는다. */
static void count_bridge(conn_t *c, bool solar, bool sun_ok)
{
    if (solar && !sun_ok && c->state == ST_CHARGE) {
        c->bridge_ticks++;
    }
}

/* 두 대가 전류를 나누는 중 (3절) */
static bool both_sharing(void)
{
    return (conns[0].state == ST_CHARGE || conns[0].state == ST_JOIN) &&
           (conns[1].state == ST_CHARGE || conns[1].state == ST_JOIN);
}

/* 공통값을 이어서 올릴 기준 (3절). 이어지는 커넥터가 없으면 -1.
 * 직전 호출이 우선 나눔이었으면 공통값이 없으므로 각자의 offer 중 작은 값으로 하되, 둘 다 이어지는데
 * 한쪽만 뜨거워서 낮췄으면 낮추지 않은 쪽의 값으로 한다. */
static int32_t base_offer(const bool was_charging[])
{
    const conn_t *a = &conns[0];
    const conn_t *b = &conns[1];
    const bool keeps_a = a->state == ST_CHARGE && was_charging[0];
    const bool keeps_b = b->state == ST_CHARGE && was_charging[1];

    if (!keeps_a && !keeps_b) {
        return -1;
    }
    if (!prev_split) {
        return common_da; /* 뜨거워서 낮춘 offer가 아니라 공통값에서 이어 간다 */
    }
    if (!keeps_a || !keeps_b) {
        return keeps_a ? a->last_offer_da : b->last_offer_da;
    }
    if ((a->derate_da != 0) != (b->derate_da != 0)) {
        return a->derate_da != 0 ? b->last_offer_da : a->last_offer_da;
    }
    return min_da(a->last_offer_da, b->last_offer_da);
}

/* 두 커넥터에 똑같이 적용하는 공통값 (3절). was_charging은 직전 호출의 상태 */
static int32_t shared_offer(const conn_in_t in[], const bool was_charging[], const supply_t *s)
{
    int32_t sharers = 0;
    int32_t solar_sharers = 0;
    int32_t target_da = CABLE_MAX_DA;
    const int32_t base_da = base_offer(was_charging);

    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *c = &conns[i];
        if (c->state != ST_CHARGE && c->state != ST_JOIN) {
            continue;
        }
        sharers++;
        if (in[i].solar) {
            solar_sharers++;
        }
        if (in[i].cable_da < target_da) {
            target_da = in[i].cable_da;
        }
    }
    if (sharers == 0) {
        return 0;
    }
    if (s->room_da / sharers < target_da) {
        target_da = s->room_da / sharers;
    }
    if (solar_sharers > 0) {
        /* 버티는 동안에는 합쳐서 6A까지 준다. 함께 충전하는 일반 차도 같은 값에 맞춘다 (답변 78) */
        const int32_t usable_da = usable_sun(s);
        if (usable_da / solar_sharers < target_da) {
            target_da = usable_da / solar_sharers;
        }
    }
    /* 줄일 때와 새로 시작할 때는 바로, 이어지는 충전에서 올릴 때는 천천히 */
    if (base_da >= 0 && target_da > base_da) {
        target_da = base_da + OFFER_STEP_DA;
    }
    return target_da;
}

/* 충전 상태인 커넥터에 내줄 전류 (3절). 뜨거우면 이 커넥터만 공통값보다 낮춘다. */
static int32_t conn_offer(conn_t *c, bool was_charging)
{
    int32_t offer_da = common_da;

    if (c->hot && c->derate_da == 0) {
        c->derate_da = derated(common_da); /* 뜨거운 채로 릴레이가 붙음 */
    }
    if (c->derate_da != 0 && offer_da > c->derate_da) {
        offer_da = c->derate_da;
    }
    /* 식은 뒤에도 천천히 올린다 */
    if (was_charging && offer_da > c->last_offer_da + OFFER_STEP_DA) {
        offer_da = c->last_offer_da + OFFER_STEP_DA;
    }
    return offer_da;
}

/* 우선 나눔일 때 두 커넥터에 내줄 전류 (6.9절 "전류 나누기"). 충전 상태가 아니면 0 */
static void prio_offers(int prio, const conn_in_t in[], const bool was_charging[],
                        const supply_t *s, int32_t offer_da[])
{
    const int other = 1 - prio;
    int32_t cap_da[CONN_COUNT];
    int32_t part_da[CONN_COUNT];

    for (int i = 0; i < CONN_COUNT; i++) {
        cap_da[i] = cap_of(&conns[i], &in[i], s);
    }
    split_room(prio, s->room_da, cap_da, part_da);
    for (int i = 0; i < CONN_COUNT; i++) {
        if (conns[i].state == ST_CHARGE && conns[i].hot && conns[i].derate_da == 0) {
            conns[i].derate_da = derated(part_da[i]); /* 뜨거운 채로 릴레이가 붙음 */
            cap_da[i] = min_da(cap_da[i], conns[i].derate_da);
        }
    }
    split_room(prio, s->room_da, cap_da, part_da);

    for (int i = 0; i < CONN_COUNT; i++) {
        offer_da[i] = conns[i].state == ST_CHARGE ? part_da[i] : 0;
        if (was_charging[i]) {
            offer_da[i] = min_da(offer_da[i], conns[i].last_offer_da + OFFER_STEP_DA);
        }
    }
    /* 우선 차가 올라가는 동안에도 다른 차는 그 절반까지만. 다만 6A보다 낮추지는 않는다 (답변 87) */
    if (conns[prio].state == ST_CHARGE && offer_da[prio] < cap_da[prio]) {
        const int32_t half_da = offer_da[prio] / 2;
        offer_da[other] = min_da(offer_da[other], half_da > SHARE_MIN_DA ? half_da : SHARE_MIN_DA);
    }
}

/* 두 커넥터에 내줄 전류를 정해 기록한다. */
static void step_offers(const conn_in_t in[], const bool was_charging[], const supply_t *s,
                        const pair_t *pair)
{
    const bool split = pair->prio != NO_CONN && both_sharing();
    int32_t offer_da[CONN_COUNT] = { 0, 0 };

    if (split) {
        prio_offers(pair->prio, in, was_charging, s, offer_da);
    } else {
        common_da = shared_offer(in, was_charging, s);
        for (int i = 0; i < CONN_COUNT; i++) {
            if (conns[i].state == ST_CHARGE) {
                offer_da[i] = conn_offer(&conns[i], was_charging[i]);
            }
        }
    }
    prev_split = split;
    for (int i = 0; i < CONN_COUNT; i++) {
        record_offer(&conns[i], offer_da[i]);
        prev_cap_da[i] = cap_of(&conns[i], &in[i], s);
    }
    shared_with = NO_CONN;
    if (pair->prio != NO_CONN && conns[pair->prio].state == ST_CHARGE &&
        can_share(pair->prio, s->room_da, prev_cap_da)) {
        shared_with = pair->prio;
    }
}

static int32_t lamp_of(const conn_t *c, int32_t car)
{
    if (c->locked && c->state != ST_CHARGE && c->state != ST_DONE) {
        return LAMP_WAITING; /* 잠긴 동안은 빼도 되는 것처럼 보이면 안 된다 (S13) */
    }
    switch (c->state) {
    case ST_BOOK: /* 다가오는 예약에 저절로 시작할 때만 기다리는 중이다. 확정된 인증에는 늘 예약 카드가 있다 */
        return c->awaiting_window && c->booking_card != CARD_NONE ? LAMP_WAITING : LAMP_PLUGGED;
    case ST_CHARGE:
        return LAMP_CHARGING;
    case ST_WAIT:
    case ST_PAUSE:
    case ST_TURN:
    case ST_JOIN:
        return LAMP_WAITING;
    case ST_DONE:
        return LAMP_DONE;
    case ST_IDLE:
    default:
        return car_plugged(car) ? LAMP_PLUGGED : LAMP_OFF;
    }
}

/* 태양광 적용인지 (6.8절). 켜 둔 예약의 예약 시간과 연장 시간 안에는 예약이 먼저다. */
static bool solar_applies(const conn_t *c, const conn_in_t *in)
{
    return in->solar_on && !(in->sched_on && (in->window == WIN_IN || c->ext_min > 0));
}

/* 정전 직전의 기록 (커넥터 하나) */
typedef struct {
    int32_t lamp;
    int32_t user;
    int32_t prio;
    int32_t fault;
    int32_t need_reset;
} saved_t;

/* 6.10절 "복원"의 표. 첫 호출에 다른 모든 처리보다 먼저 한 번만 부른다. */
static void restore(const ctrl_in_t *in, const conn_in_t cin[])
{
    const saved_t saved[CONN_COUNT] = {
        { in->saved_lamp_a, in->saved_user_a, in->saved_prio_a, in->saved_fault_a, in->saved_need_reset_a },
        { in->saved_lamp_b, in->saved_user_b, in->saved_prio_b, in->saved_fault_b, in->saved_need_reset_b },
    };

    saved_outage = in->outage_min;
    if (in->saved_ok != 1) {
        return;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const saved_t *s = &saved[i];
        /* 카드 한 장으로는 한 대만 충전하므로 번호가 같으면 A만 되살린다 */
        const bool user_ok = s->user >= 1 && s->user <= CARD_MAX &&
                             !(i == 1 && conns[0].user == s->user);

        if (user_ok && (s->need_reset == 1 || s->lamp == LAMP_CHARGING || s->lamp == LAMP_WAITING)) {
            c->user = s->user;
            c->confirmed = true;
            c->booking_card = s->user;
            start_day(c, minute_ok(in->clock_min) ? 0 : -1);
            c->user_charged = s->lamp == LAMP_CHARGING;
        }
        if (s->need_reset == 1) {
            c->need_reset = true;
            c->fault_count = FAULT_COUNT_MAX;
            c->fault = s->fault == FAULT_LEAK ? FAULT_LEAK : FAULT_HEAT;
        } else if (c->user != CARD_NONE) {
            c->recovering = true;
            c->recover_left = RECOVER_TICKS;
            c->state = ST_PAUSE;
            c->paused = true;
            c->pause_from_charge = true; /* 짧은 쉼으로 다룬다 */
            c->bridge_ticks = BRIDGE_LIMIT_TICKS; /* 버티는 10분을 새로 주지 않는다 (답변 104) */
            c->locked = true;
            c->prio = s->prio == 1 && !(i == 1 && conns[0].prio);
            c->ext_pending = cin[i].sched_on; /* 바로 이어서 update_extension이 정한다 */
            saved_charging[i] = s->lamp == LAMP_CHARGING;
        }
    }
}

/* 정전 순간에 남아 있던 예약 시간(분)을 연장으로 정한다 (6.10절 "연장 시간"의 2, 3).
 * 예약 값과 시각이 모두 올바를 때 부른다. */
static void set_extension(conn_t *c, const conn_in_t *in, int32_t now, bool was_charging)
{
    const int32_t up_min = (int32_t)(up_ticks / MINUTE_TICKS);

    c->ext_pending = false;
    if (saved_outage < 0 || saved_outage > OUTAGE_MAX_MIN) {
        return;
    }
    int32_t cut = (now - saved_outage % DAY_MINUTES - up_min % DAY_MINUTES + 2 * DAY_MINUTES) %
                  DAY_MINUTES;
    if (was_charging && (cut + 1) % DAY_MINUTES == in->sched_start) {
        cut = in->sched_start; /* 분 단위로 자르면서 생긴 차이 */
    }
    if (window_of(cut, in->sched_start, in->sched_end) != WIN_IN) {
        return;
    }
    c->ext_min = (in->sched_end - cut + DAY_MINUTES) % DAY_MINUTES;
    c->ext_age = min_da(up_min, DAY_MINUTES);
    c->ext_start = in->sched_start;
    c->ext_end = in->sched_end;
}

/* 연장 시간을 정하고 잰다. 끝났거나 없어졌으면 ext_min을 0으로 한다. */
static void update_extension(int i, const conn_in_t *in, int32_t now, int32_t passed_min)
{
    conn_t *c = &conns[i];

    if (!in->sched_on) {
        drop_extension(c);
        return;
    }
    if (c->ext_pending) {
        if (in->window != WIN_INVALID) {
            set_extension(c, in, now, saved_charging[i]);
        }
    } else if (in->sched_start != c->ext_start || in->sched_end != c->ext_end) {
        c->ext_min = 0;
    } else {
        c->ext_age = min_da(c->ext_age + passed_min, DAY_MINUTES);
    }
    if (c->ext_age >= c->ext_min) {
        c->ext_min = 0;
    }
}

/* 5.1절을 마친 뒤: 요청이 끝났으면 연장도, 복구 시간까지 지났으면 복구 대상도 끝난다. */
static void settle_recovery(conn_t *c)
{
    if (has_request(c) || c->kept) {
        return;
    }
    drop_extension(c);
    if (c->recover_left == 0) {
        c->recovering = false;
    }
}

/* 두 복구 대상이 같은 호출에 붙을 수 있을 때 먼저 하는 쪽 (6.10절, 답변 101). in은 실제 예약 설정이다. */
static int recover_first(const conn_in_t in[], int32_t now)
{
    bool booked[CONN_COUNT];
    int32_t to_end[CONN_COUNT];

    if (conns[0].prio != conns[1].prio) {
        return conns[0].prio ? 0 : 1;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        booked[i] = in[i].sched_on && (in[i].window == WIN_IN || in[i].window == WIN_OUT);
        to_end[i] = (in[i].sched_end - now + DAY_MINUTES) % DAY_MINUTES; /* booked일 때만 씀 */
    }
    if (booked[0] != booked[1]) {
        return booked[0] ? 0 : 1;
    }
    return booked[0] && to_end[1] < to_end[0] ? 1 : 0;
}

/* 1분 간격 (6.10절). 둘 다 복구 대상이고 한쪽이 이번 호출에 붙으면 다른 쪽의 복구 시간을 늘린다.
 * 둘 다 복구 대상이면 충전 중인 차가 없으므로, 5.2절에서 바로 충전이 되는 조건만 보면 된다. */
static void space_recovery(const conn_in_t in[], const bool demand[], const bool yields[],
                           const supply_t *s, int32_t now)
{
    bool goes[CONN_COUNT];

    if (!conns[0].recovering || !conns[1].recovering) {
        return;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        goes[i] = demand[i] && s->room_ok && !yields[i] && conns[i].turn_left == 0 &&
                  ready_alone(&conns[i], s->room_held);
    }
    if (!goes[0] && !goes[1]) {
        return;
    }
    const int first = goes[0] && goes[1] ? recover_first(in, now) : goes[0] ? 0 : 1;
    conn_t *other = &conns[1 - first];
    if (other->recover_left < RECOVER_GAP_TICKS) {
        other->recover_left = RECOVER_GAP_TICKS;
    }
}

/* 시험할 수 있게 쉬고 있음 (6.11절). 상태를 바꾸기 전에 부른다. */
static bool is_resting(const conn_t *c, bool sched_on)
{
    /* 예약을 걸어 둔 차는 쉬는 것이 아니다. 예약 대기에서 정지를 누르면 떼는 호출까지 잠시 대기이지만
     * 예약은 그대로이므로 똑같이 본다 */
    if (c->state == ST_BOOK || (c->state == ST_IDLE && sched_on && c->skip_next)) {
        return !(c->confirmed && c->user != CARD_NONE) && c->booking_card == CARD_NONE;
    }
    return !has_request(c);
}

/* 시험을 끝내고 시작한다 (6.11절). 고장을 정한 뒤, 카드보다 먼저 부른다. room_da: 시험 전류를 빼지 않은 여유 */
static void step_tests(const conn_in_t in[], int32_t room_da)
{
    bool was_testing[CONN_COUNT];

    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];

        was_testing[i] = c->testing;
        if (!c->testing) {
            continue;
        }
        c->test_ticks++;
        if (in[i].stop) {
            c->stop_hold = true; /* 이 누름은 시험만 끝낸다 */
        }
        if (c->test_ticks >= TEST_TICKS || in[i].stop || c->fault != FAULT_NONE ||
            room_da < TEST_DA || !in[i].service) {
            c->testing = false;
        }
    }
    if (conns[0].testing && conns[1].testing && room_da < 2 * TEST_DA) {
        /* 나중에 시작한 쪽만 끝낸다. 함께 시작했으면 B */
        conns[conns[0].test_ticks < conns[1].test_ticks ? 0 : 1].testing = false;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const bool pressed = in[i].test_btn && !c->prev_test_btn;
        const int32_t need_da = conns[1 - i].testing ? 2 * TEST_DA : TEST_DA;

        c->prev_test_btn = in[i].test_btn;
        if (pressed && in[i].service && !was_testing[i] && is_resting(c, in[i].sched_on) && !in[i].stop &&
            c->fault == FAULT_NONE && room_da >= need_da) {
            c->testing = true;
            c->test_ticks = 0;
        }
    }
}

/* 충전하는 차가 쓸 수 있는 전류 사정: 시험 중이면 여유에서 시험 전류를 뺀다 (6.11절 "차 쪽 여유").
 * 두 커넥터가 함께 시험 중이면 충전하는 차가 없으므로 한 번만 빼도 된다.
 * load_*는 그대로 둔다: 시험 때문에 쉰 것은 쉰 횟수에 세지 않는다. */
static supply_t car_supply(const supply_t *s)
{
    supply_t car = *s;

    if (conns[0].testing || conns[1].testing) {
        car.room_da = s->room_da > TEST_DA ? s->room_da - TEST_DA : 0;
        car.room_ok = car.room_da >= ROOM_MIN_DA;
        car.room_held = s->pair_held; /* 차 쪽 여유 60은 원래 여유 120이다 */
    }
    return car;
}

/* 시험 중인 커넥터의 출력 (6.11절). 표시등과 잠금은 차 상태로만 정하고 기록은 바꾸지 않는다. */
static void show_test(int32_t car, int32_t *relay, int32_t *offer_da, int32_t *lamp, int32_t *lock)
{
    *relay = 1;
    *offer_da = TEST_DA;
    *lamp = !car_plugged(car) ? LAMP_OFF : car == CAR_FULL ? LAMP_DONE : LAMP_CHARGING;
    *lock = car_plugged(car);
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool service = in->service_key != 0;
    conn_in_t cin[CONN_COUNT] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop = in->stop_btn_a != 0,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da, .sched_on = in->sched_on_a != 0,
          .sched_start = in->sched_start_a_min, .sched_end = in->sched_end_a_min,
          .leak = in->leak_a != 0, .temp_dc = in->temp_a_dc, .solar_on = in->solar_on_a != 0,
          .prio_btn = in->prio_btn_a != 0, .service = service, .test_btn = in->test_btn_a != 0 },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop = in->stop_btn_b != 0,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da, .sched_on = in->sched_on_b != 0,
          .sched_start = in->sched_start_b_min, .sched_end = in->sched_end_b_min,
          .leak = in->leak_b != 0, .temp_dc = in->temp_b_dc, .solar_on = in->solar_on_b != 0,
          .prio_btn = in->prio_btn_b != 0, .service = service, .test_btn = in->test_btn_b != 0 },
    };
    const int32_t passed_min = minutes_passed(in->clock_min);

    if (booting) {
        restore(in, cin);
        booting = false;
    } else {
        up_ticks++;
        for (int i = 0; i < CONN_COUNT; i++) {
            if (conns[i].recover_left > 0) {
                conns[i].recover_left--;
            }
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        cin[i].window = window_of(in->clock_min, cin[i].sched_start, cin[i].sched_end);
        update_extension(i, &cin[i], in->clock_min, passed_min);
        cin[i].solar = solar_applies(&conns[i], &cin[i]);
    }

    const supply_t home = read_supply(in);
    const bool sum_over = conns[0].state == ST_CHARGE && conns[1].state == ST_CHARGE &&
                          (int64_t)cin[0].meas_da + cin[1].meas_da > home.room_da;
    const bool sun_waited = conns[0].sun_blocked && conns[1].sun_blocked;
    bool was_charging[CONN_COUNT];
    conn_in_t used[CONN_COUNT]; /* 우선 차의 예약과 태양광 모드를 끈 입력 */
    event_t ev[CONN_COUNT] = { { .card_stop = false }, { .card_stop = false } };
    request_t req[CONN_COUNT];
    bool demand[CONN_COUNT];
    bool active[CONN_COUNT]; /* 요구이고, 시험이나 정지 때문에 붙들려 있지 않음 */
    bool yields[CONN_COUNT];
    bool keeps[CONN_COUNT]; /* 충전하던 것을 이번에도 이어 감 */

    const bool reset_pressed = service && in->reset_btn != 0 && !prev_reset;
    prev_reset = in->reset_btn != 0;
    for (int i = 0; i < CONN_COUNT; i++) {
        step_fault(&conns[i], &cin[i], reset_pressed);
        step_heat(&conns[i], &cin[i]);
    }
    step_tests(cin, home.room_da);
    const supply_t supply = car_supply(&home);

    step_cards(in->card_id, in->clock_min, passed_min, supply.sun_held, cin, ev);
    for (int i = 0; i < CONN_COUNT; i++) {
        used[i] = apply_prio(&conns[i], &cin[i]);
        was_charging[i] = conns[i].state == ST_CHARGE;
        demand[i] = step_alone(&conns[i], &used[i], &ev[i],
                               overload(&conns[i], cin[i].meas_da, sum_over), &req[i]);
        active[i] = demand[i] && !is_held(&conns[i]);
        settle_cardless(&conns[i], demand[i]);
        settle_prio(&conns[i], &cin[i], demand[i]);
        settle_recovery(&conns[i]);
    }
    const pair_t pair = read_pair(used, &supply);
    step_sun(used, was_charging, active, &supply);
    set_turns(used, was_charging, active, req, &supply, &pair, sun_waited);
    for (int i = 0; i < CONN_COUNT; i++) {
        yields[i] = must_yield(i, used, was_charging, active, &supply, &pair);
        keeps[i] = was_charging[i] && active[i] && supply.room_ok && !yields[i] &&
                   conns[i].fault == FAULT_NONE && !conns[i].sun_blocked &&
                   !recover_blocks(&conns[i], false);
    }
    space_recovery(cin, active, yields, &supply, in->clock_min);
    for (int i = 0; i < CONN_COUNT; i++) {
        const int other = 1 - i;
        const peer_t peer = {
            .yields = yields[i],
            .yield_counts = yield_counts(was_charging[other], &supply, &pair),
            .other_charging = keeps[other],
            .solo = pair.solo,
        };
        step_yield(i, used, yields[i], keeps[other], &supply, &pair);
        if (demand[i]) {
            step_demand(&conns[i], &supply, &peer);
        }
    }

    step_offers(used, was_charging, &supply, &pair);
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];

        count_bridge(c, used[i].solar, supply.sun_ok);
        if (c->state == ST_CHARGE) {
            c->locked = true; /* 처음 전기가 들어갈 때 잠근다. 쉬거나 끝나도 그대로이다 */
            c->lock_card = CARD_NONE;
            c->user_charged = true;
            c->recovering = false;
            c->recover_left = 0;
        } else if (c->state == ST_PAUSE && c->sun_blocked && !is_held(c)) {
            c->user_sun_waited = true;
        }
    }

    out->relay_a = conns[0].state == ST_CHARGE;
    out->offer_a_da = conns[0].last_offer_da;
    out->lamp_a = lamp_of(&conns[0], in->car_a);
    out->relay_b = conns[1].state == ST_CHARGE;
    out->offer_b_da = conns[1].last_offer_da;
    out->lamp_b = lamp_of(&conns[1], in->car_b);
    out->card_msg = card_msg;
    out->lock_a = conns[0].locked;
    out->user_a = conns[0].user;
    out->lock_b = conns[1].locked;
    out->user_b = conns[1].user;
    out->fault_a = conns[0].fault;
    out->need_reset_a = conns[0].need_reset;
    out->fault_b = conns[1].fault;
    out->need_reset_b = conns[1].need_reset;
    out->prio_a = conns[0].prio;
    out->prio_b = conns[1].prio;
    out->service_on = service;
    out->test_on_a = conns[0].testing;
    out->test_on_b = conns[1].testing;
    if (conns[0].testing) {
        show_test(in->car_a, &out->relay_a, &out->offer_a_da, &out->lamp_a, &out->lock_a);
    }
    if (conns[1].testing) {
        show_test(in->car_b, &out->relay_b, &out->offer_b_da, &out->lamp_b, &out->lock_b);
    }
}
