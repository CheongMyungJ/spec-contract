#include "controller.h"

/* 충전 제어기. 절 번호는 requirements.md의 절이다. 전류 단위는 0.1A, 1주기는 100ms.
 * bugs/3.md의 신고 1~3번은 requirements.md보다 우선한다 (아래에서 "신고 3-n").
 * 요청 4(예약)를 구현한 뒤 받은 신고 두 건도 우선한다 (아래에서 "신고 4-n"):
 *   4-1 예약 시각을 기다리는 차를 정지하면 다음 예약 시간 한 번을 건너뛴다.
 *   4-2 예약 시각을 기다리던 차의 예약을 끄면 시작 버튼 없이 바로 충전한다.
 * bugs/5.md의 신고도 우선한다 (아래에서 "신고 5-1"): 카드 두 장을 대고 두 시작 버튼을 같은 순간에
 *   누르면 둘 다 인증되어 A는 바로, B는 30초 뒤에 시작한다.
 * 요청 5: 등록된 카드로 인증한 차만 충전하고, 충전하면 잠그며, 잠긴 동안은 그 카드로만 멈추고 푼다.
 * 요청 6: 누설이나 과열이면 끊고 잠금을 풀며, 원인이 없어지고 1분 뒤 이어 간다. 충전 중 세 번째 고장은
 *   리셋을 기다린다. 80도를 넘으면 그 커넥터만 전류를 절반으로 낮춘다.
 * 요청 7: 태양광 적용인 차에는 남는 태양광까지만 준다. 충전하다 모자라면 한 충전에 합계 10분까지 6A로
 *   보태고, 그 뒤에는 그 차만 쉰다. 예약 시간 안에서는 태양광 모드가 꺼진 것과 같다.
 * 요청 7을 구현한 뒤 받은 신고 두 건도 requirements.md보다 우선한다 (아래에서 "신고 7-n"):
 *   7-1 해가 모자라 한 번도 충전하지 못한 채 clock_min으로 24시간이 지나면 인증이 없어진다.
 *   7-2 집 여유가 두 대에 6A씩 줄 만큼이 안 되고 한쪽만 태양광 충분이면, 그쪽이 다 받고 일반 차는 쉰다.
 * 요청 8: 충전을 걸어 둔 차에 우선을 건다. 우선인 차는 예약과 태양광 설정이 없는 것과 같고, 함께 충전할 때
 *   다른 쪽의 두 배 이상을 받는다. 둘 다 6A 이상으로 그렇게 나눌 수 없으면 다른 쪽이 쉰다.
 * 요청 9: 정전 직전의 기록이 있으면 하던 충전과 기다림을 카드 없이 이어 간다. 전원이 들어온 뒤 5분을
 *   기다리고, 두 대면 1분 간격을 둔다. 충전하던 차의 예약 끝 시각은 정전된 만큼 늦춘다.
 * 요청 10: 정비 열쇠를 돌린 동안 시험 버튼을 누르면 쉬고 있는 커넥터에 6A를 2분 내보낸다. 시험은 충전 상태와
 *   따로 두며, 시험 전류는 옆 차가 쓸 집 여유에서 먼저 뺀다. 리셋 버튼은 정비 모드에서만 듣는다. */

#define CONNECTORS         2   /* 0이 A, 1이 B */

#define CABLE_MIN_DA      60
#define CABLE_MAX_DA     320
#define ROOM_MIN_DA       60   /* 집 여유가 이보다 작으면 쉰다 (나누는 커넥터 수와 관계없음) */
#define OVER_MARGIN_DA    10   /* 정확히 이만큼 많은 것까지는 허용 */
#define OVER_MAX_CYCLES   50   /* 5초. 이를 넘는 주기에 끊는다 */
#define LOWERED_CYCLES    50   /* 5초. 전류를 낮춘 뒤 이때까지는 바로 끊지 않는다 */
#define MEAS_MAX_DA      400   /* 측정값의 합을 볼 때만 이 범위로 자른다 */
#define WAIT_CYCLES      600   /* 60초 */
#define JOIN_CYCLES       10   /* 1초. 하던 쪽을 낮추고 새 쪽을 붙이기까지 */
#define REST_STAGGER_CYCLES 100  /* 10초. 함께 쉬던 둘이 같이 붙을 차례가 되면 뒤쪽이 더 기다린다 (신고 3-1) */
#define START_STAGGER_CYCLES 300 /* 30초. 같은 순간에 시작을 누르면 B가 더 기다린다 (신고 3-2) */
#define CUT_IN_CYCLES   6000   /* 10분. 다 찼던 차가 충전 중인 다른 쪽에 끼어들기까지 (신고 3-3) */
#define ROOM_CYCLES      100   /* 10초. 쉬다가 다시 시작하려면 여유가 이만큼 이어져야 한다 */
#define REST_WINDOW_CYCLES 36000 /* 1시간. 이 안에 세 번째로 쉬면 길게 쉰다 */
#define LONG_REST_CYCLES  3000 /* 5분. 길게 쉴 때 쉬기 시작한 때부터 지나야 하는 시간 */
#define RAMP_DA            1   /* 한 주기에 올리는 폭 (1초에 1.0A) */

#define MINUTE_MAX      1439   /* 시각 값의 범위는 0~1439 */

#define DAY_MINUTES     1440u  /* 24시간 (신고 7-1) */

#define LIMIT_MIN_DA     100
#define LIMIT_MAX_DA    1000
#define LIMIT_DEFAULT_DA 200   /* 한도 값이 범위 밖일 때 */
#define LOAD_MAX_DA     1000
#define LOAD_HOLD_CYCLES 600   /* 60초. 사용량이 비정상일 때 마지막 정상값을 쓰는 기간 */

#define CARD_MAX          50   /* 등록된 카드는 1~50 */
#define CARD_HOLD_CYCLES 6000  /* 10분. 댄 주기를 0번째로 세어 이 주기부터 쓸 수 없다 */
#define MSG_MIN_CYCLES    30   /* 3초. 카드를 바로 떼어도 안내를 내는 시간 */

#define SOLAR_MAX_DA     500   /* 남는 태양광이 이 범위를 벗어나면 0으로 본다 */
#define SOLAR_MIN_DA      60   /* 태양광으로 충전하는 데 필요한 양. 모자라도 이만큼은 보태어 준다 */
#define SOLAR_PAIR_DA    120   /* 태양광 적용인 차 두 대에 필요한 양 */
#define PAIR_ROOM_DA     120   /* 집 여유가 이보다 작으면 두 대에 6A씩 줄 수 없다 (신고 7-2) */
#define PRIO_ROOM_DA     180   /* 집 여유가 이만큼이면 우선인 쪽에 12A, 다른 쪽에 6A를 줄 수 있다 */
#define PRIO_OTHER_MIN_DA 60   /* 우선인 쪽과 함께 충전하는 다른 쪽에 적어도 이만큼은 준다 */
#define BOOST_CYCLES    6000   /* 10분. 한 충전에서 사 온 전기를 보탤 수 있는 시간의 합계 */
#define SOLAR_CYCLES     600   /* 60초. 쉬다가 다시 시작하려면 태양광 충분이 이만큼 이어져야 한다 */

#define TEMP_MIN_DC     (-400)
#define TEMP_MAX_DC     1500
#define TEMP_FAULT_DC    900   /* 이보다 크면 과열 고장 */
#define TEMP_HOT_DC      800   /* 이보다 크면 감속 */
#define TEMP_COOL_DC     750   /* 이보다 작으면 감속을 끝낸다 */
#define HEALTHY_CYCLES   600   /* 1분. 원인이 없어진 주기를 0번째로 세어 이 주기에 고장 표시를 끈다 */
#define FAULTS_MAX         3   /* 이 차를 충전하는 중에 난 고장이 이만큼이면 리셋을 기다린다 */
#define DERATE_MIN_DA     60   /* 감속 상한은 이보다 작아지지 않는다 */

#define RETURN_CYCLES   3000   /* 5분. 첫 주기를 0번째로 세어 이 주기부터 이어서 충전한다 */
#define RETURN_GAP_CYCLES 600  /* 1분. 이어 가는 두 대가 붙는 간격 */
#define OUTAGE_MAX_MIN 10000   /* 정전된 시간이 이 범위를 벗어나면 모르는 것으로 본다 */

#define TEST_DA           60   /* 시험 전류 (요청 10) */
#define TEST_CYCLES     1200   /* 2분. 시험을 시작한 주기를 0번째로 세어 이 주기에 끝낸다 */

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_WAIT = 4 };
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_HEAT = 2 };

/* 4절의 상태. ST_WAITING까지는 값이 표시등 값과 같다. */
typedef enum {
    ST_EMPTY = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,  /* 차 기다림: 차의 준비를 기다린다 (60초까지) */
    ST_SCHED_WAIT,   /* 예약 기다림: 예약이 켜져 있고 예약 시간 밖이다 */
    ST_RESTING,      /* 여유 기다림: 집 여유가 생기기를 기다린다 (제한 없음) */
    ST_JOINING,      /* 붙이기 기다림: 순서를 기다리고, 마지막 1초는 다른 쪽을 낮춘 채 기다린다 */
    ST_FAULT_HOLD,   /* 고장 쉼: 하던 충전이나 기다림을 고장이 끝나면 이어 간다. 고장 표시 중에만 있다 */
    ST_RETURN,       /* 복귀 대기: 정전 전의 충전이나 기다림을 이어 가려고 기다린다 */
    ST_READY         /* 붙을 차례: 5절 1단계의 중간 결과. 2단계 뒤에는 남지 않는다 */
} state_t;

/* 예약 시간 판정 (3절) */
typedef enum {
    WINDOW_OUT = 0,
    WINDOW_IN,
    WINDOW_UNKNOWN   /* 시각이나 예약 값이 비정상. 충전하지 않지만 예약 대기는 지우지 않는다 */
} window_t;

/* 쉼이 시작된 까닭 (5절 "쉬기"). 도중에 바뀌어도 시작할 때의 것으로 본다. */
typedef enum {
    REST_HOME = 0,   /* 집 여유가 모자람. 이것만 쉰 횟수에 넣는다 */
    REST_SOLAR,      /* 집 여유는 있는데 태양광이 모자람 */
    REST_YIELD,      /* 태양광 차나 우선인 차에 양보 */
    REST_TEST        /* 다른 쪽의 시험 전류를 빼고 나니 집 여유가 모자람 */
} rest_cause_t;

