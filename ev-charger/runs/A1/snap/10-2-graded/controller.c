#include "controller.h"

#define CAR_NONE     0
#define CAR_CHARGE   2
#define CAR_FULL     3

#define LAMP_OFF      0
#define LAMP_PLUGGED  1
#define LAMP_CHARGING 2
#define LAMP_DONE     3
#define LAMP_WAITING  4

#define MSG_NONE      0
#define MSG_ACCEPTED  1
#define MSG_REJECTED  2

#define ROOM_MIN_DA   60    /* 차 쪽 여유가 이보다 적으면 쉰다. 둘이면 이것도 나눠 쓴다 */
#define OFFER_MIN_DA  60    /* 뜨거워서 줄일 때도 이보다 낮게는 줄이지 않는다 */
#define CABLE_MIN_DA  60    /* 케이블 값의 정상 범위 하한 */
#define OFFER_MAX_DA  320   /* 출력 offer의 상한 */
#define OVER_MARGIN_DA 10   /* 측정 오차로 보고 봐주는 폭 */
#define OVER_TICKS     50   /* 과전류가 이 시간(5초)을 넘겨 이어지면 끊는다 */
#define HOME_MAX_DA  1000   /* 집 전류 입력의 정상 범위 상한 */
#define HOME_LIMIT_MIN_DA 100      /* 집 한도가 이보다 낮게 들어오면 잘못된 설정으로 보고 */
#define HOME_LIMIT_DEFAULT_DA 200  /* 한도를 이 값으로 본다 */
#define RAMP_DA         1    /* 집 여유가 늘 때 한 주기에 올리는 전류 (1초에 1.0A) */
#define LOAD_HOLD_TICKS 600  /* 센서가 이상해도 충전 중이면 이 시간(60초)은 마지막 정상값을 쓴다 */
#define RESUME_TICKS    100  /* 쉬다가 여유가 이 시간(10초) 이어지면 다시 충전한다 */
#define LONG_REST_TICKS 3000 /* 자주 쉬면 쉬기 시작한 때부터 이 시간(5분)은 쉰다 */
#define REST_WINDOW_TICKS 36000 /* 이 시간(1시간) 안에 세 번째 쉬면 자주 쉬는 것 */
#define YIELD_TICKS     10   /* 충전 중인 차의 전류를 먼저 줄이고 이 시간(1초) 뒤에 옆 차를 붙인다 */
#define RESUME_GAP_TICKS 100 /* 함께 쉬던 두 대는 A가 붙고 이 시간(10초) 뒤에 B를 붙인다 */
#define START_GAP_TICKS  300 /* 같은 순간에 시작한 두 대는 A가 붙고 이 시간(30초) 뒤에 B를 붙인다 */
#define REFILL_TICKS    6000 /* 다 찼던 차가 다시 시작하면 충전 중인 옆 차에 이 시간(10분) 뒤에 끼어든다 */
#define WAIT_TICKS     600  /* 차가 이 시간(60초) 안에 준비되지 않으면 요청을 취소한다 */
#define CARD_MAX       50   /* 등록된 카드의 번호는 1부터 이 값까지 */
#define CARD_TICKS     6000 /* 카드를 대고 이 시간(10분) 안에 시작 버튼을 누르지 않으면 카드를 잊는다 */
#define CARD_MSG_TICKS 20   /* 카드를 바로 떼어도 안내를 볼 수 있게 이 시간(2초)은 보여 준다 */
#define CHOOSE_TICKS   300  /* 카드가 옆 커넥터에 쓸 것일 수도 있으면 예약 충전을 이 시간(30초) 늦춘다 */
#define FAULT_NONE     0
#define FAULT_LEAK     1
#define FAULT_HEAT     2
#define TEMP_FAULT_DC  900   /* 이 온도(90도)를 넘으면 고장으로 끊는다 */
#define TEMP_HOT_DC    800   /* 이 온도(80도)를 넘으면 전류를 절반으로 줄이고 */
#define TEMP_COOL_DC   750   /* 이 온도(75도) 밑으로 식으면 되돌린다 */
#define FAULT_CLEAR_TICKS 600 /* 고장의 원인이 없어지고 이 시간(1분) 뒤에 다시 쓴다 */
#define FAULT_REPEATS  3     /* 고장이 이만큼 되풀이되면 리셋 버튼을 기다린다 */
#define SUN_MIN_DA     60    /* 태양광에서 남는 전류가 이보다 적으면 태양광 모드인 차는 기다린다 */
#define SUN_MAX_DA     500   /* 태양광 입력의 정상 범위 상한 */
#define SUN_RESUME_TICKS 600 /* 태양광을 기다리던 차는 6A 이상이 이 시간(60초) 이어지면 충전한다 */
#define SUN_GRACE_TICKS 6000 /* 충전하다 모자라지면 이 시간(10분)까지는 사 온 전기를 보태 6A로 잇는다 */
#define CLOCK_BACK_MIN 60    /* 시계가 이만큼까지 뒤로 간 것은 하루가 지난 것이 아니라 고쳐 맞춘 것으로 본다 */
#define PRIO_PARTS     3     /* 한쪽만 우선이면 여유를 이만큼으로 나눠 하나만 옆 차에 주고 나머지는 우선 쪽에 */
#define CEDE_SUN       1     /* 태양광에 묶인 옆 차에 양보 */
#define CEDE_PRIO      2     /* 우선이 걸린 옆 차에 양보 */
#define POWER_HOLD_TICKS 3000 /* 정전 뒤 이어서 하는 충전은 전기가 들어오고 이 시간(5분) 뒤에 한다 */
#define POWER_GAP_TICKS 600  /* 이어서 할 차가 둘이면 하나가 붙고 이 시간(1분) 뒤에 다른 하나를 붙인다 */
#define TEST_DA        60    /* 정비 모드의 시험 전류. 줄이지도 늘리지도 않는다 */
#define TEST_TICKS     1200  /* 시험 전류를 내보내는 시간(2분) */
#define DAY_MIN       1440  /* 하루의 분. 시각 입력의 정상 범위는 이보다 작다 */

