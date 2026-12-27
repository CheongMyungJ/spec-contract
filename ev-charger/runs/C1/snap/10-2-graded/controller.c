/* 커넥터 두 개(A, B)의 충전 제어. 요구사항: spec/docs/specs/EVC-CHG.md (CHG-xxx) */
#include "controller.h"

#include <stdbool.h>

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REFUSED = 2 };
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_HOT = 2 };
enum { LAMP_DARK = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define STEP_MS         100
#define WAIT_LIMIT_MS   60000 /* 차가 준비되기를 기다리는 시간 */
#define OVER_LIMIT_MS   5000  /* 초과 전류를 봐주는 시간. 넘으면 끊는다 */
#define OVER_MARGIN_DA  10    /* 허용 전류보다 이만큼까지 많은 것은 괜찮다 */
#define MIN_OFFER_DA    60    /* 차가 제대로 충전할 수 있는 최소 전류 */
#define RAMP_DA         1     /* 충전 중 한 주기에 올리는 전류 (1초에 1.0A) */
#define LIMIT_MIN_DA    100   /* 집 한도가 이보다 작으면 잘못된 값으로 본다 */
#define LIMIT_FALLBACK_DA 200 /* 그때 대신 쓰는 집 한도 */
#define LOAD_MAX_DA     1000  /* 집 전류 정상값의 최댓값 */
#define BAD_LIMIT_MS    60000 /* 집 전류의 마지막 정상값을 믿는 시간 */
#define BAD_NEVER_MS    (BAD_LIMIT_MS + STEP_MS)
#define ROOM_HOLD_MS    10000 /* 쉬던 충전을 이으려면 여유가 이어져야 하는 시간 */
#define LONG_REST_MS    300000  /* 1시간 안에 세 번째로 쉰 때부터 쉬어야 하는 시간 */
#define REST_WINDOW_MS  3600000 /* 쉰 횟수를 세는 1시간 */
#define REST_NEVER_MS   (REST_WINDOW_MS + STEP_MS)
#define LOWER_LIMIT_MS  5000  /* 전류를 낮춘 차에 줄일 시간으로 주는 시간 */
#define LOWER_NEVER_MS  (LOWER_LIMIT_MS + STEP_MS)
#define JOIN_MS         1000  /* 상대의 전류를 낮춘 뒤 붙기까지 */
#define JOIN_LATE_MS    10000 /* 둘이 함께 이을 때 A를 붙인 뒤 B를 붙이기까지 */
#define JOIN_PRESS_MS   30000 /* 둘이 함께 새로 시작할 때 A를 붙인 뒤 B를 붙이기까지 */
#define REFILL_MS       600000 /* 다 찼던 차가 다시 시작해 충전 중인 상대에 끼어들기까지 */
#define CARD_NONE       0
#define CARD_FIRST      1     /* 등록된 카드의 번호 */
#define CARD_LAST       50
#define CARD_WAIT_MS    600000 /* 대어 둔 카드를 기억하는 시간 */
#define CARD_OFF_MS     1000  /* 이보다 짧게 떼었다 다시 읽힌 같은 카드는 계속 댄 것으로 본다 */
#define FAULT_TEMP_DC   900   /* 온도가 이보다 높으면 고장 */
#define HOT_ON_DC       800   /* 온도가 이보다 높으면 전류를 낮춤 */
#define HOT_OFF_DC      750   /* 낮춘 뒤 온도가 이보다 낮으면 되돌림 */
#define FAULT_CLEAR_MS  60000 /* 원인이 이만큼 없으면 고장을 끝냄 */
#define FAULT_LIMIT     3     /* 이 횟수째 고장부터 사람의 리셋을 기다림 */
#define NO_CAP_DA       320   /* 허용 전류의 최댓값. 상한이 없다는 뜻으로 쓴다 */
#define PAIR_ROOM_DA    (2 * MIN_OFFER_DA) /* 두 대에 6A씩 줄 수 있는 전류 */
#define SUN_HOLD_MS     60000 /* 쉬던 충전을 이으려면 남는 태양광이 넉넉한 것이 이어져야 하는 시간 */
#define SHORT_LIMIT_MS  600000 /* 충전 한 번에 사 온 전기를 보태는 시간의 합 */
#define SHORT_OVER_MS   (SHORT_LIMIT_MS + STEP_MS)
#define DAY_MIN         1440  /* 24시간. 태양광만 기다린 차의 인증을 지운다 */
#define PRIO_ROOM_DA    (3 * MIN_OFFER_DA) /* 한쪽에 6A, 우선 쪽에 그 두 배를 줄 수 있는 전류 */
#define PRIO_JOIN_MS    1000  /* 우선이 걸린 차가 차례를 기다리는 가장 긴 시간 */
#define SETTLE_MS       1000  /* 한쪽을 낮춘 뒤 다른 쪽을 올리기까지, 차가 줄일 시간 */
#define EVEN_NEVER_MS   (SETTLE_MS + STEP_MS)
#define BACK_NEVER_MS   (-STEP_MS) /* 아직 한 주기도 돌지 않음 */
#define BACK_HOLD_MS    300000 /* 전기가 돌아온 뒤 이어서 충전하기까지 기다리는 시간 */
#define BACK_MAX_MS     600000 /* 전기가 돌아온 뒤의 시간은 여기까지만 센다 */
#define BACK_GAP_MS     60000  /* 정전 뒤 이어서 붙는 두 대의 간격 */
#define OUTAGE_DAYS_MIN 10080  /* 정전 시간(최대 10000분)보다 긴 7일. 시각을 거꾸로 셀 때 음수가 되지 않게 한다 */
#define TEST_DA         60     /* 시험 전류. 늘 6A */
#define TEST_MS         120000 /* 시험 전류를 내보내는 시간 */
#define CLOCK_BACK_MIN  720    /* 시각이 이보다 많이 나아갔으면 시계를 뒤로 맞춘 것으로 본다 */

enum { CONN_A = 0, CONN_B = 1, CONN_COUNT = 2 };
#define FOR_EACH_CONN(k) for (int k = CONN_A; k < CONN_COUNT; k++)

/* 커넥터마다 다음 주기까지 기억하는 값. 이름은 spec/docs/dictionary.md와 같다. */
typedef struct {
    bool relay;
    int32_t offer_da;
    int32_t lamp;
    bool pending;         /* 차가 준비되기를 기다리는 시작 요청이 있음 */
    int32_t wait_ms;      /* 그 요청을 받은 뒤 흐른 시간 */
    int32_t over_ms;      /* 초과 전류가 끊이지 않고 이어진 시간 */
    bool start_held;      /* 직전 주기의 버튼 값 */
    bool stop_held;       /* 듣는 정지(잠기지 않은 커넥터에서 눌림)만 기억한다 */
    bool hold_live;       /* 누르고 있는 시작을 정지를 떼는 순간 쓸 수 있음 */
    bool need_press;      /* 초과 전류나 준비 안 됨으로 끊겨, 정지를 뗀 뒤 새로 눌러야 함 */
    bool paused;          /* 시작을 받았으나 집의 여유가 없어 쉬고 있음 */
    bool been_on;         /* 지금 이어지는 충전에서 전기가 통한 적이 있음 */
    bool long_rest;       /* 이번 쉼은 5분도 채워야 이을 수 있음 */
    int32_t room_ms;      /* 쉬는 동안 여유가 끊이지 않고 이어진 시간 */
    int32_t pause_age_ms;      /* 가장 최근에 충전하다가 쉬기 시작한 뒤 흐른 시간 */
    int32_t prev_pause_age_ms; /* 그 바로 앞에 쉬기 시작한 뒤 흐른 시간 */
    int32_t join_left_ms; /* 붙을 차례까지 남은 시간. 0이면 차례를 기다리지 않음 */
    bool been_full;       /* 다 찬 뒤 아직 빠지거나 다시 충전하지 않은 차 */
    int32_t refill_left_ms; /* 다 찼던 차가 다시 시작한 뒤 상대에 끼어들 수 있을 때까지 남은 시간 */
    int32_t lower_age_ms; /* 충전 중 허용 전류를 가장 최근에 낮춘 뒤 흐른 시간 */
    bool skip;            /* 다가오는 예약 시간이나 지금 예약 시간에는 저절로 시작하지 않음 */
    bool was_open;        /* 예약이 켜져 있고 예약 시간 안이었음 */
    bool sched_hold;      /* 카드가 있고 예약된 충전을 기다리고 있었음 */
    int32_t user;         /* 이 커넥터에 인증되어 있는 카드. 0은 없음 */
    int32_t owner;        /* 꽂혀 있는 차에 가장 최근에 인증된 카드. 차가 빠질 때까지 남는다 */
    bool lock;
    bool stopped;         /* 주인이 카드로 멈춘 뒤 아직 다시 인증되지 않음 */
    int32_t fault;        /* 고장 표시 */
    int32_t clear_ms;     /* 고장을 표시하는 동안 원인이 끊이지 않고 없었던 시간 */
    int32_t fault_count;  /* 지금 차를 꽂은 뒤 고장이 새로 난 횟수 */
    bool need_reset;      /* 사람이 리셋 버튼을 누르기를 기다림 */
    bool missed;          /* 리셋을 기다리다 예약 시작 시각이 지나, 시작을 눌러야 충전함 */
    bool hot;             /* 뜨거워서 허용 전류를 낮춰야 함 */
    int32_t hot_cap_da;   /* 뜨거운 동안의 상한. NO_CAP_DA이면 없음 */
    bool heat_low;        /* 뜨거워서, 또는 식은 뒤 덜 되돌려서 제 몫보다 적게 허용함 */
    int32_t short_ms;     /* 이번 충전에서 태양광이 모자란 채 이은 시간의 합 */
    int32_t sun_ms;       /* 쉬는 동안 쓸 태양광이 넉넉한 것이 끊이지 않고 이어진 시간 */
    bool sun_only;        /* 지금 카드로 시작한 뒤 태양광이 모자라 기다리기만 함 */
    int32_t auth_age_min; /* sun_only인 동안, 카드를 댄 뒤 시각(clock_min)으로 흐른 분 */
    bool prio;            /* 우선 충전이 걸려 있음. 한 번에 한 커넥터에만 걸린다 */
    bool prio_held;       /* 직전 주기의 우선 버튼 */
    bool back;            /* 정전 전에 충전하거나 기다리던 차가, 전기가 돌아온 뒤 아직 다시 충전하지 못함 */
    int32_t back_card;    /* 정전 뒤 5분을 기다리다 주인이 멈춘 카드. 5분 안에 시작을 누르거나 예약 시작 시각이 되면 다시 기다린다 */
    int32_t back_clock;   /* 그 카드를 댄 주기의 시각 */
    int32_t extra_min;    /* 정전 때 예약 시간 안에서 충전하던 차가 더 충전해도 되는 남은 분 */
    int32_t sched_start_min; /* 직전 주기의 예약 시각 설정 */
    int32_t sched_end_min;
    bool test_on;         /* 시험 전류를 내보내는 중. relay, offer_da, lamp에는 시험을 넣지 않는다 */
    int32_t test_age_ms;  /* 시험 전류를 내보내기 시작한 뒤 흐른 시간 */
    bool test_held;       /* 직전 주기의 시험 버튼 */
    bool stop_used;       /* 시험을 멈춘 정지 버튼을 아직 떼지 않음 */
} conn_state_t;

typedef struct {
    conn_state_t c[CONN_COUNT];
    int32_t last_load_da; /* 집 전류의 마지막 정상값 */
    int32_t bad_ms;       /* 그 정상값을 읽은 뒤 흐른 시간 */
    int32_t card_held;    /* 가장 최근에 읽은 카드. 뗀 뒤에도 1초 동안 남는다 */
    int32_t card_off_ms;  /* 카드를 뗀 뒤 흐른 시간 */
    int32_t card_wait;    /* 대었으나 아직 어느 커넥터의 것도 아닌 등록된 카드 */
    int32_t card_age_ms;  /* 그 카드를 댄 뒤 흐른 시간 */
    int32_t card_clock;   /* 그 카드를 댄 주기의 시각 */
    int32_t card_msg;
    int32_t clock_held;   /* 직전 주기의 시각 */
    bool reset_held;      /* 직전 주기의 리셋 버튼 */
    int32_t even_ms;      /* 우선이 걸린 커넥터가 없게 된 뒤 흐른 시간 */
    int32_t back_age_ms;  /* 전원이 들어온 뒤 흐른 시간. 첫 주기에 0이고, 음수이면 아직 돌지 않았음 */
    int32_t gap_left_ms;  /* 정전 뒤 한 대가 이어서 붙은 뒤, 다른 대가 이어서 붙기까지 남은 시간 */
} state_t;

/* 커넥터 하나의 예약 설정 */
typedef struct {
    bool on;
    int32_t start_min;
    int32_t end_min;
} sched_t;

/* 커넥터 하나의 정전 직전 기록 */
typedef struct {
    int32_t lamp;
    int32_t user;
    bool prio;
    int32_t fault;
    bool need_reset;
} saved_t;

/* 커넥터마다 이번 주기에만 쓰는 값: 입력과 거기서 구한 판단 */
typedef struct {
    int32_t car;
    bool start;
    bool stop_btn;    /* 정지 버튼 */
    bool stop;        /* 충전에 듣는 정지. 잠긴 커넥터의 정지와 시험을 멈춘 정지는 거짓이다 */
    int32_t cable_da;
    int32_t meas_da;
    bool leak;
    int32_t temp_dc;
    bool solar_on;    /* 태양광 모드 설정 */
    bool prio_btn;
    bool test_btn;
    bool test_keep;   /* 직전 주기의 시험이 아직 2분이 되지 않음 */
    bool test_ask;    /* 충전기 몫만 되면 이번 주기에 시험 전류를 내보냄 */
    bool stop_test;   /* 시험을 멈추는 데 쓴 정지. 걸어 둔 충전이나 예약을 취소하지 않는다 */
    bool test_busy;   /* 시험 중이거나 그 정지가 아직 눌려 있어 충전하면 안 됨 */
    bool sun_mode;    /* 남는 태양광에 맞추어야 함. 예약 시간 안이나 우선이 걸린 때에는 거짓이다 */
    bool expire;      /* 태양광만 기다린 지 24시간이 되어 인증과 요청을 지움 */
    bool back_again;  /* 정전 뒤 5분을 기다리다 멈춘 차가 시작 버튼이나 예약 시작 시각으로, 다시 이어서 하기를 기다림 */
    bool start_bind;  /* 대어 둔 카드가 시작 버튼으로 이 커넥터의 것이 됨 */
    int32_t bind_age_min; /* 그때 그 카드를 댄 뒤 시각으로 흐른 분 */
    int32_t clock_step_min; /* 직전 주기부터 시각이 흐른 분 */
    bool sun_enough;  /* 이 커넥터가 쓸 태양광이 넉넉함 */
    int32_t short_now_ms; /* 이번 주기까지 합친, 태양광이 모자란 채 이은 시간 */
    bool yield;       /* 태양광에 맞추는 상대에 양보해 쉬어야 함 */
    bool give;        /* 우선이 걸린 상대에 양보해 쉬어야 함 */
    int32_t share_da; /* 두 대가 나눌 때의 몫. 올리는 빠르기는 따지지 않음 */
    bool go_ok;       /* 충전해도 되는 형편: 여유가 있고, 고장이 없고, 태양광이나 양보나 정전 뒤 5분이나 시험으로 쉴 때가 아님 */
    bool miss_now;    /* 리셋을 기다리는 중에 이번 주기에 예약 시작 시각이 됨 */
    sched_t set;      /* 예약 설정 */
    bool sched;       /* 예약이 켜져 있고, 두 시각이 달라 예약 시간이 있음 */
    bool open;        /* 예약이 켜져 있고 예약 시간(정전된 만큼 늘려 준 시간도) 안임 */
    bool closed;      /* 예약이 켜져 있고 예약 시간 밖이고 우선이 없어서 충전하면 안 됨 */
    bool at_start;    /* 시각이 흘러 이번 주기에 예약 시작 시각이 됨 */
    bool start_press; /* 시작을 새로 누름 */
    bool start_use;   /* 시작 버튼을 쓰는 주기. 카드가 있는지는 따지지 않음 */
    int32_t held_user; /* 직전 주기부터 이어지는 인증 카드 */
    bool card_stop;   /* 충전을 시작했던 카드를 새로 댐. 멈추고 푼다 */
    bool card_ok;     /* 누르고 있는 시작을 나중에 쓸 카드가 있음 */
    bool sched_off;   /* 예약된 충전을 기다리던 중에 예약이 꺼지거나 우선이 걸림. 시작을 새로 누른 것과 같다 */
    bool start_req;   /* 시작 요청 */
    bool over_cut;    /* 너무 많이 써서 끊는 주기 */
    bool pre_wait;    /* 직전 주기에 쉬거나 차례를 기다리고 있었음 */
    bool back_hold;   /* 정전 뒤 이어서 충전하려는데 전기가 돌아온 지 5분이 안 됨 */
    bool rest_cancel; /* 충전이나 기다림이 사람 손으로 취소됨 */
    bool auto_start;  /* 예약 때문에 시작 버튼 없이 충전을 원함 */
    bool want;        /* 충전을 원함. 여유는 따지지 않음 */
    bool ready;       /* 이번 주기에 충전할 수 있음. 차례는 따지지 않음 */
    bool stay;        /* 충전 중이었고 계속 충전함 */
    bool join_hold;   /* 차례를 기다려야 해서 붙이지 않음 */
} conn_now_t;

/* 기다리던 충전을 잇는 것이 아니라 이번 주기에 새로 시작하려 함 */
static bool starts_new(const conn_now_t *n)
{
    return n->start_press || n->auto_start || n->sched_off;
}

/* 두 커넥터가 함께 쓰는 집의 여유 */
typedef struct {
    int32_t limit_da;
    int32_t charger_room_da; /* 충전기 몫. 집 한도에서 다른 제품이 쓰는 전류를 뺀 값 */
    bool known;            /* 집 전류의 정상값을 읽은 지 60초 이하 */
    int32_t room_da;       /* 충전에 쓸 여유. 충전기 몫에서 시험 전류를 뺀 값 */
    bool room_ok;
    int32_t spare_da;      /* 남는 태양광 */
    bool spare_ok;         /* 남는 태양광이 한 대에 6A 이상 줄 만큼 있음 */
    bool prio_one;         /* 우선이 걸린 커넥터가 있어 똑같이 나누지 않음 */
    bool even_hold;        /* 우선이 막 없어져, 우선이던 차가 아직 줄이는 중일 수 있음 */
} home_t;

/* CHG-016. start_held가 참이라 전원이 들어올 때 눌려 있던 시작은 새로 누른 것이 아니다.
 * reset_held와 prio_held와 test_held도 같다. 정전 직전의 기록이 없으면 인증된 카드도 없어 예약 시간 안에 켜져도 저절로 시작하지 않는다.
 * 기록이 있으면 첫 ctrl_step이 restore로 이어 받는다.
 * ctrl_init 전에 ctrl_step이 불려도 같은 상태이도록 정적 초깃값으로도 쓴다. */
#define CONN_INIT { .lamp = LAMP_DARK, .start_held = true, .prio_held = true, .test_held = true, \
                    .lower_age_ms = LOWER_NEVER_MS, .pause_age_ms = REST_NEVER_MS, \
                    .prev_pause_age_ms = REST_NEVER_MS, .hot_cap_da = NO_CAP_DA }
