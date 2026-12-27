/* 충전 제어기. 기준 문서: requirements.md
 * 주석의 R1~R10은 그 문서 3.1, D1~D8은 3.1.1의 줄 번호이고, "2.1의 n"은 카드 처리 순서다.
 * 커넥터 A와 B는 같은 코드로 움직인다. 둘이 함께 쓰는 것은 여유, 집 한도 초과 횟수, 집 몫, 합계 몫,
 * 대기 카드, 카드 안내, 리셋 버튼의 직전 값, 태양광이 이어진 횟수, 정전 뒤의 5분뿐이다.
 * 충전은 인증된 커넥터에서만 한다. 사람이 멈추는 것은 시작할 때 댄 카드뿐이고, 정지 버튼은 멈추지 않는다.
 * 누설이나 과열이면 그 커넥터만 쉼으로 두고 잠금을 푼다. 원인이 없어지고 1분 뒤 이어 가며,
 * 충전 중에 세 번 나면 리셋을 기다린다. 80도를 넘으면 그 커넥터의 허용 전류에만 상한을 둔다. (2.6)
 * 태양광 모드인 커넥터는 예약 시간 안이 아니면 태양광 값까지만 받는다. 모자라면 합쳐서 10분까지는 6A로
 * 이어 가고, 그 뒤에는 그 커넥터만 쉰다. 함께 충전하는 다른 차도 같은 전류를 받는다. (2.7)
 * 우선이 걸린 커넥터는 예약과 태양광 모드가 없는 것으로 본다. 우선은 한 커넥터에만 걸린다. 한쪽만 우선이면
 * 우선 쪽이 두 배 이상 받게 나눈다. (2.8, 3.3.1)
 * 여유가 두 대에 모자라면 앞선 쪽(우선, 또는 신고 7-2의 태양광 차)만 받고 다른 쪽은 쉰다. (2.9)
 * 24시간 만료의 24시간은 clock_min으로만 잰다. (신고 7-1)
 * 다른 차 때문에 기다리는 세 가지 (신고 3-1~3-3, 예약으로 시작한 것도 같다):
 *   신고 3-1: 함께 쉬던 두 대가 이어서 할 때는 A가 먼저 붙고 B는 10초 뒤에 붙는다.
 *   신고 3-2: 같은 호출에 시작하면 A가 바로 시작하고 B는 30초 뒤에 시작한다.
 *   신고 3-3: 다 찼던 차가 다른 차의 충전 중에 다시 시작하면 10분을 기다렸다가 끼어든다.
 * 우선이 걸린 커넥터는 셋 다 기다리지 않고, A 대신 먼저 붙는다.
 * 셋 다 다른 차가 충전 중인 동안에만 기다린다. 그 차가 끝나면 기다릴 까닭이 없어 바로 붙는다.
 * 정전 때 충전하던(또는 기다리던) 차는 첫 ctrl_step에서 쉼으로 되살려, 5분 뒤 이어서 충전한다. 두 대면 1분
 * 간격을 둔다. 예약으로 충전하던 차는 정전된 시간만큼 예약 끝을 넘겨 충전한다. (2.10)
 * 정비 열쇠를 돌린 동안에는(2.11) 쉬고 있는 커넥터에 시험 전류 6A를 2분 내보낼 수 있고, 시작 버튼으로 하는 충전은
 * 카드와 예약을 따지지 않으며, 리셋 버튼이 듣는다. 시험 중인 커넥터의 상태는 ST_NONE이다. 시험 전류는 여유에서
 * 먼저 떼고, 옆 차는 남은 것(차 여유)으로 충전한다. */
#include "controller.h"

#define CONNECTORS        2

#define CAR_NOT_READY     1
#define CAR_REQUEST       2
#define CAR_FULL          3

#define LAMP_OFF          0
#define LAMP_PLUGGED      1
#define LAMP_CHARGING     2
#define LAMP_DONE         3
#define LAMP_WAITING      4

#define CABLE_MIN_DA      60    /* 6A */
#define SPARE_MIN_DA      60    /* 6A. 두 대여도 같다. 그때는 반씩 나눠 6A보다 낮게 준다 */
#define OFFER_MAX_DA      320   /* 32A */
#define OVER_MARGIN_DA    10    /* 1.0A */
#define OVER_ALLOWED      51    /* 연속 초과 51번째가 정확히 5.0초. 그다음에 끊는다 */
#define WAIT_MAX_TICKS    600   /* 60초 */
#define JOIN_TICKS        10    /* 첫 차를 낮추고 두 번째 릴레이를 붙이기까지 1초 */
#define RESUME_GAP_TICKS  100   /* 함께 쉬다가 A가 붙은 뒤 B가 붙기까지 10초 */
#define START_GAP_TICKS   300   /* 함께 시작을 누른 뒤 B가 붙기까지 30초 */
#define YIELD_TICKS       6000  /* 다 찼던 차가 끼어들기까지 10분 */
#define LOWERED_TICKS     50    /* 허용 전류를 막 낮춘 것으로 보는 시간, 5초 */

#define LIMIT_MIN_DA      100   /* 이 범위를 벗어난 집 한도는 LIMIT_DEFAULT_DA로 본다 */
#define LIMIT_MAX_DA      1000
#define LIMIT_DEFAULT_DA  200
#define LOAD_MAX_DA       1000  /* 0~이 값이 정상. 벗어나면 센서 이상 */
#define LOAD_HOLD_TICKS   600   /* 센서 이상 때 마지막 정상값을 쓰는 시간, 60초 */
#define RESUME_COUNT      101   /* 여유가 연속 101번째 충분하면 정확히 10.0초 */
#define PAUSE_WINDOW_TICKS 36000 /* 쉰 횟수를 세는 구간, 1시간 */
#define PAUSE_LONG_TICKS  3000  /* 세 번째부터 적어도 쉬는 시간, 5분 */
#define SHARE_STEP_DA     1     /* 호출마다 0.1A = 1초에 1.0A */
#define CARD_MAX          50    /* 등록된 카드는 1~이 값 */
#define CARD_TICKS        6000  /* 댄 카드가 시작 없이 유효한 시간, 10분 */
#define MSG_TICKS         30    /* 카드 안내를 적어도 내보내는 호출 수, 3초 */
#define MSG_NONE          0
#define MSG_ACCEPTED      1
#define MSG_REJECTED      2
#define FAULT_NONE        0
#define FAULT_LEAK        1
#define FAULT_HOT         2
#define TEMP_FAULT_DC     900   /* 90.0도를 넘으면 과열 */
#define TEMP_HOT_DC       800   /* 80.0도를 넘으면 뜨거움 */
#define TEMP_COOL_DC      750   /* 75.0도 밑이면 뜨거움이 끝난다 */
#define TEMP_MIN_DC       (-400) /* 이보다 작으면 온도를 알 수 없어 과열로 본다 */
#define FAULT_CLEAR_COUNT 601   /* 원인이 연속 601번째 없으면 정확히 60.0초 */
#define FAULT_MAX         3     /* 충전 중 이만큼 고장 나면 리셋을 기다린다 */
#define HOT_CAP_MIN_DA    60    /* 뜨거워도 6A 밑으로는 낮추지 않는다 */
#define PAIR_PRIO_DA      180   /* 다른 쪽 6A, 우선 쪽 12A */
#define RAISE_TICKS       10    /* 한쪽을 낮추고 다른 쪽을 올리기까지 1초 */
#define SUN_MIN_DA        60    /* 6A. 태양광이 이보다 적으면 태양광만으로는 충전하지 못한다 */
#define SUN_MAX_DA        500   /* 0~이 값이 정상. 벗어나면 0으로 본다 */
#define SUN_COUNT         601   /* 태양광이 연속 601번째 충분하면 정확히 60.0초 */
#define BOOST_TICKS       6000  /* 사 온 전기를 보태 이어 가는 시간의 합계, 10분 */
#define DAY_MIN           1440  /* 하루의 분. 시각은 0~DAY_MIN-1 */
#define BACK_TICKS        3000  /* 전기가 들어온 뒤 이어서 하기까지 5분 */
#define BACK_GAP_TICKS    600   /* 이어서 하는 두 대 사이의 1분 */
#define OUTAGE_MAX_MIN    10000 /* 0~이 값이 정상 */
#define TEST_DA           60    /* 시험 전류 6A */
#define TEST_TICKS        1200  /* 시험하는 시간, 2분 */

typedef enum {
    ST_NONE,
    ST_WAIT,                    /* 대기: 차가 준비되기를 기다림 */
    ST_TURN,                    /* 차례 기다림: 다른 차가 충전 중이라 gap_left나 yield_left를 기다림 */
    ST_JOIN,                    /* 합류: 다른 차의 전류를 먼저 낮추고 1초 기다림 */
    ST_CHARGE,
    ST_PAUSE,                   /* 쉼 */
    ST_HOPE                     /* 희망: 한 호출 안에서만 쓰는 중간 결과. 기억하지 않는다 */
} state_t;

/* 이번 호출의 시각으로 본 예약 */
typedef enum {
    SCHED_OFF,                  /* 예약 꺼짐 */
    SCHED_INSIDE,               /* 예약 시간 안 */
    SCHED_AHEAD,                /* 예약 기다림: 시간 밖이고 다음 시작 시각이 있다. 충전 금지 */
    SCHED_NEVER                 /* 시각이 범위 밖이거나 시작과 끝이 같다. 충전 금지 */
} sched_t;

/* 커넥터 하나의 입력 */
typedef struct {
    int32_t car;
    int     start;
    int     stop;
    int32_t cable_da;
    int32_t meas_da;
    int32_t clock_min;
    int32_t sched_on;
    int32_t sched_start_min;
    int32_t sched_end_min;
    int     leak;
    int32_t temp_dc;
    int     solar_on;
    int     prio_btn;
    int     test_btn;
} conn_in_t;

/* 커넥터 하나의 정전 직전 기록 */
typedef struct {
    int32_t lamp;
    int32_t user;
    int32_t prio;
    int32_t fault;
    int32_t need_reset;
} saved_t;