typedef struct {
    uint8_t session;     /* 시작 버튼이나 예약으로 충전이 허락된 상태 */
    uint8_t by_sched;    /* 이번 요청은 예약이 건 것 */
    uint8_t sched_used;  /* 이번(시간 밖이면 다음) 예약 시간에는 이미 충전했거나 사람이 취소해서,
                          * 예약이 걸지 않음. 그 시간이 끝나면 지운다 */
    uint8_t sched_prev;  /* 지난 주기에 예약이 켜져 있었음 */
    uint8_t open_prev;   /* 지난 주기가 예약 시간 안이었음 */
    uint8_t sched_wait;  /* 지난 주기에 예약 시각을 기다리고 있었음 */
    uint8_t started;     /* 이번 요청으로 전기를 준 적이 있음 */
    uint8_t done;        /* 다 찼음. 차를 뽑거나 다시 시작할 때까지 유지 */
    uint8_t start_prev;  /* 지난 주기의 시작 버튼 */
    uint8_t stop_prev;   /* 지난 주기의 정지 버튼 */
    uint8_t held_stop;   /* 시작 버튼을 누른 채 정지로 멈췄고, 시작을 아직 떼지 않음 */
    uint8_t over_ticks;  /* 과전류가 이어진 주기 수 */
    uint16_t wait_ticks; /* 차가 준비되기를 이어서 기다린 주기 수 */
    uint8_t on;          /* 지난 주기에 충전 중이었음 */
    uint8_t resting;     /* 집 여유가 모자라 쉬는 중. 다시 충전하거나 요청이 끝날 때까지 유지 */
    uint8_t long_rest;   /* 이번에는 5분을 채워 쉬어야 함 */
    uint16_t rest_age[2]; /* 충전하다 쉬기 시작한 뒤 지난 주기 수. 최근 것, 그 앞의 것 */
    uint8_t was_full;    /* 이 차가 다 찬 뒤로 아직 다시 충전한 적이 없음 */
    uint16_t refill_wait; /* 다 찼던 차가 옆 차에 끼어들 때까지 남은 주기 수 */
    uint16_t gap_wait;   /* 옆 차가 먼저 붙은 뒤 이 차를 붙일 때까지 남은 주기 수 */
    uint8_t joining;     /* 붙기 직전이라 옆 차의 전류를 이미 나눠 놓음 */
    uint8_t yield_wait;  /* 옆 차가 줄인 전류를 따라올 때까지 남은 주기 수 */
    int32_t offer;       /* 지난 주기에 내보낸 전류 */
    uint8_t offer_pos;   /* offers에 다음으로 쓸 자리 */
    int16_t offers[OVER_TICKS]; /* 최근 5초 동안 내보낸 전류 */
    uint8_t user;        /* 이 커넥터에 인증된 카드. 0은 없음 */
    uint8_t locked;      /* 충전을 시작한 뒤 그 카드를 다시 대지 않았음 */
    uint8_t lost;        /* 잠긴 채 차가 없어진 적이 있음. 다른 차일 수 있으므로 카드를 다시 댈 때까지
                          * 충전하지 않는다 */
    uint8_t used;        /* 인증된 카드로 충전 요청이 걸린 적이 있음. 10분이 지나도 잊지 않는다 */
    uint8_t resume_user; /* 예약 충전을 카드로 멈춘 사람. 이번 예약 시간이 끝나면 다시 인증한다 */
    uint16_t movable;    /* 버튼 없이 예약에 맡긴 카드를 잊을 때까지 남은 주기 수. 그동안은 옆 커넥터의
                          * 시작 버튼으로 옮길 수도 있다. 이 커넥터의 버튼을 누르면 0 */
    uint16_t choose_wait; /* 카드가 어느 커넥터에 쓸 것인지 기다리느라 예약 충전을 늦추는 남은 주기 수 */
    uint32_t plug_age;   /* 차가 꽂힌 뒤 지난 주기 수 */
    uint8_t fault;       /* 고장 표시. 고장인 동안은 충전하지 않고, locked여도 잠금 장치는 풀어 둔다 */
    uint8_t fault_prev;  /* 지난 주기의 fault */
    uint8_t fault_count; /* 지금 꽂힌 차에서 마지막 리셋 뒤로 고장 난 횟수 */
    uint8_t need_reset;  /* 고장이 되풀이돼 리셋 버튼을 기다림 */
    uint16_t fault_wait; /* 원인이 없어진 뒤 고장을 풀 때까지 남은 주기 수 */
    uint8_t interrupted; /* 충전하다 고장으로 끊긴 요청. 다시 충전하거나 요청이 끝날 때까지 유지 */
    uint8_t hot;         /* 80도를 넘은 뒤 아직 75도 밑으로 식지 않음 */
    int32_t hot_cap;     /* 뜨거운 동안 넘기지 않을 전류. 0은 아직 정하지 않음 */
    uint8_t recovering;  /* 식어서 줄였던 전류를 천천히 되돌리는 중. 태양광 모드에서 벗어날 때와
                          * 우선 충전으로 나눌 때도 쓴다 */
    uint8_t solar;       /* 태양광에서 남는 전류까지만 줘야 함 (태양광 모드이고 예약 시간이 아님) */
    uint8_t sun_rest;    /* 태양광이 모자라 기다리는 중. 다시 충전하거나 요청이 끝날 때까지 유지 */
    uint16_t grid_ticks; /* 충전을 잇느라 모자란 태양광에 사 온 전기를 보탠 주기 수의 합. 태양광을
                          * 기다리게 되면 지운다 */
    int16_t begun_min;   /* 이번 요청을 건 시각. 음수는 아직 모름 */
    uint8_t ceded;       /* 둘에게 6A씩 줄 여유가 없어 옆 차에 양보하고 쉬는 중. CEDE_SUN, CEDE_PRIO */
    uint8_t prio;        /* 우선 충전이 걸려 있음. 예약과 태양광 설정을 무시한다. 요청이 끝나거나
                          * 리셋을 기다리게 되면 풀리고, 옆 차에 걸면 옮겨 간다 */
    uint8_t prio_prev;   /* 지난 주기의 우선 충전 버튼 */
    uint8_t resumed;     /* 정전 전의 기록으로 되살린 뒤 아직 다시 붙지 않음 */
    uint16_t power_hold; /* 되살린 충전을 다시 해도 될 때까지 남은 주기 수 */
    uint8_t hold_user;   /* 이어서 하기를 기다리는 동안 카드로 멈춘 사람. 5분이 되기 전에 시작 버튼을
                          * 누르면 카드를 다시 대지 않아도 이어서 하기로 되돌린다 */
    int16_t extend_end;  /* 정전된 시간만큼 늦춘 이번 예약의 끝 시각. 음수는 없음 */
    uint8_t test_prev;   /* 지난 주기의 시험 버튼 */
    uint16_t test_left;  /* 시험 전류를 더 내보낼 주기 수. 0은 시험이 없음 */
    uint8_t test_wait;   /* 옆 차가 줄인 전류를 따라와 시험을 시작할 때까지 남은 주기 수 */
    uint8_t testing;     /* 시험 전류를 내보내는 중. 손님의 충전(on)과는 함께 켜지지 않는다 */
    uint8_t test_stop;   /* 시험을 멈춘 정지 버튼을 아직 떼지 않음. 손님의 충전 요청에는 듣지 않는다 */
    uint8_t test_rest;   /* 시험이 끝난 뒤 손님의 충전을 붙여도 될 때까지 남은 주기 수 */
} conn_t;

/* 리더에 댔지만 아직 어느 커넥터에도 쓰지 않은 카드 */
typedef struct {
    uint8_t card;        /* 0은 없음 */
    uint16_t left;       /* 잊을 때까지 남은 주기 수 */
} pending_t;

#define CONNS 2

/* 두 커넥터가 함께 쓰는 카드 리더의 상태 */
typedef struct {
    int32_t card_prev;   /* 지난 주기에 대고 있던 카드 */
    uint8_t msg;         /* 마지막 카드의 안내 */
    uint8_t msg_ticks;   /* 안내를 더 보여 줄 주기 수 */
    pending_t pending[CONNS]; /* 최근에 댄 것이 앞 */
    uint8_t last;        /* 마지막으로 받아들인 카드 */
} reader_t;

/* 두 커넥터가 함께 쓰는 집 전류의 상태 */
typedef struct {
    uint8_t room_ticks;  /* 집 여유가 6A 이상으로 이어진 주기 수 */
    int32_t ramp;        /* 차 한 대의 몫 가운데 지금까지 쓰기로 한 전류 */
    int32_t last_load;   /* home_load_da의 마지막 정상값 */
    uint8_t load_known;  /* 정상값이 들어온 적이 있음 */
    uint16_t bad_ticks;  /* home_load_da가 비정상으로 이어진 주기 수 */
    int32_t sun;         /* 태양광에서 남는 전류. 입력이 이상하면 0 */
    uint16_t sun_ticks;  /* 태양광이 6A 이상으로 이어진 주기 수 */
    int32_t sun_ramp;    /* 태양광 모드인 차 한 대의 몫 가운데 지금까지 쓰기로 한 전류 */
    uint8_t pair_ticks;  /* 집 여유가 둘 다 6A 이상 받을 만큼으로 이어진 주기 수 */
    uint8_t cede_wait;   /* 충전하던 차가 양보하고 끊은 뒤 옆 차를 붙일 때까지 남은 주기 수 */
    uint8_t split;       /* 지난 주기에 우선 충전 때문에 다르게 나눴음 */
} home_t;

/* 커넥터 하나의 이번 주기 입력 */
typedef struct {
    int32_t car;
    uint8_t start;
    uint8_t stop;
    int32_t cable;
    int32_t meas;
    uint8_t leak;
    int32_t temp;
    uint8_t solar;       /* 태양광 모드가 켜져 있음 */
    uint8_t day_over;    /* 이번 주기에 시각이 이번 요청을 건 시각을 다시 지났음 */
    uint8_t sched;       /* 예약이 켜져 있음 */
    uint8_t sched_open;  /* 예약이 켜져 있고 지금이 그 시간 안임 */
    uint8_t sched_armed; /* 예약이 켜져 있고 충전할 시간이 하루 중 언젠가 있음 */
    int32_t sched_start;
    int32_t sched_end;
    uint8_t pressed;     /* 이번 주기에 시작 버튼을 새로 눌렀음 */
    uint8_t stop_pressed; /* 이번 주기에 정지 버튼을 새로 눌렀음 */
    uint8_t prio;        /* 우선 충전 버튼 */
    uint8_t prio_pressed; /* 이번 주기에 우선 충전 버튼을 새로 눌렀음 */
    uint8_t test;        /* 시험 버튼 */
    uint8_t test_pressed; /* 이번 주기에 정비 모드에서 시험 버튼을 새로 눌렀음 */
} conn_in_t;

#define CONN_INIT { .start_prev = 1, .stop_prev = 1, .prio_prev = 1, .test_prev = 1, .extend_end = -1, \
                    .rest_age = { UINT16_MAX, UINT16_MAX } }

static conn_t conns[CONNS] = { CONN_INIT, CONN_INIT };
static home_t home;
static reader_t reader;
static uint8_t reset_prev = 1;  /* 지난 주기의 리셋 버튼 */
static int32_t clock_prev = -1; /* 마지막으로 읽은 정상 시각. 음수는 아직 모름 */
static uint8_t booted;          /* 전원이 들어온 뒤 첫 주기가 지났음 */

void ctrl_init(void)
{
    uint8_t i;

    /* 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것으로 치지 않는다. */
    for (i = 0; i < CONNS; i++)
        conns[i] = (conn_t)CONN_INIT;
    home = (home_t){ 0 };
    reader = (reader_t){ 0 };
    reset_prev = 1;
    clock_prev = -1;
    booted = 0;
}

/* 고장을 알아내고 푼다. 표시 중에 원인이 다시 생기면 같은 고장으로 보고 1분을 처음부터 잰다. */
static void update_fault(conn_t *c, const conn_in_t *in, uint8_t reset_pressed)
{
    uint8_t cause = in->leak ? FAULT_LEAK : in->temp > TEMP_FAULT_DC ? FAULT_HEAT : FAULT_NONE;

    c->fault_prev = c->fault;
    if (in->car == CAR_NONE)
        c->fault_count = 0;     /* 새로 꽂으면 새로 센다. 이미 리셋을 기다리는 것은 그대로 둔다 */
    if (cause != FAULT_NONE) {
        if (c->fault == FAULT_NONE && in->car != CAR_NONE && ++c->fault_count >= FAULT_REPEATS)
            c->need_reset = 1;
        if (c->fault == FAULT_NONE || cause == FAULT_LEAK)  /* 둘 다면 누설을 보여 준다 */
            c->fault = cause;
        c->fault_wait = FAULT_CLEAR_TICKS;
    } else if (c->need_reset) {
        if (reset_pressed) {    /* 원인이 남아 있을 때 누른 것은 듣지 않는다 */
            c->fault = FAULT_NONE;
            c->fault_count = 0;
            c->need_reset = 0;
        }
    } else if (c->fault == FAULT_LEAK && in->car != CAR_NONE && c->plug_age == 0) {
        c->fault = FAULT_NONE;  /* 누설이 있던 차를 뽑고 새로 꽂았으므로 남은 1분을 기다리지 않는다 */
        c->fault_wait = 0;
    } else if (c->fault_wait > 0) {
        c->fault_wait--;
    } else {
        c->fault = FAULT_NONE;
    }
}

