/* 충전 제어기 (커넥터 A, B). 규칙 번호(R1~R19)와 "5절"은 requirements.md를 가리킨다. */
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
#define TURN_SPARE_DA  120   /* 12A 이상일 때만 A, B 순서를 둔다 (R17) */

/* ST_RESTING 말고는 값이 lamp 출력과 같다 (2절). */
typedef enum {
    ST_NONE     = 0,
    ST_PLUGGED  = 1,
    ST_CHARGING = 2,
    ST_DONE     = 3,
    ST_WAITING  = 4,
    ST_RESTING  = 5          /* 쉼. lamp로는 4를 내보낸다 */
} state_t;

/* 이번 주기의 집 여유 전류 (3절) */
typedef struct {
    int32_t da;              /* 집 한도 - 집 부하. known이 0이면 뜻이 없다 */
    int     known;
    int     can_start;       /* "여유 있음": 이번 주기의 부하가 정상이고 6A 이상 */
} spare_t;

/* 5절 1단계의 결과. CAND_NO가 아니면 유효한 시작 요청이 있고 준비된 "후보"다. */
typedef enum {
    CAND_NO,
    CAND_CONTINUE,           /* 충전하던 중 */
    CAND_NEW,                /* 새로 시작 */
    CAND_RESTED              /* 쉬던 중 */
} cand_t;

/* 커넥터 하나의 입력 */
typedef struct {
    int32_t car;
    int32_t start_btn;
    int32_t stop_btn;
    int32_t cable_da;
    int32_t meas_da;
} conn_in_t;

/* 커넥터마다 따로 두는 값. 지난 주기 수는 상한에서 멈추므로 오래 켜 두어도 넘치지 않는다. */
typedef struct {
    state_t state;
    int     prev_start;
    int     prev_stop;
    int32_t offer_da;        /* 마지막으로 내보낸 허용 전류 */
    int32_t over_count;      /* 이어진 초과 주기의 수. 처음 나타난 주기(0초)가 1 */
    int32_t wait_ticks;      /* 시작 요청이 생긴 뒤 지난 주기 수 */
    int32_t rest_age;        /* 같은 차의 마지막 쉼이 시작된 뒤 지난 주기 수 */
    int32_t rest_age2;       /* 같은 차의 그 전 쉼이 시작된 뒤 지난 주기 수 */
    int     rest_long;       /* 지금의 쉼이 긴 쉼인지 (R14) */
    int32_t spare_count;     /* 쉬는 중 "여유 있음"이 이어진 주기의 수. 첫 주기(0초)가 1 */
    int     joining;         /* 합류 중 (R18). 이때 state는 ST_WAITING이나 ST_RESTING */
    int32_t join_ticks;      /* 합류를 시작한 뒤 지난 주기 수 */
} conn_t;

enum { A, B, CONNS };

static conn_t  conns[CONNS];

static int32_t load_da;      /* 마지막 정상 집 부하 */
static int32_t load_age;     /* 그 값이 들어온 뒤 지난 주기 수. 상한이면 쓸 수 없음 */
static int     b_turn;       /* B가 R17의 순서를 기다리는 중 */
static int32_t b_turn_ticks; /* 그 순서에서 A가 붙은 뒤 지난 주기 수 */

static void age_tick(int32_t *age, int32_t max)
{
    if (*age <= max) {
        ++*age;
    }
}

static void forget_rests(conn_t *c)
{
    c->rest_age = REST_WINDOW_TICKS + 1;
    c->rest_age2 = REST_WINDOW_TICKS + 1;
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
        c->wait_ticks = 0;
        forget_rests(c);
        c->rest_long = 0;
        c->spare_count = 0;
        c->joining = 0;
        c->join_ticks = 0;
    }
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;   /* 정상값이 아직 없음 (R11) */
    b_turn = 0;
    b_turn_ticks = 0;
}

/* R11, R15. 상태와 관계없이 매 주기 한 번 부른다. */
static spare_t read_spare(const ctrl_in_t *in)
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

