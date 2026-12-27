/* 충전 제어기 (커넥터 A, B). 동작 기준은 requirements.md.
 * 주석의 "n번"은 그 5절의 처리 순서, "Rn"은 2절의 요구사항 번호, "Wn", "Xn", "Yn", "Zn", "Jn", "Mn", "Ln"은
 * 8절의 결정 번호이다. */
#include "controller.h"

#include <stdbool.h>

#define OFFER_MAX_DA      320  /* 내보내는 전류의 상한, 0.1A. 집 전체 한도와 별개로 항상 적용한다 */
#define OFFER_MIN_DA       60  /* 이보다 낮게는 충전하지 않는다, 0.1A */
#define RISE_STEP_DA        1  /* 여유가 늘 때 한 주기에 올리는 양, 0.1A (1초에 1.0A) */
#define OVER_MARGIN_DA     10  /* 내준 전류보다 이만큼까지 더 쓰는 것은 괜찮다, 0.1A */
#define OVER_LIMIT_TICKS   50  /* 첫 초과 주기를 0으로 세어 여기까지 허용 (5초) */
#define WAIT_LIMIT_TICKS  600  /* 시작 요청 주기를 0으로 세어 여기까지 기다림 (60초) */

#define LIMIT_MIN_DA            100  /* 집 한도가 이 범위 밖이면 이상값으로 본다, 0.1A */
#define LIMIT_MAX_DA           1000
#define LIMIT_DEFAULT_DA        200  /* 집 한도가 이상값일 때 대신 쓰는 한도, 0.1A */
#define LOAD_MIN_DA               0  /* 집 사용량이 이 범위 밖이면 센서 이상으로 본다, 0.1A */
#define LOAD_MAX_DA            1000
#define LOAD_HOLD_TICKS         600  /* 센서 이상 때 마지막 정상값을 쓰는 시간 (60초) */
#define RESUME_TICKS            100  /* 쉬다가 이으려면 여유가 이어져야 하는 시간 (10초) */
#define LONG_REST_TICKS        3000  /* 긴 쉼의 최소 시간 (5분) */
#define REST_WINDOW_TICKS     36000  /* 쉰 횟수를 세는 기간 (1시간) */
#define LONG_REST_COUNT           3  /* 기간 안에 이만큼 쉬었으면 긴 쉼 */
#define SPLIT_MIN_DA            120  /* 함께 이을 때 여유가 이보다 적으면 차례를 두지 않는다, 0.1A (R25) */
#define PRIO_SPLIT_MIN_DA       180  /* 여유가 이보다 적으면 나누지 않고 우선 쪽에 다 준다, 0.1A (R58) */
#define JOIN_TICKS               10  /* 먼저 충전하던 쪽을 낮춘 뒤 새 릴레이를 붙이기까지 (1초, R22) */
#define START_ORDER_TICKS       290  /* 함께 시작할 때 B의 순서 대기. 합류 대기를 더해 30초 (R24) */
#define RESUME_ORDER_TICKS       90  /* 함께 이을 때 나중 쪽의 순서 대기. 합류 대기를 더해 10초 (R25) */
#define REFILL_ORDER_TICKS     5990  /* 재충전 대기의 순서 대기. 합류 대기를 더해 10분 (R26) */
#define DAY_MIN              1440  /* 하루, 분. 시각은 0 이상이고 이보다 작아야 한다 */
#define GRACE_JOIN_TICKS         10  /* 합류로 낮춘 뒤 즉시 끊지 않는 시간 (1초, R23) */
#define GRACE_HOME_TICKS         50  /* 집의 여유나 햇빛이 줄거나 뜨겁거나 우선 때문에 낮춘 뒤 즉시 끊지 않는 시간 (5초, R23) */
#define CARD_NONE                 0
#define CARD_MIN                  1  /* 등록된 카드의 번호 범위 */
#define CARD_MAX                 50
#define CARD_LIMIT_TICKS       6000  /* 카드를 댄 주기를 0으로 세어 여기까지 유효 (10분, R32) */
#define MSG_HOLD_TICKS           20  /* 카드를 뗀 뒤나 시작을 거절한 뒤 안내를 표시하는 시간 (2초) */
#define TEMP_FAULT_DC           900  /* 이보다 높으면 과열 고장, 0.1도 (R41) */
#define TEMP_HOT_DC             800  /* 이보다 높으면 전류를 절반으로 낮춘다, 0.1도 (R46) */
#define TEMP_COOL_DC            750  /* 이보다 낮아지면 전류를 되돌린다, 0.1도 (R47) */
#define FAULT_CLEAR_TICKS       600  /* 원인이 이만큼 없으면 고장을 끝낸다 (1분, R43) */
#define FAULT_RESET_COUNT         3  /* 이 횟수째 고장부터는 리셋을 기다린다 (R44) */
#define SOLAR_VALID_MAX_DA      500  /* 햇빛이 0부터 여기까지가 아니면 0으로 본다, 0.1A (Y7) */
#define SOLAR_READY_TICKS       600  /* 시작하거나 이으려면 햇빛이 이어져야 하는 시간 (60초, R51) */
#define SOLAR_BOOST_TICKS      6000  /* 요청 하나에서 모자란 햇빛을 보탤 수 있는 시간 (10분, R52) */
#define SUN_WAIT_LIMIT_MIN   DAY_MIN  /* 한 번도 충전하지 못한 채 햇빛을 기다리는 시간, 분 (24시간, 신고 7-1) */
#define CLOCK_UNKNOWN          (-1)
#define MINUTE_TICKS            600  /* 1분 */
#define OUTAGE_MAX_MIN        10000  /* 정전 시간이 0부터 여기까지가 아니면 이상값으로 본다, 분 */
#define RESTORE_TICKS          3000  /* 전기가 들어온 뒤 이어서 충전하기까지 (5분, R63) */
#define RESTORE_GAP_TICKS       600  /* 되살린 두 대의 시작 간격 (1분, R64) */
#define TEST_DA                  60  /* 시험 전류, 0.1A (R71) */
#define TEST_TICKS             1200  /* 시험 시간 (2분, R71) */
#define HOLD_LIMIT_TICKS       6000  /* 카드로 멈춘 뒤 시작 버튼으로 되돌릴 수 있는 시간 (10분, R67) */

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { CONN_A, CONN_B, CONN_COUNT };

typedef enum {
    ST_EMPTY,     /* 차 없음 */
    ST_PLUGGED,   /* 꽂힘 */
    ST_SCHEDULED, /* 예약 대기: 예약 시간 밖이라 시작 시각을 기다림 (R28) */
    ST_CHARGING,  /* 충전 중 */
    ST_DONE,      /* 완료 */
    ST_WAITING,   /* 기다림: 차의 준비를 기다림 */
    ST_RESTING,   /* 쉼: 집의 여유나 햇빛, 또는 고장이 없어지기를 기다림 */
    ST_ORDERED,   /* 순서 대기: 함께 시작하거나 잇는 먼저 쪽의 다음 차례, 또는 재충전 대기 */
    ST_JOINING    /* 합류 대기: 다른 쪽의 전류를 낮추고 1초를 기다림 */
} state_t;

/* "순서 대기"로 들어간 까닭 */
typedef enum {
    ORDER_START,   /* 함께 시작함 (R24) */
    ORDER_RESUME,  /* 함께 이음 (R25) */
    ORDER_REFILL   /* 재충전 대기 */
} order_t;

/* 카드 리더의 안내 (card_msg) */
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };

/* 고장 표시 (fault_a) */
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_HEAT = 2 };

/* 이번 주기의 시각과 예약 설정의 관계 (4절 예약) */
typedef enum {
    SCHED_OFF,      /* 예약이 꺼져 있음 */
    SCHED_INSIDE,   /* 예약 시간 안 */
    SCHED_OUTSIDE,  /* 예약 시간 밖 */
    SCHED_INVALID   /* 시각이나 설정이 이상함. 시간 밖처럼 충전하지 않는다 */
} sched_t;

/* 커넥터 하나의 이번 주기 입력 */
typedef struct {
    int32_t car;
    bool    start;      /* 버튼이 눌려 있는가 */
    bool    stop;       /* 시험 정지 표시가 켜져 있으면 눌리지 않은 것으로 한다 */
    bool    stop_raw;   /* 실제로 눌려 있는가. 시험을 끝내는 데와 다음 주기의 비교에 쓴다 */
    bool    test;       /* 시험 버튼 */
    bool    test_new;
    bool    was_testing; /* 직전 주기까지 시험 중이었는가 */
    bool    start_new;  /* 새로 눌렸는가. 고장 중이거나 본인 멈춤이 있으면 버린다 */
    bool    stop_new;
    bool    prio;       /* 우선 버튼 */
    bool    prio_new;
    bool    released;   /* 예약을 기다리던 중에 예약이 꺼졌거나(R40) 우선이 걸렸는가(R59).
                         * 본인 멈춤이 있으면 버린다 */
    int32_t cable_da;
    int32_t meas_da;
    bool    leak;
    int32_t temp_dc;
    bool    sched_on;   /* 예약 설정 */
    int32_t sched_start;
    int32_t sched_end;
    sched_t sched_plain; /* 연장을 뺀 예약 판정 */
    sched_t sched;      /* 연장(R65)까지 넣은 예약 판정. 실제 설정으로 구하며 우선이 걸려 있어도
                         * 바뀌지 않는다 */
    int32_t sched_left; /* 예약 시간 안일 때 끝날 때까지 남은 분 (R64) */
    bool    solar_on;   /* 태양광 모드 설정 */
    bool    solar;      /* 태양광 적용: 태양광 모드이고 예약과 우선이 없음 (R54, R59, Y1) */
} conn_in_t;

/* 커넥터마다 따로 기억하는 것. 지난 시간은 모두 필요한 만큼만 세고 멈추므로
 * 오래 켜 두어도 넘치지 않는다. */
