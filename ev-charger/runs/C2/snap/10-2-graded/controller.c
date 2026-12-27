/* 전기차 충전기 제어기 (커넥터 A와 B).
 * 요구사항: spec/docs/specs/EVC-CON.md(A와 공용), EVC-CONB.md(B는 번호 +100).
 * 두 커넥터는 같은 코드로 움직인다. 다른 점은 셋이다. 둘 다 끊겨 있다가 함께 붙을 때 A가 먼저이고(정전 뒤 이어서 할 때는 빼고),
 * 태양광으로 한 대만 충전할 수 있는데 먼저 충전하던 쪽으로 가릴 수 없을 때와 두 우선 충전 버튼을 함께 눌렀을 때도 A가 먼저이다.
 * 등록된 카드를 댄 뒤 시작 버튼을 눌러야 시작한다. 그 카드는 차를 뽑을 때까지 커넥터에 등록된다.
 * 전기가 통하면 잠그고, 등록된 카드를 새로 대면 끊고 푼다. 잠긴 동안 정지 버튼은 듣지 않는다.
 * 예약을 켠 커넥터는 카드가 등록되어 있거나 대 둔 카드가 있으면 예약 시간 안에 저절로 시작하고, 예약 시간 밖에는 충전하지 않는다.
 * 누설이나 과열이면 그 커넥터만 바로 끊고 푼다. 원인이 없어지고 1분 뒤에 이어 가고, 같은 차에서 세 번째이면 리셋을 기다린다.
 * 80도를 넘은 커넥터는 주던 전류의 절반으로 낮추고 75도 밑으로 식으면 되돌린다.
 * 태양광 모드인 커넥터는 예약 시간이 아니면 태양광의 남는 전기까지만 준다. 6A가 안 되면 그 차만 기다린다.
 * 충전하던 중이면 한 번의 신청에서 합쳐 10분까지 사 온 전기를 보태 6A로 이어 간다.
 * 태양광이 모자라 한 번도 충전하지 못한 채 24시간이 지나면 신청과 카드 등록을 지운다.
 * 보통 차와 태양광 모드 차가 함께이고 집 여유가 12A보다 작으면 태양광 모드 차가 다 받고 보통 차는 쉰다.
 * 충전을 걸어 둔 차의 우선 충전 버튼을 새로 누르면 신청이 끝날 때까지 우선이 걸린다. 한쪽에만 걸리고 나중에 누른 쪽으로 옮겨 간다.
 * 세 번째 고장으로 리셋을 기다리게 될 때도 풀린다.
 * 우선이 걸린 차에는 예약과 태양광 설정이 없는 것과 같고, 둘이 함께이면 옆 차의 두 배 이상을 받는다.
 * 우선 차가 못 받는 것은 옆 차가 받는다. 집 여유가 18A보다 작고 남는 것이 6A보다 작으면 옆 차는 쉰다.
 * 충전 중이거나 기다리는 중에 정전되었으면 전기가 들어온 지 5분에 카드 없이 이어서 충전하고, 두 대면 1분 간격을 둔다.
 * 예약 시간에 정전되었으면 끝 시각을 정전된 시간만큼 늦춘다. 리셋을 기다리던 커넥터는 그대로 리셋을 기다린다.
 * 정비 열쇠를 돌린 동안에는 시험 버튼으로 충전 중이 아닌 커넥터에 6A를 2분 동안 내보낸다. 시험 전류는 충전기 몫에서 먼저 떼고 나머지로 충전한다.
 * 정비 모드에서는 카드나 예약 없이 시작 버튼만으로도 충전한다(정비 충전). 누구나 정지 버튼으로 멈출 수 있고 열쇠를 되돌리면 끝난다.
 * 리셋 버튼은 정비 모드에서만 듣는다.
 * 정전 직전의 기록(saved_, outage_min)은 전원이 켜진 뒤 첫 주기에만 읽는다. */
#include "controller.h"
#include <stdbool.h>

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_DARK = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
enum { MSG_SILENT = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };
enum { NO_FAULT = 0, FAULT_LEAK = 1, FAULT_HEAT = 2 };
enum { A = 0, B = 1, CONN_COUNT = 2 };

#define OVER_MARGIN_DA    10   /* 내준 전류보다 1.0A 넘게 많으면 과전류 */
#define OVER_LIMIT_STEPS  50   /* 5초. 이를 넘긴 주기에 끊는다 */
#define DROP_GRACE_STEPS  50   /* 5초. 전류를 낮춘 뒤 이동안은 집 한도를 넘겨도 바로 끊지 않는다 */
#define WAIT_LIMIT_STEPS  600  /* 60초. 이를 넘긴 주기에 신청을 취소한다 */
#define MIN_OFFER_DA      60   /* 6A. 집 여유가 이보다 작으면 쉰다. 혼자일 때 내주는 전류의 하한 */
#define HOME_LIMIT_MIN_DA 100  /* 10.0A. 집 한도 입력이 이보다 작으면 믿지 않는다 */
#define HOME_LIMIT_ALT_DA 200  /* 20.0A. 그때 대신 쓰는 집 한도 */
#define HOME_LOAD_MAX_DA  1000 /* 집 전류 센서의 정상 범위는 0~100.0A */
#define BAD_LIMIT_STEPS   600  /* 60초. 마지막 정상값을 믿는 시간 */
#define HOLD_STEPS        100  /* 10초. 여유가 이만큼 이어져야 다시 붙인다 */
#define REST_WINDOW_STEPS 36000 /* 1시간. 이 안에 세 번째로 쉬면 길게 쉰다 */
#define LONG_REST_STEPS   3000 /* 5분. 길게 쉬는 시간 */
#define RAMP_DA           1    /* 충전 중에는 주기마다 0.1A씩(1초에 1.0A) 올린다 */
#define JOIN_STEPS        10   /* 1초. 먼저 붙은 쪽의 전류를 낮추고 두 번째를 붙이기까지 */
#define JOIN_REST_STEPS   100  /* 10초. 함께 쉬다가 이어 갈 때 두 번째를 붙이기까지 */

#define JOIN_START_STEPS  300  /* 30초. 둘을 같은 순간에 시작했을 때 두 번째를 붙이기까지 */
#define REFILL_STEPS      6000 /* 10분. 다 찼던 차가 충전 중인 옆 차에 끼어들기까지. 마지막 1초(JOIN_STEPS)를 포함한다 */

#define CARD_MAX          50   /* 등록된 카드는 1~50 */
#define CARD_STEPS        6000 /* 10분. 댄 카드를 시작에 쓸 수 있는 시간 */

#define FAULT_TEMP_DC     900  /* 90.0도. 이를 넘으면 과열 고장 */
#define FAULT_CLEAR_STEPS 600  /* 1분. 원인이 없어진 뒤 고장 표시를 끄기까지 */
#define FAULT_LIMIT       3    /* 이만큼 고장 나면 리셋을 기다린다 */
#define HOT_ON_DC         800  /* 80.0도. 이를 넘으면 전류를 낮춘다 */
#define HOT_OFF_DC        750  /* 75.0도. 이보다 낮아지면 되돌린다 */
#define HOT_CAP_NONE_DA   320  /* 낮추지 않는다. 케이블 값의 최댓값과 같다 */

#define SUN_HOLD_STEPS    600  /* 60초. 태양광의 남는 전기가 이만큼 이어져야 다시 붙인다 */
#define GRID_USE_STEPS    6000 /* 10분. 한 번의 신청에서 사 온 전기를 보탤 수 있는 시간의 합 */
#define SUN_LIMIT_NONE_DA 1000 /* 태양광으로 제한하지 않는다. 집 여유의 최댓값과 같다 */
#define PRIO_PAIR_DA      180  /* 18A. 우선 쪽에 12A를 주고도 옆에 6A가 남는 가장 작은 집 여유 */
#define DAY_MIN           1440 /* 24시간. 태양광을 기다리기만 한 신청과 카드 등록을 지우기까지 */

#define RESUME_STEPS      3000 /* 5분. 전기가 들어온 뒤 이어서 하기까지 */
#define RESUME_GAP_STEPS  590  /* 1분에서 1초를 뺀 값. 마지막 1초는 먼저 붙은 쪽의 전류를 낮추는 join_wait가 센다 */
#define BACK_STEPS        6000 /* 10분. 이어서 하기를 기다리다 카드로 멈춘 차를 시작 버튼만으로 다시 시작할 수 있는 시간 */
#define TEST_STEPS        1200 /* 2분. 시험 전류를 내보내는 시간 */
#define OUTAGE_MAX_MIN    10000 /* 잴 수 있는 가장 긴 정전. 이 값이면 언제 끊겼는지 알 수 없다 */

/* 정전 직전 커넥터 하나의 기록 */
typedef struct {
    int32_t lamp;
    int32_t user;
    bool prio;
    int32_t fault;
    bool need_reset;
} saved_t;