#define STATE_INIT { .c = { CONN_INIT, CONN_INIT }, .bad_ms = BAD_NEVER_MS, .reset_held = true, \
                     .even_ms = EVEN_NEVER_MS, .back_age_ms = BACK_NEVER_MS }

static state_t s = STATE_INIT;

void ctrl_init(void)
{
    static const state_t init = STATE_INIT;
    s = init;
}

static int32_t min_i32(int32_t a, int32_t b)
{
    return a < b ? a : b;
}

static int32_t max_i32(int32_t a, int32_t b)
{
    return a > b ? a : b;
}

/* 한 주기를 더하되 limit에서 멈춘다. */
static int32_t tick(int32_t ms, int32_t limit)
{
    return min_i32(ms + STEP_MS, limit);
}

/* waiting: 차의 준비나 집의 여유나 차례나 예약 시각을 기다리는 중이거나 잠겨 있음 */
static int32_t lamp_for(int32_t car, bool relay, bool waiting, int32_t prev_lamp)
{
    switch (car) {
    case CAR_FULL:
        return LAMP_DONE;                                   /* CHG-011 */
    case CAR_REQUEST:
        if (relay) {
            return LAMP_CHARGING;                           /* CHG-012 */
        }
        return waiting ? LAMP_WAITING : LAMP_PLUGGED;       /* CHG-013, 027 */
    case CAR_NOT_READY:
        if (waiting) {
            return LAMP_WAITING;                            /* CHG-013 */
        }
        return prev_lamp == LAMP_DONE ? LAMP_DONE : LAMP_PLUGGED; /* CHG-014, 015 */
    default:
        return LAMP_DARK;                                   /* CHG-010 */
    }
}