typedef struct {
    state_t state;
    bool    prev_start;     /* 지난 주기에 시작 버튼이 눌려 있었는가 */
    bool    prev_stop;      /* 지난 주기에 정지 버튼이 눌려 있었는가 */
    bool    prev_prio;      /* 지난 주기에 우선 버튼이 눌려 있었는가 */
    bool    prio;           /* 우선 (R57). is_active인 상태에서만, 한 번에 한 커넥터에만 걸려 있다 */
    int32_t user;           /* 인증 카드. 없으면 CARD_NONE */
    bool    confirmed;      /* 인증이 확정되어 10분 제한이 없는가 (R32) */
    int32_t user_ticks;     /* 확정되지 않은 인증: 카드를 댄 뒤 지난 주기 수 */
    bool    locked;         /* 잠금 (R34). 켜져 있으면 인증은 늘 확정되어 있다 */
    bool    rejected;       /* 이번 주기에 인증이 없어 시작을 무시했는가 */
    bool    sched_done;     /* 예약 마침 표시: 이번 예약 시간에는 자동으로 시작하지 않는다 (R30) */
    bool    sched_skip;     /* 다가올 예약 시간을 건너뛴다 (R39) */
    bool    requested;      /* 이번 주기에 시작 요청을 받아 "기다림"으로 갔는가 */
    int32_t wait_ticks;     /* "기다림": 시작 요청 뒤 지난 주기 수. WAIT_LIMIT_TICKS를 넘으면 멈춤 */
    int32_t turn_ticks;     /* "순서 대기"나 "합류 대기"로 들어간 뒤 지난 주기 수 */
    order_t order;          /* "순서 대기"로 들어간 까닭 */
    bool    was_full;       /* 꽂힌 차가 다 찬 뒤 아직 다시 충전하지 않았는가 */
    int32_t refill_ticks;   /* 재충전 대기의 남은 주기 수. 기다리다 쉬어도 이어서 센다 */
    int32_t over_ticks;     /* 끊김 없이 이어진 초과 주기 수 (첫 초과 주기가 1) */
    int32_t grace_ticks;    /* 전류를 막 낮춘 직후로 보는 남은 주기 수 (R23) */
    int32_t fault;          /* 고장. 없으면 FAULT_NONE (R41) */
    int32_t fault_count;    /* 차가 꽂혀 있는 동안 난 고장의 수 (R44) */
    bool    need_reset;     /* 리셋을 기다리는가. 켜져 있으면 늘 고장 중이다 */
    int32_t clear_ticks;    /* 고장 중에 원인이 끊김 없이 없었던 주기 수 */
    bool    stop_ignored;   /* 정지 무시 표시: 고장 중에 누른 정지를 아직 떼지 않았다 (R48) */
    bool    start_missed;   /* 놓친 시작 표시: 리셋을 기다리다 예약 시작 시각이 지나갔다 (R49) */
    sched_t last_sched;     /* 지난 예약 판정. SCHED_INVALID는 넣지 않으며 SCHED_OFF는 "없음" */
    bool    hot;            /* 뜨거움 표시 (R46) */
    bool    hot_new;        /* 그 표시가 이번 주기에 켜졌는가 */
    int32_t heat_cap_da;    /* 열 상한. 없으면 0 */
    int32_t boost_ticks;    /* 보탠 시간: 이 요청에서 햇빛이 모자란 채 충전한 주기 수 (R52) */
    bool    charged;        /* 이 인증으로 한 번이라도 충전했는가 (신고 7-1) */
    int32_t asked_min;      /* 시작 요청 뒤 clock_min으로 지난 시간, 분. SUN_WAIT_LIMIT_MIN에서 멈춤 */
    int32_t asked_clock;    /* 그 시간을 마지막으로 잰 시각. 아직 모르면 CLOCK_UNKNOWN */
    int32_t last_offer_da;  /* 직전 주기에 내보낸 전류. 0이면 충전 중이 아니었음 */
    int32_t good_ticks;     /* 쉬는 동안 여유가 끊김 없이 이어진 주기 수 (첫 주기가 1) */
    int32_t rest_ticks;     /* 쉬기 시작한 뒤 지난 주기 수 */
    bool    long_rest;      /* 이번 쉼이 긴 쉼인가 */
    /* 쉰 기록: 여유가 모자라 충전을 쉰 뒤 지난 주기 수. [0]이 가장 최근이고,
     * REST_WINDOW_TICKS를 넘은 값은 기록이 없는 것과 같다. */
    int32_t rest_age[LONG_REST_COUNT];
    /* 정전 뒤 이어서 하기 (4절 정전) */
    bool    restoring;      /* 복전 대기 표시: 되살린 뒤 아직 충전을 시작하지 않았다 */
    int32_t restart_ticks;  /* 복전 시작 주기 뒤 지난 주기 수. 없으면 RESTORE_GAP_TICKS (R64) */
    bool    held;           /* 복전 보류: 카드로 멈췄으나 시작 버튼으로 되돌릴 수 있다 (R67) */
    int32_t held_ticks;     /* 보류를 켜거나 다시 잰 뒤 지난 주기 수 */
    bool    held_locked;    /* 멈추기 전에 잠겨 있었는가 */
    bool    held_prio;      /* 멈추기 전에 우선이 걸려 있었는가 */
    bool    held_maint;     /* 멈추기 전에 정비 충전이었는가 */
    bool    saved_charging; /* 정전 직전에 충전 중이었는가 (R77) */
    bool    extend_pending; /* 연장을 아직 구하지 않았다. 예약 값이 정상이 되면 구한다 */
    bool    missed_pending; /* 되살린 리셋 기다림의 놓친 시작을 아직 따지지 않았다 (R66) */
    int32_t extend_min;     /* 연장: 복전 시각부터의 길이, 분. 없으면 0 (R65) */
    int32_t extend_from;    /* 복전 시각 */
    /* 정비 모드 (4절 정비 모드와 시험) */
    bool    prev_test;      /* 지난 주기에 시험 버튼이 눌려 있었는가 */
    bool    testing;        /* 시험 중인가. state와는 별개이며 그동안 "충전 중"이 되지 않는다 */
    int32_t test_ticks;     /* 시험을 시작한 뒤 지난 주기 수 */
    bool    test_stop;      /* 시험 정지 표시: 시험을 끝낸 정지를 아직 떼지 않았다 */
    bool    maint;          /* 정비 충전: 정비 모드에서 시작 버튼으로 건 요청이다 (R76) */
    bool    maint_restored; /* 복전 정비 충전: 열쇠를 되돌려도 끝나지 않는다 (R77) */
} conn_t;

static conn_t  conns[CONN_COUNT];
static int32_t home_cap_da;    /* 집의 여유와 햇빛에 따른 한 대의 상한. 충전 중에는 천천히만 오른다 */
static int32_t last_shared_da; /* 직전 주기의 공통 값. 열 상한을 적용하기 전의 전류 */
static int32_t last_sharers;   /* 직전 주기에 전류를 나누던 커넥터 수 */
static bool    last_split;     /* 직전 주기에 우선 나눔(R58)으로 나누었는가 */
static bool    same_request;   /* 두 커넥터의 마지막 시작 요청이 같은 주기였는가 (R24) */
static int32_t waiting_card;   /* 대기 카드: 아직 커넥터가 정해지지 않음. 없으면 CARD_NONE (R33) */
static int32_t waiting_ticks;  /* 대기 카드를 댄 뒤 지난 주기 수 */
static int32_t prev_card;      /* 지난 주기의 card_id */
static bool    prev_card_known; /* 전원이 들어온 뒤 첫 주기가 아닌가 */
static int32_t shown_msg;      /* 마지막 카드 안내 */
static int32_t msg_ticks;      /* 그 안내를 더 표시할 주기 수 */
static bool    prev_reset;     /* 지난 주기에 리셋 버튼이 눌려 있었는가 */
static int32_t load_da;        /* 집 사용량의 마지막 정상값 */
static int32_t load_age;       /* 그 뒤 지난 주기 수. LOAD_HOLD_TICKS를 넘으면 쓸 수 없음 */
static int32_t clock_now;      /* 이번 주기의 시각. 이상한 값이면 CLOCK_UNKNOWN */
static int32_t sun_da;         /* 이번 주기의 햇빛 */
static int32_t sun_one_ticks;  /* 햇빛이 한 대에 충분한 상태가 이어진 주기 수 (첫 주기가 1) */
static int32_t sun_two_ticks;  /* 햇빛이 두 대 기준 이상인 상태가 이어진 주기 수 (첫 주기가 1) */
static bool    service_mode;   /* 이번 주기에 정비 모드인가 (R69) */
static bool    first_step;     /* ctrl_init 뒤 첫 ctrl_step인가 */
static int32_t up_ticks;       /* 전기가 들어온 뒤 지난 주기 수. RESTORE_TICKS에서 멈춤 */
static int32_t up_day_ticks;   /* 같은 값을 하루로 나눈 나머지. 복전 시각을 구하는 데 쓴다 */

/* limit보다 하나 큰 값에서 멈추는 증가 */
static int32_t tick_up(int32_t ticks, int32_t limit)
{
    return (ticks <= limit) ? ticks + 1 : ticks;
}

static int32_t min_da(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

static void clear_rest_history(conn_t *c)
{
    for (int i = 0; i < LONG_REST_COUNT; i++) {
        c->rest_age[i] = REST_WINDOW_TICKS + 1;
    }
}

void ctrl_init(void)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i] = (conn_t){ .state = ST_EMPTY };
        conns[i].prev_start = true;  /* 전원이 들어오기 전부터 누르고 있던 시작은 무시한다 */
        conns[i].prev_stop = true;
        conns[i].prev_prio = true;
        conns[i].prev_test = true;
        conns[i].restart_ticks = RESTORE_GAP_TICKS;
        clear_rest_history(&conns[i]);
    }
    service_mode = false;
    first_step = true;
    up_ticks = 0;
    up_day_ticks = 0;
    home_cap_da = 0;
    last_shared_da = 0;
    last_sharers = 0;
    last_split = false;
    same_request = false;
    waiting_card = CARD_NONE;
    waiting_ticks = 0;
    prev_card = CARD_NONE;
    prev_card_known = false;
    shown_msg = MSG_NONE;
    msg_ticks = 0;
    prev_reset = true;
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;  /* 정상값을 받은 적 없음 */
    clock_now = CLOCK_UNKNOWN;
    sun_da = 0;
    sun_one_ticks = 0;
    sun_two_ticks = 0;
}

/* 0번: 센서의 마지막 정상값과 그 뒤 지난 시간을 갱신한다. */
static void update_load(int32_t home_load_da)
{
    if (home_load_da >= LOAD_MIN_DA && home_load_da <= LOAD_MAX_DA) {
        load_da = home_load_da;
        load_age = 0;
    } else {
        load_age = tick_up(load_age, LOAD_HOLD_TICKS);
    }
}

static bool load_known(void)
{
    return load_age <= LOAD_HOLD_TICKS;
}

/* 충전기가 쓸 수 있는 전류. 음수일 수 있다. */
static int32_t spare_da(int32_t home_limit_da)
{
    if (!load_known()) {
        return 0;
    }
    const bool limit_ok = home_limit_da >= LIMIT_MIN_DA && home_limit_da <= LIMIT_MAX_DA;
    return (limit_ok ? home_limit_da : LIMIT_DEFAULT_DA) - load_da;
}

/* 태양광 적용인 두 대가 함께 충전하는 데 필요한 햇빛. 집의 여유가 12A보다 적으면 둘에게
 * 주는 전류의 합도 여유까지이므로 그만큼만 있으면 된다 (4절 태양광). */
static int32_t sun_need_two(int32_t spare)
{
    const int32_t need = min_da(spare, 2 * OFFER_MIN_DA);
    return (need < OFFER_MIN_DA) ? OFFER_MIN_DA : need;
}

/* 0번: 햇빛과 그것이 이어진 시간. 차나 버튼, 태양광 모드와 관계없이 늘 잰다 (Y5). */
static void update_sun(int32_t solar_spare_da, int32_t spare)
{
    const bool valid = solar_spare_da >= 0 && solar_spare_da <= SOLAR_VALID_MAX_DA;

    sun_da = valid ? solar_spare_da : 0;
    sun_one_ticks = (sun_da >= OFFER_MIN_DA) ? tick_up(sun_one_ticks, SOLAR_READY_TICKS) : 0;
    sun_two_ticks = (sun_da >= sun_need_two(spare)) ? tick_up(sun_two_ticks, SOLAR_READY_TICKS) : 0;
}

