/* 전기차 충전기 제어기 (커넥터 A, B 두 개).
 * 요구사항: spec/docs/specs/CHG.md, 이름과 계산 순서: spec/docs/dictionary.md.
 * 주석의 CHG-nnn과 D-nnn은 그 문서와 spec/decisions.yaml의 번호이다.
 * 두 커넥터의 규칙은 같다. 다만 둘이 같은 주기에 붙을 수 있게 되면 B만 늦추고(CHG-039),
 * 함께 걸린 카드를 같은 주기에 둘 다 쓰려 하면 A를 고른다(CHG-023).
 * '신고 3-n', '신고 4-n'은 요청 3, 요청 4 뒤에 받은 사용자 신고이다(bugs/3.md, bugs/4.md).
 * '신고 5-1'은 요청 5 뒤의 신고(bugs/5.md)이다: 시작한 사람이 멈춘 충전은 카드를 다시 대지 않으면
 * 시작 버튼을 눌러도 다시 시작하지 않는다(CHG-076).
 * '신고 7-1'(bugs/7.md): 태양광을 기다리기만 한 차의 24시간은 호출 수가 아니라 시계로 잰다(CHG-084, 085를 고침).
 * 태양광 모드(요청 7)는 CHG-078~085이다. 예약 시간 안에서는 태양광 모드가 켜져 있어도 보통 차로 다룬다.
 * 둘 다 태양광 모드인데 남는 전기가 한 대 몫뿐이면 A가 먼저이다(CHG-083).
 * 우선 충전(요청 8)은 CHG-086~093이다. 우선은 한 번에 한 커넥터에만 걸리고, 걸린 동안에는 예약과
 * 태양광 모드가 없는 것으로 본다. 두 우선 버튼을 같은 주기에 누르면 A에만 건다.
 * 정전 뒤 이어서 충전하기(요청 9)는 CHG-094~101이다. 첫 호출에서만 saved_로 시작하는 입력을 읽어
 * 이어받고, 전원이 들어온 지 5분에 한 대, 그 1분 뒤에 다른 한 대를 시작한다.
 * 정비 모드(요청 10)는 CHG-102~115이다. 시험은 충전과 따로 다룬다. conn_t의 relay와 offer_da는 충전만
 * 뜻하고, 시험 전류는 출력에서 합친다(CHG-106, 107). 리셋 버튼은 정비 모드에서만 듣는다. */
#include "controller.h"

#include <stdbool.h>

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_WANTS = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
enum { CARD_MSG_NONE = 0, CARD_MSG_ACCEPTED = 1, CARD_MSG_REJECTED = 2 };
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_HEAT = 2 };
enum { CONN_A = 0, CONN_B = 1, CONN_COUNT = 2 };

#define OVER_MARGIN_DA   10   /* 내준 전류보다 1.0A 넘게 많으면 과전류 */
#define OVER_TRIP_STEPS  51   /* 5.0초(50주기)를 넘긴 첫 주기 */
#define WAIT_OVER_STEPS  601  /* 60.0초(600주기)를 넘긴 첫 주기 */
#define MIN_OFFER_DA     60   /* 차가 제대로 충전할 수 있는 최소 전류 6A */
#define MAX_OFFER_DA     320
#define RISE_DA          1    /* 한 주기에 올리는 전류. 0.1A/100ms = 1.0A/초 */
#define HOME_LOAD_MAX_DA 1000 /* 이 값을 넘거나 음수이면 집 전류 센서 이상 */
#define BAD_OVER_STEPS   601  /* 센서 이상이 60.0초(600주기)를 넘긴 첫 주기 */
#define HOME_LIMIT_MIN_DA     100  /* 집 한도가 이 값보다 작으면 잘못된 입력 */
#define HOME_LIMIT_DEFAULT_DA 200  /* 그때 대신 쓰는 한도 */
#define ROOM_BACK_STEPS   100   /* 여유가 10초 이어지면 다시 붙임 */
#define LONG_REST_STEPS   3000  /* 5분 */
#define REST_WINDOW_STEPS 36000 /* 1시간 */
#define REST_AGE_NONE     (REST_WINDOW_STEPS + 1)  /* 1시간이 지났거나 쉰 적 없음 */
#define JOIN_STEPS        10    /* 충전 중인 차 옆에 붙일 때 1초 */
#define JOIN_RESUME_STEPS 100   /* 함께 이어 갈 때 B를 10초 늦춤 */
#define JOIN_PRESS_STEPS  300   /* 두 시작 버튼을 동시에 누르면 B를 30초 늦춤 */
#define REFILL_STEPS      6000  /* 다 찼던 차를 충전 중인 차 옆에 붙일 때 10분 (신고 3-2) */
#define CARD_NONE         0
#define CARD_MAX          50    /* 등록된 카드는 1~50 */
#define CARD_AGE_OVER     6001  /* 카드를 댄 뒤 10분(6000주기)을 넘긴 첫 주기. 댄 적이 없어도 이 값 */
#define TEMP_FAULT_DC     900   /* 90.0도를 넘으면 과열 고장 */
#define TEMP_HOT_DC       800   /* 80.0도를 넘으면 전류를 절반으로 */
#define TEMP_COOL_DC      750   /* 75.0도보다 낮으면 되돌림 */
#define FAULT_CLEAR_STEPS 601   /* 원인이 없어진 첫 주기가 600, 그 1분(600주기) 뒤 0 */
#define FAULT_LATCH_COUNT 3     /* 같은 차를 충전하는 중 세 번째 고장이면 사람의 리셋을 기다림 */
#define JOIN_RESUME_ROOM_DA 120 /* 10초를 늦추는 것은 여유가 12A 이상일 때만 */
#define PAIR_DA           120   /* 두 대가 6A씩 받는 데 필요한 12A */
#define SUN_BACK_STEPS    600   /* 태양광이나 12A의 여유가 60초 이어지면 붙임 */
#define PRIO_PAIR_DA      180   /* 우선 쪽에 두 배를 주어도 옆 차가 6A를 받는 18A */
#define SPARE_BACK_STEPS  100   /* 우선 쪽 옆에서 쉬던 차는 남는 것이 10초 이어지면 붙임 */
#define BRIDGE_OVER_STEPS 6001  /* 사 온 전기를 보탠 시간이 10분(6000주기)을 넘긴 첫 주기 */
#define CARD_DAY_OVER     864001 /* 카드를 댄 뒤 24시간(864000주기)을 넘긴 첫 주기. 시계가 멈춰 있을 때만 쓴다 */
#define HOLD_STEPS        3000  /* 정전 뒤 이어서 하기 전에 기다리는 5분 */
#define UP_OVER_STEPS     3001  /* 첫 호출에서 5분이 지난 호출 */
#define GAP_STEPS         600   /* 정전 뒤 두 대를 이어서 할 때의 1분 간격 */
#define TEST_STEPS        1200  /* 시험 전류를 내보내는 2분 */
#define TEST_DA           60    /* 시험 전류 6A */
#define SIDE_BACK_STEPS   100   /* 시험 때문에 쉬던 차는 시험 옆에 6A가 남는 것이 10초 이어지면 붙임 */
#define WEEK_MIN          10080 /* outage_min(10000 이하)을 빼도 음수가 되지 않게 더하는 7일 */
#define DAY_MIN           1440  /* 하루의 분. 카드를 댄 뒤 시계로 24시간이 됨. 댄 적이 없어도 이 값 */