/* 예약 시간 (CHG-063, 073). 끝 시각은 들어가지 않고, 시작이 끝보다 크면 자정을 넘긴다.
 * 두 시각이 같으면 예약 시간이 없어 늘 밖이다. */
static bool in_window(int32_t clock_min, int32_t start_min, int32_t end_min)
{
    const bool after_start = clock_min >= start_min;
    const bool before_end = clock_min < end_min;
    return start_min <= end_min ? after_start && before_end : after_start || before_end;
}

static bool sched_window(const sched_t *set, int32_t clock_min)
{
    return in_window(clock_min, set->start_min, set->end_min);
}

/* from부터 시각 to가 다시 올 때까지의 분. 0~1439 */
static int32_t minutes_until(int32_t from_min, int32_t to_min)
{
    return (to_min + DAY_MIN - from_min) % DAY_MIN;
}

/* 정전된 때의 예약 시간이 전기가 돌아온 지금도 아직 끝나지 않았음 */
static bool same_slot(const sched_t *set, int32_t cut_min, int32_t outage_min)
{
    return set->on && sched_window(set, cut_min) && outage_min < minutes_until(cut_min, set->end_min);
}

/* 정전 직전의 기록에서 직전 주기의 값을 정함 (CHG-124~127). c는 처음 상태이다.
 * 기록으로 가릴 수 없는 것(기다리던 까닭, 잠겨 있었는지, 고장 횟수)은 문서의 해석을 따른다. */
static void restore(conn_state_t *c, const saved_t *sv, const sched_t *set, int32_t cut_min, int32_t outage_min)
{
    const bool healthy = sv->fault == FAULT_NONE && !sv->need_reset;
    const bool has_user = sv->user != CARD_NONE;
    const bool live = has_user && (sv->lamp == LAMP_CHARGING || sv->lamp == LAMP_WAITING);
    const bool was_charging = live && sv->lamp == LAMP_CHARGING && healthy;
    const bool done = sv->lamp == LAMP_DONE;
    const bool same = same_slot(set, cut_min, outage_min);

    c->user = sv->user;
    c->owner = sv->user;

    /* 하던 충전: 쉬고 있던 것으로 보고 잇는다 */
    c->back = live;
    c->paused = live;
    c->been_on = was_charging;
    c->lock = was_charging || (done && has_user && healthy);
    c->prio = live && sv->prio && !sv->need_reset;

    c->need_reset = sv->need_reset;
    c->fault = sv->fault == FAULT_NONE && sv->need_reset ? FAULT_LEAK : sv->fault;
    c->fault_count = sv->need_reset ? FAULT_LIMIT : sv->fault != FAULT_NONE ? 1 : 0;

    /* 끝난 충전: 그 예약 시간에는 저절로 다시 시작하지 않는다 */
    c->lamp = done ? LAMP_DONE : LAMP_DARK;
    c->been_full = done;
    c->missed = has_user && sv->lamp == LAMP_PLUGGED && same;
    c->skip = has_user && (sv->lamp == LAMP_PLUGGED || done) && same;

    c->was_open = set->on && sched_window(set, cut_min);
    c->extra_min = was_charging && c->was_open ? minutes_until(cut_min, set->end_min) : 0;
}

static void restore_all(const ctrl_in_t *in, const conn_now_t n[CONN_COUNT])
{
    const saved_t saved[CONN_COUNT] = {
        { in->saved_lamp_a, in->saved_user_a, in->saved_prio_a != 0, in->saved_fault_a, in->saved_need_reset_a != 0 },
        { in->saved_lamp_b, in->saved_user_b, in->saved_prio_b != 0, in->saved_fault_b, in->saved_need_reset_b != 0 },
    };
    const int32_t cut_min = (in->clock_min + OUTAGE_DAYS_MIN - in->outage_min) % DAY_MIN;

    FOR_EACH_CONN(k) {
        restore(&s.c[k], &saved[k], &n[k].set, cut_min, in->outage_min);
    }
    s.c[CONN_B].prio = s.c[CONN_B].prio && !s.c[CONN_A].prio;
    s.clock_held = cut_min;
}

/* 예약 시간 안인지와, 정전된 만큼 더 충전해도 되는 시간 (CHG-063, 127, 132). was_in은 직전에도 예약
 * 시간 안이었는지이다. 늘려 준 시간은 하던 충전이 이어지는 동안만 시계를 따라 줄며 남는다. */
static void find_window(const conn_state_t *p, conn_state_t *c, conn_now_t *n, int32_t clock_min,
                        bool was_in, bool first)
{
    const sched_t *set = &n->set;
    const bool window = sched_window(set, clock_min);
    const bool same_set = first || (set->start_min == p->sched_start_min && set->end_min == p->sched_end_min);
    const bool live = p->relay || p->pending || p->paused || p->join_left_ms > 0;
    const int32_t step_min = first || n->clock_step_min > CLOCK_BACK_MIN ? 0 : n->clock_step_min;

    n->sched = set->on && set->start_min != set->end_min;
    c->extra_min = n->sched && same_set && n->car != CAR_NONE && live
                       ? max_i32(p->extra_min - step_min, 0) : 0;
    c->sched_start_min = set->start_min;
    c->sched_end_min = set->end_min;
    n->open = set->on && (window || c->extra_min > 0);
    /* 예약 시간 안에 예약을 켜거나 시각 설정을 고친 것은 들어가지 않는다. */
    n->at_start = set->on && window && !was_in;
}

/* 고장과 뜨거움 (CHG-095~100, 102). 표시하는 동안 다시 생긴 원인은 새 고장이 아니다. */
static void update_fault(const conn_state_t *p, conn_state_t *c, const conn_now_t *n, bool reset_press)
{
    const bool cause = n->leak || n->temp_dc > FAULT_TEMP_DC;
    const bool shown = p->fault != FAULT_NONE;
    const bool fault_new = cause && !shown;
    const bool fault_end = shown && !cause &&
                           (p->need_reset ? reset_press : p->clear_ms >= FAULT_CLEAR_MS);

    if (cause) {
        c->fault = n->leak ? FAULT_LEAK : FAULT_HOT;
    } else if (fault_end) {
        c->fault = FAULT_NONE;
    }
    c->clear_ms = cause || c->fault == FAULT_NONE ? 0 : tick(p->clear_ms, FAULT_CLEAR_MS);

    /* 리셋을 기다리는 동안에는 차를 뽑아도 그대로이다 */
    if (p->need_reset) {
        c->fault_count = fault_end ? 0 : p->fault_count;
    } else if (n->car == CAR_NONE) {
        c->fault_count = 0;
    } else if (fault_new) {
        c->fault_count = min_i32(p->fault_count + 1, FAULT_LIMIT);
    }
    c->need_reset = fault_new ? n->car != CAR_NONE && p->fault_count + 1 >= FAULT_LIMIT
                              : p->need_reset && !fault_end;

    c->hot = n->temp_dc > HOT_ON_DC || (p->hot && n->temp_dc >= HOT_OFF_DC);
}