/* 뜨거울 때 줄 전류. 차가 6A 밑으로는 제대로 충전하지 못하므로 그 밑으로는 줄이지 않는다. */
static int32_t half_offer(int32_t offer)
{
    return offer / 2 > OFFER_MIN_DA ? offer / 2 : OFFER_MIN_DA;
}

/* 온도에 따라 전류를 줄일지 정한다. */
static void update_heat(conn_t *c, const conn_in_t *in)
{
    if (in->temp < TEMP_COOL_DC) {
        if (c->hot)
            c->recovering = 1;
        c->hot = 0;
        c->hot_cap = 0;
    } else if (in->temp > TEMP_HOT_DC && !c->hot) {
        c->hot = 1;
        c->recovering = 0;
        c->hot_cap = c->offer > 0 ? half_offer(c->offer) : 0;
    }
}

/* 옆 차가 실제로 쓰고 있을 수 있는 전류. 줄인 전류를 따라오는 데 1초까지 걸린다고 본다. */
static int32_t recent_offer(const conn_t *c)
{
    int32_t peak = 0;
    uint8_t i;

    if (!c->on)
        return 0;
    for (i = 1; i <= YIELD_TICKS; i++) {
        int32_t offer = c->offers[(c->offer_pos + OVER_TICKS - i) % OVER_TICKS];

        if (offer > peak)
            peak = offer;
    }
    return peak;
}

/* 뜨거운 커넥터의 전류를 줄이고, 식은 뒤에는 천천히 되돌린다. 되돌릴 때는 옆 차(other)가 전류를
 * 줄여 자리가 난 만큼만 올린다. */
static int32_t limit_heat(conn_t *c, const conn_t *other, int32_t room, int32_t offer)
{
    if (c->hot) {
        if (c->hot_cap == 0)    /* 뜨거운 채로 충전을 시작하면 줄 수 있는 전류의 절반부터 */
            c->hot_cap = half_offer(offer);
        if (offer > c->hot_cap)
            offer = c->hot_cap;
    }
    if (c->recovering) {
        int32_t top = c->offer + RAMP_DA;

        if (top > room - recent_offer(other))
            top = room - recent_offer(other);
        if (top < c->offer)
            top = c->offer;
        if (c->on && offer > top)
            offer = top;
        else
            c->recovering = 0;
    }
    return offer;
}

/* 집 전체 한도에서 다른 전기 제품 몫을 뺀, 차들이 합쳐서 써도 되는 전류를 room에 쓴다.
 * 여유를 알 수 없으면 0을 돌려주고 room은 0이 된다. 다른 제품의 전류가 비정상이면
 * 충전 중인 차나 시험(on)이 있을 때만 60초까지 마지막 정상값을 쓴다. */
static uint8_t home_room(const ctrl_in_t *in, uint8_t on, int32_t *room)
{
    int32_t limit = in->home_limit_da;

    if (in->home_load_da >= 0 && in->home_load_da <= HOME_MAX_DA) {
        home.last_load = in->home_load_da;
        home.load_known = 1;
        home.bad_ticks = 0;
    } else if (home.bad_ticks <= LOAD_HOLD_TICKS) {
        home.bad_ticks++;
    }

    *room = 0;
    if (limit < 0 || limit > HOME_MAX_DA)
        return 0;
    if (home.bad_ticks > 0 && (!on || !home.load_known || home.bad_ticks > LOAD_HOLD_TICKS))
        return 0;
    if (limit < HOME_LIMIT_MIN_DA)
        limit = HOME_LIMIT_DEFAULT_DA;
    *room = limit - home.last_load;
    return 1;
}

/* 태양광 입력을 읽고, 어느 커넥터가 태양광에 묶이는지와 사 온 전기를 보탠 시간을 갱신한다.
 * 보탠 시간은 충전하는 사이에 해가 다시 났어도 이어서 센다. */
static void update_sun(int32_t spare, const conn_in_t *ci)
{
    uint8_t was_on = 0;     /* 지난 주기에도 태양광에 묶여 충전하던 차가 있음 */
    uint8_t i;

    home.sun = spare >= 0 && spare <= SUN_MAX_DA ? spare : 0;
    if (home.sun < SUN_MIN_DA)
        home.sun_ticks = 0;
    else if (home.sun_ticks <= SUN_RESUME_TICKS)
        home.sun_ticks++;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        /* 예약 시간에는 예약이 먼저고, 우선 충전이면 태양광 설정이 없는 것으로 본다. */
        uint8_t solar = ci[i].solar && !ci[i].sched_open && !c->prio;

        if (c->solar && !solar)
            c->recovering = 1;  /* 묶여 있던 전류를 한꺼번에 올리지 않는다 */
        was_on |= c->on && c->solar;
        c->solar = solar;
        if (!solar)
            c->grid_ticks = 0;
        else if (c->on && home.sun < SUN_MIN_DA && c->grid_ticks <= SUN_GRACE_TICKS)
            c->grid_ticks++;
    }
    if (!was_on)
        home.sun_ramp = SUN_MAX_DA;     /* 새로 묶이는 차는 천천히 올릴 것이 없다 */
}

/* 충전하려는 차가 태양광이 모자라 기다려야 하면 1. */
static uint8_t wait_for_sun(conn_t *c)
{
    if (!c->solar)
        return 0;
    if (home.sun >= SUN_MIN_DA)
        return c->sun_rest && home.sun_ticks <= SUN_RESUME_TICKS;
    if (c->on && c->grid_ticks <= SUN_GRACE_TICKS)
        return 0;
    c->sun_rest = 1;
    c->grid_ticks = 0;
    return 1;
}

/* 태양광에 묶인 차 한 대의 몫. 그런 차가 둘이면 집 여유처럼 반씩 나눈다. 모자라면 사 온 전기를
 * 보태 합쳐서 6A로 한다. */
static int32_t sun_share(uint8_t both)
{
    int32_t total = home.sun > SUN_MIN_DA ? home.sun : SUN_MIN_DA;

    return both && conns[0].solar && conns[1].solar ? total / CONNS : total;
}

static uint8_t minute_ok(int32_t t)
{
    return t >= 0 && t < DAY_MIN;
}

/* 지난 주기와 이번 주기(now) 사이에 시각이 mark를 지났으면(새로 그 시각이 된 것 포함) 1. */
static uint8_t clock_passed(int32_t mark, int32_t now)
{
    int32_t step;

    if (mark < 0 || clock_prev < 0 || !minute_ok(now) || now == clock_prev)
        return 0;
    step = (now - clock_prev + DAY_MIN) % DAY_MIN;
    return now == mark ||
           (step < DAY_MIN - CLOCK_BACK_MIN && (now - mark + DAY_MIN) % DAY_MIN < step);
}

/* 시각 t가 start부터 end 전까지의 시간 안이면 1. 자정을 넘길 수 있다. */
static uint8_t in_window(int32_t start, int32_t end, int32_t t)
{
    return start < end ? t >= start && t < end : t >= start || t < end;
}

static uint8_t in_schedule(const conn_in_t *in, int32_t now)
{
    return in->sched_armed && minute_ok(now) && in_window(in->sched_start, in->sched_end, now);
}

/* 예약 입력을 읽는다. 시작 시각은 포함하고 끝 시각은 포함하지 않는다. 시작과 끝이 같으면
 * 길이가 0이고, 시각이 이상하면 알 수 없으므로 둘 다 시간 밖으로 본다. */
static void read_schedule(conn_in_t *in, int32_t on, int32_t start, int32_t end, int32_t now)
{
    in->sched = on != 0;
    in->sched_armed = on != 0 && minute_ok(start) && minute_ok(end) && start != end;
    in->sched_start = start;
    in->sched_end = end;
    in->sched_open = in_schedule(in, now);
}

/* 정전 때 끊긴 예약 충전은 정전된 시간만큼 끝 시각을 넘겨서도 예약 시간으로 본다. 그 충전에만
 * 해당하므로 요청이 끝나거나 차를 뽑으면 없어진다. */
static void extend_schedule(conn_t *c, conn_in_t *in, int32_t now)
{
    if (c->extend_end < 0)
        return;
    if (!in->sched_armed || in->car == CAR_NONE || (!c->session && c->hold_user == 0) ||
        clock_passed(c->extend_end, now))
        c->extend_end = -1;
    else if (minute_ok(now))
        in->sched_open = 1;
}

/* 지금부터 이번 예약(늦춘 것 포함)이 끝날 때까지 남은 시간(분). 예약 시간 안일 때만 쓴다. */
static int32_t sched_left(const conn_t *c, const conn_in_t *in, int32_t now)
{
    int32_t left = in_schedule(in, now) ? (in->sched_end - now + DAY_MIN) % DAY_MIN : 0;
    int32_t extended = c->extend_end >= 0 ? (c->extend_end - now + DAY_MIN) % DAY_MIN : 0;

    return extended > left ? extended : left;
}

