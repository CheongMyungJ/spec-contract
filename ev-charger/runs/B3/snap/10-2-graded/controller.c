/* 충전 제어기 (커넥터 A, B). 규칙 번호(R1~R69)와 "5절"은 requirements.md를,
 * "신고 3-n"은 bugs/3.md의 n번을, "신고 4-n", "신고 7-n"은 요청 4, 7을 구현한 뒤 받은 n번 신고를 가리킨다. 둘이 다르면 신고가 우선이다. */
#include "controller.h"

#define CAR_NONE       0
#define CAR_DEMAND     2
#define CAR_FULL       3

#define OFFER_MIN_DA   60    /* 6A: 여유나 케이블이 이보다 낮으면 충전하지 않는다 (R3, R12) */
#define OFFER_MAX_DA   320   /* controller.h의 출력 상한 (R1) */
#define OVER_MARGIN_DA 10    /* 1.0A: 이만큼까지는 초과가 아니다 (R4) */
#define OVER_TICKS     50    /* 5.0초까지는 충전을 계속한다 (R4) */
#define REQUEST_TICKS  600   /* 60.0초까지는 시작 요청이 유효하다 (R10) */
#define RAMP_DA        1     /* 한 주기에 0.1A = 1초에 1.0A (R1) */

#define LIMIT_MIN_DA   100   /* 집 한도가 이 범위 밖이면 LIMIT_SUBST_DA로 본다 (R15) */
#define LIMIT_MAX_DA   1000
#define LIMIT_SUBST_DA 200
#define LOAD_MAX_DA    1000  /* 집 부하의 정상 범위는 0~1000 (R11) */
#define LOAD_HOLD_TICKS 600  /* 60.0초까지는 마지막 정상값을 쓴다 (R11) */

#define RESUME_TICKS   100   /* 여유가 10.0초 이어지면 이어서 한다 (R12) */
#define LONG_REST_TICKS 3000 /* 긴 쉼은 5분도 지나야 한다 (R12) */
#define REST_WINDOW_TICKS 36000 /* 1시간 안에 세 번째면 긴 쉼 (R14) */

#define JOIN_TICKS     10    /* 앞 차의 전류를 낮추고 1.0초 뒤에 붙인다 (R18) */
#define TURN_TICKS     90    /* 함께 쉬던 B는 A보다 9.0초 뒤에 합류를 시작한다 (R17) */
#define START_TURN_TICKS 290 /* 함께 시작을 누르면 B는 29.0초 뒤에 합류를 시작해 30.0초에 붙는다 (신고 3-1) */
#define REFILL_TICKS   5990  /* 다 찼던 차는 599.0초 뒤에 합류를 시작해 10분에 붙는다 (신고 3-3) */
#define REFILL_DONE_TICKS 6000 /* 그 10분이 된 때. 태양광 차는 이때부터 옆 차를 밀어낸다 (R46) */
#define TURN_SPARE_DA  120   /* 12A 이상일 때만 A, B 순서를 둔다 (R17). 이보다 적으면 태양광 차가 먼저다 (R46) */

#define SOLAR_MAX_DA   500   /* 태양광 남는 전류의 정상 범위는 0~500 (R43) */
#define SOLAR_RESUME_TICKS 600 /* 태양광이 60.0초 이어서 충분하면 이어서 한다 (R45) */
#define TOPUP_TICKS    6000  /* 사 온 전기를 보태는 것은 모두 합쳐 10분 (R45) */
#define SOLAR_WAIT_TICKS 864000 /* 한 번도 충전하지 못하면 카드를 댄 뒤 24시간까지 (R47) */

#define DAY_MIN        1440  /* 시각은 0~1439분 (R23) */

#define CARD_MAX       50    /* 등록된 카드는 1~50 (R30) */
#define CARD_TICKS     6000  /* 10분까지는 시작을 걸지 않은 카드가 유효하다 (R31, R37) */
#define CARD_MSG_TICKS 30    /* 카드를 뗀 뒤 안내를 3.0초 더 보인다 (R36) */

#define TEMP_FAULT_DC  900   /* 90도를 넘으면 과열 (R38) */
#define TEMP_HOT_DC    800   /* 80도를 넘으면 낮춘다 (R42) */
#define TEMP_COOL_DC   750   /* 75도 밑으로 식으면 되돌린다 (R42) */
#define TEMP_MIN_DC    (-400) /* 이보다 낮으면 센서 이상. 과열로 다룬다 (R38) */
#define FAULT_CLEAR_TICKS 600 /* 원인이 없어지고 60.0초 뒤에 풀린다 (R40) */
#define FAULT_LIMIT    3     /* 세 번째 고장은 리셋을 기다린다 (R41) */

#define BOOT_WAIT_TICKS 3000 /* 이어서 하는 것은 전기가 들어오고 300.0초부터 (R58) */
#define BOOT_GAP_TICKS 600   /* 두 대면 60.0초 간격 (R58) */
#define TICKS_PER_MIN  600
#define UNLOCK_TICKS   100   /* 정지를 누른 채 켜서 10.0초가 되면 푼다 (R61) */
#define OUTAGE_MAX_MIN 10000 /* R54 */

#define TEST_DA        60    /* 시험 전류 6A. 시험 몫이기도 하다 (R65, R66) */
#define TEST_TICKS     1200  /* 시험은 2분 (R64) */

/* fault 출력 */
#define FAULT_NONE     0
#define FAULT_LEAK     1
#define FAULT_HEAT     2

/* card_msg 출력 */
#define MSG_NONE       0
#define MSG_ACCEPTED   1
#define MSG_REJECTED   2

enum { A, B, CONNS };

/* ST_RESTING과 ST_FAULT 말고는 값이 lamp 출력과 같다 (2절). */
typedef enum {
    ST_NONE     = 0,
    ST_PLUGGED  = 1,
    ST_CHARGING = 2,
    ST_DONE     = 3,
    ST_WAITING  = 4,
    ST_RESTING  = 5,         /* 쉼. lamp로는 4를 내보낸다 */
    ST_FAULT    = 6          /* 고장. lamp는 차에 따라 정한다 */
} state_t;

/* 고장이 저절로 풀린 뒤에 이어 갈 요청 (R40) */
typedef enum {
    CARRY_NONE,
    CARRY_START,
    CARRY_REST
} carry_t;

/* 이번 주기에 고장이 어떻게 바뀌었는지 */
typedef enum {
    FAULT_SAME,
    FAULT_BEGAN,
    FAULT_CLEARED,           /* 1분이 지나 저절로 풀림 (R40) */
    FAULT_RESET              /* 사람이 리셋함 (R41) */
} fault_event_t;

/* 이번 주기의 충전기 몫, 또는 거기에서 시험 몫을 뺀 여유 전류 (3절) */
typedef struct {
    int32_t da;              /* known이 0이면 뜻이 없다 */
    int     known;
    int     can_start;       /* "여유 있음": 이번 주기의 부하가 정상이고 6A 이상 */
} spare_t;

/* 이번 주기의 태양광 (3.1절) */
typedef struct {
    int     on[CONNS];       /* 태양광 적용 (R43) */
    int32_t da;              /* 태양광 남는 전류. 범위 밖이면 0 */
    int     enough_two;      /* 두 대에 충분함 (R45) */
} solar_t;

/* 5절 1단계의 결과. CAND_NO가 아니면 유효한 시작 요청이 있고 준비된 "후보"다. */
typedef enum {
    CAND_NO,
    CAND_CONTINUE,           /* 충전하던 중 */
    CAND_NEW,                /* 새로 시작 */
    CAND_RESTED              /* 쉬던 중 */
} cand_t;

/* 이번 주기가 커넥터의 예약으로 보아 어디인지 (R23) */
typedef enum {
    SCHED_OFF,               /* 예약 없음. 버튼으로만 시작한다 */
    SCHED_INSIDE,            /* 예약 시간 안 */
    SCHED_OUTSIDE,           /* 예약 시간 밖 */
    SCHED_UNKNOWN,           /* 시각 모름. 예약 시간 밖처럼 충전하지 않는다 */
    SCHED_NEVER              /* 설정이 이상하거나 시작과 끝이 같아 예약 시간이 오지 않는다 */
} sched_t;

/* 커넥터에 인증된 카드의 종류 (4.2절) */
typedef enum {
    AUTH_NONE,
    AUTH_TEMP,               /* 임시: 카드만 댔다. 10분이 지나면 무효 */
    AUTH_FIRM,               /* 확정: 시작을 눌렀거나 예약으로 시작했다 */
    AUTH_SCHED               /* 예약용: 주인이 멈춘 뒤. 다음 예약 시간의 자동 시작에만 쓴다 (R37) */
} auth_t;

/* 커넥터 하나의 입력 */
typedef struct {
    int32_t car;
    int32_t start_btn;
    int32_t stop_btn;        /* 카드를 처리한 뒤에는 "유효한 정지": 잠겨 있거나 보호 표시가 있으면 0 (R34, R39) */
    int32_t cable_da;
    int32_t meas_da;
    int32_t sched_on;
    int32_t sched_start_min;
    int32_t sched_end_min;
    int32_t leak;
    int32_t temp_dc;
    int32_t solar_on;
    int32_t prio_btn;
    int32_t test_btn;
} conn_in_t;