/* 버튼과, 직전 주기부터 이어지는 인증 (CHG-002, 003, 019) */
static void read_buttons(const conn_state_t *p, conn_now_t *n)
{
    /* 버그 신고: 24시간은 시각으로 잰다. */
    n->expire = p->auth_age_min >= DAY_MIN && n->solar_on && !n->set.on;
    n->stop = n->stop_btn && !p->lock && !n->stop_test;
    n->start_press = n->start && !p->start_held;
    n->start_use = n->start && !n->stop && (n->start_press || (p->stop_held && p->hold_live));

    const bool in_use = p->lock || p->pending || p->paused || p->join_left_ms > 0 || p->hold_live ||
                        p->sched_hold || p->missed;
    n->held_user = n->car != CAR_NONE && !n->expire && in_use ? p->user : CARD_NONE;
}

static bool plugged_not_full(int32_t car)
{
    return car == CAR_NOT_READY || car == CAR_REQUEST;
}

/* 카드 (CHG-074~081, 085, 087, 088, 090, 091). 카드 리더가 하나이므로 두 커넥터를 함께 정한다.
 * 차례는 시작을 누른 커넥터, 꽂아 둔 차의 예약, 카드만 댄 예약 커넥터이고, 같으면 A가 먼저이다. */
static void bind_cards(const state_t *p, conn_now_t n[CONN_COUNT], int32_t card)
{
    const int32_t held_a = n[CONN_A].held_user;
    const int32_t held_b = n[CONN_B].held_user;
    const bool tap = card != CARD_NONE && card != p->card_held;
    const bool registered = card >= CARD_FIRST && card <= CARD_LAST;
    const bool in_use = card == held_a || card == held_b;
    const bool has_free = held_a == CARD_NONE || held_b == CARD_NONE;
    const bool fresh = tap && registered && !in_use && has_free;
    const int32_t live = fresh ? card : p->card_wait; /* 이번 주기에 쓸 수 있는 카드 */

    /* 두 시작을 같은 주기에 쓰면 카드 한 장으로 두 커넥터를 모두 인증한다. */
    const int32_t clock = s.clock_held;
    const int32_t live_min = fresh ? 0 : (clock + DAY_MIN - p->card_clock) % DAY_MIN;
    bool used = false; /* live가 이번 주기에 어느 커넥터의 것이 됨 */
    FOR_EACH_CONN(k) {
        /* 버그 신고: 정전 뒤 5분을 기다리다 카드로 멈춘 차는 5분 안이면 카드를 또 대지 않아도 시작을 받는다. */
        const conn_state_t *pc = &p->c[k];
        const bool can_back = pc->back_card != CARD_NONE && s.back_age_ms < BACK_HOLD_MS;
        n[k].start_bind = (live != CARD_NONE || can_back) && n[k].held_user == CARD_NONE && !n[k].expire &&
                          n[k].start_use && plugged_not_full(n[k].car);
        n[k].bind_age_min = live != CARD_NONE ? live_min : minutes_until(pc->back_clock, clock);
        used = used || (n[k].start_bind && live != CARD_NONE);
    }
    const bool by_start = used;
    bool card_bound = false;

    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        conn_state_t *c = &s.c[k];
        const bool sched_free = n[k].held_user == CARD_NONE && !n[k].start_bind && n[k].open &&
                                !n[k].expire && !pc->skip && plugged_not_full(n[k].car) && !n[k].stop;
        const bool owner_bind = sched_free && pc->owner != CARD_NONE &&
                                (!pc->stopped || n[k].at_start);
        const bool card_bind = sched_free && !owner_bind && !pc->stopped && live != CARD_NONE &&
                               !by_start && !card_bound;
        const bool can_back = pc->back_card != CARD_NONE && s.back_age_ms < BACK_HOLD_MS;
        n[k].back_again = can_back && (owner_bind || (n[k].start_bind &&
                                                      (live == CARD_NONE || live == pc->back_card)));
        card_bound = card_bound || card_bind;
        used = used || card_bind || (owner_bind && pc->owner == live);

        /* 고장으로 잠금이 풀린 채 쉬는 충전도 멈춘다. 같은 카드로 인증된 상대가 아직 전기가
         * 통하지 않고 기다리는 중이면 상대의 요청은 그대로 둔다. */
        const bool back_wait = pc->back && s.back_age_ms < BACK_HOLD_MS;
        /* 버그 신고: 정전 뒤 5분을 기다리는 동안 카드를 대며 시작을 함께 누르면 멈추지 않고 계속 기다린다. */
        n[k].card_stop = tap && card == n[k].held_user && (pc->lock || pc->been_on) &&
                         !(back_wait && n[k].start_press);
        if (n[k].card_stop) {
            c->user = CARD_NONE;
        } else if (n[k].held_user != CARD_NONE) {
            c->user = n[k].held_user;
        } else if (n[k].start_bind || card_bind) {
            c->user = live != CARD_NONE ? live : pc->back_card;
        } else {
            c->user = owner_bind ? pc->owner : CARD_NONE;
        }

        if (n[k].car == CAR_NONE || n[k].expire) {
            c->owner = CARD_NONE;
        } else if (c->user != CARD_NONE) {
            c->owner = c->user;
        }
        if (n[k].card_stop && back_wait && plugged_not_full(n[k].car)) {
            c->back_card = card;
            c->back_clock = clock;
        } else if (c->user != CARD_NONE || !plugged_not_full(n[k].car) || s.back_age_ms >= BACK_HOLD_MS) {
            c->back_card = CARD_NONE;
            c->back_clock = 0;
        }
        c->stopped = n[k].card_stop ||
                     (pc->stopped && n[k].car != CAR_NONE && c->user == CARD_NONE);
    }

    /* 대어 둔 카드. 10분이 된 주기까지는 쓸 수 있다. */
    const bool due = !fresh && p->card_age_ms + STEP_MS >= CARD_WAIT_MS;
    const bool keep = live != CARD_NONE && !used && !due;
    s.card_wait = keep ? live : CARD_NONE;
    s.card_age_ms = keep && !fresh ? p->card_age_ms + STEP_MS : 0;
    s.card_clock = !keep ? 0 : fresh ? clock : p->card_clock;
    FOR_EACH_CONN(k) { /* 카드보다 먼저 누른 시작은 쓰지 않는다 */
        n[k].card_ok = !n[k].expire &&
                       (s.c[k].user != CARD_NONE || (keep && (!fresh || n[k].start_press)));
    }

    if (card == CARD_NONE) {
        s.card_msg = MSG_NONE;
    } else if (tap || p->card_msg == MSG_NONE) {
        s.card_msg = registered && (has_free || in_use) ? MSG_ACCEPTED : MSG_REFUSED;
    }

    const bool still_held = card == CARD_NONE && p->card_held != CARD_NONE &&
                            p->card_off_ms + STEP_MS < CARD_OFF_MS;
    s.card_held = still_held ? p->card_held : card;
    s.card_off_ms = still_held ? p->card_off_ms + STEP_MS : 0;
}

/* 우선 충전 버튼 (CHG-118, 119). 걸어 둔 충전이 있는 차에만 걸리고, 충전이 끝나거나 취소되면
 * 풀린다. 다시 누르면 풀리고, 나중에 누른 쪽으로 옮겨 간다. 같은 주기에 누르면 A가 먼저이다.
 * 우선이 걸린 차는 예약 시간 밖이어도 충전하고 태양광에 맞추지 않는다. */
static void decide_prio(const state_t *p, conn_now_t n[CONN_COUNT])
{
    bool take[CONN_COUNT];
    bool keep[CONN_COUNT];

    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const bool press = n[k].prio_btn && !pc->prio_held;
        const bool can = plugged_not_full(n[k].car) && n[k].held_user != CARD_NONE &&
                         !s.c[k].need_reset && !n[k].card_stop && !n[k].stop;
        const bool live = pc->relay || pc->pending || pc->paused || pc->join_left_ms > 0;
        take[k] = press && !pc->prio && can && !pc->stop_held && (live || pc->sched_hold);
        keep[k] = pc->prio && !press && can && live;
    }
    s.c[CONN_A].prio = take[CONN_A] || (keep[CONN_A] && !take[CONN_B]);
    s.c[CONN_B].prio = (take[CONN_B] || keep[CONN_B]) && !take[CONN_A];

    FOR_EACH_CONN(k) {
        s.c[k].prio_held = n[k].prio_btn;
        n[k].closed = n[k].set.on && !n[k].open && !s.c[k].prio;
        n[k].sun_mode = n[k].solar_on && !n[k].open && !s.c[k].prio;
    }
}

/* 두 대가 나눌 때 태양광 때문에 생기는 한 대 몫의 상한. 한쪽만 태양광에 맞추어도 둘에 함께 쓴다.
 * 모자란 채 버티는 동안에도 6A는 준다. */
static int32_t pair_sun_cap(const conn_now_t n[CONN_COUNT], int32_t spare_da)
{
    const bool a = n[CONN_A].sun_mode;
    const bool b = n[CONN_B].sun_mode;
    if (!a && !b) {
        return NO_CAP_DA;
    }
    return max_i32(a && b ? spare_da / 2 : spare_da, MIN_OFFER_DA);
}