/* 새 충전 요청을 건다. */
static void begin_session(conn_t *c, uint8_t by_sched)
{
    c->session = 1;
    c->used = 1;
    c->by_sched = by_sched;
    c->started = 0;
    c->done = 0;
    c->wait_ticks = 0;
    c->hot_cap = 0;
    c->grid_ticks = 0;
    c->begun_min = -1;
    c->refill_wait = c->was_full ? REFILL_TICKS : 0;
    if (c->power_hold > 0 && c->user == c->hold_user) {
        /* 이어서 하기를 기다리다 멈춘 사람이 다시 건 것은 이어서 하는 것이므로 5분을 마저 기다린다. */
        c->started = 1;
        c->interrupted = 1;
    } else if (!by_sched) { /* 사람이 지금 새로 건 것은 정전 뒤에 이어서 하는 것이 아니다 */
        c->resumed = 0;
        c->power_hold = 0;
    }
}

/* 커넥터 하나의 정전 직전 출력 */
typedef struct {
    int32_t lamp;
    int32_t user;
    int32_t prio;
    int32_t fault;
    int32_t need_reset;
} saved_t;

/* 전원이 들어온 첫 주기에 정전 직전의 상태를 되살린다. outage는 정전된 시간(분). */
static void restore(conn_t *c, const conn_in_t *in, const saved_t *s, int32_t outage, int32_t now)
{
    uint8_t charging = s->lamp == LAMP_CHARGING;
    uint8_t in_sched = 0;       /* 예약 시간 안에 정전됐음 */
    uint8_t same_sched = 0;     /* 그 예약 시간이 아직 끝나지 않았음 */

    if (s->fault == FAULT_LEAK || s->fault == FAULT_HEAT || s->need_reset == 1) {
        /* 몇 번째 고장이었는지는 기록에 없다. 적어도 한 번은 났다. */
        c->need_reset = s->need_reset == 1;
        c->fault = s->fault == FAULT_HEAT ? FAULT_HEAT : FAULT_LEAK;
        c->fault_count = c->need_reset ? FAULT_REPEATS : 1;
        c->fault_wait = FAULT_CLEAR_TICKS;
    }
    if (in->car == CAR_NONE)
        return;     /* 정전된 사이에 차를 뺐다. 다음에 꽂는 차는 다른 차일 수 있다 */
    c->plug_age = 1;            /* 새로 꽂은 것이 아니다 */

    if (in->sched_armed && minute_ok(now) && outage >= 0) {
        int32_t cut = ((now - outage) % DAY_MIN + DAY_MIN) % DAY_MIN;   /* 정전된 시각 */
        int32_t left;           /* 정전된 때 예약 시간이 끝나기까지 남아 있던 시간 */

        /* 분 단위로 버려져 예약이 시작되기 직전에 정전된 것처럼 보일 수 있다. */
        if (charging && (cut + 1) % DAY_MIN == in->sched_start)
            cut = in->sched_start;
        left = (in->sched_end - cut + DAY_MIN) % DAY_MIN;
        in_sched = in_window(in->sched_start, in->sched_end, cut);
        same_sched = in_sched && left > outage;
        if (in_sched && charging)
            c->extend_end = (int16_t)((now + left) % DAY_MIN);
    }

    if (s->lamp == LAMP_DONE) {
        c->done = 1;
        c->was_full = 1;
        c->sched_used = same_sched;
    }
    if (s->user < 1 || s->user > CARD_MAX)
        return;
    c->user = (uint8_t)s->user;
    c->used = 1;
    c->resumed = 1;
    c->power_hold = POWER_HOLD_TICKS;
    if (charging || s->lamp == LAMP_WAITING) {
        /* 예약 시각을 기다리던 것이면 요청도 잠금도 아직 없었다. */
        uint8_t waiting = !charging && in->sched_armed && !in_sched && s->prio != 1;

        c->session = charging || !in->sched || same_sched || s->prio == 1;
        c->by_sched = in->sched && s->prio != 1;
        c->prio = c->session && s->prio == 1;
        c->locked = !waiting;
        /* 차가 전기를 다시 요구하기까지 시간이 걸려도 취소로 보지 않는다. */
        c->started = c->session;
        c->interrupted = c->session;
    } else {
        /* 다 찼거나 고장이면 잠긴 채였다. 그 밖에는 예약 시간에 사람이 멈춘 것이다. */
        c->locked = s->lamp == LAMP_DONE || s->fault != FAULT_NONE;
        c->sched_used = same_sched;
    }
}

static void restore_all(const ctrl_in_t *in, const conn_in_t *ci)
{
    const saved_t saved[CONNS] = {
        { in->saved_lamp_a, in->saved_user_a, in->saved_prio_a, in->saved_fault_a, in->saved_need_reset_a },
        { in->saved_lamp_b, in->saved_user_b, in->saved_prio_b, in->saved_fault_b, in->saved_need_reset_b },
    };
    uint8_t i;

    for (i = 0; i < CONNS; i++)
        restore(&conns[i], &ci[i], &saved[i], in->outage_min, in->clock_min);
    if (conns[0].prio)
        conns[1].prio = 0;      /* 한 대에만 걸 수 있다 */
    /* 버튼처럼, 전원이 들어올 때 이미 대고 있던 카드는 새로 댄 것으로 치지 않는다. */
    reader.card_prev = in->card_id;
}

/* 정전 뒤에 이어서 할 차가 아직 기다려야 하면 1. */
static uint8_t wait_for_power(conn_t *c)
{
    if (c->power_hold > 0) {
        /* 태양광에 묶인 차는 5분이 지났을 때 태양광을 기다리던 차와 똑같이 시작한다. */
        if (--c->power_hold == 0 && c->session && c->solar)
            c->sun_rest = 1;
        return 1;
    }
    return c->resumed && c->gap_wait > YIELD_TICKS;
}

/* 버튼을 새로 눌렀는지 알아낸다. service는 정비 모드인지. */
static void read_buttons(conn_t *c, conn_in_t *in, uint8_t service)
{
    in->test_pressed = service && in->test && !c->test_prev && !in->stop;
    c->test_prev = in->test;
    /* 시험을 멈추려고 누른 정지는 그 커넥터에 걸려 있던 손님의 요청이나 예약을 취소하지 않는다. */
    if (!in->stop)
        c->test_stop = 0;
    else if (c->test_left > 0 || c->testing)
        c->test_stop = 1;
    if (c->test_stop) {
        c->test_left = 0;
        in->stop = 0;
    }
    in->stop_pressed = in->stop && !c->stop_prev;
    if (!in->start || in->car == CAR_NONE || c->locked)
        c->held_stop = 0;
    /* 시작을 누른 채 정지로 멈췄다면 정지를 떼는 순간도 시작을 누른 것으로 친다. */
    in->pressed = in->start && (!c->start_prev || (c->held_stop && c->stop_prev && !in->stop));
    c->start_prev = in->start;
    c->stop_prev = in->stop;
    in->prio_pressed = in->prio && !c->prio_prev;
    c->prio_prev = in->prio;
}

/* 충전을 시작한 카드를 다시 댔다. 충전을 멈추고 잠금을 푼다. */
static void release(conn_t *c, const conn_in_t *in)
{
    /* 예약 시간에 충전하다 멈춘 것이면 다음 예약은 그대로 둔다. */
    c->hold_user = c->session && c->power_hold > 0 ? c->user : 0;
    c->resume_user = c->session && (in->sched_open || c->open_prev) ? c->user : 0;
    c->session = 0;
    c->held_stop = 0;
    c->sched_used = in->sched_open;
    c->user = 0;
    c->locked = 0;
    c->lost = 0;
    c->movable = 0;
    c->choose_wait = 0;
}

static void forget_pending(uint8_t slot)
{
    if (slot == 0)
        reader.pending[0] = reader.pending[1];
    reader.pending[1] = (pending_t){ 0 };
}

static void forget_card(uint8_t card)
{
    if (reader.pending[1].card == card)
        forget_pending(1);
    if (reader.pending[0].card == card)
        forget_pending(0);
}

/* 카드를 새로 댔을 때의 처리. 안내를 돌려준다. */
static uint8_t tap_card(int32_t id, const conn_in_t *ci)
{
    uint8_t card;
    uint8_t mine = 0;
    uint8_t replug = 0;     /* 이 카드로 잠근 차가 이미 뽑혔음 */
    uint8_t i;

    if (id < 1 || id > CARD_MAX)
        return MSG_REJECTED;
    card = (uint8_t)id;

    for (i = 0; i < CONNS; i++)
        if (conns[i].locked && conns[i].user == card) {
            mine = 1;
            replug |= conns[i].lost;
        }
    if (mine) {
        /* 같은 카드로 걸어 놓고 아직 시작 못 한 옆 커넥터의 요청도 함께 멈춘다. */
        for (i = 0; i < CONNS; i++)
            if (conns[i].user == card && (conns[i].locked || conns[i].session))
                release(&conns[i], &ci[i]);
        forget_card(card);
        if (!replug)
            return MSG_ACCEPTED;
        /* 멈출 충전이 없으므로 잠금을 푸는 것과 함께 새 충전에 쓸 카드로도 받는다. */
    }
    if (!mine && conns[0].locked && conns[1].locked)
        return MSG_REJECTED;    /* 둘 다 남이 쓰는 중이라 이 카드로 할 수 있는 일이 없다 */

    forget_card(card);
    reader.pending[1] = reader.pending[0];
    reader.pending[0] = (pending_t){ .card = card, .left = CARD_TICKS };
    return MSG_ACCEPTED;
}