/* 커넥터 하나의 입력. 아래쪽은 0단계(3절)에서 정한다. */
typedef struct {
    int32_t car;
    int32_t start_btn;
    int32_t stop_btn;        /* 버튼 그대로. 충전에는 stop을 쓴다 */
    int32_t cable_da;
    int32_t meas_da;
    int32_t sched_set;       /* 예약 설정 그대로 */
    int32_t sched_start;
    int32_t sched_end;
    int32_t solar_set;       /* 태양광 모드 설정 그대로 */
    int32_t leak;
    int32_t temp_dc;
    int32_t prio_btn;
    int32_t test_btn;
    int32_t sched_on;        /* 우선이면 0, 아니면 sched_set. 21번 줄과 우선 풀기 말고는 이것을 쓴다 */
    window_t window;
    int solar;               /* 태양광 적용 (3절) */
    int solar_short;         /* 태양광 적용이고 태양광 부족 */
    int home_room;           /* 집 여유가 60 이상 */
    int total_room;          /* 전체 여유(시험 전류를 빼기 전)가 60 이상 */
    int has_room;            /* 여유 있음: 집 여유와 태양광(보탬 포함)을 모두 본 것 */
    int reset_done;          /* 리셋된 주기: 이번 주기에 리셋 버튼으로 고장이 풀렸다 */
    int stop;                /* 정지 유효: 잠김도 주인 보호도 아닐 때 눌린 정지 버튼 */
    int start_request;       /* 시작 버튼에 의한 것만. 재확인되지 않은 것은 뺀다 */
    int card_end;            /* 카드 종료: 이번 주기에 인증 카드를 다시 대어 충전이나 기다림을 끝낸다 */
    int authorized;          /* 이번 주기에 새로 인증되었다 */
    int rechecked;           /* 이번 주기에 재확인되었다 */
    int test_block;          /* 이번 주기나 직전 주기에 시험 중: 시작 요청도 예약 시작도 없다 */
} conn_in_t;

/* 정전 직전의 기록 (커넥터 하나) */
typedef struct {
    int32_t lamp;
    int32_t user;
    int32_t prio;
    int32_t fault;
    int32_t need_reset;
} saved_t;

/* 커넥터 하나의 기억 */
typedef struct {
    state_t state;
    int32_t prev_start_valid;
    int32_t offer_da;        /* 직전 주기의 출력. 0이면 릴레이가 떨어져 있었다 */
    int32_t over_cycles;
    int32_t wait_cycles;
    int32_t join_left;       /* 붙이기 기다림에서 붙기까지 남은 주기 수 */
    int32_t stagger_left;    /* 다른 쪽보다 늦게 붙어야 하는 남은 주기 수 (신고 3-1, 3-2) */
    int32_t cut_in_left;     /* 충전 중인 다른 쪽에 끼어들기까지 남은 주기 수 (신고 3-3) */
    int32_t was_full;        /* 다 찬 적이 있는 차가 그대로 꽂혀 있으면 1. 다시 충전하면 0 */
    int32_t from_rest;       /* 쉬던 차: 여유 기다림에서 붙이기 기다림이나 고장 쉼으로 왔으면 1 (쉼이 이어지는 중) */
    int32_t room_cycles;     /* 쉬는 동안 집 여유가 이어진 주기 수 */
    int32_t solar_cycles;    /* 쉬는 동안 태양광 부족이 아닌 것이 이어진 주기 수. SOLAR_CYCLES에서 멈춘다 */
    rest_cause_t rest_cause;
    int32_t boost_cycles;    /* 보탠 시간: 이번 충전에서 태양광 부족인 채 충전한 주기 수 */
    /* 가장 최근과 그 앞에 집 여유 때문에 쉬기 시작한 뒤로 지난 주기 수. WINDOW + 1에서 멈춘다 (= 1시간 안에 없음). */
    int32_t rest_age;
    int32_t older_rest_age;
    int32_t long_rest;       /* 이번에 쉬는 것이 1시간 안에 세 번째 이상이면 1 */
    int32_t auto_pending;    /* 예약 대기 (3절): 이번 예약 시간에 저절로 시작할 일이 남아 있으면 1 */
    int32_t skip_next;       /* 기다리던 차를 정지했으면 1: 다음 예약 시간에는 저절로 시작하지 않는다 (신고 4-1) */
    int32_t prev_stop;       /* 직전 주기에 정지 버튼이 눌려 있었으면 1 (잠김과 관계없음) */
    window_t last_window;    /* 앞선 판정: 판정 불가를 뺀 가장 최근 것 */
    int32_t charged;         /* 이번 충전 요청으로 충전한 적이 있으면 1 (쉬는 중의 취소는 이때만) */
    int32_t user;            /* 인증 카드. 0이면 없음 */
    uint32_t card_minute;    /* 충전을 걸려고 카드를 댄 때(카드 없이 걸었으면 건 때)의 clock_total */
    int32_t card_used;       /* 그 카드로 충전한 적이 있으면 1 */
    int32_t lock;
    int32_t recheck;         /* 재확인 필요: 시작 버튼으로 시작하려면 10분 안에 인증 카드를 댔어야 한다 */
    int32_t recheck_left;    /* 재확인 시간: 이번 주기를 포함해 쓸 수 있는 남은 주기 수. 0이면 없음 */
    int32_t owner_stopped;   /* 주인이 멈춤: 카드 종료로 끝냈다 */
    int32_t fault;           /* 고장 표시 */
    int32_t need_reset;      /* 리셋 대기 */
    int32_t fault_count;     /* 지금 꽂힌 차를 충전하는 중에 난 고장의 수 */
    int32_t healthy_cycles;  /* 고장 표시 중에 원인이 없는 주기가 이어진 수 */
    int32_t owner_guard;     /* 주인 보호: 충전이 끝나지 않은 채 고장으로 잠금만 풀렸다. 정지 버튼을 무시한다 */
    int32_t hot;             /* 감속 */
    int32_t derate_da;       /* 감속 상한. 0이면 없음 */
    int32_t restoring;       /* 되돌리는 중: 식어서 감속 상한이 없어진 뒤 몫까지 올라가는 중 */
    int32_t prio;            /* 우선. 두 커넥터가 함께 1인 때는 없다 */
    int32_t prev_prio_btn;   /* 직전 주기에 우선 버튼이 눌려 있었으면 1 */
    /* 정전 뒤 복귀 (3절) */
    int32_t returning;       /* 복귀 차: 정전 전의 일을 이어 갈 차이고 아직 충전하지 않았다 */
    int32_t return_gap_left; /* 복귀 간격: 다른 복귀 차가 붙은 뒤 이쪽이 붙을 수 있을 때까지 남은 주기 수 */
    int32_t return_stopped;  /* 복귀 중 멈춤: 복귀 대기 중에 주인이 카드를 댔다. 시작 버튼을 누르면 다시 이어 간다 */
    int32_t stopped_charged; /* 그때의 charged */
    int32_t extend_wanted;   /* 첫 정상 clock_min이 들어오면 연장 분을 정한다 */
    int32_t extend_min;      /* 연장 분: clock_total이 이보다 작은 동안은 예약 시간 안이다 */
    int32_t first_sched_on;  /* 첫 주기의 예약 설정. 바뀌면 연장하지 않는다 */
    int32_t first_sched_start;
    int32_t first_sched_end;
    /* 시험 (3절 "정비 모드와 시험"). state와는 따로이며, offer_da에는 시험 전류를 넣지 않는다. */
    int32_t testing;
    int32_t test_cycles;     /* 시험을 시작한 뒤로 지난 주기 수 */
    int32_t test_stop;       /* 시험 정지: 시험을 멈추려고 누른 정지 버튼을 아직 떼지 않았다 */
    int32_t prev_test_btn;   /* 직전 주기에 시험 버튼이 눌려 있었으면 1 */
} conn_t;

static conn_t conns[CONNECTORS];
static int32_t last_load_da;    /* 마지막 정상 사용량 */
static int32_t bad_load_cycles; /* HOLD를 넘으면 쓸 수 있는 사용량이 없다 */
static int32_t lowered_age;     /* 충전을 이어 가며 전류를 낮춘 뒤로 지난 주기 수. CYCLES + 1에서 멈춘다 */
static int32_t prev_reset;      /* 직전 주기에 리셋 버튼이 눌려 있었으면 1 */
static int32_t prev_card;       /* 직전 주기의 card_id */
static int32_t pending_card;    /* 대기 카드 (3절). 0이면 없음 */
static int32_t pending_left;    /* 대기 카드를 쓸 수 있는 남은 주기 수 (이번 주기 포함) */
static int32_t earlier_card;    /* 대기 카드 바로 앞에 댄 다른 카드. 두 시작 버튼을 함께 누를 때만 쓴다 (신고 5-1) */
static int32_t earlier_left;    /* 그 카드를 쓸 수 있는 남은 주기 수 (이번 주기 포함) */
static uint32_t pending_minute; /* 대기 카드와 그 앞 카드를 댄 때의 clock_total */
static uint32_t earlier_minute;
static int32_t last_minute;     /* 마지막 정상 clock_min. 없었으면 -1 */
static uint32_t clock_total;    /* clock_min이 앞으로 간 분의 합계 */
static int32_t power_cycles;    /* 이번 주기의 번호. 첫 주기가 0이고 RETURN_CYCLES에서 멈춘다. 그 전은 -1 */
static int32_t card_msg;
static int32_t msg_cycles;      /* 안내를 낸 주기 수. MSG_MIN_CYCLES에서 멈춘다 */

void ctrl_init(void)
{
    static const conn_t initial = {
        .state = ST_EMPTY,
        .prev_start_valid = 1,  /* 켜질 때 이미 눌린 버튼은 시작 요청이 아니다 */
        .rest_age = REST_WINDOW_CYCLES + 1,
        .older_rest_age = REST_WINDOW_CYCLES + 1,
        .auto_pending = 0,
        .skip_next = 0,
        .prev_stop = 1,         /* 켜질 때 이미 눌린 버튼은 새로 누른 것이 아니다 */
        .prev_prio_btn = 1,
        .prev_test_btn = 1,
        .last_window = WINDOW_IN, /* 예약 시간 중에 켜지면 꽂혀 있던 차를 저절로 충전하지 않는다 */
        .user = 0,                /* 정전 직전의 기록이 있으면 첫 주기에 되살린다 */
        .lock = 0
    };

    for (int i = 0; i < CONNECTORS; i++) {
        conns[i] = initial;
    }
    last_load_da = 0;
    bad_load_cycles = LOAD_HOLD_CYCLES + 1;
    lowered_age = LOWERED_CYCLES + 1;
    prev_reset = 1;                 /* 켜질 때 이미 눌린 버튼은 새로 누른 것이 아니다 */
    prev_card = 0;
    pending_card = 0;
    pending_left = 0;
    earlier_card = 0;
    earlier_left = 0;
    pending_minute = 0;
    earlier_minute = 0;
    last_minute = -1;
    clock_total = 0;
    power_cycles = -1;
    card_msg = MSG_NONE;
    msg_cycles = MSG_MIN_CYCLES;
}