/* 커넥터 하나의 상태. 주기 사이에 남는 값 */
typedef struct {
    bool request;          /* 받아들인 시작 요청이 살아 있음 */
    bool finished;         /* 다 차서 끝났음 (완료 표시) */
    bool start_seen;       /* 시작 버튼이 눌려 있었음 */
    bool resting;          /* 집의 여유나 태양광이 모자라거나, 옆 차에 비켜 주거나, 고장이 나서 쉬는 중 (시간 제한 없음) */
    bool long_rest;        /* 이번 쉼이 1시간 안의 세 번째 이상 */
    bool relay;
    int32_t base_da;       /* 온도 때문에 낮추기 전의 전류 */
    int32_t heat_cap_da;   /* 온도 때문에 정한 한계. MAX_OFFER_DA이면 낮추지 않음 */
    int32_t offer_da;      /* 차에 알려 주는 전류. 위의 둘 가운데 작은 값 */
    int32_t over_count;    /* 과전류가 이어진 주기 수 */
    int32_t obeyed_da;     /* 차가 마지막으로 지킨 전류. 넘겨 쓰는 동안에는 줄이지 않는다 */
    int32_t wait_count;    /* 시작을 받은 뒤 차를 기다린 주기 수 */
    int32_t join_left;     /* 다른 커넥터 때문에 늦춰 붙일 때 남은 주기 수. 0이면 아님 */
    bool was_full;         /* 다 찼다고 한 뒤 차가 빠지지도, 다시 전기가 통하지도 않았음 */
    int32_t refill_left;   /* 다 찼던 차가 다시 시작해 옆 차를 기다릴 남은 주기 수. 0이면 아님 */
    int32_t rest_age;      /* 횟수에 넣는 가장 최근 쉼을 시작한 뒤 지난 주기 수 */
    int32_t prev_rest_age; /* 그 앞의 쉼을 시작한 뒤 지난 주기 수 */
    bool window;           /* 예약이 켜져 있고 지금이 예약 시간 안 */
    bool skip;             /* 이번(시간 밖이면 다음) 예약 시간에는 저절로 시작하지 않음 */
    bool charged;          /* 이번 예약 시간에 꽂혀 있는 차에 전기가 통한 적이 있음 */
    bool awaiting;         /* 예약 시간 밖에서 예약 시각을 기다리는 중 (신고 4-1) */
    bool lock;
    int32_t user;          /* 인증된 카드. 두 커넥터가 같으면 어느 쪽에 쓸지 아직 정하지 않은 것 */
    bool need_tap;         /* 주인이 충전을 멈추거나 카드로 잠금을 푼 뒤 아직 다시 시작하지 않음 (신고 5-1) */
    bool began;            /* 지금 살아 있는 요청으로 전기가 통한 적이 있음. 고장으로 잠금이 풀려도 남는다 */
    int32_t card_age;      /* 인증된 카드를 마지막으로 댄 뒤 지난 주기 수. 그 카드로 충전을 멈추면
                            * 대지 않은 것으로 되돌린다 */
    int32_t card_day;      /* 인증된 카드를 마지막으로 댄 뒤 지난 주기 수. 충전을 멈추어도 그대로 센다 */
    int32_t card_min;      /* 인증된 카드를 마지막으로 댄 뒤 시계(clock_min)로 지난 분. DAY_MIN에서 멈춘다 */
    bool served;           /* 지금 인증된 카드로 전기가 통한 적이 있음. 요청이 끝나도 남는다 */
    int32_t bridge;        /* 지금 요청으로 충전하며 사 온 전기를 보탠 주기를 모두 합친 수 */
    bool armed;            /* 카드를 대고 시작까지 눌렀거나 충전을 시작함. 차를 뽑을 때까지 인증이 남음 */
    int32_t sched_start_min; /* 직전 주기의 예약 시각. 바뀌었는지 가려낸다 */
    int32_t sched_end_min;
    int32_t fault;         /* 고장 표시. FAULT_NONE이 아니면 전기를 끊고 잠금을 푼다 */
    int32_t fault_left;    /* 원인이 없어진 뒤 고장을 끝낼 때까지 남은 주기 수 */
    int32_t fault_count;   /* 지금 꽂힌 차를 충전하는 중에 고장이 새로 난 횟수 */
    bool need_reset;       /* 사람의 리셋을 기다림. 차를 뽑아도 남는다 */
    bool prio;             /* 우선 충전이 걸려 있음. 시작 요청이 살아 있을 때만 참 */
    bool prio_seen;        /* 우선 버튼이 눌려 있었음 */
    bool hot;              /* 80도를 넘은 뒤 아직 75도 밑으로 식지 않음 */
    bool same_car;         /* 정전 직전의 것을 이어받은 차가 그대로 꽂혀 있음. 충전을 끝내도 남는다 */
    bool resume;           /* 정전 뒤 이어서 할 차례. 5분과 1분을 지킨다. 처음 통한 주기까지 참 */
    int32_t grace_min;     /* 정전된 시간만큼 늘린 예약 끝까지 남은 분. 0이면 늘린 것이 없음 */
    int32_t test_left;     /* 시험이 끝날 때까지 남은 주기 수. 0이면 시험 중이 아님 */
    bool test_seen;        /* 시험 버튼이 눌려 있었음 */
    bool test_stop;        /* 시험을 끝낸 정지 버튼을 아직 누르고 있음. 충전과 예약에는 뜻이 없다 */
    bool work;             /* 시험한 뒤 정비 열쇠를 되돌리지 않아 충전을 시작하지 않음 */
    bool pause;            /* 옆 커넥터의 시험 때문에 충전을 쉬는 중 */
} conn_t;

/* 커넥터 하나의 이번 주기 입력과 중간 값 */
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
    int32_t saved_lamp;  /* 정전 직전의 기록. saved_ok가 0이면 모두 0으로 둔다 */
    int32_t saved_user;
    bool saved_prio;
    int32_t saved_fault;
    bool saved_need_reset;
    bool test_btn;
    bool test_wait;  /* 이 커넥터나 옆 커넥터의 시험 때문에 충전할 수 없음 */
    bool back;       /* 전원이 들어온 첫 주기에 정전 직전의 충전이나 기다림을 이어받음 */
    bool same_window; /* 이어받는 첫 주기이고, 정전이 시작될 때와 지금이 같은 예약 시간임 */
    bool latch_miss; /* 리셋을 기다리는 사이에 예약 시작 시각이 지나감 */
    bool hold;       /* 정전 뒤 5분을 기다림 */
    bool prio_tap;   /* 받아들이는 우선 버튼 */
    bool urgent;     /* 우선으로 다룸 */
    bool sun_on;     /* 태양광으로 제한함. 태양광 모드이고 예약 시간 안도 우선도 아님 */
    bool closed;     /* 예약이 켜져 있는데 예약 시간 밖 */
    bool shut;       /* 예약 때문에 충전할 수 없음. 예약 시간 밖이고 우선도 아님 */
    bool owner_here; /* 인증되어 있던 카드를 대고 있음 */
    bool release;    /* 인증된 카드를 새로 대어 충전과 잠금을 끝냄 */
    bool grant;      /* 새 카드를 인증함 */
    bool stop_ok;    /* 받아들이는 정지. 충전을 시작했거나 고장이면 인증된 카드를 대고 있어야 한다 */
    bool owner_stop; /* 주인이 충전을 멈춤 */
    bool press;      /* 시작을 새로 누름 */
    bool cancel;     /* 고장이 아닌데 쉬는 중 시작 버튼을 새로 눌러 취소함. 누가 눌러도 된다 */
    bool withdrawn;  /* 충전 중 차가 요구를 거둠 */
    bool over_trip;  /* 과전류 지속 */
    bool able;       /* 태양광과 옆 커넥터를 따지지 않으면 충전할 수 있음 */
    bool sun_own;    /* 사 온 전기로 이어 갈 수 있음 */
    bool ready;      /* 옆 커넥터를 따지지 않으면 충전할 수 있음 */
    bool can;        /* 붙일 차례만 남기고 충전할 수 있음 */
} cycle_t;

/* 두 커넥터가 함께 쓰는 집 전류 상태 */
typedef struct {
    int32_t limit_da;     /* 실제로 지키는 집 한도 */
    int32_t last_load_da; /* 집의 다른 전류의 마지막 정상값 */
    int32_t bad_count;    /* 집 전류 센서가 이상한 주기 수 */
    int32_t room_count;   /* 여유가 6A 이상으로 이어진 주기 수 */
    int32_t wide_count;   /* 여유가 12A 이상으로 이어진 주기 수 */
    int32_t spare_count;  /* 우선 쪽의 옆 차도 충전할 만큼 남는 것이 이어진 주기 수 */
    int32_t side_count;   /* 시험 중에 시험 전류를 빼고도 6A 이상 남는 것이 이어진 주기 수 */
} home_t;

/* 두 커넥터가 함께 쓰는 태양광 상태 */
typedef struct {
    int32_t spare_da;     /* 태양광에서 남는 전기 */
    int32_t pair_need_da; /* 태양광 모드인 두 대가 함께 쓰는 데 필요한 남는 전기 */
    int32_t sun_count;    /* 남는 전기가 6A 이상으로 이어진 주기 수 */
    int32_t pair_count;   /* 남는 전기가 두 대에 충분하게 이어진 주기 수 */
} sun_t;

/* 두 커넥터가 함께 쓰는 카드 리더 상태 */
typedef struct {
    int32_t seen;  /* 직전 주기에 대고 있던 카드 */
    int32_t msg;
} reader_t;

/* 두 커넥터가 함께 쓰는, 전원이 들어온 뒤의 시간. ctrl_step이 끝날 때 바꾼다 */
typedef struct {
    int32_t up_count;  /* 이번 주기 전까지 ctrl_step이 불린 횟수. 0이면 첫 주기. UP_OVER_STEPS에서 멈춘다 */
    int32_t gap_left;  /* 정전 뒤 한 대가 이어서 시작한 때부터 1분에서 남은 주기 수 */
} power_t;

static conn_t conns[CONN_COUNT];
static power_t power;
static home_t home;
static sun_t sun;
static reader_t reader;
static int32_t clock_seen;  /* 직전 주기의 시각 */
static bool reset_seen;  /* 직전 주기에 리셋 버튼이 눌려 있었음 */