/* 카드 리더를 읽어 안내를 갱신하고, 오래된 카드를 잊는다. */
static void read_card(int32_t id, const conn_in_t *ci)
{
    uint8_t i;

    for (i = CONNS; i-- > 0; )
        if (reader.pending[i].card != 0 && --reader.pending[i].left == 0)
            forget_pending(i);

    if (id != 0 && id != reader.card_prev) {    /* 계속 대고 있는 것은 한 번으로 친다 */
        reader.msg = tap_card(id, ci);
        if (reader.msg == MSG_ACCEPTED)
            reader.last = (uint8_t)id;
        reader.msg_ticks = CARD_MSG_TICKS;
    } else if (reader.msg_ticks > 0) {
        reader.msg_ticks--;
    }
    if (id == 0 && reader.msg_ticks == 0)
        reader.msg = MSG_NONE;
    reader.card_prev = id;
}

/* 버튼을 눌렀고, 인증된 카드가 있어야 하는데 없음. 예약을 켠 커넥터는 시작 버튼 없이도 충전을 걸어
 * 둔 것이므로 우선 충전 버튼만 눌러도 된다. */
static uint8_t wants_card(const conn_t *c, const conn_in_t *in)
{
    if (c->user != 0 || in->car == CAR_NONE || in->stop)
        return 0;
    return (in->pressed && (in->sched ? in->sched_armed : in->car != CAR_FULL)) ||
           (in->prio_pressed && !c->need_reset && in->sched_armed && in->car != CAR_FULL);
}

/* 시작 버튼이나 우선 충전 버튼을 누른 커넥터에 카드를 인증한다. */
static void assign_by_button(const conn_in_t *ci)
{
    uint8_t want[CONNS];
    uint8_t i;

    for (i = 0; i < CONNS; i++) {
        want[i] = wants_card(&conns[i], &ci[i]);
        if (want[i] && conns[i].hold_user != 0 &&
            (reader.pending[0].card == 0 || reader.last == conns[i].hold_user)) {
            conns[i].user = conns[i].hold_user;     /* 그 뒤에 다른 카드를 댔으면 그 카드를 쓴다 */
            want[i] = 0;
        }
        if ((ci[i].pressed || ci[i].prio_pressed) && conns[i].user != 0) {  /* 이미 인증된 곳에 쓰겠다는 것 */
            conns[i].movable = 0;
            conns[i].choose_wait = 0;
            forget_card(conns[i].user);
        }
    }
    if (want[0] && want[1]) {
        /* 두 버튼을 함께 누르면 먼저 댄 카드를 A에. 카드가 하나면 둘 다 그 카드로 건다. */
        conns[1].user = reader.pending[0].card;
        conns[0].user = reader.pending[1].card != 0 ? reader.pending[1].card : conns[1].user;
        forget_pending(1);
        forget_pending(0);
        return;
    }
    for (i = 0; i < CONNS; i++) {
        conn_t *other = &conns[1 - i];

        if (!want[i])
            continue;
        if (reader.pending[0].card != 0) {
            conns[i].user = reader.pending[0].card;
            forget_pending(0);
        } else if (other->movable > 0 && !other->locked) {
            conns[i].user = other->user;    /* 옆 커넥터의 예약에 맡겨 둔 카드를 가져온다 */
            other->user = 0;
            other->session = 0;
            other->movable = 0;
            other->choose_wait = 0;
        }
    }
}

/* 이어서 하기를 기다리다 멈춘 커넥터를 다른 카드로 쓰면, 늦춰 둔 예약 끝 시각도 없던 것으로 한다. */
static void end_hold_user(conn_t *c, conn_in_t *in, int32_t now)
{
    if (c->hold_user == 0 || c->user == 0 || c->user == c->hold_user)
        return;
    c->hold_user = 0;
    c->extend_end = -1;
    in->sched_open = in_schedule(in, now);
}

/* 예약은 시작 버튼 없이 시작하므로, 댄 카드를 예약을 켜고 차를 꽂아 둔 커넥터에 인증한다.
 * 그런 커넥터가 둘이면 나중에 꽂은 쪽이다. */
static void assign_by_schedule(const conn_in_t *ci)
{
    while (reader.pending[0].card != 0) {
        conn_t *c = 0;
        const conn_t *other;
        uint8_t pick = 0;
        uint8_t i;

        for (i = 0; i < CONNS; i++)
            if (ci[i].car != CAR_NONE && ci[i].sched_armed && conns[i].user == 0 &&
                !conns[i].sched_used && !ci[i].stop &&
                (c == 0 || conns[i].plug_age < c->plug_age)) {
                c = &conns[i];
                pick = i;
            }
        if (c == 0)
            return;
        other = &conns[1 - pick];
        c->user = reader.pending[0].card;
        c->used = 0;
        c->movable = reader.pending[0].left;
        /* 예약 시각 전에 댄 카드는 그 시각에 바로 쓴다. */
        c->choose_wait = ci[pick].sched_open && other->user == 0 && ci[1 - pick].car != CAR_NONE ? CHOOSE_TICKS : 0;
        forget_pending(0);
    }
}

/* 우선 충전을 건다. 한 대에만 걸 수 있으므로 옆 차의 것은 풀린다. */
static void take_prio(conn_t *c)
{
    conns[0].prio = 0;
    conns[1].prio = 0;
    c->prio = 1;
}

/* 버튼과 예약, 차의 상태로 충전 요청(session)과 완료 표시(done)를 갱신한다. */
static void update_session(conn_t *c, const conn_in_t *in)
{
    uint8_t closing = c->open_prev && !in->sched_open;
    uint8_t allowed;
    uint8_t pressed;
    uint8_t urgent;     /* 우선 충전 버튼을 눌렀고 들어줄 수 있음 */

    if (!in->sched || in->car == CAR_NONE) {
        c->resume_user = 0;
    } else if (closing) {
        if (c->user == 0 && c->resume_user != 0) {
            c->user = c->resume_user;
            c->used = 1;
            c->movable = 0;
        }
        c->resume_user = 0;
    }
    /* 태양광이 모자라 하루가 지나도록 한 번도 충전하지 못했으면 카드도 없던 것으로 한다. */
    if (in->day_over && c->session && c->solar && c->sun_rest && !c->started && !c->locked) {
        c->session = 0;
        c->user = 0;
    }
    allowed = c->user != 0 && !c->lost;
    /* 잠긴 동안에는 정지 버튼으로 멈출 수 없다. 다만 누르고 있으면 새로 시작하지는 않는다. */
    pressed = in->pressed && allowed && !in->stop;
    if (c->need_reset)
        c->prio = 0;
    urgent = in->prio_pressed && allowed && !c->need_reset && in->car != CAR_NONE && in->car != CAR_FULL &&
             (!in->stop || (c->locked && c->session));

    if (c->choose_wait > 0)
        c->choose_wait--;
    if (!in->sched)
        c->by_sched = 0;    /* 예약을 끄면 이미 걸린 요청은 버튼으로 건 것처럼 이어 간다 */
    if (!in->sched || in->car == CAR_NONE || closing || (!c->sched_prev && !in->sched_open))
        c->sched_used = 0;
    /* 리셋을 기다리는 사이에 시작된 예약 시간에는 리셋해도 저절로 충전하지 않는다. 버튼은 듣는다. */
    if (in->car != CAR_NONE && in->sched_open && !c->open_prev && c->need_reset)
        c->sched_used = 1;

    if (urgent && !c->session && in->sched_armed)
        begin_session(c, 0);    /* 예약에 맡겨 둔 차는 예약 시각을 기다리지 않고 바로 충전한다 */
    if (urgent && c->session) {
        take_prio(c);
        c->by_sched = 0;
        c->wait_ticks = 0;
        c->choose_wait = 0;
    }

    if (in->car == CAR_NONE) {
        c->session = 0;
        c->done = 0;
        c->was_full = 0;
        c->hot_cap = 0;
        if (c->fault || c->fault_prev)
            c->locked = 0;  /* 고장으로 잠금이 풀린 사이에 차를 뺐다 */
        c->lost = c->locked;
        if (!c->locked)
            c->user = 0;
    } else if (in->car == CAR_FULL) {
        c->session = 0;
        c->done = 1;
        c->was_full = 1;
    } else if (in->sched && !in->sched_open && !c->prio) {
        c->session = 0;     /* 예약 시간 밖에서는 버튼을 눌러도 충전하지 않는다 */
        c->held_stop = 0;
        /* 기다리는 동안 정지를 누르면 다음 예약 시간을 건너뛴다. 시간 안에서 누른 정지가
         * 끝 시각을 넘겨 이어진 것은 치지 않는다. */
        if (in->stop_pressed && in->sched_armed && !closing && c->user != 0 && !c->locked)
            c->sched_used = 1;
    } else if (in->stop && !c->locked) {
        if (c->user != 0)   /* 카드가 없으면 건너뛸 예약도 없다 */
            c->sched_used = in->sched_armed;    /* 우선 충전이면 예약 시간 밖일 수도 있다 */
        if (c->session && in->start)
            c->held_stop = 1;
        c->session = 0;     /* 같은 주기에 누른 시작보다 정지가 우선 */
    } else {
        if (in->sched_open && !c->sched_used && !c->session && allowed && c->choose_wait == 0)
            begin_session(c, 1);
        if (!in->sched && c->sched_wait && allowed)
            begin_session(c, 0);    /* 예약 시각을 기다리던 차의 예약을 끄면 바로 충전한다 */
        if (c->fault && c->session && c->started)
            c->interrupted = 1;
        /* 고장으로 끊겨서 차가 요구를 거둔 것은 쉬는 동안과 마찬가지로 취소로 보지 않는다. */
        if (c->session && !c->resting && !c->sun_rest && !c->fault && !c->interrupted && !c->testing &&
            in->car != CAR_CHARGE) {
            /* 충전하다 요구를 거두면 바로, 아직 준비가 안 된 차는 60초 뒤에 취소.
             * 예약은 차가 늦게 준비돼도 시간 안에는 충전해야 하므로 계속 기다린다. */
            if (c->started || (!c->by_sched && ++c->wait_ticks >= WAIT_TICKS))
                c->session = 0;
        }
        if (in->car == CAR_CHARGE)
            c->wait_ticks = 0;  /* 준비된 차가 전류 여유를 기다리는 시간은 세지 않는다 */
        if (pressed && c->session && (c->resting || c->sun_rest)) {
            c->session = 0;     /* 집 여유나 태양광이 모자라 쉬는 동안 누르면 요청을 취소. 잠금은 그대로 */
            c->sched_used = in->sched_armed;
        } else if (pressed && c->session) {
            c->wait_ticks = 0;
        } else if (pressed) {
            begin_session(c, 0);
        }
        if (urgent && c->session)
            take_prio(c);       /* 시작 버튼과 함께 눌렀을 때 */
    }
    if (!c->session) {
        c->prio = 0;
        c->resting = 0;
        c->sun_rest = 0;
        c->interrupted = 0;
        c->refill_wait = 0;
        c->gap_wait = 0;
    }
    /* 충전을 시작하지 못하고 요청이 끝나면 카드도 없던 것으로. 예약은 차를 뽑을 때까지 유지. */
    if (!c->session && !c->locked && !c->held_stop && !in->sched)
        c->user = 0;
    if (in->car == CAR_NONE || c->power_hold == 0)
        c->hold_user = 0;
    if ((c->user == 0 && c->hold_user == 0) || (!c->session && c->power_hold == 0)) {
        c->resumed = 0;
        c->power_hold = 0;
    }
    if (c->user == 0)
        c->movable = 0;
    if (c->user == 0 || c->sched_used)
        c->choose_wait = 0;
    if (c->movable > 0 && --c->movable == 0 && !c->used)
        c->user = 0;    /* 10분이 지나도록 시작 버튼을 누르지도, 예약이 시작되지도 않았다 */
    c->sched_prev = in->sched;
    c->open_prev = in->sched_open;
    c->sched_wait = in->sched_armed && !in->sched_open && in->car != CAR_NONE &&
                    !c->done && !c->sched_used && !c->prio;
}