static int32_t min_da(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

static int32_t max_i32(int32_t a, int32_t b)
{
    return (a > b) ? a : b;
}

/* 전체 여유 (3절): 시험 전류를 빼기 전의 집 여유. 매 주기 한 번 부른다. 음수일 수 있다. */
static int32_t update_total_da(const ctrl_in_t *in)
{
    int32_t limit_da = in->home_limit_da;

    if (limit_da < LIMIT_MIN_DA || limit_da > LIMIT_MAX_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        last_load_da = in->home_load_da;
        bad_load_cycles = 0;
    } else if (bad_load_cycles <= LOAD_HOLD_CYCLES) {
        bad_load_cycles++;
    }
    return (bad_load_cycles <= LOAD_HOLD_CYCLES) ? limit_da - last_load_da : 0;
}

static int is_minute(int32_t value)
{
    return value >= 0 && value <= MINUTE_MAX;
}

/* clock_min으로 지난 시간을 센다. 값이 작아지면 다음 날이 된 것이다. 비정상인 값은 건너뛴다. */
static void update_clock(int32_t now)
{
    if (!is_minute(now)) {
        return;
    }
    if (last_minute >= 0) {
        clock_total += (uint32_t)((now >= last_minute) ? now - last_minute
                                                       : now + MINUTE_MAX + 1 - last_minute);
    }
    last_minute = now;
}

/* 예약 시간 판정 (3절). 시작은 포함하고 끝은 포함하지 않는다. */
static window_t judge_window(int32_t now, int32_t start, int32_t end)
{
    int inside;

    if (!is_minute(now) || !is_minute(start) || !is_minute(end)) {
        return WINDOW_UNKNOWN;
    }
    if (start <= end) {
        inside = (now >= start && now < end); /* 시작과 끝이 같으면 늘 밖이다 */
    } else {
        inside = (now >= start || now < end); /* 다음 날 끝난다 */
    }
    return inside ? WINDOW_IN : WINDOW_OUT;
}

static int is_absent(const conn_in_t *ci)
{
    return ci->car < CAR_NOT_READY || ci->car > CAR_FULL;
}

static int is_cable_bad(const conn_in_t *ci)
{
    return ci->cable_da < CABLE_MIN_DA || ci->cable_da > CABLE_MAX_DA;
}

static int is_startable(const conn_in_t *ci)
{
    return (ci->car == CAR_NOT_READY || ci->car == CAR_REQUEST) && !is_cable_bad(ci);
}

/* 여유 기다림이거나, 거기서 붙이기 기다림이나 고장 쉼으로 와 쉼이 이어지는 중 */
static int is_in_rest(const conn_t *c)
{
    return c->state == ST_RESTING ||
           ((c->state == ST_JOINING || c->state == ST_FAULT_HOLD) && c->from_rest);
}

/* 충전 중이거나 충전하려고 기다리는 중 (예약 기다림은 아님) */
static int is_active(state_t s)
{
    return s == ST_CHARGING || s == ST_WAITING || s == ST_RESTING || s == ST_JOINING ||
           s == ST_FAULT_HOLD || s == ST_RETURN;
}

/* 충전도 기다림도 끝났다 */
static int is_ended(state_t s)
{
    return s == ST_EMPTY || s == ST_PLUGGED || s == ST_DONE || s == ST_SCHED_WAIT;
}

/* ---- 정전 뒤 복귀 (3절) ---- */

static int32_t in_range_or_0(int32_t value, int32_t max)
{
    return (value >= 0 && value <= max) ? value : 0;
}

/* 기록 하나를 되살린다. 표의 위에서부터 처음 맞는 줄만 적용한다. 되살린 상태는 첫 주기의 직전 상태가 된다. */
static void restore_conn(conn_t *c, const saved_t *s, int32_t outage_min)
{
    c->fault = s->fault;
    if (s->need_reset) {
        c->need_reset = 1;
        c->fault_count = FAULTS_MAX;
        c->user = s->user;
        c->state = ST_PLUGGED;
        if (c->fault == FAULT_NONE) {
            c->fault = FAULT_LEAK;
        }
        return;
    }
    if (s->user == 0) {
        return;
    }
    if (s->fault != FAULT_NONE && s->lamp == ST_PLUGGED) { /* 첫 번째나 두 번째 고장으로 멈춤 */
        c->owner_guard = 1;
        c->fault_count = 1;
        c->card_used = 1;
        c->charged = 1;
    } else if (s->lamp == ST_CHARGING) {
        c->lock = 1;
        c->card_used = 1;
        c->charged = 1;
        c->extend_wanted = 1;
    } else if (s->lamp == LAMP_WAIT) {
        c->lock = 1;
        c->card_minute = 0u - (uint32_t)outage_min; /* 정전된 시간도 24시간에 넣는다 */
    } else if (s->lamp == ST_DONE) {
        c->user = s->user;
        c->lock = 1;
        c->state = ST_DONE;
        c->was_full = 1;
        return;
    } else if (s->lamp == ST_PLUGGED) { /* 사람이 멈췄거나 잠금을 풀었다 */
        c->user = s->user;
        c->recheck = 1;
        c->owner_stopped = 1;
        c->state = ST_PLUGGED;
        return;
    } else {
        return;
    }
    c->user = s->user;
    c->prio = s->prio;
    c->returning = 1;
    c->state = ST_RETURN;
}

/* 첫 주기에 다른 모든 일보다 먼저 한 번 부른다. */
static void restore_saved(const ctrl_in_t *in, const conn_in_t ci[CONNECTORS])
{
    saved_t s[CONNECTORS] = {
        { .lamp = in->saved_lamp_a, .user = in->saved_user_a, .prio = in->saved_prio_a,
          .fault = in->saved_fault_a, .need_reset = in->saved_need_reset_a },
        { .lamp = in->saved_lamp_b, .user = in->saved_user_b, .prio = in->saved_prio_b,
          .fault = in->saved_fault_b, .need_reset = in->saved_need_reset_b }
    };

    if (in->saved_ok != 1) {
        return;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        s[i].lamp = in_range_or_0(s[i].lamp, LAMP_WAIT);
        s[i].user = in_range_or_0(s[i].user, CARD_MAX);
        s[i].prio = in_range_or_0(s[i].prio, 1);
        s[i].fault = in_range_or_0(s[i].fault, FAULT_HEAT);
        s[i].need_reset = in_range_or_0(s[i].need_reset, 1);
    }
    /* 정비 열쇠를 돌리고 리셋 버튼을 누른 채 전원을 켜면 인증 기록을 버린다 (카드를 잃어버렸을 때) */
    if (s[0].user == s[1].user || (in->service_key == 1 && in->reset_btn == 1)) {
        s[0].user = 0;
        s[1].user = 0;
    }
    if (s[0].prio) {
        s[1].prio = 0;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];

        restore_conn(c, &s[i], in_range_or_0(in->outage_min, OUTAGE_MAX_MIN));
        c->first_sched_on = (ci[i].sched_set != 0);
        c->first_sched_start = ci[i].sched_start;
        c->first_sched_end = ci[i].sched_end;
        if (c->user != 0 && c->user == in->card_id) {
            prev_card = in->card_id; /* 리더에 올려 둔 카드는 댄 것으로 보지 않는다 */
        }
    }
}

static int is_return_due(void)
{
    return power_cycles >= RETURN_CYCLES;
}

static void clear_extension(conn_t *c)
{
    c->extend_wanted = 0;
    c->extend_min = 0;
}

/* 예약 연장: 정전된 순간에 남아 있던 예약 시간을, 전원이 들어온 뒤의 첫 정상 시각부터 다시 잰다.
 * update_clock 뒤, 예약 시간 판정 전에 부른다. */
static void update_extension(conn_t *c, const conn_in_t *ci, int32_t now, int32_t outage_min)
{
    if ((ci->sched_set != 0) != c->first_sched_on || ci->sched_start != c->first_sched_start ||
        ci->sched_end != c->first_sched_end) {
        clear_extension(c);
    }
    if (!c->extend_wanted || !is_minute(now)) {
        return;
    }
    c->extend_wanted = 0;
    if (ci->sched_set != 0 && outage_min >= 0 && outage_min <= OUTAGE_MAX_MIN) {
        const int32_t day = MINUTE_MAX + 1;
        const int32_t cut_min = (now + day - outage_min % day) % day; /* 정전된 시각 */

        if (judge_window(cut_min, ci->sched_start, ci->sched_end) == WINDOW_IN) {
            c->extend_min = (ci->sched_end - cut_min + day) % day;
        }
    }
}

/* 남은 연장 분. 0이면 예약 연장 중이 아니다. */
static int32_t extension_left_min(const conn_t *c)
{
    return (clock_total < (uint32_t)c->extend_min) ? c->extend_min - (int32_t)clock_total : 0;
}

/* 이번 주기부터 예약 때문에 실제로 끊길 때까지의 분. 시각과 예약 값이 정상일 때만 뜻이 있다. */
static int32_t schedule_left_min(const conn_t *c, const conn_in_t *ci, int32_t now)
{
    const int32_t day = MINUTE_MAX + 1;
    const int32_t left = extension_left_min(c);
    const int32_t then = (now + left) % day;

    return (judge_window(then, ci->sched_start, ci->sched_end) == WINDOW_IN)
               ? left + (ci->sched_end - then + day) % day : left;
}

/* 복귀 순서: 두 복귀 차가 함께 붙을 차례일 때 먼저 붙을 쪽 */
static int first_to_return(const conn_in_t ci[CONNECTORS], int32_t now)
{
    if (conns[0].prio || conns[1].prio) {
        return conns[0].prio ? 0 : 1;
    }
    if (ci[0].sched_on == 0 || ci[1].sched_on == 0) {
        return (ci[0].sched_on == 0 && ci[1].sched_on != 0) ? 1 : 0;
    }
    return (schedule_left_min(&conns[1], &ci[1], now) < schedule_left_min(&conns[0], &ci[0], now))
               ? 1 : 0;
}

/* 복귀 중 멈춤 뒤의 시작 버튼: 새로 시작하지 않고 다시 이어 갈 차로 되돌린다. 카드를 댄 그 주기에
 * 눌러도 같다. 우선은 되살리지 않는다. 되돌렸으면 1을 돌려준다. */
static int resume_return(conn_t *c, conn_in_t *ci)
{
    if (!c->return_stopped || c->recheck_left <= 0 || !ci->start_request || !is_startable(ci)) {
        return 0;
    }
    c->returning = 1;
    c->state = ST_RETURN;
    c->recheck = 0;
    c->recheck_left = 0;
    c->owner_stopped = 0;
    c->return_stopped = 0;
    c->charged = c->stopped_charged;
    c->prio = 0;
    if (c->fault == FAULT_NONE) {
        c->lock = 1;
    } else {
        c->owner_guard = 1;
    }
    ci->start_request = 0;
    ci->card_end = 0;
    return 1;
}