static bool is_minute(int32_t min)
{
    return min >= 0 && min < DAY_MIN;
}

/* 0번: 지금이 예약 시간 안인가. 시작 시각의 1분은 들어가고 끝 시각의 1분은 들어가지 않는다. */
static sched_t sched_of(int32_t on, int32_t now, int32_t start, int32_t end)
{
    if (on == 0) {
        return SCHED_OFF;
    }
    if (!is_minute(now) || !is_minute(start) || !is_minute(end)) {
        return SCHED_INVALID;
    }
    /* 시작과 끝이 같으면 언제나 시간 밖이다 (W9) */
    const bool inside = (start <= end) ? (now >= start && now < end)
                                       : (now >= start || now < end);
    return inside ? SCHED_INSIDE : SCHED_OUTSIDE;
}

/* 예약이 켜져 있고 예약 시간 안이 아닌가 */
static bool is_outside(sched_t sched)
{
    return sched == SCHED_OUTSIDE || sched == SCHED_INVALID;
}

/* a에서 b까지의 분. 자정을 넘으면 다음 날의 b로 본다. */
static int32_t minutes_between(int32_t a, int32_t b)
{
    return ((b - a) % DAY_MIN + DAY_MIN) % DAY_MIN;
}

/* 카드 없는 정비 충전인가 (R76) */
static bool is_cardless(const conn_t *c)
{
    return c->maint && c->user == CARD_NONE;
}

/* 카드로 인증된 차가 정비 모드에서 예약 시간 밖에 충전하다 정전되었고 지금도 정비 모드이면
 * 정비 충전으로 이어서 한다 (R77). 카드로 멈춰 둔 동안이면 되돌릴 때 켜도록 기억만 한다. */
static void restore_maint(conn_t *c)
{
    if (c->held) {
        c->held_maint = true;
        return;
    }
    c->maint = true;
    if (c->state == ST_SCHEDULED) {
        c->long_rest = false;
        c->good_ticks = 0;
        c->rest_ticks = 0;
        c->state = ST_RESTING;
    }
}

/* 예약 값이 정상인 첫 주기에 한 번: 정전된 때를 구해 놓친 시작(R66)을 따지고 연장(R65)을 정한다. */
static void resolve_outage(conn_t *c, const conn_in_t *in, int32_t outage_min)
{
    const int32_t restored = minutes_between(up_day_ticks / MINUTE_TICKS, clock_now);
    const int32_t cut = minutes_between(outage_min % DAY_MIN, restored);
    const sched_t at_cut = sched_of(1, cut, in->sched_start, in->sched_end);
    const int32_t to_start = minutes_between(cut, in->sched_start);
    const bool missed = c->missed_pending && to_start >= 1 && to_start <= outage_min;

    if (c->missed_pending) {
        c->last_sched = missed ? SCHED_OUTSIDE : at_cut;
    }
    if (c->extend_pending && at_cut == SCHED_INSIDE && !missed) {
        c->extend_min = minutes_between(cut, in->sched_end);
        c->extend_from = restored;
    }
    if (c->extend_pending && c->saved_charging && service_mode &&
        at_cut == SCHED_OUTSIDE && in->sched_plain == SCHED_OUTSIDE) {
        restore_maint(c);
    }
}

/* 0번: 예약 판정과 연장. 예약 값이 잠깐 이상한 것만으로는 연장을 없애지 않는다. */
static void update_window(conn_t *c, conn_in_t *in, int32_t outage_min)
{
    in->sched_plain = sched_of(in->sched_on, clock_now, in->sched_start, in->sched_end);
    in->sched = in->sched_plain;
    in->sched_left = 0;
    if (in->sched_plain == SCHED_INVALID) {
        return;
    }
    if (in->sched_plain != SCHED_OFF && (c->extend_pending || c->missed_pending)) {
        resolve_outage(c, in, outage_min);
    }
    c->extend_pending = false;
    c->missed_pending = false;
    if (in->sched_plain == SCHED_OFF) {
        c->extend_min = 0;
        return;
    }
    if (in->sched_plain == SCHED_INSIDE) {
        in->sched_left = minutes_between(clock_now, in->sched_end);
    }
    const int32_t left = c->extend_min - minutes_between(c->extend_from, clock_now);
    if (c->extend_min > 0 && left > 0) {
        in->sched = SCHED_INSIDE;
        if (left > in->sched_left) {
            in->sched_left = left;
        }
    } else {
        c->extend_min = 0;
    }
}

/* 정전으로 늦춘 끝 시각을 없앤다. 아직 구하지 않았으면 구하지 않는다 (R65). */
static void drop_extension(conn_t *c)
{
    c->extend_pending = false;
    c->extend_min = 0;
}

/* 충전 요청을 끝낸다. 예약 시간 안이면 그 시간에는 저절로 다시 시작하지 않는다 (R30).
 * 카드 없는 정비 충전은 손님의 예약과 관계없으므로 예외이다 (R76). */
static void end_request(conn_t *c, sched_t sched)
{
    c->state = ST_PLUGGED;
    if (sched == SCHED_INSIDE && !is_cardless(c)) {
        c->sched_done = true;
    }
    drop_extension(c);
}

/* 정전 뒤 이어서 하기를 기다리는 "쉼"으로 간다 (R63). 여유의 10초는 이미 지난 것으로 치며,
 * 지금 여유가 모자라면 7번에서 처음부터 다시 잰다. */
static void enter_restore_rest(conn_t *c)
{
    c->long_rest = false;
    c->good_ticks = RESUME_TICKS + 1;
    c->rest_ticks = 0;
    c->state = ST_RESTING;
}

/* 시작 요청을 받는다. 인증 카드가 있거나 정비 충전일 때만 부른다. */
static void begin_request(conn_t *c)
{
    c->confirmed = c->user != CARD_NONE;
    c->state = ST_WAITING;
    c->wait_ticks = 0;
    c->boost_ticks = 0;
    c->asked_min = 0;
    c->asked_clock = clock_now;
    c->held = false;  /* 새 요청이 살아 있으므로 카드는 다시 멈추는 데 쓰인다 */
    if (c->restoring) {
        enter_restore_rest(c);
    } else {
        c->requested = true;
    }
}

static void clear_user(conn_t *c)
{
    c->user = CARD_NONE;
    c->confirmed = false;
    c->user_ticks = 0;
    c->charged = false;
    c->extend_pending = false;
}

/* 0번: 예약 표시들을 갱신한다. 값이 잠깐 이상해진 것(SCHED_INVALID)으로는 끄지 않는다. */
static void update_sched(conn_t *c, conn_in_t *in)
{
    /* 정지로 건너뛰거나 이미 끝낸 예약은 되살리지 않는다 */
    in->released = c->state == ST_SCHEDULED && in->sched == SCHED_OFF &&
                   !c->sched_done && !c->sched_skip;

    if (in->sched == SCHED_OFF || in->sched == SCHED_OUTSIDE) {
        c->sched_done = false;
    }
    if (in->sched == SCHED_INSIDE && c->sched_skip) {
        c->sched_done = true;  /* 건너뛸 예약 시간이 되었다 */
    }
    if (in->sched == SCHED_OFF || in->sched == SCHED_INSIDE) {
        c->sched_skip = false;
    }
}

static bool car_present(int32_t car)
{
    return car >= CAR_NOT_READY && car <= CAR_FULL;
}

/* 0번: 뜨거움 표시 (4절 뜨거울 때) */
static void update_hot(conn_t *c, int32_t temp_dc)
{
    const bool was_hot = c->hot;

    if (temp_dc > TEMP_HOT_DC) {
        c->hot = true;
    } else if (temp_dc < TEMP_COOL_DC) {
        c->hot = false;
    }
    c->hot_new = c->hot && !was_hot;
}

/* 0번: 고장 (R41, R43~R45). 차나 충전 요청이 없어도 갱신한다. */
static void update_fault(conn_t *c, const conn_in_t *in, bool reset_new)
{
    if (in->leak || in->temp_dc > TEMP_FAULT_DC) {
        if (c->fault == FAULT_NONE && car_present(in->car)) {
            c->fault_count++;
            c->need_reset = c->fault_count >= FAULT_RESET_COUNT;
        }
        c->fault = in->leak ? FAULT_LEAK : FAULT_HEAT;
        c->clear_ticks = 0;
    } else if (c->fault != FAULT_NONE) {
        if (c->need_reset) {
            if (reset_new) {
                c->fault = FAULT_NONE;
                c->fault_count = 0;
                c->need_reset = false;
            }
        } else if (c->clear_ticks >= FAULT_CLEAR_TICKS) {
            c->fault = FAULT_NONE;
        } else {
            c->clear_ticks++;
        }
    }
    if (c->need_reset) {
        c->prio = false;  /* 리셋한 뒤에 필요하면 다시 누른다 (R60) */
    }
    if (!car_present(in->car) && !c->need_reset) {
        c->fault_count = 0;
    }
}

/* 0번: 리셋을 기다리다 예약 시작 시각을 놓쳤는가 (R49). 예약 표시와 고장을 갱신한 뒤 부른다. */
static void update_missed(conn_t *c, sched_t sched)
{
    if (!c->need_reset || sched == SCHED_OFF || sched == SCHED_OUTSIDE) {
        c->start_missed = false;
    } else if (sched == SCHED_INSIDE && c->last_sched == SCHED_OUTSIDE) {
        c->start_missed = true;
        c->sched_done = true;
    }
    if (sched != SCHED_INVALID) {
        c->last_sched = sched;
    }
}

/* 0번: 고장 중의 버튼 (R48) */
static void update_fault_buttons(conn_t *c, conn_in_t *in)
{
    if (!in->stop) {
        c->stop_ignored = false;
    } else if (c->fault != FAULT_NONE) {
        c->stop_ignored = true;
    }
    if (c->fault != FAULT_NONE) {
        in->start_new = false;
    }
}

/* 본인 멈춤 (R35): 인증된 카드로 충전이나 요청을 끝내고 잠금을 푼다. */
static void owner_stop(conn_t *c, conn_in_t *in)
{
    /* 정전 뒤 이어서 하기를 기다리던 중이면 시작 버튼으로 되돌릴 수 있게 남겨 둔다 (R67) */
    const bool hold = c->restoring && !in->stop &&
                      (c->state != ST_SCHEDULED || in->sched == SCHED_INVALID);

    if (hold) {
        c->held = true;
        c->held_ticks = 0;
        c->held_locked = c->locked;
        c->held_prio = c->prio;
        c->held_maint = c->maint;
    }
    c->state = ST_PLUGGED;
    c->locked = false;
    c->prio = false;
    if (in->sched == SCHED_INSIDE || in->sched == SCHED_INVALID) {
        c->sched_done = true;  /* 시각이 잠깐 이상한 때였어도 되살아나지 않게 한다 */
    }
    if (!hold) {
        if (in->sched == SCHED_OFF) {
            clear_user(c);
        }
        in->start_new = false;
    }
    in->prio_new = false;
    in->released = false;
}

/* 충전 요청이 살아 있는 상태인가 */
static bool is_active(state_t s)
{
    return s == ST_CHARGING || s == ST_WAITING || s == ST_RESTING ||
           s == ST_ORDERED || s == ST_JOINING;
}