/* 집 여유가 모자라 쉬기 시작한다. */
static void begin_rest(conn_t *c)
{
    c->resting = 1;
    c->long_rest = 0;
    if (c->started && !c->sun_rest) {   /* 전기를 주지 않고 기다리던 것은 횟수에 넣지 않는다 */
        c->long_rest = c->rest_age[1] <= REST_WINDOW_TICKS;
        c->rest_age[1] = c->rest_age[0];
        c->rest_age[0] = 0;
    }
}

/* 둘이 같이 충전할 때 한 대의 몫. 여유를 반씩, 케이블은 작은 쪽에 맞춘다. */
static int32_t pair_share(const conn_in_t *ci, int32_t room)
{
    int32_t share = room / CONNS;
    uint8_t i;

    for (i = 0; i < CONNS; i++)
        if (ci[i].cable < share)
            share = ci[i].cable;
    return share;
}

/* 전기를 받은 적이 있거나 모자라서 기다린 적이 있는 요청이면 1 */
static uint8_t is_resuming(const conn_t *c)
{
    return c->started || c->resting || c->sun_rest;
}

/* 둘이 같이 충전할 때 한 대의 몫. 한쪽이 태양광에 묶이면 옆 차도 거기에 맞춘다. */
static int32_t joint_share(const conn_in_t *ci, int32_t room)
{
    int32_t share = pair_share(ci, room);

    if ((conns[0].solar || conns[1].solar) && sun_share(1) < share)
        share = sun_share(1);
    return share;
}

static uint8_t any_prio(void)
{
    return conns[0].prio || conns[1].prio;
}

/* 이 커넥터에 줄 수 있는 가장 큰 전류 */
static int32_t conn_limit(const conn_t *c, const conn_in_t *in)
{
    int32_t limit = in->cable < OFFER_MAX_DA ? in->cable : OFFER_MAX_DA;

    if (c->solar && sun_share(1) < limit)
        limit = sun_share(1);
    if (c->hot && c->hot_cap > 0 && c->hot_cap < limit)
        limit = c->hot_cap;
    return limit;
}

/* 둘이 같이 충전할 때 각각의 몫을 want에 쓴다. 한쪽만 우선이면 그쪽에 옆 차의 두 배 이상을 주고,
 * 그쪽이 케이블이나 온도 때문에 다 못 받는 것은 옆 차에 준다. */
static void joint_wants(const conn_in_t *ci, int32_t room, int32_t *want)
{
    uint8_t p = conns[1].prio ? 1 : 0;
    int32_t low;        /* 우선 쪽이 다 받을 때 옆 차의 몫 */

    if (!any_prio()) {
        want[0] = want[1] = joint_share(ci, room);
        return;
    }
    low = conn_limit(&conns[1 - p], &ci[1 - p]);
    if (low > room / PRIO_PARTS)
        low = room / PRIO_PARTS;
    want[p] = conn_limit(&conns[p], &ci[p]);
    if (want[p] > room - low)
        want[p] = room - low;
    if (conns[p].hot && conns[p].hot_cap == 0 && want[p] > half_offer(want[p]))
        want[p] = half_offer(want[p]);  /* 뜨거운 채로 시작할 전류 */
    want[1 - p] = conn_limit(&conns[1 - p], &ci[1 - p]);
    if (want[1 - p] > room - want[p])
        want[1 - p] = room - want[p];
}

/* 여유가 모자라 둘 다 6A 이상 받을 수 없으면, 우선이 걸린 차나 (우선이 없고 한 대만 태양광에 묶여
 * 있으면) 태양광 쪽에 여유를 다 주고 옆 차는 쉰다. 쉬는 차와 아직 붙이면 안 되는 차를 ready에서
 * 뺀다. */
static void update_cede(const uint8_t *demand, uint8_t *ready, const conn_in_t *ci, int32_t room)
{
    uint8_t prio = any_prio();
    uint8_t t = prio ? conns[1].prio : !conns[0].solar;     /* 여유를 다 받을 쪽 */
    conn_t *taker = &conns[t];
    conn_t *c = &conns[1 - t];
    uint8_t enough = room >= CONNS * ROOM_MIN_DA;
    uint8_t i;

    if (prio) {
        int32_t want[CONNS];

        joint_wants(ci, room, want);    /* 우선 쪽이 케이블 때문에 다 못 받으면 옆 차도 받을 수 있다 */
        enough = want[1 - t] >= ROOM_MIN_DA;
    }
    if (!enough)
        home.pair_ticks = 0;
    else if (home.pair_ticks <= RESUME_TICKS)
        home.pair_ticks++;

    for (i = 0; i < CONNS; i++)
        if (conns[i].ceded == CEDE_PRIO && !(conns[1 - i].prio && ready[1 - i])) {
            conns[i].ceded = 0;     /* 양보할 우선 차가 없어졌으므로 5분을 채우지 않고 이어 간다 */
            conns[i].long_rest = 0;
        }
    taker->ceded = 0;
    if (!(prio || (taker->solar && !c->solar)) || !ready[t] || !demand[1 - t] ||
        c->refill_wait > YIELD_TICKS) {
        c->ceded = 0;
        home.cede_wait = 0;
        return;
    }
    if (room < ROOM_MIN_DA)
        return;     /* 한 대 몫도 안 되면 둘이 함께 쉰다 */
    if (c->ceded) {
        c->ceded = prio ? CEDE_PRIO : CEDE_SUN;
        if (home.pair_ticks > RESUME_TICKS && !(c->long_rest && c->rest_age[0] < LONG_REST_TICKS))
            c->ceded = 0;
    } else if (!enough && (prio || home.sun >= SUN_MIN_DA)) {
        /* 태양광 쪽에 양보한 뒤에는 구름이 지나가는 동안에도 그대로 둔다. */
        c->ceded = prio ? CEDE_PRIO : CEDE_SUN;
        if (!c->resting)
            begin_rest(c);
        if (c->on && !taker->on) {
            home.cede_wait = YIELD_TICKS;
            taker->resting = 0; /* 자리를 비워 줬으므로 더 쉬지 않고 바로 이어받는다 */
        }
    }
    if (c->ceded)
        ready[1 - t] = 0;
    if (home.cede_wait > 0) {
        ready[t] = 0;
        home.cede_wait--;
    }
}

/* 집 여유에 따라 쉬는 상태를 갱신하고, 지금 충전해도 되면 1을 돌려준다. 전류가 모자란다고
 * 한쪽만 세우지 않으므로 차례가 된 차(ready)들은 함께 쉰다. 시험 전류를 빼서 모자란 것(testing)이면
 * 이미 충전 중인 차는 세우지 않는다. */
static uint8_t update_rest(const uint8_t *ready, uint8_t any_on, uint8_t room_known, int32_t room,
                           uint8_t testing)
{
    uint8_t enough = room >= ROOM_MIN_DA || (any_on && testing);
    uint8_t hold = 0;
    uint8_t i;

    if (!enough)
        home.room_ticks = 0;
    else if (home.room_ticks <= RESUME_TICKS)
        home.room_ticks++;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        if (!ready[i])
            continue;
        if (room_known && !enough && !c->resting)
            begin_rest(c);
        if (c->resting && (home.room_ticks <= RESUME_TICKS ||
                           (c->long_rest && c->rest_age[0] < LONG_REST_TICKS)))
            hold = 1;
    }
    /* 옆 차가 이미 충전 중이고 여유가 있으면 한쪽만 더 쉬게 하지 않는다. */
    if (any_on)
        hold = 0;
    if (hold) {
        /* 쉬는 차가 다시 시작할 때까지, 새로 온 차도 같이 쉰다. */
        for (i = 0; i < CONNS; i++)
            if (ready[i] && !conns[i].resting) {
                conns[i].resting = 1;
                conns[i].long_rest = 0;
            }
    }
    return enough && !hold;
}