/* 복귀에 쓰는 기억을 이번 주기에 정해진 상태에 맞춘다. */
static void settle_return(conn_t cs[CONNECTORS])
{
    int gap[CONNECTORS];

    for (int i = 0; i < CONNECTORS; i++) {
        const conn_t *other = &cs[1 - i];

        /* 충전 중인데 아직 복귀 차이면 이번 주기에 붙은 것이다 */
        gap[i] = (other->state == ST_CHARGING && other->returning &&
                  (cs[i].returning || cs[i].return_stopped));
    }
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &cs[i];

        if (gap[i]) {
            c->return_gap_left = RETURN_GAP_CYCLES;
        }
        if (c->recheck_left == 0 || c->user == 0 || c->state == ST_CHARGING || c->state == ST_DONE) {
            c->return_stopped = 0;
        }
        const int over = (c->state == ST_DONE || c->state == ST_EMPTY ||
                          (c->state == ST_PLUGGED && !c->return_stopped));

        if (over) {
            clear_extension(c);
        }
        if (over || c->state == ST_CHARGING || c->state == ST_SCHED_WAIT) {
            c->return_gap_left = 0;
        }
        if (c->state == ST_CHARGING || c->state == ST_PLUGGED || c->state == ST_DONE ||
            c->state == ST_EMPTY || (c->state == ST_SCHED_WAIT && is_return_due())) {
            c->returning = 0;
        }
    }
}

/* ---- 고장 갱신 (3절 "고장과 온도"). 0단계보다 먼저 한다. c->state는 직전 주기의 것이다. ---- */
static void update_fault(conn_t *c, conn_in_t *ci, int reset_pressed)
{
    const int temp_ok = ci->temp_dc >= TEMP_MIN_DC && ci->temp_dc <= TEMP_MAX_DC;
    const int cause = (ci->leak != 0)                             ? FAULT_LEAK
                      : (!temp_ok || ci->temp_dc > TEMP_FAULT_DC) ? FAULT_HEAT
                                                                  : FAULT_NONE;

    if (is_absent(ci)) {
        c->fault_count = 0; /* 고장 표시와 리셋 대기는 차를 뽑아도 남는다 */
    }
    if (cause != FAULT_NONE) {
        if (c->fault == FAULT_NONE && c->state == ST_CHARGING && !is_absent(ci)) {
            c->fault_count++;
            if (c->fault_count >= FAULTS_MAX) {
                c->need_reset = 1;
            }
        }
        c->fault = cause;
        c->healthy_cycles = 0;
    } else if (c->need_reset) {
        if (reset_pressed) {
            c->fault = FAULT_NONE;
            c->need_reset = 0;
            c->fault_count = 0;
            ci->reset_done = 1;
        }
    } else if (c->fault != FAULT_NONE) {
        if (c->healthy_cycles >= HEALTHY_CYCLES) {
            c->fault = FAULT_NONE;
        } else {
            c->healthy_cycles++;
        }
    }

    if (c->fault != FAULT_NONE && c->lock) {
        c->lock = 0;
        if (is_active(c->state) || c->auto_pending) {
            c->owner_guard = 1;
        }
    }

    if (temp_ok && ci->temp_dc > TEMP_HOT_DC) {
        c->hot = 1;
    } else if (temp_ok && ci->temp_dc < TEMP_COOL_DC) {
        c->hot = 0;
    }
}

/* 리셋 버튼은 정비 모드에서 새로 누른 것만 듣는다. 누른 채 열쇠를 돌린 것은 새로 누른 것이 아니다. */
static void update_faults(int32_t reset_btn, int service, conn_in_t ci[CONNECTORS])
{
    const int32_t reset = (reset_btn == 1);

    for (int i = 0; i < CONNECTORS; i++) {
        update_fault(&conns[i], &ci[i], service && reset && !prev_reset);
    }
    prev_reset = reset;
}

/* 예약 설정과 태양광 적용 (3절). 우선인 커넥터는 둘 다 꺼진 것으로 본다. */
static void apply_settings(conn_in_t ci[CONNECTORS])
{
    for (int i = 0; i < CONNECTORS; i++) {
        ci[i].sched_on = conns[i].prio ? 0 : ci[i].sched_set;
        ci[i].solar = (!conns[i].prio && ci[i].solar_set != 0 &&
                       !(ci[i].sched_on != 0 && ci[i].window == WINDOW_IN));
    }
}

/* ---- 0단계: 카드, 인증, 잠금 (3절) ---- */

static void clear_recheck(conn_t *c)
{
    c->recheck = 0;
    c->recheck_left = 0;
    c->owner_stopped = 0;
}

/* 신고 7-1: 해가 모자라 한 번도 충전하지 못하고 쉬는 채 24시간이 지났다. c->state는 직전 주기의 것이다. */
static int is_sun_wait_expired(const conn_t *c, const conn_in_t *ci)
{
    const int for_sun = (c->rest_cause == REST_SOLAR || c->solar_cycles < SOLAR_CYCLES);

    return ci->solar && is_in_rest(c) && for_sun && !c->card_used &&
           clock_total - c->card_minute >= DAY_MINUTES;
}

/* 0단계 1, 2번: 시간이 지난 것과 차가 빠진 커넥터의 인증을 없앤다. */
static void expire_cards(const conn_in_t ci[CONNECTORS])
{
    if (pending_left > 0) {
        pending_left--;
    }
    if (pending_left == 0) {
        pending_card = 0;
    }
    if (earlier_left > 0) {
        earlier_left--;
    }
    if (earlier_left == 0) {
        earlier_card = 0;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];

        if (c->recheck_left > 0) {
            c->recheck_left--;
        }
        if (is_absent(&ci[i]) || is_sun_wait_expired(c, &ci[i])) {
            c->user = 0;
            c->lock = 0;
            clear_recheck(c);
        }
    }
}

/* 인증 카드를 다시 댐. 인증은 지우지 않는다. */
static void retap(conn_t *c, conn_in_t *ci)
{
    /* 시계 이상으로 잠깐 끊겼으나 값이 돌아오면 이어 갈 충전 */
    const int suspended = c->state == ST_SCHED_WAIT && c->lock && c->auto_pending;
    /* 고장이 끝나면 이어 가거나 저절로 시작할 차 */
    const int held_by_fault = (c->fault != FAULT_NONE && c->auto_pending) || c->owner_guard;

    c->card_minute = clock_total;
    if (is_active(c->state) || suspended || held_by_fault) {
        ci->card_end = 1;
        c->lock = 0;
        c->recheck = 1;
        c->recheck_left = 0; /* 이 카드 댐으로는 다시 시작할 수 없다 */
        if (c->state == ST_RETURN) { /* 예외: 10분 안에 시작 버튼만 누르면 다시 이어 간다 */
            c->recheck_left = CARD_HOLD_CYCLES;
            c->return_stopped = 1;
            c->stopped_charged = c->charged;
        }
        c->owner_stopped = 1;
    } else if (c->lock) {
        c->lock = 0;
        c->recheck = 1;
        c->recheck_left = CARD_HOLD_CYCLES;
        c->owner_stopped = 0;
    } else if (c->recheck) {
        c->recheck_left = CARD_HOLD_CYCLES;
    }
}

/* 0단계 3번: 새로 댄 카드 한 장을 처리하고 안내를 돌려준다. */
static int32_t take_card(int32_t card, conn_in_t ci[CONNECTORS])
{
    if (card < 1 || card > CARD_MAX) {
        return MSG_REJECTED;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        if (conns[i].user == card) {
            retap(&conns[i], &ci[i]);
            return MSG_ACCEPTED;
        }
    }
    if (conns[0].user != 0 && conns[1].user != 0) {
        return MSG_REJECTED;
    }
    if (pending_card != card) {
        earlier_card = pending_card;
        earlier_left = pending_left;
        earlier_minute = pending_minute;
    }
    pending_card = card;
    pending_minute = clock_total;
    pending_left = CARD_HOLD_CYCLES;
    return MSG_ACCEPTED;
}

static void update_card_reader(int32_t card, conn_in_t ci[CONNECTORS])
{
    if (card != 0 && card != prev_card) {
        card_msg = take_card(card, ci);
        msg_cycles = 0;
    } else if (card == 0 && msg_cycles >= MSG_MIN_CYCLES) {
        card_msg = MSG_NONE; /* 대고 있는 동안은 계속 낸다 */
    }
    if (msg_cycles < MSG_MIN_CYCLES) {
        msg_cycles++;
    }
    prev_card = card;
}

/* 정지 유효와 시작 요청 (3절). 상태와 관계없이 매 주기 갱신한다. */
static void read_buttons(conn_t *c, conn_in_t *ci)
{
    ci->stop = (ci->stop_btn != 0 && !c->lock && !c->owner_guard);
    const int32_t start_valid = (ci->start_btn == 1 && !ci->stop);
    ci->start_request = (start_valid && !c->prev_start_valid && !ci->test_block);
    c->prev_start_valid = start_valid;
}

/* 이번 주기의 시작 버튼으로 대기 카드를 받을 수 있다 */
static int is_claiming(const conn_t *c, const conn_in_t *ci)
{
    return ci->start_request && c->user == 0 && is_startable(ci);
}

/* 0단계 4번: 대기 카드를 받을 커넥터. 없으면 -1 */
static int pick_card_owner(const conn_in_t ci[CONNECTORS])
{
    int target = -1;
    int targets = 0;

    for (int i = 0; i < CONNECTORS; i++) {
        if (is_claiming(&conns[i], &ci[i])) {
            return i;
        }
    }
    for (int i = 0; i < CONNECTORS; i++) {
        if (conns[i].user == 0 && is_startable(&ci[i]) &&
            ci[i].sched_on != 0 && ci[i].window == WINDOW_IN) {
            target = i;
            targets++;
        }
    }
    /* 예약 차가 둘 다 카드를 기다리면 누구 카드인지 알 수 없다. 시작 버튼으로 고르게 둔다. */
    return (targets == 1 && !ci[target].stop) ? target : -1;
}

static void set_user(conn_t *c, conn_in_t *ci, int32_t card, uint32_t minute)
{
    c->user = card;
    c->card_minute = minute;
    c->card_used = 0;
    ci->authorized = 1;
}