/* 커넥터 하나가 호출 사이에 기억하는 것 */
typedef struct {
    state_t state;
    int     prev_start;         /* 직전 호출의 시작 버튼 */
    int     prev_stop;          /* 직전 호출의 정지 버튼 */
    int32_t wait_ticks;         /* 대기를 시작한 호출부터 지난 호출 수 */
    int32_t join_ticks;         /* 합류를 시작한 호출부터 지난 호출 수 */
    int32_t gap_left;           /* 다른 차와 함께 붙지 않으려고 기다릴 남은 호출 수 (신고 3-1, 3-2) */
    int     was_full;           /* 다 찬 뒤로 아직 다시 충전하지 않은 차 */
    int32_t yield_left;         /* 다 찼던 차가 끼어들기까지 남은 호출 수 (신고 3-3) */
    int32_t over_count;         /* 허용 전류의 연속 초과 호출 수 */
    int32_t lowered_age;        /* 충전 중 허용 전류를 마지막으로 낮춘 호출부터 지난 호출 수 */
    int32_t resume_count;       /* 쉬는 동안 여유가 충분했던 연속 호출 수 */
    int32_t test_count;         /* 쉬는 동안 여유가 옆 커넥터의 시험과 함께 쓸 만했던 연속 호출 수 */
    int32_t pause_age;          /* 가장 최근의 세는 쉼을 시작한 호출부터 지난 호출 수 */
    int32_t pause_age2;         /* 그 하나 앞의 세는 쉼을 시작한 호출부터 지난 호출 수 */
    int     pause_long;         /* 이번 쉼은 5분을 채워야 한다 */
    int32_t offer_da;           /* 직전 호출에서 내보낸 허용 전류 */
    int     skip;               /* 예약 건너뜀: 지금(밖이면 다음) 예약 시간에는 저절로 시작하지 않는다 */
    int     sched_waiting;      /* 직전 호출에 차가 꽂힌 채 건너뛰지 않을 시작 시각을 기다렸다 */
    int     released;           /* 그렇게 기다리던 차의 예약이 이번 호출에 꺼졌다 (신고 4-1) */
    int     was_inside;         /* SCHED_INSIDE나 SCHED_AHEAD였던 마지막 호출이 INSIDE였다 */
    int32_t was_start_min;      /* 그 호출의 예약 시각 */
    int32_t was_end_min;
    int32_t user;               /* 인증된 카드. 0은 없음 */
    int     confirmed;          /* 확정 인증. 아니면 임시 인증이라 10분만 유효하다 */
    int32_t auth_age;           /* 임시 인증의 카드를 댄 호출부터 지난 호출 수 */
    int     auth_changed;       /* 이번 호출에 새로 인증되었거나 임시 인증의 카드가 바뀌었다 */
    int     locked;
    int     ending;             /* 이번 호출에 주인 카드로 끝낸다 */
    int     need_card;          /* 다시 대기 필요: 본인이 멈춰서, 카드를 다시 대야 시작 버튼이 듣는다 */
    int     need_ahead;         /* 그 표시를 정한 뒤 예약 기다림인 호출이 있었다 */
    int     retapped;           /* 그 표시가 있는 동안 주인 카드를 다시 댔다. 10분만 유효하다 */
    int32_t retap_age;          /* 다시 댄 호출부터 지난 호출 수 */
    int32_t fault;              /* 고장 표시. FAULT_NONE이 아니면 고장 중이다 */
    int32_t fault_count;        /* 지금 꽂힌 차를 충전하는 중에 난 고장 수 */
    int32_t clear_count;        /* 고장 중 원인이 없는 연속 호출 수 */
    int     need_reset;         /* 리셋 기다림 */
    int     reset_done;         /* 이번 호출에 리셋으로 고장이 풀렸다 */
    int     ignore_start;       /* 고장 중이거나 고장이 풀리는 호출이거나 시험 중이라 시작 누름을 무시한다 */
    int     need_start;         /* 리셋 뒤 시작 필요: 이번 예약 시간에는 저절로 시작하지 않는다 */
    int     start_ahead;        /* 그 표시를 정한 뒤(그 호출 포함) 예약 기다림인 호출이 있었다 */
    int     hot;                /* 뜨거움 */
    int32_t hot_cap_da;         /* 뜨거움 상한. 0은 아직 정하지 않음 */
    uint32_t tap_min;           /* 인증된 카드를 마지막으로 댄 호출의 s_minutes. 24시간 만료에만 쓴다 */
    uint32_t retap_min;         /* 다시 댄 호출의 s_minutes */
    int     charged;            /* 그 인증이 생긴 뒤 충전한 적이 있다 */
    int     expired;            /* 이번 호출에 24시간 만료로 인증을 지웠다 */
    int     solar;              /* 이번 호출의 태양광 적용 */
    int     sun_rest;           /* 이번 호출의 태양광 쉼 */
    int     boosting;           /* 이번 호출의 보탬: 사 온 전기를 보태 6A로 이어 간다 */
    int32_t boost_ticks;        /* 보탠 시간 */
    int     prev_prio_btn;      /* 직전 호출의 우선 버튼 */
    int     prio;               /* 우선이 걸려 있다 */
    int     prio_new;           /* 이번 호출에 우선 버튼으로 걸렸다 */
    int     pushed;             /* 이번 호출의 밀려 쉼 (2.9) */
    int32_t pair_count;         /* 쉬는 동안 여유가 함께 최소 이상이던 연속 호출 수 */
    int32_t raise_hold;         /* 다른 쪽을 낮춰서, 이 커넥터를 올리지 않을 남은 호출 수 */
    int     back;               /* 복귀 표시: 정전 뒤 아직 다시 충전하지 않았다 (2.10) */
    int32_t back_gap;           /* 이어서 한 다른 차와 1분을 띄울 남은 호출 수 */
    int     back_hold;          /* 이번 호출에 복귀 조건이 성립하지 않는다 */
    int32_t extend_min;         /* 연장 길이: 전기가 들어온 뒤 이만큼(분)은 예약 시간 안으로 본다. 0은 없음 */
    int     undo;               /* 이어서 하기를 기다리다 카드로 끝냈다. 다시 댄 것이 유효한 동안 시작을 누르면 되돌린다 */
    int     undo_locked;        /* 끝내기 직전의 값들 */
    int     undo_prio;
    int32_t undo_extend_min;
    int     undone;             /* 이번 호출에 그것을 되돌렸다 */
    int     prev_test_btn;      /* 직전 호출의 시험 버튼 */
    int     testing;            /* 시험 중. update_tests 앞에서는 직전 호출의 값이다 (2.11.1) */
    int32_t test_ticks;         /* 시험을 시작한 호출부터 지난 호출 수 */
    int     service;            /* 정비 시작: 정비 모드에서 시작 버튼으로 건 충전. 예약이 없는 셈 친다 (2.11.2) */
    int     service_new;        /* 이번 호출에 정비 시작을 정했다 */
    int     cardless;           /* 무카드 충전: 유효한 인증 없이 건 정비 시작 */
    int     key_removed;        /* 이번 호출에 정비 모드가 아니게 되어 무카드 충전을 끝낸다 */
} conn_t;

static conn_t  s_conn[CONNECTORS];
static int32_t s_home_count;    /* 집 한도의 연속 초과 호출 수 */
static int32_t s_share_da;      /* 집 몫: 1대분 여유를 따라가되 천천히 올라가는 값 */
static int     s_split;         /* 직전 호출에 한쪽만 우선인 나누기(3.3.1)를 했다 */
static int32_t s_total_da;      /* 합계 몫: s_split일 때 두 커넥터가 합쳐 받는 전류 */
static int     s_load_known;    /* s_load_da를 써도 되는지 */
static int32_t s_load_da;       /* 마지막 정상 부하 */
static int32_t s_load_age;      /* 마지막 정상 부하부터 지난 호출 수 */
static int     s_card_known;    /* s_prev_card를 써도 되는지. 전원이 들어온 뒤 첫 호출만 0 */
static int32_t s_prev_card;     /* 직전 호출의 card_id */
static int32_t s_pending;       /* 대기 카드: 어느 커넥터의 것인지 아직 모르는 카드. 0은 없음 */
static int32_t s_pending_age;   /* 대기 카드를 댄 호출부터 지난 호출 수 */
static uint32_t s_pending_min;  /* 대기 카드를 댄 호출의 s_minutes */
static uint32_t s_minutes;      /* 시계로 잰, 전원이 들어온 뒤 지난 분 */
static int32_t s_prev_clock;    /* 마지막으로 정상이던 clock_min. 없었으면 -1 */
static int     s_prev_reset;    /* 직전 호출의 리셋 버튼 */
static int32_t s_sun_alone;     /* 태양광이 한 대에 충분했던 연속 호출 수 */
static int32_t s_sun_both;      /* 태양광이 두 대에 충분했던 연속 호출 수 */
static int     s_started;       /* 전원이 들어온 뒤 ctrl_step이 불린 적이 있다 */
static int32_t s_back_left;     /* 전기가 들어온 뒤의 5분에서 남은 호출 수 */
static int32_t s_msg;           /* 카드 안내 */
static int32_t s_msg_age;       /* 안내를 시작한 호출부터 지난 호출 수 */

static void forget_pauses(conn_t *c)
{
    c->pause_age = PAUSE_WINDOW_TICKS + 1;      /* 구간 밖 = 쉰 적 없음 */
    c->pause_age2 = PAUSE_WINDOW_TICKS + 1;
}

/* 인증과 함께 "다시 대기 필요"와 복귀 표시도 지운다. */
static void forget_card(conn_t *c)
{
    c->user = 0;
    c->confirmed = 0;
    c->auth_age = 0;
    c->need_card = 0;
    c->need_ahead = 0;
    c->retapped = 0;
    c->retap_age = 0;
    c->tap_min = 0;
    c->retap_min = 0;
    c->charged = 0;
    c->back = 0;
    c->undo = 0;
}

void ctrl_init(void)
{
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        c->state = ST_NONE;
        c->prev_start = 1;      /* 전원이 들어올 때 눌려 있던 버튼은 새 누름이 아니다 */
        c->prev_stop = 1;
        c->wait_ticks = 0;
        c->join_ticks = 0;
        c->gap_left = 0;
        c->was_full = 0;
        c->yield_left = 0;
        c->over_count = 0;
        c->lowered_age = LOWERED_TICKS + 1;
        c->resume_count = 0;
        c->test_count = 0;
        forget_pauses(c);
        c->pause_long = 0;
        c->offer_da = 0;
        c->skip = 0;
        c->sched_waiting = 0;
        c->released = 0;
        c->was_inside = 0;
        c->was_start_min = 0;
        c->was_end_min = 0;
        forget_card(c);
        c->auth_changed = 0;
        c->locked = 0;
        c->ending = 0;
        c->fault = FAULT_NONE;
        c->fault_count = 0;
        c->clear_count = 0;
        c->need_reset = 0;
        c->reset_done = 0;
        c->ignore_start = 0;
        c->need_start = 0;
        c->start_ahead = 0;
        c->hot = 0;
        c->hot_cap_da = 0;
        c->expired = 0;
        c->solar = 0;
        c->sun_rest = 0;
        c->boosting = 0;
        c->boost_ticks = 0;
        c->prev_prio_btn = 1;
        c->prio = 0;
        c->prio_new = 0;
        c->pushed = 0;
        c->pair_count = 0;
        c->raise_hold = 0;
        c->back_gap = 0;
        c->back_hold = 0;
        c->extend_min = 0;
        c->undo_locked = 0;
        c->undo_prio = 0;
        c->undo_extend_min = 0;
        c->undone = 0;
        c->prev_test_btn = 1;
        c->testing = 0;
        c->test_ticks = 0;
        c->service = 0;
        c->service_new = 0;
        c->cardless = 0;
        c->key_removed = 0;
    }
    s_started = 0;
    s_back_left = 0;
    s_pending_min = 0;
    s_minutes = 0;
    s_prev_clock = -1;
    s_prev_reset = 1;
    s_sun_alone = 0;
    s_sun_both = 0;
    s_home_count = 0;
    s_share_da = 0;
    s_split = 0;
    s_total_da = 0;
    s_load_known = 0;
    s_load_da = 0;
    s_load_age = 0;
    s_card_known = 0;
    s_prev_card = 0;
    s_pending = 0;
    s_pending_age = 0;
    s_msg = MSG_NONE;
    s_msg_age = 0;
}