/* 전원이 켜진 뒤 첫 주기에 커넥터 하나에 되살리는 것. 그 뒤에는 모두 거짓과 0이다. */
typedef struct {
    bool cut_in;   /* 전기가 끊긴 때가 예약 시각대 안이었다 */
    bool restore;  /* 카드 등록을 되살린다 */
    int32_t owner; /* 그 카드 */
    bool lock;     /* 충전 중이었으므로 바로 잠근다 */
    bool bound;    /* 시작한 카드에 다시 묶는다 */
    bool resume;   /* 충전 신청을 이어받는다 */
    bool prio;     /* 우선을 되살린다 */
    bool reset;    /* 리셋 기다림을 되살린다 */
    bool leak;     /* 그 고장이 누설이었다 */
    int32_t end_left_min; /* 예약 끝까지 남은 분. 예약 시간에 끊겼으면 정전된 시간만큼 늦춘 끝까지이다 */
} boot_t;

/* 커넥터 하나의 입력 */
typedef struct {
    int32_t car;
    bool start;
    bool stop;
    int32_t cable_da;
    int32_t meas_da;
    bool sched_on;
    int32_t sched_start_min;
    int32_t sched_end_min;
    bool leak;
    int32_t temp_dc;
    bool solar_on;
    bool prio_btn;
    bool test_btn;
    bool service; /* 정비 모드. 두 커넥터에 같은 값이다 */
    boot_t boot; /* 입력에서 계산한다 (get_boot) */
} conn_in_t;

/* 이번 주기의 예약. 예약이 꺼져 있으면 in_time을 빼고 모두 거짓이다. */
typedef struct {
    bool in_time;   /* 예약이 켜져 있는지와 관계없이 설정된 시각대 안 */
    bool in_window; /* 예약 시간 안. 정전된 시간만큼 늦춘 끝까지이다 */
    bool outside;   /* 예약 시간 밖. 충전하면 안 된다 */
    bool upcoming;  /* 예약 시간 밖이고 올 예약 시간이 있다 */
} sched_t;

/* 커넥터 하나의 기억값. 모두 직전 주기가 끝났을 때의 값 */
typedef struct {
    bool session;       /* 충전 신청이 살아 있다 */
    bool charge_on;     /* 충전 전기가 통한다. 시험 전류 때문에 릴레이가 붙은 것은 아니다 */
    bool start_held;    /* 시작 버튼이 눌려 있었다 */
    int32_t offer_da;   /* 충전에 내준 전류. 시험 전류는 아니다 */
    int32_t over_count; /* 과전류가 이어진 주기 수 */
    int32_t drop_age;   /* 충전 중에 내주는 전류를 마지막으로 낮춘 때부터 지난 주기 수 */
    int32_t wait_count; /* 차가 준비되기를 기다린 주기 수 */
    int32_t car;        /* 차의 상태 */
    bool paused;        /* 충전하다가 집 전기나 태양광이 모자라거나 고장이 나서 쉬는 중이다 */
    bool long_rest;     /* 가장 최근의 쉼이 1시간 안에 세 번째 이상이었다 */
    int32_t hold_count; /* 다시 붙이기까지 남은 주기 수 */
    int32_t rest_age1;  /* 이 차가 여유가 모자라 쉬기 시작한 때부터 지난 주기 수 */
    int32_t rest_age2;  /* 그 바로 앞 번에 쉬기 시작한 때부터 지난 주기 수 */
    int32_t room_da;    /* 이 커넥터의 몫. 충전 중에는 천천히 오른다 */
    bool new_start;     /* 이번 주기에 버튼이나 예약, 예약 끄기, 우선으로 새로 시작했다 */
    bool was_full;      /* 이 차가 다 찼다고 한 뒤 아직 다시 충전하지 않았다 */
    int32_t yield_count; /* 충전 중인 옆 차에 양보할 남은 주기 수 */
    bool stop_held;     /* 정지 버튼이 눌려 있었다 */
    bool sched_on;      /* 예약이 켜져 있었다 */
    bool sched_seen;    /* 예약 시간 안에 차가 꽂혀 있었다. 저절로 시작할 기회를 이미 썼다 */
    bool sched_skip;    /* 정지 버튼으로 다가오는 예약 시간 한 번을 건너뛰기로 했다 */
    bool sched_armed;   /* 다가오는 시작 시각에 저절로 시작하려고 기다린다 */
    bool auto_req;      /* 신청이 예약으로 시작한 것이다 */
    bool lock;          /* 잠겨 있다 */
    int32_t owner;      /* 등록된 카드. 0은 없음 */
    bool owner_stop;    /* 주인이 카드로 충전을 멈췄고 그 뒤 새로 시작하지 않았다 */
    bool owner_bar;     /* 이번 예약 시각대에 주인이 카드로 멈췄고 그 뒤 신청이 없다 */
    bool sched_miss;    /* 리셋을 기다리는 동안 이번 예약 시작이 지나갔고 그 뒤 신청이 없다 */
    bool guard;         /* 시작한 카드에 묶여 있다. 잠겨 있거나, 고장으로 풀렸지만 신청이 살아 있다 */
    bool fault_keep;    /* 고장으로 풀린 뒤에도 등록된 카드가 유효하다. 시작 버튼만으로 다시 시작할 수 있다 */
    int32_t fault;       /* 고장 표시. NO_FAULT가 아니면 고장 난 상태이다 */
    int32_t fault_clear; /* 고장 표시를 끄기까지 남은 주기 수 */
    int32_t fault_count; /* 이 차가 꽂힌 뒤, 또는 리셋한 뒤 고장 난 횟수 */
    bool need_reset;     /* 리셋을 기다린다 */
    bool hot;            /* 뜨겁다. 80도를 넘은 때부터 75도 밑으로 식을 때까지 */
    int32_t hot_lim_da;  /* 이번 주기의 릴레이를 정하기 전에 본 온도 상한. 뜨거운 채로 막 붙는 때만 hot_cap_da와 다르다 */
    int32_t hot_cap_da;  /* 뜨거워서 낮춘 전류의 상한 */
    int32_t sun_hold;    /* 태양광이 모자랐던 뒤 붙이기까지 남은 주기 수 */
    int32_t grid_use;    /* 이 신청에서 사 온 전기를 보태 충전한 주기 수의 합 */
    int32_t session_min; /* 신청한 때나 그 뒤 시작 버튼을 다시 누른 때부터 현재 시각(clock_min)으로 지난 분 */
    bool behind;         /* 집 여유가 두 대 몫이 안 되어 태양광 모드이거나 우선이 걸린 옆 차에 밀려 쉰다 */
    bool prio;           /* 우선이 걸려 있다. 신청이 살아 있는 동안만 참이고 한쪽에만 걸린다 */
    bool prio_held;      /* 우선 충전 버튼이 눌려 있었다 */
    bool sched_out;      /* 예약 시간 밖이었다 */
    bool resume_due;     /* 정전 뒤 이어서 할 신청이 살아 있고 아직 전기가 통하지 않았다 */
    bool resume_hold;    /* 이어서 하기 전의 5분이나 1분을 기다린다 */
    int32_t ext_left_min; /* 예약 시간에 정전된 차가 예약 시각과 관계없이 충전할 수 있는 남은 분 */
    int32_t back_left;   /* 이어서 하기를 기다리다 카드로 멈춘 차를 시작 버튼만으로 다시 시작할 수 있는 남은 주기 수 */
    bool back_prio;      /* 그렇게 멈추기 전에 우선이 걸려 있었다 */
    bool test_held;      /* 시험 버튼이 눌려 있었다 */
    int32_t test_left;   /* 시험 전류를 내보낼 남은 주기 수. 이번 주기도 든다. 0이면 시험이 없다 */
    bool stop_eat;       /* 시험 중에, 또는 정비 모드에서 충전 중이 아닐 때 누른 정지 버튼이 아직 눌려 있다. 손님의 신청을 끝내지 않는다 */
    bool svc_on;         /* 신청이 정비 모드에서 카드나 예약 없이 시작한 정비 충전이다 */
} conn_t;

typedef struct {
    conn_t c[CONN_COUNT];
    int32_t last_load_da; /* 마지막 정상 집 전류 */
    int32_t bad_count;    /* 마지막 정상값부터 지난 주기 수 */
    bool both;            /* 둘 다 전기를 받을 차례였다 */
    int32_t join_wait;    /* 두 번째 릴레이를 붙이기까지 남은 주기 수 */
    int32_t card_held;    /* 리더에 대고 있던 카드 */
    int32_t pend_card;    /* 댔지만 아직 시작에 쓰지 않은 카드. 0은 없음 */
    int32_t pend_age;     /* 그 카드를 새로 댄 때부터 지난 주기 수 */
    bool reset_held;      /* 리셋 버튼이 눌려 있었다 */
    int32_t clock_min;    /* 현재 시각 */
    int32_t boot_age;     /* 전원이 켜진 뒤의 주기 수. 첫 주기가 1이다 */
    int32_t resume_gap;   /* 이어서 하는 한 대가 붙은 뒤 다른 한 대가 기다릴 남은 주기 수 */
    bool resume_b_first;  /* 이어서 하는 두 대 가운데 B가 먼저이다 */
} state_t;

/* 이번 주기에 카드로 일어난 일 */
typedef struct {
    int32_t now;             /* 시작에 쓸 수 있는 카드. 0은 없음 */
    bool unlock[CONN_COUNT]; /* 묶인 커넥터에 시작한 카드를 새로 댔다 */
    bool start[CONN_COUNT];  /* 카드로 시작했다. 예약 시간 밖이면 등록만 된다 */
    bool take[CONN_COUNT];   /* 예약이 버튼 없이 카드를 가져다 쓴다 */
} card_t;