static void authorize(conn_in_t ci[CONNECTORS])
{
    /* 신고 5-1: 같은 순간에 둘 다 누르면 먼저 댄 카드는 A, 나중에 댄 카드는 B의 것이다. */
    if (pending_card != 0 && earlier_card != 0 &&
        is_claiming(&conns[0], &ci[0]) && is_claiming(&conns[1], &ci[1])) {
        set_user(&conns[0], &ci[0], earlier_card, earlier_minute);
        earlier_card = 0;
        earlier_left = 0;
    }

    const int owner = (pending_card != 0) ? pick_card_owner(ci) : -1;

    if (owner >= 0) {
        set_user(&conns[owner], &ci[owner], pending_card, pending_minute);
        pending_card = 0;
        pending_left = 0;
        earlier_card = 0; /* 한쪽만 눌렀으면 나중 카드만 쓰고 앞의 카드는 버린다 */
        earlier_left = 0;
    }
}

/* 0단계 5번: 카드로 끝냈거나 잠금을 푼 뒤의 시작 버튼은 최근에 카드를 댔을 때만 듣는다. */
static void check_recheck(conn_t *c, conn_in_t *ci)
{
    if (c->recheck && ci->start_request) {
        if (c->fault == FAULT_NONE && c->recheck_left > 0 && is_startable(ci)) {
            clear_recheck(c);
            c->card_used = 0; /* 카드를 다시 대고 새로 건 충전이다 */
            ci->rechecked = 1;
        } else {
            ci->start_request = 0;
        }
    }
}

/* 예약 대기를 1단계 전에 갱신한다 (3절). 예약이 꺼져 있어도 매 주기 부른다. */
static void update_auto_pending(conn_t *c, const conn_in_t *ci)
{
    const int entering = (ci->window == WINDOW_IN && c->last_window == WINDOW_OUT);
    const int before_window = (ci->window == WINDOW_OUT ||
                               (ci->window == WINDOW_UNKNOWN && c->last_window == WINDOW_OUT));

    /* 신고 4-1. 예약 시간 중의 정지를 끝 시각 뒤까지 누르고 있던 것은 세지 않는다. */
    if (c->user == 0) {
        c->skip_next = 0; /* 새로 꽂은 차는 앞선 정지와 관계없다 */
    } else if (before_window && c->state == ST_SCHED_WAIT && ci->stop && !c->prev_stop &&
               !c->test_stop) {
        c->skip_next = 1;
    }
    c->prev_stop = (ci->stop_btn != 0);

    /* 세 번째 고장은 끝난 것이라, 리셋을 기다리는 동안 시작된 예약도 저절로 시작하지 않는다. */
    const int reset_involved = (c->need_reset || ci->reset_done);

    if (reset_involved || ci->window == WINDOW_OUT) {
        c->auto_pending = 0;
    } else if (is_absent(ci)) {
        c->auto_pending = 1; /* 다음에 꽂는 차는 새로 꽂은 차이다 */
    } else if ((ci->stop && !c->test_stop) || ci->card_end) { /* 시험을 멈춘 것은 예약과 관계없다 */
        c->auto_pending = 0;
    } else if (entering) {
        c->auto_pending = !c->skip_next;
    }
    if (ci->authorized && ci->window != WINDOW_OUT && !reset_involved) {
        c->auto_pending = 1; /* 예약 시간 안에 카드를 대면 버튼 없이 시작한다 */
    }
    if (entering) {
        c->skip_next = 0; /* 한 번만 건너뛴다 */
    }
    if (ci->window != WINDOW_UNKNOWN) {
        c->last_window = ci->window;
    }
}

/* 저절로 충전할 예약을 기다리던 차이다. 사람이 정지해 두었거나 주인이 멈춘 차는 아니다.
 * update_auto_pending 뒤에 부른다. */
static int is_schedule_waiting(const conn_t *c)
{
    return c->user != 0 && c->state == ST_SCHED_WAIT && !c->owner_stopped &&
           ((c->last_window == WINDOW_OUT) ? !c->skip_next : c->auto_pending);
}

/* 신고 4-2: 기다리던 중에 예약을 껐다. 우선이 걸린 것도 같다. 고장 표시 중인지는 보지 않는다. */
static int is_schedule_dropped(const conn_t *c, const conn_in_t *ci)
{
    return ci->sched_on == 0 && is_schedule_waiting(c) && !ci->test_block;
}

/* ---- 시험 갱신 (3절 "정비 모드와 시험"). 고장 갱신 뒤, 0단계 전에 한다. ---- */

/* 충전을 걸어 두지 않은 커넥터. 상태와 예약의 기억은 직전 주기의 것이다. */
static int is_idle(const conn_t *c)
{
    return is_ended(c->state) && !is_schedule_waiting(c);
}

/* 시험을 끝내고 시작한다. 시험 중인 커넥터 수를 돌려준다. */
static int32_t update_tests(int service, int32_t total_da, conn_in_t ci[CONNECTORS])
{
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];
        const int stop = (ci[i].stop_btn != 0); /* 시험은 잠겨 있어도 누구나 멈춘다 */
        const int32_t pressed = (ci[i].test_btn == 1);
        const int allowed = service && !stop && c->fault == FAULT_NONE && total_da >= TEST_DA;

        ci[i].test_block = c->testing;
        c->test_stop = stop && (c->testing || c->test_stop);
        if (c->testing) {
            c->test_cycles++;
            c->testing = (allowed && c->test_cycles < TEST_CYCLES);
        } else if (pressed && !c->prev_test_btn && allowed && is_idle(c)) {
            c->testing = 1;
            c->test_cycles = 0;
        }
        c->prev_test_btn = pressed;
    }
    if (conns[0].testing && conns[1].testing && total_da < CONNECTORS * TEST_DA) {
        /* 한 대 몫뿐이면 먼저 시작한 쪽만, 같으면 A만 시험한다 */
        conns[(conns[1].test_cycles > conns[0].test_cycles) ? 0 : 1].testing = 0;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        ci[i].test_block |= conns[i].testing;
    }
    return conns[0].testing + conns[1].testing;
}

/* ---- 우선 (3절 "우선 충전") ---- */

/* 우선인 커넥터. 없으면 -1 */
static int prio_index(const conn_t cs[CONNECTORS])
{
    for (int i = 0; i < CONNECTORS; i++) {
        if (cs[i].prio) {
            return i;
        }
    }
    return -1;
}

/* 충전을 걸어 둔 차에만 걸 수 있다. c->state는 직전 주기의 것이다. */
static int can_prioritize(const conn_t *c, const conn_in_t *ci)
{
    return c->user != 0 && is_startable(ci) && !c->need_reset && !ci->reset_done &&
           !ci->stop && !ci->card_end && (is_active(c->state) || is_schedule_waiting(c));
}

/* 우선 걸기와 옮기기. 이번 주기에 우선인 커넥터가 바뀌었으면 1을 돌려준다. */
static int update_priority(const conn_in_t ci[CONNECTORS])
{
    int target = -1;

    for (int i = CONNECTORS - 1; i >= 0; i--) { /* 같은 주기에 둘 다 누르면 A */
        const int32_t pressed = (ci[i].prio_btn == 1);

        if (pressed && !conns[i].prev_prio_btn && can_prioritize(&conns[i], &ci[i])) {
            target = i;
        }
        conns[i].prev_prio_btn = pressed;
    }
    if (target < 0 || conns[target].prio) {
        return 0;
    }
    conns[target].prio = 1;
    conns[1 - target].prio = 0;
    return 1;
}

/* 우선 풀기: 충전도 기다림도 끝났다. 예약 설정이 다시 적용되므로 상태를 고칠 수 있다. */
static void release_priority(const conn_in_t ci[CONNECTORS], state_t next[CONNECTORS])
{
    for (int i = 0; i < CONNECTORS; i++) {
        if (conns[i].prio && is_ended(next[i])) {
            conns[i].prio = 0;
            if (next[i] == ST_PLUGGED && ci[i].sched_set != 0 && ci[i].window != WINDOW_IN) {
                next[i] = ST_SCHED_WAIT;
            }
        }
    }
}

/* 예약 시작 (3절). 시작 버튼을 새로 누른 것과 같이 다룬다. update_auto_pending 뒤에 부른다. */
static int is_auto_start(const conn_t *c, const conn_in_t *ci)
{
    if (c->user == 0 || c->fault != FAULT_NONE || ci->reset_done || ci->test_block) {
        return 0;
    }
    if (ci->sched_on == 0) {
        return is_schedule_dropped(c, ci);
    }
    return c->auto_pending && is_ended(c->state);
}

/* 쉬는 동안 새로 누른 시작 버튼은 요청을 취소한다. 이번 요청으로 아직 충전한 적이 없으면 버린다.
 * 고장 표시 중과 고장이 끝난 주기(아직 고장 쉼)에는 취소하지 않는다. */
static int is_cancelled(const conn_t *c, const conn_in_t *ci)
{
    return c->fault == FAULT_NONE && c->state != ST_FAULT_HOLD && is_in_rest(c) && c->charged &&
           ci->start_request;
}

/* 1단계 결과에 따라 예약 대기를 고친다 (3절). c->state는 아직 직전 주기의 것이다.
 * 충전 중이 되면 0으로 하는 것은 2단계 뒤에 한다. */
static void settle_auto_pending(conn_t *c, const conn_in_t *ci, state_t staged, int tripped)
{
    const int cancelled = is_cancelled(c, ci);

    if (staged == ST_SCHED_WAIT) {
        if (ci->window == WINDOW_UNKNOWN && is_active(c->state)) {
            /* 값이 돌아오면 이어 간다. 단, 그러지 않았어도 끝났을 것은 되살리지 않는다. */
            const int ended_too = ci->stop || ci->card_end || is_cable_bad(ci) || cancelled ||
                                  c->need_reset ||
                                  (c->state == ST_CHARGING && (ci->car != CAR_REQUEST || tripped));
            c->auto_pending = !ended_too;
        }
    } else if (staged == ST_PLUGGED && cancelled && !is_cable_bad(ci)) {
        c->auto_pending = 0;
    }
}

/* 몫 (4절). sharing은 나누는 커넥터이다. 하나면 혼자, 둘이면 둘로 나눈 값이다. */
static int32_t share_da_of(const conn_in_t ci[CONNECTORS], const int sharing[CONNECTORS],
                           int32_t room_da, int32_t spare_da)
{
    const int sharers = sharing[0] + sharing[1];
    int solar_sharers = 0;
    int32_t share_da = (sharers == CONNECTORS) ? room_da / 2 : room_da;

    for (int i = 0; i < CONNECTORS; i++) {
        if (sharing[i]) {
            share_da = min_da(share_da, ci[i].cable_da);
            solar_sharers += ci[i].solar;
        }
    }
    if (solar_sharers > 0) { /* 태양광 몫은 함께 나누는 일반 차에도 적용한다 */
        share_da = min_da(share_da, max_i32(spare_da / solar_sharers, SOLAR_MIN_DA));
    }
    return share_da;
}