/* 정지 버튼이 충전이나 충전 요청을 취소하지 못하는가. 본인의 정지는 따로 본다 (R3, R48) */
static bool stop_blocked(const conn_t *c)
{
    return c->state == ST_CHARGING || (c->stop_ignored && is_active(c->state));
}

/* 인증 없는 차가 꽂혀 있는가. 카드 없는 정비 충전에는 인증하지 않는다 (R76) */
static bool needs_card(const conn_t *c, const conn_in_t *in)
{
    return c->user == CARD_NONE && car_present(in->car) && !c->maint;
}

/* 복전 보류를 되돌리지 않은 채 끈다. */
static void drop_hold(conn_t *c)
{
    if (c->held) {
        c->held = false;
        c->extend_pending = false;
    }
}

/* 0-1번 마: 카드로 멈춘 것을 시작 버튼으로 되돌린다 (R67). */
static void undo_hold(conn_t *c, conn_in_t *in, const conn_t *other)
{
    if (!c->held || !in->start_new || in->stop ||
        (in->car != CAR_NOT_READY && in->car != CAR_REQUEST)) {
        return;
    }
    c->held = false;
    c->confirmed = true;
    c->sched_done = false;
    c->sched_skip = false;
    c->locked = c->held_locked;
    c->prio = c->held_prio && !other->prio && !c->need_reset;
    c->maint = c->held_maint && service_mode;
    enter_restore_rest(c);
    in->start_new = false;
}

/* 0-1번 가: 10분이 지난 카드와 복전 보류를 없앤다. */
static void expire_cards(void)
{
    if (waiting_card != CARD_NONE && ++waiting_ticks > CARD_LIMIT_TICKS) {
        waiting_card = CARD_NONE;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->held && ++c->held_ticks > HOLD_LIMIT_TICKS) {
            drop_hold(c);
        }
        if (c->user != CARD_NONE && !c->confirmed && ++c->user_ticks > CARD_LIMIT_TICKS) {
            clear_user(c);
        }
    }
}

/* 0-1번 다: 등록된 카드를 새로 댔다. */
static void tap_card(conn_in_t in[CONN_COUNT], int32_t card)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        if (conns[i].held && conns[i].user == card) {
            conns[i].held_ticks = 0;
            conns[i].user_ticks = 0;
            return;
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const int other = CONN_COUNT - 1 - i;
        if (c->user != card) {
            continue;
        }
        if (c->locked || is_active(c->state)) {
            owner_stop(c, &in[i]);
            return;
        }
        if (c->confirmed) {
            return;  /* 예약을 걸어 두고 기다리는 중 */
        }
        if (!needs_card(&conns[other], &in[other])) {
            c->user_ticks = 0;
            return;
        }
        clear_user(c);  /* 커넥터를 다시 고르게 한다 */
    }
    if (conns[CONN_A].user != CARD_NONE && conns[CONN_B].user != CARD_NONE) {
        return;
    }
    waiting_card = card;
    waiting_ticks = 0;
}

/* 0-1번 라: 대기 카드가 갈 커넥터. 아직 정할 수 없으면 CONN_COUNT (R33) */
static int card_target(const conn_in_t in[CONN_COUNT])
{
    const bool need_a = needs_card(&conns[CONN_A], &in[CONN_A]);
    const bool need_b = needs_card(&conns[CONN_B], &in[CONN_B]);

    if (!need_a || !need_b) {
        return need_a ? CONN_A : (need_b ? CONN_B : CONN_COUNT);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        /* 다 찬 차의 시작은 다음 예약을 걸어 두는 뜻일 때만 센다 */
        if (in[i].start_new && !in[i].stop &&
            (in[i].car != CAR_FULL || in[i].sched != SCHED_OFF)) {
            return i;
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (in[i].sched == SCHED_INSIDE && !conns[i].sched_done) {
            return i;
        }
    }
    return CONN_COUNT;
}

/* 0-1번: 카드 처리 */
static void update_cards(conn_in_t in[CONN_COUNT], int32_t card)
{
    const bool registered = card >= CARD_MIN && card <= CARD_MAX;
    const bool tapped = registered && prev_card_known && card != prev_card;
    bool stopped = false;

    prev_card = card;
    prev_card_known = true;
    expire_cards();

    /* 나: 본인이 카드를 대고 있는 채 정지를 누름 (R3) */
    for (int i = 0; registered && i < CONN_COUNT; i++) {
        if (stop_blocked(&conns[i]) && conns[i].user == card && in[i].stop) {
            owner_stop(&conns[i], &in[i]);
            stopped = true;
        }
    }
    if (tapped && !stopped) {
        tap_card(in, card);
    }
    if (waiting_card != CARD_NONE) {
        const int target = card_target(in);
        if (target != CONN_COUNT) {
            conns[target].user = waiting_card;
            conns[target].confirmed = false;
            conns[target].user_ticks = waiting_ticks;
            waiting_card = CARD_NONE;
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        undo_hold(&conns[i], &in[i], &conns[CONN_COUNT - 1 - i]);
    }
}

/* 0-2번 가: 새로 누른 우선 버튼이 우선을 거는 누름인가. 이미 걸려 있을 때는 부르지 않는다 (R57). */
static bool can_prioritize(const conn_t *c, const conn_in_t *in)
{
    return is_active(c->state) || (c->state == ST_SCHEDULED && c->confirmed && !in->stop);
}

/* 0-2번: 우선 버튼 (R57, R60, R61) */
static void update_prio(conn_in_t in[CONN_COUNT])
{
    int target = CONN_COUNT;  /* 우선을 걸 커넥터. 함께 눌렸으면 A */

    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (!in[i].prio_new || c->fault != FAULT_NONE) {
            continue;
        }
        if (c->prio) {
            c->prio = false;  /* 다시 누르면 풀린다 (J3) */
        } else if (target == CONN_COUNT && can_prioritize(c, &in[i])) {
            target = i;
        }
    }
    if (target != CONN_COUNT) {
        conns[target].prio = true;
        conns[CONN_COUNT - 1 - target].prio = false;
        if (conns[target].state == ST_SCHEDULED) {
            in[target].released = true;  /* 건너뛰기로 한 예약이어도 바로 시작한다 */
        }
    }
}

/* 예약이 꺼져 있거나, 정비 충전이라 예약 시간 밖을 꺼진 것으로 보는가 (R76) */
static bool sched_unused(const conn_t *c, const conn_in_t *in)
{
    return in->sched == SCHED_OFF || (c->maint && is_outside(in->sched));
}

/* 태양광 적용인가 (4절 태양광) */
static bool solar_applies(const conn_t *c, const conn_in_t *in)
{
    return in->solar_on && sched_unused(c, in) && !c->prio;
}

/* 카드 리더의 안내 (3절) */
static int32_t update_msg(int32_t card, bool rejected)
{
    if (card != CARD_NONE) {
        shown_msg = (card >= CARD_MIN && card <= CARD_MAX) ? MSG_ACCEPTED : MSG_REJECTED;
        msg_ticks = MSG_HOLD_TICKS;
        return shown_msg;
    }
    if (rejected) {
        shown_msg = MSG_REJECTED;
        msg_ticks = MSG_HOLD_TICKS;
    }
    if (msg_ticks == 0) {
        return MSG_NONE;
    }
    msg_ticks--;
    return shown_msg;
}

/* "쉼"으로 들어간다. 긴 쉼인지는 여기서 한 번만 정한다 (4절). */
static void enter_rest(conn_t *c)
{
    /* 고장으로 쉬는 것은 여유가 모자라 쉰 것으로 세지 않으며 긴 쉼도 아니다 */
    const bool from_charging = c->state == ST_CHARGING && c->fault == FAULT_NONE;

    if (from_charging && load_known()) {  /* 센서 이상으로 쉰 것은 세지 않는다 */
        for (int i = LONG_REST_COUNT - 1; i > 0; i--) {
            c->rest_age[i] = c->rest_age[i - 1];
        }
        c->rest_age[0] = 0;
    }
    c->long_rest = from_charging && c->rest_age[LONG_REST_COUNT - 1] <= REST_WINDOW_TICKS;
    c->good_ticks = 0;
    c->rest_ticks = 0;
    c->state = ST_RESTING;
}

/* 햇빛이 모자라 "쉼"으로 들어간다. 쉰 기록에 넣지 않고 긴 쉼도 아니다 (Y5). 여유가 충분할
 * 때만 부르며, 햇빛만 기다리면 되므로 여유의 10초는 이미 지난 것으로 친다. */
static void enter_sun_rest(conn_t *c)
{
    c->long_rest = false;
    c->good_ticks = RESUME_TICKS + 1;
    c->rest_ticks = 0;
    c->state = ST_RESTING;
}

/* 옆 커넥터의 시험 때문에 "쉼"으로 들어간다. 집의 여유가 모자란 것이 아니므로 쉰 기록에 넣지
 * 않고 긴 쉼도 아니다 (작성자 48). */
static void enter_test_rest(conn_t *c)
{
    c->long_rest = false;
    c->good_ticks = 0;
    c->rest_ticks = 0;
    c->state = ST_RESTING;
}

/* 초과 사용을 재고, 충전을 끝내야 하는지 돌려준다 (R8, R23). 측정값은 직전에 내준
 * 전류의 결과이므로 직전 출력과 비교한다. home_over는 직전 주기에 둘 다 충전 중이었고
 * 이번에 집 전체 전류가 한도를 넘었는지이다. */
static bool update_overuse(conn_t *c, int32_t meas_da, bool home_over)
{
    const bool over = c->last_offer_da > 0 && meas_da > c->last_offer_da + OVER_MARGIN_DA;
    const bool in_grace = c->grace_ticks > 0;

    c->over_ticks = over ? c->over_ticks + 1 : 0;
    if (in_grace) {
        c->grace_ticks--;
    }
    return c->over_ticks > OVER_LIMIT_TICKS + 1 || (over && home_over && !in_grace);
}

/* 1~6번: 커넥터 하나를 자기 입력만으로 처리한다. */
static void update_conn(conn_t *c, const conn_in_t *in, bool overused)
{
    bool released = in->released;

    c->requested = false;
    c->rejected = false;

    /* 1, 2번 */
    if (in->car != CAR_NOT_READY && in->car != CAR_REQUEST) {
        if (in->car == CAR_FULL) {
            c->state = ST_DONE;
            c->was_full = true;
            if (in->sched == SCHED_INSIDE) {
                c->sched_done = true;
            }
            if (in->sched != SCHED_OFF && in->start_new && c->user != CARD_NONE) {
                c->confirmed = true;  /* 다음 예약을 걸어 둠 */
            }
        } else {
            c->was_full = false;
            if (!c->start_missed) {
                c->sched_done = false;
            }
            c->sched_skip = false;
            c->state = ST_EMPTY;
            clear_rest_history(c);  /* 다음에 꽂히는 차는 다른 차로 본다 */
            clear_user(c);
            c->locked = false;
        }
        return;  /* 우선은 8번에서 풀린다 */
    }

    /* 3번: 예약 시간 밖에서는 버튼과 관계없이 충전하지 않는다 (R28). 우선(R59)이나
     * 정비 충전(R76)이면 충전한다 */
    if (c->state == ST_EMPTY || c->state == ST_DONE) {
        c->state = ST_PLUGGED;
    }
    if (service_mode && is_outside(in->sched) && in->start_new && !in->stop &&
        (c->state == ST_PLUGGED || c->state == ST_SCHEDULED)) {
        c->maint = true;  /* 이 시작은 5번에서 받는다 */
        c->state = ST_PLUGGED;
        released = false;
        if (c->user != CARD_NONE) {
            c->sched_skip = false;
        }
    }
    if (!c->prio && !c->maint && is_outside(in->sched)) {
        /* 예약 시간 안에서부터 계속 누르고 있던 정지는 다음 예약에 영향을 주지 않는다 */
        if (in->stop_new) {
            c->sched_skip = true;  /* 누가 눌러도 듣는다 (R39) */
            c->extend_pending = false;
        } else if (in->start_new && !in->stop) {
            if (c->user != CARD_NONE) {
                c->confirmed = true;  /* 충전을 걸어 둠 (R38) */
                c->sched_skip = false;
            } else {
                c->rejected = !service_mode;
            }
        }
        c->state = ST_SCHEDULED;
        return;
    }
    if (c->state == ST_SCHEDULED) {
        c->state = ST_PLUGGED;
    }

    /* 4번: 충전 중이거나 고장 중에 누른 정지는 무시한다. 본인의 정지는 0-1번에서
     * 처리했다 (R3, R37, R48). 카드 없는 정비 충전은 누구의 정지나 언제나 듣는다 (R76) */
    if (in->stop && (is_cardless(c) || !stop_blocked(c))) {
        end_request(c, in->sched);
        return;
    }

    /* 5번 */
    if (c->state == ST_WAITING) {
        c->wait_ticks = tick_up(c->wait_ticks, WAIT_LIMIT_TICKS);
    } else if (in->start_new && c->state == ST_RESTING) {
        if (!c->restoring) {  /* 정전 뒤 기다리는 중이면 무시한다 (R67, M8) */
            end_request(c, in->sched);  /* 쉬는 중에 누른 시작은 취소이다 (R19) */
            return;
        }
    } else if (in->start_new && c->state == ST_PLUGGED) {
        if (service_mode) {
            c->maint = true;
            begin_request(c);
        } else if (c->user != CARD_NONE) {
            begin_request(c);
        } else {
            c->rejected = true;
        }
    }
    const bool auto_start = released || (in->sched == SCHED_INSIDE && !c->sched_done);
    if (c->state == ST_PLUGGED && auto_start && c->user != CARD_NONE &&
        in->cable_da >= OFFER_MIN_DA) {
        begin_request(c);  /* 예약의 자동 시작 (R27), 기다리던 예약을 끔 (R40), 우선 (R59) */
    }

    /* 6번 */
    if (c->state == ST_PLUGGED) {
        return;
    }
    const bool faulted = c->fault != FAULT_NONE;
    if (in->cable_da < OFFER_MIN_DA) {
        end_request(c, in->sched);
    } else if (c->state == ST_WAITING && in->sched == SCHED_OFF &&
               c->wait_ticks > WAIT_LIMIT_TICKS) {
        c->state = ST_PLUGGED;  /* 예약이 켜져 있으면 끝 시각까지 기다린다 (W2) */
    } else if ((c->state == ST_ORDERED || c->state == ST_JOINING) && in->car == CAR_NOT_READY) {
        enter_rest(c);
    } else if (!faulted && c->state == ST_CHARGING && (in->car == CAR_NOT_READY || overused)) {
        end_request(c, in->sched);
    } else if (faulted && (c->state == ST_CHARGING ||
                           (in->car == CAR_REQUEST && c->state != ST_RESTING))) {
        enter_rest(c);  /* 고장이 없어지면 저절로 잇는다 (R41, R43) */
    }
}

/* 두 커넥터가 모두 태양광 적용이고 다른 쪽이 충전 중이라 두 대 기준을 쓰는가 (4절 태양광) */
static bool sun_shared(const conn_in_t in[CONN_COUNT], int i)
{
    const int other = CONN_COUNT - 1 - i;
    return in[i].solar && in[other].solar && conns[other].state == ST_CHARGING;
}

/* 햇빛 부족: 태양광 적용인데 햇빛이 필요한 만큼보다 적은가 */
static bool sun_lacking(const conn_in_t in[CONN_COUNT], int i, int32_t spare)
{
    return in[i].solar &&
           sun_da < (sun_shared(in, i) ? sun_need_two(spare) : OFFER_MIN_DA);
}

/* 햇빛 준비됨: 새로 시작하거나 이을 만큼 햇빛이 이어졌는가. 준비되었으면 부족일 수 없다. */
static bool sun_ready(const conn_in_t in[CONN_COUNT], int i)
{
    /* 햇빛의 첫 주기가 0초이므로 이어진 주기 수는 하나 더 많다 */
    return !in[i].solar ||
           (sun_shared(in, i) ? sun_two_ticks : sun_one_ticks) > SOLAR_READY_TICKS;
}

/* 0번: 시작 요청 뒤 지난 시간을 clock_min으로 잰다. 시각은 앞으로만 간다고 보므로, 뒤로 고친
 * 시각은 다음 날의 그 시각으로 센다. 시각이 이상한 동안은 재지 않고, 돌아오면 이어서 잰다. */
static void update_asked(conn_t *c)
{
    if (clock_now == CLOCK_UNKNOWN) {
        return;
    }
    if (c->asked_clock != CLOCK_UNKNOWN) {
        const int32_t passed = (clock_now - c->asked_clock + DAY_MIN) % DAY_MIN;
        c->asked_min = min_da(c->asked_min + passed, SUN_WAIT_LIMIT_MIN);
    }
    c->asked_clock = clock_now;
}

/* 0번: 햇빛이 모자라 한 번도 충전하지 못한 채 24시간이 지난 요청과 그 카드를 없앤다 (신고 7-1).
 * 그때까지의 햇빛으로 판단하도록 이번 주기의 햇빛을 갱신하기 전에 부른다. */
static void expire_sun_waits(const conn_in_t in[CONN_COUNT])
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        update_asked(c);
        if (c->state == ST_RESTING && !c->charged && c->asked_min >= SUN_WAIT_LIMIT_MIN &&
            !sun_ready(in, i)) {
            c->state = ST_PLUGGED;
            clear_user(c);
        }
    }
}