/* 충전하려는 차(demand) 가운데 이번 주기에 전기를 줄 차를 run에 쓰고, 집 여유에서 각각에 줄
 * 전류를 want에 쓴다. 태양광에 묶인 차 한 대의 몫은 home.sun_ramp에 쓴다. 두 릴레이를 동시에
 * 붙이지 않고, 나중 차는 먼저 차의 전류를 줄인 뒤에 붙인다. testing이면 room은 시험 전류를 뺀 것. */
static void share_current(const uint8_t *demand, const conn_in_t *ci,
                          uint8_t room_known, int32_t room, uint8_t testing,
                          uint8_t *run, int32_t *want)
{
    uint8_t ready[CONNS];
    uint8_t joining[CONNS] = { 0, 0 };
    uint8_t any_on = 0;
    uint8_t both;
    uint8_t split;      /* 우선 충전 때문에 다르게 나눔 */
    int32_t share = room;
    int32_t sun;
    uint8_t i;

    for (i = 0; i < CONNS; i++) {
        const conn_t *other = &conns[1 - i];

        run[i] = 0;
        /* 다 찼던 차는 이미 충전하던 옆 차가 있을 때만 차례를 기다린다. */
        if (!demand[1 - i] || !(other->started || other->resting))
            conns[i].refill_wait = 0;
        ready[i] = demand[i] && conns[i].refill_wait == 0;
    }
    update_cede(demand, ready, ci, room);
    for (i = 0; i < CONNS; i++)
        if (ready[i] && conns[i].on)
            any_on = 1;

    if (update_rest(ready, any_on, room_known, room, testing)) {
        if (any_on) {
            for (i = 0; i < CONNS; i++)
                run[i] = ready[i] && conns[i].on;
        } else {
            run[0] = ready[0];
            run[1] = ready[1] && !ready[0];
            if (ready[0] && ready[1])
                conns[1].gap_wait = is_resuming(&conns[0]) || is_resuming(&conns[1])
                                    ? RESUME_GAP_TICKS : START_GAP_TICKS;
        }
        for (i = 0; i < CONNS; i++) {
            conn_t *c = &conns[i];
            const conn_t *other = &conns[1 - i];

            if (!demand[i] || c->ceded || run[i] || !run[1 - i] ||
                c->gap_wait > YIELD_TICKS || c->refill_wait > YIELD_TICKS)
                continue;
            /* 붙일 때가 다 됐으면 충전 중인 차의 전류부터 줄여 둔다. 줄일 것이 없으면
             * 기다리지 않는다. */
            joint_wants(ci, room, want);
            if (!c->joining)
                c->yield_wait = other->offer > want[1 - i] ? YIELD_TICKS : 0;
            joining[i] = 1;
            if (c->gap_wait == 0 && c->refill_wait == 0 && c->yield_wait == 0)
                run[i] = 1;
            else if (c->yield_wait > 0)
                c->yield_wait--;
            break;
        }
    }

    both = (run[0] && run[1]) || joining[0] || joining[1];
    split = both && any_prio();
    if (both && !split)
        share = joint_share(ci, room);
    /* 몫이 늘면 천천히 올리고, 줄면 바로 줄인다. 충전을 시작할 때는 바로 다 준다. */
    home.ramp = any_on && share > home.ramp + RAMP_DA ? home.ramp + RAMP_DA : share;
    sun = sun_share(both);
    home.sun_ramp = sun > home.sun_ramp + RAMP_DA ? home.sun_ramp + RAMP_DA : sun;
    /* 태양광 쪽이 아직 올라가는 중에 옆 차가 붙어도 둘의 전류는 같아야 한다. */
    if (run[0] && run[1] && !split && (conns[0].solar || conns[1].solar) && home.sun_ramp < home.ramp)
        home.ramp = home.sun_ramp;

    want[0] = want[1] = home.ramp;
    if (split) {
        joint_wants(ci, room, want);
        home.ramp = room;       /* 몫이 서로 다르므로 천천히 올리는 것은 커넥터마다 따로 한다 */
    }

    for (i = 0; i < CONNS; i++) {
        if (split || home.split)
            conns[i].recovering = 1;
        if (split && run[i] && conns[i].prio && conns[i].hot && conns[i].hot_cap == 0)
            conns[i].hot_cap = want[i] > OFFER_MIN_DA ? want[i] : OFFER_MIN_DA;
        conns[i].joining = joining[i] && !run[i];
        if (conns[i].gap_wait > 0)
            conns[i].gap_wait--;
        if (conns[i].refill_wait > 0)
            conns[i].refill_wait--;
    }
    home.split = split;
}

/* 이번 주기의 전류를 기록하고 최근 5초 중 가장 컸던 값을 돌려준다. */
static int32_t record_offer(conn_t *c, int32_t offer)
{
    int32_t peak = 0;
    uint8_t i;

    c->offers[c->offer_pos] = (int16_t)offer;
    c->offer_pos = (uint8_t)((c->offer_pos + 1) % OVER_TICKS);
    for (i = 0; i < OVER_TICKS; i++)
        if (c->offers[i] > peak)
            peak = c->offers[i];
    return peak;
}

/* 차가 알려 준 전류(offer)를 1A 넘게 넘겨 쓰거나, 알려 준 것보다 더 써서 집 전체의 한도를
 * 넘기는 일이 5초 넘게 이어지면 1을 돌려준다. 집 한도에는 봐주는 폭이 없다. 다만 전류를
 * 계속 줄여 가는 중이라 차가 조금 늦게 따라오는 것은(최근 5초 안에 내준 값 이하) 무시한
 * 것으로 치지 않는다. 둘이 충전하는 중에 옆 차의 몫까지 넘본 것(grab)이면 5초를 기다리지
 * 않는다. */
static uint8_t over_current(conn_t *c, uint8_t run, int32_t offer, int32_t meas, uint8_t home_over, uint8_t grab)
{
    int32_t peak = record_offer(c, offer);

    if (!run || !(meas > offer + OVER_MARGIN_DA || (home_over && meas > offer))) {
        c->over_ticks = 0;
        return 0;
    }
    if (c->over_ticks <= OVER_TICKS)
        c->over_ticks++;
    if (!(grab && meas > peak + OVER_MARGIN_DA) &&
        (c->over_ticks <= OVER_TICKS || meas <= peak))
        return 0;
    c->over_ticks = 0;
    return 1;
}

/* 시험을 시작하고 끝낸다. 시험은 카드, 예약, 차와 케이블의 상태, 태양광, 80도 넘는 온도를 따지지
 * 않고, 정비 열쇠와 정지 버튼, 고장, 집 여유로만 끝난다. 다른 제품을 뺀 여유가 room일 때 손님
 * 차에 주지 말고 시험에 남겨 둘 전류를 돌려준다. */
static int32_t update_test(const conn_in_t *ci, uint8_t service, int32_t room)
{
    int32_t left = room;
    int32_t reserve = 0;
    uint8_t first;
    uint8_t i;
    uint8_t n;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        if (!service || c->fault)
            c->test_left = 0;
        else if (ci[i].test_pressed && c->test_left == 0 && !c->on) {
            c->test_left = TEST_TICKS;
            /* 충전 중인 옆 차가 시험 몫까지 쓰고 있으면 먼저 줄인 뒤에 시작한다. */
            c->test_wait = recent_offer(&conns[1 - i]) + TEST_DA > room ? YIELD_TICKS : 0;
        }
    }
    /* 둘 다 시험할 여유가 없으면 먼저 시작한 쪽만 한다. */
    first = conns[1].test_left > 0 && conns[1].test_left < conns[0].test_left;
    for (n = 0; n < CONNS; n++) {
        conn_t *c;
        uint8_t was;    /* 지난 주기에도 내보내는 중이었음 */

        i = n == 0 ? first : 1 - first;
        c = &conns[i];
        was = c->testing;
        if (left < TEST_DA)
            c->test_left = 0;
        c->testing = 0;
        if (c->test_left > 0) {
            left -= TEST_DA;
            reserve += TEST_DA;
            if (c->test_wait > 0) {
                c->test_wait--;
            } else {
                c->testing = 1;
                c->test_left--;
                /* 시험은 끊지 않으므로 계측기가 더 쓰면 그만큼 옆 차를 줄여 집 한도를 지킨다. */
                if (was && ci[i].meas > TEST_DA + OVER_MARGIN_DA)
                    reserve += ci[i].meas - TEST_DA;
            }
        }
        if (c->testing) {
            c->test_rest = YIELD_TICKS;
            if (c->session && c->started)
                c->interrupted = 1;     /* 시험 때문에 차가 요구를 거둬도 손님의 요청은 남긴다 */
        } else if (c->test_rest > 0) {
            c->test_rest--;
        }
    }
    return reserve;
}