static int32_t min32(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

static void count_down(int32_t *left)
{
    if (*left > 0) {
        (*left)--;
    }
}

/* limit을 하나 넘을 때까지만 센다. */
static void age(int32_t *ticks, int32_t limit)
{
    if (*ticks <= limit) {
        (*ticks)++;
    }
}

static int is_plugged(int32_t car)
{
    return car >= CAR_NOT_READY && car <= CAR_FULL;
}

/* 2.10의 복귀 남은 시간. */
static int32_t back_left(const conn_t *c)
{
    if (!c->back) {
        return 0;
    }
    return (s_back_left > c->back_gap) ? s_back_left : c->back_gap;
}

/* 직전 호출에 정전 뒤 이어서 하기를 기다리고 있었으면 1. */
static int waits_back(const conn_t *c)
{
    return c->state != ST_NONE && back_left(c) > 0;
}

/* 이번 호출에 새로 누른 시작이면 1. 고장이나 시험 때문에 무시할 누름은 없는 것으로 본다. update_fault 뒤에 부른다. */
static int start_edge(const conn_t *c, const conn_in_t *in)
{
    return in->start && !c->prev_start && !c->ignore_start;
}

/* 새로 누른 시작이고, 함께 누른 정지가 없으면 1. */
static int start_pressed(const conn_t *c, const conn_in_t *in)
{
    return start_edge(c, in) && !in->stop;
}

/* 뜨거워진 때 주던(또는 줄) 허용 전류로 정하는 상한. */
static int32_t hot_cap_of(int32_t offer_da)
{
    const int32_t half = offer_da / 2;

    return (half < HOT_CAP_MIN_DA) ? HOT_CAP_MIN_DA : half;
}

/* 2.6: 고장과 뜨거움. 카드와 상태를 보기 전에 매 호출 한 번 부른다. */
static void update_fault(conn_t *c, const conn_in_t *in, int reset_pressed)
{
    const int plugged = is_plugged(in->car);
    const int charging = (c->state == ST_CHARGE);
    const int was_faulty = (c->fault != FAULT_NONE);
    const int too_hot = in->temp_dc > TEMP_FAULT_DC || in->temp_dc < TEMP_MIN_DC;

    c->reset_done = 0;
    if (!plugged) {
        c->fault_count = 0;                             /* 리셋 기다림은 차를 빼도 남는다 */
    }
    if (in->leak || too_hot) {
        c->fault = in->leak ? FAULT_LEAK : FAULT_HOT;
        c->clear_count = 0;
        if (!was_faulty && charging && plugged) {
            c->fault_count++;
            if (c->fault_count >= FAULT_MAX) {
                c->need_reset = 1;
                c->prio = 0;
            }
        }
    } else if (c->need_reset) {
        if (reset_pressed) {
            c->fault = FAULT_NONE;
            c->fault_count = 0;
            c->need_reset = 0;
            c->reset_done = 1;
        }
    } else if (was_faulty) {
        c->clear_count++;
        if (c->clear_count >= FAULT_CLEAR_COUNT) {
            c->fault = FAULT_NONE;
        }
    }
    c->ignore_start = was_faulty || c->fault != FAULT_NONE || c->testing;

    if (in->temp_dc > TEMP_HOT_DC) {
        if (!c->hot && charging) {
            c->hot_cap_da = hot_cap_of(c->offer_da);    /* 충전 중이 아니면 붙을 때 enter가 정한다 */
        }
        c->hot = 1;
    } else if (in->temp_dc < TEMP_COOL_DC && in->temp_dc >= TEMP_MIN_DC) {
        c->hot = 0;
        c->hot_cap_da = 0;
    }
    if (!plugged) {
        c->hot_cap_da = 0;
    }
}

/* 마지막 정상 부하를 갱신하고, 차들이 합쳐서 쓸 수 있는 여유를 구한다. 매 호출 한 번 부른다. */
static int32_t update_spare(const ctrl_in_t *in)
{
    int32_t limit = in->home_limit_da;

    if (limit < LIMIT_MIN_DA || limit > LIMIT_MAX_DA) {
        limit = LIMIT_DEFAULT_DA;
    }
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        s_load_known = 1;
        s_load_da = in->home_load_da;
        s_load_age = 0;
    } else if (s_load_known) {
        s_load_age++;
        if (s_load_age > LOAD_HOLD_TICKS) {
            s_load_known = 0;
        }
    }
    return s_load_known ? limit - s_load_da : 0;
}

/* 초과가 5초 넘게 이어졌으면 1. 매 호출 한 번 부른다. */
static int over_too_long(int32_t *count, int over)
{
    if (!over) {
        *count = 0;
        return 0;
    }
    age(count, OVER_ALLOWED);
    return *count > OVER_ALLOWED;
}

/* 과전류나 집 한도 초과로 끊을 커넥터를 trip에 표시한다. 매 호출 한 번 부른다. */
static void find_trips(const conn_in_t in[], int32_t spare, int trip[])
{
    int charging = 0;
    int greedy = 0;             /* 자기 허용 전류보다 더 쓰는 커넥터 수 */
    int64_t meas_sum = 0;
    int over_home, home_late, i;

    for (i = 0; i < CONNECTORS; i++) {
        if (s_conn[i].state == ST_CHARGE) {
            charging++;
            meas_sum += in[i].meas_da;
            greedy += (in[i].meas_da > s_conn[i].offer_da);
        } else if (s_conn[i].testing) {
            meas_sum += min32(in[i].meas_da, TEST_DA);  /* 계측기가 더 쓴 것 때문에 옆 차를 끊지 않는다 */
        }
    }
    over_home = charging > 0 && s_load_known && meas_sum > spare;
    home_late = over_too_long(&s_home_count, over_home);
    if (home_late) {
        s_home_count = 0;
    }

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        const int on = (c->state == ST_CHARGE);
        const int over_offer = on && in[i].meas_da > c->offer_da + OVER_MARGIN_DA;

        trip[i] = over_too_long(&c->over_count, over_offer);
        if (over_home && charging == CONNECTORS && over_offer && c->lowered_age > LOWERED_TICKS) {
            trip[i] = 1;                                /* 바로 차단 */
        }
        if (home_late && on && (greedy == 0 || in[i].meas_da > c->offer_da)) {
            trip[i] = 1;                                /* 5초 뒤 차단 */
        }
    }
}

/* 직전 상태가 쉼인 호출에서 여유가 need 이상인 연속 횟수를 센다. RESUME_COUNT까지만 센다. */
static void count_enough(const conn_t *c, int32_t *count, int32_t spare, int32_t need)
{
    if (c->state != ST_PAUSE || spare < need) {
        *count = 0;
    } else if (*count < RESUME_COUNT) {
        (*count)++;
    }
}

/* 재개 조건 1, 2: 쉬는 동안 여유가 10초 이어졌고, 긴 쉼이면 5분도 지났으면 1. 매 호출 한 번 부른다. */
static int resume_ready(conn_t *c, int32_t spare)
{
    count_enough(c, &c->resume_count, spare, SPARE_MIN_DA);
    return c->resume_count >= RESUME_COUNT &&
           (!c->pause_long || c->pause_age >= PAUSE_LONG_TICKS);
}

static int is_time(int32_t min)
{
    return min >= 0 && min < DAY_MIN;
}

/* 시계가 나아간 만큼 s_minutes를 늘린다. 시계는 맞는 시각이라고 보므로 작아졌으면 자정을 넘긴 것이다.
 * 매 호출 한 번 부른다. */
static void update_minutes(int32_t clock_min)
{
    if (is_time(clock_min)) {
        if (s_prev_clock >= 0) {
            s_minutes += (uint32_t)((clock_min - s_prev_clock + DAY_MIN) % DAY_MIN);
        }
        s_prev_clock = clock_min;
    }
}

/* now가 start부터 end 직전까지에 들면 1. start > end면 자정을 넘는다. 같으면 늘 0. */
static int in_window(int32_t now, int32_t start, int32_t end)
{
    return (start <= end) ? (now >= start && now < end) : (now >= start || now < end);
}

/* 시각 from부터 to까지의 분, 0~DAY_MIN-1. 둘 다 시각이어야 한다. */
static int32_t minutes_until(int32_t from, int32_t to)
{
    return (to - from + DAY_MIN) % DAY_MIN;
}

/* 예약의 세 시각이 모두 범위 안이면 1. */
static int has_times(const conn_in_t *in)
{
    return is_time(in->clock_min) && is_time(in->sched_start_min) && is_time(in->sched_end_min);
}

/* 실제 예약 입력과 연장(2.10)으로 본 예약. 우선은 보지 않는다. update_minutes 뒤에 부른다. */
static sched_t sched_of(const conn_t *c, const conn_in_t *in)
{
    if (!in->sched_on) {
        return SCHED_OFF;
    }
    if (!has_times(in)) {
        return SCHED_NEVER;
    }
    if (s_minutes < (uint32_t)c->extend_min) {
        return SCHED_INSIDE;                            /* 연장 중. 첫 호출의 s_minutes는 0이다 */
    }
    if (in->sched_start_min == in->sched_end_min) {
        return SCHED_NEVER;
    }
    return in_window(in->clock_min, in->sched_start_min, in->sched_end_min) ? SCHED_INSIDE : SCHED_AHEAD;
}

/* 첫 호출에 정하는 연장 길이: 정전이 시작된 때 남아 있던 예약 시간. 예약 시간 안이 아니었으면 0. */
static int32_t extension_of(const conn_in_t *in, int32_t outage_min)
{
    int32_t cut;

    if (!in->sched_on || !has_times(in) || outage_min < 0 || outage_min > OUTAGE_MAX_MIN) {
        return 0;
    }
    cut = minutes_until(outage_min % DAY_MIN, in->clock_min);
    if (minutes_until(cut, in->sched_start_min) == 1) {
        cut = in->sched_start_min;                      /* 분을 버리며 생긴 차이 */
    }
    return in_window(cut, in->sched_start_min, in->sched_end_min) ? minutes_until(cut, in->sched_end_min) : 0;
}