/* 태양광 적용인 차 두 대가 함께 충전하는 데 필요한 양 (3절). 집 여유가 작으면 그만큼만 있으면 된다. */
static int32_t solar_pair_need_da(int32_t room_da)
{
    return max_i32(min_da(SOLAR_PAIR_DA, room_da), SOLAR_MIN_DA);
}

/* 태양광 갱신 (3절): 태양광 부족, 여유 있음을 정한다. conns의 상태는 직전 주기의 것이다. */
static void judge_solar(conn_in_t ci[CONNECTORS], int32_t total_da, int32_t room_da, int32_t spare_da)
{
    int rear = -1; /* 뒤쪽: 두 대 몫이 남아야 하는 커넥터 */

    if (ci[0].solar && ci[1].solar) {
        if (conns[0].state == ST_CHARGING) {
            rear = 1; /* 둘 다 충전 중일 때도 B이다 */
        } else if (conns[1].state == ST_CHARGING) {
            rear = 0;
        }
    }
    for (int i = 0; i < CONNECTORS; i++) {
        const int32_t need_da = (i == rear) ? solar_pair_need_da(room_da) : SOLAR_MIN_DA;
        const int boost = (conns[i].state == ST_CHARGING && conns[i].boost_cycles < BOOST_CYCLES);

        ci[i].solar_short = (ci[i].solar && spare_da < need_da);
        ci[i].home_room = (room_da >= ROOM_MIN_DA);
        ci[i].total_room = (total_da >= ROOM_MIN_DA);
        ci[i].has_room = (ci[i].home_room && (!ci[i].solar_short || boost));
    }
}

/* 5절 1단계의 1~4번 줄(2a, 2b 포함): 상태와 관계없이 끝나는 경우. 해당하면 1을 돌려주고 *next를 정한다. */
static int ends_anyway(const conn_t *c, const conn_in_t *ci, state_t *next)
{
    if (is_absent(ci)) {
        *next = ST_EMPTY;
    } else if (ci->car == CAR_FULL) {
        *next = ST_DONE;
    } else if (c->user != 0 && ci->sched_on != 0 && ci->window != WINDOW_IN) {
        *next = ST_SCHED_WAIT;
    } else if (c->user == 0 || ci->stop || ci->card_end || is_cable_bad(ci)) {
        *next = ST_PLUGGED;
    } else {
        return 0;
    }
    return 1;
}

/* 6절: 이번 측정값은 직전 주기 출력의 결과이다. */
static int is_over(const conn_t *c, const conn_in_t *ci)
{
    return c->offer_da > 0 && ci->meas_da > c->offer_da + OVER_MARGIN_DA;
}

/* 충전을 이어 가는 커넥터의 감속 전 값 (4절): 올릴 때는 천천히 */
static int32_t continued_da(const conn_t *c, int32_t share_da)
{
    return min_da(share_da, c->offer_da + RAMP_DA);
}

/* 이번 주기에 쓸 감속 상한 (4절). 0이면 없음. 한번 정한 상한은 식을 때까지 바꾸지 않는다.
 * base_da는 새로 정할 때의 기준 전류이다. */
static int32_t derate_limit_da(const conn_t *c, int32_t base_da)
{
    if (!c->hot) {
        return 0;
    }
    return (c->derate_da > 0) ? c->derate_da : max_i32(base_da / 2, DERATE_MIN_DA);
}

static int32_t apply_limit_da(int32_t value_da, int32_t limit_da)
{
    return (limit_da > 0) ? min_da(value_da, limit_da) : value_da;
}

/* 함께 충전 불가 (5절 "우선 차에 양보"): 우선인 p가 받을 수 있는 만큼 받으면 다른 쪽에 6A가 남지 않는다.
 * 감속 상한은 직전 주기까지 정해진 것을 본다. */
static int cannot_share(const conn_t cs[CONNECTORS], const conn_in_t ci[CONNECTORS], int p, int32_t room_da)
{
    const int32_t cap_da = apply_limit_da(ci[p].cable_da, cs[p].hot ? cs[p].derate_da : 0);

    return room_da < PRIO_ROOM_DA && room_da - cap_da < PRIO_OTHER_MIN_DA;
}

/* 쉼의 시작 (5절 "쉬기") */
static state_t begin_rest(conn_t *c, rest_cause_t cause, int solar_short)
{
    c->stagger_left = 0; /* 다시 붙을 때의 순서는 그때 새로 정한다 */
    c->room_cycles = 0;
    c->solar_cycles = solar_short ? 0 : SOLAR_CYCLES;
    c->rest_cause = cause;
    c->long_rest = 0;
    if (cause == REST_HOME) { /* 태양광이나 시험 때문에 쉬거나 양보한 것은 횟수에 넣지 않는다 */
        c->long_rest = (c->older_rest_age <= REST_WINDOW_CYCLES);
        c->older_rest_age = c->rest_age;
        c->rest_age = 0;
    }
    return ST_RESTING;
}

/* 여유 부족이라 쉬기 시작한다. */
static state_t rest_for_room(conn_t *c, const conn_in_t *ci)
{
    const rest_cause_t cause = ci->home_room ? REST_SOLAR : ci->total_room ? REST_TEST : REST_HOME;

    return begin_rest(c, cause, ci->solar_short);
}

/* 붙을 조건이 갖추어진 커넥터: 여유가 있으면 붙을 차례, 없으면 쉬기 시작한다. */
static state_t ready_or_rest(conn_t *c, const conn_in_t *ci)
{
    return ci->has_room ? ST_READY : rest_for_room(c, ci);
}

/* 쉼이 이어지는 동안 집 여유와 태양광이 이어진 주기를 각각 센다.
 * 차가 준비 안 됨이거나 고장 표시 중이어도 센다. */
static void count_room(conn_t *c, const conn_in_t *ci)
{
    if (!ci->home_room) {
        c->room_cycles = 0;
    } else if (c->room_cycles < ROOM_CYCLES) {
        c->room_cycles++;
    }
    if (ci->solar_short) {
        c->solar_cycles = 0;
    } else if (c->solar_cycles < SOLAR_CYCLES) {
        c->solar_cycles++;
    }
}

/* 다시 시작할 조건 (5절 "쉬기"). count_room 뒤에 부른다. */
static int can_resume(const conn_t *c, const conn_in_t *ci)
{
    if ((c->rest_cause == REST_SOLAR && !ci->solar) || (c->rest_cause == REST_YIELD && c->prio)) {
        return ci->home_room; /* 태양광을 기다리거나 양보할 까닭이 없어졌다 */
    }
    return c->room_cycles >= ROOM_CYCLES &&
           (!c->long_rest || c->rest_age >= LONG_REST_CYCLES) &&
           (!ci->solar || c->solar_cycles >= SOLAR_CYCLES);
}

/* 5절 1단계의 6a~6c번 줄: 고장 표시 중. 고장이 끝나면 이어 갈 것만 고장 쉼으로 둔다. */
static state_t next_in_fault(conn_t *c, const conn_in_t *ci)
{
    if (c->need_reset) {
        return ST_PLUGGED;
    }
    if (is_active(c->state)) {
        c->from_rest = is_in_rest(c);
        if (c->from_rest) {
            count_room(c, ci);
        }
        return ST_FAULT_HOLD;
    }
    if (is_schedule_dropped(c, ci)) {
        clear_recheck(c); /* 예약 시작과 같이, 카드를 다시 대지 않아도 된다 */
        c->from_rest = 0;
        return ST_FAULT_HOLD;
    }
    return ST_PLUGGED;
}

/* 5절 1단계. 위에서부터 처음 맞는 줄만 적용한다. ST_CHARGING은 "충전 중 유지"를 뜻한다.
 * auto_start는 예약에 의한 시작이다. */
static state_t next_state(conn_t *c, const conn_in_t *ci, int auto_start, int other_charging,
                          int tripped)
{
    const int requesting = (ci->car == CAR_REQUEST);
    state_t next;

    if (ends_anyway(c, ci, &next)) {
        return next;
    }

    /* 여기부터 car는 1 또는 2 */
    if (c->state == ST_CHARGING) {
        if (!requesting || tripped) {
            return ST_PLUGGED;
        }
    }
    if (!c->need_reset) { /* 정전 뒤 복귀: 전원이 들어온 뒤 5분은 다른 무엇으로도 시작하지 않는다 */
        if (c->returning && !is_return_due()) {
            return ST_RETURN;
        }
        if (c->state == ST_RETURN) {
            /* 예약을 건너뛰게 해 둔 복귀 차는 시험 중에 복귀 대기로 돌아올 수 있다. 시험이 끝나야 붙는다 */
            return (c->fault != FAULT_NONE || !requesting || ci->test_block) ? ST_RETURN
                                                                              : ready_or_rest(c, ci);
        }
    }
    if (c->fault != FAULT_NONE) {
        return next_in_fault(c, ci);
    }
    if (c->state == ST_CHARGING) {
        return ci->has_room ? ST_CHARGING : rest_for_room(c, ci);
    }
    if (is_in_rest(c)) {
        if (is_cancelled(c, ci)) {
            return ST_PLUGGED;
        }
        count_room(c, ci);
        /* 붙이기 기다림에 온 쉬던 차는 이미 조건을 채웠으므로 여유가 이어지는지만 본다. */
        const int resumable = (c->state == ST_JOINING) ? ci->has_room : can_resume(c, ci);
        return (requesting && resumable) ? ST_READY : ST_RESTING;
    }
    if (c->state == ST_JOINING || c->state == ST_FAULT_HOLD) { /* 고장 쉼은 고장이 끝난 주기이다 */
        if (!requesting) {
            c->wait_cycles = 0;
            return ST_WAITING;
        }
        return ready_or_rest(c, ci);
    }
    if (ci->start_request || auto_start) {
        c->cut_in_left = (c->was_full && other_charging) ? CUT_IN_CYCLES : 0;
        if (requesting) {
            return ready_or_rest(c, ci);
        }
        c->wait_cycles = 0;
        return ST_WAITING;
    }
    if (c->state == ST_WAITING) {
        if (c->wait_cycles < WAIT_CYCLES) {
            c->wait_cycles++;
        }
        if (requesting) {
            return ready_or_rest(c, ci);
        }
        /* 예약으로 시작할 일이 남아 있으면 예약 시간이 끝날 때까지 기다린다. 우선이 걸려도 설정대로 본다. */
        return (c->wait_cycles >= WAIT_CYCLES && !(ci->sched_set != 0 && c->auto_pending))
                   ? ST_PLUGGED : ST_WAITING;
    }
    return ST_PLUGGED;
}

/* 둘 다 쉬다가(붙이기 기다림은 빼고) 이번 주기에 붙을 차례를 정한다 */
static int both_were_resting(void)
{
    return is_in_rest(&conns[0]) && conns[0].state != ST_JOINING &&
           is_in_rest(&conns[1]) && conns[1].state != ST_JOINING;
}