/* 커넥터마다 따로 두는 값. 지난 주기 수는 상한에서 멈추므로 오래 켜 두어도 넘치지 않는다. */
typedef struct {
    state_t state;
    int     prev_start;
    int     prev_stop;       /* 직전 주기의 유효한 정지 */
    int32_t offer_da;        /* 마지막으로 내보낸 허용 전류 */
    int32_t over_count;      /* 이어진 초과 주기의 수. 처음 나타난 주기(0초)가 1 */
    int32_t eased_ticks;     /* 허용 전류를 줄인 뒤 지난 주기 수 */
    int32_t wait_ticks;      /* 시작 요청의 60초를 잰 주기 수 (R10). 재지 않는 동안에는 0 */
    int32_t request_ticks;   /* 시작 요청이 생긴 뒤 지난 주기 수 (R22) */
    int     rest_solar;      /* 지금의 쉼이 태양광 쉼인지. 아니면 집 쉼 (R12) */
    int32_t rest_age;        /* 같은 차의 마지막 집 쉼이 시작된 뒤 지난 주기 수 */
    int32_t rest_age2;       /* 같은 차의 그 전 집 쉼이 시작된 뒤 지난 주기 수 */
    int     rest_long;       /* 지금의 쉼이 긴 쉼인지 (R14) */
    int32_t spare_count;     /* 쉬는 중 "여유 있음"이 이어진 주기의 수. 첫 주기(0초)가 1 */
    int     joining;         /* 합류 중 (R18). 이때 state는 ST_WAITING이나 ST_RESTING */
    int32_t join_ticks;      /* 합류를 시작한 뒤 지난 주기 수 */
    int     refilled;        /* 다 찬 뒤로 아직 다시 충전하지 않은 차 (신고 3-3) */
    int     held;            /* 그런 차가 10분을 기다리는 중이거나 다 기다림 */
    int32_t held_ticks;      /* 그 10분의 0초인 시작 요청 뒤 지난 주기 수 */
    int     sched_was_inside; /* 시각 모름이 아니었던 마지막 주기에 예약 시간 안이었는지 (R25) */
    int     sched_due;       /* 예약 몫: 예약으로 시작할 일이 남아 있음 (R25) */
    int     sched_ahead;     /* 이번 주기가 예약 시각을 기다리는 주기인지 (R28) */
    int     sched_skip;      /* 기다리다 정지를 눌러 다음 예약 시간을 건너뜀 (신고 4-1) */
    int     sched_expecting; /* 직전 주기에 꽂히거나 고장인 채, 건너뛰지 않을 예약 시간을 기다렸는지 (신고 4-2) */
    int32_t user;            /* 인증된 카드. 없으면 0 */
    auth_t  auth;
    int32_t auth_ticks;      /* 임시 인증이나 다시 걸기의 카드를 댄 뒤 지난 주기 수 */
    int     rearmed;         /* 예약용 인증의 카드를 다시 대어 시작 버튼이 듣는 중 (R37) */
    int32_t user_age;        /* 그 인증을 만든 카드를 댄 뒤 지난 주기 수 (R47) */
    int32_t user_min;        /* 그 뒤 clock_min으로 지난 분 (신고 7-1) */
    int     charged;         /* 인증된 뒤로 충전한 적이 있는지 (R47) */
    int     locked;          /* 잠금 (R32) */
    int32_t fault;           /* 고장 표시. FAULT_NONE이 아니면 고장 중이다 (R38) */
    int32_t clear_count;     /* 고장 중 원인 없음이 이어진 주기의 수. 첫 주기(0초)가 1 */
    int32_t fault_count;     /* 차를 꽂은 뒤 고장 난 횟수 (R41) */
    int     need_reset;
    carry_t carry;           /* 고장이 아닐 때는 언제나 CARRY_NONE (풀리는 주기의 처리 중은 제외) */
    int     guarded;         /* 보호 표시: 충전을 걸어 둔 채 고장으로 잠금만 풀림 (R39) */
    int     hot;             /* 뜨거움 (R42) */
    int     became_hot;      /* 이번 주기에 뜨거움이 됨 */
    int32_t cap_da;          /* 뜨거울 때의 상한. 식은 뒤 되돌리는 중에도 0이 아니다. 없으면 0 */
    int     topping;         /* 이번 주기에 태양광이 모자라 사 온 전기를 보태 충전함 (R45) */
    int32_t topup_ticks;     /* 충전을 걸어서 끝낼 때까지 보탠 주기 수의 합 */
    int     prio;            /* 우선이 걸림 (R48). 한 번에 한쪽만 1이다 */
    int     prev_prio_btn;

    /* 정전 뒤 이어서 하기 (4.4절). clear_auth가 모두 지운다 */
    int     restored;        /* 인증을 기록에서 되살림 (R55) */
    int     clock_seen;      /* 시각 모름이 아닌 주기가 있었는지 (R25의 2) */
    int     resumable;       /* 300초 전에 온 예약 시작은 시작 대신 재개 대상이 됨 (R56의 3) */
    int     undecided;       /* 재개할지 아직 정하지 않음 (R56) */
    int     candidate;       /* undecided일 때, 재개 후보인지 */
    int     resume;          /* 재개 대상이고 아직 릴레이가 붙지 않음 */
    int     ext_undecided;   /* 우선으로 재개했으나 시각을 몰라 연장 시간을 아직 못 정함 */
    int32_t ext_left_min;    /* 0초 때 남은 예약. 0이면 연장 시간이 없음 (R57) */
    int32_t ext_gone_min;    /* 그중 지난 분 */
    int     undo;            /* 되돌리기 표시 (R58). 10분은 auth_ticks로 잰다 */
    int     undo_locked;     /* 이하 되돌릴 값 */
    int     undo_guarded;
    int     undo_prio;
    int     undo_undecided;

    /* 정비 모드의 시험 (4.5절). 상태와 잠금(state, locked)은 시험과 관계없이 손님의 충전만 나타낸다 */
    int     testing;         /* 시험 전류를 내보내는 중 */
    int     test_ended;      /* 시험이 이번 주기에 끝남 */
    int32_t test_ticks;      /* 시험 릴레이가 붙은 뒤 지난 주기 수 (R64) */
    int     prev_test_btn;
    int     stop_spent;      /* 시험을 끝낸 정지 버튼을 아직 떼지 않음. 손님의 충전에는 듣지 않는다 (R64) */
} conn_t;

static conn_t  conns[CONNS];

static int32_t common_da;    /* 직전 주기의 공통 전류. 뜨거워서 낮추기 전의 값 (3절). was_split이면 뜻이 없다 */
static int     was_split;    /* 직전 주기에 우선 차와 옆 차로 나눴는지 (R51) */
static int     prev_reset;   /* 직전 주기의 리셋 버튼 */

static int32_t load_da;      /* 마지막 정상 집 부하 */
static int32_t load_age;     /* 그 값이 들어온 뒤 지난 주기 수. 상한이면 쓸 수 없음 */
static int32_t solar_ticks;  /* 태양광 6A 이상이 이어진 주기의 수. 첫 주기(0초)가 1 (R45) */
static int32_t solar_two_ticks; /* 두 대에 충분함이 이어진 주기의 수. 첫 주기(0초)가 1 (R45) */
static int     b_turn;       /* B가 A 다음 순서를 기다리는 중 (R17, 신고 3-1) */
static int     b_turn_start; /* 그 순서가 함께 시작한 것인지. 아니면 함께 쉬던 것 (R20, R17) */
static int32_t b_turn_left;  /* 그 순서에서 B가 합류를 시작하기까지 남은 주기 수. 그 뒤로는 -JOIN_TICKS까지 내려간다 */

static int32_t boot_ticks;   /* 첫 주기(0초)부터 지난 주기 수. 첫 주기 전에는 -1, BOOT_WAIT_TICKS에서 멈춘다 */
static int32_t boot_sub;     /* 0초부터 지난 분을 세는 데 쓰는 주기 수 */
static int32_t boot_min;     /* 0초부터 지난 분. DAY_MIN에서 멈춘다 */
static int32_t boot_min_mod; /* 0초부터 지난 분을 DAY_MIN으로 나눈 나머지 */
static int32_t boot_clock;   /* 전기가 들어온 시각. 아직 모르면 -1 (R58) */
static int32_t outage_min;   /* 끊겨 있던 분 (R54) */
static int32_t resumed_ticks[CONNS]; /* 재개 대상으로 처음 붙은 뒤 지난 주기 수. BOOT_GAP_TICKS에서 멈춘다 */
static int32_t stop_held[CONNS]; /* 0초부터 이어진 정지 버튼의 주기 수. 끊겼거나 끝났으면 -1 (R61) */

static int32_t last_clock;   /* 마지막으로 정상이었던 clock_min. 아직 없으면 -1 */
static int32_t prev_card;    /* 직전 주기의 card_id */
static int32_t pending_card; /* 대기 카드: 어느 커넥터의 것인지 아직 모르는 카드. 없으면 0 (R31) */
static int32_t pending_ticks; /* 대기 카드를 댄 뒤 지난 주기 수 */
static int32_t pending_min;  /* 그 뒤 clock_min으로 지난 분 (신고 7-1) */
static int32_t card_msg;     /* 지금 보이는 안내 (R36) */
static int32_t card_msg_left; /* 카드를 뗀 뒤 안내를 더 보일 주기 수 */

static void age_tick(int32_t *age, int32_t max)
{
    if (*age <= max) {
        ++*age;
    }
}

static int32_t min_da(int32_t a, int32_t b)
{
    return a < b ? a : b;
}

static void forget_rests(conn_t *c)
{
    c->rest_age = REST_WINDOW_TICKS + 1;
    c->rest_age2 = REST_WINDOW_TICKS + 1;
}

static void drop_extension(conn_t *c)
{
    c->ext_undecided = 0;
    c->ext_left_min = 0;
    c->ext_gone_min = 0;
}

/* 정전 뒤 이어서 하기에 관한 것을 모두 지운다. */
static void forget_outage(conn_t *c)
{
    c->restored = 0;
    c->resumable = 0;
    c->undecided = 0;
    c->candidate = 0;
    c->resume = 0;
    c->undo = 0;
    drop_extension(c);
}

/* R35. 건너뛰기 표시도 인증과 함께 지운다 (R28). */
static void clear_auth(conn_t *c)
{
    c->user = 0;
    c->auth = AUTH_NONE;
    c->auth_ticks = 0;
    c->rearmed = 0;
    c->user_age = 0;
    c->user_min = 0;
    c->charged = 0;
    c->sched_skip = 0;
    forget_outage(c);
}

void ctrl_init(void)
{
    int i;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        c->state = ST_NONE;
        c->prev_start = 1;   /* 전원이 들어올 때 눌려 있던 시작은 새로 누른 것이 아니다 (R7) */
        c->prev_stop = 0;
        c->offer_da = 0;
        c->over_count = 0;
        c->eased_ticks = OVER_TICKS + 1;
        c->wait_ticks = 0;
        c->request_ticks = 0;
        forget_rests(c);
        c->rest_long = 0;
        c->rest_solar = 0;
        c->spare_count = 0;
        c->joining = 0;
        c->join_ticks = 0;
        c->refilled = 0;
        c->held = 0;
        c->held_ticks = 0;
        c->sched_was_inside = 0;
        c->sched_due = 0;
        c->sched_ahead = 0;
        c->sched_expecting = 0;
        clear_auth(c);
        c->locked = 0;
        c->fault = FAULT_NONE;
        c->clear_count = 0;
        c->fault_count = 0;
        c->need_reset = 0;
        c->carry = CARRY_NONE;
        c->guarded = 0;
        c->hot = 0;
        c->became_hot = 0;
        c->cap_da = 0;
        c->topping = 0;
        c->topup_ticks = 0;
        c->prio = 0;
        c->prev_prio_btn = 1;    /* R48 */
        c->clock_seen = 0;
        c->undo_locked = 0;
        c->undo_guarded = 0;
        c->undo_prio = 0;
        c->undo_undecided = 0;
        c->testing = 0;          /* 시험은 정전 뒤에 이어지지 않는다 (R68) */
        c->test_ended = 0;
        c->test_ticks = 0;
        c->prev_test_btn = 1;    /* R63 */
        c->stop_spent = 0;
        resumed_ticks[i] = BOOT_GAP_TICKS;
        stop_held[i] = 0;
    }
    boot_ticks = -1;
    boot_sub = 0;
    boot_min = 0;
    boot_min_mod = 0;
    boot_clock = -1;
    outage_min = 0;
    common_da = 0;
    was_split = 0;
    prev_reset = 1;          /* 전원이 들어올 때 눌려 있던 것은 새로 누른 것이 아니다 (R41) */
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;   /* 정상값이 아직 없음 (R11) */
    solar_ticks = 0;
    solar_two_ticks = 0;
    b_turn = 0;
    b_turn_start = 0;
    b_turn_left = 0;
    last_clock = -1;
    prev_card = 0;
    pending_card = 0;
    pending_ticks = 0;
    pending_min = 0;
    card_msg = MSG_NONE;
    card_msg_left = 0;
}

/* 충전기 몫 (R11, R15). 상태와 관계없이 매 주기 한 번 부른다. */
static spare_t read_share(const ctrl_in_t *in)
{
    const int load_ok = in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA;
    const int limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= LIMIT_MAX_DA;
    spare_t spare;

    if (load_ok) {
        load_da = in->home_load_da;
        load_age = 0;
    } else {
        age_tick(&load_age, LOAD_HOLD_TICKS);
    }
    spare.da = (limit_ok ? in->home_limit_da : LIMIT_SUBST_DA) - load_da;
    spare.known = load_age <= LOAD_HOLD_TICKS;
    spare.can_start = load_ok && spare.da >= OFFER_MIN_DA;
    return spare;
}

/* 여유 전류: 충전기 몫에서 시험 몫을 뺀 것 (3절, R65) */
static spare_t spare_after_tests(const spare_t *share)
{
    spare_t spare = *share;

    spare.da -= (conns[A].testing + conns[B].testing) * TEST_DA;
    spare.can_start = share->can_start && spare.da >= OFFER_MIN_DA;
    return spare;
}