/* 집 한도와 충전기 몫 (CHG-039, 040). 이상한 값은 아주 클 수 있어 범위부터 본다. */
static void update_load(const ctrl_in_t *in, const state_t *p, home_t *h)
{
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        s.last_load_da = in->home_load_da;
        s.bad_ms = 0;
    } else {
        s.bad_ms = tick(p->bad_ms, BAD_NEVER_MS);
    }
    /* 버그 신고: 10.0A보다 작은 집 한도는 20A로 본다. */
    h->limit_da = in->home_limit_da < LIMIT_MIN_DA ? LIMIT_FALLBACK_DA : in->home_limit_da;
    h->charger_room_da = h->limit_da - s.last_load_da;
    h->known = s.bad_ms <= BAD_LIMIT_MS;
}

/* 시험 (CHG-142~145, 151). 카드, 예약, 태양광, 우선, 차가 쓰는 전류는 따지지 않는다. 두 커넥터를 함께
 * 시험하려면 충전기 몫이 12A 이상이어야 한다. 모자라면 이어지던 시험이 먼저이고, 같으면 A가 먼저이다. */
static void decide_test(const state_t *p, conn_now_t n[CONN_COUNT], const home_t *h, bool service_on)
{
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const bool empty = n[k].car == CAR_NONE || n[k].car == CAR_FULL;
        const bool busy = pc->relay || pc->pending || pc->paused || pc->join_left_ms > 0 || pc->sched_hold;
        const bool press = n[k].test_btn && !pc->test_held;
        n[k].test_keep = pc->test_on && pc->test_age_ms + STEP_MS < TEST_MS;
        n[k].test_ask = service_on && !n[k].stop_btn && s.c[k].fault == FAULT_NONE && h->known &&
                        (n[k].test_keep || (press && (empty || !busy)));
    }
    const bool b_holds = n[CONN_B].test_ask && n[CONN_B].test_keep && !n[CONN_A].test_keep;
    s.c[CONN_A].test_on = n[CONN_A].test_ask && h->charger_room_da >= (b_holds ? 2 * TEST_DA : TEST_DA);
    s.c[CONN_B].test_on = n[CONN_B].test_ask &&
                          h->charger_room_da >= (s.c[CONN_A].test_on ? 2 * TEST_DA : TEST_DA);

    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        conn_state_t *c = &s.c[k];
        c->test_age_ms = c->test_on && n[k].test_keep ? pc->test_age_ms + STEP_MS : 0;
        c->test_held = n[k].test_btn;
        n[k].stop_test = n[k].stop_btn && (pc->test_on || pc->stop_used);
        c->stop_used = n[k].stop_test;
        n[k].test_busy = c->test_on || n[k].stop_test;
    }
}

/* 충전에 쓸 집의 여유와 태양광 (CHG-033). 시험 전류는 다른 전기 제품처럼 뺀다. */
static void update_room(const ctrl_in_t *in, const state_t *p, home_t *h)
{
    const int32_t test_da = (s.c[CONN_A].test_on ? TEST_DA : 0) + (s.c[CONN_B].test_on ? TEST_DA : 0);
    h->room_da = h->charger_room_da - test_da;
    h->room_ok = h->known && h->room_da >= MIN_OFFER_DA;
    h->spare_da = in->solar_spare_da;
    h->spare_ok = h->spare_da >= MIN_OFFER_DA;
    h->prio_one = s.c[CONN_A].prio != s.c[CONN_B].prio;
    s.even_ms = h->prio_one ? 0 : tick(p->even_ms, EVEN_NEVER_MS); /* CHG-123 */
    h->even_hold = !h->prio_one && s.even_ms <= SETTLE_MS;
}

/* 혼자 충전할 때 태양광 때문에 생기는 상한 (CHG-109). 모자란 채 버티는 동안에도 6A는 준다. */
static int32_t sun_cap(const conn_now_t *n, int32_t spare_da)
{
    return n->sun_mode ? max_i32(spare_da, MIN_OFFER_DA) : NO_CAP_DA;
}

/* 뜨거운 커넥터의 상한 (CHG-103, 104, 106). 뜨거워진 때 주던 전류의 절반이고, 식거나 차가
 * 빠질 때까지 바꾸지 않는다. 뜨거운 채 새로 시작하는 주기에는 아직 상한이 없다. */
static int32_t heat_top(const conn_state_t *p, const conn_state_t *c, int32_t car)
{
    if (!c->hot || car == CAR_NONE) {
        return NO_CAP_DA;
    }
    if (p->hot_cap_da < NO_CAP_DA) {
        return p->hot_cap_da;
    }
    return p->relay ? max_i32(p->offer_da / 2, MIN_OFFER_DA) : NO_CAP_DA;
}

/* 집의 여유와 상대를 빼고 이 커넥터가 받을 수 있는 가장 큰 전류 */
static int32_t cap_of(const state_t *p, const conn_now_t n[CONN_COUNT], const home_t *h, int k)
{
    return min_i32(min_i32(n[k].cable_da, sun_cap(&n[k], h->spare_da)),
                   heat_top(&p->c[k], &s.c[k], n[k].car));
}

/* 충전 중인 상대 옆에 새로 붙는 주기의 상한. 상대가 직전까지 받던 만큼은 비워 둔다. */
static int32_t join_cap(const state_t *p, const home_t *h, int k)
{
    if (p->c[k].relay || !p->c[!k].relay) {
        return NO_CAP_DA;
    }
    return max_i32(h->room_da - p->c[!k].offer_da, MIN_OFFER_DA);
}

/* 두 대가 나눌 때의 몫 (CHG-053, 120, 121). 우선이 있으면 우선 쪽 k가 여유의 3분의 2와 상대가 못
 * 받는 나머지를 받고, 상대는 우선 쪽이 지금 받는 전류의 절반까지 받는다. 절반이 6A보다 적으면
 * 6A이고, 우선 쪽이 더 못 올라가면 남는 여유를 다 받는다. room_ok일 때만 뜻이 있다. */
static void find_shares(const state_t *p, conn_now_t n[CONN_COUNT], const home_t *h)
{
    if (!h->prio_one) {
        const int32_t pair_da = min_i32(min_i32(n[CONN_A].cable_da, n[CONN_B].cable_da),
                                        min_i32(h->room_da / 2, pair_sun_cap(n, h->spare_da)));
        n[CONN_A].share_da = pair_da;
        n[CONN_B].share_da = pair_da;
        return;
    }
    const int k = s.c[CONN_A].prio ? CONN_A : CONN_B;
    const conn_state_t *pc = &p->c[k];
    const int32_t cap_da = cap_of(p, n, h, k);
    const int32_t other_cap_da = cap_of(p, n, h, !k);
    const int32_t top_da = min_i32(cap_da, h->room_da - min_i32(other_cap_da, h->room_da / 3));
    const int32_t now_da = pc->relay ? min_i32(top_da, pc->offer_da) : top_da;
    const int32_t half_da = now_da == cap_da ? NO_CAP_DA : max_i32(now_da / 2, MIN_OFFER_DA);
    const int32_t rest_da = min_i32(min_i32(other_cap_da, h->room_da - top_da), half_da);

    n[k].share_da = min_i32(top_da, join_cap(p, h, k));
    n[!k].share_da = min_i32(rest_da, join_cap(p, h, !k));
}

/* 충전 중인 차의 전류를 막 낮추어 아직 줄이는 중일 수 있음 */
static bool just_lowered(const conn_state_t *p)
{
    return p->relay && p->lower_age_ms + STEP_MS <= LOWER_LIMIT_MS;
}

/* 초과 전류 (CHG-004, 025, 026). 측정값은 직전 주기에 허용한 전류와 견준다.
 * 두 대가 충전 중이고 집 한도까지 넘었으면, 막 낮추었거나 이번 주기에 낮추는 차가 아닌 한
 * 5초를 기다리지 않는다. */
static void find_over_cut(const state_t *p, conn_now_t n[CONN_COUNT], const home_t *h)
{
    const bool both_on = p->c[CONN_A].relay && p->c[CONN_B].relay;
    const bool over_home = s.last_load_da + n[CONN_A].meas_da + n[CONN_B].meas_da > h->limit_da;

    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const bool over_draw = pc->relay && n[k].meas_da > pc->offer_da + OVER_MARGIN_DA;
        s.c[k].over_ms = over_draw ? pc->over_ms + STEP_MS : 0;
        n[k].over_cut = s.c[k].over_ms > OVER_LIMIT_MS ||
                        (over_draw && both_on && over_home && !just_lowered(pc) &&
                         pc->offer_da <= n[k].share_da);
    }
}