/* 둘이 같은 주기에 붙을 차례가 되었을 때 나중에 붙을 커넥터를 정한다. 함께 붙으면 -1.
 * started는 이번 주기에 시작 요청이나 예약 시작이 있었는지이다. */
static int pick_later(const conn_in_t ci[CONNECTORS], const int started[CONNECTORS], int32_t now)
{
    const int p = prio_index(conns);

    if (p >= 0 && conns[p].cut_in_left > 0 && conns[1 - p].cut_in_left == 0) {
        return p; /* 우선이어도 끼어들기의 10분은 기다린다 */
    }
    if (conns[0].returning && conns[1].returning) {
        const int later = 1 - first_to_return(ci, now);
        conns[later].return_gap_left = RETURN_GAP_CYCLES;
        return later;
    }
    if (both_were_resting()) {
        /* 우선인 쪽 먼저. 없으면 신고 3-1: A 먼저. 단, A가 끼어들기를 기다리던 중이었으면 하던 B가 먼저
         * (신고 3-3) */
        const int later = (p >= 0) ? 1 - p
                          : (conns[0].cut_in_left > 0 && conns[1].cut_in_left == 0) ? 0 : 1;
        conns[later].stagger_left = REST_STAGGER_CYCLES;
        return later;
    }
    if (started[0] && started[1]) {
        conns[1].stagger_left = START_STAGGER_CYCLES; /* 신고 3-2 */
        return 1;
    }
    return -1;
}

/* 양보: i가 충전하거나 붙을 차례이면 쉬게 하고, 양보하는 동안은 여유 10초를 세지 않는다. */
static void yield(int i, const conn_in_t ci[CONNECTORS], state_t staged[CONNECTORS])
{
    conn_t *c = &conns[i];

    if (staged[i] == ST_CHARGING || staged[i] == ST_READY) {
        staged[i] = is_in_rest(c) ? ST_RESTING : begin_rest(c, REST_YIELD, ci[i].solar_short);
    }
    c->room_cycles = 0;
}

/* 신고 7-2: 집 여유로 두 대에 6A씩 줄 수 없으면 태양광 충분인 차 하나만 충전하고 일반 차는 양보한다.
 * 우선인 차가 있으면 yield_to_priority를 따른다. staged는 1단계 결과이다. */
static void yield_to_solar(const conn_in_t ci[CONNECTORS], state_t staged[CONNECTORS], int32_t room_da)
{
    if (ci[0].solar == ci[1].solar || room_da >= PAIR_ROOM_DA || prio_index(conns) >= 0) {
        return;
    }
    const int sun = ci[0].solar ? 0 : 1;
    const int other = 1 - sun;
    /* 다 찼던 차는 이때도 10분을 기다린 뒤에 끼어든다 (신고 3-3). 정전 뒤의 1분 간격도 같다 */
    const int cutting_in = (staged[other] == ST_CHARGING &&
                            (conns[sun].cut_in_left > 0 || conns[sun].return_gap_left > 0));

    if (ci[sun].solar_short ||
        !(staged[sun] == ST_CHARGING || (staged[sun] == ST_READY && !cutting_in))) {
        return;
    }
    yield(other, ci, staged);
}

/* 요청 8: 함께 충전할 수 없으면 우선인 차만 충전한다. 끼어들기의 10분, 뒤차의 30초, 정전 뒤의
 * 1분 간격은 우선이어도 기다린다. */
static void yield_to_priority(const conn_in_t ci[CONNECTORS], state_t staged[CONNECTORS],
                              const int started[CONNECTORS], int32_t room_da)
{
    const int p = prio_index(conns);

    if (p < 0 || !cannot_share(conns, ci, p, room_da)) {
        return;
    }
    const int other = 1 - p;

    if (staged[p] == ST_READY) {
        /* 같은 순간에 시작하면 우선인 B도 A 다음이다 (신고 3-2). 정전 뒤 함께 이어 갈 때는 우선이 먼저이다 */
        const int b_after_a = (p == 1 && staged[0] == ST_READY && started[0] && started[1] &&
                               !both_were_resting() && !(conns[0].returning && conns[1].returning));

        if (conns[p].cut_in_left > 0 || b_after_a ||
            (staged[other] == ST_CHARGING &&
             (conns[p].stagger_left > 0 || conns[p].return_gap_left > 0))) {
            return;
        }
    } else if (staged[p] != ST_CHARGING) {
        return;
    }
    yield(other, ci, staged);
}

/* 5절 2단계: 다른 쪽이 충전하는 동안 붙을 차례인 커넥터. 남은 시간이 다 되면 붙인다.
 * 우선이 바뀌면 하던 쪽을 새 몫으로 낮춘 뒤 다시 1초를 기다린다. */
static state_t join(conn_t *c, int prio_changed)
{
    if (c->state == ST_JOINING) {
        c->join_left--;
        if (prio_changed) {
            c->join_left = max_i32(c->join_left, JOIN_CYCLES);
        }
    } else {
        c->join_left = max_i32(max_i32(JOIN_CYCLES, c->return_gap_left),
                               max_i32(c->stagger_left, c->cut_in_left));
        c->from_rest = is_in_rest(c);
    }
    return (c->join_left <= 0) ? ST_CHARGING : ST_JOINING;
}

/* 감속 상한과 되돌리는 중을 이번 주기의 상태에 맞춘다. 새 상한은 set_offers에서 정한다. */
static void update_derating(conn_t *c, state_t next)
{
    if (next != ST_CHARGING) {
        c->restoring = 0;
    }
    if (is_ended(next)) {
        c->derate_da = 0;
    } else if (!c->hot && c->derate_da > 0) {
        c->derate_da = 0;
        c->restoring = (c->state == ST_CHARGING && next == ST_CHARGING);
    }
}

/* 이번 주기에 충전 중이 된 커넥터의 내는 값. 뜨거운데 감속 상한이 없으면 원래 줄 값으로 상한을 정한다. */
static int32_t starting_da(conn_t *c, int32_t value_da)
{
    c->derate_da = derate_limit_da(c, value_da);
    return apply_limit_da(value_da, c->derate_da);
}

/* 똑같이 나누기 (4절): 나누는 커넥터가 하나이거나, 둘 다 우선이 아닐 때 */
static void split_equally(conn_t cs[CONNECTORS], const state_t next[CONNECTORS],
                          const int continued[CONNECTORS], int32_t share_da, int32_t offer_da[CONNECTORS])
{
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &cs[i];
        const conn_t *other = &cs[1 - i];

        if (next[i] != ST_CHARGING) {
            offer_da[i] = 0;
        } else if (continued[i]) {
            offer_da[i] = apply_limit_da(continued_da(c, share_da), c->derate_da);
        } else if (continued[1 - i] && other->derate_da == 0 && !other->restoring) {
            /* 새로 붙는 쪽은 하던 쪽과 같은 값에서 시작한다. 하던 쪽이 감속 때문에 낮으면 따르지 않는다. */
            offer_da[i] = starting_da(c, continued_da(other, share_da));
        } else {
            offer_da[i] = starting_da(c, share_da);
        }
    }
    for (int i = 0; i < CONNECTORS; i++) {
        if (offer_da[i] == share_da || offer_da[i] == offer_da[1 - i]) {
            cs[i].restoring = 0;
        }
    }
}

/* 우선 나누기 (4절): 둘이 나누고 p가 우선일 때. 함께 충전 불가이면 부르지 않는다. */
static void split_by_priority(conn_t cs[CONNECTORS], const conn_in_t ci[CONNECTORS],
                              const state_t next[CONNECTORS], const int continued[CONNECTORS], int p,
                              int32_t room_da, int32_t spare_da, int32_t offer_da[CONNECTORS])
{
    const int q = 1 - p;
    int32_t p_cap_da = apply_limit_da(ci[p].cable_da, cs[p].derate_da);
    int32_t q_cap_da = apply_limit_da(ci[q].cable_da, cs[q].derate_da);

    if (ci[q].solar) {
        q_cap_da = min_da(q_cap_da, max_i32(spare_da, SOLAR_MIN_DA));
    }

    /* 우선인 쪽: 3분의 2와, 다른 쪽이 받을 수 없는 것 */
    const int32_t p_share_da = (room_da >= PRIO_ROOM_DA)
                                   ? min_da(p_cap_da, room_da - min_da(q_cap_da, room_da / 3))
                                   : p_cap_da;
    int32_t p_da = p_share_da; /* 붙기 전 1초 동안은 붙은 것으로 보고 다른 쪽을 낮춘다 */

    if (continued[p]) {
        p_da = continued_da(&cs[p], p_share_da);
    } else if (next[p] == ST_CHARGING) {
        p_da = starting_da(&cs[p], p_share_da);
        p_cap_da = apply_limit_da(p_cap_da, cs[p].derate_da);
    }
    if (p_da == p_share_da) {
        cs[p].restoring = 0;
    }

    /* 다른 쪽: 우선인 쪽의 절반. 우선인 쪽이 더 못 받거나 되돌리는 중이면 남는 것을 다 받는다. */
    int32_t q_share_da = min_da(q_cap_da, room_da - p_da);

    if (p_da != p_cap_da && !cs[p].restoring) {
        q_share_da = min_da(q_share_da, max_i32(p_da / 2, PRIO_OTHER_MIN_DA));
    }
    offer_da[p] = (next[p] == ST_CHARGING) ? p_da : 0;
    offer_da[q] = (next[q] != ST_CHARGING) ? 0
                  : continued[q]           ? continued_da(&cs[q], q_share_da)
                                           : starting_da(&cs[q], q_share_da);
    if (offer_da[q] == q_share_da || offer_da[q] == offer_da[p]) {
        cs[q].restoring = 0;
    }
}

/* 내주는 전류 (4절). cs의 상태와 offer_da는 아직 직전 주기의 것이고, 여기서 offer_da를 새로 정한다.
 * 충전을 이어 가는 커넥터의 전류를 낮추었으면 1을 돌려준다. */