/* R43, R45. 상태와 관계없이 매 주기 한 번 부른다. 60초는 시험 중에도 그대로 재므로(R67) 충전기 몫으로 본다. */
static solar_t read_solar(int32_t solar_da, const conn_in_t in[CONNS], const sched_t sched[CONNS],
                          const spare_t *share)
{
    solar_t solar;
    int i;

    for (i = 0; i < CONNS; i++) {
        solar.on[i] = in[i].solar_on != 0 && sched[i] != SCHED_INSIDE   /* 예약이 먼저다 */
            && !conns[i].prio;   /* R50 */
    }
    solar.da = solar_da >= 0 && solar_da <= SOLAR_MAX_DA ? solar_da : 0;
    solar.enough_two = share->known && share->da >= OFFER_MIN_DA
        && solar.da / 2 >= min_da(OFFER_MIN_DA, share->da / 2);
    if (solar.da >= OFFER_MIN_DA) {
        age_tick(&solar_ticks, SOLAR_RESUME_TICKS);
    } else {
        solar_ticks = 0;
    }
    if (solar.enough_two) {
        age_tick(&solar_two_ticks, SOLAR_RESUME_TICKS);
    } else {
        solar_two_ticks = 0;
    }
    return solar;
}

/* R12, R14. 다른 상태에서 쉼으로 바뀌는 주기에만 부른다. for_solar면 태양광 쉼이고 횟수에 세지 않는다. */
static void begin_rest(conn_t *c, int for_solar)
{
    c->rest_solar = for_solar;
    if (!for_solar) {
        c->rest_long = c->rest_age2 <= REST_WINDOW_TICKS;
        c->rest_age2 = c->rest_age;
        c->rest_age = 0;
    }
    c->spare_count = 0;      /* 집 쉼에 들어가는 주기는 언제나 "여유 있음"이 아니다. 태양광 쉼은 이 값을 쓰지 않는다 */
    c->state = ST_RESTING;
}

/* R65. 시험 몫 때문에만 쉰다. 횟수에 세지 않고, 시험이 끝나면 10초를 기다리지 않는다 (R12, R14). */
static void begin_test_rest(conn_t *c)
{
    c->rest_solar = 0;
    c->rest_long = 0;
    c->spare_count = RESUME_TICKS + 1;
    c->state = ST_RESTING;
}

/* R4. 직전 상태가 충전 중인 주기에만 부른다. 끊어야 하면 1. */
static int overcurrent_trip(conn_t *c, int32_t meas_da)
{
    if (meas_da > c->offer_da + OVER_MARGIN_DA) {
        c->over_count++;
    } else {
        c->over_count = 0;
    }
    return c->over_count > OVER_TICKS + 1;
}

/* R21 (신고 3-2). 허용 전류보다 많이 쓰면서 집 전체 전류도 한도를 넘기는지.
 * 직전 주기에 둘 다 충전 중이었을 때만 부른다. */
static int trips_house(const conn_t *c, int32_t meas_da, int32_t other_meas_da, const spare_t *share)
{
    return meas_da > c->offer_da + OVER_MARGIN_DA
        && c->eased_ticks > OVER_TICKS      /* 줄인 뒤 51주기까지는 차가 따라 줄이는 시간 */
        && share->known
        && (int64_t)meas_da + other_meas_da > share->da;
}

static int is_waiting(const conn_t *c)
{
    return c->state == ST_WAITING || c->state == ST_RESTING;
}

static int is_minute(int32_t t)
{
    return t >= 0 && t < DAY_MIN;
}

/* 우선이 걸린 커넥터. 없으면 CONNS. */
static int prio_conn(void)
{
    return conns[A].prio ? A : conns[B].prio ? B : CONNS;
}

/* R23. 설정과 시각만 본다. 우선이 걸렸을 때 예약 없음으로 하는 것은 부르는 쪽에서 한다 (R50). */
static sched_t read_sched(const conn_in_t *in, int32_t now)
{
    const int32_t start = in->sched_start_min;
    const int32_t end = in->sched_end_min;
    int inside;

    if (in->sched_on == 0) {
        return SCHED_OFF;
    }
    if (!is_minute(start) || !is_minute(end) || start == end) {
        return SCHED_NEVER;
    }
    if (!is_minute(now)) {
        return SCHED_UNKNOWN;
    }
    if (start < end) {
        inside = now >= start && now < end;
    } else {
        inside = now >= start || now < end;   /* 자정을 넘는 예약 */
    }
    return inside ? SCHED_INSIDE : SCHED_OUTSIDE;
}

static int no_car(const conn_in_t *in)
{
    return in->car <= CAR_NONE || in->car > CAR_FULL;
}

/* 차가 있고 아직 다 차지 않았는지. 아니면 시작 요청은 버린다 (R9) */
static int can_request(const conn_in_t *in)
{
    return !no_car(in) && in->car != CAR_FULL;
}

/* R42. 센서가 이상한 주기에는 바꾸지 않는다. */
static void update_hot(conn_t *c, int32_t temp_dc)
{
    const int was_hot = c->hot;

    if (temp_dc > TEMP_HOT_DC) {
        c->hot = 1;
    } else if (temp_dc >= TEMP_MIN_DC && temp_dc < TEMP_COOL_DC) {
        c->hot = 0;
    }
    c->became_hot = c->hot && !was_hot;
}

/* R38 */
static int32_t fault_cause(const conn_in_t *in)
{
    if (in->leak != 0) {
        return FAULT_LEAK;
    }
    return in->temp_dc > TEMP_FAULT_DC || in->temp_dc < TEMP_MIN_DC ? FAULT_HEAT : FAULT_NONE;
}

/* 5절의 0. 고장의 시작과 풀림, 횟수를 정한다 (R38~R41).
 * 고장이 된 주기에는 state를 직전 상태 그대로 둔다. 이어 갈 요청을 정한 뒤에 바꾼다. */
static fault_event_t update_fault(conn_t *c, const conn_in_t *in, int reset_pressed)
{
    const int32_t cause = fault_cause(in);
    const int began = c->fault == FAULT_NONE && cause != FAULT_NONE;
    fault_event_t event;

    if (no_car(in)) {
        c->fault_count = 0;      /* 차를 꽂은 때부터 뽑을 때까지만 센다 */
    } else if (began) {
        c->fault_count++;
    }
    if (cause != FAULT_NONE) {
        c->fault = cause;
        c->clear_count = 0;
        if (!began) {
            return FAULT_SAME;
        }
        c->need_reset = c->fault_count >= FAULT_LIMIT;
        if (c->locked && !c->need_reset
            && (c->state == ST_CHARGING || is_waiting(c) || (c->undecided && c->candidate))) {
            c->guarded = 1;
        }
        if (c->undo_locked) {        /* 되돌려도 고장으로 풀린 잠금은 릴레이가 붙을 때 잠근다 */
            c->undo_locked = 0;
            c->undo_guarded = 1;
        }
        c->locked = 0;           /* 차를 뺄 수 있게 한다 (R39) */
        return FAULT_BEGAN;
    }
    if (c->fault == FAULT_NONE) {
        return FAULT_SAME;
    }
    age_tick(&c->clear_count, FAULT_CLEAR_TICKS);
    if (c->need_reset) {
        if (!reset_pressed) {
            return FAULT_SAME;
        }
        c->fault_count = 0;
        event = FAULT_RESET;
    } else {
        if (c->clear_count <= FAULT_CLEAR_TICKS) {
            return FAULT_SAME;
        }
        event = FAULT_CLEARED;
    }
    c->fault = FAULT_NONE;
    c->need_reset = 0;
    c->state = c->carry == CARRY_REST ? ST_RESTING : ST_PLUGGED;
    return event;
}

/* 직전의 정상 시각에서 이번 시각까지 앞으로 간 분. 자정을 넘으면 이어서 센다.
 * 시각이 이상한 동안은 0이고, 돌아온 주기에 한꺼번에 센다. 매 주기 한 번 부른다. */
static int32_t clock_advance(int32_t now)
{
    int32_t minutes = 0;

    if (is_minute(now)) {
        if (last_clock >= 0) {
            minutes = (now - last_clock + DAY_MIN) % DAY_MIN;
        }
        last_clock = now;
    }
    return minutes;
}

/* 하루가 되면 멈추므로 오래 켜 두어도 넘치지 않는다. */
static void add_minutes(int32_t *total, int32_t minutes)
{
    *total = min_da(*total + minutes, DAY_MIN);
}

/* 5절의 1. 차가 없는 커넥터와 10분이 지난 카드의 인증을 지운다 (R31, R35, R37). */
static void expire_cards(const conn_in_t in[CONNS], int32_t minutes)
{
    int i;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        if (c->user != 0) {
            age_tick(&c->user_age, SOLAR_WAIT_TICKS);
            add_minutes(&c->user_min, minutes);
        }
        if (no_car(&in[i])) {
            clear_auth(c);
            c->locked = 0;
            c->guarded = 0;
        } else if (c->auth == AUTH_TEMP || c->rearmed) {
            age_tick(&c->auth_ticks, CARD_TICKS);
            if (c->auth_ticks > CARD_TICKS) {
                if (c->auth == AUTH_TEMP) {
                    clear_auth(c);
                } else {
                    c->rearmed = 0;
                }
            }
        }
    }
    if (pending_card != 0) {
        age_tick(&pending_ticks, CARD_TICKS);
        add_minutes(&pending_min, minutes);
        if (pending_ticks > CARD_TICKS) {
            pending_card = 0;
        }
    }
}

/* R58. 이어서 하기를 기다리는 동안 댄 주인 카드. 잠금을 풀되 10분 동안은 시작 버튼으로 되돌릴 수 있다. */
static void suspend_by_owner(conn_t *c, int sched_on)
{
    c->undo = 1;
    c->undo_locked = c->locked;
    c->undo_guarded = c->guarded;
    c->undo_prio = c->prio;
    c->undo_undecided = c->undecided || c->ext_undecided;
    c->ext_undecided = 0;
    c->locked = 0;
    c->guarded = 0;
    c->carry = CARRY_NONE;
    c->state = ST_PLUGGED;
    c->resume = 0;
    c->undecided = 0;
    c->auth = sched_on ? AUTH_SCHED : AUTH_TEMP;
    c->rearmed = sched_on;
    c->auth_ticks = 0;
}

/* R33. 주인 카드로 충전을 끝내고 잠금을 푼다. */
static void end_by_owner(conn_t *c, int sched_on)
{
    c->resume = 0;
    c->undecided = 0;
    drop_extension(c);
    c->locked = 0;
    c->guarded = 0;
    c->carry = CARRY_NONE;
    c->state = ST_PLUGGED;       /* 고장 중이면 뒤에서 다시 ST_FAULT가 된다 */
    if (sched_on) {
        c->auth = AUTH_SCHED;
        c->rearmed = 0;
    } else {
        clear_auth(c);
    }
}

/* R30. 새로 댄 카드를 처리하고 안내를 돌려준다. 주인이 끝낸 커넥터는 ended에 적는다.
 * awaiting은 정전 뒤 이어서 하기를 기다리는 동안인지 (R58). */
static int32_t take_card(int32_t card, const conn_in_t in[CONNS], const int awaiting[CONNS], int ended[CONNS])
{
    int i;

    if (card < 1 || card > CARD_MAX) {
        return MSG_REJECTED;
    }
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        if (c->user != card) {
            continue;            /* 카드 한 장은 한 커넥터에만 인증된다 */
        }
        if (c->locked || c->guarded) {
            if (awaiting[i]) {
                suspend_by_owner(c, in[i].sched_on != 0);
            } else {
                end_by_owner(c, in[i].sched_on != 0);
            }
            ended[i] = 1;
        } else if (c->auth == AUTH_TEMP) {
            c->auth_ticks = 0;
            c->user_age = 0;
            c->user_min = 0;
        } else if (c->auth == AUTH_SCHED) {
            c->rearmed = 1;
            c->auth_ticks = 0;
        }
        return MSG_ACCEPTED;
    }
    if (conns[A].user != 0 && conns[B].user != 0) {
        return MSG_REJECTED;
    }
    pending_card = card;
    pending_ticks = 0;
    pending_min = 0;
    return MSG_ACCEPTED;
}