/* 정전 뒤의 5분(R63)과, 다른 쪽이 정전 뒤 처음 시작한 때부터의 1분(R64)이 지났는가.
 * 다른 쪽이 충전 중이면 1분의 마지막 1초는 합류 대기이다. */
static bool restore_time_ok(const conn_t *c, const conn_t *other)
{
    const int32_t gap = (other->state == ST_CHARGING) ? RESTORE_GAP_TICKS - JOIN_TICKS
                                                      : RESTORE_GAP_TICKS;
    return !c->restoring || (up_ticks >= RESTORE_TICKS && other->restart_ticks >= gap);
}

/* 시작하거나 이을 조건을 햇빛 말고는 다 갖췄는가. 여유가 6A 이상일 때, 두 커넥터의 상태를
 * 7번에서 바꾸기 전에만 부른다. */
static bool is_ready(const conn_t *c, const conn_t *other, int32_t car)
{
    if (car != CAR_REQUEST || c->fault != FAULT_NONE || c->testing || !restore_time_ok(c, other)) {
        return false;
    }
    /* 여유의 첫 주기가 0초이므로 good_ticks는 하나 더 많다 */
    return c->state == ST_WAITING ||
           (c->state == ST_RESTING && c->good_ticks > RESUME_TICKS &&
            (!c->long_rest || c->rest_ticks >= LONG_REST_TICKS));
}

static void enter_turn(conn_t *c, state_t turn)
{
    c->state = turn;
    c->turn_ticks = 0;
}

/* "순서 대기"를 이번 주기에 마치는가. 이번 주기의 시간을 더하기 전에 부른다. */
static bool order_done(const conn_t *c, int32_t spare)
{
    const int32_t ticks = c->turn_ticks + 1;

    switch (c->order) {
    case ORDER_REFILL: return c->refill_ticks == 0;
    case ORDER_RESUME: return ticks >= RESUME_ORDER_TICKS || spare < SPLIT_MIN_DA;
    case ORDER_START:
    default:           return ticks >= START_ORDER_TICKS;
    }
}

static void enter_order(conn_t *c, order_t order)
{
    c->order = order;
    enter_turn(c, ST_ORDERED);
}

/* 7번의 라~바: 차례를 기다리는 커넥터 */
static void update_turn(conn_t *c, bool other_charging, int32_t spare)
{
    if (!other_charging) {
        c->state = ST_CHARGING;  /* 먼저 충전하던 쪽이 끝났으므로 더 기다릴 까닭이 없다 */
    } else if (c->state == ST_ORDERED && order_done(c, spare)) {
        enter_turn(c, ST_JOINING);
    } else {
        c->turn_ticks++;
        if (c->state == ST_JOINING && c->turn_ticks >= JOIN_TICKS) {
            c->state = ST_CHARGING;
        }
    }
}

/* 7번의 아: 두 커넥터가 같은 주기에 시작하거나 잇게 됨. A가 먼저이다.
 * 다만 재충전 대기 중에 함께 쉬었던 쪽은 남은 시간을 마저 기다린다. */
static void start_both(int32_t spare)
{
    conn_t *a = &conns[CONN_A];
    conn_t *b = &conns[CONN_B];
    const bool both_waiting = a->state == ST_WAITING && b->state == ST_WAITING;
    const bool both_resting = a->state == ST_RESTING && b->state == ST_RESTING;

    if (a->refill_ticks > 0) {
        b->state = ST_CHARGING;
        enter_order(a, ORDER_REFILL);
        return;
    }
    if (both_resting && b->prio && b->refill_ticks == 0) {
        b->state = ST_CHARGING;  /* 함께 이을 때는 우선 쪽이 먼저이다 (R25, J5) */
        enter_order(a, ORDER_RESUME);
        return;
    }
    a->state = ST_CHARGING;
    if (b->refill_ticks > 0) {
        enter_order(b, ORDER_REFILL);
    } else if (both_resting && spare < SPLIT_MIN_DA) {
        b->state = ST_CHARGING;
    } else if (both_resting || (both_waiting && same_request)) {
        enter_order(b, both_resting ? ORDER_RESUME : ORDER_START);
    } else {
        enter_turn(b, ST_JOINING);
    }
}

/* 7번의 나: 햇빛이 모자란 커넥터를 쉬게 한다 (R51~R53). 충전 중이면 10분까지는 보탠다. */
static void rest_without_sun(const conn_in_t in[CONN_COUNT], const bool charging[CONN_COUNT],
                             const bool lacking[CONN_COUNT], const bool sunny[CONN_COUNT])
{
    bool used_up[CONN_COUNT];  /* 충전 중인데 더 보탤 수 없음 */

    for (int i = 0; i < CONN_COUNT; i++) {
        used_up[i] = charging[i] && lacking[i] && conns[i].boost_ticks >= SOLAR_BOOST_TICKS;
    }
    if (used_up[CONN_A] && used_up[CONN_B] && sun_da >= OFFER_MIN_DA) {
        used_up[CONN_A] = false;  /* 한 대에는 충분하므로 A는 계속한다 (Y3) */
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (in[i].car != CAR_REQUEST) {
            continue;
        }
        if (c->state == ST_WAITING && !sunny[i]) {
            if (c->was_full && charging[CONN_COUNT - 1 - i]) {
                c->refill_ticks = REFILL_ORDER_TICKS;  /* 10분은 누른 때부터 잰다 (R26) */
            }
            enter_sun_rest(c);
        } else if (used_up[i] ||
                   (lacking[i] && (c->state == ST_ORDERED || c->state == ST_JOINING))) {
            enter_sun_rest(c);
        }
    }
}

