/* 커넥터 A, B 충전 제어. 요구사항: spec/docs/specs/CHG-A.md, CHG-B.md, CHG-AB.md
   괄호 안은 요구사항 번호. 커넥터마다의 것은 A의 번호로 적었고 B는 거기에 100을 더한 번호이다 */
#include "controller.h"

#include <stdbool.h>

/* controller.h의 car_a, car_b */
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };

/* controller.h의 lamp_a, lamp_b */
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define OVER_MARGIN_DA 10   /* 내준 전류보다 이만큼(1.0A) 넘게 크면 과전류 */
#define OVER_LIMIT     50   /* 과전류를 참는 주기 수 (5초) */
#define WAIT_LIMIT     600  /* 시작을 기억하는 주기 수 (60초) */
#define MIN_OFFER_DA   60   /* 차가 충전할 수 있는 최소 전류 (6.0A) */
#define HOME_LOAD_MAX  1000  /* 집 전류 측정값의 정상 범위는 0~이 값 */
#define LIMIT_MIN_DA   100   /* 집 한도가 이보다(10.0A) 작게 들어오면 */
#define LIMIT_SUBST_DA 200   /* 이 값(20.0A)으로 본다 */
#define BAD_LIMIT      600   /* 마지막 정상값을 믿는 주기 수 (60초) */
#define RESUME_CYCLES  100   /* 다시 붙이기 전에 여유가 이어져야 하는 주기 수 (10초) */
#define LONG_REST      3000  /* 1시간 안에 세 번째 쉼부터 채워야 하는 주기 수 (5분) */
#define HOUR           36000 /* 1시간 */
#define JOIN_CYCLES    10   /* 상대를 낮추고 붙기까지 기다리는 주기 수 (1초) */
#define RESUME_GAP     100  /* 함께 쉬던 둘이 이어 갈 때 먼저 붙은 쪽과의 간격 (10초) */
#define GAP_ROOM_DA    120  /* 남는 전류가 이보다(12.0A) 적으면 함께 쉬던 둘을 간격 없이 잇는다 */
#define START_GAP      300  /* 두 시작이 함께 생겼을 때 A와 B의 간격 (30초) */
#define REFILL_WAIT    6000 /* 다 찼던 차가 충전 중인 상대에 끼어들기까지 (10분) */
#define CARD_MAX       50   /* 등록된 카드는 1~이 값 */
#define CARD_LIMIT     6000 /* 시작하지 않은 카드를 기억하는 주기 수 (10분) */
#define MSG_CYCLES     30   /* 카드 안내를 보여 주는 주기 수 (3초) */
#define RAMP_DA        1    /* 여유가 늘 때 한 주기에 올리는 전류 (1초에 1.0A) */

#define FAULT_TEMP_DC  900  /* 이보다(90.0도) 뜨거우면 과열 고장 */
#define HOT_ON_DC      800  /* 이보다(80.0도) 뜨거우면 전류를 낮춘다 */
#define HOT_OFF_DC     750  /* 이보다(75.0도) 식으면 전류를 되돌린다 */
#define SAFE_CYCLES    600  /* 원인이 없어진 주기부터 고장을 풀기까지의 주기 수 (1분) */
#define FAULT_LIMIT    3    /* 같은 차에서 고장이 이만큼 나면 사람의 리셋을 기다린다 */
#define NO_HEAT_LIM_DA 320  /* 뜨거워서 낮춘 상한이 없음 (케이블의 최댓값과 같다) */

#define SUN_TWO_DA     120   /* 태양광 모드인 두 대에 6.0A씩 줄 수 있는 전류 (12.0A) */
#define SUN_CYCLES     600   /* 새로 붙이기 전에 태양광이 이어져야 하는 주기 수 (60초) */
#define SUN_LOW_LIMIT  6000  /* 태양광이 모자란 채 6.0A로 버티는 주기 수의 합 (10분) */
#define DAY_MIN        1440  /* 한 번도 충전하지 못한 채 태양광만 기다리는 시간. clock_min의 분 (24시간) */
#define PRIO_TWO_DA    180   /* 우선 쪽에 두 배를 주고도 다른 쪽에 6.0A를 줄 수 있는 전류 (18.0A) */
#define BACK_WAIT      3000  /* 전원이 들어온 뒤 끊긴 충전을 잇기까지 기다리는 주기 수 (5분) */
#define BACK_GAP       600   /* 끊긴 충전 둘을 이을 때의 간격 (1분) */
#define OUTAGE_DAYS    11520 /* outage_min의 최댓값보다 큰 하루의 배수. clock_min의 분 (8일) */
#define TEST_DA        60    /* 정비 모드의 시험 전류 (6.0A) */
#define TEST_CYCLES    1200  /* 시험 전류를 내보내는 주기 수 (2분) */
#define TEST_TWO_DA    120   /* 시험과 옆 커넥터에 6.0A씩 줄 수 있는 전류 (12.0A) */
#define NO_SUN_CAP_DA  320   /* 태양광 때문에 낮춘 상한이 없음 (케이블의 최댓값과 같다) */

/* controller.h의 fault_a, fault_b */
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_OVERHEAT = 2 };

/* controller.h의 card_msg */
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };

typedef enum {
    S_IDLE,
    S_WAITING,  /* 시작을 받고 차가 준비되기를 기다림 (60초, 예약이 살아 있으면 제한 없음) */
    S_QUEUED,   /* 상대가 충전하는 동안 차례를 기다림. 상대의 전류는 아직 낮추지 않는다 */
    S_JOINING,  /* 충전 중인 상대의 전류를 낮추고 붙기를 기다림 (1초) */
    S_CHARGING,
    S_DONE,
    S_PAUSED    /* 집에 전류 여유가 생기거나 고장이 풀리기를 기다리며 쉼 (제한 없음) */
} session_t;

/* 커넥터 하나의 이번 주기 입력 */
typedef struct {
    int32_t car;
    bool    start_btn;
    bool    stop_btn;
    int32_t cable_da;
    int32_t meas_da;
    bool    sched_on;
    bool    sched_empty;  /* 시작 시각과 끝 시각이 같아 예약 시간이 없는지 */
    bool    sched_window; /* 지금 시각이 예약 시간 안인지. sched_on은 보지 않는다 */
    bool    leak;
    int32_t temp_dc;
    bool    solar_on;
    bool    prio_btn;
    int32_t end_min;      /* 지금부터 예약 끝 시각까지의 분, 1~1440 */
    bool    cut_window;   /* 정전이 시작된 시각이 예약 시간 안인지. sched_on은 보지 않는다 */
    int32_t cut_left_min; /* 정전이 시작된 때부터 예약 끝 시각까지의 분, 1~1440 */
    int32_t outage_min;   /* 정전된 시간. 기록이 없으면 0 */
    int32_t saved_lamp;
    int32_t saved_user;
    bool    saved_prio;
    int32_t saved_fault;
    bool    saved_need_reset;
    bool    test_btn;
} conn_in_t;

/* 정전 직전의 기록에서 되살릴 것. 기록이 있고 전원이 들어온 첫 주기에만 참이 된다 */
typedef struct {
    bool cut_open;  /* 정전이 켜 둔 예약의 시간 안에서 시작됨 */
    bool same_open; /* cut_open이고 전원이 들어온 때에도 그 예약 시간이 끝나지 않음 */
    bool card;      /* 카드 인증 */
    bool skip;      /* card이지만 이번 예약 시간에는 저절로 시작하지 않음 */
    bool session;   /* 충전 요청. 쉬는 상태로 되살린다 */
    bool lock;      /* 잠금 */
    bool reset;     /* 고장 표시와 리셋 대기. 카드 기록이 없어도 되살린다 */
} back_t;

/* 커넥터 하나의 저장값 */
typedef struct {
    session_t session;
    bool      start_seen; /* 직전 주기에 시작 요청이 있었는지 */
    int32_t   over_cnt;   /* 과전류가 이어진 주기 수 */
    int32_t   wait_cnt;   /* 마지막 시작 신호부터 지난 주기 수 */
    int32_t   join_cnt;   /* 상대를 낮추고 기다린 주기 수 */
    int32_t   hold_cnt;   /* 충전 중인 상대 옆에 붙기까지 남은 주기 수. 0이면 제한 없음 */
    int32_t   resume_cnt; /* 쉬는 동안 여유가 이어진 주기 수 */
    int32_t   offered_da; /* 직전 주기에 차에 내준 전류 */
    int32_t   follow_da;  /* 차가 마지막으로 지킨 전류. 줄이라고 한 뒤 5초를 봐줄 때의 기준 */
    int32_t   rest_age1;  /* 집 사정으로 쉬기 시작한 가장 최근 일부터 지난 주기 수 */
    int32_t   rest_age2;  /* 두 번째로 최근 일부터 지난 주기 수 */
    bool      long_rest;  /* 지금의 쉼이 5분을 채워야 하는지 */
    bool      was_full;   /* 다 찬 뒤 뽑지도 다시 충전하지도 않은 차인지 */
    bool      sched_spent; /* 이번(시간 밖이면 다가오는) 예약 시간에는 저절로 시작하지 않는지 */
    bool      sched_prev; /* 직전 주기가 켜 둔 예약의 시간 안이었는지 */
    bool      sched_ready; /* 카드가 인증된 차로 예약 시각을 기다리는 중인지 */
    int32_t   user;       /* 인증된 카드. 0이면 없음 */
    int32_t   auth_cnt;   /* 인증된 카드가 충전도 예약도 걸리지 않은 채 지난 주기 수 */
    bool      booked;     /* 예약용 인증. 차를 뽑을 때까지 10분과 관계없이 남는다 */
    bool      locked;
    bool      self_stop;  /* 주인이 멈춘 뒤 아직 다시 충전하지 않았는지 */
    int32_t   tap_age;    /* 주인이 (멈춘 뒤) 카드를 다시 댄 때부터 지난 주기 수 */
    int32_t   fault;      /* 고장 표시. FAULT_NONE이 아니면 고장 */
    bool      need_reset; /* 고장이 되풀이되어 사람의 리셋을 기다리는지 */
    int32_t   fault_cnt;  /* 꽂혀 있는 차에서 고장이 새로 생긴 횟수 */
    int32_t   safe_cnt;   /* 고장 원인이 없는 채 이어진 주기 수. 없어진 첫 주기가 1 */
    bool      fault_rest; /* 고장으로 잠금이 풀린 뒤 아직 다시 충전하지 않았는지 */
    bool      sched_miss; /* 리셋을 기다리다 시작 시각을 놓친 예약 시간인지 */
    bool      hot;        /* 뜨거워서 전류를 낮춰야 하는지 */
    int32_t   heat_lim_da; /* 뜨거워서 낮춘 전류의 상한. NO_HEAT_LIM_DA이면 없음 */
    int32_t   sun_low_cnt; /* 태양광이 모자란 채 충전한 주기 수의 합. 충전을 걸어서 끝낼 때까지 */
    bool      ran;        /* 지금 인증된 카드로 한 번이라도 충전했는지 */
    int32_t   day_min;    /* 인증된 카드를 댄 때부터 clock_min으로 지난 분. 충전을 건 동안에도 센다 */
    int32_t   yield_cnt;  /* 우선이 걸렸거나 태양광 모드인 상대에게 양보한 까닭이 없어진 뒤 더 쉬어야 하는
                             주기 수 (신고 7-2, CHG-303) */
    bool      prio;       /* 우선 충전이 걸려 있는지. 두 커넥터가 함께 참이 되지 않는다 */
    bool      prio_seen;  /* 직전 주기에 우선 충전 버튼이 눌려 있었는지 */
    bool      prio_lead;  /* 우선으로 나누는 중이고 이쪽이 두 배를 받는지 */
    bool      cut_rest;   /* 정전으로 끊긴 충전을 아직 잇지 못했는지 */
    int32_t   ext_left;   /* 정전된 시간만큼 예약 끝 시각을 넘겨 이어 줄 수 있는 남은 분.
                             0보다 크면 예약 시간 밖에서도 충전하고 태양광을 보지 않는다 */
    bool      cut_wait;   /* 정전으로 끊긴 충전이 있던 차이고 아직 5분이 지나지 않았는지. 그 충전을 사람이
                             멈춰도 남아, 다시 시작하면 5분까지 기다리게 한다 (신고 9-1) */
    bool      test_seen;  /* 직전 주기에 시험 버튼이 눌려 있었는지 */
    bool      test_on;    /* 시험 전류를 내보내는 중인지. session과는 따로 움직인다 */
    int32_t   test_wait;  /* 시험 전에 옆 차의 전류를 낮추고 기다린 주기 수 */
    int32_t   test_left;  /* 이번 주기를 넣어 시험 전류를 내보낼 남은 주기 수 */
} conn_t;