/* R30, R36. 매 주기 한 번 부른다. */
static void read_card(int32_t card, const conn_in_t in[CONNS], const int awaiting[CONNS], int ended[CONNS])
{
    if (card != 0) {
        if (card != prev_card) {
            card_msg = take_card(card, in, awaiting, ended);
        }
        card_msg_left = CARD_MSG_TICKS;
    } else if (card_msg_left > 0) {
        card_msg_left--;
    } else {
        card_msg = MSG_NONE;
    }
    prev_card = card;
}

/* R31. 대기 카드가 어느 커넥터의 것인지. 아직 정할 수 없으면 CONNS. */
static int pending_owner(const conn_in_t in[CONNS], const sched_t sched[CONNS], const int pressed[CONNS])
{
    const int bare_a = conns[A].user == 0 && !no_car(&in[A]);   /* 인증 없는 차 */
    const int bare_b = conns[B].user == 0 && !no_car(&in[B]);
    int due[CONNS];
    int i;

    if (!bare_a && !bare_b) {
        return CONNS;
    }
    if (bare_a != bare_b) {
        return bare_a ? A : B;
    }
    for (i = 0; i < CONNS; i++) {
        due[i] = sched[i] == SCHED_INSIDE && can_request(&in[i]) && in[i].stop_btn == 0
            && conns[i].fault == FAULT_NONE;
    }
    if (due[A] != due[B]) {
        return due[A] ? A : B;
    }
    if (pressed[A]) {
        return A;
    }
    return pressed[B] ? B : CONNS;
}

/* R47 (신고 7-1). 한 번도 충전하지 못하고 태양광을 기다리기만 한 지 24시간이 지났으면 인증과 요청을 지운다.
 * 카드를 댄 시각이 다음 날 다시 되면 지난 것이다. 시각이 멈췄거나 이상해도 주기 수로 끝난다. */
static void expire_solar_wait(conn_t *c, int solar_on)
{
    if (solar_on && c->state == ST_RESTING && !c->charged
        && (c->user_min >= DAY_MIN || c->user_age > SOLAR_WAIT_TICKS)) {
        clear_auth(c);
        c->state = ST_PLUGGED;
    }
}

/* R48. 우선 버튼을 누르면 우선이 걸리는 차인지. real은 우선을 넣지 않고 정한 예약이다. */
static int can_prioritize(const conn_t *c, const conn_in_t *in, sched_t real, int ended, fault_event_t event)
{
    const int active = c->state == ST_CHARGING || is_waiting(c);
    const int awaits_sched = real != SCHED_OFF && real != SCHED_INSIDE;

    return can_request(in) && c->auth == AUTH_FIRM && in->stop_btn == 0 && !ended
        && c->fault == FAULT_NONE && event == FAULT_SAME && (active || awaits_sched);
}

/* R48, R49의 "먼저 푸는 것". 두 커넥터의 유효한 정지를 정한 뒤, 예약을 정하기 전에 매 주기 한 번 부른다. */
static void update_prio(const conn_in_t in[CONNS], const sched_t real[CONNS], const int ended[CONNS],
                        const fault_event_t event[CONNS])
{
    int taker = CONNS;
    int i;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        const int pressed = in[i].prio_btn == 1 && !c->prev_prio_btn;

        c->prev_prio_btn = in[i].prio_btn == 1;
        if (!can_request(&in[i]) || in[i].stop_btn != 0 || ended[i] || c->user == 0) {
            c->prio = 0;
        }
        if (taker == CONNS && pressed && can_prioritize(c, &in[i], real[i], ended[i], event[i])) {
            taker = i;               /* 함께 누르면 A다 */
        }
    }
    if (taker != CONNS) {
        conns[taker].prio = 1;
        conns[CONNS - 1 - taker].prio = 0;
    }
}

/* R28. 기다리는 차의 정지를 새로 누르면 다음 예약 시간을 건너뛴다.
 * 예약 시간 안에서부터 누르던 것은 그 밤의 정지다. had_prio는 이번 주기가 되기 전에 우선이 걸려 있었는지:
 * 우선을 푼 정지로는 건너뛰지 않는다 (R50). */
static void update_skip(conn_t *c, const conn_in_t *in, sched_t sched, int had_prio)
{
    c->sched_ahead = sched == SCHED_OUTSIDE || (sched == SCHED_UNKNOWN && !c->sched_was_inside);
    if (sched == SCHED_OFF) {
        c->sched_skip = 0;
    } else if (c->sched_ahead && c->user != 0 && in->stop_btn != 0 && !c->prev_stop
               && !had_prio) {
        c->sched_skip = 1;
    }
}

/* R25. 예약 몫을 갱신한다. pressed는 버튼이나 고장이 풀려 시작 요청이 생겼는지, fresh는 카드가 새로 인증됐는지,
 * ended는 주인 카드로 끝냈는지. 모두 이번 주기의 일이다. real은 우선을 넣지 않고 정한 예약이다. */
static void update_due(conn_t *c, const conn_in_t *in, sched_t sched, sched_t real, int pressed, int fresh, int ended)
{
    const int active = c->state == ST_CHARGING || is_waiting(c) || c->carry != CARRY_NONE;
    const int was_inside = c->sched_was_inside;

    if (real != SCHED_UNKNOWN) {
        c->sched_was_inside = real == SCHED_INSIDE;   /* 우선인 동안에도 갱신한다 (R50) */
    }
    if (sched != SCHED_INSIDE && sched != SCHED_UNKNOWN) {
        c->sched_due = 0;
        return;
    }
    if (sched == SCHED_INSIDE && !was_inside) {
        /* 예약 시간이 시작됨. 건너뛰기는 이 한 번에만 쓴다 */
        if (!active && !c->sched_skip && !(c->restored && !c->clock_seen)) {   /* 되살린 뒤 처음은 R56이 정한다 */
            c->sched_due = 1;
        }
        c->sched_skip = 0;
    } else if (sched == SCHED_UNKNOWN && was_inside && active) {
        c->sched_due = 1;        /* 시각을 몰라 끊기는 충전을 나중에 되살림 */
    }
    if (no_car(in)) {
        c->sched_due = 1;        /* 예약 시간 중에 꽂는 차 */
        return;
    }
    if (fresh) {
        c->sched_due = 1;        /* 예약 시간 중에는 카드만 대도 시작한다 */
    }
    if (in->car == CAR_FULL || in->stop_btn != 0 || ended || pressed) {
        c->sched_due = 0;
    }
}

/* R56. 재개 대상으로 한다. 집 쉼으로 보되 쉰 횟수에는 세지 않는다 (R14). */
static void set_resume(conn_t *c)
{
    c->resume = 1;
    c->undecided = 0;
    c->undo = 0;
    c->auth = AUTH_FIRM;
    c->rearmed = 0;
    c->rest_solar = 0;
    c->rest_long = 0;
    c->state = ST_RESTING;
    c->carry = c->fault != FAULT_NONE ? CARRY_REST : CARRY_NONE;
}

/* R5, R25, R28, R29, R37, R40. 이번 주기에 시작 요청이 생기면 1. 상태를 바꾸기 전에 매 주기 부른다.
 * pressed는 시작 버튼의 동작이 있었는지, had_prio는 직전 주기에 우선이 걸려 있었는지.
 * 고장 중에는 시작 요청이 생기지 않는다. */
static int update_request(conn_t *c, const conn_in_t *in, sched_t sched, sched_t real, int pressed, int fresh,
                          int ended, int had_prio, fault_event_t event)
{
    const int in_time = sched == SCHED_OFF || sched == SCHED_INSIDE;
    const int allowed = c->user != 0 && can_request(in) && in->stop_btn == 0 && !ended;
    const int resumed = event == FAULT_CLEARED && c->carry == CARRY_START && allowed && in_time;
    const int button = pressed && c->user != 0 && (c->auth != AUTH_SCHED || c->rearmed);
    const int button_request = button && in_time;
    /* 예약 시각을 기다리던 차에 우선이 걸림 (R50) */
    const int prioritized = c->prio && !had_prio && c->state == ST_PLUGGED;
    int request = button_request || resumed || prioritized;

    update_skip(c, in, sched, had_prio);
    update_due(c, in, sched, real, request, fresh, ended);
    if (c->need_reset || event == FAULT_RESET) {
        c->sched_due = 0;            /* 리셋한 뒤 그 예약 시간에는 저절로 시작하지 않는다 */
    }

    if (allowed && sched == SCHED_INSIDE && c->sched_due && c->fault == FAULT_NONE) {
        c->sched_due = 0;
        if (c->resume || (c->resumable && boot_ticks < BOOT_WAIT_TICKS)) {
            set_resume(c);       /* 바로 시작하지 않고 5분을 채운다 (R56의 3) */
        } else {
            request = 1;
        }
    }
    if (request || button) {
        c->auth = AUTH_FIRM;     /* 예약 시간 밖에서는 버튼이 카드만 확정한다 (R31) */
        c->rearmed = 0;
    }
    return request;
}

/* R29 (신고 4-2). 기다리던 차의 예약을 껐는지. 고장 중에도 본다. 우선 때문에 예약 없음이 된 것은 아니다 (R50). */
static int schedule_dropped(const conn_t *c, const conn_in_t *in, sched_t real, int ended, fault_event_t event)
{
    return real == SCHED_OFF && !c->resume && c->sched_expecting && c->user != 0 && can_request(in)
        && in->stop_btn == 0 && !ended && !c->need_reset && event != FAULT_RESET;
}

/* 5절 1단계의 표. 위에서부터 처음 맞는 줄로 정한다. 후보가 아니면 상태까지 정한다.
 * request는 이번 주기에 시작 요청이 생겼는지, house_trip은 R21로 끊어야 하는지. */
static cand_t classify(conn_t *c, const conn_in_t *in, sched_t sched, int request, int house_trip)
{
    const int ready = in->car == CAR_DEMAND && in->cable_da >= OFFER_MIN_DA;

    if (no_car(in)) {
        c->state = ST_NONE;
        return CAND_NO;
    }
    if (in->car == CAR_FULL) {
        c->state = ST_DONE;
        return CAND_NO;
    }
    if (in->stop_btn != 0) {
        c->state = ST_PLUGGED;
        return CAND_NO;
    }
    if (sched != SCHED_OFF && sched != SCHED_INSIDE) {
        c->state = ST_PLUGGED;       /* 예약 시간 밖에는 절대 충전하지 않는다 (R24) */
        return CAND_NO;
    }
    if (c->state == ST_CHARGING) {
        if (overcurrent_trip(c, in->meas_da) || house_trip || !ready) {
            c->state = ST_PLUGGED;
            return CAND_NO;
        }
        return CAND_CONTINUE;
    }
    if (c->state == ST_RESTING) {
        if (request) {
            c->state = ST_PLUGGED;   /* 쉬는 중에 시작을 누르면 요청을 취소한다 (R19).
                                      * 쉬는 중에는 예약 시작이 생기지 않는다 (R25) */
            return CAND_NO;
        }
        return ready ? CAND_RESTED : CAND_NO;
    }
    if (request) {
        c->wait_ticks = 0;
        c->request_ticks = 0;
    } else if (c->state == ST_WAITING) {
        age_tick(&c->request_ticks, REFILL_DONE_TICKS);
        if (in->sched_on != 0 || (c->held && ready) || c->testing) {
            /* 시험하는 동안에는 60초를 세지 않는다 (R67).
             * 예약 시간 안이거나 예약을 켠 채 우선이 걸렸으면 60초 제한이 없다 (R26, R50).
             * 10분을 기다리는 차는 준비되지 않은 동안에만 잰다 (R22) */
            c->wait_ticks = 0;
        } else {
            age_tick(&c->wait_ticks, REQUEST_TICKS);
        }
        if (c->wait_ticks > REQUEST_TICKS && !(c->joining && ready)) {
            c->state = ST_PLUGGED;
            return CAND_NO;
        }
    } else {
        c->state = ST_PLUGGED;
        return CAND_NO;
    }
    c->state = ST_WAITING;
    return ready ? CAND_NEW : CAND_NO;
}