/* 이번 주기에 커넥터가 시작하는 까닭 */
typedef struct {
    bool press;      /* 새로 누른 시작 버튼을 받아들였다 */
    bool auto_start; /* 예약으로 저절로 시작한다 */
    bool release;    /* 시작 시각을 기다리던 차의 예약을 껐다 */
    bool service;    /* 정비 모드에서 카드나 예약 없이 시작한다 */
} start_t;

/* 이번 주기의 우선 충전. 두 커넥터의 시작이 정해진 뒤에 정한다. */
typedef struct {
    bool take[CONN_COUNT]; /* 버튼으로 우선을 건다 */
    bool on[CONN_COUNT];   /* 우선이 걸린 것으로 본다. 예약과 태양광 설정이 없는 것과 같다 */
} prio_t;

/* 이번 주기의 집 전기. 두 커넥터가 함께 쓴다. */
typedef struct {
    int32_t limit_da;
    int32_t charger_da; /* 충전기 몫. 충전 전류와 시험 전류를 모두 이 안에서 준다 */
    int32_t room_da;    /* 집 여유. 충전기 몫에서 시험 전류를 뺀, 충전에 쓸 수 있는 전류 */
    bool unknown;  /* 정상값이 60초 넘게 없었다 */
    bool is_short; /* 집 전기가 모자라다 */
} home_t;

/* 이번 주기의 태양광. 두 커넥터가 함께 쓴다. */
typedef struct {
    int32_t spare_da;        /* 남는 전기. 차에 주는 전류는 빼지 않은 값 */
    int32_t need_two_da;     /* 태양광 모드인 두 대가 함께 충전하는 데 필요한 남는 전기 */
    bool active[CONN_COUNT]; /* 태양광 모드가 작동한다. 예약 시간 안이거나 우선이 걸리면 작동하지 않는다 */
    bool in_window[CONN_COUNT]; /* 예약 시간 안 */
} sun_t;

/* 전원이 들어올 때 이미 눌려 있던 시작 버튼과 리셋 버튼과 우선 충전 버튼과 시험 버튼은 새로 누른 것이 아니므로 참으로 둔다.
 * 집 전류의 정상값을 받은 적이 없고, 쉰 적도 전류를 낮춘 적도 없다. */
#define INITIAL_CONN { \
    .start_held = true, \
    .prio_held = true, \
    .test_held = true, \
    .drop_age = DROP_GRACE_STEPS + 1, \
    .car = CAR_NONE, \
    .rest_age1 = REST_WINDOW_STEPS + 1, \
    .rest_age2 = REST_WINDOW_STEPS + 1, \
    .hot_cap_da = HOT_CAP_NONE_DA \
}
#define INITIAL_STATE { \
    .c = { INITIAL_CONN, INITIAL_CONN }, \
    .bad_count = BAD_LIMIT_STEPS + 1, \
    .reset_held = true \
}
static const state_t INITIAL = INITIAL_STATE;
static state_t s = INITIAL_STATE;

/* limit을 넘긴 뒤에는 더 세지 않는다 (넘침 방지). */
static int32_t count_up(int32_t count, int32_t limit)
{
    return count > limit ? count : count + 1;
}

static int32_t count_down(int32_t count)
{
    return count > 0 ? count - 1 : 0;
}

static int32_t min_i32(int32_t a, int32_t b)
{
    return a < b ? a : b;
}

static int32_t max_i32(int32_t a, int32_t b)
{
    return a > b ? a : b;
}

static bool is_testing(const conn_t *c)
{
    return c->test_left > 0;
}

/* 시험이 진행 중이거나, 시험을 멈추거나 정비 모드에서 누른 정지 버튼이 아직 눌려 있어 충전을 미룬다. */
static bool test_hold(const conn_t *c)
{
    return is_testing(c) || c->stop_eat;
}

static bool can_charge(int32_t car)
{
    return car == CAR_NOT_READY || car == CAR_REQUEST;
}

/* 집 전기가 모자란 뒤의 기다림(10초나 5분)이 남아 있다. */
static bool home_wait(const conn_t *c)
{
    return c->hold_count > 0 || (c->long_rest && c->rest_age1 < LONG_REST_STEPS);
}

/* 다시 붙이기 전의 기다림이 남아 있다. 태양광을 기다리는 것도 든다. */
static bool rest_wait(const conn_t *c)
{
    return home_wait(c) || c->sun_hold > 0;
}

/* 시각이 설정된 예약 시각대 안인지. 시작 시각 정각은 안이고 끝 시각 정각은 밖이다.
 * 끝이 시작보다 작으면 자정을 넘기고, 같으면 예약 시간이 없다. */
static bool in_sched_time(const conn_in_t *me, int32_t clock_min)
{
    const bool after = clock_min >= me->sched_start_min;
    const bool before = clock_min < me->sched_end_min;

    return me->sched_start_min <= me->sched_end_min ? after && before : after || before;
}

/* update_resume 다음에 부른다. c는 이 커넥터의 이번 주기 값이다. */
static sched_t get_sched(const conn_in_t *me, const conn_t *c, int32_t clock_min)
{
    sched_t t;

    t.in_time = in_sched_time(me, clock_min);
    t.in_window = me->sched_on && (t.in_time || c->ext_left_min > 0);
    t.outside = me->sched_on && !t.in_window;
    t.upcoming = t.outside && me->sched_start_min != me->sched_end_min;
    return t;
}

/* from부터 to까지의 분. 자정을 넘으면 다음 날로 센다. */
static int32_t minutes_until(int32_t from, int32_t to)
{
    return (to - from + DAY_MIN) % DAY_MIN;
}

/* EVC-091, 093: 정전 직전의 기록에서 되살릴 것을 정한다. 전원이 켜진 뒤 첫 주기에만 부른다.
 * 예약의 시작 시각을 기다리던 차는 카드 등록만 되살려 다음 시작 시각을 기다리고, 그 사이 시작 시각이 지났으면 이어서 한다.
 * 두 우선이 함께 걸린 기록은 틀린 것이므로 어느 쪽도 되살리지 않는다. */
static boot_t get_boot(const ctrl_in_t *in, const conn_in_t *me, const saved_t *saved, bool other_prio)
{
    boot_t b;
    const int32_t cut_min = minutes_until(in->outage_min % DAY_MIN, in->clock_min);
    const bool charging = saved->lamp == LAMP_CHARGING;

    b.cut_in = me->sched_on && in->outage_min < OUTAGE_MAX_MIN && in_sched_time(me, cut_min);
    b.end_left_min = minutes_until(b.cut_in ? cut_min : in->clock_min, me->sched_end_min);
    b.reset = in->saved_ok != 0 && saved->need_reset;
    b.leak = b.reset && saved->fault == FAULT_LEAK;
    b.restore = in->saved_ok != 0 && saved->user >= 1 && saved->user <= CARD_MAX
             && (charging || saved->lamp == LAMP_WAITING) && me->car != CAR_NONE;
    b.owner = b.restore ? saved->user : 0;
    b.lock = b.restore && charging;
    b.prio = b.restore && saved->prio && !other_prio && !saved->need_reset;
    b.bound = b.restore && (charging || !me->sched_on || b.prio || b.cut_in);
    b.resume = b.restore && can_charge(me->car)
            && (!me->sched_on || b.prio || b.cut_in
                || (in_sched_time(me, in->clock_min) && !saved->need_reset && (charging || !me->stop)));
    return b;
}

/* EVC-096: 우선이 걸려 있던 쪽, 예약 끝이 먼저 오는 쪽, 예약이 있는 쪽, A의 순서로 먼저이다. */
static bool get_b_first(const conn_in_t in[CONN_COUNT])
{
    if (in[A].boot.prio || in[B].boot.prio) {
        return in[B].boot.prio;
    }
    return in[B].sched_on && (!in[A].sched_on || in[B].boot.end_left_min < in[A].boot.end_left_min);
}

/* EVC-093, 095: 늦춘 예약 끝까지 남은 분과 이어서 하기 전의 기다림. 다른 것보다 먼저 정한다. */
static void update_resume(const state_t *prev, const conn_in_t *me, int32_t clock_min, int i)
{
    const conn_t *p = &prev->c[i];
    conn_t *c = &s.c[i];
    const bool back = p->back_left > 0;

    if (me->boot.resume && me->boot.cut_in) {
        c->ext_left_min = me->boot.end_left_min;
    } else if (me->sched_on && (p->session || back)) {
        c->ext_left_min = max_i32(p->ext_left_min - minutes_until(prev->clock_min, clock_min), 0);
    } else {
        c->ext_left_min = 0;
    }
    c->resume_hold = (me->boot.restore || p->resume_due || back)
                  && (s.boot_age <= RESUME_STEPS || prev->resume_gap > 1);
}