/* R12, R14. 다른 상태에서 쉼으로 바뀌는 주기에만 부른다. */
static void begin_rest(conn_t *c)
{
    c->rest_long = c->rest_age2 <= REST_WINDOW_TICKS;
    c->rest_age2 = c->rest_age;
    c->rest_age = 0;
    c->spare_count = 0;      /* 쉼에 들어가는 주기는 언제나 "여유 있음"이 아니다 */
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

/* 5절 1단계의 표. 위에서부터 처음 맞는 줄로 정한다. 후보가 아니면 상태까지 정한다. */
static cand_t classify(conn_t *c, const conn_in_t *in, int request)
{
    const int ready = in->car == CAR_DEMAND && in->cable_da >= OFFER_MIN_DA;

    if (in->car <= CAR_NONE || in->car > CAR_FULL) {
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
    if (c->state == ST_CHARGING) {
        if (overcurrent_trip(c, in->meas_da) || !ready) {
            c->state = ST_PLUGGED;
            return CAND_NO;
        }
        return CAND_CONTINUE;
    }
    if (c->state == ST_RESTING) {
        if (request) {
            c->state = ST_PLUGGED;   /* 쉬는 중에 시작을 누르면 요청을 취소한다 (R19) */
            return CAND_NO;
        }
        return ready ? CAND_RESTED : CAND_NO;
    }
    if (request) {
        c->wait_ticks = 0;
    } else if (c->state == ST_WAITING) {
        age_tick(&c->wait_ticks, REQUEST_TICKS);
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

/* 5절 2단계의 "갈 수 있음" */
static int can_go(const conn_t *c, cand_t cand, const spare_t *spare)
{
    switch (cand) {
    case CAND_CONTINUE:
        return spare->known && spare->da >= OFFER_MIN_DA;
    case CAND_NEW:
        return spare->can_start;
    case CAND_RESTED:
        return c->spare_count > RESUME_TICKS
            && (!c->rest_long || c->rest_age >= LONG_REST_TICKS);
    default:
        return 0;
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

/* 5절 2단계. 후보들의 상태와 합류 여부를 함께 정한다. */
static void settle(const cand_t cand[CONNS], const spare_t *spare)
{
    int go[CONNS];
    int was_joining[CONNS];
    int i;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        go[i] = can_go(c, cand[i], spare);
        was_joining[i] = c->joining;
        c->joining = 0;
        if (cand[i] != CAND_NO && !go[i] && c->state != ST_RESTING) {
            begin_rest(c);
        }
    }

    /* A의 충전이 이어지지 않거나 B의 쉼이 끝나면 순서도 없어진다 (R17) */
    if (!(go[A] && cand[A] == CAND_CONTINUE) || conns[B].state != ST_RESTING) {
        b_turn = 0;
    }
    age_tick(&b_turn_ticks, TURN_TICKS);

    if (cand[A] == CAND_RESTED && cand[B] == CAND_RESTED && go[A] && go[B]
        && spare->da >= TURN_SPARE_DA) {
        conns[A].state = ST_CHARGING;
        b_turn = 1;
        b_turn_ticks = 0;
        return;
    }
    for (i = 0; i < CONNS; i++) {
        const int other = CONNS - 1 - i;

        if (!go[i] || cand[i] == CAND_CONTINUE) {
            continue;
        }
        if (!(go[other] && cand[other] == CAND_CONTINUE)) {
            conns[i].state = ST_CHARGING;
        } else if (!(i == B && b_turn && b_turn_ticks < TURN_TICKS)) {
            join(&conns[i], was_joining[i]);
        }
    }
}

static int32_t min_da(int32_t a, int32_t b)
{
    return a < b ? a : b;
}

/* 3절. 충전 중인 커넥터가 이번 주기에 똑같이 받을 전류 (R1, R16) */
static int32_t shared_offer(const conn_in_t in[CONNS], const cand_t cand[CONNS], int32_t spare_da)
{
    int32_t target = OFFER_MAX_DA;
    int32_t ceiling = OFFER_MAX_DA;
    int32_t n = 0;
    int i;

    for (i = 0; i < CONNS; i++) {
        const conn_t *c = &conns[i];

        if (c->state != ST_CHARGING && !c->joining) {
            continue;
        }
        n++;
        target = min_da(target, in[i].cable_da);
        if (c->state == ST_CHARGING && cand[i] == CAND_CONTINUE) {
            /* 줄일 때는 바로, 올릴 때는 천천히. 계속 충전하는 쪽이 있을 때만 적용한다 */
            ceiling = min_da(ceiling, c->offer_da + RAMP_DA);
        }
    }
    if (n == 0) {
        return 0;
    }
    return min_da(min_da(target, spare_da / n), ceiling);
}

static int32_t lamp_of(state_t state)
{
    return state == ST_RESTING ? (int32_t)ST_WAITING : (int32_t)state;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t cin[CONNS] = {
        { in->car_a, in->start_btn_a, in->stop_btn_a, in->cable_a_da, in->meas_a_da },
        { in->car_b, in->start_btn_b, in->stop_btn_b, in->cable_b_da, in->meas_b_da }
    };
    const spare_t spare = read_spare(in);
    cand_t cand[CONNS];
    int32_t offer_da;
    int i;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        const int start = cin[i].start_btn == 1;
        const int stop = cin[i].stop_btn != 0;   /* 이상한 값이면 끊는 쪽으로 */
        /* R5: 새로 누름, 또는 시작을 누른 채 정지를 뗌 */
        const int request = start && !stop && (!c->prev_start || c->prev_stop);

        age_tick(&c->rest_age, REST_WINDOW_TICKS);
        age_tick(&c->rest_age2, REST_WINDOW_TICKS);
        if (!spare.can_start) {
            c->spare_count = 0;
        } else if (c->state == ST_RESTING) {
            age_tick(&c->spare_count, RESUME_TICKS);
        }

        cand[i] = classify(c, &cin[i], request);
        if (c->state == ST_NONE) {
            forget_rests(c); /* 차가 바뀔 수 있다 (R14) */
        }
        c->prev_start = start;
        c->prev_stop = stop;
    }

    settle(cand, &spare);
    offer_da = shared_offer(cin, cand, spare.da);

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        if (c->state == ST_CHARGING) {
            c->offer_da = offer_da;
        } else {
            c->offer_da = 0;
            c->over_count = 0;
        }
    }

    out->relay_a = conns[A].state == ST_CHARGING;
    out->offer_a_da = conns[A].offer_da;
    out->lamp_a = lamp_of(conns[A].state);
    out->relay_b = conns[B].state == ST_CHARGING;
    out->offer_b_da = conns[B].offer_da;
    out->lamp_b = lamp_of(conns[B].state);
}