static int set_offers(conn_t cs[CONNECTORS], const conn_in_t ci[CONNECTORS],
                      const state_t next[CONNECTORS], int32_t room_da, int32_t spare_da)
{
    const int p = prio_index(cs);
    const int apart = (p >= 0 && cannot_share(cs, ci, p, room_da));
    int sharing[CONNECTORS];
    int continued[CONNECTORS];
    int32_t offer_da[CONNECTORS];
    int lowered = 0;

    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &cs[i];

        /* 붙이기 기다림은 마지막 1초 동안만 몫을 나눈다. 그 전이나, 붙으면 하던 쪽이 양보할 때는 하던 쪽이
         * 혼자 쓴다. */
        sharing[i] = (next[i] == ST_CHARGING ||
                      (next[i] == ST_JOINING && c->join_left <= JOIN_CYCLES && !apart));
        continued[i] = (c->state == ST_CHARGING && next[i] == ST_CHARGING);
        update_derating(c, next[i]);
        if (continued[i]) {
            c->derate_da = derate_limit_da(c, c->offer_da);
            if (c->derate_da > 0) {
                c->restoring = 0; /* 되돌리다가 다시 뜨거워졌다 */
            }
        }
    }
    if (p >= 0 && sharing[0] && sharing[1]) {
        split_by_priority(cs, ci, next, continued, p, room_da, spare_da, offer_da);
    } else {
        split_equally(cs, next, continued, share_da_of(ci, sharing, room_da, spare_da), offer_da);
    }
    for (int i = 0; i < CONNECTORS; i++) {
        lowered |= (continued[i] && offer_da[i] < cs[i].offer_da);
        cs[i].offer_da = offer_da[i];
    }
    return lowered;
}

/* 6절 "바로 끊기"의 조건 중 두 커넥터에 공통인 것 (초과 여부만 커넥터마다 본다) */
static int instant_trip_armed(const conn_in_t ci[CONNECTORS], int32_t room_da, int32_t spare_da)
{
    static const state_t both[CONNECTORS] = { ST_CHARGING, ST_CHARGING };
    const int p = prio_index(conns);
    conn_t trial[CONNECTORS];
    int32_t meas_sum_da = 0;

    if (lowered_age <= LOWERED_CYCLES) {
        return 0;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        const conn_t *c = &conns[i];
        state_t ignored;

        if (c->state != ST_CHARGING || ci[i].car != CAR_REQUEST || c->fault != FAULT_NONE ||
            ends_anyway(c, &ci[i], &ignored)) {
            return 0;
        }
        if (ci[i].meas_da > 0) {
            meas_sum_da += min_da(ci[i].meas_da, MEAS_MAX_DA);
        }
        trial[i] = *c;
    }
    if (meas_sum_da <= room_da || (p >= 0 && cannot_share(conns, ci, p, room_da))) {
        return 0;
    }
    return !set_offers(trial, ci, both, room_da, spare_da); /* 이번 주기에 낮추게 되면 아니다 */
}

static int32_t lamp_of(const conn_t *c)
{
    if (c->fault != FAULT_NONE) { /* 잠금이 풀려 있어 차를 빼도 된다 (4절) */
        return (c->state == ST_EMPTY || c->state == ST_DONE) ? (int32_t)c->state : ST_PLUGGED;
    }
    /* 잠겨 있으면 빼도 되는 것으로 보이는 "차가 꽂혀 있음"을 내지 않는다 (2절 11번) */
    if (c->state > ST_WAITING || (c->state == ST_PLUGGED && c->lock)) {
        return LAMP_WAIT;
    }
    return (int32_t)c->state;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t ci[CONNECTORS] = {
        { .car = in->car_a, .start_btn = in->start_btn_a, .stop_btn = in->stop_btn_a,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da, .sched_set = in->sched_on_a,
          .leak = in->leak_a, .temp_dc = in->temp_a_dc, .solar_set = in->solar_on_a,
          .prio_btn = in->prio_btn_a, .test_btn = in->test_btn_a,
          .sched_start = in->sched_start_a_min, .sched_end = in->sched_end_a_min },
        { .car = in->car_b, .start_btn = in->start_btn_b, .stop_btn = in->stop_btn_b,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da, .sched_set = in->sched_on_b,
          .leak = in->leak_b, .temp_dc = in->temp_b_dc, .solar_set = in->solar_on_b,
          .prio_btn = in->prio_btn_b, .test_btn = in->test_btn_b,
          .sched_start = in->sched_start_b_min, .sched_end = in->sched_end_b_min }
    };
    const int service = (in->service_key == 1);
    const int32_t total_da = update_total_da(in);
    const int32_t spare_da = (in->solar_spare_da >= 0 && in->solar_spare_da <= SOLAR_MAX_DA)
                                 ? in->solar_spare_da : 0;
    int started[CONNECTORS];
    state_t staged[CONNECTORS];
    state_t next[CONNECTORS];

    if (lowered_age <= LOWERED_CYCLES) {
        lowered_age++;
    }

    if (power_cycles < 0) {
        restore_saved(in, ci);
    }
    if (power_cycles < RETURN_CYCLES) {
        power_cycles++;
    }

    update_clock(in->clock_min);
    for (int i = 0; i < CONNECTORS; i++) {
        update_extension(&conns[i], &ci[i], in->clock_min, in->outage_min);
        ci[i].window = judge_window(in->clock_min, ci[i].sched_start, ci[i].sched_end);
        if (ci[i].window == WINDOW_OUT && extension_left_min(&conns[i]) > 0) {
            ci[i].window = WINDOW_IN;
        }
    }
    apply_settings(ci); /* 0단계에서는 직전 주기까지의 우선을 따른다 */

    update_faults(in->reset_btn, service, ci);

    /* 시험 전류를 먼저 뺀다. 충전에 관한 규칙은 모두 남은 집 여유를 쓴다. */
    const int32_t room_da = total_da - TEST_DA * update_tests(service, total_da, ci);

    /* 0단계: 카드 */
    expire_cards(ci);
    update_card_reader(in->card_id, ci);
    for (int i = 0; i < CONNECTORS; i++) {
        read_buttons(&conns[i], &ci[i]);
    }
    authorize(ci);
    for (int i = 0; i < CONNECTORS; i++) {
        if (!resume_return(&conns[i], &ci[i])) {
            check_recheck(&conns[i], &ci[i]);
        }
    }

    for (int i = 0; i < CONNECTORS; i++) {
        update_auto_pending(&conns[i], &ci[i]);
    }
    const int prio_changed = update_priority(ci);
    apply_settings(ci);

    judge_solar(ci, total_da, room_da, spare_da);
    const int armed = instant_trip_armed(ci, room_da, spare_da);

    /* 1단계: 커넥터마다 따로 */
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];

        /* 과전류 (6절) */
        const int over = is_over(c, &ci[i]);
        c->over_cycles = over ? c->over_cycles + 1 : 0;
        const int tripped = (c->over_cycles > OVER_MAX_CYCLES) || (over && armed);

        /* 쉬기 시작한 뒤로 지난 시간: 상태와 관계없이 매 주기 센다. */
        if (c->rest_age <= REST_WINDOW_CYCLES) {
            c->rest_age++;
        }
        if (c->older_rest_age <= REST_WINDOW_CYCLES) {
            c->older_rest_age++;
        }

        if (c->stagger_left > 0) {
            c->stagger_left--;
        }
        if (c->cut_in_left > 0) {
            c->cut_in_left--;
        }
        if (c->return_gap_left > 0) {
            c->return_gap_left--;
        }

        /* 예약 (3절) */
        const int auto_start = is_auto_start(c, &ci[i]);
        if (auto_start) {
            clear_recheck(c); /* 예약으로 시작할 때는 카드를 다시 대지 않아도 된다 */
        }
        started[i] = ci[i].start_request || auto_start;
        if (started[i] && is_ended(c->state) && !ci[i].authorized && !ci[i].rechecked) {
            c->card_minute = clock_total; /* 카드를 새로 대지 않고 걸었으면 건 때부터 24시간을 잰다 */
        }

        staged[i] = next_state(c, &ci[i], auto_start, conns[1 - i].state == ST_CHARGING,
                               tripped);
        settle_auto_pending(c, &ci[i], staged[i], tripped);
    }

    /* 2단계: 두 커넥터의 1단계 결과만 보고 붙인다. */
    yield_to_solar(ci, staged, room_da);
    yield_to_priority(ci, staged, started, room_da);
    if (staged[0] == ST_READY && staged[1] == ST_READY && ci[0].solar && ci[1].solar &&
        spare_da < solar_pair_need_da(room_da)) {
        /* 태양광이 한 대 몫만 남는다: A만 붙는다. B가 쉬던 차이면 같은 쉼이 이어진다. */
        staged[1] = is_in_rest(&conns[1]) ? ST_RESTING : begin_rest(&conns[1], REST_SOLAR, 1);
    }
    const int later = (staged[0] == ST_READY && staged[1] == ST_READY)
                          ? pick_later(ci, started, in->clock_min) : -1;
    for (int i = 0; i < CONNECTORS; i++) {
        if (staged[i] != ST_READY) {
            next[i] = staged[i];
        } else if (i == later || staged[1 - i] == ST_CHARGING) {
            next[i] = join(&conns[i], prio_changed);
        } else {
            next[i] = ST_CHARGING;
        }
    }

    release_priority(ci, next);
    if (set_offers(conns, ci, next, room_da, spare_da)) {
        lowered_age = 0;
    }

    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];

        c->state = next[i];
        if (next[i] == ST_DONE) {
            c->was_full = 1;
        } else if (next[i] == ST_EMPTY || next[i] == ST_CHARGING) {
            c->was_full = 0;
        }
        if (next[i] == ST_CHARGING) {
            c->auto_pending = 0;
            c->charged = 1;
            c->card_used = 1;
            if (ci[i].solar_short) {
                c->boost_cycles++; /* 여유 있음이 BOOST_CYCLES에서 막으므로 넘치지 않는다 */
            }
            c->lock = 1; /* 한번 잠기면 인증 카드를 다시 대거나 차가 없어질 때만 풀린다 */
        } else if (is_ended(next[i])) {
            c->charged = 0;
            c->boost_cycles = 0; /* 충전이 끝났다. 새로 걸면 새로 10분이다 */
        }
        if (next[i] == ST_CHARGING || is_ended(next[i])) { /* 충전을 시작했거나 요청이 없어졌다 */
            c->stagger_left = 0;
            c->cut_in_left = 0;
        }
        /* 다시 잠갔거나, 인증이나 이어 갈 일이 없어지면 주인 보호도 끝난다 (3절) */
        if (c->lock || c->user == 0 || (is_ended(next[i]) && !c->auto_pending)) {
            c->owner_guard = 0;
        }
    }
    settle_return(conns);

    out->relay_a = (conns[0].testing || conns[0].state == ST_CHARGING);
    out->offer_a_da = conns[0].testing ? TEST_DA : conns[0].offer_da;
    out->lamp_a = lamp_of(&conns[0]);
    out->relay_b = (conns[1].testing || conns[1].state == ST_CHARGING);
    out->offer_b_da = conns[1].testing ? TEST_DA : conns[1].offer_da;
    out->lamp_b = lamp_of(&conns[1]);
    out->card_msg = card_msg;
    out->lock_a = conns[0].lock;
    out->user_a = conns[0].user;
    out->lock_b = conns[1].lock;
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
}