/* EVC-065~068: 고장은 충전 중이 아니거나 차가 없어도 본다. 끊고 푸는 것은 update_output과 update_lock이 한다. */
static void update_fault(const conn_t *p, const conn_in_t *me, bool reset_press, conn_t *c)
{
    const bool cause = me->leak || me->temp_dc > FAULT_TEMP_DC;
    const bool fresh = cause && p->fault == NO_FAULT;
    const bool reset_ok = reset_press && p->need_reset && !cause;

    if (me->car == CAR_NONE || reset_ok) {
        c->fault_count = 0;
    } else if (me->boot.reset) {
        c->fault_count = FAULT_LIMIT;
    } else if (fresh) {
        c->fault_count = min_i32(p->fault_count + 1, FAULT_LIMIT);
    }
    c->need_reset = (fresh && c->fault_count == FAULT_LIMIT) || me->boot.reset || (p->need_reset && !reset_ok);

    if (cause) {
        c->fault_clear = FAULT_CLEAR_STEPS;
    } else {
        c->fault_clear = reset_ok ? 0 : count_down(p->fault_clear);
    }

    if (c->fault_clear == 0 && !c->need_reset) {
        c->fault = NO_FAULT;
    } else {
        /* 고장 표시가 켜진 동안 누설이 한 번이라도 있었으면 누설로 둔다. */
        c->fault = me->leak || p->fault == FAULT_LEAK || me->boot.leak ? FAULT_LEAK : FAULT_HEAT;
    }
}

/* EVC-028, 029, 040: 센서가 이상하면 마지막 정상값을 60초까지 쓴다. room_da와 is_short는 시험을 정한 뒤 update_test가 정한다. */
static home_t update_home(const ctrl_in_t *in)
{
    home_t home;
    const bool bad = in->home_load_da < 0 || in->home_load_da > HOME_LOAD_MAX_DA;

    if (!bad) {
        s.last_load_da = in->home_load_da;
    }
    s.bad_count = bad ? count_up(s.bad_count, BAD_LIMIT_STEPS) : 0;

    home.limit_da = in->home_limit_da < HOME_LIMIT_MIN_DA ? HOME_LIMIT_ALT_DA : in->home_limit_da;
    home.charger_da = home.limit_da - s.last_load_da;
    home.room_da = home.charger_da;
    home.unknown = s.bad_count > BAD_LIMIT_STEPS;
    home.is_short = home.unknown || home.room_da < MIN_OFFER_DA;
    return home;
}

/* EVC-202, 203, 209: 시험할지 정하고 시험 전류를 집 여유에서 뗀다. update_fault 다음, 충전에 관한 것보다 먼저 부른다.
 * 차와 카드와 예약과 옆 차는 보지 않는다. 몫이 두 시험에 모자라면 하던 시험이, 둘 다 하던(함께 누른) 것이면 A가 먼저이다. */
static void update_test(const state_t *prev, const conn_in_t in[CONN_COUNT], home_t *home)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_in_t *me = &in[i];
        const conn_t *p = &prev->c[i];
        conn_t *c = &s.c[i];
        /* A를 먼저 정하므로 B는 A의 이번 주기 값을 본다. */
        const bool other_first = i == A ? is_testing(&prev->c[B]) && !is_testing(p) : is_testing(&s.c[A]);
        const int32_t need_da = other_first ? 2 * MIN_OFFER_DA : MIN_OFFER_DA;
        const bool ok = me->service && !me->stop && c->fault == NO_FAULT && !home->unknown && home->charger_da >= need_da;
        const bool go = me->test_btn && !p->test_held && !p->charge_on && !is_testing(p);

        if (!ok) {
            c->test_left = 0;
        } else {
            c->test_left = go ? TEST_STEPS : count_down(p->test_left);
        }
        c->stop_eat = me->stop && (is_testing(p) || p->stop_eat || (me->service && !p->charge_on));
        c->test_held = me->test_btn;
        if (is_testing(c)) {
            home->room_da -= MIN_OFFER_DA;
        }
    }
    home->is_short = home->unknown || home->room_da < MIN_OFFER_DA;
}

static bool is_registered(int32_t card_id)
{
    return card_id >= 1 && card_id <= CARD_MAX;
}

/* 듣는 정지 버튼. 시작한 카드에 묶인 동안(정전 뒤 다시 묶는 주기도)의 정지 버튼은 없는 것과 같다.
 * 정비 충전은 누구나 멈출 수 있다. */
static bool stop_acts(const conn_t *p, const conn_in_t *me)
{
    return me->stop && (!p->guard || p->svc_on) && !me->boot.bound;
}

/* 통한 적 없는 손님의 신청을 정지 버튼으로 취소했다. 카드 등록도 지운다. update_test 다음에 부른다. */
static bool stop_cancels(const conn_t *p, const conn_in_t *me, const conn_t *c)
{
    return stop_acts(p, me) && p->session && !me->sched_on && !c->stop_eat && !p->svc_on;
}

/* EVC-043, 054~056. update_fault 다음에 부른다. 카드는 한 번 대면 한 번만 쓰고(같은 주기에 누른 두 버튼은 한 번으로 본다), 잠금을 푼 카드는 시작에 쓰지 않는다. */
static card_t update_card(const state_t *prev, const conn_in_t in[CONN_COUNT], int32_t card_id, int32_t clock_min)
{
    card_t card;
    const bool tap = is_registered(card_id) && card_id != prev->card_held;

    for (int i = 0; i < CONN_COUNT; i++) {
        card.unlock[i] = tap && prev->c[i].guard && card_id == prev->c[i].owner;
    }
    const bool arm = tap && !card.unlock[A] && !card.unlock[B];

    if (arm) {
        card.now = card_id;
    } else if (prev->pend_age >= CARD_STEPS || (tap && card_id == prev->pend_card)) {
        card.now = 0;
    } else {
        card.now = prev->pend_card;
    }

    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_in_t *me = &in[i];
        const conn_t *p = &prev->c[i];
        /* 다 찬 차는 예약 시각을 기다리도록 등록할 때만 받는다. */
        const bool car_ok = can_charge(me->car) || (me->car == CAR_FULL && get_sched(me, &s.c[i], clock_min).outside);

        card.start[i] = card.now != 0 && me->start && !p->start_held && !stop_acts(p, me)
                     && (p->owner == 0 || p->owner == card.now) && !p->session && !p->guard && car_ok;
    }

    /* EVC-043: 카드가 등록되지 않은 커넥터의 예약은 시작 버튼을 기다리던 카드를 가져다 쓴다. 두 예약이 함께이면 둘 다 쓴다.
     * 예약 시간 안의 첫 주기, 차가 준비되는 주기, 그 카드를 쓸 커넥터가 이쪽뿐일 때 새로 댄 주기에만 그렇게 한다. */
    for (int i = 0; i < CONN_COUNT; i++) {
        const int other = 1 - i;
        const conn_in_t *me = &in[i];
        const conn_t *p = &prev->c[i];
        const int32_t other_owner = prev->c[other].owner;
        const bool got_ready = me->car == CAR_REQUEST && p->car != CAR_REQUEST;
        const bool only_mine = arm && (in[other].car == CAR_NONE || (other_owner != 0 && card_id != other_owner));

        card.take[i] = get_sched(me, &s.c[i], clock_min).in_window && p->owner == 0 && !me->boot.restore && card.now != 0 && can_charge(me->car)
                    && !p->session && !p->guard && !p->sched_skip && !p->sched_miss
                    && !stop_acts(p, me) && s.c[i].fault == NO_FAULT && !card.start[other]
                    && (!p->sched_seen || got_ready || only_mine);
    }
    const bool used = card.start[A] || card.start[B] || card.take[A] || card.take[B];

    s.card_held = card_id;
    s.pend_card = used ? 0 : card.now;
    s.pend_age = s.pend_card == 0 || arm ? 0 : count_up(prev->pend_age, CARD_STEPS - 1);
    return card;
}

/* 이번 주기에 이 커넥터가 시작하는지. update_fault와 update_card 다음에 부른다. */
static start_t get_start(const state_t *prev, const conn_in_t *me, const card_t *card, int32_t clock_min, int i)
{
    const conn_t *p = &prev->c[i];
    const sched_t sched = get_sched(me, &s.c[i], clock_min);
    const bool unlock = card->unlock[i];
    const bool stop = stop_acts(p, me);
    const bool plugged = can_charge(me->car);
    start_t st;

    /* 새로 누른 시작 버튼. 신청이 있거나 묶여 있거나, 고장으로 풀렸을 뿐이거나, 리셋을 기다리다 예약 시작을 놓친
     * 등록된 차이거나, 정전 뒤 이어서 하기를 기다리다 카드로 멈춘 지 10분이 안 되었으면 카드를 다시 대지 않아도 된다. */
    st.press = me->start && !p->start_held && !stop && !unlock
            && (card->start[i] || p->session || p->guard || p->fault_keep || p->back_left > 0
                || (p->sched_miss && p->owner != 0));

    /* EVC-043: 카드가 등록된 차는 예약 시간 안의 첫 주기에 저절로 시작한다. 예약 시간 중간에 예약을 켠 때도 든다.
     * 이번 시각대에 주인이 멈췄거나 리셋을 기다리는(기다리다 놓친) 차는 아니다. */
    st.auto_start = card->take[i]
                 || (sched.in_window && p->owner != 0 && !p->sched_seen && !p->sched_skip && !p->session
                     && plugged && !stop && !unlock && !s.c[i].need_reset && !p->owner_bar && !p->sched_miss);

    /* EVC-061: 시작 시각을 기다리던 차의 예약을 끄면 바로 시작한다. 그 뒤는 시작 버튼으로 시작한 것과 같다.
     * 건너뛰기로 했거나 주인이 카드로 멈춘 차는 아니다. 예약 시간 안에서 끄면 끝낸다 (EVC-045). */
    st.release = p->sched_armed && !p->owner_stop && !me->sched_on && plugged && !stop && !unlock;

    /* EVC-210: 정비 모드에서는 보통의 시작으로 충전할 수 없을 때(카드가 없거나 예약 시간 밖)도 시작 버튼으로 시작한다. */
    st.service = me->service && me->start && !p->start_held && !stop && !unlock && plugged && !p->session
              && (sched.outside || !st.press);
    return st;
}