/* R40. 고장 중에 이어 갈 요청을 정한다. began이면 고장이 아니었을 때의 1단계 결과로 새로 정한다. */
static void update_carry(conn_t *c, const conn_in_t *in, sched_t sched, int began, int house_trip)
{
    if (began) {
        conn_t trial = *c;       /* classify가 바꾸는 값은 버린다 */
        const cand_t cand = classify(&trial, in, sched, 0, house_trip);

        if (trial.state == ST_RESTING) {
            c->carry = CARRY_REST;
        } else if (cand != CAND_NO || trial.state == ST_WAITING) {
            c->carry = CARRY_START;
        } else {
            c->carry = CARRY_NONE;
        }
    }
    if (c->need_reset || c->user == 0 || !can_request(in) || in->stop_btn != 0
        || (sched != SCHED_OFF && sched != SCHED_INSIDE)) {
        c->carry = CARRY_NONE;
    }
}

/* R18. 합류를 시작하거나 이어 간다. 1.0초가 되면 충전 중으로 바꾼다. */
static void join(conn_t *c, int was_joining)
{
    c->join_ticks = was_joining ? c->join_ticks + 1 : 0;
    if (c->join_ticks >= JOIN_TICKS) {
        c->state = ST_CHARGING;
    } else {
        c->joining = 1;      /* 상태는 기다림이나 쉼 그대로 둔다 */
    }
}

/* 신고 3-3. 다 찼던 차가 충전 중인 다른 차에 끼어들려고 10분을 기다리는지 갱신한다. */
static void update_hold(conn_t *c, cand_t cand, int other_continues)
{
    if (!is_waiting(c)) {
        c->held = 0;
    } else if (c->held) {
        age_tick(&c->held_ticks, REFILL_DONE_TICKS);
    } else if (c->refilled && cand == CAND_NEW && other_continues) {
        c->held = 1;
        c->held_ticks = c->request_ticks;
        c->wait_ticks = 0;
    }
}

static int is_holding(const conn_t *c)
{
    return c->held && c->held_ticks < REFILL_TICKS;
}

/* R45. 계속 충전하려는 커넥터가 갈 수 있는지 정하고, 태양광이 모자라 보태는 커넥터에 topping을 적는다. */
static void go_continuing(const cand_t cand[CONNS], const spare_t *spare, const solar_t *solar, int go[CONNS])
{
    const int house_ok = spare->known && spare->da >= OFFER_MIN_DA;
    int needy[CONNS];        /* 태양광을 나눠 받으며 계속하려는 커넥터 */
    int i;

    for (i = 0; i < CONNS; i++) {
        go[i] = house_ok && cand[i] == CAND_CONTINUE;
        needy[i] = go[i] && solar->on[i];
        conns[i].topping = 0;
    }
    if (solar->da >= OFFER_MIN_DA) {
        int spent_a;

        if (!needy[A] || !needy[B] || solar->enough_two) {
            return;
        }
        /* 한 대에는 충분하다. 10분을 다 쓴 쪽이 있으면 한 대만 남아 모자라지 않게 된다 */
        spent_a = conns[A].topup_ticks >= TOPUP_TICKS;
        if (conns[B].topup_ticks >= TOPUP_TICKS) {
            go[B] = 0;
            return;
        }
        if (spent_a) {
            go[A] = 0;
            return;
        }
    }
    for (i = 0; i < CONNS; i++) {
        if (needy[i]) {
            go[i] = conns[i].topup_ticks < TOPUP_TICKS;
            conns[i].topping = go[i];
        }
    }
}

/* R12의 (마). 정전 뒤의 5분과 1분 간격이 지났는지. 다른 쪽이 충전 중이면 합류할 1초만큼 이르다 (R58). */
static int turn_came(int i, int other_charging)
{
    const int32_t early = other_charging ? JOIN_TICKS : 0;

    return boot_ticks >= BOOT_WAIT_TICKS - early && resumed_ticks[CONNS - 1 - i] >= BOOT_GAP_TICKS - early;
}

/* 전기가 들어온 때부터 설정된 끝 시각까지의 분, 1~1440 (R58) */
static int32_t minutes_to_end(const conn_in_t *in)
{
    const int32_t left = is_minute(in->sched_end_min) && boot_clock >= 0
        ? (in->sched_end_min - boot_clock + DAY_MIN) % DAY_MIN : 0;

    return left == 0 ? DAY_MIN : left;
}

/* R58의 차례. 두 재개 대상 중 먼저 붙을 쪽 */
static int first_to_resume(const conn_in_t in[CONNS])
{
    const int on_a = in[A].sched_on != 0;
    const int on_b = in[B].sched_on != 0;

    if (prio_conn() != CONNS) {
        return prio_conn();
    }
    if (on_a && on_b) {
        return minutes_to_end(&in[B]) < minutes_to_end(&in[A]) ? B : A;
    }
    return on_b ? B : A;
}

/* 5절 2단계의 "갈 수 있음". 새로 시작하거나 쉬던 후보에만 쓴다. second는 다른 태양광 차와 태양광을 나눠야 하는지. */
static int can_begin(conn_t *c, cand_t cand, const spare_t *spare, const solar_t *solar, int solar_on, int second)
{
    int house_ok;
    int solar_ok = 1;

    if (cand == CAND_NEW) {
        house_ok = spare->can_start;
        if (solar_on) {
            solar_ok = solar->da >= OFFER_MIN_DA && (!second || solar->enough_two);
        }
    } else {
        /* spare_count는 시험 몫을 빼지 않고 재므로 여유도 함께 본다 */
        house_ok = spare->can_start && (c->rest_solar
            || (c->spare_count > RESUME_TICKS && (!c->rest_long || c->rest_age >= LONG_REST_TICKS)));
        if (solar_on) {
            solar_ok = solar_ticks > SOLAR_RESUME_TICKS && (!second || solar_two_ticks > SOLAR_RESUME_TICKS);
        }
        if (house_ok && !solar_ok) {
            c->rest_solar = 1;       /* 이제 태양광만 기다린다 (R12) */
        }
    }
    return house_ok && solar_ok;
}

/* R22. 다 찼던 차 i가 10분이 될 때까지 옆 차를 밀어내지 않고 기다리는지 (R46, R52) */
static int waits_refill(int i, const int go[CONNS], const int continues[CONNS])
{
    const conn_t *c = &conns[i];
    const int other = CONNS - 1 - i;

    return c->held && c->held_ticks < REFILL_DONE_TICKS && go[other]
        && (continues[other] || (is_holding(c) && !is_holding(&conns[other])));
}

/* R46. 집 여유가 12A보다 적어 태양광 차 s가 옆 차를 밀어내는지. 우선이 걸려 있으면 R52를 따른다. */
static int solar_pushes(int s, const int go[CONNS], const int continues[CONNS], const spare_t *spare,
                        const solar_t *solar)
{
    const int other = CONNS - 1 - s;

    if (prio_conn() != CONNS || !solar->on[s] || solar->on[other] || !go[s] || spare->da >= TURN_SPARE_DA || solar->da < OFFER_MIN_DA) {
        return 0;
    }
    return !waits_refill(s, go, continues);
}

/* R42. 낮추기 전의 전류로 정한 상한 */
static int32_t half_cap(int32_t da)
{
    return da / 2 > OFFER_MIN_DA ? da / 2 : OFFER_MIN_DA;
}

/* R42, R51. 이번 주기에 지킬 상한. 계속 충전하는 커넥터가 뜨거울 때만 있다. 없으면 OFFER_MAX_DA. */
static int32_t heat_cap(const conn_t *c, int continues)
{
    if (!continues || !c->hot) {
        return OFFER_MAX_DA;
    }
    return c->became_hot ? half_cap(c->offer_da) : c->cap_da;
}

/* R51의 2. 우선 차의 천장이 top_da일 때 옆 차의 몫 */
static int32_t neighbor_share(int32_t top_da, int32_t spare_da)
{
    const int32_t third_da = spare_da / 3;
    const int32_t left_da = spare_da - top_da;

    return third_da > left_da ? third_da : left_da;
}

/* R58. 정전 뒤 이어서 하기를 기다리는 동안인지. 버튼과 카드를 처리하기 전에 정한다. */
static int awaits_resume(int i, const conn_in_t in[CONNS], const spare_t *spare)
{
    const int other = CONNS - 1 - i;
    const conn_t *c = &conns[i];
    const conn_t *o = &conns[other];

    if (!c->resume && !(c->undecided && c->candidate)) {
        return 0;
    }
    if (!turn_came(i, o->state == ST_CHARGING)) {
        return 1;
    }
    /* 이번 주기에 먼저인 쪽이 붙으면 이쪽은 1분을 더 기다린다 */
    return c->resume && o->resume && first_to_resume(in) == other && turn_came(other, 0)
        && o->state == ST_RESTING && o->fault == FAULT_NONE && !o->testing && !o->test_ended
        && in[other].car == CAR_DEMAND && in[other].cable_da >= OFFER_MIN_DA
        && spare->can_start && o->spare_count >= RESUME_TICKS
        && (in[other].solar_on == 0 || solar_ticks >= SOLAR_RESUME_TICKS);
}

/* R64의 3, R63의 6. 이번 주기의 충전기 몫으로 시험을 count개 할 수 있는지 */
static int share_allows(const spare_t *share, int count)
{
    return share->known && share->da >= count * TEST_DA;
}

static void end_test(conn_t *c)
{
    c->testing = 0;
    c->test_ended = 1;
}

/* R64. 고장을 정한 뒤, 정지 버튼을 다른 규칙에 쓰기 전에 매 주기 한 번 부른다. 시험을 끝낸 정지는 in에서 지운다.
 * 끝낼지는 5절 1단계의 결과와 관계없으므로 먼저 정해도 된다. */
static void end_tests(conn_in_t in[CONNS], const spare_t *share, int service, int raw_stop[CONNS])
{
    int i;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        raw_stop[i] = in[i].stop_btn != 0;
        c->test_ended = 0;
        c->stop_spent = raw_stop[i] && (c->stop_spent || c->testing);
        if (c->stop_spent) {
            in[i].stop_btn = 0;
        }
        if (c->testing && (++c->test_ticks >= TEST_TICKS || raw_stop[i] || c->fault != FAULT_NONE || !service)) {
            end_test(c);
        }
    }
    if (conns[A].testing && conns[B].testing && !share_allows(share, 2)) {
        /* 늦게 시작한 쪽, 함께 시작했으면 B */
        end_test(&conns[conns[A].test_ticks < conns[B].test_ticks ? A : B]);
    }
    for (i = 0; i < CONNS; i++) {
        if (conns[i].testing && !share_allows(share, 1)) {
            end_test(&conns[i]);
        }
    }
}

/* R63의 2. 커넥터가 쉬고 있어 시험해도 되는지. 5절 1단계 뒤에 부른다. was_charging은 직전 상태가 충전 중이었는지. */
static int is_idle(const conn_t *c, const conn_in_t *in, cand_t cand, int was_charging)
{
    if (was_charging || cand != CAND_NO || is_waiting(c)) {
        return 0;
    }
    if (!can_request(in)) {
        return 1;
    }
    if (c->sched_ahead && (c->auth == AUTH_FIRM || c->auth == AUTH_SCHED)) {
        return 0;                /* 예약 시각을 기다리는 차 */
    }
    if (c->sched_due && c->auth == AUTH_FIRM) {
        return 0;                /* 시각을 알게 되면 저절로 시작할 차 (R25의 3) */
    }
    return !(c->undecided && c->candidate);
}