/* 이 커넥터만 보고 정할 수 있는 판단: 시작 요청, 취소, 충전을 원하는지 */
static void decide_want(const conn_state_t *p, conn_state_t *c, conn_now_t *n)
{
    const bool has_card = c->user != CARD_NONE;

    /* 버그 신고: 예약된 충전을 기다리던 차의 예약을 끄면 버튼 없이 바로 시작한다. 우선을 걸어도 같다. */
    n->sched_off = p->sched_hold && (!n->set.on || (c->prio && !p->prio)) && !p->stop_held;

    /* 시작 요청: 새로 눌렀거나, 정지로 멈춘 뒤 계속 누른 채 정지를 막 떼었거나, 예약이 꺼지거나 우선이 걸렸다. */
    n->start_req = has_card && !n->stop && !n->over_cut && !n->closed &&
                   (n->start_use || n->sched_off);

    /* 기다림을 취소 (CHG-036, 049). 전기가 통한 적 없이 차례만 기다리던 요청을 정지로 멈춘 것은
     * 들어가지 않아서, 누르고 있던 시작을 정지를 뗄 때 다시 쓸 수 있다. 정전 뒤 처음 이어서 충전하려고
     * 기다리는 차는 시작을 눌러도 취소되지 않는다. */
    n->pre_wait = p->paused || p->join_left_ms > 0;
    n->back_hold = (p->back || n->back_again) && s.back_age_ms < BACK_HOLD_MS; /* CHG-133 */
    n->miss_now = n->at_start && p->need_reset && !p->relay && c->need_reset &&
                  c->fault != FAULT_NONE && has_card;
    n->rest_cancel = n->card_stop || n->miss_now || (p->paused && n->stop) ||
                     (n->pre_wait && p->been_on && n->start_press && !p->back);

    /* 예약으로 저절로 시작 (CHG-064) */
    n->auto_start = has_card && n->open && n->car == CAR_REQUEST && !p->skip && !n->stop &&
                    !p->stop_held && !n->over_cut && !n->rest_cancel;

    n->want = n->car == CAR_REQUEST && !n->stop && !n->over_cut && !n->rest_cancel && !n->expire && !n->closed &&
              (n->start_req || n->auto_start || p->relay || p->pending || n->pre_wait);

    /* 다 찼던 차는 다시 시작한 때부터 10분을 센다 (CHG-071). 기다리는 동안 쉬게 되어도 이어서 센다.
     * auto_start는 주기마다 참일 수 있으므로 이미 세고 있으면 다시 시작하지 않는다. */
    const bool restart = n->start_req || (n->auto_start && p->refill_left_ms == 0);
    if (restart && !n->pre_wait && p->been_full) {
        c->refill_left_ms = REFILL_MS;
    } else {
        c->refill_left_ms = p->refill_left_ms > STEP_MS ? p->refill_left_ms - STEP_MS : 0;
    }
}

/* 1시간 안에 세 번째로 쉰 때부터는 5분도 지나야 잇는다. */
static bool long_rest_done(const conn_state_t *p)
{
    return !p->long_rest || p->pause_age_ms + STEP_MS >= LONG_REST_MS;
}

/* 태양광에 맞추거나 우선이 걸린 커넥터가 충전하려고 함. 쉬던 중이면 이을 만큼 기다렸는지도 본다.
 * 상대가 양보할지 정하는 데 쓰므로 room_ms를 새로 구하기 전에 직전 값으로 판단한다. */
static bool candidate(const conn_state_t *p, const conn_state_t *c, const conn_now_t *n, bool room_ok)
{
    const bool rested = room_ok && p->room_ms + STEP_MS >= ROOM_HOLD_MS &&
                        (c->prio || c->sun_ms >= SUN_HOLD_MS) && long_rest_done(p);
    return n->want && c->fault == FAULT_NONE && !n->back_hold && !n->test_busy && (!p->paused || rested);
}

/* 남는 태양광과 양보 (CHG-110~113, 122), 충전할 수 있는지. 두 대가 모두 태양광에 맞추는데 두 대에 필요한 만큼
 * 남지 않으면 충전 중이던 쪽이, 같으면 A가 쓴다. */
static void decide_ready(const state_t *p, conn_now_t n[CONN_COUNT], const home_t *h)
{
    const bool sun_both = n[CONN_A].sun_mode && n[CONN_B].sun_mode;
    const bool spare_two = h->spare_da >= min_i32(h->room_da, PAIR_ROOM_DA);
    bool cand[CONN_COUNT];

    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        conn_state_t *c = &s.c[k];
        const bool other_uses = p->c[!k].relay && n[!k].want && s.c[!k].fault == FAULT_NONE;
        const bool a_first = k == CONN_B && !pc->relay && cand[CONN_A]; /* A를 먼저 구했다 */
        const bool rival = sun_both && (other_uses || a_first);

        n[k].sun_enough = h->spare_ok && (!rival || spare_two);
        c->sun_ms = pc->paused && n[k].sun_enough ? tick(pc->sun_ms, SUN_HOLD_MS) : 0;
        const bool lack = pc->relay && n[k].sun_mode && !n[k].sun_enough;
        n[k].short_now_ms = lack ? tick(pc->short_ms, SHORT_OVER_MS) : pc->short_ms;
        cand[k] = candidate(pc, c, &n[k], h->room_ok);
    }

    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        conn_state_t *c = &s.c[k];
        /* 두 대의 10분이 같은 주기에 다 되면 A만 남긴다. */
        const bool b_ends = k == CONN_A && h->spare_ok && n[CONN_B].short_now_ms > SHORT_LIMIT_MS;
        const bool sun_ok = !n[k].sun_mode || n[k].sun_enough ||
                            (pc->relay && (n[k].short_now_ms <= SHORT_LIMIT_MS || b_ends));

        /* 다 찼던 상대가 10분을 기다리는 동안에는 충전하던 쪽이 양보하지 않는다. */
        n[k].yield = !c->prio && !n[k].sun_mode && h->room_ok && h->room_da < PAIR_ROOM_DA && h->spare_ok &&
                     n[!k].sun_mode && cand[!k] &&
                     (p->c[!k].relay || s.c[!k].refill_left_ms == 0 || !pc->relay);
        /* 우선 쪽에 두 배를 주면서 이쪽에 6A를 줄 수 없고, 우선 쪽이 다 받고 남는 것도 6A가 안 됨 */
        n[k].give = s.c[!k].prio && !c->prio && cand[!k] && h->room_ok &&
                    h->room_da < min_i32(PRIO_ROOM_DA, cap_of(p, n, h, !k) + MIN_OFFER_DA);
        const bool gives_way = n[k].yield || n[k].give;
        n[k].go_ok = h->room_ok && c->fault == FAULT_NONE && sun_ok && !gives_way &&
                     !n[k].back_hold && !n[k].test_busy;

        /* 쉬던 충전을 이을 기준 (CHG-035, 041, 042, 049). 여유는 고장 중에도 센다. */
        c->room_ms = pc->paused && h->room_ok && !gives_way ? tick(pc->room_ms, ROOM_HOLD_MS) : 0;
        const bool rest_done = c->room_ms >= ROOM_HOLD_MS && long_rest_done(pc) &&
                               (!n[k].sun_mode || c->sun_ms >= SUN_HOLD_MS);

        n[k].ready = n[k].want && n[k].go_ok && (!pc->paused || rest_done);
        n[k].stay = n[k].ready && pc->relay;
    }
}

/* 정전 뒤 이어서 붙는 두 대 가운데 B가 먼저임 (CHG-140): 우선이 걸린 쪽, 예약이 켜진 쪽, 원래 예약 끝
 * 시각이 지금부터 먼저 오는 쪽 차례로 보고, 같으면 A가 먼저이다. */
static bool b_first(const conn_now_t n[CONN_COUNT])
{
    const sched_t *a = &n[CONN_A].set;
    const sched_t *b = &n[CONN_B].set;
    if (s.c[CONN_A].prio || s.c[CONN_B].prio) {
        return s.c[CONN_B].prio;
    }
    return b->on && (!a->on || minutes_until(s.clock_held, b->end_min) < minutes_until(s.clock_held, a->end_min));
}

/* 붙을 차례 (CHG-054~059, 068, 069, 131). 충전 중인 상대의 전류를 먼저 낮추고 1초 뒤에 붙인다.
 * 다 찼던 차는 상대가 충전을 이어 가는 동안 10분을 기다리고, 둘이 같은 주기에 버튼이나
 * 예약(켜짐이나 꺼짐)으로 새로 시작하면 여유와 관계없이 A가 바로, B가 30초 뒤에 붙는다.
 * 정전 뒤 이어서 붙는 두 대는 1분 간격을 둔다. 우선이 걸린 차는 이 1분을 빼고 어느 차례이든
 * 1초까지만 기다린다. */
static void decide_join(const state_t *p, conn_now_t n[CONN_COUNT], const home_t *h)
{
    const conn_state_t *pa = &p->c[CONN_A];
    const conn_state_t *pb = &p->c[CONN_B];
    const bool both_ready = n[CONN_A].ready && n[CONN_B].ready;
    const bool join_late = both_ready && h->room_da >= PAIR_ROOM_DA && pa->paused && pb->paused;
    const bool join_press = both_ready && starts_new(&n[CONN_A]) && starts_new(&n[CONN_B]) &&
                            !pa->relay && !pb->relay && !n[CONN_A].pre_wait && !n[CONN_B].pre_wait;
    const int32_t gap_ms = max_i32(p->gap_left_ms - STEP_MS, 0);
    bool new_here[CONN_COUNT];
    bool refill[CONN_COUNT]; /* 다 찼던 차가 충전 중이거나 곧 이을 상대에 끼어듦 */
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const conn_state_t *po = &p->c[!k];
        const bool other_resumes = n[!k].ready && po->paused && po->been_on;
        new_here[k] = n[k].ready && !pc->relay && pc->join_left_ms == 0;
        refill[k] = new_here[k] && s.c[k].refill_left_ms > 0 && (n[!k].stay || other_resumes);
    }
    const bool back_both = pa->back && pb->back && new_here[CONN_A] && new_here[CONN_B] &&
                           !refill[CONN_A] && !refill[CONN_B];
    const int first = b_first(n) ? CONN_B : CONN_A;

    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const conn_state_t *po = &p->c[!k]; /* 상대 커넥터 */
        const bool other_stays = n[!k].stay;
        const bool join_back = pc->back && new_here[k] && !refill[k] &&
                               (back_both ? k != first : n[!k].ready && !refill[!k] && gap_ms > 0);
        const bool join_new = refill[k] ||
                              (new_here[k] && other_stays &&
                               (po->offer_da > n[!k].share_da || just_lowered(po)));
        const bool join_keep = n[k].ready && pc->join_left_ms > STEP_MS && other_stays;
        const bool after_a = k == CONN_B && !n[CONN_A].join_hold; /* A를 먼저 구했다 */

        int32_t left_ms = 0;
        if (join_back) {
            left_ms = back_both ? BACK_GAP_MS : max_i32(gap_ms, JOIN_MS);
        } else if (join_new) {
            left_ms = s.c[k].refill_left_ms > JOIN_MS ? s.c[k].refill_left_ms : JOIN_MS;
        } else if (after_a && (join_late || join_press)) {
            left_ms = join_late ? JOIN_LATE_MS : JOIN_PRESS_MS;
            s.c[k].refill_left_ms = 0; /* 충전 중인 상대에 끼어드는 것이 아니다 */
        } else if (join_keep) {
            left_ms = pc->join_left_ms - STEP_MS;
        }
        if (s.c[k].prio && !join_back && !(join_keep && pc->back)) {
            left_ms = min_i32(left_ms, PRIO_JOIN_MS);
        }
        s.c[k].join_left_ms = left_ms;
        n[k].join_hold = left_ms > 0;
    }
}