/* 하나뿐인 카드 리더의 저장값 */
typedef struct {
    int32_t seen;     /* 직전 주기에 대고 있던 카드 */
    int32_t pend;     /* 받아들였지만 어느 커넥터 것인지 정해지지 않은 카드. 0이면 없음 */
    int32_t pend_cnt; /* 그 카드를 댄 때부터 지난 주기 수 */
    int32_t pend_min; /* 그 카드를 댄 때부터 clock_min으로 지난 분 */
    int32_t msg;      /* 직전에 보여 준 안내 */
    int32_t msg_cnt;  /* 카드를 새로 댄 때부터 지난 주기 수 */
} reader_t;

/* 이번 주기의 집 전류 사정 */
typedef struct {
    bool    load_ok; /* 이번 측정값이 정상인지 */
    bool    known;   /* 60초 안에 정상값이 있었는지 */
    int32_t room_da; /* 집에 남는 전류. 음수일 수 있다 */
    bool    enough;  /* 남는 전류가 6.0A 이상인지. 두 대가 함께 써도 합쳐서 6.0A이다 */
} home_t;

/* 이번 주기의 태양광 사정 */
typedef struct {
    int32_t spare_da; /* 태양광에서 남는 전류 */
    bool    one;      /* 한 대에 6.0A를 줄 만큼 남았는지 */
    bool    two;      /* 두 대에 6.0A씩 줄 만큼 남았는지 */
    bool    one_long; /* one이 60초 이어졌는지 */
    bool    two_long; /* two가 60초 이어졌는지 */
} sun_t;

/* 커넥터 하나에 대한 이번 주기의 판단. 직전의 저장값과 이번 입력만으로 정한다 */
typedef struct {
    back_t  back;        /* 정전 직전의 기록에서 되살릴 것 */
    bool    faulted;     /* 고장. 전기도 잠금도 허락하지 않는다 */
    bool    miss_new;    /* 리셋을 기다리는 동안 예약 시작 시각이 막 지나감 */
    bool    plugged;     /* 차가 꽂혀 있고 다 차지 않았는지 */
    bool    release;     /* 주인이 카드를 다시 대서 멈추고 풀거나, 고장으로 끊긴 충전을 취소하는 주기 */
    bool    stop;        /* 듣는 정지. 충전 중에는 주인 카드를 대고 있을 때만 듣는다 */
    bool    own_stop;    /* 주인이 스스로 멈추거나 풂 */
    bool    ask;         /* 시작 요청. 듣는 정지가 눌린 동안은 없는 것으로 본다 */
    bool    press;       /* 시작을 새로 누름. 누른 채 정지를 뗀 순간도 같다 */
    bool    cut_hold;    /* 정전으로 끊긴 충전을 잇기를 기다리던 중. 5분까지는 사람이 멈춘 뒤도 넣는다 */
    bool    cut_again;   /* 그 충전을 사람이 멈췄다가 시작 버튼으로 다시 시작함 */
    bool    test_try;    /* 시험을 시작하거나 이어 갈 수 있음. 옆 커넥터의 시험은 아직 따지지 않았다 */
    bool    test_busy;   /* 시험 중. 옆 차를 낮추고 1초를 기다리는 동안도 넣는다 */
    bool    test_shut;   /* 시험 때문에 이 커넥터에서 충전할 수 없음 */
    bool    auth_held;   /* 직전에 충전이나 예약이 걸려 있어 10분을 세지 않음 */
    int32_t auth_age;    /* 인증된 카드의 이번 주기 나이 */
    bool    auth_live;   /* 직전의 인증이 아직 유효함 */
    bool    auth_keep;   /* 유효하고 다른 카드로 바뀌지도 않음 */
    bool    need_card;   /* 카드를 기다리는 차가 있음 */
    bool    recard_ok;   /* 시작 버튼을 들어도 됨 (주인이 멈춘 뒤이면 카드를 다시 댔음) */
    bool    sched_open;  /* 켜 둔 예약의 시간 안 */
    bool    sched_block; /* 켜 둔 예약의 시간 밖이고 우선이 아님. 시작을 눌러도 충전하지 않는다 */
    bool    sched_live;  /* 예약으로 저절로 시작할 수 있음. 카드는 보지 않는다 */
    bool    sched_due;   /* 예약 시작 시각이 막 됨 */
    bool    prio_new;    /* 우선 충전 버튼을 새로 눌렀고 들을 수 있음 */
    bool    prio_now;    /* 우선이 걸려 있음. 충전 요청이 이번 주기에 끝나는지는 아직 보지 않았다 */
    int32_t own_cap_da;  /* 집과 태양광을 빼고 케이블과 온도만 따졌을 때 받을 수 있는 전류 */
    bool    prio_room;   /* 이 차가 우선이어도 상대에게 6.0A 이상을 줄 수 있음 */
    bool    solar;       /* 태양광 모드가 듣고 있음. 켜 둔 예약의 시간 안이나 우선이면 듣지 않는다 */
    int32_t day_age;     /* 인증된 카드를 댄 때부터 이번 주기까지 clock_min으로 지난 분 */
    bool    sun_expire;  /* 태양광만 기다리다 24시간이 지남 */
    bool    off;         /* 충전 금지: 멈췄거나 예약 시간 밖이거나 miss_new거나 sun_expire */
    bool    start_sig;   /* 시작 신호. 카드가 인증된 채 버튼이나 예약, 또는 기다리던 예약을 끔 */
    bool    overcut;     /* 과전류로 끊어야 함 */
    bool    wants_on;    /* 충전 중이었고, 집 전류와 태양광 말고는 그만둘 까닭이 없음 */
    bool    sun_user;    /* wants_on이고 태양광 모드가 듣고 있음 */
    bool    sun_ready;   /* 새로 붙일 때 태양광을 더 기다리지 않아도 됨 */
    bool    sun_over;    /* 충전 중 태양광이 모자란데 10분을 다 씀 */
    bool    solar_ok;    /* 태양광 때문에 기다리지 않아도 됨 */
    bool    stay;        /* 집 사정만 되면 계속 충전할 것 */
    bool    power_ok;    /* 고장이 아니고 태양광과 집 사정이 충전해도 됨 */
    bool    resume_ok;   /* 쉬던 충전을 이어도 됨 */
    bool    enter;       /* 새로 붙거나 이을 차례. 상대는 아직 따지지 않았다 */
    int32_t hold_left;   /* 이번 주기에 남은 차례 */
    bool    later;       /* 둘이 함께 붙으려 해서 뒤로 미뤄짐 */
    session_t attached;  /* enter일 때 상대까지 따져서 정한 session */
} judge_t;

static conn_t  conn_a;
static conn_t  conn_b;
static reader_t reader;
static bool    reset_seen;    /* 직전 주기에 리셋 버튼이 눌려 있었는지 */
static int32_t clock_seen;    /* 직전 주기의 clock_min */
static int32_t home_last_da;  /* 가장 최근의 정상인 집 전류 측정값 */
static int32_t home_bad_cnt;  /* 정상 측정값이 없는 채 이어진 주기 수 */
static int32_t home_share_da; /* 충전하는 커넥터 하나가 집에서 쓰기로 한 전류 (케이블 한계 적용 전).
                                 우선으로 나누면 우선 쪽의 몫 */
static int32_t low_share_da;  /* 우선으로 나눌 때 우선이 아닌 쪽의 몫. 아니면 0 */
static int32_t solar_cap_da;  /* 태양광 때문에 커넥터 하나가 넘지 못하는 전류. NO_SUN_CAP_DA이면 없음 */
static int32_t sun_cnt;       /* 태양광이 한 대에 줄 만큼 이어진 주기 수 */
static int32_t on_cnt;        /* 전원이 들어온 뒤 지난 주기 수. 첫 주기가 1. BACK_WAIT + 1에서 멈춘다 */
static int32_t sun_two_cnt;   /* 태양광이 두 대에 줄 만큼 이어진 주기 수 */

/* cnt + 1. max에서 멈춘다 */
static int32_t count_up(int32_t cnt, int32_t max)
{
    return (cnt < max) ? cnt + 1 : max;
}