/* R63. 매 주기 한 번 부른다. 옆 차가 충전 중이어도 기다리지 않는다. */
static void start_tests(const conn_in_t in[CONNS], const cand_t cand[CONNS], const int was_charging[CONNS],
                        const int raw_stop[CONNS], const spare_t *share, int service)
{
    int i;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        const int pressed = in[i].test_btn == 1 && !c->prev_test_btn;

        c->prev_test_btn = in[i].test_btn == 1;
        if (pressed && service && !c->testing && !raw_stop[i] && c->fault == FAULT_NONE
            && is_idle(c, &in[i], cand[i], was_charging[i])
            && share_allows(share, 1 + conns[CONNS - 1 - i].testing)) {
            c->testing = 1;
            c->test_ticks = 0;
        }
    }
}

/* 이번 주기에 시험하고 있거나 막 끝나, 충전 릴레이를 붙이지 않을 커넥터인지 (R67) */
static int is_test_cycle(const conn_t *c)
{
    return c->testing || c->test_ended;
}

/* 이번 주기에 두 커넥터가 함께 시작하는지 (R20) */
static int start_together(const cand_t cand[CONNS], const int requested[CONNS], const int go[CONNS])
{
    return go[A] && go[B] && cand[A] == CAND_NEW && cand[B] == CAND_NEW && requested[A] && requested[B];
}

/* R52. 여유가 적은 주기에 우선 차 p가 옆 차를 밀어내지 않고 자기 차례를 기다리는지 */
static int prio_waits(int p, int together, const int go[CONNS], const int continues[CONNS])
{
    if (together) {
        return p == B;
    }
    if (p == B && b_turn && b_turn_start && b_turn_left > -JOIN_TICKS) {
        return 1;                /* 30.0초가 될 때까지 */
    }
    return waits_refill(p, go, continues);
}

/* A를 지금 붙이고 B에게는 left주기 뒤에 합류를 시작할 순서를 준다. */
static void start_a_then_b(int32_t left)
{
    b_turn_start = left == START_TURN_TICKS;
    conns[A].state = ST_CHARGING;
    conns[B].held = 0;
    b_turn = 1;
    b_turn_left = left;
}

/* R65. 후보가 이번 주기에 쉬는 까닭이 옆 커넥터의 시험 몫뿐인지. 시험이 없었으면 집 여유로는 쉬지 않았을 때다. */
static int only_test_blocks(cand_t cand, const spare_t *share, const spare_t *spare)
{
    const int share_ok = cand == CAND_CONTINUE ? share->known && share->da >= OFFER_MIN_DA : share->can_start;

    return share_ok && spare->da < OFFER_MIN_DA;
}

/* 5절 2단계. 후보들의 상태와 합류 여부를 함께 정한다. requested는 이번 주기에 시작 요청이 생겼는지.
 * 시험하는 커넥터는 cand를 CAND_NO로 하여 부른다 (R67). */
static void settle(const conn_in_t in[CONNS], const cand_t cand[CONNS], const int requested[CONNS],
                   const spare_t *share, const spare_t *spare, const solar_t *solar)
{
    const int p = prio_conn();
    int go[CONNS];
    int continues[CONNS];
    int was_joining[CONNS];
    int pushed[CONNS] = { 0, 0 };    /* 태양광 차나 우선 차에 밀렸는지 (R46, R52) */
    int scarce = 0;                  /* 우선 차가 갈 수 있으나 옆 차의 몫이 6A보다 적은지 (R52) */
    int together;
    int i;

    go_continuing(cand, spare, solar, go);
    for (i = 0; i < CONNS; i++) {
        continues[i] = go[i];
        was_joining[i] = conns[i].joining;
        conns[i].joining = 0;
    }

    /* A의 충전이 이어지지 않거나 B가 기다리기를 그만두면 순서도 없어진다 (R17) */
    if (!continues[A] || !is_waiting(&conns[B])) {
        b_turn = 0;
    }
    if (b_turn && b_turn_left > -JOIN_TICKS) {
        b_turn_left--;
    }
    update_hold(&conns[A], cand[A], continues[B]);
    if (!b_turn) {
        update_hold(&conns[B], cand[B], continues[A]);
    }

    for (i = 0; i < CONNS; i++) {
        if (cand[i] == CAND_NEW || cand[i] == CAND_RESTED) {
            /* 함께 시작하는 두 태양광 차는 A가 먼저다. A가 10분을 기다려 붙지 못하면 B 혼자다 (R45) */
            const int a_first = i == B && go[A] && !(conns[A].resume && conns[B].resume) && !(is_holding(&conns[A]) && !is_holding(&conns[B]));
            const int second = solar->on[CONNS - 1 - i] && (continues[CONNS - 1 - i] || a_first);

            go[i] = (!conns[i].resume || turn_came(i, continues[CONNS - 1 - i]))
                && can_begin(&conns[i], cand[i], spare, solar, solar->on[i], second);
        }
    }
    if (conns[A].resume && conns[B].resume && go[A] && go[B]) {
        go[CONNS - 1 - first_to_resume(in)] = 0;     /* 1분 뒤에 붙는다 (R58) */
    }
    together = start_together(cand, requested, go);
    if (p != CONNS && go[p]) {
        const int32_t top_da = min_da(in[p].cable_da, heat_cap(&conns[p], continues[p]));

        scarce = neighbor_share(top_da, spare->da) < OFFER_MIN_DA;
    }
    for (i = 0; i < CONNS; i++) {
        const int other = CONNS - 1 - i;

        if (is_test_cycle(&conns[other])) {
            continue;            /* 시험하는 커넥터는 옆 차로 치지 않는다 (R65) */
        }
        if (i == p ? scarce && !prio_waits(p, together, go, continues)
            : solar_pushes(i, go, continues, spare, solar)) {
            if (conns[i].resume && !turn_came(i, 0)) {
                go[i] = 0;       /* 밀어낼 차는 합류할 1초를 앞당기지 않는다 (R58) */
                continue;
            }
            pushed[other] = 1;
            go[other] = 0;
            continues[other] = 0;
            conns[other].topping = 0;
            conns[other].spare_count = 0;    /* 밀리지 않게 된 뒤 10초를 잰다 */
        }
    }
    if (!continues[A]) {
        b_turn = 0;              /* A가 밀려났다 */
    }
    for (i = 0; i < CONNS; i++) {
        if (cand[i] != CAND_NO && !go[i] && conns[i].state != ST_RESTING) {
            if (!pushed[i] && only_test_blocks(cand[i], share, spare)) {
                begin_test_rest(&conns[i]);
            } else {
                begin_rest(&conns[i], spare->can_start && !pushed[i]);
            }
        }
    }

    if (go[A] && go[B]) {
        if (together) {
            start_a_then_b(START_TURN_TICKS);
            return;
        }
        if (cand[A] == CAND_RESTED && cand[B] == CAND_RESTED && spare->da >= TURN_SPARE_DA
            && !is_holding(&conns[A]) && !is_holding(&conns[B])) {
            start_a_then_b(TURN_TICKS);
            return;
        }
    }
    for (i = 0; i < CONNS; i++) {
        const int other = CONNS - 1 - i;

        if (!go[i] || cand[i] == CAND_CONTINUE) {
            continue;
        }
        if (is_holding(&conns[i]) && go[other] && !is_holding(&conns[other])) {
            continue;            /* 다른 쪽이 충전하는 동안에는 10분을 채운다 */
        }
        if (!continues[other]) {
            conns[i].state = ST_CHARGING;
        } else if (i == p && scarce) {
            continue;            /* 자기 차례를 기다리는 우선 차. 그때까지 합류하지 않는다 (R52) */
        } else if (!(i == B && b_turn && b_turn_left > 0)) {
            join(&conns[i], was_joining[i]);
        }
    }
}

/* R54, R55. 첫 주기에 한 번, 정전 직전의 기록으로 커넥터 하나를 되살린다. */
static void restore_conn(conn_t *c, int32_t user, int32_t lamp, int32_t fault, int need_reset, int prio,
                         int sched_on)
{
    int keep = 1;                /* 인증을 되살리는지 */

    if (need_reset) {
        c->need_reset = 1;
        c->fault = fault != FAULT_NONE ? fault : FAULT_LEAK;
        c->fault_count = FAULT_LIMIT;
    } else if (fault != FAULT_NONE) {
        c->fault = fault;
        c->fault_count = lamp != ST_NONE;
    }
    if (c->fault != FAULT_NONE) {
        c->state = ST_FAULT;
    }
    if (user == 0) {
        return;
    }
    if (need_reset) {
        c->auth = AUTH_FIRM;
    } else if (lamp == ST_CHARGING || lamp == ST_WAITING || (lamp == ST_PLUGGED && fault != FAULT_NONE)) {
        c->auth = AUTH_FIRM;
        c->undecided = 1;
        c->candidate = 1;
        c->prio = prio;
        if (fault != FAULT_NONE) {
            c->guarded = 1;
            c->carry = CARRY_REST;
        } else {
            c->locked = 1;
            c->state = ST_RESTING;
        }
    } else if (lamp == ST_DONE) {
        c->auth = AUTH_FIRM;
        c->undecided = 1;
        c->locked = fault == FAULT_NONE;
    } else if (lamp == ST_PLUGGED && sched_on) {
        c->auth = AUTH_SCHED;    /* R56의 3이면 확정한다 */
        c->undecided = 1;
    } else {
        keep = 0;
    }
    if (keep) {
        c->user = user;
        c->charged = 1;          /* R47 */
        c->restored = 1;
        c->resumable = !need_reset;
    }
}

static int32_t in_range(int32_t v, int32_t min, int32_t max)
{
    return v >= min && v <= max ? v : 0;
}

static void restore(const ctrl_in_t *in)
{
    const int32_t user_a = in_range(in->saved_user_a, 1, CARD_MAX);
    const int32_t user_b = in_range(in->saved_user_b, 1, CARD_MAX);

    if (in->saved_ok != 1) {
        return;
    }
    outage_min = in->outage_min < 0 ? 0 : min_da(in->outage_min, OUTAGE_MAX_MIN);
    restore_conn(&conns[A], user_a, in_range(in->saved_lamp_a, 0, ST_WAITING),
                 in_range(in->saved_fault_a, FAULT_LEAK, FAULT_HEAT), in->saved_need_reset_a != 0,
                 in->saved_prio_a == 1, in->sched_on_a != 0);
    restore_conn(&conns[B], user_b == user_a ? 0 : user_b, in_range(in->saved_lamp_b, 0, ST_WAITING),
                 in_range(in->saved_fault_b, FAULT_LEAK, FAULT_HEAT), in->saved_need_reset_b != 0,
                 in->saved_prio_b == 1 && in->saved_prio_a != 1, in->sched_on_b != 0);
}

/* 전기가 들어온 뒤 지난 시간. 매 주기 처음에 한 번 부른다. */
static void advance_boot(int32_t now)
{
    int i;

    if (boot_ticks < 0) {
        boot_ticks = 0;
    } else {
        boot_ticks = min_da(boot_ticks + 1, BOOT_WAIT_TICKS);
        if (++boot_sub == TICKS_PER_MIN) {
            boot_sub = 0;
            add_minutes(&boot_min, 1);
            boot_min_mod = (boot_min_mod + 1) % DAY_MIN;
        }
    }
    if (boot_clock < 0 && is_minute(now)) {
        boot_clock = (now - boot_min_mod + DAY_MIN) % DAY_MIN;
    }
    for (i = 0; i < CONNS; i++) {
        resumed_ticks[i] = min_da(resumed_ticks[i] + 1, BOOT_GAP_TICKS);
    }
}