/* 2.10: 정전 직전의 기록을 되살린다. 첫 ctrl_step에서 다른 처리보다 먼저 한 번 부른다. */
static void restore(const saved_t saved[], const conn_in_t in[], int32_t outage_min)
{
    const int distinct = saved[0].user != saved[1].user;
    const int32_t outage = (outage_min >= 0 && outage_min <= OUTAGE_MAX_MIN) ? outage_min : 0;
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        const saved_t *old = &saved[i];
        const int was_charging = (old->lamp == LAMP_CHARGING);
        conn_t *c = &s_conn[i];

        if (old->need_reset == 1) {
            c->need_reset = 1;
            c->fault = (old->fault == FAULT_HOT) ? FAULT_HOT : FAULT_LEAK;
        }
        if ((!was_charging && old->lamp != LAMP_WAITING) || !distinct || old->user < 1 || old->user > CARD_MAX) {
            continue;
        }
        c->user = old->user;
        c->confirmed = 1;
        c->state = ST_PAUSE;
        c->back = 1;
        c->locked = was_charging || old->fault == FAULT_NONE;   /* 고장으로 풀려 있던 차는 충전이 될 때 잠근다 */
        c->charged = was_charging;
        c->tap_min = 0u - (uint32_t)outage;             /* s_minutes는 0에서 시작한다 */
        c->prio = old->prio == 1 && !c->need_reset && (i == 0 || !s_conn[0].prio);
        c->extend_min = was_charging ? extension_of(&in[i], outage_min) : 0;
    }
}

/* 2.10: 이어서 하기를 기다리다 카드로 끝낸 차에 시작까지 눌렀으면, 끝내지 않은 것으로 되돌린다.
 * 다시 댄 카드의 지난 시간은 update_cards가 나중에 늘리므로 여기서는 하나 모자란다.
 * update_fault 뒤, sched_of 앞에서 매 호출 한 번 부른다. */
static void undo_ending(conn_t *c, const conn_in_t *in)
{
    c->undone = c->undo && c->retapped && c->retap_age < CARD_TICKS && is_plugged(in->car) &&
                start_pressed(c, in);
    if (c->undone) {
        c->locked = c->undo_locked;
        c->prio = c->undo_prio;
        c->extend_min = c->undo_extend_min;
        c->undo = 0;
    }
    if (!in->sched_on) {
        c->extend_min = 0;                              /* 예약을 끄면 연장도 없어진다 */
        c->undo_extend_min = 0;
    }
}

/* 예약 막힘이면 1. 우선이 걸렸거나 정비 시작인 커넥터는 예약이 없는 셈 친다. */
static int is_blocked(const conn_t *c, sched_t sched)
{
    return !c->prio && !c->service && (sched == SCHED_AHEAD || sched == SCHED_NEVER);
}

/* 태양광 적용이면 1. */
static int uses_sun(const conn_t *c, const conn_in_t *in, sched_t sched)
{
    return in->solar_on && (sched != SCHED_INSIDE || c->service) && !c->prio;
}

/* 태양광 적용인 두 대가 함께 충전하는 데 필요한 태양광. 집 여유가 12A보다 적으면 두 대가 받을 만큼이다. */
static int32_t sun_need_both(int32_t spare)
{
    return 2 * min32(SUN_MIN_DA, spare / CONNECTORS);
}

/* 이번 호출의 태양광 값을 구하고, 그것이 이어진 횟수를 센다. 매 호출 한 번 부른다. */
static int32_t update_sun(int32_t solar_spare_da, int32_t spare)
{
    const int32_t sun = (solar_spare_da >= 0 && solar_spare_da <= SUN_MAX_DA) ? solar_spare_da : 0;

    if (sun < SUN_MIN_DA) {
        s_sun_alone = 0;
    } else if (s_sun_alone < SUN_COUNT) {
        s_sun_alone++;
    }
    if (sun < SUN_MIN_DA || sun < sun_need_both(spare)) {
        s_sun_both = 0;
    } else if (s_sun_both < SUN_COUNT) {
        s_sun_both++;
    }
    return sun;
}

/* 24시간 만료이면 1. 태양광 적용과 이어진 횟수를 정한 뒤에 부른다. */
static int is_expired(const conn_t *c, const conn_t *other)
{
    const int waiting_sun = s_sun_alone < SUN_COUNT ||
                            (other->solar && other->state == ST_CHARGE && s_sun_both < SUN_COUNT);

    return c->user != 0 && s_minutes - c->tap_min >= DAY_MIN && !c->charged &&
           c->state == ST_PAUSE && c->solar && waiting_sun;
}

/* 다시 댄 카드로 시작을 눌렀거나 예약으로 시작했다. 그 카드를 댄 때부터 24시간을 센다. */
static void use_retap(conn_t *c)
{
    if (c->retapped) {
        c->need_card = 0;
        c->retapped = 0;
        c->undo = 0;
        c->tap_min = c->retap_min;
    }
}

/* 카드를 커넥터의 임시 인증으로 한다. ticks는 그 카드를 댄 호출부터 지난 호출 수, minutes는 그 호출의 s_minutes. */
static void authorize(conn_t *c, int32_t card, int32_t ticks, uint32_t minutes)
{
    c->user = card;
    c->confirmed = 0;
    c->auth_age = ticks;
    c->auth_changed = 1;
    c->tap_min = minutes;
    c->charged = 0;
}

/* 2.1의 3에서 주인 카드를 새로 댄 때. */
static void owner_card(conn_t *c, const conn_in_t *in)
{
    if (!c->confirmed) {
        c->auth_age = 0;
        c->tap_min = s_minutes;
    } else if (c->undone || (waits_back(c) && start_pressed(c, in))) {
        return;                                         /* 카드와 시작을 함께 했다. 끝내지 않고 계속 기다린다 */
    } else if (c->locked || c->state != ST_NONE) {
        c->ending = 1;
    } else if (c->need_card) {
        c->retapped = 1;
        c->retap_age = 0;
        c->retap_min = s_minutes;
    }
}

/* 인증 없이 꽂혀서 새 카드를 받을 커넥터면 1. 시험 중이거나 무카드 충전 중이던 커넥터는 받지 않는다. */
static int is_vacant(const conn_t *c, const conn_in_t *in)
{
    return c->user == 0 && is_plugged(in->car) && !c->testing && !c->cardless && !c->key_removed;
}

/* 2.1의 3: 등록된 카드를 새로 댔다. */
static void registered_card(int32_t card, const conn_in_t in[])
{
    conn_t *temporary = 0;
    int temporaries = 0;
    int vacant = 0;             /* 인증 없이 꽂힌 커넥터 수 */
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        if (c->user == card) {
            owner_card(c, &in[i]);                      /* 다른 커넥터에는 쓰지 않는다 */
            return;
        }
        if (c->user == 0) {
            vacant += is_vacant(c, &in[i]);
        } else if (!c->confirmed) {
            temporary = c;
            temporaries++;
        }
    }
    if (vacant == 0 && temporaries == 1) {
        authorize(temporary, card, 0, s_minutes);
        if (s_pending == card) {
            s_pending = 0;                              /* 한 카드는 한 커넥터에만 */
        }
    } else {
        s_pending = card;
        s_pending_age = 0;
        s_pending_min = s_minutes;
    }
}

/* 2.1의 4: 대기 카드를 쓸 커넥터. 아직 정할 수 없으면 0. */
static conn_t *pending_target(const conn_in_t in[], const sched_t sched[])
{
    conn_t *pressed = 0;
    conn_t *planned = 0;
    conn_t *only = 0;
    int vacant = 0;
    int i;

    for (i = CONNECTORS - 1; i >= 0; i--) {             /* 둘 다 맞으면 A가 남도록 뒤에서부터 */
        conn_t *c = &s_conn[i];

        if (!is_vacant(c, &in[i])) {
            continue;
        }
        vacant++;
        only = c;
        if (start_pressed(c, &in[i])) {
            pressed = c;
        }
        if (sched[i] == SCHED_INSIDE && in[i].car != CAR_FULL) {
            planned = c;
        }
    }
    if (vacant == 1) {
        return only;
    }
    return pressed ? pressed : planned;
}

/* 2.1의 1~5와 카드 안내. decide 앞에서 매 호출 한 번 부른다. 6~9는 enter가 한다. */
static void update_cards(int32_t card, const conn_in_t in[], const sched_t sched[])
{
    const int tapped = s_card_known && card != 0 && card != s_prev_card;
    int i;

    age(&s_msg_age, MSG_TICKS);
    age(&s_pending_age, CARD_TICKS);
    if (s_pending_age > CARD_TICKS) {
        s_pending = 0;
    }
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        c->auth_changed = 0;
        c->ending = 0;
        c->expired = 0;
        age(&c->auth_age, CARD_TICKS);
        age(&c->retap_age, CARD_TICKS);
        if (!is_plugged(in[i].car)) {
            forget_card(c);
            c->locked = 0;
            c->need_start = 0;
        } else if (c->user != 0 && !c->confirmed && c->auth_age > CARD_TICKS) {
            forget_card(c);
        } else if (is_expired(c, &s_conn[1 - i])) {
            forget_card(c);
            c->locked = 0;                              /* 풀 수 있는 카드가 없어진다 */
            c->expired = 1;
        }
        if (c->retap_age > CARD_TICKS) {
            c->retapped = 0;
            c->undo = 0;
        }
    }

    if (tapped) {
        const int registered = (card >= 1 && card <= CARD_MAX);

        s_msg = registered ? MSG_ACCEPTED : MSG_REJECTED;
        s_msg_age = 0;
        if (registered) {
            registered_card(card, in);
        }
    } else if (s_msg_age >= MSG_TICKS && card == 0) {
        s_msg = MSG_NONE;
    }
    s_card_known = 1;
    s_prev_card = card;

    if (s_pending != 0) {
        conn_t *target = pending_target(in, sched);

        if (target) {
            authorize(target, s_pending, s_pending_age, s_pending_min);
            s_pending = 0;
        }
    }

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        if (c->user != 0 && start_pressed(c, &in[i])) {
            c->confirmed = 1;
            c->need_start = 0;
            use_retap(c);
        }
        if (c->auth_changed) {
            c->need_start = 0;
        }
        if (c->reset_done && is_plugged(in[i].car)) {
            c->need_start = 1;
            c->start_ahead = 0;
        }
    }
}

/* 2.11.2: 정비 모드가 아니면 정비 시작 표시를 지우고, 무카드 충전이었으면 끝내게 한다. uses_sun 앞에서 부른다. */
static void leave_service(conn_t *c, int service_on)
{
    c->key_removed = c->cardless && !service_on;
    if (!service_on) {
        c->service = 0;
        c->cardless = 0;
    }
}