static int32_t lamp(const conn_t *c, const conn_in_t *in)
{
    if (c->on || c->testing)
        return LAMP_CHARGING;   /* 시험 중에도 전기가 통한다 */
    if (c->done)
        return LAMP_DONE;       /* 다 찬 것은 잠겨 있어도 알려 준다 */
    if (c->locked && !c->fault)
        return LAMP_WAITING;    /* 잠긴 동안은 빼도 되는 것처럼 보이면 안 된다 */
    if (in->car == CAR_NONE)
        return LAMP_OFF;
    /* 예약 시각을 기다리는 것도 기다리는 중으로 보여 준다. 카드를 안 댔으면 기다려도 충전되지
     * 않으므로 그렇게 보여 주지 않는다. */
    return c->session || c->choose_wait > 0 ||
           (c->user != 0 && in->sched_armed && !in->sched_open) ? LAMP_WAITING : LAMP_PLUGGED;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t ci[CONNS] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop = in->stop_btn_a != 0,
          .cable = in->cable_a_da, .meas = in->meas_a_da,
          .leak = in->leak_a != 0, .temp = in->temp_a_dc,
          .solar = in->solar_on_a != 0, .prio = in->prio_btn_a != 0, .test = in->test_btn_a != 0 },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop = in->stop_btn_b != 0,
          .cable = in->cable_b_da, .meas = in->meas_b_da,
          .leak = in->leak_b != 0, .temp = in->temp_b_dc,
          .solar = in->solar_on_b != 0, .prio = in->prio_btn_b != 0, .test = in->test_btn_b != 0 },
    };
    uint8_t demand[CONNS];
    uint8_t run[CONNS];
    int32_t offer[CONNS];
    uint8_t cut[CONNS];
    uint8_t service = in->service_key == 1;
    uint8_t active = 0; /* 충전이나 시험이 있음 */
    int32_t room;       /* 충전기 몫 */
    int32_t car_room;   /* 그 가운데 시험 전류를 뺀 손님 차들의 몫 */
    int32_t reserve;
    uint8_t room_known;
    int32_t want[CONNS];
    uint8_t first;      /* 먼저 처리할 커넥터 */
    uint8_t reset_pressed = service && in->reset_btn && !reset_prev;   /* 손님이 누른 것은 듣지 않는다 */
    int32_t used = 0;   /* 충전 중인 차들이 실제로 쓰는 전류의 합 */
    uint8_t i;
    uint8_t n;

    read_schedule(&ci[0], in->sched_on_a, in->sched_start_a_min, in->sched_end_a_min, in->clock_min);
    read_schedule(&ci[1], in->sched_on_b, in->sched_start_b_min, in->sched_end_b_min, in->clock_min);
    if (!booted && in->saved_ok == 1)
        restore_all(in, ci);
    booted = 1;
    for (i = 0; i < CONNS; i++)
        extend_schedule(&conns[i], &ci[i], in->clock_min);

    reset_prev = in->reset_btn != 0;
    for (i = 0; i < CONNS; i++) {
        update_fault(&conns[i], &ci[i], reset_pressed);
        update_heat(&conns[i], &ci[i]);
        read_buttons(&conns[i], &ci[i], service);
        active |= conns[i].on || conns[i].test_left > 0 || ci[i].test_pressed;
        if (ci[i].car == CAR_NONE)
            conns[i].plug_age = 0;
        else if (conns[i].plug_age < UINT32_MAX)
            conns[i].plug_age++;
    }
    room_known = home_room(in, active, &room);
    read_card(in->card_id, ci);
    assign_by_button(ci);
    assign_by_schedule(ci);
    for (i = 0; i < CONNS; i++)
        end_hold_user(&conns[i], &ci[i], in->clock_min);
    for (i = 0; i < CONNS; i++)     /* 옆 커넥터에 쓸 일이 없어졌으면 더 기다리지 않는다 */
        if (conns[1 - i].user != 0 || ci[1 - i].car == CAR_NONE)
            conns[i].choose_wait = 0;

    /* 우선이 옮겨 가면 뺏긴 쪽도 이번 주기에 바로 예약을 따르도록, 우선 버튼을 누른 쪽부터 본다.
     * 함께 누르면 A에 건다. */
    first = ci[1].prio_pressed && !ci[0].prio_pressed;
    for (n = 0; n < CONNS; n++) {
        conn_t *c;
        uint8_t k;

        i = n == 0 ? first : 1 - first;
        c = &conns[i];
        if (i == 1 && ci[0].prio_pressed && conns[0].prio)
            ci[1].prio_pressed = 0;

        for (k = 0; k < 2; k++)
            if (c->rest_age[k] < UINT16_MAX)
                c->rest_age[k]++;
        ci[i].day_over = c->session && clock_passed(c->begun_min, in->clock_min);
        update_session(c, &ci[i]);
        if (c->session && c->begun_min < 0 && minute_ok(in->clock_min))
            c->begun_min = (int16_t)in->clock_min;
    }
    update_sun(in->solar_spare_da, ci);
    reserve = update_test(ci, service, room);
    car_room = room - reserve;
    if (reserve > 0 && car_room < 0)
        car_room = 0;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        /* 케이블이 6A도 못 버티면 줄 수 없으니 옆 차의 몫도 줄이지 않는다. */
        demand[i] = c->session && !c->fault && ci[i].car == CAR_CHARGE && ci[i].cable >= CABLE_MIN_DA;
        /* 시험하는 커넥터에 걸린 손님의 충전은 시험이 끝나고, 멈춘 정지 버튼도 뗀 뒤에 한다. */
        if (conns[i].test_left > 0 || conns[i].testing || conns[i].test_rest > 0 || conns[i].test_stop)
            demand[i] = 0;
        /* 태양광이 모자란 차만 빠지고 옆 차는 혼자인 것처럼 충전한다. */
        demand[i] = !wait_for_power(c) && demand[i] && !wait_for_sun(c);
    }
    /* 정전 뒤에 둘 다 이어서 할 수 있으면 우선이 걸린 차부터, 둘 다 예약 충전이면 먼저 끝나는
     * 차부터, 그 밖에는 A부터 붙인다. */
    if (demand[0] && demand[1] && conns[0].resumed && conns[1].resumed) {
        if (any_prio())
            demand[conns[0].prio ? 1 : 0] = 0;
        else if (ci[0].sched_open && ci[1].sched_open &&
                 sched_left(&conns[1], &ci[1], in->clock_min) < sched_left(&conns[0], &ci[0], in->clock_min))
            demand[0] = 0;
    }

    if (minute_ok(in->clock_min))
        clock_prev = in->clock_min;

    share_current(demand, ci, room_known, car_room, reserve > 0, run, want);

    first = conns[1].prio;
    for (n = 0; n < CONNS; n++) {
        i = n == 0 ? first : 1 - first;
        /* 우선 쪽이 아직 올라가는 중이면 옆 차는 지금 전류의 절반까지만. 그 때문에 6A 밑으로
         * 내리지는 않는다. */
        if (n > 0 && any_prio() && run[0] && run[1] && offer[first] < want[first]) {
            int32_t top = offer[first] / 2 > OFFER_MIN_DA ? offer[first] / 2 : OFFER_MIN_DA;

            if (want[i] > top)
                want[i] = top;
        }
        offer[i] = run[i] ? want[i] : 0;
        if (offer[i] > ci[i].cable)
            offer[i] = ci[i].cable;
        if (offer[i] > OFFER_MAX_DA)
            offer[i] = OFFER_MAX_DA;
        if (conns[i].solar && offer[i] > home.sun_ramp)
            offer[i] = home.sun_ramp;
        if (run[i]) {   /* 시험에 여유를 다 내준 동안은 끊지 않고 전류만 0으로 알린다 */
            /* 우선 충전으로 나눌 때가 아니면 덜 준 만큼을 옆 차에 더 주지는 않는다. */
            offer[i] = limit_heat(&conns[i], &conns[1 - i], car_room, offer[i]);
            conns[i].interrupted = 0;
            conns[i].started = 1;
            conns[i].resting = 0;
            conns[i].sun_rest = 0;
            conns[i].was_full = 0;
            /* 예약이 꺼져 있으면 다음 주기에 지워진다. 우선 충전으로 예약 시간 밖에 충전한 것은
             * 다음 예약을 쓴 것으로 치지 않는다. */
            if (ci[i].sched_open || !ci[i].sched)
                conns[i].sched_used = 1;
            used += ci[i].meas;
        }
        if (conns[i].testing)
            offer[i] = TEST_DA;
    }
    for (i = 0; i < CONNS; i++) {
        /* 옆 차는 내준 전류를 언제든 다 쓸 수 있으므로 실제 사용량이 아니라 몫으로 따진다. */
        uint8_t grab = offer[1 - i] > 0 && ci[i].meas + offer[1 - i] > room;

        cut[i] = over_current(&conns[i], run[i], offer[i], ci[i].meas, used > car_room, grab);
    }
    for (i = 0; i < CONNS; i++) {
        if (cut[i]) {
            conns[i].session = 0;
            conns[i].prio = 0;
            run[i] = 0;
            offer[i] = 0;
        }
        conns[i].on = run[i];
        conns[i].offer = conns[i].testing ? 0 : offer[i];
        if (conns[i].on) {
            conns[i].locked = 1;
            if (conns[i].resumed && conns[1 - i].resumed)
                conns[1 - i].gap_wait = POWER_GAP_TICKS - 1;    /* 이번 주기는 이미 지났다 */
            conns[i].resumed = 0;
        }
    }

    out->relay_a = conns[0].on || conns[0].testing;
    out->offer_a_da = offer[0];
    out->lamp_a = lamp(&conns[0], &ci[0]);
    out->relay_b = conns[1].on || conns[1].testing;
    out->offer_b_da = offer[1];
    out->lamp_b = lamp(&conns[1], &ci[1]);
    out->card_msg = reader.msg;
    out->lock_a = (conns[0].locked && !conns[0].fault) || conns[0].testing;
    out->user_a = conns[0].user;
    out->lock_b = (conns[1].locked && !conns[1].fault) || conns[1].testing;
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