/* R61. 정지를 누른 채 전원을 켜서 10초가 됐으면 되살린 인증과 잠금을 푼다. */
static void unlock_by_stop(int i, int stop_btn)
{
    conn_t *c = &conns[i];

    if (stop_held[i] < 0) {
        return;
    }
    if (!stop_btn) {
        stop_held[i] = -1;
    } else if (++stop_held[i] > UNLOCK_TICKS) {
        stop_held[i] = -1;
        if (c->restored) {
            clear_auth(c);
            c->locked = 0;
            c->guarded = 0;
            c->prio = 0;
            c->carry = CARRY_NONE;
            c->state = ST_PLUGGED;
        }
    }
}

/* R56의 남은 예약. 정전 때 예약 시간 밖이었으면 0. 시각을 알 때만 부른다. */
static int32_t outage_left(const conn_in_t *in, int32_t now)
{
    const int32_t then = (now - boot_min_mod - outage_min % DAY_MIN + 2 * DAY_MIN) % DAY_MIN;

    return read_sched(in, then) == SCHED_INSIDE ? (in->sched_end_min - then + DAY_MIN) % DAY_MIN : 0;
}

/* 이번 주기의 예약을 연장 시간까지 넣어 정한다 (R23, R57). */
static sched_t extended_sched(const conn_t *c, const conn_in_t *in, int32_t now)
{
    const sched_t sched = read_sched(in, now);

    if (sched != SCHED_OFF && is_minute(now) && !c->undo && c->ext_gone_min < c->ext_left_min) {
        return SCHED_INSIDE;
    }
    return sched;
}

/* R58. 주인이 카드를 대고 시작을 눌렀으면 카드를 대기 전으로 되돌린다. 되돌렸으면 1. */
static int undo_suspend(int i, const conn_in_t *in, int32_t now)
{
    conn_t *c = &conns[i];
    const int prio = c->undo_prio && !conns[CONNS - 1 - i].prio;
    const sched_t sched = read_sched(in, now);
    int in_time = sched == SCHED_OFF || sched == SCHED_INSIDE || prio;

    if (!c->undo || c->fault != FAULT_NONE || !can_request(in) || in->stop_btn != 0
        || in->start_btn != 1 || (c->prev_start && !c->prev_stop)) {
        return 0;
    }
    if (is_minute(now)) {
        in_time = in_time || c->ext_gone_min < c->ext_left_min
            || (c->undo_undecided && boot_min < outage_left(in, now));
    } else {
        in_time = in_time || (c->undo_undecided && sched == SCHED_UNKNOWN);
    }
    if (!in_time) {
        return 0;                /* 예약 시간 밖이면 카드만 확정된다 (R24) */
    }
    set_resume(c);
    if (c->undo_undecided) {
        c->resume = 0;
        c->undecided = 1;
        c->candidate = 1;
        c->state = ST_PLUGGED;
    }
    c->locked = c->undo_locked;
    c->guarded = c->undo_guarded;
    c->prio = prio;
    return 1;
}

/* R56. 재개할지와 연장 시간을 정한다. 우선을 정한 뒤 매 주기 한 번 부른다. */
static void decide_resume(conn_t *c, const conn_in_t *in, int ended, int32_t now)
{
    const sched_t sched = read_sched(in, now);
    const int unknown = sched == SCHED_UNKNOWN;
    const int refused = !can_request(in) || in->stop_btn != 0 || ended;
    int32_t left;

    if (c->ext_undecided) {
        if (!unknown) {
            c->ext_left_min = is_minute(now) ? outage_left(in, now) : 0;
            c->ext_gone_min = boot_min;
            c->ext_undecided = 0;
        } else if (!c->prio) {
            c->ext_undecided = 0;    /* 우선을 빼앗겼다. 시각을 알 때까지 다시 미룬다 */
            c->resume = 0;
            c->undecided = 1;
            c->candidate = 1;
        }
    }
    if (!c->undecided) {
        return;
    }
    if ((c->candidate && (refused || c->need_reset)) || ended) {
        c->undecided = 0;
        return;
    }
    if (unknown && !c->prio) {
        return;
    }
    c->undecided = 0;
    if (sched == SCHED_OFF || c->prio) {
        if (c->candidate) {
            set_resume(c);
            c->ext_undecided = unknown;
            if (is_minute(now)) {
                c->ext_left_min = outage_left(in, now);   /* 예약이 꺼져 있으면 0 */
                c->ext_gone_min = boot_min;
            }
        }
        return;
    }
    left = is_minute(now) ? outage_left(in, now) : 0;
    if (left > 0 && c->candidate) {
        set_resume(c);
        c->ext_left_min = left;
        c->ext_gone_min = boot_min;
        return;
    }
    if (left > outage_min + boot_min) {
        return;                  /* 그 예약 시간의 충전은 정전 전에 끝났다 */
    }
    if (left == 0) {
        c->auth = AUTH_FIRM;
        c->rearmed = 0;
    }
    if (sched == SCHED_INSIDE && !refused && !c->need_reset && !c->sched_skip) {
        set_resume(c);
    }
}

/* 한 주기가 끝날 때 재개, 연장 시간, 되돌리기 표시를 지울지 본다. */
static void settle_outage(int i, const conn_in_t *in, sched_t real)
{
    conn_t *c = &conns[i];
    const int active = c->state == ST_CHARGING || is_waiting(c) || c->carry != CARRY_NONE;
    /* 시각을 몰라 끊겼다. 시각이 돌아오면 예약 몫으로 이어 간다 (R25의 3, R57) */
    const int clock_cut = real == SCHED_UNKNOWN && c->sched_due;

    if (c->resume && c->state == ST_CHARGING) {
        c->resume = 0;
        resumed_ticks[i] = 0;
    } else if (!active && !clock_cut) {
        c->resume = 0;
    }
    if (c->undo && ((c->auth != AUTH_TEMP && !c->rearmed) || !can_request(in) || in->stop_btn != 0
                    || c->need_reset)) {
        c->undo = 0;
    }
    if (!c->undo) {
        c->undo_locked = 0;
        c->undo_guarded = 0;
    }
    if (real == SCHED_OFF || (!active && !clock_cut && !c->undo)) {
        drop_extension(c);
    }
    if (real != SCHED_UNKNOWN) {
        c->clock_seen = 1;
    }
}

/* 나눠 쓰는 커넥터인지 (3절) */
static int is_sharing(const conn_t *c)
{
    return c->state == ST_CHARGING || c->joining;
}

/* 3절의 공통 전류. 뜨거워서 낮춘 커넥터 말고는 모두 이 값을 받는다 (R1, R16) */
static int32_t shared_offer(const conn_in_t in[CONNS], const cand_t cand[CONNS], int32_t spare_da,
                            const solar_t *solar)
{
    int32_t target = OFFER_MAX_DA;
    int32_t ceiling = OFFER_MAX_DA;
    int32_t n = 0;
    int32_t m = 0;           /* 그중 태양광 적용인 것 (R44) */
    int topping = 0;
    int i;

    for (i = 0; i < CONNS; i++) {
        const conn_t *c = &conns[i];

        if (!is_sharing(c)) {
            continue;
        }
        n++;
        m += solar->on[i];
        topping = topping || c->topping;
        target = min_da(target, in[i].cable_da);
        if (c->state == ST_CHARGING && cand[i] == CAND_CONTINUE) {
            /* 줄일 때는 바로, 올릴 때는 천천히. 계속 충전하는 쪽이 있을 때만 적용한다 */
            ceiling = min_da(ceiling, (was_split ? c->offer_da : common_da) + RAMP_DA);
        }
    }
    if (n == 0) {
        return 0;
    }
    if (m > 0) {
        target = min_da(target, topping ? OFFER_MIN_DA : solar->da / m);
    }
    return min_da(min_da(target, spare_da / n), ceiling);
}

/* R42. 충전 중인 커넥터에 내보낼 전류. 뜨거우면 상한까지만 주고, 식으면 천천히 되돌린다. */
static int32_t cooled_offer(conn_t *c, int continues, int32_t shared_da)
{
    int32_t offer_da = shared_da;

    if (c->hot) {
        if (!continues || c->became_hot) {
            c->cap_da = half_cap(continues ? c->offer_da : shared_da);
        }
        return min_da(shared_da, c->cap_da);
    }
    if (c->cap_da != 0) {
        offer_da = min_da(shared_da, c->offer_da + RAMP_DA);
        if (offer_da == shared_da) {
            c->cap_da = 0;       /* 다 되돌렸다 */
        }
    }
    return offer_da;
}

/* R51의 1~4. 커넥터의 상한을 cap_da로 보고 두 커넥터의 목표를 정한다. 우선 차 p의 천장을 돌려준다. */
static int32_t split_targets(int p, const conn_in_t in[CONNS], const int32_t cap_da[CONNS], int32_t spare_da,
                             const solar_t *solar, int32_t target_da[CONNS])
{
    const int other = CONNS - 1 - p;
    const int32_t top_da = min_da(in[p].cable_da, cap_da[p]);
    int32_t other_da = min_da(neighbor_share(top_da, spare_da), min_da(in[other].cable_da, cap_da[other]));

    if (solar->on[other]) {
        other_da = min_da(other_da, conns[other].topping ? OFFER_MIN_DA : solar->da);
    }
    target_da[other] = other_da;
    target_da[p] = min_da(top_da, spare_da - other_da);
    return top_da;
}

/* R51. 우선 차 p와 옆 차가 모두 나눠 쓸 때 두 커넥터에 내보낼 전류. 충전 중이 아닌 쪽의 값은 쓰지 않는다. */
static void split_offers(int p, const conn_in_t in[CONNS], const cand_t cand[CONNS], int32_t spare_da,
                         const solar_t *solar, int32_t offer_da[CONNS])
{
    const int other = CONNS - 1 - p;
    int32_t cap_da[CONNS];       /* 상한이 없으면 OFFER_MAX_DA */
    int32_t target_da[CONNS];
    int32_t top_da;
    int i;

    for (i = 0; i < CONNS; i++) {
        cap_da[i] = heat_cap(&conns[i], cand[i] == CAND_CONTINUE);
    }
    top_da = split_targets(p, in, cap_da, spare_da, solar, target_da);
    for (i = 0; i < CONNS; i++) {
        /* 뜨거운 채 릴레이가 붙는 주기에 상한을 정한다 (R42) */
        if (conns[i].hot && conns[i].state == ST_CHARGING && cand[i] != CAND_CONTINUE) {
            cap_da[i] = half_cap(target_da[i]);
        }
        conns[i].cap_da = conns[i].hot ? cap_da[i] : 0;
    }
    top_da = min_da(top_da, cap_da[p]);
    split_targets(p, in, cap_da, spare_da, solar, target_da);

    for (i = 0; i < CONNS; i++) {
        offer_da[i] = target_da[i];
    }
    if (cand[p] == CAND_CONTINUE) {
        offer_da[p] = min_da(target_da[p], conns[p].offer_da + RAMP_DA);
    }
    if (conns[p].state == ST_CHARGING && offer_da[p] < top_da) {
        /* 우선 차가 올라가는 동안에도 두 배를 지킨다 */
        offer_da[other] = min_da(target_da[other], half_cap(offer_da[p]));
    }
    if (cand[other] == CAND_CONTINUE) {
        offer_da[other] = min_da(offer_da[other], conns[other].offer_da + RAMP_DA);
    }
}

/* 허용 전류를 마지막으로 줄인 때를 적어 둔다 (R21) */
static void note_easing(conn_t *c, int32_t offer_da)
{
    age_tick(&c->eased_ticks, OVER_TICKS);
    if (offer_da < c->offer_da) {
        c->eased_ticks = 0;
    }
}

/* R66. 시험 중인 커넥터의 출력 */
static int32_t test_lamp(const conn_in_t *in)
{
    return no_car(in) ? ST_NONE : in->car == CAR_FULL ? ST_DONE : ST_CHARGING;
}