/* 2.11.2: 정비 모드에서 시작을 눌렀으면 정비 시작으로 한다. update_cards 뒤, update_prio 앞에서 부른다. */
static void start_service(conn_t *c, const conn_in_t *in, int service_on)
{
    c->service_new = service_on && start_pressed(c, in) && (in->car == CAR_NOT_READY || in->car == CAR_REQUEST) &&
                     (c->state == ST_NONE || c->state == ST_WAIT);
    if (c->service_new) {
        c->service = 1;
        c->cardless = (c->user == 0 || c->need_card);
    }
}

/* 예약 건너뜀 중 3.1의 결과와 관계없는 것과, 기다리던 예약이 꺼졌는지를 정한다. update_cards 뒤, decide 앞에서 매 호출 한 번 부른다.
 * 충전이 끝나서 건너뛰는 것과 버튼으로 다시 시작해 지우는 것은 decide가 한다.
 * sched는 실제 예약이다. 우선이 걸렸거나 정비 시작이면 예약을 기다리는 중이 아니므로 버튼으로 바꾸지 않는다.
 * 시험 중에도 정지 버튼으로 건너뛰지 않는다. */
static void update_skip(conn_t *c, const conn_in_t *in, sched_t sched)
{
    const int plugged = (in->car == CAR_NOT_READY || in->car == CAR_REQUEST);

    c->released = (sched == SCHED_OFF && c->sched_waiting && c->user != 0);
    if (sched == SCHED_OFF) {
        c->skip = 0;
    } else if (sched == SCHED_INSIDE) {
        if (!is_plugged(in->car) || (c->auth_changed && !c->service)) {
            c->skip = 0;                                /* 예약 시간 안에 새로 꽂거나 카드를 대면 시작한다 */
        }
    } else if (sched == SCHED_AHEAD) {
        /* 건너뛴 예약 시간이 끝났다. 예약 시각을 고쳐서 밖이 된 것은 끝난 것이 아니라서,
         * 고치기 전의 시각으로도 밖이어야 한다 */
        if (c->was_inside && !in_window(in->clock_min, c->was_start_min, c->was_end_min)) {
            c->skip = 0;
        }
        if (!c->service && plugged && start_pressed(c, in)) {
            c->skip = 0;
        }
        if (!c->prio && !c->service && !c->testing && plugged && c->user != 0 && in->stop && !c->prev_stop) {
            c->skip = 1;
        }
        if (c->need_card && !c->service) {
            c->need_ahead = 1;
        }
        if (c->need_start && !c->service) {
            c->start_ahead = 1;
        }
    }
    if (sched == SCHED_INSIDE || sched == SCHED_AHEAD) {
        c->was_inside = (sched == SCHED_INSIDE);
        c->was_start_min = in->sched_start_min;
        c->was_end_min = in->sched_end_min;
    }
    if (c->prio_new) {
        c->skip = 0;
    }
}

/* 이번 호출에 예약을 기다렸는지를 다음 호출의 released를 위해 기억한다. enter 뒤에 부른다. */
static void note_waiting(conn_t *c, const conn_in_t *in, sched_t sched)
{
    const int plugged = (in->car == CAR_NOT_READY || in->car == CAR_REQUEST);

    c->sched_waiting = (sched == SCHED_AHEAD && !c->prio && !c->service && plugged && c->user != 0 &&
                        !c->need_card && !c->need_start && !c->skip);
}

/* 충전이나 충전 요청을 끝낸다. 예약 시간 안이면 남은 예약 시간에 저절로 다시 시작하지 않는다. */
static state_t finish(conn_t *c, sched_t sched)
{
    if (sched == SCHED_INSIDE) {
        c->skip = 1;
    }
    return ST_NONE;
}

/* 시작 처리. car는 1 또는 2다. */
static state_t begin(const conn_in_t *in)
{
    if (in->car == CAR_NOT_READY) {
        return ST_WAIT;
    }
    return (in->cable_da >= CABLE_MIN_DA) ? ST_HOPE : ST_NONE;
}

/* 3.1: 다른 커넥터를 보지 않고 정할 수 있는 데까지 정한다.
 * sched는 실제 예약이다. 버튼을 새로 누르거나 예약이나 우선으로 시작을 받아들였으면 *accepted를 1로 한다. */
static state_t decide(conn_t *c, const conn_in_t *in, sched_t sched, int trip, int *accepted)
{
    const int charging = (c->state == ST_CHARGE);
    /* R9a: 본인이 멈추거나 리셋한 뒤에는 그 뒤에 새로 온 시작 시각에만 저절로 시작한다 */
    const int planned = sched == SCHED_INSIDE && !c->service && !c->skip && (!c->need_card || c->need_ahead) &&
                        (!c->need_start || c->start_ahead);

    *accepted = 0;

    if (!is_plugged(in->car)) {
        return ST_NONE;                                 /* R1 */
    }
    if (in->car == CAR_FULL) {
        return finish(c, sched);                        /* R2 */
    }
    if (is_blocked(c, sched)) {
        return ST_NONE;                                 /* R2a */
    }
    if (charging && in->car == CAR_NOT_READY) {
        return finish(c, sched);                        /* R3 */
    }
    if ((charging || c->state == ST_TURN || c->state == ST_JOIN || c->state == ST_PAUSE) &&
        in->cable_da < CABLE_MIN_DA) {
        return finish(c, sched);                        /* R4 */
    }
    if (trip) {
        return finish(c, sched);                        /* R5 */
    }
    if (c->ending) {                                    /* R6 */
        if (c->state != ST_NONE) {                      /* 잠금만 푼 것은 본인이 멈춘 것이 아니다 */
            c->need_card = 1;
            c->need_ahead = 0;
            c->retapped = 0;
            if (waits_back(c)) {                        /* 시작까지 누르면 되돌린다 (2.10) */
                c->retapped = 1;
                c->retap_age = 0;
                c->retap_min = s_minutes;
                c->undo = 1;
                c->undo_locked = c->locked;
                c->undo_prio = c->prio;
                c->undo_extend_min = c->extend_min;
            }
        }
        return finish(c, sched);
    }
    if (c->key_removed || (c->cardless && !c->service_new && in->stop)) {
        return ST_NONE;                                 /* R6c, R6d */
    }
    if (c->reset_done) {
        return ST_NONE;                                 /* R6a */
    }
    if (c->expired) {
        return ST_NONE;                                 /* R6b */
    }
    if (charging) {
        return ST_HOPE;                                 /* R7a */
    }
    if (c->state == ST_PAUSE) {
        if (start_edge(c, in) && !waits_back(c)) {
            return finish(c, sched);                    /* R7b. 정지를 함께 눌러도 취소한다 */
        }
        return (in->car == CAR_REQUEST) ? ST_HOPE : ST_PAUSE;   /* R7c */
    }
    if (c->state == ST_TURN || c->state == ST_JOIN) {   /* R7d */
        c->wait_ticks = 0;
        return (in->car == CAR_REQUEST) ? ST_HOPE : ST_WAIT;
    }
    if (c->service_new || (c->user != 0 && !c->need_card && start_pressed(c, in))) {    /* R8 */
        state_t next = begin(in);

        c->wait_ticks = 0;
        *accepted = (next != ST_NONE);
        if (next != ST_NONE && !c->service) {
            c->skip = 0;
        }
        return next;
    }
    if (c->state == ST_WAIT && c->wait_ticks < WAIT_MAX_TICKS) {
        c->wait_ticks++;                                /* R9 */
        return begin(in);
    }
    if (c->user != 0 && (planned || c->released || (c->prio_new && c->state == ST_NONE))) {  /* R9a, R9b, R9c */
        const state_t next = begin(in);

        if (c->state == ST_NONE) {
            c->wait_ticks = 0;
            *accepted = (next != ST_NONE);
        }
        return next;
    }
    return ST_NONE;                                     /* R10 */
}

/* 충전을 걸어 둔 차라서 우선 버튼이 들으면 1. update_cards 뒤에 부른다. */
static int can_prioritize(const conn_t *c, const conn_in_t *in, sched_t sched)
{
    if ((in->car != CAR_NOT_READY && in->car != CAR_REQUEST) || c->need_reset) {
        return 0;
    }
    if (c->state != ST_NONE || c->service_new) {
        return 1;
    }
    if (c->user == 0 || c->need_card) {
        return 0;
    }
    return start_pressed(c, in) ||
           ((sched == SCHED_AHEAD || sched == SCHED_NEVER) && c->confirmed && !c->need_start);
}

/* 2.8의 걸기. 우선은 나중에 누른 한쪽에만 둔다. update_cards 뒤, update_skip 앞에서 매 호출 한 번 부른다. */
static void update_prio(const conn_in_t in[], const sched_t sched[], const int trip[])
{
    int done = 0;
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        const int pressed = in[i].prio_btn && !c->prev_prio_btn && !c->testing;

        c->prev_prio_btn = in[i].prio_btn;
        c->prio_new = 0;
        if (pressed && !done && can_prioritize(c, &in[i], sched[i])) {
            conn_t trial = *c;          /* 걸렸다고 보고 3.1을 해 본다. 충전 요청이 끝나면 없던 누름이다 */
            int accepted;

            trial.prio = 1;
            trial.prio_new = 1;
            update_skip(&trial, &in[i], sched[i]);
            if (decide(&trial, &in[i], sched[i], trip[i], &accepted) != ST_NONE) {
                c->prio = 1;
                c->prio_new = 1;
                s_conn[1 - i].prio = 0;
                s_conn[1 - i].undo_prio = 0;
                done = 1;
            }
        }
    }
}

/* 시험할 수 있는 쉬고 있는 커넥터면 1: 충전을 걸어 두지도, 예약을 기다리지도 않는다. update_skip 뒤에 부른다. */
static int is_idle(const conn_t *c, const conn_in_t *in, sched_t sched, int trip)
{
    conn_t trial = *c;          /* 3.1을 해 보기만 한다. 시험하면 3.1의 결과는 쓰지 않는다 */
    int accepted;

    if (c->state != ST_NONE || decide(&trial, in, sched, trip, &accepted) != ST_NONE) {
        return 0;
    }
    return !(is_blocked(c, sched) && (in->car == CAR_NOT_READY || in->car == CAR_REQUEST) &&
             c->user != 0 && c->confirmed && !c->need_card && !c->need_start);
}

/* 2.11.1의 시험 정하기. involved에는 직전이나 이번 호출에 시험 중인 커넥터(R0)를 표시한다.
 * 이번 호출의 시험 몫을 돌려준다. 매 호출 한 번 부른다. */