/* EVC-084, 085: 충전을 걸어 둔 차의 우선 충전 버튼을 새로 누르면 우선을 건다. 충전을 걸어 둔 차란 신청이 있거나
 * 이번 주기에 시작했거나, 카드가 등록된 채 예약 시각을 기다리는(건너뛰는) 차이다. 주인이 카드로 멈춘 차는 아니다.
 * 리셋을 기다리기 시작하는 주기에는 걸려 있던 우선을 풀고 새로 걸지도 않는다. update_fault 다음에 부른다. */
static prio_t get_prio(const state_t *prev, const conn_in_t in[CONN_COUNT], const card_t *card,
                       const start_t start[CONN_COUNT])
{
    prio_t prio;
    bool ask[CONN_COUNT];
    bool keep[CONN_COUNT]; /* 걸려 있던 우선이 고장으로 풀리지 않거나, 정전 전이나 카드로 멈추기 전의 우선을 되살린다 */

    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_in_t *me = &in[i];
        const conn_t *p = &prev->c[i];
        const conn_t *q = &prev->c[1 - i];
        const bool asleep = (p->sched_out || p->sched_skip) && p->owner != 0 && !p->owner_stop;
        const bool new_wait = s.c[i].need_reset && !p->need_reset;

        const bool back = p->back_prio && start[i].press && !q->prio && !q->back_prio;

        keep[i] = (p->prio || me->boot.prio || back) && !new_wait;
        ask[i] = !new_wait && me->prio_btn && !p->prio_held && can_charge(me->car) && !stop_acts(p, me) && !card->unlock[i]
              && (p->session || start[i].press || start[i].auto_start || asleep);
    }
    prio.take[A] = ask[A];
    prio.take[B] = ask[B] && !ask[A];
    prio.on[A] = prio.take[A] || (keep[A] && !prio.take[B]);
    prio.on[B] = prio.take[B] || (keep[B] && !prio.take[A]);
    return prio;
}

/* 신청과 기다림을 정한다. 릴레이는 두 커넥터의 신청이 모두 정해진 뒤에 정한다.
 * 번호는 A의 것이다. prev는 직전 주기의 값, i는 이 커넥터이다. */
static void update_session(const state_t *prev, const conn_in_t in[CONN_COUNT], const home_t *home,
                           const card_t *card, const start_t *st, const prio_t *prio, int32_t clock_min, int i)
{
    const int other = 1 - i;
    const conn_in_t *me = &in[i];
    const conn_t *p = &prev->c[i];
    conn_t *c = &s.c[i];
    const bool plugged = can_charge(me->car);
    const sched_t sched = get_sched(me, &s.c[i], clock_min);

    /* 이번 주기에 듣는 멈춤 */
    const bool unlock = card->unlock[i];
    const bool stop = stop_acts(p, me);
    const bool in_fault = c->fault != NO_FAULT;

    /* 시작. 우선 충전 버튼으로도 시작한다. 그때는 예약 시간 밖이어도 된다. */
    const bool start_press = st->press;
    const bool auto_start = st->auto_start;
    const bool start = start_press || auto_start || st->release || prio->take[i] || st->service;
    const bool prio_on = prio->on[i];
    const bool svc_go = st->service || (p->svc_on && me->service); /* 정비 충전에는 예약을 따지지 않는다 */
    const bool svc_stop = p->svc_on && !me->service;

    /* EVC-006, 007: 5초를 넘긴 과전류, 또는 두 대가 함께 충전 중이고 막 낮춘 것도 아닌데 집 한도를 넘긴 과전류 */
    const bool over = p->charge_on && me->meas_da > p->offer_da + OVER_MARGIN_DA;
    c->over_count = over ? count_up(p->over_count, OVER_LIMIT_STEPS) : 0;
    const bool home_over = over && prev->c[other].charge_on && p->drop_age >= DROP_GRACE_STEPS
                        && s.last_load_da + me->meas_da + in[other].meas_da > home->limit_da;
    const bool over_trip = c->over_count > OVER_LIMIT_STEPS || home_over;

    /* EVC-021, 051: 집 전기를 기다리는 시간과 고장 난 동안과 예약으로 시작한 신청은 세지 않는다.
     * 우선으로 시작한 신청이 예약 시간에 들어서거나, 정전된 사이에 시작 시각이 지난 것은 예약으로 시작한 것으로 본다. */
    c->auto_req = sched.in_window
               && (auto_start || (me->boot.resume && !me->boot.bound) || (p->session && (p->auto_req || (p->prio && !p->sched_seen))));
    const bool waiting = p->session && p->car == CAR_NOT_READY && !p->paused && !start_press && !c->auto_req
                      && !in_fault && !test_hold(p);
    c->wait_count = waiting ? count_up(p->wait_count, WAIT_LIMIT_STEPS) : 0;
    const bool wait_over = c->wait_count > WAIT_LIMIT_STEPS;

    /* 태양광이 모자라 한 번도 충전하지 못한 채 신청한 지 24시간이 지났다. 한 번이라도 충전한 신청은 카드에 묶여 있다(guard).
     * 시각은 분만 알 수 있으므로 되돌아간 것은 다음 날이 된 것으로 본다. */
    const int32_t session_min = min_i32(p->session_min + minutes_until(prev->clock_min, clock_min), DAY_MIN);
    const bool sun_expired = p->session && !p->guard && !p->svc_on && p->sun_hold > 0 && me->solar_on && !sched.in_window
                          && !prio_on && !start_press && session_min >= DAY_MIN;

    /* EVC-052: 등록되었거나 대 둔 카드가 있는 차가 시작 시각을 기다리는 동안 정지 버튼을 새로 누르거나
     * 시작 시각이 될 때 누르고 있으면 그 예약 시간 한 번을 건너뛴다. 정전된 사이에 시작 시각이 지나 이어서 하기를 기다릴 때도 그렇다.
     * 정비 충전을 멈추는 정지 버튼은 건너뛰기가 아니다. */
    const bool skip_press = stop && !p->prio && !p->svc_on && (p->owner != 0 || me->boot.restore || card->now != 0)
                         && ((sched.upcoming && !p->stop_held) || (sched.in_window && !p->sched_seen)
                             || (sched.in_window && p->resume_due && p->auto_req));
    /* EVC-003: 시험하거나 정비 모드에서 누른 정지 버튼은 기다리는 손님의 신청을 끝내지 않는다. */
    const bool stop_ends = stop && (!c->stop_eat || skip_press || p->svc_on);

    /* EVC-002~005, 007, 020, 022, 037, 044, 045, 060: 끝내는 조건이 시작보다 우선한다.
     * 단, 차가 멈춘 바로 그 주기에 새로 시작했으면 새 신청으로 받는다. 정전 뒤 이어서 하기를 기다리는 동안의 시작 버튼은 취소가 아니다. */
    const bool car_paused = p->charge_on && me->car == CAR_NOT_READY && !start_press;
    const bool rest_cancel = p->paused && start_press && !in_fault && !p->resume_hold;
    const bool sched_off = p->sched_on && !me->sched_on && !start && !prio_on && !svc_go;
    c->new_start = start && !p->session;
    c->session = (p->session || start || me->boot.resume)
              && plugged && !stop_ends && !unlock && !over_trip && !wait_over && !car_paused && !rest_cancel
              && (!sched.outside || prio_on || svc_go) && !sched_off && !sun_expired && !svc_stop;
    c->svc_on = c->session && (st->service || p->svc_on);
    c->session_min = c->session && p->session && !start_press ? session_min : 0;
    c->prio = c->session && prio_on;

    /* EVC-058: 등록은 차를 뽑을 때까지 남는다. 예약이 꺼진 때 통한 적 없는 신청을 정지 버튼으로 취소하거나
     * 태양광을 24시간 기다리기만 했으면 지운다. 그때는 고장으로 풀린 카드(fault_keep)도 지운다. */
    if (sun_expired) {
        c->fault_keep = false;
    }
    if (me->car == CAR_NONE || sun_expired || stop_cancels(p, me, c)) {
        c->owner = 0;
    } else if (me->boot.restore) {
        c->owner = me->boot.owner;
    } else if (card->start[i] || card->take[i]) {
        c->owner = card->now;
    }

    /* EVC-063, 064: 잠금만 푼 것은 멈춘 것이 아니다. */
    if (c->session) {
        /* 정비 충전은 손님이 다시 시작한 것이 아니므로 멈춘 것을 지우지 않는다. owner_bar와 sched_miss도 그렇다. */
        c->owner_stop = c->svc_on && p->owner_stop;
    } else {
        c->owner_stop = me->car != CAR_NONE && !card->start[i] && ((unlock && p->session) || p->owner_stop);
    }

    /* EVC-097, 098: 이어서 하기를 기다리다 카드로 멈춘 차는 10분 동안 시작 버튼만 누르면 다시 이어서 하기를 기다린다. */
    if (c->session || !plugged) {
        c->back_left = 0;
    } else {
        c->back_left = unlock && p->resume_due ? BACK_STEPS : count_down(p->back_left);
    }
    c->back_prio = c->back_left > 0 && ((unlock && p->prio) || p->back_prio);

    /* EVC-074, 076, 078, 079: 이번 예약 시각대에는 저절로 시작하지 않을 까닭. 예약을 껐다 켜도 남는다. */
    const bool idle = !c->session && me->car != CAR_NONE;
    const bool keep = idle || c->svc_on;
    c->owner_bar = keep && sched.in_time && ((idle && unlock && p->session) || p->owner_bar);
    c->sched_miss = keep && ((idle && sched.in_window && c->need_reset && !p->sched_seen && !p->sched_skip && !p->owner_bar)
                             || (sched.in_time && p->sched_miss));

    const bool skip_end = p->sched_seen && !sched.in_window;
    c->sched_skip = me->car != CAR_NONE
                 && (skip_press || (p->sched_skip && me->sched_on && !skip_end));

    /* EVC-046, 049: 정비 충전 중에 시작 시각이 되었으면 저절로 시작할 기회를 쓰지 않은 것으로 두어, 정비 충전이 끝난 뒤 예약으로 시작한다. */
    c->sched_seen = sched.in_window && me->car != CAR_NONE
                 && ((!c->svc_on && !p->svc_on) || c->ext_left_min > 0 || p->sched_skip || p->sched_seen || stop);
    c->sched_armed = sched.upcoming && !c->sched_skip && c->owner != 0 && !c->session;
    c->sched_out = sched.outside;

    /* EVC-026, 027 */
    if (!c->session) {
        c->hold_count = 0;
    } else {
        c->hold_count = home->is_short ? HOLD_STEPS : count_down(p->hold_count);
    }

    /* EVC-030~032: 여유가 모자라 쉰 것만 센다. 센서나 시험 때문이거나 옆 차에 밀려 쉰 것은 세지 않는다. */
    const bool rest_start = p->charge_on && home->is_short && me->car == CAR_REQUEST && !unlock && !over_trip;
    const bool lack_rest = rest_start && !home->unknown && home->charger_da < MIN_OFFER_DA;
    /* 옆이 충전 중일 때 새로 시작하면 5분을 채우지 않는다. */
    const bool new_beside = c->new_start && plugged
                         && prev->c[other].charge_on && in[other].car == CAR_REQUEST;
    if (me->car == CAR_NONE) {
        c->rest_age1 = REST_WINDOW_STEPS + 1;
        c->rest_age2 = REST_WINDOW_STEPS + 1;
        c->long_rest = false;
    } else {
        c->rest_age1 = count_up(p->rest_age1, REST_WINDOW_STEPS);
        c->rest_age2 = count_up(p->rest_age2, REST_WINDOW_STEPS);
        if (lack_rest) {
            c->long_rest = c->rest_age2 <= REST_WINDOW_STEPS;
            c->rest_age2 = c->rest_age1;
            c->rest_age1 = 0;
        } else if (new_beside) {
            c->long_rest = false;
        }
    }

    /* 다 찼던 차를 옆이 충전 중일 때 새로 시작하면 옆 차에 10분 양보한다. */
    c->was_full = me->car == CAR_FULL || (p->was_full && me->car != CAR_NONE);
    if (!c->session || p->charge_on) {
        c->yield_count = 0;
    } else if (new_beside && c->was_full) {
        c->yield_count = REFILL_STEPS - JOIN_STEPS;
    } else {
        c->yield_count = count_down(p->yield_count);
    }

    /* EVC-033, 034: 정전 뒤 이어서 하기를 기다리는 묶인 차도 쉬는 중이다. 집 전기가 모자라거나 고장이 나서 쉰다. 옆 차에 밀려 쉬는 것은 update_behind가, 태양광이 모자라 쉬는 것은 update_sun이 더한다. 다시 붙으면 update_output에서 지운다. */
    const bool trip_rest = p->charge_on && in_fault && me->car == CAR_REQUEST && !unlock && !over_trip;
    c->paused = c->session && (rest_start || trip_rest || (me->boot.resume && me->boot.bound) || p->back_left > 0 || p->paused);

    /* EVC-001, 053, 083 */
    c->start_held = me->start;
    c->prio_held = me->prio_btn;
    c->stop_held = me->stop;
    c->sched_on = me->sched_on;
    c->car = me->car;
}