/* 2절. 잠겨 있으면 빼도 되는 것으로 보이는 1을 내보내지 않는다. */
static int32_t lamp_of(const conn_t *c, const conn_in_t *in)
{
    if (c->state == ST_FAULT) {
        return no_car(in) ? ST_NONE : in->car == CAR_FULL ? ST_DONE : ST_PLUGGED;
    }
    if (c->state == ST_RESTING || (c->locked && c->state == ST_PLUGGED)) {
        return ST_WAITING;
    }
    return (int32_t)c->state;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t cin[CONNS] = {
        { in->car_a, in->start_btn_a, in->stop_btn_a, in->cable_a_da, in->meas_a_da,
          in->sched_on_a, in->sched_start_a_min, in->sched_end_a_min, in->leak_a, in->temp_a_dc,
          in->solar_on_a, in->prio_btn_a, in->test_btn_a },
        { in->car_b, in->start_btn_b, in->stop_btn_b, in->cable_b_da, in->meas_b_da,
          in->sched_on_b, in->sched_start_b_min, in->sched_end_b_min, in->leak_b, in->temp_b_dc,
          in->solar_on_b, in->prio_btn_b, in->test_btn_b }
    };
    const spare_t share = read_share(in);    /* 충전기 몫 */
    spare_t spare;                   /* 시험 몫을 뺀 여유 전류 */
    const int service = in->service_key == 1;    /* 정비 모드 (R62) */
    /* 고장이나 주인 카드, 1단계로 상태가 바뀌기 전에 정한다 (R21) */
    const int both_charging = conns[A].state == ST_CHARGING && conns[B].state == ST_CHARGING;
    const int reset_pressed = service && in->reset_btn == 1 && !prev_reset;  /* 정비 모드에서만 듣는다 (R41) */
    fault_event_t event[CONNS];
    int ended[CONNS] = { 0, 0 };     /* 이번 주기에 주인 카드로 끝냈는지 (R33) */
    int pressed[CONNS];              /* 시작 버튼의 동작: 새로 누름, 또는 누른 채 정지를 뗌 (R5) */
    int requested[CONNS];            /* 이번 주기에 시작 요청이 생겼는지 (R5) */
    const int had_prio[CONNS] = { conns[A].prio, conns[B].prio };
    sched_t real[CONNS];             /* 설정과 시각으로 본 예약 */
    sched_t sched[CONNS];            /* 우선이 걸렸으면 없는 셈 친 예약 (R50) */
    solar_t solar;
    int32_t split_da[CONNS] = { 0, 0 };
    int split;                       /* 우선 차와 옆 차로 나누는지 (R51) */
    cand_t cand[CONNS];
    int fresh = CONNS;               /* 이번 주기에 카드가 새로 인증된 커넥터 */
    int awaiting[CONNS];             /* 정전 뒤 이어서 하기를 기다리는 동안인지 (R58) */
    int undone[CONNS];               /* 이번 주기의 시작 버튼으로 카드를 대기 전으로 되돌렸는지 (R58) */
    int raw_stop[CONNS];             /* 잠금과 관계없이 정지 버튼이 눌려 있는지 (R63, R64) */
    int was_charging[CONNS];         /* 5절의 직전 상태가 충전 중이었는지 */
    int32_t minutes;
    int i;

    if (boot_ticks < 0) {
        restore(in);
    }
    advance_boot(in->clock_min);
    for (i = 0; i < CONNS; i++) {
        update_hot(&conns[i], cin[i].temp_dc);
        event[i] = update_fault(&conns[i], &cin[i], reset_pressed);
    }
    prev_reset = in->reset_btn == 1;
    minutes = clock_advance(in->clock_min);
    expire_cards(cin, minutes);
    for (i = 0; i < CONNS; i++) {
        unlock_by_stop(i, cin[i].stop_btn != 0);
        add_minutes(&conns[i].ext_gone_min, minutes);
    }
    end_tests(cin, &share, service, raw_stop);
    spare = spare_after_tests(&share);
    for (i = 0; i < CONNS; i++) {
        awaiting[i] = awaits_resume(i, cin, &spare);
    }
    read_card(in->card_id, cin, awaiting, ended);
    for (i = 0; i < CONNS; i++) {
        undone[i] = undo_suspend(i, &cin[i], in->clock_min);
        if (undone[i]) {
            ended[i] = 0;
        }
    }
    for (i = 0; i < CONNS; i++) {
        if (conns[i].locked || conns[i].guarded) {
            cin[i].stop_btn = 0;     /* 잠겨 있는 동안 정지 버튼은 듣지 않는다 (R34, R39) */
        }
        real[i] = extended_sched(&conns[i], &cin[i], in->clock_min);
    }
    update_prio(cin, real, ended, event);
    for (i = 0; i < CONNS; i++) {
        const conn_t *c = &conns[i];

        decide_resume(&conns[i], &cin[i], ended[i], in->clock_min);
        real[i] = extended_sched(c, &cin[i], in->clock_min);
        sched[i] = c->prio ? SCHED_OFF : real[i];
        /* 충전이 끝나는 주기와 고장 중에 누른 것은 버린다 (5절, R5) */
        pressed[i] = cin[i].start_btn == 1 && cin[i].stop_btn == 0
            && (!c->prev_start || c->prev_stop) && can_request(&cin[i]) && !ended[i]
            && c->fault == FAULT_NONE && !awaiting[i] && !undone[i];
    }
    solar = read_solar(in->solar_spare_da, cin, sched, &share);
    if (pending_card != 0) {
        fresh = pending_owner(cin, sched, pressed);
        if (fresh != CONNS) {
            conns[fresh].user = pending_card;
            conns[fresh].auth = AUTH_TEMP;
            conns[fresh].auth_ticks = pending_ticks;
            conns[fresh].user_age = pending_ticks;
            conns[fresh].user_min = pending_min;
            pending_card = 0;
        }
    }

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        int dropped;
        const int house_trip = both_charging
            && trips_house(c, cin[i].meas_da, cin[CONNS - 1 - i].meas_da, &share);

        was_charging[i] = c->state == ST_CHARGING;
        if (sched[i] == SCHED_OFF && c->auth == AUTH_SCHED) {
            clear_auth(c);           /* R37 */
        }
        expire_solar_wait(c, solar.on[i]);
        requested[i] = update_request(c, &cin[i], sched[i], real[i], pressed[i], fresh == i, ended[i],
                                      had_prio[i], event[i]);
        dropped = schedule_dropped(c, &cin[i], real[i], ended[i], event[i]);
        if (dropped) {
            c->auth = AUTH_FIRM;
            c->rearmed = 0;
        }

        age_tick(&c->rest_age, REST_WINDOW_TICKS);
        age_tick(&c->rest_age2, REST_WINDOW_TICKS);
        if (!share.can_start) {      /* 시험 몫은 빼지 않고 잰다 (R12의 나) */
            c->spare_count = 0;
        } else if (c->state == ST_RESTING || c->carry == CARRY_REST || c->resumable) {
            age_tick(&c->spare_count, RESUME_TICKS);
        }

        if (c->fault != FAULT_NONE) {
            update_carry(c, &cin[i], sched[i], event[i] == FAULT_BEGAN, house_trip);
            if (dropped) {
                c->carry = CARRY_START;  /* 고장이 풀리면 시작한다 (R29) */
            }
            c->state = ST_FAULT;
            cand[i] = CAND_NO;
        } else {
            c->carry = CARRY_NONE;
            requested[i] = requested[i] || dropped;
            cand[i] = classify(c, &cin[i], sched[i], requested[i], house_trip);
        }
        if (no_car(&cin[i])) {
            forget_rests(c); /* 차가 바뀔 수 있다 (R14) */
            c->refilled = 0;
        } else if (cin[i].car == CAR_FULL) {
            c->refilled = 1;
        }
        c->prev_start = cin[i].start_btn == 1;
        c->prev_stop = cin[i].stop_btn != 0;
    }

    start_tests(cin, cand, was_charging, raw_stop, &share, service);
    spare = spare_after_tests(&share);
    for (i = 0; i < CONNS; i++) {
        if (is_test_cycle(&conns[i])) {
            cand[i] = CAND_NO;       /* 걸린 충전은 기다림이나 쉼으로 남고 다음 주기부터 붙는다 (R67) */
        }
    }
    settle(cin, cand, requested, &share, &spare, &solar);
    split = prio_conn() != CONNS && is_sharing(&conns[A]) && is_sharing(&conns[B]);
    if (split) {
        split_offers(prio_conn(), cin, cand, spare.da, &solar, split_da);
    } else {
        common_da = shared_offer(cin, cand, spare.da, &solar);
    }
    was_split = split;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        if (c->state == ST_CHARGING) {
            const int32_t offer_da = split ? split_da[i]
                : cooled_offer(c, cand[i] == CAND_CONTINUE, common_da);

            note_easing(c, offer_da);
            c->offer_da = offer_da;
            c->refilled = 0;
            c->charged = 1;
            c->locked = 1;           /* 주인 카드를 대거나 차가 없어질 때까지 (R32) */
        } else {
            c->offer_da = 0;
            c->cap_da = 0;
            c->over_count = 0;
            c->eased_ticks = OVER_TICKS + 1;
        }
        if (!(c->undecided && c->candidate)
            && (c->state == ST_FAULT ? c->carry == CARRY_NONE : !is_waiting(c))) {
            c->guarded = 0;          /* 지킬 충전이 없거나, 다시 잠겼다 (R39) */
        }
        if (c->topping) {
            c->topup_ticks++;        /* TOPUP_TICKS에 이르면 더는 보태지 않는다 */
        } else if (c->state == ST_FAULT ? c->carry == CARRY_NONE : c->state != ST_CHARGING && !is_waiting(c)) {
            c->topup_ticks = 0;      /* 충전이 끝났다 (R45) */
        }
        if (c->state == ST_FAULT ? c->carry == CARRY_NONE : c->state != ST_CHARGING && !is_waiting(c)) {
            c->prio = 0;             /* 걸어 둔 충전이 끝났다 (R49) */
        }
        settle_outage(i, &cin[i], real[i]);
        c->sched_expecting = c->sched_ahead && !c->sched_skip
            && (c->state == ST_PLUGGED || (c->state == ST_FAULT && c->carry == CARRY_NONE));
    }

    out->relay_a = conns[A].state == ST_CHARGING;
    out->offer_a_da = conns[A].offer_da;
    out->lamp_a = lamp_of(&conns[A], &cin[A]);
    out->lock_a = conns[A].locked;
    out->user_a = conns[A].user;
    out->relay_b = conns[B].state == ST_CHARGING;
    out->offer_b_da = conns[B].offer_da;
    out->lamp_b = lamp_of(&conns[B], &cin[B]);
    out->lock_b = conns[B].locked;
    out->user_b = conns[B].user;
    out->card_msg = card_msg;
    out->fault_a = conns[A].fault;
    out->need_reset_a = conns[A].need_reset;
    out->fault_b = conns[B].fault;
    out->need_reset_b = conns[B].need_reset;
    out->prio_a = conns[A].prio;
    out->prio_b = conns[B].prio;
    out->service_on = service;
    out->test_on_a = conns[A].testing;
    out->test_on_b = conns[B].testing;
    if (conns[A].testing) {
        out->relay_a = 1;
        out->offer_a_da = TEST_DA;
        out->lamp_a = test_lamp(&cin[A]);
        out->lock_a = !no_car(&cin[A]);  /* 시험 잠금. 시험이 끝나면 손님의 잠금만 남는다 */
    }
    if (conns[B].testing) {
        out->relay_b = 1;
        out->offer_b_da = TEST_DA;
        out->lamp_b = test_lamp(&cin[B]);
        out->lock_b = !no_car(&cin[B]);
    }
}