static int32_t update_tests(const conn_in_t in[], const sched_t sched[], const int trip[], int service_on,
                            int32_t spare, int involved[])
{
    int on[CONNECTORS];
    int32_t load = 0;
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        const int pressed = in[i].test_btn && !c->prev_test_btn;

        c->prev_test_btn = in[i].test_btn;
        involved[i] = c->testing;
        on[i] = service_on && !in[i].stop && c->fault == FAULT_NONE && spare >= TEST_DA;
        if (c->testing) {
            c->test_ticks++;
            on[i] = on[i] && c->test_ticks < TEST_TICKS;
        } else {
            c->test_ticks = 0;
            on[i] = on[i] && pressed && is_idle(c, &in[i], sched[i], trip[i]);
        }
    }
    if (on[0] && on[1] && spare < CONNECTORS * TEST_DA) {   /* 먼저 시작한 쪽만. 같으면 A */
        on[s_conn[1].test_ticks > s_conn[0].test_ticks ? 0 : 1] = 0;
    }
    for (i = 0; i < CONNECTORS; i++) {
        s_conn[i].testing = on[i];
        involved[i] = involved[i] || on[i];
        load += on[i] ? TEST_DA : 0;
    }
    return load;
}

/* 이번 호출의 집 몫. continuing은 충전을 이어 가는 커넥터가 있는지, sharers는 몫을 받는 커넥터 수. */
static int32_t next_share(int32_t spare, int sharers, int continuing)
{
    const int32_t each = spare / sharers;

    if (continuing && each > s_share_da) {
        return s_share_da + SHARE_STEP_DA;
    }
    return each;                                        /* 시작할 때와 줄일 때는 바로 */
}

/* 태양광 쉼을 따질 커넥터(2.7의 "대상")이면 1. */
static int depends_on_sun(const conn_t *c, state_t next, int32_t spare)
{
    return c->solar && next == ST_HOPE && c->fault == FAULT_NONE && spare >= SPARE_MIN_DA;
}

/* 태양광으로 충전하던 커넥터가 이번 호출에도 이어 가면 1. judge_continuing 뒤에 부른다. */
static int sun_continues(const conn_t *c, state_t next, int32_t spare)
{
    return depends_on_sun(c, next, spare) && c->state == ST_CHARGE && !c->sun_rest;
}

/* 2.7의 판정 1: 충전 중이던 커넥터가 이어 갈지, 보탤지, 쉴지. 모든 커넥터의 태양광 쉼과 보탬을 새로 정한다. */
static void judge_continuing(const state_t next[], int32_t spare, int32_t sun)
{
    int mine[CONNECTORS], left[CONNECTORS];
    int count = 0;
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        c->sun_rest = 0;
        c->boosting = 0;
        mine[i] = depends_on_sun(c, next[i], spare) && c->state == ST_CHARGE;
        left[i] = c->boost_ticks < BOOST_TICKS;
        count += mine[i];
    }
    if (count == CONNECTORS && spare < CONNECTORS * SPARE_MIN_DA) {
        left[0] = left[1] = 0;                          /* 나눠야 하는 여유에는 보태지 않는다 (Q67) */
    }
    if (sun >= SUN_MIN_DA) {
        if (count < CONNECTORS || sun >= sun_need_both(spare)) {
            return;                                     /* 모두 태양광만으로 된다 */
        }
        if (!left[0] || !left[1]) {                     /* 한 대만 태양광을 모두 받는다. 둘 다 다 썼으면 A다 */
            s_conn[left[1] ? 0 : 1].sun_rest = 1;
            return;
        }
    }
    for (i = 0; i < CONNECTORS; i++) {
        s_conn[i].boosting = mine[i] && left[i];
        s_conn[i].sun_rest = mine[i] && !left[i];
    }
}

/* 재개 조건 3: 태양광 적용이 아니거나, 태양광이 60초 이어졌으면 1. */
static int sun_ready(int me, const state_t next[], int32_t spare)
{
    const int shared = sun_continues(&s_conn[1 - me], next[1 - me], spare);

    return !s_conn[me].solar || (shared ? s_sun_both : s_sun_alone) >= SUN_COUNT;
}

/* 이번 호출에 충전을 이어 가면 1(2.5). judge_continuing 뒤에 부른다. */
static int continues(const conn_t *c, state_t next)
{
    return next == ST_HOPE && c->state == ST_CHARGE && c->fault == FAULT_NONE && !c->sun_rest && !c->pushed;
}

/* 희망인데 아직 충전 중이 아닌 커넥터가, 다른 차만 아니면 이번 호출에 붙을 수 있으면 1. car_spare는 차 여유다. */
static int can_attach(const conn_t *c, state_t next, int32_t car_spare, int32_t sun, int resume)
{
    return next == ST_HOPE && c->fault == FAULT_NONE && car_spare >= SPARE_MIN_DA && c->state != ST_CHARGE &&
           (!c->solar || sun >= SUN_MIN_DA) && (c->state != ST_PAUSE || resume) && !c->back_hold;
}

/* 기다릴 남은 호출 수. 간격, 양보, 복귀 남은 시간 중 가장 긴 것이다. */
static int32_t wait_left(const conn_t *c)
{
    const int32_t left = (c->gap_left > c->yield_left) ? c->gap_left : c->yield_left;
    const int32_t back = back_left(c);

    return (left > back) ? left : back;
}

/* 2.10의 복귀 조건이 성립하면 1. 마지막 1초는 첫 차를 낮추는 합류에 쓴다. judge_continuing 뒤에 부른다. */
static int back_ready(int me, const state_t next[], int32_t spare, int32_t pair_min)
{
    const int32_t left = back_left(&s_conn[me]);

    return left == 0 ||
           (left <= JOIN_TICKS && spare >= pair_min && continues(&s_conn[1 - me], next[1 - me]));
}

/* 2.10의 순서: 둘이 함께 이어서 할 수 있을 때 먼저 붙는 쪽. */
static int back_first(const conn_in_t in[])
{
    int32_t left[CONNECTORS];
    int i;

    if (s_conn[0].prio || s_conn[1].prio) {
        return s_conn[0].prio ? 0 : 1;
    }
    if (!in[0].sched_on || !in[1].sched_on) {
        return (!in[0].sched_on && in[1].sched_on) ? 1 : 0;
    }
    for (i = 0; i < CONNECTORS; i++) {                  /* 예약 끝까지 남은 분. 연장은 보지 않는다 */
        left[i] = minutes_until(in[i].clock_min, in[i].sched_end_min);
        if (left[i] == 0) {
            left[i] = DAY_MIN;
        }
    }
    return (left[1] < left[0]) ? 1 : 0;
}

/* 이어서 할 두 대가 함께 붙을 수 있으면 한쪽만 먼저 붙이고 다른 쪽은 1분을 띄운다. take_turns 앞에서 부른다. */
static void order_back(const conn_in_t in[], int can[])
{
    if (s_conn[0].back && s_conn[1].back && can[0] && can[1]) {
        const int second = 1 - back_first(in);

        s_conn[second].back_gap = BACK_GAP_TICKS;
        s_conn[second].back_hold = 1;
        can[second] = 0;
    }
}

/* 복귀 표시를 지우고 1분 간격을 정한다. 두 커넥터의 enter 뒤에 매 호출 한 번 부른다. */
static void update_back(void)
{
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        if (s_conn[i].back && s_conn[i].state == ST_CHARGE) {
            s_conn[i].back = 0;
            s_conn[1 - i].back_gap = BACK_GAP_TICKS;
        }
    }
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        if (c->state == ST_NONE && back_left(c) == 0) {
            c->back = 0;
        }
    }
}

/* 신고 3-1~3-3의 기다릴 시간을 정한다. can은 이번 호출에 붙을 수 있는지. */
static void take_turns(const state_t next[], const int accepted[], const int can[])
{
    const int first = s_conn[1].prio ? 1 : 0;   /* 함께 붙으려 할 때 먼저인 쪽 */
    conn_t *f = &s_conn[first];
    conn_t *s = &s_conn[1 - first];
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        if (accepted[i] || c->prio) {           /* 우선이 걸린 커넥터는 기다리지 않는다 */
            c->gap_left = 0;
            c->yield_left = 0;
        }
        if (accepted[i] && !c->prio && c->was_full && continues(&s_conn[1 - i], next[1 - i])) {
            c->yield_left = YIELD_TICKS;
        }
    }
    if (accepted[0] && accepted[1]) {
        s->gap_left = START_GAP_TICKS;
    }
    if (f->state == ST_PAUSE && s->state == ST_PAUSE && can[first] && !(f->back && s->back)) {
        if (can[1 - first] && f->yield_left > 0) {
            f->gap_left = RESUME_GAP_TICKS;     /* 끼어들 차례가 아직이면 먼저 붙지 않는다 */
        } else if (next[1 - first] == ST_PAUSE || next[1 - first] == ST_HOPE) {
            s->gap_left = RESUME_GAP_TICKS;
        }
    }
}

/* 2.7의 판정 1a: 12A가 안 되는 여유를 나눠야 하면 보태지 않고 다른 차에 내준다. take_turns 뒤에 부른다. */
static void judge_boosting(const state_t next[], const int can[], int32_t spare, int32_t sun)
{
    int i;

    if (spare >= CONNECTORS * SPARE_MIN_DA) {
        return;
    }
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        const conn_t *o = &s_conn[1 - i];
        const int sunless = o->solar && sun < SUN_MIN_DA && o->state != ST_CHARGE;  /* 판정 2에서 쉴 차 */

        if (c->boosting && next[1 - i] == ST_HOPE && o->fault == FAULT_NONE && !o->sun_rest && !sunless &&
            (o->state == ST_CHARGE || o->state == ST_JOIN || (can[1 - i] && wait_left(o) == 0))) {
            c->boosting = 0;
            c->sun_rest = 1;
        }
    }
}

/* 2.7의 판정 2: 충전 중이 아니던 커넥터는 보태지 않고, 태양광이 충분할 때만 붙는다. take_turns 뒤에 부른다. */
static void judge_attaching(const state_t next[], const int can[], int32_t spare, int32_t sun)
{
    const int both_short = sun < sun_need_both(spare);
    int rivals = 0;             /* 이번 호출에 태양광으로 붙을 수 있는 커넥터 수 */
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        if (!depends_on_sun(c, next[i], spare) || c->state == ST_CHARGE) {
            continue;
        }
        c->sun_rest = sun < SUN_MIN_DA ||
                      (both_short && sun_continues(&s_conn[1 - i], next[1 - i], spare));
        rivals += can[i];
    }
    if (rivals == CONNECTORS && both_short) {
        s_conn[wait_left(&s_conn[0]) > 0 ? 0 : 1].sun_rest = 1;     /* 기다리는 쪽. 없으면 B */
    }
}