/* 릴레이와 쉼과 잠금 (CHG-001, 003~006, 017, 018, 033~036, 047~049, 063, 082~086, 093, 094).
 * 태양광이 모자라거나 양보하거나 시험하거나 고장이 나면 집의 여유가 없을 때처럼 쉬지만, 고장이면
 * 잠금은 푼다. */
static void decide_relay(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    c->relay = n->ready && !n->join_hold;
    c->paused = (n->want && !n->ready) ||
                (n->pre_wait && n->car == CAR_NOT_READY && !n->stop && !n->rest_cancel &&
                 !n->expire && !n->closed);
    c->lock = n->car != CAR_NONE && !n->card_stop && c->fault == FAULT_NONE &&
              (c->relay || p->lock);
    c->been_on = c->relay || ((c->paused || n->join_hold) && p->been_on);
}

/* 정전 뒤 이어서 막 붙은 때부터 1분을 셈 (CHG-130) */
static void update_gap(const state_t *p)
{
    const bool back_on = (p->c[CONN_A].back && s.c[CONN_A].relay) || (p->c[CONN_B].back && s.c[CONN_B].relay);
    s.gap_left_ms = back_on ? BACK_GAP_MS : max_i32(p->gap_left_ms - STEP_MS, 0);
}

/* 허용 전류 (CHG-007~009, 037, 050, 053, 060~062, 107, 120, 121). 내릴 때는 바로, 충전 중 올릴
 * 때는 천천히. 우선이 없이 나눌 때는 둘이 늘 같도록, 충전 중이던 쪽 모두의 빠르기를 함께 지킨다.
 * 다만 뜨거워서 덜 받는 쪽은 상대의 빠르기를 늦추지 않고 혼자 낮추고 되돌린다. */
static void decide_offer(const state_t *p, const conn_now_t n[CONN_COUNT], const home_t *h)
{
    /* 한쪽이 1초 안에 붙을 차례이면 이미 나누는 것으로 본다. */
    bool sharing = true;
    int32_t pair_da = n[CONN_A].share_da; /* 우선이 없으면 둘의 몫이 같다 */
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const int32_t left_ms = s.c[k].join_left_ms;
        sharing = sharing && (s.c[k].relay || (left_ms > 0 && left_ms <= JOIN_MS));
        if (pc->relay && !pc->heat_low) {
            /* 우선이 막 풀렸으면 상대가 줄일 때까지 올리지 않는다. 6A 미만에서는 올린다. */
            const bool hold = h->even_hold && pc->offer_da >= MIN_OFFER_DA;
            pair_da = min_i32(pair_da, pc->offer_da + (hold ? 0 : RAMP_DA));
        }
        if (h->even_hold && left_ms == 0) {
            pair_da = min_i32(pair_da, join_cap(p, h, k));
        }
    }
    const bool prio_split = sharing && h->prio_one;
    const bool both_were_on = p->c[CONN_A].relay && p->c[CONN_B].relay;

    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const conn_state_t *po = &p->c[!k]; /* 상대 커넥터 */
        conn_state_t *c = &s.c[k];
        /* 뜨겁지 않다면 허용할 전류. 우선으로 나눌 때는 몫에 온도 상한이 이미 들어 있다. */
        const int32_t level_da = prio_split ? n[k].share_da
                                 : sharing  ? pair_da
                                            : min_i32(min_i32(n[k].cable_da, h->room_da),
                                                      sun_cap(&n[k], h->spare_da));

        c->hot_cap_da = heat_top(pc, c, n[k].car);
        if (c->relay && !pc->relay && c->hot && c->hot_cap_da == NO_CAP_DA) {
            c->hot_cap_da = max_i32(level_da / 2, MIN_OFFER_DA); /* 뜨거운 채 새로 시작 (CHG-105) */
        }
        c->offer_da = 0;
        c->lower_age_ms = LOWER_NEVER_MS;
        c->heat_low = false;
        if (!c->relay) {
            continue;
        }
        c->offer_da = min_i32(level_da, c->hot_cap_da);
        if (pc->relay) {
            /* 상대를 낮추는 주기부터 1초 동안은 상대의 차가 아직 줄이는 중일 수 있어 올리지 않는다. */
            const bool hold_up = prio_split && both_were_on && pc->offer_da >= MIN_OFFER_DA &&
                                 (po->offer_da > n[!k].share_da ||
                                  po->lower_age_ms + STEP_MS < SETTLE_MS);
            c->offer_da = min_i32(c->offer_da, pc->offer_da + (hold_up ? 0 : RAMP_DA));
            c->lower_age_ms = c->offer_da < pc->offer_da ? 0
                                                         : tick(pc->lower_age_ms, LOWER_NEVER_MS);
        }
        const bool at_hot_cap = c->offer_da == c->hot_cap_da;
        c->heat_low = (c->offer_da < level_da && (at_hot_cap || pc->heat_low)) ||
                      (prio_split && c->hot && at_hot_cap);
    }
}

/* 1시간 안에 충전하다가 여유가 없어 쉰 횟수 (CHG-043~046, 051). 태양광 차나 우선이 걸린 차에
 * 양보한 것은 세고,
 * 고장이나 자기의 태양광만으로 쉰 것은 세지 않는다. */
static void count_rests(const conn_state_t *p, conn_state_t *c, const conn_now_t *n, bool room_ok)
{
    const bool charge_rest = c->paused && p->relay && (!room_ok || n->yield || n->give);
    if (n->car == CAR_NONE) {
        c->pause_age_ms = REST_NEVER_MS;
        c->prev_pause_age_ms = REST_NEVER_MS;
    } else if (charge_rest) {
        c->pause_age_ms = 0;
        c->prev_pause_age_ms = tick(p->pause_age_ms, REST_NEVER_MS);
    } else {
        c->pause_age_ms = tick(p->pause_age_ms, REST_NEVER_MS);
        c->prev_pause_age_ms = tick(p->prev_pause_age_ms, REST_NEVER_MS);
    }
    c->long_rest = charge_rest ? p->prev_pause_age_ms + STEP_MS <= REST_WINDOW_MS
                               : c->paused && p->paused && p->long_rest;
}

/* 버튼과 시작 요청에 관해 다음 주기까지 기억할 값 */
static void remember_buttons(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    const bool not_ready = n->car == CAR_NOT_READY;
    const bool plugged = plugged_not_full(n->car);

    /* 정지 버튼이 아닌 까닭으로 이번 주기에 끝났는지. 정지가 함께 눌려 있어도 같다. */
    const bool wait_due = p->pending && p->wait_ms + STEP_MS >= WAIT_LIMIT_MS;
    const bool cut_other = n->over_cut || (not_ready && p->relay && !n->start_req);
    const bool ended_other = cut_other || n->closed || (not_ready && wait_due && !n->start_req);

    /* 준비되지 않은 차의 시작 요청 기억 (CHG-003, 020~024) */
    c->pending = not_ready && !n->stop && !n->card_stop && !n->expire && !n->closed &&
                 !n->pre_wait &&
                 (n->start_req || (p->pending && !wait_due));
    c->wait_ms = (c->pending && !n->start_req) ? p->wait_ms + STEP_MS : 0;

    /* 누르고 있는 시작을 정지를 떼는 순간 쓸 수 있는지 (CHG-028, 029) */
    const bool usable_press = n->start_press && !(n->stop && p->need_press);
    c->hold_live = n->start && plugged && n->card_ok && !ended_other && !n->rest_cancel &&
                   (usable_press || p->hold_live);

    /* 새로 눌러야 하는 상태 (CHG-030~032) */
    if (cut_other) {
        c->need_press = true;
    } else if (n->start_req || n->auto_start || !plugged) {
        c->need_press = false;
    }

    /* 다 찼던 차인지와, 기다림이 끝나면 지우는 10분 (CHG-070, 071) */
    c->been_full = n->car == CAR_FULL || (p->been_full && n->car != CAR_NONE && !c->relay);
    if (!c->pending && !c->paused && !n->join_hold) {
        c->refill_left_ms = 0;
    }

    c->start_held = n->start; /* CHG-002 */
    c->stop_held = n->stop;   /* CHG-019 */
}