static sun_t get_sun(const ctrl_in_t *in, const conn_in_t conn[CONN_COUNT], const prio_t *prio, const home_t *home)
{
    sun_t sun;

    sun.spare_da = in->solar_spare_da;
    sun.need_two_da = min_i32(2 * MIN_OFFER_DA, home->room_da);
    for (int i = 0; i < CONN_COUNT; i++) {
        sun.in_window[i] = get_sched(&conn[i], &s.c[i], in->clock_min).in_window;
        sun.active[i] = conn[i].solar_on && !sun.in_window[i] && !prio->on[i];
    }
    return sun;
}

/* 태양광 말고는 충전할 조건이 맞는 태양광 모드 커넥터이다. 옆 차에 양보하는 중인지는 보지 않는다. */
static bool sun_wants(const sun_t *sun, const home_t *home, int i)
{
    const conn_t *c = &s.c[i];

    return sun->active[i] && c->session && c->car == CAR_REQUEST && !home->is_short && !home_wait(c)
        && c->fault == NO_FAULT && !c->resume_hold && !test_hold(c);
}

/* 태양광이 모자라 충전할 수 없다. pair는 남는 전기를 옆과 나누어야 하는지이다.
 * 충전하던 중이면 사 온 전기를 보탤 시간을 다 쓴 뒤에만 그렇다. */
static bool sun_lacks(const conn_t *p, const sun_t *sun, bool pair, int i)
{
    return sun->active[i] && sun->spare_da < (pair ? sun->need_two_da : MIN_OFFER_DA)
        && (!p->charge_on || p->grid_use >= GRID_USE_STEPS);
}

/* EVC-033, 081: 두 커넥터의 신청이 모두 정해진 뒤, update_behind 다음, 릴레이를 정하기 전에 부른다.
 * 한 대만 충전할 수 있으면 혼자 충전하던 쪽이, 아니면 A가 충전하도록 B를 먼저 정한다. */
static void update_sun(const state_t *prev, const sun_t *sun, const home_t *home)
{
    const bool pair_b = sun_wants(sun, home, A) && (prev->c[A].charge_on || !prev->c[B].charge_on);
    const bool lack_b = sun_lacks(&prev->c[B], sun, pair_b, B);
    const bool pair_a = sun_wants(sun, home, B) && prev->c[B].charge_on && !lack_b;
    const bool lack[CONN_COUNT] = { sun_lacks(&prev->c[A], sun, pair_a, A), lack_b };

    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *p = &prev->c[i];
        conn_t *c = &s.c[i];

        if (!c->session || !sun->active[i]) {
            c->sun_hold = 0;
        } else {
            c->sun_hold = lack[i] ? SUN_HOLD_STEPS : count_down(p->sun_hold);
        }
        /* 충전하다가 태양광이 모자라 쉰다. 카드나 과전류로 끊기면 신청이 없다. */
        if (c->session && p->charge_on && lack[i] && c->car == CAR_REQUEST) {
            c->paused = true;
        }
    }
}

/* EVC-080: 릴레이가 정해진 뒤에 부른다. sun_split은 태양광 모드인 두 대가 나누는 때이다.
 * 정전 전에 얼마나 보탰는지 알 수 없으므로 이어받은 신청은 다 쓴 것으로 본다. */
static void update_grid_use(const conn_t *p, const conn_in_t *me, const sun_t *sun, bool sun_split, int i)
{
    conn_t *c = &s.c[i];
    const bool buying = c->charge_on && sun->active[i]
                     && sun->spare_da < (sun_split ? sun->need_two_da : MIN_OFFER_DA);

    if (!c->session) {
        c->grid_use = 0;
    } else if (me->boot.resume) {
        c->grid_use = GRID_USE_STEPS;
    } else {
        c->grid_use = buying ? min_i32(p->grid_use + 1, GRID_USE_STEPS) : p->grid_use;
    }
}

/* 태양광 몫. 6A보다 작으면 사 온 전기를 보태 6A이다. */
static int32_t sun_limit(const sun_t *sun, bool sun_split, int i)
{
    if (!sun->active[i]) {
        return SUN_LIMIT_NONE_DA;
    }
    return max_i32(MIN_OFFER_DA, sun_split ? sun->spare_da / 2 : sun->spare_da);
}

/* 양보를 빼고 보면 이 커넥터가 전기를 받을 차례이다. */
static bool is_ready(const conn_t *c, const home_t *home)
{
    return c->session && c->car == CAR_REQUEST && !home->is_short && !rest_wait(c)
        && c->fault == NO_FAULT && !c->resume_hold && !test_hold(c);
}