/* 뜨거운 커넥터면 상한까지만 준다. 상한을 아직 정하지 않았으면 그대로다. */
static int32_t capped(const conn_t *c, int32_t offer)
{
    return (c->hot_cap_da > 0) ? min32(offer, c->hot_cap_da) : offer;
}

/* 케이블, 32A, 뜨거움 상한 가운데 가장 작은 값. 뜨거움 상한을 아직 정하지 않았으면 없는 것으로 본다. */
static int32_t own_cap(const conn_t *c, const conn_in_t *in)
{
    return capped(c, min32(OFFER_MAX_DA, in->cable_da));
}

/* 2.9: 앞선 쪽의 번호. 없으면 -1. *pair_min에 함께 최소를 쓴다. */
static int find_leader(const conn_in_t in[], int32_t sun, int32_t *pair_min)
{
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        if (s_conn[i].prio) {
            *pair_min = min32(PAIR_PRIO_DA, own_cap(&s_conn[i], &in[i]) + SPARE_MIN_DA);
            return i;
        }
    }
    if (s_conn[0].solar != s_conn[1].solar && sun >= SUN_MIN_DA) {
        *pair_min = CONNECTORS * SPARE_MIN_DA;
        return s_conn[0].solar ? 0 : 1;
    }
    *pair_min = SPARE_MIN_DA;
    return -1;
}

/* 2.9의 밀려 쉼: 두 대에 모자란 여유는 앞선 쪽이 충전할 수 있으면 다 받는다. judge_attaching 뒤에 부른다. */
static void judge_pushed(const state_t next[], const int can[], int leader, int32_t pair_min, int32_t spare)
{
    const conn_t *l;
    conn_t *o;

    if (leader < 0 || spare < SPARE_MIN_DA || spare >= pair_min) {
        return;
    }
    l = &s_conn[leader];
    o = &s_conn[1 - leader];
    if (next[0] != ST_HOPE || next[1] != ST_HOPE || l->fault != FAULT_NONE || o->fault != FAULT_NONE ||
        l->sun_rest || o->sun_rest) {
        return;
    }
    o->pushed = l->state == ST_CHARGE || l->state == ST_JOIN ||
                (can[leader] && (o->state != ST_CHARGE || wait_left(l) == 0));
}

/* 2.5의 "다른 쪽이 먼저"이면 1. 다른 쪽이 충전을 이어 가거나, 함께 붙을 수 있는데 이쪽이 기다리는 쪽이다. */
static int other_first(int me, const state_t next[], const int can[])
{
    const int waiter = (wait_left(&s_conn[0]) > 0) ? 0 : 1;

    if (s_conn[1 - me].pushed) {
        return 0;
    }
    return continues(&s_conn[1 - me], next[1 - me]) ||
           (can[0] && can[1] && me == waiter && wait_left(&s_conn[me]) > 0);
}

/* 태양광 상한. sharing은 몫을 받는 커넥터. 태양광 적용인 것이 없으면 상한도 없다. */
static int32_t sun_cap(const int sharing[], int32_t sun)
{
    int count = 0;
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        if (sharing[i] && s_conn[i].boosting) {
            return SUN_MIN_DA;
        }
        count += (sharing[i] && s_conn[i].solar);
    }
    return (count > 0) ? sun / count : OFFER_MAX_DA;
}

/* 몫을 받는 두 커넥터 가운데 한쪽만 우선이면 1. 우선은 한쪽에만 걸린다. */
static int is_split(const int sharing[])
{
    return sharing[0] && sharing[1] && (s_conn[0].prio || s_conn[1].prio);
}

/* 3.3.1의 합계 몫. continuing은 충전을 이어 가는 커넥터가 있는지. */
static int32_t next_total(int32_t spare, int32_t pair_min, int continuing)
{
    const int32_t before = s_split ? s_total_da : CONNECTORS * s_share_da;
    const int32_t total = (continuing && spare > before) ? before + SHARE_STEP_DA : spare;

    return (total < pair_min) ? pair_min : total;
}

/* 3.3.1의 나누기: 우선 쪽이 두 배 이상 받고, 우선 쪽이 못 받는 만큼은 다른 쪽이 받는다. */
static void split_total(const conn_in_t in[], int32_t total, int32_t sun, int32_t offer[])
{
    const int p = s_conn[0].prio ? 0 : 1;
    const int o = 1 - p;
    const int32_t prio_cap = own_cap(&s_conn[p], &in[p]);
    int32_t other_cap = own_cap(&s_conn[o], &in[o]);

    if (s_conn[o].solar) {
        other_cap = min32(other_cap, s_conn[o].boosting ? SUN_MIN_DA : sun);
    }
    offer[o] = min32(total / 3, other_cap);
    offer[p] = min32(total - offer[o], prio_cap);
    if (offer[p] == prio_cap) {
        offer[o] = min32(total - prio_cap, other_cap);
    }
}

/* 커넥터 me도 몫을 받을 때, 충전을 이어 가는 다른 커넥터가 이번 호출에 받을 허용 전류. */
static int32_t shared_offer(int me, const conn_in_t in[], int32_t spare, int32_t sun, int32_t pair_min)
{
    static const int both[CONNECTORS] = { 1, 1 };
    int32_t offer[CONNECTORS];
    int32_t each;

    if (is_split(both)) {
        split_total(in, next_total(spare, pair_min, 1), sun, offer);
        return offer[1 - me];
    }
    each = min32(next_share(spare, CONNECTORS, 1),
                 min32(OFFER_MAX_DA, min32(in[0].cable_da, in[1].cable_da)));
    return capped(&s_conn[1 - me], min32(each, sun_cap(both, sun)));
}

/* 3.1.1: 희망인 커넥터 me의 새 상태. spare는 시험 몫을 뺀 차 여유, other_ahead는 other_first가 정한 값이다. */
static state_t settle(int me, const conn_in_t in[], int32_t spare, int32_t sun, int32_t pair_min,
                      int resume, int other_ahead)
{
    const conn_t *c = &s_conn[me];
    const int32_t left = wait_left(c);
    const state_t hold = (c->state == ST_PAUSE) ? ST_PAUSE : ST_TURN;

    if (c->fault != FAULT_NONE) {
        return ST_PAUSE;                                /* D0 */
    }
    if (spare < SPARE_MIN_DA) {
        return ST_PAUSE;                                /* D1 */
    }
    if (c->sun_rest) {
        return ST_PAUSE;                                /* D1a */
    }
    if (c->pushed) {
        return ST_PAUSE;                                /* D1b */
    }
    if (c->state == ST_CHARGE) {
        return ST_CHARGE;                               /* D2 */
    }
    if (c->back_hold && c->state != ST_JOIN) {
        return ST_PAUSE;                                /* D2a */
    }
    if (c->state == ST_PAUSE && !resume) {
        return ST_PAUSE;                                /* D3 */
    }
    if (!other_ahead) {
        return ST_CHARGE;                               /* D4 */
    }
    if (spare < pair_min) {
        return hold;            /* 기다린 뒤 여유를 다 넘겨받을 앞선 쪽이다. 함께 충전하지 않으므로 다른 차를 낮추지 않는다 */
    }
    if (c->state == ST_JOIN) {                          /* D5, D6 */
        return (c->join_ticks >= JOIN_TICKS) ? ST_CHARGE : ST_JOIN;
    }
    if (left > JOIN_TICKS) {
        return hold;                                    /* D6a */
    }
    /* 마지막 1초는 합류에 쓴다. 그래야 정한 시간에 맞춰 릴레이가 붙는다 */
    if (shared_offer(me, in, spare, sun, pair_min) < s_conn[1 - me].offer_da) {
        return ST_JOIN;                                 /* D7 */
    }
    return (left > 0) ? hold : ST_CHARGE;               /* D7a, D8 */
}

/* 쉼을 새로 시작한 호출에서 부른다. 집의 다른 제품이 많이 써서 충전을 멈춘 것만 센다. */
static void note_pause(conn_t *c, int counted)
{
    c->pause_long = 0;
    if (counted) {
        c->pause_long = (c->pause_age2 <= PAUSE_WINDOW_TICKS);  /* 앞의 두 번이 모두 1시간 안 */
        c->pause_age2 = c->pause_age;
        c->pause_age = 0;
    }
}

/* 이번 호출에 충전이 되는데 뜨거움 상한을 아직 정하지 않았으면, 상한이 없을 때 받을 offer로 정하고 1. */
static int set_hot_cap(conn_t *c, state_t next, int32_t offer)
{
    if (next != ST_CHARGE || !c->hot || c->hot_cap_da != 0) {
        return 0;
    }
    c->hot_cap_da = hot_cap_of(offer);
    return 1;
}

/* 3.3.1: 한쪽을 낮추면 다른 쪽은 1초 뒤에 올린다. 두 커넥터가 모두 충전을 이어 가는 호출에만 부른다. */
static void delay_raise(int32_t offer[])
{
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        if (offer[i] < s_conn[i].offer_da) {
            s_conn[1 - i].raise_hold = RAISE_TICKS;
        }
    }
    for (i = 0; i < CONNECTORS; i++) {
        if (s_conn[i].raise_hold > 0) {
            s_conn[i].raise_hold--;
            offer[i] = min32(offer[i], s_conn[i].offer_da);
        }
    }
}

/* 새 상태에서 커넥터마다 줄 허용 전류(3.3, 3.3.1). spare는 시험 몫을 뺀 차 여유다. 집 몫, 합계 몫, 처음 정하는 뜨거움 상한을 갱신한다. */
static void find_offers(const conn_in_t in[], const state_t next[], int32_t spare, int32_t sun,
                        int32_t pair_min, int32_t offer[])
{
    int sharing[CONNECTORS];
    int sharers = 0;
    int continuing = 0;         /* 충전을 이어 가는 커넥터 수 */
    int32_t each = OFFER_MAX_DA;
    int split, i;

    for (i = 0; i < CONNECTORS; i++) {
        offer[i] = 0;
        sharing[i] = (next[i] == ST_CHARGE || next[i] == ST_JOIN);
        if (sharing[i]) {
            sharers++;
            each = min32(each, in[i].cable_da);
        }
        continuing += (next[i] == ST_CHARGE && s_conn[i].state == ST_CHARGE);
    }
    split = is_split(sharing);
    if (!split || continuing < CONNECTORS) {
        s_conn[0].raise_hold = s_conn[1].raise_hold = 0;
    }

    if (split) {
        int capped_now = 0;

        s_total_da = next_total(spare, pair_min, continuing > 0);
        split_total(in, s_total_da, sun, offer);
        for (i = 0; i < CONNECTORS; i++) {
            capped_now |= set_hot_cap(&s_conn[i], next[i], offer[i]);
        }
        if (capped_now) {
            split_total(in, s_total_da, sun, offer);
        }
        if (continuing == CONNECTORS) {
            delay_raise(offer);
        }
    } else if (sharers > 0) {
        if (s_split) {                                  /* 남은 커넥터가 받던 값에서 이어 간다 */
            s_share_da = s_conn[sharing[0] ? 0 : 1].offer_da;
        }
        s_share_da = next_share(spare, sharers, continuing > 0);
        each = min32(min32(each, s_share_da), sun_cap(sharing, sun));
        for (i = 0; i < CONNECTORS; i++) {
            set_hot_cap(&s_conn[i], next[i], each);
            offer[i] = capped(&s_conn[i], each);
        }
    }
    s_split = split;
}