/* 다른 쪽이 이번 주기에 재충전의 10분(R26)을 기다리게 되는가. 그런 쪽에는 아직 양보하지 않는다.
 * charging과 ready는 양보할지 정하는 쪽의 것이다. */
static bool other_refills(const conn_t *other, bool charging, bool ready)
{
    return (other->refill_ticks > 0 && (charging || ready)) ||
           (other->state == ST_WAITING && other->was_full && charging);
}

/* 태양광 차에 양보 (신고 7-2, R56): 여유가 두 대에 6A씩 줄 만큼이 안 되어, 햇빛이 충분한
 * 태양광 차에 다 주고 쉬어야 하는 보통 차인가. 둘 다 보통이거나 둘 다 태양광이면 전처럼
 * 나눈다. 예약 시간 안의 차는 예약이 먼저이므로(R54) 양보하지 않는다.
 *
 * 우선 양보 (R58): 다른 쪽에 우선이 걸려 있고 여유가 18A보다 적은가. 자기 설정과는 관계없다.
 *
 * 어느 쪽이든 다른 쪽이 지금 충전할 수 있을 때만 양보한다. 7번을 적용하기 전의 상태로 구한다. */
static bool must_yield(const conn_in_t in[CONN_COUNT], int i, const bool charging[CONN_COUNT],
                       const bool lacking[CONN_COUNT], const bool ready[CONN_COUNT], int32_t spare)
{
    const int other = CONN_COUNT - 1 - i;
    const conn_t *o = &conns[other];
    const bool to_prio = o->prio && spare < PRIO_SPLIT_MIN_DA;
    const bool to_solar = !conns[i].prio && spare < SPLIT_MIN_DA && !in[i].solar &&
                          sched_unused(&conns[i], &in[i]) && in[other].solar && !lacking[other];

    if ((!to_prio && !to_solar) || conns[CONN_A].testing || conns[CONN_B].testing) {
        return false;
    }
    if (o->state == ST_ORDERED) {
        /* 순서가 될 때까지는 먼저 충전하던 쪽이 계속한다 */
        return !charging[i] || (to_prio && order_done(o, spare));
    }
    if (ready[other]) {
        return !other_refills(o, charging[i], ready[i]);
    }
    return charging[other] || o->state == ST_JOINING;
}

/* 양보하는 동안은 쓸 수 있는 여유가 없는 것으로 보아, 양보가 끝나고 10초 뒤에 잇는다 (R15). */
static void yield_to_other(conn_t *c, int32_t car, bool other_charging)
{
    if (c->state == ST_RESTING) {
        c->good_ticks = 0;
    } else if (is_active(c->state) && car == CAR_REQUEST) {
        if (c->state == ST_WAITING && c->was_full && other_charging) {
            c->refill_ticks = REFILL_ORDER_TICKS;  /* 10분은 누른 때부터 잰다 (R26) */
        }
        enter_rest(c);
    }
}

/* 7번의 아: 함께 시작하려는 태양광 두 대에 햇빛이 한 대 몫뿐이면 한 대만 시작한다 (R53). */
static void start_one(void)
{
    const bool a_refills = conns[CONN_A].refill_ticks > 0 && conns[CONN_B].refill_ticks == 0;
    conn_t *rests = &conns[a_refills ? CONN_A : CONN_B];

    conns[a_refills ? CONN_B : CONN_A].state = ST_CHARGING;
    if (rests->state != ST_RESTING) {
        enter_sun_rest(rests);
    }
}

/* 정전 뒤 둘 다 이을 수 있을 때 먼저 할 쪽 (R64) */
static int restore_first(const conn_in_t in[CONN_COUNT])
{
    const bool sched_a = in[CONN_A].sched_on && !conns[CONN_A].maint;
    const bool sched_b = in[CONN_B].sched_on && !conns[CONN_B].maint;

    if (conns[CONN_A].prio || conns[CONN_B].prio) {
        return conns[CONN_A].prio ? CONN_A : CONN_B;
    }
    if (sched_a != sched_b) {
        return sched_a ? CONN_A : CONN_B;
    }
    return (sched_a && in[CONN_B].sched_left < in[CONN_A].sched_left) ? CONN_B : CONN_A;
}

/* 0번의 처음: 열쇠를 되돌리면 정비 충전을 끝낸다. 카드로 인증된 충전은 남기고 3번에서 실제
 * 예약을 따르게 한다 (R76). */
static void update_key(conn_t *c, conn_in_t *in)
{
    if (service_mode || !c->maint || c->maint_restored) {
        return;
    }
    c->maint = false;
    if (c->user == CARD_NONE) {
        c->state = ST_PLUGGED;
        c->locked = false;
        c->prio = false;
        c->charged = false;
        in->start_new = false;
    }
}

/* 0번의 끝: 시험 중이던 커넥터의 버튼. 시험을 끝낸 정지는 뗄 때까지 손님의 충전 요청이나
 * 예약에 영향을 주지 않는다 (작성자 45, 49). */
static void update_test_buttons(conn_t *c, conn_in_t *in)
{
    if (!in->stop_raw) {
        c->test_stop = false;
    } else if (in->was_testing) {
        c->test_stop = true;
    }
    if (c->test_stop) {
        in->stop = false;
        in->stop_new = false;
    }
    if (in->was_testing) {
        in->start_new = false;
    }
}

/* 시험할 수 있음. 집의 사용량을 모르면 여유로 막지 않는다 (R72, L4) */
static bool can_test(const conn_t *c, const conn_in_t *in, int32_t spare)
{
    return service_mode && !in->stop_raw && c->fault == FAULT_NONE &&
           (spare >= TEST_DA || !load_known());
}

/* 시험하는 동안 새로 생긴 충전 요청을 "쉼"으로 붙잡아 둔다. 시험이 끝나면 바로 잇도록 여유의
 * 10초는 이미 지난 것으로 치며, 지금 여유가 모자라면 7번에서 처음부터 다시 잰다. */
static void hold_request(conn_t *c, bool other_charging)
{
    if (c->state == ST_WAITING && c->was_full && other_charging) {
        /* 10분은 요청한 때부터 잰다 (R26). 7번에서 이번 주기에 하나를 줄이므로 하나 더한다 */
        c->refill_ticks = REFILL_ORDER_TICKS + 1;
    }
    c->long_rest = false;
    c->good_ticks = RESUME_TICKS + 1;
    c->rest_ticks = 0;
    c->state = ST_RESTING;
}

/* 6-1번: 시험을 끝내고, 시작하고, 시험 중에 생긴 요청을 붙잡는다 (R71~R74). */
static void update_tests(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->testing) {
            c->test_ticks++;
            c->testing = can_test(c, &in[i], spare) && c->test_ticks < TEST_TICKS;
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const bool engaged = is_active(c->state) || (c->state == ST_SCHEDULED && c->confirmed);
        if (in[i].test_new && !in[i].was_testing && !engaged && can_test(c, &in[i], spare) &&
            !conns[CONN_COUNT - 1 - i].testing) {
            c->testing = true;
            c->test_ticks = 0;
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->testing && in[i].car == CAR_REQUEST &&
            (c->state == ST_WAITING || c->state == ST_ORDERED || c->state == ST_JOINING)) {
            hold_request(c, conns[CONN_COUNT - 1 - i].state == ST_CHARGING);
        }
    }
}

/* 옆 여유: 다른 쪽이 시험 중이면 시험 전류를 뺀 여유 (R73) */
static int32_t side_spare_da(int i, int32_t spare)
{
    return conns[CONN_COUNT - 1 - i].testing ? spare - TEST_DA : spare;
}

/* 7번: 두 커넥터가 모두 6-1번까지 마친 뒤 여유와 햇빛에 따라 쉬고, 시작하고, 잇는다.
 * 시험 중인 커넥터는 6-1번 뒤에 "쉼"이거나 충전할 수 없는 상태이므로 여기서 충전하지 않는다. */
static void update_together(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    bool enough[CONN_COUNT];
    bool charging[CONN_COUNT];
    bool ready[CONN_COUNT];
    bool lacking[CONN_COUNT];
    bool sunny[CONN_COUNT];
    bool yields[CONN_COUNT];

    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        enough[i] = side_spare_da(i, spare) >= OFFER_MIN_DA;
        if (c->refill_ticks > 0) {
            c->refill_ticks--;
        }
        if (c->state == ST_RESTING) {
            c->rest_ticks = tick_up(c->rest_ticks, LONG_REST_TICKS);
            c->good_ticks = enough[i] ? tick_up(c->good_ticks, RESUME_TICKS) : 0;
        }
    }

    if (!enough[CONN_A] || !enough[CONN_B]) {
        /* 한쪽만 모자란 것은 다른 쪽이 시험 중일 때뿐이고, 시험 중인 쪽은 할 일이 없다 */
        for (int i = 0; i < CONN_COUNT; i++) {
            conn_t *c = &conns[i];
            const bool requested = is_active(c->state) && c->state != ST_RESTING;
            if (enough[i] || !requested || in[i].car != CAR_REQUEST) {
                continue;
            }
            if (spare >= OFFER_MIN_DA) {
                enter_test_rest(c);
            } else {
                enter_rest(c);
            }
        }
        return;
    }

    /* 한쪽의 처리 결과가 다른 쪽의 판단을 바꾸지 않도록 먼저 모두 구해 둔다 */
    for (int i = 0; i < CONN_COUNT; i++) {
        charging[i] = (conns[i].state == ST_CHARGING);
        lacking[i] = sun_lacking(in, i, spare);
        sunny[i] = sun_ready(in, i);
        ready[i] = sunny[i] && is_ready(&conns[i], &conns[CONN_COUNT - 1 - i], in[i].car);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        yields[i] = must_yield(in, i, charging, lacking, ready, spare);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (yields[i]) {
            yield_to_other(&conns[i], in[i].car, charging[CONN_COUNT - 1 - i]);
            ready[i] = false;
            lacking[i] = false;  /* 양보로 쉬는 것이 햇빛보다 먼저이다 */
        }
    }
    rest_without_sun(in, charging, lacking, sunny);
    if (ready[CONN_A] && ready[CONN_B]) {
        if (in[CONN_A].solar && in[CONN_B].solar && sun_two_ticks <= SOLAR_READY_TICKS) {
            start_one();
        } else if (conns[CONN_A].restoring && conns[CONN_B].restoring) {
            conns[restore_first(in)].state = ST_CHARGING;  /* 다른 쪽은 1분 뒤 (R64) */
        } else {
            start_both(spare);
        }
        return;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const bool other_charging = charging[CONN_COUNT - 1 - i];
        if (c->state == ST_ORDERED || c->state == ST_JOINING) {
            update_turn(c, other_charging, spare);
        } else if (ready[i] && other_charging) {
            if (c->state == ST_WAITING && c->was_full) {
                c->refill_ticks = REFILL_ORDER_TICKS;
            }
            if (c->refill_ticks > 0) {
                enter_order(c, ORDER_REFILL);
            } else {
                enter_turn(c, ST_JOINING);
            }
        } else if (ready[i]) {
            c->state = ST_CHARGING;
        }
    }
}