static int32_t min_i32(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

static int32_t max_i32(int32_t a, int32_t b)
{
    return (a > b) ? a : b;
}

static int32_t count_up(int32_t count, int32_t limit)
{
    return (count < limit) ? count + 1 : limit;
}

void ctrl_init(void)
{
    /* CHG-029: 켤 때 이미 눌려 있던 시작 버튼은 새로 누른 것으로 보지 않는다. */
    const conn_t first = {
        .start_seen = true,
        .prio_seen = true,
        .test_seen = true,
        .rest_age = REST_AGE_NONE,
        .prev_rest_age = REST_AGE_NONE,
        .card_age = CARD_AGE_OVER,
        .card_day = CARD_DAY_OVER,
        .card_min = DAY_MIN,
        .heat_cap_da = MAX_OFFER_DA,
    };
    conns[CONN_A] = first;
    conns[CONN_B] = first;

    home.limit_da = HOME_LIMIT_DEFAULT_DA;
    home.last_load_da = 0;
    home.bad_count = BAD_OVER_STEPS;  /* 정상값을 받기 전에는 여유가 없는 것으로 본다 */
    home.room_count = 0;
    home.wide_count = 0;
    home.spare_count = 0;
    home.side_count = 0;
    sun = (sun_t){0};
    power = (power_t){0};

    reader.seen = CARD_NONE;
    reader.msg = CARD_MSG_NONE;
    reset_seen = true;
    clock_seen = 0;  /* 카드를 대기 전에는 쓰이지 않는다 */
}

/* CHG-034~037, 045, 078. 두 차가 합쳐서 쓸 수 있는 집의 여유를 돌려준다. */
static int32_t update_home(const ctrl_in_t *in)
{
    const bool sensor_ok = in->home_load_da >= 0 && in->home_load_da <= HOME_LOAD_MAX_DA;

    home.limit_da = (in->home_limit_da < HOME_LIMIT_MIN_DA)
                    ? HOME_LIMIT_DEFAULT_DA : in->home_limit_da;
    if (sensor_ok) {
        home.last_load_da = in->home_load_da;
        home.bad_count = 0;
    } else {
        home.bad_count = count_up(home.bad_count, BAD_OVER_STEPS);
    }

    const int32_t room_da = (home.bad_count < BAD_OVER_STEPS)
                            ? home.limit_da - home.last_load_da : 0;
    if (sensor_ok && room_da >= MIN_OFFER_DA) {
        home.room_count = count_up(home.room_count, ROOM_BACK_STEPS);
    } else {
        home.room_count = 0;
    }
    home.wide_count = (sensor_ok && room_da >= PAIR_DA)
                      ? count_up(home.wide_count, SUN_BACK_STEPS) : 0;
    return room_da;
}

/* CHG-078. 태양광 모드가 꺼져 있을 때도 센다. */
static void update_sun(int32_t spare_da, int32_t room_da)
{
    sun.spare_da = spare_da;
    sun.pair_need_da = min_i32(PAIR_DA, room_da);
    sun.sun_count = (spare_da >= MIN_OFFER_DA) ? count_up(sun.sun_count, SUN_BACK_STEPS) : 0;
    sun.pair_count = (room_da >= MIN_OFFER_DA && spare_da >= sun.pair_need_da)
                     ? count_up(sun.pair_count, SUN_BACK_STEPS) : 0;
}

/* 정전 직전의 것을 이어받을지(CHG-057, 094). 정전된 동안 차가 바뀌었는지는 알 수 없어 꽂혀 있으면
 * 같은 차로 본다. 두 커넥터의 카드가 같으면 어느 쪽에 쓸지 정하지 않은 것이라 이어받지 않는다. */
static bool is_back(const cycle_t *now, int32_t other_saved_user)
{
    return power.up_count == 0
           && (now->saved_lamp == LAMP_CHARGING || now->saved_lamp == LAMP_WAITING)
           && now->saved_user != CARD_NONE && now->saved_user != other_saved_user
           && now->car != CAR_NONE;
}

/* CHG-068~071, 073. 고장은 원인이 보인 그 주기에 나고, 원인이 없는 채로 1분이 이어지거나 사람이
 * 정비 모드에서 리셋해야 끝난다. 횟수는 전기가 통하던 중에 새로 난 것만 세고, 차를 뽑으면 0으로 한다. */
static void update_fault(conn_t *c, const conn_t *prev, const cycle_t *now, bool reset_pressed)
{
    const bool overheated = now->temp_dc > TEMP_FAULT_DC;
    const bool hazard = now->leak || overheated;
    const bool reset_ok = prev->need_reset && reset_pressed && !hazard;
    /* 정전 전에 기다리던 리셋은 차가 있든 없든 그대로 기다린다. */
    const bool reset_back = power.up_count == 0 && now->saved_need_reset;

    if (reset_back) {
        c->fault_count = FAULT_LATCH_COUNT;
    } else if (reset_ok || (now->car == CAR_NONE && !prev->need_reset)) {
        c->fault_count = 0;
    } else if (hazard && prev->fault == FAULT_NONE && prev->relay) {
        c->fault_count = count_up(prev->fault_count, FAULT_LATCH_COUNT);
    }
    c->need_reset = !reset_ok && (prev->need_reset || c->fault_count >= FAULT_LATCH_COUNT);

    if (hazard) {
        c->fault_left = FAULT_CLEAR_STEPS;
    } else if (reset_ok) {
        c->fault_left = 0;
    } else {
        c->fault_left = max_i32(prev->fault_left - 1, 0);
    }

    if (now->leak) {
        c->fault = FAULT_LEAK;
    } else if (overheated) {
        c->fault = FAULT_HEAT;
    } else if (reset_back) {
        c->fault = now->saved_fault;
    } else if (!c->need_reset && c->fault_left == 0) {
        c->fault = FAULT_NONE;
    }

    if (now->temp_dc > TEMP_HOT_DC) {
        c->hot = true;
    } else if (now->temp_dc < TEMP_COOL_DC) {
        c->hot = false;
    }
}

/* CHG-048. 시작 시각의 분부터 끝 시각의 바로 앞 분까지. 둘이 같으면 예약 시간이 없다. */
static bool in_sched(const cycle_t *now, int32_t clock_min)
{
    if (!now->sched_on) {
        return false;
    }
    if (now->sched_start_min <= now->sched_end_min) {
        return clock_min >= now->sched_start_min && clock_min < now->sched_end_min;
    }
    return clock_min >= now->sched_start_min || clock_min < now->sched_end_min;
}

/* CHG-048, 098. 예약 시간에 충전하던 중 정전되었으면 정전된 시간만큼 예약 끝을 늦춘다. 늦춘 끝까지
 * 남은 분은 정전이 시작될 때 예약 끝까지 남아 있던 분과 같다. */
static void update_window(conn_t *c, const conn_t *prev, cycle_t *now, int32_t clock_min,
                          int32_t outage_min, int32_t passed_min)
{
    if (power.up_count == 0) {
        const int32_t out_min = (clock_min - outage_min + WEEK_MIN) % DAY_MIN; /* 정전이 시작된 시각 */
        const int32_t out_left = (now->sched_end_min - out_min + DAY_MIN) % DAY_MIN;
        const bool out_in = now->back && in_sched(now, out_min);
        now->same_window = out_in && outage_min < out_left;
        c->grace_min = (out_in && now->saved_lamp == LAMP_CHARGING) ? out_left : 0;
    } else if (now->car == CAR_NONE || !now->sched_on
               || now->sched_start_min != prev->sched_start_min
               || now->sched_end_min != prev->sched_end_min) {
        c->grace_min = 0;
    } else {
        c->grace_min = max_i32(prev->grace_min - passed_min, 0);
    }
    c->window = in_sched(now, clock_min) || (now->sched_on && c->grace_min > 0);
}

/* CHG-006, 012, 013, 051. 과전류로 끊을지. 내준 전류는 직전 주기의 것과 견준다. */
static bool update_over(conn_t *c, const conn_t *prev, const conn_t *other_prev,
                        int32_t meas_da, int32_t other_meas_da)
{
    if (prev->relay && meas_da > prev->offer_da + OVER_MARGIN_DA) {
        c->over_count = count_up(prev->over_count, OVER_TRIP_STEPS);
        c->obeyed_da = max_i32(prev->obeyed_da, prev->offer_da);
    } else {
        c->over_count = 0;
        c->obeyed_da = prev->offer_da;
    }

    /* 신고 3-1: 두 대가 충전 중일 때 넘겨 써서 집 전체 전류가 실제로 한도를 넘으면 5초를
     * 기다리지 않는다. 내준 전류를 막 줄여 차가 아직 따라 줄이는 중인 것은 봐준다. */
    const bool surge = prev->relay && other_prev->relay
                       && meas_da > c->obeyed_da + OVER_MARGIN_DA
                       && home.last_load_da + meas_da + other_meas_da > home.limit_da;
    return surge || c->over_count >= OVER_TRIP_STEPS;
}

/* CHG-103, 104, 113. 다른 커넥터의 시험을 따지지 않은 시험의 남은 주기 수. 정비 열쇠, 이 커넥터의 정지
 * 버튼과 고장, 집의 여유만이 시험을 끝낸다. 계측기가 얼마를 쓰는지는 보지 않는다(REQ-10-A4). */
static void update_test(conn_t *c, const conn_t *prev, const cycle_t *now, bool service,
                        int32_t room_da)
{
    const bool tap = now->test_btn && !prev->test_seen && !prev->relay && prev->test_left == 0;

    if (!service || now->stop || c->fault != FAULT_NONE || room_da < MIN_OFFER_DA) {
        c->test_left = 0;
    } else {
        c->test_left = tap ? TEST_STEPS : max_i32(prev->test_left - 1, 0);
    }
    c->test_stop = now->stop && (prev->test_left > 0 || prev->test_stop);
}

/* CHG-104, 112. 여유가 두 시험에 모자라면 전류가 먼저 나온 쪽만 남긴다. 함께 누르면 A이다. */
static void settle_tests(const conn_t prev[CONN_COUNT], int32_t room_da)
{
    conn_t *const a = &conns[CONN_A];
    conn_t *const b = &conns[CONN_B];

    if (a->test_left > 0 && b->test_left > 0 && room_da < 2 * TEST_DA) {
        const int32_t rank_a = prev[CONN_A].test_left > 0 ? prev[CONN_A].test_left : TEST_STEPS + 1;
        const int32_t rank_b = prev[CONN_B].test_left > 0 ? prev[CONN_B].test_left : TEST_STEPS + 1;
        if (rank_a > rank_b) {
            a->test_left = 0;
        } else {
            b->test_left = 0;
        }
    }
    const int32_t used_da = (a->test_left > 0 ? TEST_DA : 0) + (b->test_left > 0 ? TEST_DA : 0);
    home.side_count = (home.bad_count == 0 && used_da > 0 && room_da - used_da >= MIN_OFFER_DA)
                      ? count_up(home.side_count, SIDE_BACK_STEPS) : 0;
}

/* 이 커넥터의 충전에 쓸 수 있는 여유. 옆 커넥터의 시험 전류를 뺀다. */
static int32_t room_beside(int id, int32_t room_da)
{
    return conns[CONN_COUNT - 1 - id].test_left > 0 ? room_da - TEST_DA : room_da;
}

/* CHG-108~110. 시험 때문에 충전할 수 없는지. 시험한 커넥터는 만지는 사람이 있을 수 있어 열쇠를 되돌릴
 * 때까지 충전을 시작하지 않는다. 다만 예약 시간 안이거나, 정전 뒤 이어서 할 차례이거나, 옆의 시험
 * 때문에 쉬던 차는 저절로 충전한다. 두 커넥터의 window와 resume을 먼저 정해야 한다. */
static bool update_work(int id, const conn_t *prev, bool service, int32_t room_da)
{
    conn_t *const c = &conns[id];
    const bool beside_test = conns[CONN_COUNT - 1 - id].test_left > 0;

    c->work = service && (c->test_left > 0 || prev->work)
              && !c->window && !c->resume && !prev->pause;
    /* 시험이 끝난 주기에는 릴레이를 떼고 다음 주기부터 충전할 수 있다. */
    return c->test_left > 0 || prev->test_left > 0 || c->test_stop || c->work
           || (beside_test && (room_beside(id, room_da) < MIN_OFFER_DA
                               || (prev->pause && home.side_count < SIDE_BACK_STEPS)));
}

/* 버튼과 카드가 이번 주기에 뜻하는 것(CHG-058 포함). other_prev는 다른 커넥터의 직전 주기 값이다. */
static void read_controls(conn_t *c, const conn_t *prev, const conn_t *other_prev, cycle_t *now,
                          int32_t card, bool tapped, int32_t passed_min)
{
    now->owner_here = prev->user != CARD_NONE && card == prev->user;
    now->release = tapped && now->owner_here && (prev->lock || prev->request);

    /* 다른 커넥터에 이미 쓰고 있는 카드는 받지 않는다. 아직 쓰지 않았으면 두 곳에 함께 건다. */
    const bool used_by_other = other_prev->user == card
                               && (other_prev->lock || other_prev->request || other_prev->armed);
    now->grant = tapped && prev->user == CARD_NONE && now->car != CAR_NONE && !used_by_other;

    /* 남의 충전은 고장으로 잠금이 풀린 동안에도, 고장이 끝나고 다시 붙기를 기다리는 동안에도
     * 정지 버튼으로 멈출 수 없다(REQ-6-A8). */
    const bool anyone_stops = !prev->lock && !prev->began && c->fault == FAULT_NONE
                              && !now->back;
    now->stop_ok = now->stop && !c->test_stop && (now->owner_here || anyone_stops);
    now->owner_stop = prev->request
                      && (now->release || (now->stop_ok && (prev->lock || prev->began)));

    /* 멈추느라 댄 카드는 다시 시작하는 데 쓰지 않는다. 예약으로 저절로 시작하는 데 쓰는
     * 인증(user, armed)은 그대로 둔다. 다만 정전 뒤 5분이나 1분을 기다리다 댄 카드로는 다시 시작할
     * 수 있다(REQ-9-A5, A30). */
    const bool wait_tap = now->release && prev->resume && !prev->relay
                          && (power.up_count <= HOLD_STEPS || prev->join_left > 0);
    if (now->owner_stop && !wait_tap) {
        c->card_age = CARD_AGE_OVER;
    } else if (now->grant || (tapped && now->owner_here)) {
        c->card_age = 0;
    } else {
        c->card_age = count_up(prev->card_age, CARD_AGE_OVER);
    }
    if (now->grant || (tapped && now->owner_here)) {
        c->card_day = 0;
        c->card_min = 0;
    } else {
        c->card_day = count_up(prev->card_day, CARD_DAY_OVER);
        c->card_min = min_i32(prev->card_min + passed_min, DAY_MIN);
    }

    /* 신고 5-1: 주인이 멈췄으면 그 뒤 10분 안에 카드를 다시 댔어야 누른 것으로 본다. */
    const bool fresh_press = now->start && !prev->start_seen;
    now->press = fresh_press && !now->stop
                 && !(prev->need_tap && c->card_age >= CARD_AGE_OVER);
    /* 고장 때문에 쉬거나 정전 뒤 정해진 때나 차를 기다리는 동안 누른 시작은 취소가 아니다. */
    const bool resume_wait = (prev->same_car && power.up_count <= HOLD_STEPS)
                             || (prev->resume && (prev->join_left > 0 || now->car == CAR_NOT_READY));
    now->cancel = prev->resting && !resume_wait && prev->fault == FAULT_NONE && c->fault == FAULT_NONE
                  && fresh_press;
    now->withdrawn = prev->relay && now->car == CAR_NOT_READY && !now->press;

    /* CHG-087. 충전을 걸었거나 예약 시각을 기다리는 차에서만 듣는다. 카드를 대고 있지 않아도 된다.
     * 주인이 멈춘 차는 시작 버튼처럼 카드를 다시 댔어야 한다. */
    const bool waiting = prev->awaiting && !(prev->need_tap && c->card_age >= CARD_AGE_OVER);
    now->prio_tap = now->prio_btn && !prev->prio_seen && !c->need_reset
                    && (now->car == CAR_NOT_READY || now->car == CAR_WANTS)
                    && !now->stop_ok && !now->cancel && !now->release
                    && (prev->request || (now->press && prev->user != CARD_NONE) || waiting);
}

/* CHG-087. 나중에 누른 쪽으로 우선이 옮겨 가고, 같은 주기에 누르면 A에만 건다. 정전 전의 우선은
 * 이어받는다. */
static void update_urgent(const conn_t prev[CONN_COUNT], cycle_t now[CONN_COUNT])
{
    now[CONN_B].prio_tap = now[CONN_B].prio_tap && !now[CONN_A].prio_tap;
    /* 기록에 둘 다 우선이어도 A에만 건다. */
    const bool prio_back_a = now[CONN_A].back && now[CONN_A].saved_prio;
    const bool prio_back[CONN_COUNT] = {
        prio_back_a, now[CONN_B].back && now[CONN_B].saved_prio && !prio_back_a };
    for (int i = 0; i < CONN_COUNT; i++) {
        now[i].urgent = now[i].prio_tap
                        || (prev[i].prio && !conns[i].need_reset
                            && !now[CONN_COUNT - 1 - i].prio_tap)
                        || (prio_back[i] && !conns[i].need_reset);
    }
}

/* CHG-049, 055. 사람이 끊었거나 끝난 충전을 예약이 저절로 되살리지 않게 한다. */
static void update_skip(conn_t *c, const conn_t *prev, cycle_t *now)
{
    c->charged = c->window && now->car != CAR_NONE && (prev->relay || prev->charged);

    const bool filled = c->charged && prev->request && now->car == CAR_FULL;
    /* 예약 시간 밖에 우선으로 충전하다 저절로 끝났으면 예약은 남긴다. 과전류는 그때도 건너뛴다(D-283). */
    const bool ended = (!now->shut && now->over_trip)
                       || (!now->closed && (now->withdrawn || now->release || filled));
    const bool rescheduled = now->sched_start_min != prev->sched_start_min
                             || now->sched_end_min != prev->sched_end_min;
    /* 리셋을 기다리는 사이에 예약 시작 시각이 지나갔으면 리셋해도 저절로 시작하지 않는다(REQ-6-A3).
     * 이미 건너뛰는 중이면 그 사이에 예약을 바꿔도 풀리지 않는다. 정전된 사이에 지나간 것도 같다. */
    now->latch_miss = c->need_reset && c->window
                            && !(now->press && now->car != CAR_NONE && now->car != CAR_FULL)
                            && (prev->window ? prev->skip : !prev->request && !now->same_window);
    if (now->stop_ok || now->cancel || now->latch_miss || ended) {
        c->skip = true;
    } else if (!now->sched_on || now->car == CAR_NONE || rescheduled
               || (now->press && now->car != CAR_FULL)
               || (prev->window && !c->window)) {
        c->skip = false;
    }
    c->sched_start_min = now->sched_start_min;
    c->sched_end_min = now->sched_end_min;
}

/* CHG-084, 신고 7-1. 태양광을 기다리기만 하고 한 번도 충전하지 못한 채 카드를 댄 지 24시간이 됨.
 * 시계로 재고, 카드를 댄 뒤 시계가 한 번도 움직이지 않았을 때만 호출 수로 잰다. */
static bool day_over(const conn_t *c, const conn_t *prev, const cycle_t *now)
{
    const bool day_passed = (c->card_min > 0) ? c->card_min >= DAY_MIN
                                              : c->card_day >= CARD_DAY_OVER;
    return now->sun_on && sun.sun_count < SUN_BACK_STEPS
           && prev->request && !prev->relay && prev->join_left == 0
           && !prev->served && !prev->lock && !prev->began
           && day_passed;
}

/* CHG-057의 Kept, CHG-058, 084. 어느 커넥터에 쓸지 고르기 전의 인증 카드를 정한다. */
static void update_user(conn_t *c, const conn_t *prev, const conn_t *other_prev,
                        const cycle_t *now, const cycle_t *other_now, int32_t card)
{
    const bool expired = c->card_age >= CARD_AGE_OVER && !prev->request && !prev->armed;
    /* 두 곳에 함께 걸어 둔 카드는 한쪽 차가 빠지면 어느 차의 것인지 알 수 없어 지운다. */
    const bool partner_left = prev->user == other_prev->user && !prev->request
                              && other_now->car == CAR_NONE;
    if (now->car == CAR_NONE || day_over(c, prev, now)) {
        c->user = CARD_NONE;
    } else if (now->back) {
        c->user = now->saved_user;
    } else if (prev->lock) {
        c->user = prev->user;
    } else if (expired || (prev->user != CARD_NONE && partner_left)) {
        c->user = CARD_NONE;
    } else if (now->grant) {
        c->user = card;
    }
}

/* 버튼을 누르지 않아도 함께 걸린 카드를 이 커넥터의 것으로 정하는 예약 시작 시각 */
static bool sched_arrived(const conn_t *c, const conn_t *prev, const cycle_t *now)
{
    return c->window && !prev->window && !c->skip && now->car != CAR_FULL;
}

/* CHG-057. 두 커넥터에 함께 걸린 카드를 시작 버튼이나 예약 시작 시각이 먼저 온 쪽으로 정한다. */
static void choose_user(const conn_t prev[CONN_COUNT], const cycle_t now[CONN_COUNT])
{
    conn_t *const a = &conns[CONN_A];
    conn_t *const b = &conns[CONN_B];
    const bool shared = a->user != CARD_NONE && a->user == b->user
                        && !prev[CONN_A].lock && !prev[CONN_B].lock
                        && !prev[CONN_A].request && !prev[CONN_B].request;
    if (!shared) {
        return;
    }
    if (now[CONN_A].press
        || (!now[CONN_B].press && sched_arrived(a, &prev[CONN_A], &now[CONN_A]))) {
        b->user = CARD_NONE;
    } else if (now[CONN_B].press || sched_arrived(b, &prev[CONN_B], &now[CONN_B])) {
        a->user = CARD_NONE;
    }
}

/* CHG-001~006, 014~017, 024~028, 038, 046, 047, 052, 059, 060, 066, 067, 076, 087, 088,
 * 094, 101.
 * prev는 직전 주기가 끝났을 때의 값이다. */
static void update_request(conn_t *c, const conn_t *prev, const cycle_t *now, int32_t other_user)
{
    const bool own_card = c->user != CARD_NONE && c->user != other_user;
    c->armed = own_card && (prev->armed || prev->lock || now->back || (now->press && now->car != CAR_FULL));

    /* 쉬는 동안, 전기를 붙일 차례를 기다리는 동안, 예약 시간 안에서는 세지 않는다. */
    if (prev->request && !prev->relay && !prev->resting && prev->join_left == 0
        && !now->press && !c->window) {
        c->wait_count = count_up(prev->wait_count, WAIT_OVER_STEPS);
    } else {
        c->wait_count = 0;
    }

    /* 끊는 조건이 시작보다 먼저다. 고장이 아닌데 쉬는 동안 누른 시작은 취소이다. */
    const bool blocked = now->car == CAR_NONE || now->car == CAR_FULL
                         || now->stop_ok || now->over_trip || now->shut
                         || c->user == CARD_NONE || now->release;
    const bool accepted = now->press && !blocked && !now->cancel;
    const bool auto_start = c->window && !c->skip && now->car == CAR_WANTS && !prev->request
                            && own_card;
    /* 신고 4-1: 기다리던 예약을 끄면 바로 시작한다. 어느 커넥터의 것인지 정하지 않은 카드로는 아니다. */
    const bool sched_off = prev->awaiting && !prev->resting && !now->sched_on
                           && now->car == CAR_WANTS && own_card;
    /* CHG-088. 예약을 기다리던 차를 우선 버튼으로 바로 시작한다. */
    const bool prio_start = now->prio_tap && prev->awaiting && !prev->relay && !prev->resting
                            && own_card;
    /* 정전 직전에 충전하거나 기다리던 차는 카드도 버튼도 없이 이어받는다. */
    const bool pick_up = now->back && !now->latch_miss;
    const bool wait_over = c->wait_count >= WAIT_OVER_STEPS;
    if (accepted || ((auto_start || sched_off || prio_start || pick_up) && !blocked)) {
        c->request = true;
    } else if (blocked || now->cancel || now->withdrawn || wait_over) {
        c->request = false;
    }
    c->prio = now->urgent && c->request;
    c->need_tap = c->user != CARD_NONE && !c->request
                  && (prev->need_tap || now->owner_stop || now->release);

    if (now->car == CAR_FULL) {
        c->finished = true;
    } else if (now->car == CAR_NONE || now->car == CAR_WANTS || accepted) {
        c->finished = false;
    }

    if (now->car == CAR_FULL) {
        c->was_full = true;
    } else if (now->car == CAR_NONE || prev->relay) {
        c->was_full = false;
    }

    /* CHG-099. 그사이 끝냈다가 다시 시작해도 5분은 지킨다. 차를 뽑으면 새 충전이다. */
    c->same_car = c->user != CARD_NONE && (now->back || prev->same_car);
}

/* CHG-096. 정전 뒤 이어서 할 차례. 5분과 1분 간격이 지나기 전에는 주인이 끝내도 남겨 두어, 다시
 * 시작해도 그때까지 기다린다. 두 커넥터의 request를 먼저 정해야 한다. */
static bool next_resume(int id, const conn_t prev[CONN_COUNT], const cycle_t *now, int32_t gap_now)
{
    const int other = CONN_COUNT - 1 - id;
    const bool keep = conns[id].request || power.up_count < HOLD_STEPS || gap_now > 0
                      || (prev[other].resume && conns[other].request);
    return (now->back || prev[id].resume) && !prev[id].relay
           && (now->car == CAR_NOT_READY || now->car == CAR_WANTS)
           && conns[id].user != CARD_NONE && keep;
}

/* CHG-053, 신고 3-2. 다 찼던 차가 충전 중인 차 옆에서 다시 시작하면 시작을 받은 때부터 10분을
 * 센다. 취소되었거나 옆 차의 충전이 끝났으면 더 기다릴 까닭이 없다. */
static int32_t next_refill_left(int id, const conn_t prev[CONN_COUNT])
{
    const int other = CONN_COUNT - 1 - id;

    if (!conns[id].request || !conns[other].request || prev[id].relay) {
        return 0;
    }
    if (!prev[id].request && conns[id].was_full && prev[other].relay) {
        return REFILL_STEPS;
    }
    return max_i32(prev[id].refill_left - 1, 0);
}

/* CHG-007의 조건 가운데 태양광과 다른 커넥터에 관계없는 것. 쉬다가 이을 때는 여유가 10초
 * 이어져야 하고, 1시간 안의 세 번째 쉼부터는 쉬기 시작한 지 5분도 지나야 한다. 태양광으로
 * 제한하면 남는 전기도 60초 이어져야 한다. 옆 커넥터의 시험 때문에 쉬던 차는 기다리지 않고 잇는다
 * (CHG-111, 114). */
static bool is_able(const conn_t *c, const conn_t *prev, const cycle_t *now, int32_t room_da)
{
    const bool rest_done = (prev->pause && !prev->long_rest)
                           || (home.room_count >= ROOM_BACK_STEPS
                               && (!prev->long_rest || prev->rest_age + 1 >= LONG_REST_STEPS)
                               && (!now->sun_on || sun.sun_count >= SUN_BACK_STEPS));
    return c->fault == FAULT_NONE && !now->hold && !now->test_wait
           && c->request && now->car == CAR_WANTS && room_da >= MIN_OFFER_DA
           && (prev->relay || !prev->resting || rest_done);
}

/* CHG-079, 082. 충전하다가 태양광이 모자라지면 합쳐서 10분까지 사 온 전기로 이어 간다. 집의 여유가
 * 12A보다 적어 옆 차와 나눠야 하면 이어 가지 않는다. 시험 때문에 쉬던 차는 옆 차가 충전할
 * 수 없으면 충전하던 것처럼 이어 간다. 두 커넥터의 able을 먼저 정해야 한다. */
static void update_bridge(int id, const conn_t prev[CONN_COUNT], cycle_t now[CONN_COUNT],
                          int32_t room_da)
{
    const int other = CONN_COUNT - 1 - id;
    conn_t *const c = &conns[id];
    bool pair = true;  /* 태양광으로 제한하는 두 대가 함께 충전하던 중 */

    for (int i = 0; i < CONN_COUNT; i++) {
        pair = pair && now[i].sun_on && prev[i].relay && conns[i].request
               && now[i].car == CAR_WANTS && conns[i].fault == FAULT_NONE;
    }
    const bool tight = room_da < PAIR_DA && now[other].able && conns[other].refill_left == 0
                       && (!now[other].sun_on || prev[other].relay);
    const bool paused_alone = prev[id].pause && !now[other].able;
    const bool buying = now[id].sun_on && (prev[id].relay || (paused_alone && now[id].able)) && !tight
                        && sun.spare_da < (pair ? sun.pair_need_da : MIN_OFFER_DA);
    if (!c->request) {
        c->bridge = 0;
    } else if (buying) {
        c->bridge = count_up(prev[id].bridge, BRIDGE_OVER_STEPS);
    }

    now[id].sun_own = (prev[id].relay || paused_alone) && c->bridge < BRIDGE_OVER_STEPS && !tight;
    const bool sun_ok = !now[id].sun_on || now[id].sun_own
                        || (sun.spare_da >= MIN_OFFER_DA
                            && (prev[id].relay || prev[id].pause || sun.sun_count >= SUN_BACK_STEPS));
    now[id].ready = now[id].able && sun_ok;
}

/* CHG-074, 075. 이번 주기에 전기가 통할 때 온도 때문에 정하는 한계. base_da는 새로 붙을 때 온도를
 * 따지지 않으면 줄 전류이다. 절반이 6A보다 작으면 6A로 본다. */
static int32_t heat_cap(const conn_t *c, const conn_t *prev, int32_t base_da)
{
    if (!prev->relay) {
        return c->hot ? max_i32(base_da / 2, MIN_OFFER_DA) : MAX_OFFER_DA;
    }
    if (!c->hot) {
        return min_i32(prev->heat_cap_da + RISE_DA, MAX_OFFER_DA);
    }
    return prev->hot ? prev->heat_cap_da : max_i32(prev->offer_da / 2, MIN_OFFER_DA);
}

/* 우선 쪽에 케이블과 온도가 허락하는 가장 큰 전류 */
static int32_t lead_top(const conn_t *c, const conn_t *prev, const cycle_t *now, int32_t room_da)
{
    return min_i32(now->cable_da, heat_cap(c, prev, min_i32(now->cable_da, room_da)));
}

/* CHG-091. 우선 쪽 lead가 받을 만큼 받아도 옆 차가 6A 이상 받을 수 있는지 */
static bool is_spare_ok(int lead, const conn_t prev[CONN_COUNT], const cycle_t now[CONN_COUNT],
                        int32_t room_da)
{
    return room_da >= PRIO_PAIR_DA
           || room_da - lead_top(&conns[lead], &prev[lead], &now[lead], room_da) >= MIN_OFFER_DA;
}

/* CHG-092. 이 함수 뒤에 must_yield를 부른다. */
static void update_spare(const conn_t prev[CONN_COUNT], const cycle_t now[CONN_COUNT],
                         int32_t room_da)
{
    const bool any_prio = conns[CONN_A].prio || conns[CONN_B].prio;
    const int lead = conns[CONN_A].prio ? CONN_A : CONN_B;

    home.spare_count = (home.bad_count == 0 && any_prio && is_spare_ok(lead, prev, now, room_da))
                       ? count_up(home.spare_count, SPARE_BACK_STEPS) : 0;
}

/* CHG-082, 083, 091. 우선이 걸렸거나 태양광 모드인 옆 차 때문에 쉬어야 하는지. 두 커넥터의 ready를
 * 먼저 정해야 한다. */
static bool must_yield(int id, const conn_t prev[CONN_COUNT], const cycle_t now[CONN_COUNT],
                       int32_t room_da)
{
    const int other = CONN_COUNT - 1 - id;
    const bool fresh = prev[id].relay || !prev[id].resting;  /* 쉬던 중이 아님 */

    if (!now[other].ready) {
        return false;
    }
    /* 우선 쪽이 다 찼던 차라 10분을 기다리는 동안에는 비켜 주지 않는다. */
    if (conns[other].prio && conns[other].refill_left == 0
        && !(is_spare_ok(other, prev, now, room_da)
             && (fresh || home.spare_count >= SPARE_BACK_STEPS))) {
        return true;
    }
    /* 우선 걸린 차는 태양광 모드인 차에 비켜 주지 않는다. */
    if (!now[other].sun_on || now[id].urgent) {
        return false;
    }
    if (!now[id].sun_on) {
        /* 보통 차는 집의 여유가 두 대 몫이 안 되면 비켜 준다. 다 찼던 옆 차의 10분 동안은 아니다. */
        const bool room_enough = room_da >= PAIR_DA
                                 && (fresh || home.wide_count >= SUN_BACK_STEPS);
        return conns[other].refill_left == 0 && !room_enough;
    }
    const bool sun_enough = sun.spare_da >= sun.pair_need_da
                            && (fresh || sun.pair_count >= SUN_BACK_STEPS);
    if (sun_enough || now[id].sun_own) {
        return false;
    }
    /* 한 대만 충전한다. 충전하던 쪽, 10분이 남은 쪽이 먼저이고 같으면 A가 먼저이다. */
    if (id == CONN_A) {
        return prev[CONN_B].relay && (now[CONN_B].sun_own || !prev[CONN_A].relay);
    }
    return prev[CONN_A].relay || !prev[CONN_B].relay;
}

/* 정전 뒤 두 대를 이어서 할 때 먼저인 쪽(REQ-9-A29, A31, A42). 우선, 예약 끝 시각이 지금부터 먼저 오는
 * 쪽, 예약이 있는 쪽의 차례이고 같으면 A이다. 정전으로 늘린 시간은 따지지 않는다. */
static int resume_first(const cycle_t now[CONN_COUNT], int32_t clock_min)
{
    if (conns[CONN_A].prio || conns[CONN_B].prio) {
        return conns[CONN_B].prio ? CONN_B : CONN_A;
    }
    if (!now[CONN_A].sched_on || !now[CONN_B].sched_on) {
        return now[CONN_B].sched_on ? CONN_B : CONN_A;
    }
    const int32_t left_a = (now[CONN_A].sched_end_min - clock_min + DAY_MIN) % DAY_MIN;
    const int32_t left_b = (now[CONN_B].sched_end_min - clock_min + DAY_MIN) % DAY_MIN;
    return (left_b < left_a) ? CONN_B : CONN_A;
}

/* CHG-039, 097. 두 대가 함께 붙을 수 있게 된 때, 정전 뒤의 1분 때문에 늦출 주기 수 */
static int32_t resume_delay(int id, const cycle_t now[CONN_COUNT], int32_t clock_min,
                            int32_t gap_now)
{
    if (!conns[id].resume) {
        return 0;
    }
    if (!conns[CONN_COUNT - 1 - id].resume) {
        return gap_now;
    }
    return (resume_first(now, clock_min) == id) ? 0 : GAP_STEPS;
}

/* CHG-039, 신고 3-2. 다른 커넥터 때문에 늦춰 붙일 때 남은 주기 수 */
static int32_t next_join_left(int id, const conn_t prev[CONN_COUNT],
                              const cycle_t now[CONN_COUNT], int32_t room_da,
                              int32_t clock_min, int32_t gap_now)
{
    const int other = CONN_COUNT - 1 - id;

    if (!now[CONN_A].can || !now[CONN_B].can || prev[id].relay) {
        return 0;
    }
    if (prev[other].relay) {
        if (prev[id].join_left > 0) {
            return prev[id].join_left - 1;
        }
        return max_i32(max_i32(conns[id].refill_left, JOIN_STEPS),
                       conns[id].resume ? gap_now : 0);
    }
    /* 함께 쉬다 이어 갈 때도 10분이 남은 쪽이 기다리고 옆 차는 바로 붙인다. */
    if (conns[id].refill_left > 0) {
        return max_i32(conns[id].refill_left, JOIN_STEPS);
    }
    const int32_t delay = resume_delay(id, now, clock_min, gap_now);
    if (id == CONN_A) {
        return delay;
    }
    if (conns[CONN_A].refill_left > 0 || resume_delay(CONN_A, now, clock_min, gap_now) > 0) {
        return 0;
    }
    /* 고장이 난 동안 누른 시작은 요청을 그대로 두므로 쉬던 것을 이어 가는 것으로 본다. */
    if (now[CONN_A].press && now[CONN_B].press
        && !prev[CONN_A].resting && !prev[CONN_B].resting) {
        return max_i32(delay, JOIN_PRESS_STEPS);
    }
    return max_i32(delay, (room_da >= JOIN_RESUME_ROOM_DA) ? JOIN_RESUME_STEPS : 0);
}

/* CHG-080. 태양광 때문에 줄 수 있는 가장 큰 전류. 모자라면 사 온 전기를 보태 6A로 한다. */
static int32_t sun_limit(const cycle_t *now, bool split)
{
    if (!now->sun_on) {
        return MAX_OFFER_DA;
    }
    return min_i32(max_i32(split ? sun.spare_da / 2 : sun.spare_da, MIN_OFFER_DA), MAX_OFFER_DA);
}

/* CHG-008, 089. 한쪽(lead)에 우선이 걸린 채 둘로 나눌 때의 온도를 따지기 전 전류. 여유의 3분의 1까지만
 * 옆 차의 몫으로 떼고 나머지를 우선 쪽에 준다. 우선 쪽이 오르는 동안에는 옆 차를 우선 쪽의 절반(6A
 * 까지만)에 맞추고, 케이블이나 온도 때문에 더 못 오르면 남는 것을 모두 옆 차에 준다. */
static void update_base_prio(int lead, const conn_t prev[CONN_COUNT],
                             const cycle_t now[CONN_COUNT], int32_t room_da)
{
    const int other = CONN_COUNT - 1 - lead;
    conn_t *const l = &conns[lead];
    conn_t *const f = &conns[other];
    const int32_t cable_da = now[lead].cable_da;
    const int32_t follow_max_da = min_i32(now[other].cable_da, sun_limit(&now[other], false));
    const int32_t lead_cap_da = min_i32(cable_da,
                                        room_da - min_i32(follow_max_da, room_da / 3));
    int32_t take_da;     /* 우선 쪽이 가져가는 전류 */
    bool at_top;         /* 우선 쪽이 케이블이나 온도 때문에 더 못 올라감 */

    if (l->relay) {
        l->base_da = prev[lead].relay ? min_i32(lead_cap_da, prev[lead].base_da + RISE_DA)
                                      : lead_cap_da;
        const int32_t heat_da = heat_cap(l, &prev[lead], l->base_da);
        take_da = min_i32(l->base_da, heat_da);
        at_top = take_da == cable_da || take_da == heat_da;
    } else {
        /* 1초 안에 붙을 우선 쪽의 몫을 미리 비운다. */
        l->base_da = 0;
        take_da = min_i32(lead_cap_da, lead_top(l, &prev[lead], &now[lead], room_da));
        at_top = take_da == cable_da;
    }

    if (!f->relay) {
        f->base_da = 0;
        return;
    }
    int32_t share_da = room_da - take_da;
    if (!l->relay && !is_spare_ok(lead, prev, now, room_da)) {
        share_da = room_da;  /* 우선 쪽이 붙는 주기에 이 커넥터는 쉰다. 그때까지는 그대로 쓴다. */
    } else if (!at_top) {
        share_da = min_i32(share_da, max_i32(take_da / 2, MIN_OFFER_DA));
    }
    f->base_da = min_i32(follow_max_da, share_da);
    if (prev[other].relay) {
        f->base_da = min_i32(f->base_da, prev[other].base_da + RISE_DA);
    }
}

/* CHG-008~010, 032, 080, 082. 온도를 따지기 전의 전류. 줄일 때는 바로, 충전 중 올릴 때는 1초에 1.0A씩 올린다. */
static void update_base(const conn_t prev[CONN_COUNT], const cycle_t now[CONN_COUNT],
                          int32_t room_da)
{
    conn_t *const a = &conns[CONN_A];
    conn_t *const b = &conns[CONN_B];
    /* 다른 쪽이 1초 안에 붙을 차례이면 충전 중인 쪽을 미리 낮춘다. */
    const bool a_joining = a->join_left > 0 && a->join_left <= JOIN_STEPS;
    const bool b_joining = b->join_left > 0 && b->join_left <= JOIN_STEPS;
    const bool shared = (a->relay && (b->relay || b_joining)) || (b->relay && a_joining);

    if (shared && (a->prio || b->prio)) {
        update_base_prio(a->prio ? CONN_A : CONN_B, prev, now, room_da);
        return;
    }
    if (shared) {
        /* 둘로 나눌 때는 6A보다 작을 수 있다(REQ-3-A1). 나머지 0.1A는 주지 않는다. */
        const bool sun_split = now[CONN_A].sun_on && now[CONN_B].sun_on;
        int32_t base_da = room_da / 2;
        for (int i = 0; i < CONN_COUNT; i++) {
            base_da = min_i32(base_da, min_i32(now[i].cable_da, sun_limit(&now[i], sun_split)));
            if (prev[i].relay) {
                base_da = min_i32(base_da, prev[i].base_da + RISE_DA);
            }
        }
        a->base_da = a->relay ? base_da : 0;
        b->base_da = b->relay ? base_da : 0;
        return;
    }

    for (int i = 0; i < CONN_COUNT; i++) {
        if (conns[i].relay) {
            /* 나눠 쓰느라 6A보다 적었으면 바로 6A로 올린다(D-105). */
            const int32_t rise_da = prev[i].relay
                                    ? max_i32(prev[i].base_da + RISE_DA, MIN_OFFER_DA)
                                    : MAX_OFFER_DA;
            const int32_t cap_da = min_i32(min_i32(now[i].cable_da, room_beside(i, room_da)),
                                           sun_limit(&now[i], false));
            conns[i].base_da = min_i32(cap_da, rise_da);
        } else {
            conns[i].base_da = 0;
        }
    }
}

/* CHG-074, 075. 뜨거워진 커넥터만 그때 주던 전류의 절반으로 낮추고, 식으면 1초에 1.0A씩 되돌린다.
 * 우선이 없으면 옆 커넥터는 남는 전류를 더 받지도, 손해 보지도 않는다. */
static void update_offer(conn_t *c, const conn_t *prev)
{
    c->heat_cap_da = c->relay ? heat_cap(c, prev, c->base_da) : MAX_OFFER_DA;
    c->offer_da = min_i32(c->base_da, c->heat_cap_da);
}

/* CHG-033, 040~042. load_short는 집의 다른 전류 때문에 여유가 모자란지이다. */
static void update_rest(conn_t *c, const conn_t *prev, const cycle_t *now, bool load_short)
{
    /* 정전 뒤 기다리는 것도 쉬는 것이라, 차가 늦게 깨어나도 60초로 취소되지 않는다. */
    c->resting = c->request && !c->relay
                 && (prev->resting || now->back || now->hold
                     || (now->car == CAR_WANTS && c->join_left == 0));

    if (now->car == CAR_NONE) {
        c->rest_age = REST_AGE_NONE;
        c->prev_rest_age = REST_AGE_NONE;
        c->long_rest = false;
        return;
    }

    const bool rest_start = c->resting && !prev->resting;
    const bool counted = rest_start && prev->relay && load_short;
    c->rest_age = count_up(prev->rest_age, REST_AGE_NONE);
    c->prev_rest_age = count_up(prev->prev_rest_age, REST_AGE_NONE);
    if (rest_start) {
        c->long_rest = counted && c->prev_rest_age <= REST_WINDOW_STEPS;
    }
    if (counted) {
        c->prev_rest_age = c->rest_age;
        c->rest_age = 0;
    }
}

/* CHG-111. 옆 커넥터의 시험 때문에 쉬게 된 것을 기억한다. 여유가 6A보다 적어지거나 고장이 나거나 옆 차가
 * 충전하면 보통의 쉼이 된다. 두 커넥터의 relay를 먼저 정해야 한다. */
static bool next_pause(int id, const conn_t prev[CONN_COUNT], int32_t room_da)
{
    const conn_t *const c = &conns[id];
    const int other = CONN_COUNT - 1 - id;
    const bool pushed = prev[id].relay && conns[other].test_left > 0
                        && room_beside(id, room_da) < MIN_OFFER_DA;

    return c->request && !c->relay && room_da >= MIN_OFFER_DA && c->fault == FAULT_NONE
           && !prev[other].relay && (prev[id].pause || pushed);
}

/* 예약이 켜져 있고 건너뛰는 중이 아님. 시작과 끝이 같으면 기다릴 예약 시간이 없다. */
static bool sched_pending(const conn_t *c, const cycle_t *now)
{
    return now->sched_on && now->sched_start_min != now->sched_end_min && !c->skip;
}

/* CHG-061. 예약한 시각을 기다리는 중. 카드만 대고 시작을 누르지 않았어도 인증이 살아 있으면 같다.
 * 우선으로 이미 시작했으면 기다리는 것이 아니다. */
static bool is_awaiting(const conn_t *c, const cycle_t *now, int32_t other_user)
{
    return now->closed && sched_pending(c, now) && c->user != CARD_NONE && c->user != other_user
           && now->car != CAR_NONE && !c->finished && !c->request;
}

/* CHG-018~022, 050, 063 */
static int32_t lamp_of(const conn_t *c, const cycle_t *now)
{
    if (now->car == CAR_NONE) {
        return LAMP_OFF;
    }
    if (c->finished) {
        return LAMP_DONE;
    }
    if (c->relay) {
        return LAMP_CHARGING;
    }
    /* 예약한 시각을 기다리는 것도, 잠겨 있어 빼면 안 되는 것도 기다림으로 보인다. */
    return (c->request || c->lock || (c->armed && sched_pending(c, now))) ? LAMP_WAITING : LAMP_PLUGGED;
}

/* CHG-056, 064. 대고 있는 동안에는 처음 댔을 때의 안내를 그대로 둔다. */
static void update_reader(int32_t card, bool accepted)
{
    if (card == CARD_NONE) {
        reader.msg = CARD_MSG_NONE;
    } else if (card != reader.seen) {
        reader.msg = accepted ? CARD_MSG_ACCEPTED : CARD_MSG_REJECTED;
    }
    reader.seen = card;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_t prev[CONN_COUNT] = { conns[CONN_A], conns[CONN_B] };
    const int32_t prev_limit_da = home.limit_da;
    const bool saved = in->saved_ok != 0;
    const bool service = in->service_key != 0;
    cycle_t now[CONN_COUNT] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop = in->stop_btn_a != 0,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da,
          .sched_on = in->sched_on_a != 0, .sched_start_min = in->sched_start_a_min,
          .sched_end_min = in->sched_end_a_min,
          .leak = in->leak_a != 0, .temp_dc = in->temp_a_dc,
          .solar_on = in->solar_on_a != 0, .prio_btn = in->prio_btn_a != 0,
          .test_btn = in->test_btn_a != 0,
          .saved_lamp = saved ? in->saved_lamp_a : LAMP_OFF,
          .saved_user = saved ? in->saved_user_a : CARD_NONE,
          .saved_prio = saved && in->saved_prio_a != 0,
          .saved_fault = saved ? in->saved_fault_a : FAULT_NONE,
          .saved_need_reset = saved && in->saved_need_reset_a != 0 },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop = in->stop_btn_b != 0,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da,
          .sched_on = in->sched_on_b != 0, .sched_start_min = in->sched_start_b_min,
          .sched_end_min = in->sched_end_b_min,
          .leak = in->leak_b != 0, .temp_dc = in->temp_b_dc,
          .solar_on = in->solar_on_b != 0, .prio_btn = in->prio_btn_b != 0,
          .test_btn = in->test_btn_b != 0,
          .saved_lamp = saved ? in->saved_lamp_b : LAMP_OFF,
          .saved_user = saved ? in->saved_user_b : CARD_NONE,
          .saved_prio = saved && in->saved_prio_b != 0,
          .saved_fault = saved ? in->saved_fault_b : FAULT_NONE,
          .saved_need_reset = saved && in->saved_need_reset_b != 0 },
    };

    now[CONN_A].back = is_back(&now[CONN_A], now[CONN_B].saved_user);
    now[CONN_B].back = is_back(&now[CONN_B], now[CONN_A].saved_user);
    const int32_t gap_now = max_i32(power.gap_left - 1, 0);

    const int32_t card = in->card_id;
    /* 이어받는 첫 주기에 이미 대고 있던 카드는 새로 댄 것이 아니다. */
    const bool tapped = card > CARD_NONE && card <= CARD_MAX && card != reader.seen
                        && !now[CONN_A].back && !now[CONN_B].back;
    /* 자정을 넘으면 시각이 작아진다. */
    const int32_t passed_min = (in->clock_min - clock_seen + DAY_MIN) % DAY_MIN;
    /* CHG-071. 리셋 버튼은 정비 모드에서만 듣는다. */
    const bool reset_pressed = service && in->reset_btn != 0 && !reset_seen;
    const int32_t room_da = update_home(in);
    update_sun(in->solar_spare_da, room_da);
    /* 센서 이상이나 집 한도 입력이 줄어 모자란 것은 쉰 횟수에 넣지 않는다(CHG-040). */
    const bool load_short = home.bad_count < BAD_OVER_STEPS
                            && prev_limit_da - home.last_load_da < MIN_OFFER_DA;

    for (int i = 0; i < CONN_COUNT; i++) {
        const int other = CONN_COUNT - 1 - i;
        update_fault(&conns[i], &prev[i], &now[i], reset_pressed);
        update_test(&conns[i], &prev[i], &now[i], service, room_da);
        read_controls(&conns[i], &prev[i], &prev[other], &now[i], card, tapped, passed_min);
    }
    settle_tests(prev, room_da);
    update_urgent(prev, now);
    for (int i = 0; i < CONN_COUNT; i++) {
        const int other = CONN_COUNT - 1 - i;
        update_window(&conns[i], &prev[i], &now[i], in->clock_min, in->outage_min, passed_min);
        now[i].closed = now[i].sched_on && !conns[i].window;
        now[i].shut = now[i].closed && !now[i].urgent;
        now[i].sun_on = now[i].solar_on && !conns[i].window && !now[i].urgent;
        now[i].over_trip = update_over(&conns[i], &prev[i], &prev[other],
                                       now[i].meas_da, now[other].meas_da);
        update_skip(&conns[i], &prev[i], &now[i]);
        update_user(&conns[i], &prev[i], &prev[other], &now[i], &now[other], card);
    }
    choose_user(prev, now);
    for (int i = 0; i < CONN_COUNT; i++) {
        const int other = CONN_COUNT - 1 - i;
        update_request(&conns[i], &prev[i], &now[i], conns[other].user);
        now[i].hold = conns[i].same_car && power.up_count < HOLD_STEPS && !prev[i].relay;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i].resume = next_resume(i, prev, &now[i], gap_now);
        conns[i].refill_left = next_refill_left(i, prev);
        now[i].test_wait = update_work(i, &prev[i], service, room_da);
        now[i].able = is_able(&conns[i], &prev[i], &now[i], room_da);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        update_bridge(i, prev, now, room_da);
    }
    update_spare(prev, now, room_da);
    for (int i = 0; i < CONN_COUNT; i++) {
        now[i].can = now[i].ready && !must_yield(i, prev, now, room_da);
    }
    power.gap_left = gap_now;
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i].join_left = next_join_left(i, prev, now, room_da, in->clock_min, gap_now);
        conns[i].relay = now[i].can && conns[i].join_left == 0;
        if (conns[i].resume && conns[i].relay) {
            power.gap_left = GAP_STEPS;
        }
        /* CHG-062. 고장이 나면 카드 없이도 바로 푼다. 정전 전에 잠겨 있던 것은 바로 다시 잠근다. */
        conns[i].lock = conns[i].relay || (now[i].back && conns[i].fault == FAULT_NONE)
                        || (prev[i].lock && !now[i].release && now[i].car != CAR_NONE
                            && conns[i].fault == FAULT_NONE);
        conns[i].began = conns[i].request && (conns[i].relay || prev[i].began || now[i].back);
        conns[i].served = conns[i].user != CARD_NONE
                          && (conns[i].relay || prev[i].served || now[i].back);
    }
    update_base(prev, now, room_da);
    for (int i = 0; i < CONN_COUNT; i++) {
        update_offer(&conns[i], &prev[i]);
        conns[i].pause = next_pause(i, prev, room_da);
        update_rest(&conns[i], &prev[i], &now[i], load_short);
        conns[i].start_seen = now[i].start;
        conns[i].prio_seen = now[i].prio_btn;
        conns[i].test_seen = now[i].test_btn;
        conns[i].awaiting = is_awaiting(&conns[i], &now[i], conns[CONN_COUNT - 1 - i].user);
    }

    update_reader(card, tapped && (now[CONN_A].grant || now[CONN_B].grant
                                   || now[CONN_A].owner_here || now[CONN_B].owner_here));
    reset_seen = in->reset_btn != 0;
    clock_seen = in->clock_min;
    power.up_count = count_up(power.up_count, UP_OVER_STEPS);

    out->relay_a = (conns[CONN_A].relay || conns[CONN_A].test_left > 0) ? 1 : 0;
    out->offer_a_da = conns[CONN_A].test_left > 0 ? TEST_DA : conns[CONN_A].offer_da;
    out->lamp_a = lamp_of(&conns[CONN_A], &now[CONN_A]);
    out->relay_b = (conns[CONN_B].relay || conns[CONN_B].test_left > 0) ? 1 : 0;
    out->offer_b_da = conns[CONN_B].test_left > 0 ? TEST_DA : conns[CONN_B].offer_da;
    out->lamp_b = lamp_of(&conns[CONN_B], &now[CONN_B]);
    out->card_msg = reader.msg;
    out->lock_a = conns[CONN_A].lock ? 1 : 0;
    out->user_a = conns[CONN_A].user;
    out->lock_b = conns[CONN_B].lock ? 1 : 0;
    out->user_b = conns[CONN_B].user;
    out->fault_a = conns[CONN_A].fault;
    out->need_reset_a = conns[CONN_A].need_reset ? 1 : 0;
    out->fault_b = conns[CONN_B].fault;
    out->need_reset_b = conns[CONN_B].need_reset ? 1 : 0;
    out->prio_a = conns[CONN_A].prio ? 1 : 0;
    out->prio_b = conns[CONN_B].prio ? 1 : 0;
    out->service_on = service ? 1 : 0;
    out->test_on_a = conns[CONN_A].test_left > 0 ? 1 : 0;
    out->test_on_b = conns[CONN_B].test_left > 0 ? 1 : 0;
}