static int32_t min_i32(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

static int32_t max_i32(int32_t a, int32_t b)
{
    return (a > b) ? a : b;
}

static void conn_init(conn_t *c)
{
    c->session = S_IDLE;
    c->start_seen = true; /* 전원이 들어올 때 이미 눌려 있는 버튼은 시작이 아니다 (CHG-019) */
    c->over_cnt = 0;
    c->wait_cnt = 0;
    c->join_cnt = 0;
    c->hold_cnt = 0;
    c->resume_cnt = 0;
    c->offered_da = 0;
    c->follow_da = 0;
    c->rest_age1 = HOUR + 1;
    c->rest_age2 = HOUR + 1;
    c->long_rest = false;
    c->was_full = false;
    c->sched_spent = false;
    c->sched_prev = false;
    c->sched_ready = false;
    c->user = 0;
    c->auth_cnt = 0;
    c->booked = false;
    c->locked = false;
    c->self_stop = false;
    c->tap_age = CARD_LIMIT + 1;
    c->fault = FAULT_NONE;
    c->need_reset = false;
    c->fault_cnt = 0;
    c->safe_cnt = SAFE_CYCLES + 1;
    c->fault_rest = false;
    c->sched_miss = false;
    c->hot = true; /* 75.0도보다 낮으면 첫 주기에 지워진다. 그 이상이면 식을 때까지 낮춘다 */
    c->heat_lim_da = NO_HEAT_LIM_DA;
    c->sun_low_cnt = 0;
    c->ran = false;
    c->day_min = 0;
    c->yield_cnt = 0;
    c->prio = false;
    c->prio_seen = true; /* 전원이 들어올 때 이미 눌려 있는 버튼은 누른 것이 아니다 (CHG-301) */
    c->prio_lead = false;
    c->cut_rest = false;
    c->ext_left = 0;
    c->cut_wait = false;
    c->test_seen = true; /* 전원이 들어올 때 이미 눌려 있는 버튼은 누른 것이 아니다 (CHG-309) */
    c->test_on = false;
    c->test_wait = 0;
    c->test_left = 0;
}

void ctrl_init(void)
{
    conn_init(&conn_a);
    conn_init(&conn_b);
    reset_seen = true; /* 전원이 들어올 때 이미 눌려 있는 버튼은 리셋이 아니다 */
    reader.seen = 0;
    reader.pend = 0;
    reader.pend_cnt = 0;
    reader.pend_min = 0;
    clock_seen = 0; /* 첫 주기에는 세고 있는 카드가 없어 어떤 값이어도 된다 */
    reader.msg = MSG_NONE;
    reader.msg_cnt = MSG_CYCLES;
    home_last_da = 0;
    home_bad_cnt = BAD_LIMIT + 1; /* 아직 정상값을 받은 적이 없다 */
    home_share_da = 0;
    low_share_da = 0;
    solar_cap_da = NO_SUN_CAP_DA;
    sun_cnt = 0;
    sun_two_cnt = 0;
    on_cnt = 0;
}

/* 집 전류 (CHG-038, 039). 이상값으로는 계산하지 않는다 */
static home_t read_home(int32_t load_da, int32_t limit_in_da)
{
    const int32_t limit_da = (limit_in_da < LIMIT_MIN_DA) ? LIMIT_SUBST_DA : limit_in_da;
    home_t h;

    h.load_ok = load_da >= 0 && load_da <= HOME_LOAD_MAX;
    if (h.load_ok) {
        home_last_da = load_da;
        home_bad_cnt = 0;
    } else {
        home_bad_cnt = count_up(home_bad_cnt, BAD_LIMIT + 1);
    }
    h.known = home_bad_cnt <= BAD_LIMIT;
    h.room_da = limit_da - home_last_da;
    h.enough = h.room_da >= MIN_OFFER_DA;
    return h;
}

/* 태양광에서 남는 전류와 그것이 이어진 시간 (CHG-202, 203). 충전 중인지와 관계없이 센다 */
static sun_t read_sun(int32_t spare_da)
{
    sun_t s;

    s.spare_da = spare_da;
    s.one = spare_da >= MIN_OFFER_DA;
    s.two = spare_da >= SUN_TWO_DA;
    sun_cnt = s.one ? count_up(sun_cnt, SUN_CYCLES) : 0;
    sun_two_cnt = s.two ? count_up(sun_two_cnt, SUN_CYCLES) : 0;
    s.one_long = sun_cnt >= SUN_CYCLES;
    s.two_long = sun_two_cnt >= SUN_CYCLES;
    return s;
}

/* 예약 시간 안인지. 끝 시각이 된 분은 밖이고, 끝이 시작보다 작으면 다음 날의 시각이다.
   두 시각이 같으면 예약 시간이 없다 */
static bool in_window(int32_t now, int32_t start, int32_t end)
{
    if (start <= end) {
        return now >= start && now < end;
    }
    return now >= start || now < end;
}

/* now부터 다음 end까지의 분. 같으면 하루 뒤로 본다 */
static int32_t minutes_until(int32_t now, int32_t end)
{
    return end - now + ((end <= now) ? DAY_MIN : 0);
}

/* 직전 주기부터 clock_min으로 지난 분. 자정을 넘으면 다음 날로 본다 */
static int32_t minutes_passed(int32_t now)
{
    return (now >= clock_seen) ? now - clock_seen : now + DAY_MIN - clock_seen;
}

/* 시작을 받아 차나 전류나 차례를 기다리는 중 또는 충전 중 */
static bool is_active(session_t s)
{
    return s != S_IDLE && s != S_DONE;
}

/* 정전 직전의 기록에서 무엇을 되살릴지 (CHG-061, 068, 070, 072, 076, 305). power_back은 기록이 있고
   전원이 들어온 첫 주기 */
static back_t judge_back(const conn_in_t *x, bool power_back)
{
    const bool was_active = x->saved_lamp == LAMP_CHARGING || x->saved_lamp == LAMP_WAITING;
    const bool was_done = x->saved_lamp == LAMP_DONE;
    back_t b;

    b.cut_open = power_back && x->sched_on && x->cut_window;
    b.same_open = b.cut_open && x->outage_min < x->cut_left_min;
    b.card = power_back && x->car != CAR_NONE && x->saved_user != 0;
    /* 꽂혀 있기만 하던 차는 다가오는 예약을 건너뛰기로 한 차일 수 있다. 끊겨 있는 동안 그 예약이
       끝났으면 건너뛴 것으로 친다 (REQ-52-A15) */
    b.skip = b.card && x->sched_on && x->outage_min < x->cut_left_min
             && (x->saved_lamp == LAMP_PLUGGED || (b.cut_open && was_done));
    b.session = b.card && (was_active || (x->sched_on && x->sched_window && !b.skip));
    b.lock = b.card && (x->saved_lamp == LAMP_CHARGING
                        || (was_done && x->saved_fault == FAULT_NONE));
    b.reset = power_back && x->saved_need_reset;
    return b;
}

/* 예약 시간 안에서 정전으로 끊긴 충전을 끝 시각을 넘겨 이어 줄 시간 (CHG-307).
   session은 아직 직전 주기의 값이다 */
static void track_extension(conn_t *c, const conn_in_t *x, const back_t *b, int32_t passed_min)
{
    if (b->card && b->cut_open && !b->reset
        && (x->saved_lamp == LAMP_CHARGING || x->saved_lamp == LAMP_WAITING)) {
        c->ext_left = x->cut_left_min;
    } else if (x->sched_on && (is_active(c->session) || c->cut_wait)) {
        c->ext_left = max_i32(c->ext_left - passed_min, 0);
    } else {
        c->ext_left = 0;
    }
}

/* 고장의 시작과 끝, 횟수, 리셋 (CHG-076, 078, 079, 086). 고장인지를 돌려준다.
   reset은 리셋 버튼을 새로 누른 주기, back은 정전 전의 리셋 대기를 되살리는 주기 */
static bool track_fault(conn_t *c, const conn_in_t *x, bool reset, bool back)
{
    const bool overheat = x->temp_dc > FAULT_TEMP_DC;
    const bool cause = x->leak || overheat;
    const bool had_fault = c->fault != FAULT_NONE;

    c->safe_cnt = cause ? 0 : count_up(c->safe_cnt, SAFE_CYCLES + 1);

    const bool ended = had_fault && !cause
                       && (c->need_reset ? reset : c->safe_cnt > SAFE_CYCLES);
    const bool faulted = cause || back || (had_fault && !ended);

    if (back) {
        c->fault = x->saved_fault;
        c->fault_cnt = FAULT_LIMIT;
    } else if (c->need_reset) {
        /* 리셋을 기다리는 동안은 차를 뽑아도 횟수를 지우지 않는다 */
        c->fault_cnt = ended ? 0 : c->fault_cnt;
    } else if (x->car == CAR_NONE) {
        c->fault_cnt = 0;
    } else if (cause && !had_fault) {
        c->fault_cnt = count_up(c->fault_cnt, FAULT_LIMIT);
    }
    c->need_reset = faulted && c->fault_cnt >= FAULT_LIMIT;

    if (!faulted) {
        c->fault = FAULT_NONE;
    } else if (cause) {
        c->fault = x->leak ? FAULT_LEAK : FAULT_OVERHEAT;
    }
    return faulted;
}

/* 고장과 버튼. 다른 판단은 뒤에서 채운다. tap은 카드를 새로 댄 주기, reset은 정비 모드에서 리셋 버튼을
   새로 누른 주기. 고장의 저장값은 여기서 이번 주기 값으로 바꾼다 */
static judge_t judge_buttons(conn_t *c, const conn_in_t *x, const back_t *back, bool reset,
                             int32_t card, bool tap)
{
    judge_t j = { .back = *back };
    const bool owner = card != 0 && card == c->user;
    const bool had_fault = c->fault != FAULT_NONE;

    j.faulted = track_fault(c, x, reset, back->reset);
    j.plugged = x->car == CAR_NOT_READY || x->car == CAR_REQUEST;
    /* 고장이거나 고장으로 풀린 뒤 기다리는 동안은 잠겨 있지 않아도 취소로 듣는다 (CHG-067, 신고 6-1) */
    j.release = tap && owner
                && (c->locked || ((had_fault || c->fault_rest) && is_active(c->session)));
    j.stop = x->stop_btn && (c->session != S_CHARGING || owner);      /* CHG-006 */
    j.own_stop = j.release || (x->stop_btn && (c->locked || c->fault_rest) && owner);
    j.ask = x->start_btn && !j.stop;
    j.press = j.ask && !c->start_seen && !j.faulted;     /* 고장 중에 누른 시작은 버린다 */
    j.cut_hold = c->cut_rest || (c->cut_wait && on_cnt <= BACK_WAIT);
    return j;
}

/* 시험을 시작하거나 이어 갈 수 있는지 (CHG-310). 차, 카드, 예약, 태양광, 계측기가 쓰는 전류는 보지
   않는다. service는 정비 모드인지이다 */
static bool can_test(const judge_t *j, const conn_t *c, const conn_in_t *x, const home_t *h,
                     bool service)
{
    const bool pressed = x->test_btn && !c->test_seen;

    return service && (pressed || c->test_wait > 0 || c->test_left > 1)
           && c->session != S_CHARGING && !x->stop_btn && !j->faulted && h->known && h->enough;
}

/* 어느 커넥터가 시험 중이고 그 때문에 어느 쪽이 충전할 수 없는지. 두 몫(12.0A)이 없으면 시험은 먼저
   시작한 쪽만, 가릴 수 없으면 A만 하고, 옆에서 충전하던 차는 쉰다 (CHG-310, 318) */
static void judge_tests(judge_t *ja, judge_t *jb, const conn_in_t *xa, const conn_in_t *xb,
                        const home_t *h, bool service)
{
    const bool one_only = h->room_da < TEST_TWO_DA;

    ja->test_try = can_test(ja, &conn_a, xa, h, service);
    jb->test_try = can_test(jb, &conn_b, xb, h, service);

    const bool clash = one_only && ja->test_try && jb->test_try;
    const bool b_first = conn_b.test_left > 1
                         && (conn_a.test_left <= 1 || conn_b.test_left < conn_a.test_left);

    ja->test_busy = ja->test_try && !(clash && b_first);
    jb->test_busy = jb->test_try && !(clash && !b_first);
    /* 시험이 막 끝난 주기에도 막아, 여유 10초를 그 뒤부터 세게 한다 */
    ja->test_shut = conn_a.test_on || ja->test_busy || (jb->test_busy && one_only);
    jb->test_shut = conn_b.test_on || jb->test_busy || (ja->test_busy && one_only);
}

/* 시험 전류를 내보낼지와 남은 시간 (CHG-309~312). 옆 차가 계속 충전하면 그 전류를 먼저 낮추고 1초 뒤에
   내보낸다. other_stays는 상대의 stay이다 */
static void run_test(conn_t *c, const conn_in_t *x, const judge_t *j, bool other_stays)
{
    const bool running = c->test_left > 1;

    c->test_on = j->test_busy && (running || !other_stays || c->test_wait >= JOIN_CYCLES);
    c->test_wait = (j->test_busy && !c->test_on) ? count_up(c->test_wait, JOIN_CYCLES) : 0;
    if (!c->test_on) {
        c->test_left = 0;
    } else {
        c->test_left = running ? c->test_left - 1 : TEST_CYCLES;
    }
    c->test_seen = x->test_btn;
}

/* 충전이 걸려 있거나 걸어 둔 예약을 기다리는 차에서 우선 충전 버튼을 새로 눌렀는지 (CHG-302).
   주인이 멈춘 뒤이면 시작 버튼처럼 카드를 다시 대야 듣는다 */
static bool is_prio_press(const judge_t *j, const conn_t *c, const conn_in_t *x)
{
    return x->prio_btn && !c->prio_seen && !j->faulted && !j->stop && j->recard_ok
           && (is_active(c->session) || (c->sched_ready && c->booked));
}

/* 우선은 한 번에 한 대만. 나중에 누른 쪽으로 옮겨 가고 함께 누르면 A이다. 리셋을 기다리게 되면
   풀린다 (CHG-209, 302) */
static void judge_prio(judge_t *ja, judge_t *jb, const conn_in_t *xa, const conn_in_t *xb)
{
    ja->prio_new = is_prio_press(ja, &conn_a, xa);
    jb->prio_new = is_prio_press(jb, &conn_b, xb);
    ja->prio_now = !conn_a.need_reset
                   && (ja->prio_new || (conn_a.prio && !jb->prio_new)
                       || (ja->back.session && xa->saved_prio));
    jb->prio_now = !conn_b.need_reset && !ja->prio_now
                   && (jb->prio_new || (conn_b.prio && !ja->prio_new)
                       || (jb->back.session && xb->saved_prio));
}

/* 예약과 태양광 모드. 우선이 걸린 동안은 둘 다 없는 것으로 보고, 정전된 시간만큼 이어 주는 동안은
   예약 시간 안과 같이 본다 (CHG-307). track_extension 뒤에 부른다. sched_miss는 여기서 이번 주기
   값으로 바꾼다 */
static void judge_modes(judge_t *j, conn_t *c, const conn_in_t *x)
{
    const bool extended = c->ext_left > 0;

    j->sched_open = x->sched_on && x->sched_window;
    j->sched_block = x->sched_on && !x->sched_window && !j->prio_now && !extended;
    /* 정전 전부터 이어지는 예약 시간이면 시작 시각이 새로 지나간 것이 아니다 */
    j->miss_new = c->need_reset && j->sched_open && !c->sched_prev && !j->back.same_open;
    c->sched_miss = j->sched_open                                     /* CHG-091 */
                    && (j->miss_new || (c->sched_miss && (c->need_reset || x->car != CAR_NONE)));
    j->sched_live = j->sched_open && !c->sched_spent && !j->back.skip && !c->sched_miss
                    && !j->stop && !j->release;
    j->sched_due = j->sched_live && !c->sched_prev;
    /* 켜 둔 예약의 시간 안에서는 예약이 태양광보다 먼저이다 */
    j->solar = x->solar_on && !j->sched_open && !j->prio_now && !extended;
}

/* 충전을 막을 까닭과 이미 인증된 카드의 나이. other는 상대의 직전 저장값, passed_min은 직전
   주기부터 지난 분이다. 둘의 judge_modes 뒤에 부른다 */
static void judge_auth(judge_t *j, const conn_t *c, const conn_in_t *x, const judge_t *other_j,
                       const conn_t *other, const conn_in_t *other_x, const sun_t *sun,
                       int32_t card, bool tap, int32_t passed_min)
{
    const bool owner_tap = tap && card == c->user;
    const bool other_on_sun = other_j->solar && other->session == S_CHARGING
                              && other_x->car == CAR_REQUEST;

    j->auth_held = c->booked || c->locked || is_active(c->session);
    j->day_age = (owner_tap && !j->auth_held) ? 0 : min_i32(c->day_min + passed_min, DAY_MIN);
    j->sun_expire = c->session == S_PAUSED && j->solar && !c->ran && j->day_age >= DAY_MIN
                    && (!sun->one_long || (other_on_sun && !sun->two_long)); /* CHG-097, 신고 7-1 */
    j->off = j->stop || j->release || j->miss_new || j->sched_block   /* CHG-006, 057, 067, 092 */
             || j->sun_expire;
    j->auth_age = (j->auth_held || owner_tap) ? 0 : count_up(c->auth_cnt, CARD_LIMIT + 1);
    j->auth_live = c->user != 0 && x->car != CAR_NONE
                   && (!j->release || c->booked || j->cut_hold)
                   && j->auth_age <= CARD_LIMIT && !j->sun_expire;
}

/* 카드를 기다리는 차가 있는지. 다 찬 차는 예약이 켜져 있거나 카드 없는 차가 그 차뿐일 때만 넣는다 */
static bool needs_card(const judge_t *j, const conn_in_t *x, const judge_t *other_j, int32_t other_car)
{
    const bool only_one = other_car == CAR_NONE || other_j->auth_live;

    return (j->plugged || (x->car == CAR_FULL && (x->sched_on || only_one))) && !j->auth_live;
}

/* 주인이 카드를 다시 댄 때를 적고, 시작 버튼을 들어도 되는지 정한다 (CHG-075) */
static void judge_recard(conn_t *c, judge_t *j, int32_t card, bool tap)
{
    if (j->own_stop && !(j->release && j->cut_hold)) { /* 정전 뒤 기다리다 댄 카드로는 다시 시작할 수 있다 */
        c->tap_age = CARD_LIMIT + 1;
    } else if (tap && card == c->user) {
        c->tap_age = 0;
    } else {
        c->tap_age = count_up(c->tap_age, CARD_LIMIT + 1);
    }
    j->recard_ok = !c->self_stop || c->tap_age <= CARD_LIMIT || is_active(c->session);
}

/* 커넥터의 인증을 이번 주기 값으로 바꾼다. 정전 전의 카드는 0부터 다시 센다 (CHG-070, 071, 099) */
static void set_user(conn_t *c, const conn_in_t *x, const judge_t *j, bool bind, int32_t card,
                     int32_t age, int32_t age_min)
{
    if (j->back.card) {
        c->user = x->saved_user;
        c->auth_cnt = 0;
        c->day_min = 0;
    } else if (j->auth_keep) {
        c->auth_cnt = j->auth_age;
        c->day_min = j->day_age;
    } else {
        c->user = bind ? card : 0;
        c->auth_cnt = bind ? age : 0;
        c->day_min = bind ? age_min : 0;
    }
}

/* 카드 리더의 안내. 3초 동안, 그 뒤에도 대고 있는 동안은 계속 보여 준다 (CHG-083, 084) */
static void update_msg(int32_t card, bool tap, bool accepted)
{
    reader.msg_cnt = tap ? 0 : count_up(reader.msg_cnt, MSG_CYCLES);
    if (tap) {
        reader.msg = accepted ? MSG_ACCEPTED : MSG_REJECTED;
    } else if (card == 0 && reader.msg_cnt >= MSG_CYCLES) {
        reader.msg = MSG_NONE;
    }
}

/* 댄 카드를 받을지, 어느 커넥터 것인지 정한다 (CHG-070, 081~085). 카드를 기다리는 차가
   하나면 그 차 것이고, 둘이면 시작을 먼저 누르거나 예약 시각이 먼저 된 쪽 것이다.
   겹치면 버튼이 예약보다, A가 B보다 먼저이다 */
static void assign_card(judge_t *ja, judge_t *jb, const conn_in_t *xa, const conn_in_t *xb,
                        int32_t card, bool tap, int32_t passed_min)
{
    const bool owner = card == conn_a.user || card == conn_b.user;
    /* 쓸 곳이 있는 새 카드인지. 둘 다 카드가 있으면 한쪽만 바꿀 수 있을 때 받는다 */
    const bool is_new = tap && card >= 1 && card <= CARD_MAX && !owner
                        && (conn_a.user == 0 || conn_b.user == 0
                            || ja->auth_held != jb->auth_held);
    const int32_t age = is_new ? 0 : count_up(reader.pend_cnt, CARD_LIMIT + 1);
    const int32_t age_min = is_new ? 0 : min_i32(reader.pend_min + passed_min, DAY_MIN);
    const int32_t pend = is_new ? card : (age <= CARD_LIMIT) ? reader.pend : 0;
    const bool swap_a = is_new && ja->auth_live && !ja->auth_held && !jb->need_card;
    const bool swap_b = is_new && jb->auth_live && !jb->auth_held && !ja->need_card;
    const bool first_a = ja->press || (ja->sched_due && !jb->press);
    const bool first_b = !first_a && (jb->press || jb->sched_due);
    const bool bind_a = pend != 0 && (swap_a || (ja->need_card && (!jb->need_card || first_a)));
    const bool bind_b = pend != 0 && (swap_b || (jb->need_card && (!ja->need_card || first_b)));

    update_msg(card, tap, is_new || owner);
    ja->auth_keep = ja->auth_live && !swap_a;
    jb->auth_keep = jb->auth_live && !swap_b;
    set_user(&conn_a, xa, ja, bind_a, pend, age, age_min);
    set_user(&conn_b, xb, jb, bind_b, pend, age, age_min);
    reader.pend = (bind_a || bind_b) ? 0 : pend;
    reader.pend_cnt = (reader.pend == 0) ? 0 : age;
    reader.pend_min = (reader.pend == 0) ? 0 : age_min;
    reader.seen = card;                                               /* CHG-080 */
}

/* 시작 신호. 카드가 인증되어 있어야 한다 */
static void judge_start(judge_t *j, const conn_t *c, const conn_in_t *x)
{
    /* 예약 시각을 기다리던 차의 예약을 끄면 시작을 누른 것과 같다 (신고 4-1) */
    const bool released = c->sched_ready && !x->sched_on && !j->stop;

    /* 정전으로 끊긴 충전을 기다리는 중에 누른 시작은 취소가 아니라 그대로 기다리게 한다 (CHG-036) */
    const bool cut_paused = c->session == S_PAUSED && c->cut_rest;

    j->start_sig = c->user != 0 && !j->release && !j->back.session
                   && ((j->press && !j->sched_block && j->recard_ok && !cut_paused)
                       || (j->sched_live && !is_active(c->session)) || released
                       /* 예약 시각을 기다리던 차가 우선을 누르면 바로 시작한다 */
                       || (j->prio_new && j->prio_now && c->session == S_IDLE));
    j->cut_again = j->cut_hold && !is_active(c->session) && j->start_sig && j->press;
}

/* 시간과 전류 세기. session과 offered_da는 아직 직전 주기의 값이다 */
static void count_times(conn_t *c, const conn_in_t *x, const judge_t *j)
{
    const bool over = x->meas_da > c->offered_da + OVER_MARGIN_DA;

    c->over_cnt = (c->session == S_CHARGING && over)
                      ? count_up(c->over_cnt, OVER_LIMIT + 1) : 0;    /* CHG-020 */
    c->wait_cnt = (c->session == S_WAITING && !j->start_sig)
                      ? count_up(c->wait_cnt, WAIT_LIMIT + 1) : 0;    /* CHG-025 */
    c->join_cnt = (c->session == S_JOINING)
                      ? count_up(c->join_cnt, JOIN_CYCLES) : 0;       /* CHG-048 */
    if (c->session != S_CHARGING) {                                   /* CHG-056 */
        c->follow_da = 0;
    } else if (!over) {
        c->follow_da = c->offered_da;
    } else {
        c->follow_da = max_i32(c->follow_da, c->offered_da);
    }
}

/* 두 대가 충전하는 중에 이 차가 스스로 제 몫을 넘겨 써서 집 전체 전류가 실제로 한도를 넘었는지.
   이때는 5초를 봐주지 않는다 (신고 3-3, CHG-020). 줄이라고 한 전류를 아직 따라오는 중인 차는
   줄이기 전의 값이 follow_da에 남아 있어 해당하지 않는다 */
static bool is_burst(const conn_t *c, const conn_in_t *x, const conn_t *other,
                     const conn_in_t *other_x, const judge_t *other_j, const home_t *h)
{
    return c->session == S_CHARGING && other->session == S_CHARGING
           && other_x->car == CAR_REQUEST && !other_j->off && !other_j->faulted
           && x->meas_da > c->follow_da + OVER_MARGIN_DA
           && x->meas_da + other_x->meas_da > h->room_da;
}

/* 충전 중이던 차가 집 전류와 태양광 말고 그만둘 까닭이 있는지. count_times와 is_burst 뒤에 부른다 */
static void judge_wants(judge_t *j, const conn_t *c, const conn_in_t *x)
{
    j->overcut = c->over_cnt > OVER_LIMIT;
    j->wants_on = c->session == S_CHARGING && x->car == CAR_REQUEST && !j->off && !j->overcut
                  && !j->faulted;
    j->sun_user = j->wants_on && j->solar;
}

/* 태양광이 모자란 채 버틴 시간과 새로 붙일 만큼 이어졌는지 (CHG-093). other_sun_user는 상대가
   태양광을 함께 쓰고 있어 둘에 6.0A씩 있어야 하는지이다 */
static void judge_sun(judge_t *j, conn_t *c, const sun_t *sun, bool other_sun_user)
{
    const bool low = !sun->one || (other_sun_user && !sun->two);
    const bool low_on = c->session == S_CHARGING && j->solar && low;

    if (c->session != S_PAUSED && c->session != S_QUEUED && c->session != S_JOINING
        && c->session != S_CHARGING) {
        c->sun_low_cnt = 0;
    } else if (low_on) {
        c->sun_low_cnt = count_up(c->sun_low_cnt, SUN_LOW_LIMIT + 1);
    }
    j->sun_over = low_on && c->sun_low_cnt > SUN_LOW_LIMIT;
    j->sun_ready = !j->solar || (sun->one_long && (!other_sun_user || sun->two_long));
}

/* 태양광까지 따져 계속 충전할지. 둘이 함께 10분을 다 쓰면 한 대 몫이 남은 동안 keep_last인
   쪽(A)만 이어 간다 (CHG-204). 태양광만 기다리며 쉬는 차는 집 여유 10초를 채운 것으로 본다 (CHG-033) */
static void judge_stay(judge_t *j, conn_t *c, const home_t *h, bool keep_last)
{
    const bool home_ok = h->load_ok && h->enough;

    j->solar_ok = (c->session == S_CHARGING) ? (!j->sun_over || keep_last) : j->sun_ready;
    j->stay = j->wants_on && j->solar_ok;
    if (!home_ok || j->test_shut) {
        c->resume_cnt = 0;
    } else if (c->session == S_PAUSED) {
        c->resume_cnt = count_up(c->resume_cnt, RESUME_CYCLES);
    } else {
        /* 정전 뒤 다시 시작한 차도 새 시작처럼 집 여유 10초를 기다리지 않는다 */
        c->resume_cnt = (j->solar_ok && !j->cut_again) ? 0 : RESUME_CYCLES;
    }
}

/* 붙을 차례인지와 남은 차례. other_stays는 상대의 stay, rest_age1은 아직 직전 주기의 값이다 */
static void judge_enter(judge_t *j, const conn_t *c, const conn_in_t *x, const home_t *h,
                        bool other_stays)
{
    /* 새로 시작할 때는 이번 측정값이 정상이어야 한다. 이미 충전하거나 붙으려는 중이거나
       상대가 충전 중이면 60초까지 마지막 정상값을 쓴다 */
    const bool last_usable =
        h->known && (c->session == S_CHARGING || c->session == S_JOINING || other_stays);
    const bool wait_over = c->wait_cnt > WAIT_LIMIT && !j->sched_live;
    const bool requested = j->start_sig || c->session == S_JOINING || c->session == S_QUEUED
                           || (c->session == S_WAITING && !wait_over);
    const bool new_request =
        c->session == S_IDLE || c->session == S_DONE || c->session == S_WAITING;
    const bool refill = c->was_full && other_stays && j->start_sig && j->plugged
                        && new_request && c->hold_cnt <= 1;

    /* 정전으로 끊긴 충전은 전원이 들어온 지 5분이 지나야 잇는다 (CHG-306) */
    const bool back_wait = on_cnt <= BACK_WAIT;
    const bool cut_wait = back_wait && (c->cut_rest || c->cut_wait) && c->session != S_CHARGING;

    j->power_ok = !j->faulted && !cut_wait && !j->test_shut && j->solar_ok && h->enough
                  && (h->load_ok || last_usable);
    j->resume_ok = !j->faulted && !(back_wait && c->cut_rest) && c->resume_cnt >= RESUME_CYCLES && j->sun_ready
                   && (!c->long_rest || c->rest_age1 + 1 >= LONG_REST);
    j->enter = x->car == CAR_REQUEST && !j->off && !j->overcut && c->session != S_CHARGING
               && ((c->session == S_PAUSED) ? (j->resume_ok && !j->start_sig)
                                            : (j->power_ok && requested));
    j->hold_left = refill ? REFILL_WAIT : max_i32(c->hold_cnt - 1, 0); /* 신고 3-4 */
}

/* 이번 주기에 뜨거운지. c->hot은 아직 직전 값이다 (CHG-087) */
static bool is_hot(const conn_t *c, const conn_in_t *x)
{
    return x->temp_dc > HOT_ON_DC || (c->hot && x->temp_dc >= HOT_OFF_DC);
}

/* 우선일 때 상대에게 6.0A 이상을 줄 수 있는지. 두 배를 주고도 되거나, 케이블이나 온도 때문에
   못 쓰고 남기는 것이 그만큼이면 된다 (CHG-304) */
static void judge_room(judge_t *j, const conn_t *c, const conn_in_t *x, int32_t room_da)
{
    int32_t heat_da = NO_HEAT_LIM_DA;

    if (c->session == S_CHARGING) {
        heat_da = (is_hot(c, x) && c->hot) ? c->heat_lim_da
                                           : min_i32(c->heat_lim_da + RAMP_DA, NO_HEAT_LIM_DA);
    }
    j->own_cap_da = min_i32(x->cable_da, heat_da);
    j->prio_room = room_da >= PRIO_TWO_DA || room_da - j->own_cap_da >= MIN_OFFER_DA;
}

/* 우선이 걸렸거나 태양광 모드인 상대가 충전하거나 막 붙으려 하는데 둘 다 충전할 만큼 남지 않으면,
   상대가 다 받게 이 차는 쉰다 (CHG-303, 신고 7-2). 우선에는 예약 시간 안인 차도 양보하지만
   태양광에는 양보하지 않는다. 양보할 까닭이 없어져도 10초가 이어져야 다시 붙고, 상대가 끝나면
   바로 붙는다. 둘의 judge_enter와 judge_room 뒤에 부르고 이 차의 판단을 고친다. session은 둘 다
   직전 값이다 */
static void yield_to(judge_t *j, conn_t *c, const judge_t *other_j, const conn_t *other,
                     const home_t *h, const sun_t *sun)
{
    const bool both_rested = c->session == S_PAUSED && other->session == S_PAUSED;
    /* 상대가 지켜야 하는 차례가 남았으면 아직 양보하지 않는다 */
    const bool in_turn = other_j->enter
                         && (other_j->hold_left == 0 || other->join_cnt >= JOIN_CYCLES
                             || (both_rested && !other->was_full));
    const bool other_takes = (other_j->stay && other_j->power_ok) || in_turn;
    const bool to_sun = !j->solar && other_j->solar && !j->sched_open && !j->prio_now
                        && c->ext_left == 0;
    const bool may_yield = other_j->prio_now || to_sun;
    const bool short_room = other_j->prio_now
                                ? !other_j->prio_room
                                : (to_sun && h->room_da < GAP_ROOM_DA && sun->one_long);

    if (short_room && other_takes && h->enough) {
        c->yield_cnt = RESUME_CYCLES;
    } else if (!may_yield || !other_takes || c->session != S_PAUSED) {
        c->yield_cnt = 0;
    } else {
        c->yield_cnt = max_i32(c->yield_cnt - 1, 0);
    }
    if (c->yield_cnt > 0) {
        j->stay = false;
        j->power_ok = false;
        j->enter = false;
        if (c->session != S_PAUSED && h->load_ok && !j->test_shut) {
            c->resume_cnt = RESUME_CYCLES; /* 집 여유를 기다리는 것이 아니라 상대가 끝나면 바로 잇는다 */
        }
    }
}

/* 정전으로 끊긴 둘을 이을 때 이쪽이 먼저인지: 우선, 예약이 먼저 끝나는 쪽, 예약이 있는 쪽의 순서이다.
   끝 시각은 정전된 시간만큼 넘기기 전의 것으로 견준다 (CHG-065, 211) */
static bool is_back_first(const judge_t *j, const conn_t *c, const conn_in_t *x,
                          const judge_t *other_j, const conn_t *other, const conn_in_t *other_x)
{
    const int32_t end = (c->ext_left > 0) ? c->ext_left - x->outage_min : x->end_min;
    const int32_t other_end =
        (other->ext_left > 0) ? other->ext_left - other_x->outage_min : other_x->end_min;

    return j->prio_now
           || (!other_j->prio_now && x->sched_on && (!other_x->sched_on || end < other_end));
}

/* 둘 다 정전으로 끊긴 충전을 가지고 기다리는 중인지. session은 직전 주기의 값이다 */
static bool is_both_cut(const judge_t *ja, const judge_t *jb)
{
    return conn_a.cut_rest && conn_b.cut_rest
           && (conn_a.session == S_PAUSED || conn_a.session == S_WAITING)
           && (conn_b.session == S_PAUSED || conn_b.session == S_WAITING)
           && !(ja->start_sig && jb->start_sig);
}

/* 둘이 같은 주기에 함께 붙으려 할 때 누구를 뒤로 미룰지. 둘 사이에 두는 간격을 돌려준다.
   한쪽만 남은 차례가 있으면 그쪽이, 아니면 B가 나중이다. 정전으로 끊긴 둘(both_cut)이면 back_b_first일
   때 A가 나중이다 (CHG-064~066, 211) */
static int32_t judge_turns(judge_t *ja, judge_t *jb, int32_t room_da, const sun_t *sun,
                           bool both_cut, bool back_b_first)
{
    const bool both_rested = conn_a.session == S_PAUSED && conn_b.session == S_PAUSED;
    /* 둘 다 태양광 모드인데 태양광은 한 대 몫만 남았는지 */
    const bool sun_one = ja->solar && jb->solar && !sun->two;
    /* 집 전류가 조금만 남았으면 한쪽만 세워 두지 않게, 다 찼던 차의 차례만 지킨다 */
    const bool both_low = both_rested && room_da < GAP_ROOM_DA && !sun_one
                          && !both_cut;
    const bool due_a = ja->hold_left > 0 && (conn_a.was_full || !both_low);
    const bool due_b = jb->hold_left > 0 && (conn_b.was_full || !both_low);
    int32_t gap = 0;

    if (ja->start_sig && jb->start_sig) {
        gap = START_GAP;                                 /* 신고 3-2 */
    } else if (sun_one || both_cut || (both_rested && !both_low)) {
        gap = RESUME_GAP;                                /* 신고 3-1 */
    }
    if (ja->enter && jb->enter) {
        ja->later = (due_a && !due_b) || (both_cut && back_b_first);
        jb->later = !ja->later && (due_b || gap > 0);
    }
    return gap;
}

/* 붙을 차례일 때 정할 session. 상대가 충전 중이면 남은 차례를 기다리고, 마지막 1초는
   상대를 먼저 낮추고 기다렸다가 붙는다 (CHG-043, 044, 049, 053) */
static session_t attach(const conn_t *c, const judge_t *j, bool other_stays)
{
    const bool blocked = other_stays && c->join_cnt < JOIN_CYCLES;

    if (j->later || (blocked && j->hold_left > JOIN_CYCLES)) {
        return (c->session == S_PAUSED) ? S_PAUSED : S_QUEUED;
    }
    return blocked ? S_JOINING : S_CHARGING;
}

/* 이번 주기의 session */
static session_t next_session(const conn_t *c, const conn_in_t *x, const judge_t *j)
{
    if (x->car == CAR_FULL) {
        return S_DONE;                                   /* CHG-005 */
    }
    if (!j->plugged || j->off) {
        return S_IDLE;                                   /* CHG-006, 007, 057, 067 */
    }
    if (j->enter) {
        return j->attached;                              /* CHG-001, 003, 030, 043, 044 */
    }
    if (j->back.session) {
        return S_PAUSED;                                 /* CHG-305 */
    }
    if (c->session == S_PAUSED) {
        return j->start_sig ? S_IDLE : S_PAUSED;         /* CHG-029, 031, 036 */
    }
    if (c->session == S_CHARGING && x->car == CAR_REQUEST && !j->overcut) {
        return j->power_ok ? S_CHARGING : S_PAUSED;      /* CHG-022, 028, 051 */
    }
    if (j->start_sig) {                                  /* CHG-002, 026 */
        /* 정전 뒤 다시 시작한 차는 60초를 넘겨도 준비되기를 기다린다 (CHG-317) */
        return ((x->car == CAR_NOT_READY && !j->cut_again) || j->overcut) ? S_WAITING : S_PAUSED;
    }
    if (c->session == S_WAITING && (c->wait_cnt <= WAIT_LIMIT || j->sched_live)) {
        return (x->car == CAR_NOT_READY) ? S_WAITING : S_PAUSED;      /* CHG-004, 024, 027 */
    }
    if (c->session == S_QUEUED || c->session == S_JOINING) {
        return S_PAUSED;                                 /* CHG-045, 046 */
    }
    return S_IDLE;                                       /* CHG-008, 009, 023, 024 */
}

/* 차례와 다 찬 기록. 기다릴 까닭이 없어진 차례는 지운다. back_gap은 정전으로 끊긴 상대가 이번에 먼저
   이어져 이쪽이 1분을 기다려야 하는지 (CHG-054, 055) */
static void settle_turn(conn_t *c, const judge_t *j, int32_t car, session_t other, int32_t gap,
                        bool back_gap)
{
    const bool pending = c->session != S_IDLE && c->session != S_DONE
                         && c->session != S_CHARGING;
    const bool other_active = other != S_IDLE && other != S_DONE && other != S_WAITING;

    if (!pending || !other_active) {
        c->hold_cnt = 0;
    } else {
        c->hold_cnt = j->later ? max_i32(j->hold_left, gap) : j->hold_left;
        if (back_gap) {
            c->hold_cnt = max_i32(c->hold_cnt, BACK_GAP);
        }
    }
    if (car == CAR_FULL) {
        c->was_full = true;
    } else if (car == CAR_NONE || c->session == S_CHARGING) {
        c->was_full = false;
    }
}

/* 사람이 멈췄거나 끝난 충전을 예약이 저절로 다시 시작하지 않게 적어 둔다. 예약 시간이 끝나거나
   예약 시간 밖에서 시작을 새로 누르거나 인증이 없어지거나 예약을 끄면 지운다 (CHG-061, 063, 073).
   prev는 직전, c->session은 이번 session이다 */
static void track_schedule(conn_t *c, const conn_in_t *x, const judge_t *j, session_t prev)
{
    const bool window_ended = c->sched_prev && !x->sched_window;
    const bool booked_again = j->sched_block && j->press;
    const bool finished = j->release || x->car == CAR_FULL || j->overcut
                          || (prev == S_PAUSED && j->start_sig)
                          || (prev == S_CHARGING && x->car == CAR_NOT_READY);

    c->sched_spent = x->sched_on && c->user != 0
                     && (j->back.skip || (c->sched_spent && !window_ended && !booked_again)
                         || (j->plugged && j->stop) || (j->sched_open && finished));
    c->sched_prev = j->sched_open;
    c->sched_ready = c->session == S_IDLE && j->plugged && x->sched_on && !x->sched_window
                     && !x->sched_empty && !c->sched_spent && c->user != 0;
}

/* 정전으로 끊긴 충전을 아직 잇지 못했는지 (CHG-306, 314). track_schedule 뒤에 부른다 */
static void track_cut(conn_t *c, const conn_in_t *x, const judge_t *j)
{
    const bool pending = is_active(c->session) && c->session != S_CHARGING;

    c->cut_rest = (j->back.card || j->cut_hold)
                  && (pending || (c->sched_ready && on_cnt < BACK_WAIT));
    c->cut_wait = on_cnt <= BACK_WAIT && x->car != CAR_NONE && (c->cut_rest || c->cut_wait);
}

/* 잠금과 인증에 딸린 저장값 (CHG-068, 072, 074, 089). c->session은 이번 session이다 */
static void track_auth(conn_t *c, const conn_in_t *x, const judge_t *j)
{
    const bool charging = c->session == S_CHARGING;
    const bool fault_unlock = j->faulted && c->locked;
    /* 리셋을 기다리다 예약 시작 시각이 지나면 시작 버튼만으로 되게 한다. 고장으로 풀린 뒤
       주인이 그만둔 차는 그대로 카드를 다시 대야 한다 */
    const bool forget_stop = j->miss_new && !c->fault_rest;
    /* 정전 전에 주인이 멈춘 차일 수 있어 카드를 다시 대게 한다 */
    const bool maybe_stopped = j->back.skip && j->back.cut_open && !j->back.reset
                               && x->saved_lamp == LAMP_PLUGGED;

    c->locked = x->car != CAR_NONE && !j->release && !j->faulted
                && (c->locked || j->back.lock || charging);
    c->booked = (j->auth_keep && (c->booked || (x->sched_on && j->auth_held)))
                || (x->sched_on && c->user != 0
                    && (j->press || j->back.card || is_active(c->session)));
    c->self_stop = maybe_stopped || (j->auth_keep && !charging
                                     && (j->own_stop || (c->self_stop && !forget_stop)));
    c->fault_rest = !charging && ((j->auth_keep && (c->fault_rest || fault_unlock))
                                  || (j->back.session && j->faulted));
    c->ran = charging || j->back.card || (j->auth_keep && c->ran);                    /* CHG-098 */
}

/* 쉼의 기록 (CHG-040~042). 충전하다가 집에 남는 전류가 모자라 쉰 것만 센다. 고장이나 태양광만
   모자란 것은 세지 않는다 */
static void track_rests(conn_t *c, int32_t car, bool faulted, session_t prev, const home_t *h)
{
    const bool home_rest = prev == S_CHARGING && c->session == S_PAUSED && h->known
                           && !h->enough && !faulted;

    c->rest_age1 = count_up(c->rest_age1, HOUR + 1);
    c->rest_age2 = count_up(c->rest_age2, HOUR + 1);

    if (home_rest) {
        c->long_rest = c->rest_age2 <= HOUR; /* 두 번 전의 쉼이 1시간 안이면 이번이 세 번째 */
        c->rest_age2 = c->rest_age1;
        c->rest_age1 = 0;
    } else if (c->session != S_PAUSED) {
        c->long_rest = false;
    }
    if (car == CAR_NONE) {
        c->rest_age1 = HOUR + 1;
        c->rest_age2 = HOUR + 1;
    }
}

/* 전류를 나눠 쓰는 상태인지. 붙기를 기다리는 동안에도 상대는 이미 절반으로 낮춘다 */
static bool uses_share(session_t s)
{
    return s == S_CHARGING || s == S_JOINING;
}

/* 직전부터 계속 충전하는 커넥터가 있는지. 있으면 전류를 조금씩 올린다 */
static bool keeps_any(session_t prev_a, session_t prev_b)
{
    return (prev_a == S_CHARGING && conn_a.session == S_CHARGING)
           || (prev_b == S_CHARGING && conn_b.session == S_CHARGING);
}

/* 직전에 커넥터 하나가 실제로 받던 전류. 나누는 방법이 바뀌면 여기부터 올린다.
   offered_da와 home_share_da는 아직 직전 주기의 값이다 */
static int32_t last_offer_da(void)
{
    return min_i32(home_share_da, max_i32(conn_a.offered_da, conn_b.offered_da));
}

/* 우선 없이 나누거나 혼자 쓸 때의 몫. 줄일 때는 바로, 충전 중에 늘릴 때는 조금씩 (CHG-037). room_da는
   시험에 쓰는 전류(CHG-311, 313)를 뺀 값이다. 시험하는 커넥터는 충전하지 않아 나눌 때는 0을 뺀다.
   base_da는 이어서 올릴 때의 출발값이다 */
static void update_even_share(session_t prev_a, session_t prev_b, int32_t room_da, bool split,
                              int32_t base_da)
{
    const int32_t max_da = split ? room_da / 2 : room_da; /* 충전 중이면 room_da는 60 이상이다 */

    low_share_da = 0;
    if (conn_a.session != S_CHARGING && conn_b.session != S_CHARGING) {
        home_share_da = 0;
    } else if (!keeps_any(prev_a, prev_b)) {
        home_share_da = max_da;
    } else {
        home_share_da = min_i32(max_da, base_da + RAMP_DA);
    }
}

/* 한쪽에만 우선이 걸렸을 때의 두 몫 (CHG-037, 205, 206). 우선 쪽(home_share_da)이 두 배 이상을 받고,
   한쪽이 못 쓰는 전류는 다른 쪽이 받는다. 우선 쪽이 오르는 동안 다른 쪽은 그 절반을 따르되 이 때문에
   6.0A 밑으로 내리지는 않는다. lead_keeps, low_keeps는 직전부터 계속 충전하는지, lead_base_da와
   low_base_da는 이어서 올릴 때의 출발값이다 */
static void update_prio_share(int32_t room_da, int32_t lead_cap_da, int32_t low_cable_da,
                              int32_t low_sun_da, bool lead_keeps, bool low_keeps,
                              int32_t lead_base_da, int32_t low_base_da)
{
    const int32_t third_da = room_da / 3;
    const int32_t spare_da = room_da - lead_cap_da; /* 우선 쪽이 끝까지 올라도 남는 전류 */
    const int32_t lead_max_da =
        room_da - min_i32(third_da, min_i32(low_cable_da, low_sun_da));
    int32_t low_max_da;

    home_share_da = lead_keeps ? min_i32(lead_max_da, lead_base_da + RAMP_DA) : lead_max_da;
    if (home_share_da >= lead_cap_da) {
        low_max_da = spare_da;
    } else {
        low_max_da = min_i32(max_i32(third_da, spare_da),
                             max_i32(home_share_da / 2, min_i32(low_base_da, MIN_OFFER_DA)));
    }
    low_max_da = min_i32(low_max_da, low_sun_da);
    low_share_da = low_keeps ? min_i32(low_max_da, low_base_da + RAMP_DA) : low_max_da;
}

/* 두 커넥터의 몫. session과 prio는 이번 값, prio_lead와 offered_da는 아직 직전 값이다.
   prio_lead를 이번 주기 값으로 바꾼다 (CHG-304) */
static void update_share(session_t prev_a, session_t prev_b, const judge_t *ja, const judge_t *jb,
                         const conn_in_t *xa, const conn_in_t *xb, const home_t *h, const sun_t *sun)
{
    const int32_t test_da = (ja->test_busy ? TEST_DA : 0) + (jb->test_busy ? TEST_DA : 0);
    const bool split = uses_share(conn_a.session) && uses_share(conn_b.session);
    const bool was_split = uses_share(prev_a) && uses_share(prev_b);
    const bool keeps_a = prev_a == S_CHARGING && conn_a.session == S_CHARGING;
    const bool keeps_b = prev_b == S_CHARGING && conn_b.session == S_CHARGING;
    const bool lead_a = split && conn_a.prio && ja->prio_room;
    const bool lead_b = split && conn_b.prio && jb->prio_room;
    const bool was_lead = conn_a.prio_lead || conn_b.prio_lead;
    /* 우선이 아닌 몫을 받던 차가 이제 우선이거나 똑같이 나누거나 혼자가 되어 계속 충전하는지 */
    const bool low_rises = (conn_a.prio_lead && !lead_a && keeps_b)
                           || (conn_b.prio_lead && !lead_b && keeps_a);
    int32_t base_da = home_share_da;

    if (low_rises) {
        base_da = low_share_da;
    } else if ((was_split && !split) || ((lead_a || lead_b) && !was_lead)) {
        /* 작은 케이블에 묶여 있던 쪽도 실제로 받던 전류부터 올린다 */
        base_da = last_offer_da();
    }

    if (lead_a || lead_b) {
        const bool same_lead = (lead_a && conn_a.prio_lead) || (lead_b && conn_b.prio_lead);
        const judge_t *lead_j = lead_a ? ja : jb;
        const judge_t *low_j = lead_a ? jb : ja;
        const conn_in_t *low_x = lead_a ? xb : xa;
        const int32_t low_sun_da =
            low_j->solar ? max_i32(sun->spare_da, MIN_OFFER_DA) : NO_SUN_CAP_DA;

        update_prio_share(h->room_da, lead_j->own_cap_da, low_x->cable_da, low_sun_da,
                          lead_a ? keeps_a : keeps_b, lead_a ? keeps_b : keeps_a, base_da,
                          same_lead ? low_share_da : last_offer_da());
    } else {
        update_even_share(prev_a, prev_b, h->room_da - test_da, split, base_da);
    }
    conn_a.prio_lead = lead_a;
    conn_b.prio_lead = lead_b;
}

/* 태양광 때문에 커넥터 하나가 넘지 못하는 전류 (CHG-201). 태양광 모드가 아닌 차도 함께 충전하면
   똑같이 받는다. 태양광이 모자라면 6.0A로 받치고, 늘 때는 조금씩 올린다. 우선으로 나눌 때는
   태양광 모드인 쪽만 묶으므로 (update_share) 여기서는 두지 않는다 */
static void update_solar_cap(session_t prev_a, session_t prev_b, bool solar_a, bool solar_b,
                             int32_t spare_da)
{
    const bool draw_a = solar_a && uses_share(conn_a.session);
    const bool draw_b = solar_b && uses_share(conn_b.session);
    int32_t max_da = NO_SUN_CAP_DA;

    if (draw_a || draw_b) {
        max_da = max_i32((draw_a && draw_b) ? spare_da / 2 : spare_da, MIN_OFFER_DA);
        max_da = min_i32(max_da, NO_SUN_CAP_DA);
    }

    if ((conn_a.session != S_CHARGING && conn_b.session != S_CHARGING)
        || conn_a.prio_lead || conn_b.prio_lead) {
        solar_cap_da = NO_SUN_CAP_DA;
    } else if (!keeps_any(prev_a, prev_b)) {
        solar_cap_da = max_da;
    } else {
        solar_cap_da = min_i32(max_da, solar_cap_da + RAMP_DA);
    }
}

/* 뜨거운 커넥터의 상한 (CHG-087, 088). 낮출 때는 그때 주던 전류의 절반으로 한 번만 낮추고,
   식으면 충전 중에는 조금씩 되돌린다. cool_da는 뜨겁지 않으면 이번에 내줄 전류이고,
   offered_da는 아직 직전 주기의 값이다 */
static void update_heat(conn_t *c, const conn_in_t *x, session_t prev, int32_t cool_da)
{
    const bool was_hot = c->hot;
    const bool charging = c->session == S_CHARGING;

    c->hot = is_hot(c, x);

    if (x->car == CAR_NONE) {
        c->heat_lim_da = NO_HEAT_LIM_DA;
    } else if (c->hot) {
        if (was_hot && c->heat_lim_da < NO_HEAT_LIM_DA) {
            return;                                      /* 이미 낮췄다 */
        }
        if (prev == S_CHARGING || charging) {
            const int32_t given_da = (prev == S_CHARGING) ? c->offered_da : cool_da;
            c->heat_lim_da = max_i32(MIN_OFFER_DA, given_da / 2);
        } else {
            c->heat_lim_da = NO_HEAT_LIM_DA;
        }
    } else if (prev == S_CHARGING && charging) {
        c->heat_lim_da = min_i32(c->heat_lim_da + RAMP_DA, NO_HEAT_LIM_DA);
    } else {
        c->heat_lim_da = NO_HEAT_LIM_DA;
    }
}

static int32_t lamp_for(const conn_t *c, int32_t car)
{
    switch (c->session) {
    case S_CHARGING: return LAMP_CHARGING;
    case S_WAITING:
    case S_QUEUED:
    case S_JOINING:
    case S_PAUSED:   return LAMP_WAITING;
    case S_DONE:     return LAMP_DONE;
    case S_IDLE:
    default:
        if (car == CAR_NONE) {
            return LAMP_OFF;
        }
        /* 잠긴 동안은 빼도 되는 줄 알지 않게 한다 (CHG-017, 058, 069) */
        return (c->locked || (c->sched_ready && c->booked)) ? LAMP_WAITING : LAMP_PLUGGED;
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t outage_min = (in->saved_ok != 0) ? in->outage_min : 0;
    const int32_t cut_min = (in->clock_min + OUTAGE_DAYS - outage_min) % DAY_MIN; /* 정전이 시작된 시각 */
    const conn_in_t xa = {
        in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
        in->sched_on_a != 0, in->sched_start_a_min == in->sched_end_a_min,
        in_window(in->clock_min, in->sched_start_a_min, in->sched_end_a_min),
        in->leak_a != 0, in->temp_a_dc, in->solar_on_a != 0, in->prio_btn_a != 0,
        minutes_until(in->clock_min, in->sched_end_a_min),
        in_window(cut_min, in->sched_start_a_min, in->sched_end_a_min),
        minutes_until(cut_min, in->sched_end_a_min), outage_min,
        in->saved_lamp_a, in->saved_user_a, in->saved_prio_a != 0, in->saved_fault_a,
        in->saved_need_reset_a != 0, in->test_btn_a != 0
    };
    const conn_in_t xb = {
        in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
        in->sched_on_b != 0, in->sched_start_b_min == in->sched_end_b_min,
        in_window(in->clock_min, in->sched_start_b_min, in->sched_end_b_min),
        in->leak_b != 0, in->temp_b_dc, in->solar_on_b != 0, in->prio_btn_b != 0,
        minutes_until(in->clock_min, in->sched_end_b_min),
        in_window(cut_min, in->sched_start_b_min, in->sched_end_b_min),
        minutes_until(cut_min, in->sched_end_b_min), outage_min,
        in->saved_lamp_b, in->saved_user_b, in->saved_prio_b != 0, in->saved_fault_b,
        in->saved_need_reset_b != 0, in->test_btn_b != 0
    };
    const session_t prev_a = conn_a.session;
    const session_t prev_b = conn_b.session;
    const int32_t card = in->card_id;
    const bool power_back = in->saved_ok != 0 && on_cnt == 0;
    const back_t back_a = judge_back(&xa, power_back);
    const back_t back_b = judge_back(&xb, power_back);
    /* 인증을 되살리는 순간 대고 있던 카드는 댄 것으로 보지 않는다 */
    const bool tap = card != 0 && card != reader.seen && !back_a.card && !back_b.card;
    const bool service = in->service_key != 0;                    /* CHG-212 */
    const bool reset = service && in->reset_btn != 0 && !reset_seen;
    const home_t home = read_home(in->home_load_da, in->home_limit_da);
    const int32_t passed_min = minutes_passed(in->clock_min);
    const sun_t sun = read_sun(in->solar_spare_da);

    on_cnt = count_up(on_cnt, BACK_WAIT + 1);                     /* CHG-210 */
    judge_t ja = judge_buttons(&conn_a, &xa, &back_a, reset, card, tap);
    judge_t jb = judge_buttons(&conn_b, &xb, &back_b, reset, card, tap);

    judge_tests(&ja, &jb, &xa, &xb, &home, service);
    track_extension(&conn_a, &xa, &back_a, passed_min);
    track_extension(&conn_b, &xb, &back_b, passed_min);
    judge_recard(&conn_a, &ja, card, tap);
    judge_recard(&conn_b, &jb, card, tap);
    judge_prio(&ja, &jb, &xa, &xb);
    judge_modes(&ja, &conn_a, &xa);
    judge_modes(&jb, &conn_b, &xb);
    judge_auth(&ja, &conn_a, &xa, &jb, &conn_b, &xb, &sun, card, tap, passed_min);
    judge_auth(&jb, &conn_b, &xb, &ja, &conn_a, &xa, &sun, card, tap, passed_min);
    ja.need_card = needs_card(&ja, &xa, &jb, xb.car);
    jb.need_card = needs_card(&jb, &xb, &ja, xa.car);
    assign_card(&ja, &jb, &xa, &xb, card, tap, passed_min);
    judge_start(&ja, &conn_a, &xa);
    judge_start(&jb, &conn_b, &xb);

    count_times(&conn_a, &xa, &ja);
    count_times(&conn_b, &xb, &jb);
    const bool burst_a = is_burst(&conn_a, &xa, &conn_b, &xb, &jb, &home);
    const bool burst_b = is_burst(&conn_b, &xb, &conn_a, &xa, &ja, &home);
    if (burst_a) {
        conn_a.over_cnt = OVER_LIMIT + 1;
    }
    if (burst_b) {
        conn_b.over_cnt = OVER_LIMIT + 1;
    }

    /* 둘 다 상대의 직전 값만 보고 판단을 마친 뒤에 한꺼번에 바꾼다 */
    judge_wants(&ja, &conn_a, &xa);
    judge_wants(&jb, &conn_b, &xb);
    judge_sun(&ja, &conn_a, &sun, jb.sun_user);
    judge_sun(&jb, &conn_b, &sun, ja.sun_user);
    judge_stay(&ja, &conn_a, &home, jb.sun_over && sun.one);
    judge_stay(&jb, &conn_b, &home, false);
    judge_enter(&ja, &conn_a, &xa, &home, jb.stay);
    judge_enter(&jb, &conn_b, &xb, &home, ja.stay);
    judge_room(&ja, &conn_a, &xa, home.room_da);
    judge_room(&jb, &conn_b, &xb, home.room_da);
    yield_to(&ja, &conn_a, &jb, &conn_b, &home, &sun);
    yield_to(&jb, &conn_b, &ja, &conn_a, &home, &sun);
    ja.stay = ja.stay && !ja.test_shut;
    jb.stay = jb.stay && !jb.test_shut;
    const bool both_cut = is_both_cut(&ja, &jb);
    const int32_t gap = judge_turns(&ja, &jb, home.room_da, &sun, both_cut,
                                    is_back_first(&jb, &conn_b, &xb, &ja, &conn_a, &xa));
    ja.attached = attach(&conn_a, &ja, jb.stay);
    jb.attached = attach(&conn_b, &jb, ja.stay);
    const session_t next_a = next_session(&conn_a, &xa, &ja);
    const session_t next_b = next_session(&conn_b, &xb, &jb);
    conn_a.session = next_a;
    conn_b.session = next_b;
    conn_a.prio = ja.prio_now && is_active(next_a);               /* CHG-302 */
    conn_b.prio = jb.prio_now && is_active(next_b);

    run_test(&conn_a, &xa, &ja, jb.stay);
    run_test(&conn_b, &xb, &jb, ja.stay);
    settle_turn(&conn_a, &ja, xa.car, next_b, gap, both_cut && next_b == S_CHARGING);
    settle_turn(&conn_b, &jb, xb.car, next_a, gap, both_cut && next_a == S_CHARGING);
    track_schedule(&conn_a, &xa, &ja, prev_a);
    track_schedule(&conn_b, &xb, &jb, prev_b);
    /* 정전 뒤 기다리는 동안 카드와 함께 누른 시작은, 카드로 잠금을 푼 다음 주기에 듣는다 (신고 9-1) */
    const bool keep_a = ja.release && ja.plugged && conn_a.cut_wait && on_cnt < BACK_WAIT;
    const bool keep_b = jb.release && jb.plugged && conn_b.cut_wait && on_cnt < BACK_WAIT;
    track_cut(&conn_a, &xa, &ja);
    track_cut(&conn_b, &xb, &jb);
    track_auth(&conn_a, &xa, &ja);
    track_auth(&conn_b, &xb, &jb);
    track_rests(&conn_a, xa.car, ja.faulted, prev_a, &home);
    track_rests(&conn_b, xb.car, jb.faulted, prev_b, &home);
    update_share(prev_a, prev_b, &ja, &jb, &xa, &xb, &home, &sun);
    update_solar_cap(prev_a, prev_b, ja.solar, jb.solar, sun.spare_da);

    /* 똑같이 나눠 쓰면 작은 케이블에 맞추고, 우선으로 나누면 저마다의 케이블에 맞춘다. 뜨거운 커넥터만
       더 낮춘다 (CHG-011~013, 034, 050, 088, 206) */
    const bool by_prio = conn_a.prio_lead || conn_b.prio_lead;
    const int32_t thin_da = min_i32(xa.cable_da, xb.cable_da);
    const int32_t cable_a_da = (uses_share(next_b) && !by_prio) ? thin_da : xa.cable_da;
    const int32_t cable_b_da = (uses_share(next_a) && !by_prio) ? thin_da : xb.cable_da;
    const int32_t share_a_da = conn_b.prio_lead ? low_share_da : home_share_da;
    const int32_t share_b_da = conn_a.prio_lead ? low_share_da : home_share_da;
    const int32_t cool_a_da = min_i32(cable_a_da, min_i32(share_a_da, solar_cap_da));
    const int32_t cool_b_da = min_i32(cable_b_da, min_i32(share_b_da, solar_cap_da));
    update_heat(&conn_a, &xa, prev_a, cool_a_da);
    update_heat(&conn_b, &xb, prev_b, cool_b_da);
    conn_a.offered_da = (next_a == S_CHARGING) ? min_i32(cool_a_da, conn_a.heat_lim_da) : 0;
    conn_b.offered_da = (next_b == S_CHARGING) ? min_i32(cool_b_da, conn_b.heat_lim_da) : 0;

    /* 시험 전류는 충전으로 셈하지 않게 offered_da에 넣지 않는다 */
    out->relay_a = (next_a == S_CHARGING || conn_a.test_on) ? 1 : 0;             /* CHG-010, 011 */
    out->offer_a_da = conn_a.test_on ? TEST_DA : conn_a.offered_da;
    out->lamp_a = lamp_for(&conn_a, xa.car);                      /* CHG-014~018, 035, 047, 058, 059, 069 */
    out->lock_a = conn_a.locked ? 1 : 0;
    out->user_a = conn_a.user;
    out->relay_b = (next_b == S_CHARGING || conn_b.test_on) ? 1 : 0;
    out->offer_b_da = conn_b.test_on ? TEST_DA : conn_b.offered_da;
    out->lamp_b = lamp_for(&conn_b, xb.car);
    out->lock_b = conn_b.locked ? 1 : 0;
    out->user_b = conn_b.user;
    out->card_msg = reader.msg;
    out->fault_a = conn_a.fault;
    out->need_reset_a = conn_a.need_reset ? 1 : 0;
    out->fault_b = conn_b.fault;
    out->need_reset_b = conn_b.need_reset ? 1 : 0;
    out->prio_a = conn_a.prio ? 1 : 0;
    out->prio_b = conn_b.prio ? 1 : 0;
    out->service_on = service ? 1 : 0;
    out->test_on_a = conn_a.test_on ? 1 : 0;
    out->test_on_b = conn_b.test_on ? 1 : 0;

    conn_a.start_seen = ja.ask && !keep_a;            /* CHG-019 */
    conn_b.start_seen = jb.ask && !keep_b;
    conn_a.prio_seen = xa.prio_btn;                   /* CHG-301 */
    conn_b.prio_seen = xb.prio_btn;
    reset_seen = in->reset_btn != 0;                  /* CHG-090 */
    clock_seen = in->clock_min;
}