/* 옆 차를 쉬게 하고 충전할 차례인지. 옆을 밀어내는 것을 정할 때만 쓴다. 태양광은 옆과 나누지 않는다고 보고 정한다. */
static bool has_turn(const conn_t *p, const sun_t *sun, const home_t *home, int i)
{
    const conn_t *c = &s.c[i];
    const bool sun_ok = !sun->active[i] || (p->sun_hold <= 1 && !sun_lacks(p, sun, false, i));

    return c->session && c->car == CAR_REQUEST && !home->is_short && c->fault == NO_FAULT
        && c->yield_count == 0 && !home_wait(c) && !c->resume_hold && !test_hold(c) && sun_ok;
}

/* EVC-088: 집 여유가 적어 두 대에 제대로 나누어 줄 수 없으면 여유가 모자란 때처럼 쉰다.
 * 옆이 태양광으로 충전할 차례이면 보통 차가 쉬고(예약 시간 안이거나 우선이 걸린 차는 밀리지 않는다), 쉬는 동안 구름이
 * 지나가도(옆이 사 온 전기로 이어 가도) 계속 쉬어 릴레이가 자주 붙었다 떨어지지 않게 한다.
 * 옆에 우선이 걸려 있으면 옆이 케이블이나 온도 때문에 못 받는 나머지가 6A가 안 될 때 쉰다. */
static bool get_behind(const state_t *prev, const conn_in_t in[CONN_COUNT], const sun_t *sun, const home_t *home,
                       const prio_t *prio, int i)
{
    const int other = 1 - i;
    const conn_t *p = &prev->c[i];

    if (!s.c[i].session || !has_turn(&prev->c[other], sun, home, other)) {
        return false;
    }
    if (prio->on[other]) {
        const int32_t other_top = min_i32(in[other].cable_da, s.c[other].hot_lim_da);
        return home->room_da < PRIO_PAIR_DA && home->room_da - other_top < MIN_OFFER_DA;
    }
    return sun->active[other] && !sun->active[i] && !sun->in_window[i] && !prio->on[i]
        && home->room_da < 2 * MIN_OFFER_DA
        && (sun->spare_da >= MIN_OFFER_DA || (p->behind && prev->c[other].charge_on));
}

/* 두 커넥터의 밀림을 정한 뒤에 부른다 (hold_count를 바꾸므로). */
static void update_behind(const conn_t *p, bool behind, conn_t *c)
{
    c->behind = behind;
    if (behind) {
        c->hold_count = HOLD_STEPS;
        if (p->charge_on && c->car == CAR_REQUEST && c->fault == NO_FAULT) {
            c->paused = true;
        }
    }
}

/* EVC-041: 두 번째 릴레이를 붙이기까지 남은 주기. 전류를 낮춘 뒤에 우선을 새로 걸면 나누는 몫이 바뀌므로 1초를 새로 센다. */
static int32_t next_join_wait(const state_t *prev, bool both)
{
    const conn_t *a = &prev->c[A];
    const conn_t *b = &prev->c[B];

    if (!both || (a->charge_on && b->charge_on)) {
        return 0;
    }
    if (prev->both) {
        const bool new_prio = (s.c[A].prio && !a->prio) || (s.c[B].prio && !b->prio);
        return new_prio && prev->join_wait <= JOIN_STEPS ? JOIN_STEPS : count_down(prev->join_wait);
    }
    if (s.c[A].new_start && s.c[B].new_start) {
        return JOIN_START_STEPS;
    }
    return (a->paused || rest_wait(a)) && (b->paused || rest_wait(b)) ? JOIN_REST_STEPS : JOIN_STEPS;
}

/* EVC-072: 뜨거운지와 온도 상한을 정한다. 나누는 몫과 밀림을 정하기 전에 부른다. */
static void update_hot(const conn_t *p, const conn_in_t *me, conn_t *c)
{
    c->hot = me->temp_dc > HOT_ON_DC || (me->temp_dc >= HOT_OFF_DC && p->hot);

    if (!c->hot) {
        c->hot_lim_da = p->charge_on ? min_i32(p->hot_cap_da + RAMP_DA, HOT_CAP_NONE_DA) : HOT_CAP_NONE_DA;
    } else if (p->hot) {
        c->hot_lim_da = p->hot_cap_da;
    } else {
        c->hot_lim_da = p->charge_on ? max_i32(p->offer_da / 2, MIN_OFFER_DA) : HOT_CAP_NONE_DA;
    }
}

/* EVC-073: 이번 주기의 릴레이와 몫(room_da)이 정해진 뒤에 부른다. */
static void update_hot_cap(const conn_in_t *me, conn_t *c)
{
    if (me->car == CAR_NONE || (!c->hot && !c->charge_on)) {
        c->hot_cap_da = HOT_CAP_NONE_DA;
    } else if (c->hot && c->charge_on && c->hot_lim_da == HOT_CAP_NONE_DA) {
        /* 뜨거운 채로 새로 붙는다. */
        c->hot_cap_da = max_i32(min_i32(me->cable_da, c->room_da) / 2, MIN_OFFER_DA);
    } else {
        c->hot_cap_da = c->hot_lim_da;
    }
}

/* 둘로 나눌 때의 몫을 정한다. 우선이 없으면 똑같이 나누고 나머지 0.1A는 버린다. 가는 케이블과 적은 태양광 몫에 맞춘다.
 * 우선이 있으면 우선 쪽(lead)에 옆의 두 배 이상을 주고, 어느 쪽이든 상한 때문에 못 받는 것은 다른 쪽에 준다. */
static void split_room(const conn_in_t in[CONN_COUNT], const int32_t sun_da[CONN_COUNT], int32_t room_da,
                       int32_t share_da[CONN_COUNT])
{
    if (!s.c[A].prio && !s.c[B].prio) {
        share_da[A] = min_i32(min_i32(room_da / 2, min_i32(in[A].cable_da, in[B].cable_da)),
                              min_i32(sun_da[A], sun_da[B]));
        share_da[B] = share_da[A];
        return;
    }
    const int lead = s.c[A].prio ? A : B;
    const int other = 1 - lead;
    int32_t top[CONN_COUNT]; /* 저마다 받을 수 있는 상한 */

    for (int i = 0; i < CONN_COUNT; i++) {
        top[i] = min_i32(min_i32(in[i].cable_da, s.c[i].hot_lim_da), sun_da[i]);
    }
    share_da[lead] = min_i32(top[lead], room_da - min_i32(room_da / 3, top[other]));
    share_da[other] = min_i32(top[other], room_da - share_da[lead]);
}

/* 이번 주기에 오를 수 있는 데까지의 몫. 충전 중에 늘릴 때는 천천히 올린다. */
static int32_t climb(const conn_t *p, int32_t share_da)
{
    return p->charge_on ? min_i32(share_da, p->room_da + RAMP_DA) : share_da;
}

/* EVC-010~013, 019, 035, 036, 042: 릴레이와 전류를 정한다.
 * split은 둘로 나누는 때, share_da는 그때의 몫(아니면 집 여유와 자기 태양광 몫 가운데 작은 쪽)이다. */
static void update_output(const state_t *prev, const conn_in_t *me, bool relay, bool split,
                          const int32_t share_da[CONN_COUNT], int i)
{
    const int other = 1 - i;
    const conn_t *p = &prev->c[i];
    const conn_t *q = &prev->c[other];
    conn_t *c = &s.c[i];

    c->charge_on = relay;
    if (!relay) {
        c->room_da = 0;
        c->offer_da = 0;
        c->drop_age = DROP_GRACE_STEPS + 1;
        update_hot_cap(me, c);
        return;
    }
    c->paused = false;
    c->was_full = false;

    /* 줄일 때와 새로 붙일 때는 바로, 충전 중에 늘릴 때는 천천히. */
    int32_t room = climb(p, share_da[i]);
    if (split && s.c[other].prio) {
        /* 우선이 걸린 옆이 오르는 동안은 그 절반까지만 받는다. 6A 밑으로는 낮추지 않는다. */
        const int32_t lead_room = climb(q, share_da[other]);
        if (lead_room < share_da[other]) {
            room = min_i32(room, max_i32(lead_room / 2, MIN_OFFER_DA));
        }
    } else if (!(split && c->prio) && s.both && q->charge_on) {
        /* 우선이 없으면 낮은 쪽에서 같이 오른다. */
        room = min_i32(room, q->room_da + RAMP_DA);
    }
    /* 6A보다 낮게 받다가 혼자가 되면 6A까지는 바로 올린다. 이때 집 여유는 6A 이상이다. */
    if (!split && room < MIN_OFFER_DA) {
        room = MIN_OFFER_DA;
    }
    c->room_da = room;
    update_hot_cap(me, c);
    c->offer_da = min_i32(min_i32(me->cable_da, room), c->hot_cap_da);

    if (!p->charge_on) {
        c->drop_age = DROP_GRACE_STEPS + 1;
    } else {
        c->drop_age = c->offer_da < p->offer_da ? 0 : count_up(p->drop_age, DROP_GRACE_STEPS);
    }
}

/* EVC-059: 전기가 통하면 잠그고, 시작한 카드를 새로 대거나 고장이 나거나 차를 뽑아야 푼다.
 * EVC-071, 075, 077: 고장으로 풀렸을 뿐이면 신청이 사는 동안 묶여 있고, 등록된 카드는 차를 뽑을 때까지 유효하다.
 * 충전 중에 정전되었으면 전기가 들어온 첫 주기에 바로 잠근다. */