/* 새 상태로 옮기고 허용 전류를 기억한다. 2.1의 6~9도 한다.
 * offer는 충전일 때 줄 값이고, home_short는 집의 다른 제품이 많이 써서 여유가 6A보다 작은지다.
 * 요청이 끝났으면 우선과 정비 시작도 푼다. */
static void enter(conn_t *c, const conn_in_t *in, state_t next, int accepted, int32_t offer, int home_short)
{
    const state_t prev = c->state;

    if (next != ST_CHARGE) {
        offer = 0;
    } else if (prev != ST_CHARGE) {
        c->lowered_age = LOWERED_TICKS + 1;             /* 새 충전은 낮춘 적이 없다 */
    } else if (offer < c->offer_da) {
        c->lowered_age = 0;
    }
    if (next == ST_PAUSE && prev != ST_PAUSE) {
        note_pause(c, prev == ST_CHARGE && home_short && c->fault == FAULT_NONE);
        c->gap_left = 0;                                /* 함께 쉬고 나면 신고 3-1을 따른다 */
    }
    if (next == ST_CHARGE || next == ST_NONE) {
        c->gap_left = 0;
        c->yield_left = 0;
    }
    if (next == ST_CHARGE) {
        c->was_full = 0;
        c->charged = 1;
    }
    if (next == ST_NONE || accepted) {
        c->boost_ticks = 0;
    } else if (next == ST_CHARGE && c->boosting) {
        c->boost_ticks++;
    }
    if (next == ST_JOIN && prev != ST_JOIN) {
        c->join_ticks = 0;
    }
    if (accepted) {
        c->need_start = 0;
        if (!c->cardless) {
            c->confirmed = 1;
            use_retap(c);
            c->need_card = 0;
        }
    }
    if (c->ending || c->fault != FAULT_NONE) {
        c->locked = 0;
    }
    if (next == ST_CHARGE && !c->cardless) {
        c->locked = 1;                                  /* 무카드 충전은 풀 카드가 없어 잠그지 않는다 */
    }
    if (next == ST_NONE) {
        c->prio = 0;
        c->service = 0;
        c->cardless = 0;
        c->extend_min = 0;
    }
    c->state = next;
    c->offer_da = offer;
    c->prev_start = in->start;
    c->prev_stop = in->stop;
}

/* sched는 실제 예약이다. 상태가 없음이면 우선도 정비 시작도 없으므로 그대로 쓴다. */
static int32_t lamp(const conn_t *c, int32_t car, sched_t sched)
{
    if (c->state == ST_CHARGE) {
        return LAMP_CHARGING;
    }
    if (car == CAR_FULL) {
        return LAMP_DONE;                               /* 잠겨 있어도 같다 */
    }
    if (c->state != ST_NONE || c->locked) {
        return LAMP_WAITING;
    }
    if (!is_plugged(car)) {
        return LAMP_OFF;
    }
    return (sched == SCHED_AHEAD && c->confirmed) ? LAMP_WAITING : LAMP_PLUGGED;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    /* 버튼 값이 이상하면 시작하지 않는 쪽으로 본다 */
    const conn_in_t ci[CONNECTORS] = {
        { in->car_a, in->start_btn_a == 1, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
          in->clock_min, in->sched_on_a, in->sched_start_a_min, in->sched_end_a_min,
          in->leak_a != 0, in->temp_a_dc, in->solar_on_a != 0, in->prio_btn_a == 1,
          in->test_btn_a == 1 },
        { in->car_b, in->start_btn_b == 1, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
          in->clock_min, in->sched_on_b, in->sched_start_b_min, in->sched_end_b_min,
          in->leak_b != 0, in->temp_b_dc, in->solar_on_b != 0, in->prio_btn_b == 1,
          in->test_btn_b == 1 }
    };
    const saved_t saved[CONNECTORS] = {
        { in->saved_lamp_a, in->saved_user_a, in->saved_prio_a, in->saved_fault_a, in->saved_need_reset_a },
        { in->saved_lamp_b, in->saved_user_b, in->saved_prio_b, in->saved_fault_b, in->saved_need_reset_b }
    };
    const int service_on = (in->service_key == 1);
    const int reset = (in->reset_btn == 1);
    const int32_t spare = update_spare(in);
    const int32_t sun = update_sun(in->solar_spare_da, spare);
    sched_t sched[CONNECTORS];
    int trip[CONNECTORS];
    int resume[CONNECTORS];
    int accepted[CONNECTORS];
    int can[CONNECTORS];
    int ahead[CONNECTORS];
    state_t next[CONNECTORS];
    int32_t offer[CONNECTORS];
    int tested[CONNECTORS];     /* 직전이나 이번 호출에 시험 중 */
    int32_t pair_min;
    int32_t car_spare;          /* 차 여유: 여유에서 시험 몫을 뺀 것 */
    int leader, i;

    count_down(&s_back_left);
    if (!s_started) {
        s_started = 1;
        if (in->saved_ok == 1) {
            s_back_left = BACK_TICKS;
            restore(saved, ci, in->outage_min);
        }
    }
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        age(&c->pause_age, PAUSE_WINDOW_TICKS);
        age(&c->pause_age2, PAUSE_WINDOW_TICKS);
        age(&c->lowered_age, LOWERED_TICKS);
        age(&c->join_ticks, JOIN_TICKS);
        count_down(&c->gap_left);
        count_down(&c->yield_left);
        count_down(&c->back_gap);
        if (!is_plugged(ci[i].car)) {
            forget_pauses(c);                           /* 새로 꽂은 차는 처음부터 센다 */
            c->was_full = 0;
        } else if (ci[i].car == CAR_FULL) {
            c->was_full = 1;
        }
        update_fault(c, &ci[i], service_on && reset && !s_prev_reset);
    }
    s_prev_reset = reset;
    update_minutes(in->clock_min);
    find_trips(ci, spare, trip);
    for (i = 0; i < CONNECTORS; i++) {
        leave_service(&s_conn[i], service_on);
        undo_ending(&s_conn[i], &ci[i]);
        sched[i] = sched_of(&s_conn[i], &ci[i]);
        s_conn[i].solar = uses_sun(&s_conn[i], &ci[i], sched[i]);       /* 24시간 만료에 쓴다 */
    }
    update_cards(in->card_id, ci, sched);
    for (i = 0; i < CONNECTORS; i++) {
        start_service(&s_conn[i], &ci[i], service_on);
    }
    update_prio(ci, sched, trip);

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        c->solar = uses_sun(c, &ci[i], sched[i]);
        c->pushed = 0;
        update_skip(c, &ci[i], sched[i]);
    }
    car_spare = spare - update_tests(ci, sched, trip, service_on, spare, tested);
    for (i = 0; i < CONNECTORS; i++) {
        accepted[i] = 0;
        next[i] = tested[i] ? ST_NONE                   /* R0 */
                            : decide(&s_conn[i], &ci[i], sched[i], trip[i], &accepted[i]);
    }
    leader = find_leader(ci, sun, &pair_min);
    judge_continuing(next, spare, sun);
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        resume[i] = resume_ready(c, spare) && sun_ready(i, next, spare);
        count_enough(c, &c->pair_count, spare, pair_min);
        if (leader == 1 - i && continues(&s_conn[leader], next[leader]) && c->pair_count < RESUME_COUNT) {
            resume[i] = 0;      /* 재개 조건 4 */
        }
        count_enough(c, &c->test_count, spare, SPARE_MIN_DA + TEST_DA);
        if (s_conn[1 - i].testing && c->test_count < RESUME_COUNT) {
            resume[i] = 0;      /* 재개 조건 5 */
        }
        c->back_hold = !back_ready(i, next, spare, pair_min);
        can[i] = can_attach(c, next[i], car_spare, sun, resume[i]);
    }
    order_back(ci, can);
    take_turns(next, accepted, can);
    judge_boosting(next, can, spare, sun);
    judge_attaching(next, can, spare, sun);
    judge_pushed(next, can, leader, pair_min, spare);
    for (i = 0; i < CONNECTORS; i++) {
        ahead[i] = other_first(i, next, can);           /* settle이 next를 바꾸기 전에 둘 다 정한다 */
    }
    for (i = 0; i < CONNECTORS; i++) {
        if (next[i] == ST_HOPE) {
            next[i] = settle(i, ci, car_spare, sun, pair_min, resume[i], ahead[i]);
        } else if (next[i] == ST_WAIT && (s_conn[i].fault != FAULT_NONE || s_conn[i].back)) {
            next[i] = ST_PAUSE;     /* 고장이 풀리거나 이어서 하기 전에 60초가 지나 요청이 취소되지 않게 한다 */
        }
    }

    find_offers(ci, next, car_spare, sun, pair_min, offer);
    for (i = 0; i < CONNECTORS; i++) {
        enter(&s_conn[i], &ci[i], next[i], accepted[i], offer[i], s_load_known && spare < SPARE_MIN_DA);
        note_waiting(&s_conn[i], &ci[i], sched[i]);
    }
    update_back();

    out->relay_a = (s_conn[0].state == ST_CHARGE || s_conn[0].testing);
    out->offer_a_da = s_conn[0].testing ? TEST_DA : s_conn[0].offer_da;
    out->lamp_a = lamp(&s_conn[0], ci[0].car, sched[0]);
    out->relay_b = (s_conn[1].state == ST_CHARGE || s_conn[1].testing);
    out->offer_b_da = s_conn[1].testing ? TEST_DA : s_conn[1].offer_da;
    out->lamp_b = lamp(&s_conn[1], ci[1].car, sched[1]);
    out->card_msg = s_msg;
    out->lock_a = s_conn[0].locked;
    out->user_a = s_conn[0].user;
    out->lock_b = s_conn[1].locked;
    out->user_b = s_conn[1].user;
    out->fault_a = s_conn[0].fault;
    out->need_reset_a = s_conn[0].need_reset;
    out->fault_b = s_conn[1].fault;
    out->need_reset_b = s_conn[1].need_reset;
    out->prio_a = s_conn[0].prio;
    out->prio_b = s_conn[1].prio;
    out->service_on = service_on;
    out->test_on_a = s_conn[0].testing;
    out->test_on_b = s_conn[1].testing;
}