/* 7번을 마친 뒤 (8번): 햇빛이 모자란 채 충전하는 시간을 잰다 (R52). */
static void update_boost(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->state == ST_CHARGING && c->boost_ticks < SOLAR_BOOST_TICKS &&
            sun_lacking(in, i, spare)) {
            c->boost_ticks++;
        }
    }
}

/* 전류를 나누는 커넥터인가. 합류를 기다리는 쪽의 자리도 미리 비워 둔다 (R22). */
static bool is_sharer(const conn_t *c)
{
    return c->state == ST_CHARGING || c->state == ST_JOINING;
}

/* 직전 주기부터 이어서 충전 중인가 */
static bool is_kept(const conn_t *c)
{
    return c->state == ST_CHARGING && c->last_offer_da > 0;
}

/* 태양광 적용인 커넥터가 count대일 때 한 대의 몫. 모자라면 6A까지 보탠다 (R52) */
static int32_t sun_share_da(int32_t count)
{
    const int32_t share = sun_da / count;
    return (share < OFFER_MIN_DA) ? OFFER_MIN_DA : share;
}

/* 우선 나눔이 끝난 첫 주기에 직전 집 상한 대신 쓰는 값: 이어서 충전하는 커넥터 중 가장 적게
 * 받던 전류. 뜨거워서 낮춘 쪽은 다른 쪽이 없을 때만 본다 (4절 우선 충전). */
static int32_t inherited_cap_da(void)
{
    int32_t normal = OFFER_MAX_DA + 1;
    int32_t heated = OFFER_MAX_DA + 1;

    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *c = &conns[i];
        if (is_kept(c) && c->heat_cap_da > 0) {
            heated = min_da(heated, c->last_offer_da);
        } else if (is_kept(c)) {
            normal = min_da(normal, c->last_offer_da);
        }
    }
    return (normal <= OFFER_MAX_DA) ? normal : heated;
}

/* 4절: 충전 중인 커넥터에 똑같이 줄 전류(공통 값). 열 상한은 따로 적용한다. 충전 중인 커넥터가 없으면 쓰이지 않는다. */
static int32_t shared_offer(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    int32_t sharers = 0;
    int32_t solar_sharers = 0;
    int32_t cable_da = OFFER_MAX_DA;
    bool    kept = false;  /* 직전 주기에도 충전 중이던 커넥터가 있는가 */

    for (int i = 0; i < CONN_COUNT; i++) {
        if (is_sharer(&conns[i])) {
            sharers++;
            solar_sharers += in[i].solar ? 1 : 0;
            cable_da = min_da(cable_da, in[i].cable_da);
        }
        kept = kept || is_kept(&conns[i]);
    }

    if (sharers > 0) {
        int32_t cap = min_da(spare / sharers, OFFER_MAX_DA);
        if (solar_sharers > 0) {
            /* 한쪽만 태양광이어도 둘 다 이 값에 맞춘다 (R53) */
            cap = min_da(cap, sun_share_da(solar_sharers));
        }
        if (kept) {
            /* 여유가 줄면 바로 낮추고, 늘면 조금씩 올린다. 혼자 남으면 받던 전류에서 올린다. */
            int32_t last_cap = home_cap_da;
            if (last_split) {
                last_cap = inherited_cap_da();
            } else if (last_sharers > sharers) {
                last_cap = last_shared_da;
            }
            cap = min_da(cap, last_cap + RISE_STEP_DA);
        }
        home_cap_da = cap;
    }
    last_sharers = sharers;
    last_shared_da = min_da(home_cap_da, cable_da);
    return last_shared_da;
}

/* 뜨거울 때의 상한: 절반으로 하되 6A보다 낮추지 않는다 (Z1) */
static int32_t half_da(int32_t da)
{
    return (da / 2 < OFFER_MIN_DA) ? OFFER_MIN_DA : da / 2;
}

/* 충전 중인 커넥터의 열 상한을 갱신한다. base는 열 상한이 없을 때 줄 전류이다 (4절 뜨거울 때). */
static void update_heat_cap(conn_t *c, int32_t base)
{
    if (c->hot) {
        if (c->last_offer_da == 0) {
            c->heat_cap_da = half_da(base);  /* 뜨거운 채로 시작하거나 이음 (Z6) */
        } else if (c->hot_new) {
            c->heat_cap_da = half_da(c->last_offer_da);
        }
    } else if (c->heat_cap_da > 0) {
        c->heat_cap_da = c->last_offer_da + RISE_STEP_DA;
        if (c->heat_cap_da >= base) {
            c->heat_cap_da = 0;
        }
    }
}

static int32_t apply_heat(const conn_t *c, int32_t da)
{
    return (c->heat_cap_da > 0) ? min_da(da, c->heat_cap_da) : da;
}

/* 1초에 1.0A보다 빨리 올리지 않는다. 새로 시작하거나 잇는 쪽에는 적용하지 않는다 (R18). */
static int32_t limit_rise(const conn_t *c, int32_t da)
{
    return is_kept(c) ? min_da(da, c->last_offer_da + RISE_STEP_DA) : da;
}

/* 우선 나눔 (R58): p는 우선이 걸린 커넥터, cap은 커넥터마다의 개별 상한이다. rising이면 올리는
 * 속도도 지킨다. 결과의 합은 여유를 넘지 않고, 우선 쪽이 개별 상한에 닿지 않았으면 다른 쪽의
 * 두 배 이상이다. */
static void split_by_prio(int32_t spare, int p, const int32_t cap[CONN_COUNT], bool rising,
                          int32_t da[CONN_COUNT])
{
    const int n = CONN_COUNT - 1 - p;

    da[p] = min_da(spare - min_da(spare / 3, cap[n]), cap[p]);
    if (rising) {
        da[p] = limit_rise(&conns[p], da[p]);
    }
    da[n] = min_da(spare - da[p], cap[n]);
    if (da[p] < cap[p]) {
        da[n] = min_da(da[n], da[p] / 2);
    }
    if (rising) {
        da[n] = limit_rise(&conns[n], da[n]);
    }
}

/* 4절: 두 커넥터가 우선 나눔으로 받을 전류. 충전 중이 아닌 쪽의 값은 쓰이지 않는다. */
static void prio_offers(const conn_in_t in[CONN_COUNT], int32_t spare, int32_t da[CONN_COUNT])
{
    const int p = conns[CONN_A].prio ? CONN_A : CONN_B;
    int32_t cap[CONN_COUNT];

    for (int i = 0; i < CONN_COUNT; i++) {
        cap[i] = min_da(OFFER_MAX_DA, in[i].cable_da);
        if (in[i].solar) {
            cap[i] = min_da(cap[i], sun_share_da(1));  /* 우선 쪽은 태양광 적용이 아니다 */
        }
    }
    split_by_prio(spare, p, cap, false, da);  /* 열 상한이 없을 때의 값 */
    for (int i = 0; i < CONN_COUNT; i++) {
        if (conns[i].state == ST_CHARGING) {
            update_heat_cap(&conns[i], da[i]);
            cap[i] = apply_heat(&conns[i], cap[i]);
        }
    }
    split_by_prio(spare, p, cap, true, da);
}

/* 4절: 충전 중인 커넥터에 줄 전류. 충전 중이 아닌 쪽은 0이다. */
static void decide_offers(const conn_in_t in[CONN_COUNT], int32_t spare, int32_t offer[CONN_COUNT])
{
    const bool split = is_sharer(&conns[CONN_A]) && is_sharer(&conns[CONN_B]) &&
                       (conns[CONN_A].prio || conns[CONN_B].prio);
    int32_t da[CONN_COUNT];

    if (split) {
        prio_offers(in, spare, da);
    } else {
        const int32_t shared = shared_offer(in, spare);
        for (int i = 0; i < CONN_COUNT; i++) {
            if (conns[i].state == ST_CHARGING) {
                update_heat_cap(&conns[i], shared);
            }
            da[i] = apply_heat(&conns[i], shared);
        }
    }
    last_split = split;
    for (int i = 0; i < CONN_COUNT; i++) {
        offer[i] = (conns[i].state == ST_CHARGING) ? da[i] : 0;
    }
}

/* 전류를 막 낮춘 직후를 정한다 (4절 즉시 끊기의 가~다). 충전 중인 커넥터에만 부른다. */
static void update_grace(conn_t *c, const conn_t *other, int32_t offer)
{
    const bool joining = (other->state == ST_JOINING);

    if (c->last_offer_da == 0) {
        c->grace_ticks = 0;  /* 새로 시작하거나 이음 */
    }
    if (joining && other->turn_ticks == 0) {
        c->grace_ticks = GRACE_JOIN_TICKS;
    } else if (offer < c->last_offer_da && c->over_ticks == 0) {
        c->grace_ticks = joining ? GRACE_JOIN_TICKS : GRACE_HOME_TICKS;
    }
}

/* 8번: 정전 뒤 이어서 하기의 표시들을 정리한다. 상태가 다 정해진 뒤 부른다. */
static void finish_restore(conn_t *c, const conn_in_t *in)
{
    const bool gone = c->state == ST_EMPTY || c->state == ST_DONE;

    if (c->state == ST_CHARGING) {
        if (c->restoring) {
            c->restart_ticks = 0;
        }
        c->extend_pending = false;
    }
    if (gone || c->state == ST_CHARGING) {
        c->restoring = false;
    }
    if (gone || in->stop) {
        drop_hold(c);
    }
    if (gone || (c->state == ST_PLUGGED && !c->held)) {
        drop_extension(c);
    }
}

/* 8번: 잠금과 인증, 우선 정리, 다음 주기에 비교할 버튼 값 */
static void finish_conn(conn_t *c, const conn_in_t *in)
{
    if (c->state == ST_CHARGING) {
        c->locked = true;
        c->charged = true;
    }
    if (c->fault != FAULT_NONE) {
        c->locked = false;  /* 차를 뺄 수 있게 한다 (R42) */
    }
    /* 충전이 시작되기 전에 요청이 끝났으면 카드는 그때부터 10분만 유효하다 */
    if (in->sched == SCHED_OFF && !c->locked && c->confirmed &&
        (c->state == ST_PLUGGED || c->state == ST_DONE)) {
        c->confirmed = false;
        c->user_ticks = 0;
    }
    if (c->prio && !is_active(c->state)) {
        c->prio = false;  /* 충전 요청이 끝났다 (R60) */
        if (c->state == ST_PLUGGED && is_outside(in->sched)) {
            c->state = ST_SCHEDULED;
        }
    }
    if (c->maint && !is_active(c->state)) {
        c->maint = false;  /* 정비 충전이 끝났다 (R76) */
        c->maint_restored = false;
        if (c->user == CARD_NONE) {
            c->locked = false;  /* 풀어 줄 카드가 없다 */
            c->charged = false;
        }
        if (c->state == ST_PLUGGED && is_outside(in->sched)) {
            c->state = ST_SCHEDULED;
        }
    }
    finish_restore(c, in);
    c->prev_start = in->start;
    c->prev_stop = in->stop_raw;
    c->prev_prio = in->prio;
    c->prev_test = in->test;
}