static void update_lock(const state_t *prev, const conn_in_t *me, const card_t *card, const start_t *st, int i)
{
    const conn_t *p = &prev->c[i];
    conn_t *c = &s.c[i];
    const bool plugged = c->car != CAR_NONE;
    const bool unlock = card->unlock[i];
    const bool svc_end = p->svc_on && !c->session && !p->guard; /* 정비 충전으로 잠근 것은 끝나면 푼다 */

    c->lock = plugged && !svc_end && (c->charge_on || ((p->lock || me->boot.lock) && !unlock && c->fault == NO_FAULT));
    if (c->session) {
        c->guard = (c->lock && !c->svc_on) || p->guard || me->boot.bound || (p->back_left > 0 && !st->service);
    } else {
        c->guard = c->lock;
    }
    c->fault_keep = plugged && !c->lock && !unlock && !stop_cancels(p, me, c)
                 && ((p->lock && p->guard) || me->boot.bound || c->fault_keep);
}

/* EVC-090, 092: 릴레이가 정해진 뒤에 부른다. 5분과 1분의 기다림은 이어서 하는 첫 번에만 있다. */
static void update_resume_due(const state_t *prev, const conn_in_t in[CONN_COUNT])
{
    bool joined = false; /* 이어서 하는 차가 붙었다 */

    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *p = &prev->c[i];
        conn_t *c = &s.c[i];

        joined = joined || (p->resume_due && c->charge_on);
        c->resume_due = c->session && !c->charge_on && (in[i].boot.resume || p->resume_due || p->back_left > 0);
    }
    s.resume_gap = joined ? RESUME_GAP_STEPS : count_down(prev->resume_gap);
}

/* EVC-014~018, 049, 062: 잠겨 있는 동안은 완료를 빼면 충전 중이나 기다리는 중으로만 표시한다. */
static int32_t lamp(const conn_t *c)
{
    if (c->car == CAR_FULL) {
        return LAMP_DONE;
    }
    if (!can_charge(c->car)) {
        return LAMP_DARK;
    }
    if (c->charge_on) {
        return LAMP_CHARGING;
    }
    return c->session || c->lock || c->sched_armed ? LAMP_WAITING : LAMP_PLUGGED;
}

/* EVC-057 */
static int32_t card_msg(int32_t card_id)
{
    if (card_id == 0) {
        return MSG_SILENT;
    }
    return is_registered(card_id) ? MSG_ACCEPTED : MSG_REJECTED;
}

void ctrl_init(void)
{
    s = INITIAL;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const state_t prev = s;
    conn_in_t conn[CONN_COUNT] = {
        { in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
          in->sched_on_a != 0, in->sched_start_a_min, in->sched_end_a_min,
          in->leak_a != 0, in->temp_a_dc, in->solar_on_a != 0, in->prio_btn_a != 0, in->test_btn_a != 0,
          in->service_key != 0, { 0 } },
        { in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
          in->sched_on_b != 0, in->sched_start_b_min, in->sched_end_b_min,
          in->leak_b != 0, in->temp_b_dc, in->solar_on_b != 0, in->prio_btn_b != 0, in->test_btn_b != 0,
          in->service_key != 0, { 0 } },
    };

    const bool reset_press = in->service_key != 0 && in->reset_btn != 0 && !prev.reset_held;

    s.reset_held = in->reset_btn != 0;
    s.clock_min = in->clock_min;
    s.boot_age = count_up(prev.boot_age, 2 * RESUME_STEPS);
    if (prev.boot_age == 0) {
        const saved_t saved[CONN_COUNT] = {
            { in->saved_lamp_a, in->saved_user_a, in->saved_prio_a != 0, in->saved_fault_a, in->saved_need_reset_a != 0 },
            { in->saved_lamp_b, in->saved_user_b, in->saved_prio_b != 0, in->saved_fault_b, in->saved_need_reset_b != 0 },
        };
        conn[A].boot = get_boot(in, &conn[A], &saved[A], saved[B].prio);
        conn[B].boot = get_boot(in, &conn[B], &saved[B], saved[A].prio);
        s.resume_b_first = get_b_first(conn);
    }
    update_resume(&prev, &conn[A], in->clock_min, A);
    update_resume(&prev, &conn[B], in->clock_min, B);
    update_fault(&prev.c[A], &conn[A], reset_press, &s.c[A]);
    update_fault(&prev.c[B], &conn[B], reset_press, &s.c[B]);
    home_t home = update_home(in);
    update_test(&prev, conn, &home);
    const card_t card = update_card(&prev, conn, in->card_id, in->clock_min);
    const start_t start[CONN_COUNT] = {
        get_start(&prev, &conn[A], &card, in->clock_min, A),
        get_start(&prev, &conn[B], &card, in->clock_min, B),
    };
    const prio_t prio = get_prio(&prev, conn, &card, start);
    const sun_t sun = get_sun(in, conn, &prio, &home);

    for (int i = 0; i < CONN_COUNT; i++) {
        update_session(&prev, conn, &home, &card, &start[i], &prio, in->clock_min, i);
        update_hot(&prev.c[i], &conn[i], &s.c[i]);
    }
    const bool behind_a = get_behind(&prev, conn, &sun, &home, &prio, A);
    const bool behind_b = get_behind(&prev, conn, &sun, &home, &prio, B);
    update_behind(&prev.c[A], behind_a, &s.c[A]);
    update_behind(&prev.c[B], behind_b, &s.c[B]);
    update_sun(&prev, &sun, &home);

    /* 양보하는 쪽은 옆이 전기를 받을 수 있는 동안만 기다린다. 옆이 끝나면 바로 붙는다. */
    const bool can_a = is_ready(&s.c[A], &home);
    const bool can_b = is_ready(&s.c[B], &home);
    const bool ready_a = can_a && !(can_b && s.c[A].yield_count > 0);
    const bool ready_b = can_b && !(can_a && s.c[B].yield_count > 0);
    s.both = ready_a && ready_b;
    s.join_wait = next_join_wait(&prev, s.both);

    /* 둘 다 받을 차례이면 이미 붙어 있던 쪽이 먼저이고, 둘 다 끊겨 있었으면 A가 먼저이다.
     * 정전 뒤 둘 다 아직 이어서 하지 못했으면 켜질 때 정한 순서대로이다. */
    const bool b_first = s.resume_b_first && prev.c[A].resume_due && prev.c[B].resume_due;
    const bool any_order = !s.both || s.join_wait == 0;
    const bool relay_a = ready_a && (any_order || prev.c[A].charge_on || (!prev.c[B].charge_on && !b_first));
    const bool relay_b = ready_b && (any_order || prev.c[B].charge_on || (!prev.c[A].charge_on && b_first));

    /* 두 번째를 붙이기 1초 전부터 나눈다. */
    const bool split = s.both && s.join_wait <= JOIN_STEPS;
    const bool sun_split = split && sun.active[A] && sun.active[B];
    const int32_t sun_da[CONN_COUNT] = { sun_limit(&sun, sun_split, A), sun_limit(&sun, sun_split, B) };
    int32_t share_da[CONN_COUNT] = { min_i32(home.room_da, sun_da[A]), min_i32(home.room_da, sun_da[B]) };
    if (split) {
        split_room(conn, sun_da, home.room_da, share_da);
    }
    update_output(&prev, &conn[A], relay_a, split, share_da, A);
    update_output(&prev, &conn[B], relay_b, split, share_da, B);
    update_resume_due(&prev, conn);
    update_grid_use(&prev.c[A], &conn[A], &sun, sun_split, A);
    update_grid_use(&prev.c[B], &conn[B], &sun, sun_split, B);
    update_lock(&prev, &conn[A], &card, &start[A], A);
    update_lock(&prev, &conn[B], &card, &start[B], B);

    out->relay_a = s.c[A].charge_on || is_testing(&s.c[A]) ? 1 : 0;
    out->offer_a_da = is_testing(&s.c[A]) ? MIN_OFFER_DA : s.c[A].offer_da;
    out->lamp_a = lamp(&s.c[A]);
    out->relay_b = s.c[B].charge_on || is_testing(&s.c[B]) ? 1 : 0;
    out->offer_b_da = is_testing(&s.c[B]) ? MIN_OFFER_DA : s.c[B].offer_da;
    out->lamp_b = lamp(&s.c[B]);
    out->card_msg = card_msg(in->card_id);
    out->lock_a = s.c[A].lock ? 1 : 0;
    out->user_a = s.c[A].owner;
    out->lock_b = s.c[B].lock ? 1 : 0;
    out->user_b = s.c[B].owner;
    out->fault_a = s.c[A].fault;
    out->need_reset_a = s.c[A].need_reset ? 1 : 0;
    out->fault_b = s.c[B].fault;
    out->need_reset_b = s.c[B].need_reset ? 1 : 0;
    out->prio_a = s.c[A].prio ? 1 : 0;
    out->prio_b = s.c[B].prio ? 1 : 0;
    out->service_on = in->service_key != 0 ? 1 : 0;
    out->test_on_a = is_testing(&s.c[A]) ? 1 : 0;
    out->test_on_b = is_testing(&s.c[B]) ? 1 : 0;
}