/* 저절로 시작하지 않을지 기억함 (CHG-065~067, 072, 073) */
static void remember_skip(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    /* 카드를 댄 적이 없는 차에는 건너뛸 예약이 없다. */
    const bool known = c->user != CARD_NONE || p->owner != CARD_NONE;
    /* 예약 시간 안에서 충전이 끝날 까닭. 충전 중이 아니었어도 정지는 그 밤을 건너뛰게 한다. */
    const bool ended = c->stopped ||
                       (known && (n->stop || n->over_cut || n->rest_cancel || n->car == CAR_FULL ||
                                  (n->car == CAR_NOT_READY && p->relay)));

    if (!n->sched || n->car == CAR_NONE) {
        c->skip = false;
    } else if (n->open) {
        c->skip = p->skip || ended;
    } else if (known && n->stop && !p->stop_held) {
        c->skip = true;   /* 시작 시각을 기다리는 동안 누른 정지: 한 번 건너뜀 */
    } else if (p->was_open || (n->start_press && !n->stop)) {
        c->skip = false;  /* 예약 시간이 막 끝났거나, 시작을 눌러 건너뛰기를 되돌림 */
    }
    c->was_open = n->open;
}

/* 리셋을 기다리다 지난 예약 시간: 시작을 누를 때까지 카드 인증을 이어 간다 (CHG-108) */
static void remember_missed(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    c->missed = n->miss_now || (p->missed && n->open && plugged_not_full(n->car) &&
                                c->user != CARD_NONE && !c->relay && !n->stop);
}

/* 태양광 때문에 다음 주기까지 기억할 값 (CHG-111, 114~117) */
static void remember_sun(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    c->short_ms = c->been_on ? n->short_now_ms : 0;

    const bool sun_wait = n->sun_mode && (!n->sun_enough || (p->paused && c->sun_ms < SUN_HOLD_MS));
    c->sun_only = (n->start_bind || p->sun_only) && c->user != CARD_NONE && !c->been_on &&
                  n->solar_on && !c->prio && !n->set.on &&
                  (c->pending || n->join_hold || (c->paused && sun_wait));
    if (!c->sun_only) {
        c->auth_age_min = 0;
    } else {
        c->auth_age_min = n->start_bind ? n->bind_age_min
                                        : min_i32(p->auth_age_min + n->clock_step_min, DAY_MIN);
    }
}

/* 정전 뒤 이어서 충전하려고 아직 기다리는지 (CHG-129). 한 번이라도 다시 충전하면 끝난다.
 * 예약 시각을 기다리는 차는 5분이 지나면 여느 예약으로 본다. */
static void remember_back(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    c->back = (p->back || n->back_again) && !c->relay && c->user != CARD_NONE &&
              (c->pending || c->paused || c->join_left_ms > 0 ||
               (c->sched_hold && s.back_age_ms < BACK_HOLD_MS));
}

/* 예약된 충전을 기다리거나 충전 없이 잠겨 있어 기다리는 중을 보일 수 있는 차인지 (CHG-013~015, 027).
 * 완료를 보이던 차는 준비 안 됨이 되어도 완료를 유지한다. */
static bool may_wait(const conn_state_t *p, const conn_state_t *c, const conn_now_t *n)
{
    return !c->relay &&
           (n->car == CAR_REQUEST || (n->car == CAR_NOT_READY && p->lamp != LAMP_DONE));
}

/* 충전에 시험까지 넣은 실제 출력 (CHG-146~148) */
static int32_t relay_out(const conn_state_t *c)
{
    return c->relay || c->test_on ? 1 : 0;
}

static int32_t offer_out(const conn_state_t *c)
{
    return c->test_on ? TEST_DA : c->offer_da;
}

/* 빈 커넥터와 다 찬 차의 표시는 시험 중에도 그대로 둔다. */
static int32_t lamp_out(const conn_state_t *c)
{
    const bool shows_test = c->test_on && (c->lamp == LAMP_PLUGGED || c->lamp == LAMP_WAITING);
    return shows_test ? LAMP_CHARGING : c->lamp;
}

/* 서로의 이번 주기 값을 쓰므로, 한 커넥터를 끝까지 구하지 않고 단계마다 둘을 나란히 구한다. */
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_now_t n[CONN_COUNT] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop_btn = in->stop_btn_a != 0,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da,
          .leak = in->leak_a != 0, .temp_dc = in->temp_a_dc, .solar_on = in->solar_on_a != 0,
          .prio_btn = in->prio_btn_a != 0, .test_btn = in->test_btn_a != 0,
          .set = { in->sched_on_a != 0, in->sched_start_a_min, in->sched_end_a_min } },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop_btn = in->stop_btn_b != 0,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da,
          .leak = in->leak_b != 0, .temp_dc = in->temp_b_dc, .solar_on = in->solar_on_b != 0,
          .prio_btn = in->prio_btn_b != 0, .test_btn = in->test_btn_b != 0,
          .set = { in->sched_on_b != 0, in->sched_start_b_min, in->sched_end_b_min } },
    };

    /* 전원이 들어온 뒤 첫 주기이면 정전 직전의 기록으로 직전 주기의 값을 채운다. */
    const bool first = s.back_age_ms < 0;
    const bool restored = first && in->saved_ok != 0;
    if (restored) {
        restore_all(in, n);
    }
    const state_t p = s; /* 직전 주기의 값 */
    s.back_age_ms = tick(p.back_age_ms, BACK_MAX_MS); /* CHG-128 */

    FOR_EACH_CONN(k) {
        /* 시각이 직전보다 이르면 자정을 넘긴 것으로 본다. */
        n[k].clock_step_min = minutes_until(p.clock_held, in->clock_min);
        /* 정전이 하루를 넘겼을 수 있어, 첫 주기에는 시각이 아니라 정전 시간으로 본다. */
        const bool was_in = restored ? same_slot(&n[k].set, p.clock_held, in->outage_min)
                                     : sched_window(&n[k].set, p.clock_held);
        find_window(&p.c[k], &s.c[k], &n[k], in->clock_min, was_in, first);
    }
    s.clock_held = in->clock_min; /* CHG-092 */
    const bool service_on = in->service_key != 0; /* CHG-141 */
    const bool reset_press = service_on && in->reset_btn != 0 && !p.reset_held;
    s.reset_held = in->reset_btn != 0; /* CHG-101 */
    FOR_EACH_CONN(k) {
        update_fault(&p.c[k], &s.c[k], &n[k], reset_press);
    }
    home_t home;
    update_load(in, &p, &home);
    decide_test(&p, n, &home, service_on);
    FOR_EACH_CONN(k) {
        read_buttons(&p.c[k], &n[k]);
    }
    bind_cards(&p, n, in->card_id);
    decide_prio(&p, n);

    update_room(in, &p, &home);
    find_shares(&p, n, &home);
    find_over_cut(&p, n, &home);
    FOR_EACH_CONN(k) {
        decide_want(&p.c[k], &s.c[k], &n[k]);
    }
    decide_ready(&p, n, &home);
    decide_join(&p, n, &home);
    FOR_EACH_CONN(k) {
        decide_relay(&p.c[k], &s.c[k], &n[k]);
    }
    update_gap(&p);
    decide_offer(&p, n, &home);
    FOR_EACH_CONN(k) {
        conn_state_t *c = &s.c[k];
        count_rests(&p.c[k], c, &n[k], home.room_ok);
        remember_buttons(&p.c[k], c, &n[k]);
        remember_skip(&p.c[k], c, &n[k]);
        remember_missed(&p.c[k], c, &n[k]);
        remember_sun(&p.c[k], c, &n[k]);
        const bool can_wait = may_wait(&p.c[k], c, &n[k]);
        c->sched_hold = can_wait && n[k].sched && !c->skip &&
                        (c->user != CARD_NONE || c->owner != CARD_NONE); /* CHG-089 */
        remember_back(&p.c[k], c, &n[k]);
        const bool waiting = c->pending || c->paused || n[k].join_hold || c->sched_hold ||
                             (can_wait && c->lock);
        c->lamp = lamp_for(n[k].car, c->relay, waiting, p.c[k].lamp);
    }

    out->relay_a = relay_out(&s.c[CONN_A]);
    out->offer_a_da = offer_out(&s.c[CONN_A]);
    out->lamp_a = lamp_out(&s.c[CONN_A]);
    out->relay_b = relay_out(&s.c[CONN_B]);
    out->offer_b_da = offer_out(&s.c[CONN_B]);
    out->lamp_b = lamp_out(&s.c[CONN_B]);
    out->card_msg = s.card_msg;
    out->lock_a = s.c[CONN_A].lock ? 1 : 0;
    out->user_a = s.c[CONN_A].user;
    out->lock_b = s.c[CONN_B].lock ? 1 : 0;
    out->user_b = s.c[CONN_B].user;
    out->fault_a = s.c[CONN_A].fault;
    out->need_reset_a = s.c[CONN_A].need_reset ? 1 : 0;
    out->fault_b = s.c[CONN_B].fault;
    out->need_reset_b = s.c[CONN_B].need_reset ? 1 : 0;
    out->prio_a = s.c[CONN_A].prio ? 1 : 0;
    out->prio_b = s.c[CONN_B].prio ? 1 : 0;
    out->service_on = service_on ? 1 : 0;
    out->test_on_a = s.c[CONN_A].test_on ? 1 : 0;
    out->test_on_b = s.c[CONN_B].test_on ? 1 : 0;
}