/* 3절의 표시등 값. 잠겨 있으면 빼도 되는 것으로 보이는 0과 1을 쓰지 않는다 (R36). */
static int32_t lamp_of(const conn_t *c)
{
    switch (c->state) {
    case ST_CHARGING:  return 2;
    case ST_DONE:      return 3;  /* 잠겨 있어도 같다 (X9) */
    case ST_SCHEDULED: return (c->locked || c->confirmed) ? 4 : 1;  /* W3 */
    case ST_WAITING:
    case ST_RESTING:
    case ST_ORDERED:
    case ST_JOINING:   return 4;
    case ST_PLUGGED:   return c->locked ? 4 : 1;
    case ST_EMPTY:
    default:           return 0;
    }
}

/* 커넥터 하나의 전류, 표시등, 잠금 출력 */
typedef struct {
    int32_t offer;
    int32_t lamp;
    bool    lock;
} shown_t;

/* 시험 중이면 손님의 상태와 잠금은 그대로 둔 채 출력만 바꾼다. 충전이 아니므로 표시등은 2로
 * 하지 않는다 (R75). */
static shown_t shown_of(const conn_t *c, int32_t car, int32_t offer)
{
    if (!c->testing) {
        return (shown_t){ offer, lamp_of(c), c->locked };
    }
    if (!car_present(car)) {
        return (shown_t){ TEST_DA, 0, false };
    }
    return (shown_t){ TEST_DA, (car == CAR_FULL) ? 3 : 4, true };
}

/* 커넥터 하나의 정전 직전 출력 */
typedef struct {
    int32_t lamp;
    int32_t user;
    int32_t prio;
    int32_t fault;
    int32_t need_reset;
} saved_t;

/* 정전 기록 처리: 첫 주기에 다른 모든 처리보다 먼저 한 번 한다 (R62, R66, R67). */
static void restore_saved(const ctrl_in_t *in, const conn_in_t cin[CONN_COUNT])
{
    const saved_t saved[CONN_COUNT] = {
        { in->saved_lamp_a, in->saved_user_a, in->saved_prio_a, in->saved_fault_a,
          in->saved_need_reset_a },
        { in->saved_lamp_b, in->saved_user_b, in->saved_prio_b, in->saved_fault_b,
          in->saved_need_reset_b },
    };
    const bool outage_ok = in->outage_min >= 0 && in->outage_min <= OUTAGE_MAX_MIN;

    if (in->saved_ok != 1) {
        return;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const saved_t *s = &saved[i];
        const bool fault_ok = s->fault == FAULT_LEAK || s->fault == FAULT_HEAT;

        if (s->need_reset != 0) {
            c->need_reset = true;
            c->fault_count = FAULT_RESET_COUNT;
            c->fault = fault_ok ? s->fault : FAULT_LEAK;
            c->missed_pending = outage_ok;
        } else if (fault_ok) {
            c->fault = s->fault;
            c->fault_count = 1;  /* 정전 전의 횟수는 알 수 없다 */
        }
        /* 2는 충전 중, 4는 기다리는 중이었다. 카드 하나로 두 커넥터를 되살리지 않는다 */
        const bool carded = s->user >= CARD_MIN && s->user <= CARD_MAX &&
                            (s->lamp == 2 || s->lamp == 4) &&
                            !(i == CONN_B && s->user == saved[CONN_A].user);
        /* 고장 없이 카드 없는 정비 충전을 하고 있었다 (R77) */
        const bool cardless = s->user == CARD_NONE && s->lamp == 2 && s->fault == FAULT_NONE &&
                              s->need_reset == 0;
        if (!outage_ok || (!carded && !cardless)) {
            continue;
        }
        c->user = s->user;
        c->confirmed = carded;
        c->maint = cardless;
        c->maint_restored = cardless;
        c->saved_charging = s->lamp == 2;
        c->charged = true;  /* 신고 7-1의 24시간은 적용하지 않는다 */
        c->locked = s->lamp == 2;
        c->prio = s->prio == 1 && !c->need_reset && !(i == CONN_B && conns[CONN_A].prio);
        c->state = (cin[i].sched_on && !c->prio && !c->maint) ? ST_SCHEDULED : ST_RESTING;
        c->restoring = true;
        c->extend_pending = carded;  /* 카드 없는 정비 충전은 예약을 따지지 않는다 */
    }
}

/* 0번: 전기가 들어온 뒤 지난 시간. 첫 주기가 0이다. */
static void update_uptime(void)
{
    if (first_step) {
        first_step = false;
        return;
    }
    if (up_ticks < RESTORE_TICKS) {
        up_ticks++;
    }
    up_day_ticks = (up_day_ticks + 1) % (DAY_MIN * MINUTE_TICKS);
}

/* 0번: 복전 대기 표시. 5분이 지났는데 걸려 있는 충전 요청이 없으면 그 뒤는 보통 때와 같다. */
static void update_restore(conn_t *c)
{
    if (c->restart_ticks < RESTORE_GAP_TICKS) {
        c->restart_ticks++;
    }
    if (up_ticks >= RESTORE_TICKS && !c->held &&
        (c->state == ST_SCHEDULED || c->state == ST_PLUGGED)) {
        c->restoring = false;
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t cin[CONN_COUNT] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop = in->stop_btn_a != 0,
          .stop_raw = in->stop_btn_a != 0, .test = in->test_btn_a != 0,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da,
          .leak = in->leak_a != 0, .temp_dc = in->temp_a_dc,
          .sched_on = in->sched_on_a != 0, .sched_start = in->sched_start_a_min,
          .sched_end = in->sched_end_a_min,
          .solar_on = in->solar_on_a != 0, .prio = in->prio_btn_a != 0 },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop = in->stop_btn_b != 0,
          .stop_raw = in->stop_btn_b != 0, .test = in->test_btn_b != 0,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da,
          .leak = in->leak_b != 0, .temp_dc = in->temp_b_dc,
          .sched_on = in->sched_on_b != 0, .sched_start = in->sched_start_b_min,
          .sched_end = in->sched_end_b_min,
          .solar_on = in->solar_on_b != 0, .prio = in->prio_btn_b != 0 },
    };

    clock_now = is_minute(in->clock_min) ? in->clock_min : CLOCK_UNKNOWN;
    service_mode = in->service_key != 0;
    if (first_step) {
        restore_saved(in, cin);
    }
    update_uptime();
    for (int i = 0; i < CONN_COUNT; i++) {
        cin[i].start_new = cin[i].start && !conns[i].prev_start;
        cin[i].stop_new = cin[i].stop && !conns[i].prev_stop;
        cin[i].prio_new = cin[i].prio && !conns[i].prev_prio;
        cin[i].test_new = cin[i].test && !conns[i].prev_test;
        cin[i].was_testing = conns[i].testing;
        update_key(&conns[i], &cin[i]);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        update_window(&conns[i], &cin[i], in->outage_min);
        cin[i].solar = solar_applies(&conns[i], &cin[i]);
    }
    expire_sun_waits(cin);
    for (int i = 0; i < CONN_COUNT; i++) {
        update_restore(&conns[i]);
    }
    update_load(in->home_load_da);
    const int32_t spare = spare_da(in->home_limit_da);
    update_sun(in->solar_spare_da, spare);

    const bool home_over = conns[CONN_A].last_offer_da > 0 && conns[CONN_B].last_offer_da > 0 &&
                           load_known() && (int64_t)in->meas_a_da + in->meas_b_da > spare;

    const bool reset = in->reset_btn != 0;
    const bool reset_new = reset && !prev_reset && service_mode;  /* R70 */
    prev_reset = reset;

    for (int i = 0; i < CONN_COUNT; i++) {
        update_sched(&conns[i], &cin[i]);
        update_hot(&conns[i], cin[i].temp_dc);
        update_fault(&conns[i], &cin[i], reset_new);
        update_missed(&conns[i], cin[i].sched_plain);
        update_fault_buttons(&conns[i], &cin[i]);
        update_test_buttons(&conns[i], &cin[i]);
    }
    update_cards(cin, in->card_id);
    update_prio(cin);

    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        for (int k = 0; k < LONG_REST_COUNT; k++) {
            c->rest_age[k] = tick_up(c->rest_age[k], REST_WINDOW_TICKS);
        }
        const bool overused = update_overuse(c, cin[i].meas_da, home_over);
        update_conn(c, &cin[i], overused);
        cin[i].solar = solar_applies(c, &cin[i]);  /* 우선이나 정비 충전이 바뀌었을 수 있다 */
    }
    if (conns[CONN_A].requested || conns[CONN_B].requested) {
        same_request = conns[CONN_A].requested && conns[CONN_B].requested;
    }
    update_tests(cin, spare);
    update_together(cin, spare);
    update_boost(cin, spare);

    int32_t offer[CONN_COUNT];
    const bool any_test = conns[CONN_A].testing || conns[CONN_B].testing;
    decide_offers(cin, any_test ? spare - TEST_DA : spare, offer);  /* 옆 여유 (R73) */
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->state != ST_ORDERED && c->state != ST_RESTING) {
            c->refill_ticks = 0;  /* 대기를 마쳤거나 요청이 취소됨 */
        }
        if (c->state == ST_CHARGING) {
            c->was_full = false;
            update_grace(c, &conns[CONN_COUNT - 1 - i], offer[i]);
        } else {
            c->heat_cap_da = 0;
        }
        c->last_offer_da = offer[i];
        finish_conn(c, &cin[i]);
    }

    const shown_t a = shown_of(&conns[CONN_A], cin[CONN_A].car, offer[CONN_A]);
    const shown_t b = shown_of(&conns[CONN_B], cin[CONN_B].car, offer[CONN_B]);

    out->relay_a = (a.offer > 0) ? 1 : 0;
    out->offer_a_da = a.offer;
    out->lamp_a = a.lamp;
    out->lock_a = a.lock ? 1 : 0;
    out->user_a = conns[CONN_A].user;
    out->fault_a = conns[CONN_A].fault;
    out->need_reset_a = conns[CONN_A].need_reset ? 1 : 0;
    out->prio_a = conns[CONN_A].prio ? 1 : 0;
    out->relay_b = (b.offer > 0) ? 1 : 0;
    out->offer_b_da = b.offer;
    out->lamp_b = b.lamp;
    out->lock_b = b.lock ? 1 : 0;
    out->user_b = conns[CONN_B].user;
    out->fault_b = conns[CONN_B].fault;
    out->need_reset_b = conns[CONN_B].need_reset ? 1 : 0;
    out->prio_b = conns[CONN_B].prio ? 1 : 0;
    out->service_on = service_mode ? 1 : 0;
    out->test_on_a = conns[CONN_A].testing ? 1 : 0;
    out->test_on_b = conns[CONN_B].testing ? 1 : 0;
    out->card_msg = update_msg(in->card_id, conns[CONN_A].rejected || conns[CONN_B].rejected);
}
