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
} conn_in_t;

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
} conn_t;

/* 하나뿐인 카드 리더의 저장값 */
typedef struct {
    int32_t seen;     /* 직전 주기에 대고 있던 카드 */
    int32_t pend;     /* 받아들였지만 어느 커넥터 것인지 정해지지 않은 카드. 0이면 없음 */
    int32_t pend_cnt; /* 그 카드를 댄 때부터 지난 주기 수 */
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

/* 커넥터 하나에 대한 이번 주기의 판단. 직전의 저장값과 이번 입력만으로 정한다 */
typedef struct {
    bool    faulted;     /* 고장. 전기도 잠금도 허락하지 않는다 */
    bool    miss_new;    /* 리셋을 기다리는 동안 예약 시작 시각이 막 지나감 */
    bool    plugged;     /* 차가 꽂혀 있고 다 차지 않았는지 */
    bool    release;     /* 주인이 카드를 다시 대서 멈추고 풀거나, 고장으로 끊긴 충전을 취소하는 주기 */
    bool    stop;        /* 듣는 정지. 충전 중에는 주인 카드를 대고 있을 때만 듣는다 */
    bool    own_stop;    /* 주인이 스스로 멈추거나 풂 */
    bool    ask;         /* 시작 요청. 듣는 정지가 눌린 동안은 없는 것으로 본다 */
    bool    press;       /* 시작을 새로 누름. 누른 채 정지를 뗀 순간도 같다 */
    bool    auth_held;   /* 직전에 충전이나 예약이 걸려 있어 10분을 세지 않음 */
    int32_t auth_age;    /* 인증된 카드의 이번 주기 나이 */
    bool    auth_live;   /* 직전의 인증이 아직 유효함 */
    bool    auth_keep;   /* 유효하고 다른 카드로 바뀌지도 않음 */
    bool    need_card;   /* 카드를 기다리는 차가 있음 */
    bool    recard_ok;   /* 시작 버튼을 들어도 됨 (주인이 멈춘 뒤이면 카드를 다시 댔음) */
    bool    sched_open;  /* 켜 둔 예약의 시간 안 */
    bool    sched_block; /* 켜 둔 예약의 시간 밖. 무엇을 눌러도 충전하지 않는다 */
    bool    sched_live;  /* 예약으로 저절로 시작할 수 있음. 카드는 보지 않는다 */
    bool    sched_due;   /* 예약 시작 시각이 막 됨 */
    bool    off;         /* 충전 금지: 멈췄거나 예약 시간 밖이거나 miss_new */
    bool    start_sig;   /* 시작 신호. 카드가 인증된 채 버튼이나 예약, 또는 기다리던 예약을 끔 */
    bool    overcut;     /* 과전류로 끊어야 함 */
    bool    stay;        /* 충전 중이었고 고장이 아니며, 집 사정만 되면 계속 충전할 것 */
    bool    power_ok;    /* 고장이 아니고 집 사정이 충전해도 됨 */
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
static int32_t home_last_da;  /* 가장 최근의 정상인 집 전류 측정값 */
static int32_t home_bad_cnt;  /* 정상 측정값이 없는 채 이어진 주기 수 */
static int32_t home_share_da; /* 충전하는 커넥터 하나가 집에서 쓰기로 한 전류 (케이블 한계 적용 전) */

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
}

void ctrl_init(void)
{
    conn_init(&conn_a);
    conn_init(&conn_b);
    reset_seen = true; /* 전원이 들어올 때 이미 눌려 있는 버튼은 리셋이 아니다 */
    reader.seen = 0;
    reader.pend = 0;
    reader.pend_cnt = 0;
    reader.msg = MSG_NONE;
    reader.msg_cnt = MSG_CYCLES;
    home_last_da = 0;
    home_bad_cnt = BAD_LIMIT + 1; /* 아직 정상값을 받은 적이 없다 */
    home_share_da = 0;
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

/* 예약 시간 안인지. 끝 시각이 된 분은 밖이고, 끝이 시작보다 작으면 다음 날의 시각이다.
   두 시각이 같으면 예약 시간이 없다 */
static bool in_window(int32_t now, int32_t start, int32_t end)
{
    if (start <= end) {
        return now >= start && now < end;
    }
    return now >= start || now < end;
}

/* 시작을 받아 차나 전류나 차례를 기다리는 중 또는 충전 중 */
static bool is_active(session_t s)
{
    return s != S_IDLE && s != S_DONE;
}

/* 고장의 시작과 끝, 횟수, 리셋 (CHG-076, 078, 079, 086). 고장인지를 돌려준다.
   reset은 리셋 버튼을 새로 누른 주기 */
static bool track_fault(conn_t *c, const conn_in_t *x, bool reset)
{
    const bool overheat = x->temp_dc > FAULT_TEMP_DC;
    const bool cause = x->leak || overheat;
    const bool had_fault = c->fault != FAULT_NONE;

    c->safe_cnt = cause ? 0 : count_up(c->safe_cnt, SAFE_CYCLES + 1);

    const bool ended = had_fault && !cause
                       && (c->need_reset ? reset : c->safe_cnt > SAFE_CYCLES);
    const bool faulted = cause || (had_fault && !ended);

    if (c->need_reset) {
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

/* 버튼과 예약과 이미 인증된 카드. 다른 판단은 뒤에서 채운다. tap은 카드를 새로 댄 주기.
   track_fault 뒤에 부른다. sched_miss는 여기서 이번 주기 값으로 바꾼다 */
static judge_t judge_inputs(conn_t *c, const conn_in_t *x, bool faulted, int32_t card, bool tap)
{
    judge_t j = { 0 };
    const bool owner = card != 0 && card == c->user;

    j.faulted = faulted;
    j.sched_open = x->sched_on && x->sched_window;
    j.sched_block = x->sched_on && !x->sched_window;
    j.miss_new = c->need_reset && j.sched_open && !c->sched_prev;
    c->sched_miss = j.sched_open                                      /* CHG-091 */
                    && (j.miss_new || (c->sched_miss && (c->need_reset || x->car != CAR_NONE)));

    j.plugged = x->car == CAR_NOT_READY || x->car == CAR_REQUEST;
    /* 충전하다 고장으로 끊겨 기다리는 동안은 잠겨 있지 않아도 취소로 듣는다 (CHG-067, 신고 6-1) */
    j.release = tap && owner
                && (c->locked || (faulted && c->fault_rest && is_active(c->session)));
    j.stop = x->stop_btn && (c->session != S_CHARGING || owner);      /* CHG-006 */
    j.own_stop = j.release || (x->stop_btn && (c->locked || c->fault_rest) && owner);
    j.ask = x->start_btn && !j.stop;
    j.press = j.ask && !c->start_seen && !faulted;     /* 고장 중에 누른 시작은 버린다 */

    j.sched_live = j.sched_open && !c->sched_spent && !c->sched_miss && !j.stop && !j.release;
    j.sched_due = j.sched_live && !c->sched_prev;
    j.off = j.stop || j.release || j.miss_new || j.sched_block;       /* CHG-006, 057, 067, 092 */

    j.auth_held = c->booked || c->locked || is_active(c->session);
    j.auth_age = (j.auth_held || (tap && owner)) ? 0 : count_up(c->auth_cnt, CARD_LIMIT + 1);
    j.auth_live = c->user != 0 && x->car != CAR_NONE && (!j.release || c->booked)
                  && j.auth_age <= CARD_LIMIT;
    j.need_card = (j.plugged || (x->car == CAR_FULL && x->sched_on)) && !j.auth_live;
    return j;
}

/* 주인이 카드를 다시 댄 때를 적고, 시작 버튼을 들어도 되는지 정한다 (CHG-075) */
static void judge_recard(conn_t *c, judge_t *j, int32_t card, bool tap)
{
    if (j->own_stop) {
        c->tap_age = CARD_LIMIT + 1;
    } else if (tap && card == c->user) {
        c->tap_age = 0;
    } else {
        c->tap_age = count_up(c->tap_age, CARD_LIMIT + 1);
    }
    j->recard_ok = !c->self_stop || c->tap_age <= CARD_LIMIT || is_active(c->session);
}

/* 커넥터의 인증을 이번 주기 값으로 바꾼다 (CHG-070, 071) */
static void set_user(conn_t *c, const judge_t *j, bool bind, int32_t card, int32_t age)
{
    if (j->auth_keep) {
        c->auth_cnt = j->auth_age;
    } else {
        c->user = bind ? card : 0;
        c->auth_cnt = bind ? age : 0;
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
static void assign_card(judge_t *ja, judge_t *jb, int32_t card, bool tap)
{
    const bool owner = card == conn_a.user || card == conn_b.user;
    /* 쓸 곳이 있는 새 카드인지. 둘 다 카드가 있으면 한쪽만 바꿀 수 있을 때 받는다 */
    const bool is_new = tap && card >= 1 && card <= CARD_MAX && !owner
                        && (conn_a.user == 0 || conn_b.user == 0
                            || ja->auth_held != jb->auth_held);
    const int32_t age = is_new ? 0 : count_up(reader.pend_cnt, CARD_LIMIT + 1);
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
    set_user(&conn_a, ja, bind_a, pend, age);
    set_user(&conn_b, jb, bind_b, pend, age);
    reader.pend = (bind_a || bind_b) ? 0 : pend;
    reader.pend_cnt = (reader.pend == 0) ? 0 : age;
    reader.seen = card;                                               /* CHG-080 */
}

/* 시작 신호. 카드가 인증되어 있어야 한다 */
static void judge_start(judge_t *j, const conn_t *c, const conn_in_t *x)
{
    /* 예약 시각을 기다리던 차의 예약을 끄면 시작을 누른 것과 같다 (신고 4-1) */
    const bool released = c->sched_ready && !x->sched_on && !j->stop;

    j->start_sig = c->user != 0 && !j->release
                   && ((j->press && !j->sched_block && j->recard_ok)
                       || (j->sched_live && !is_active(c->session)) || released);
}

/* 시간과 전류 세기. session과 offered_da는 아직 직전 주기의 값이다 */
static void count_times(conn_t *c, const conn_in_t *x, const judge_t *j, const home_t *h)
{
    const bool over = x->meas_da > c->offered_da + OVER_MARGIN_DA;

    c->over_cnt = (c->session == S_CHARGING && over)
                      ? count_up(c->over_cnt, OVER_LIMIT + 1) : 0;    /* CHG-020 */
    c->wait_cnt = (c->session == S_WAITING && !j->start_sig)
                      ? count_up(c->wait_cnt, WAIT_LIMIT + 1) : 0;    /* CHG-025 */
    c->resume_cnt = (c->session == S_PAUSED && h->load_ok && h->enough)
                      ? count_up(c->resume_cnt, RESUME_CYCLES) : 0;   /* CHG-033 */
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

static void judge_stay(judge_t *j, const conn_t *c, const conn_in_t *x)
{
    j->overcut = c->over_cnt > OVER_LIMIT;
    j->stay = c->session == S_CHARGING && x->car == CAR_REQUEST && !j->off && !j->overcut
              && !j->faulted;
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

    j->power_ok = !j->faulted && h->enough && (h->load_ok || last_usable);
    j->resume_ok = !j->faulted && c->resume_cnt >= RESUME_CYCLES
                   && (!c->long_rest || c->rest_age1 + 1 >= LONG_REST);
    j->enter = x->car == CAR_REQUEST && !j->off && !j->overcut && c->session != S_CHARGING
               && ((c->session == S_PAUSED) ? (j->resume_ok && !j->start_sig)
                                            : (j->power_ok && requested));
    j->hold_left = refill ? REFILL_WAIT : max_i32(c->hold_cnt - 1, 0); /* 신고 3-4 */
}

/* 둘이 같은 주기에 함께 붙으려 할 때 누구를 뒤로 미룰지. 둘 사이에 두는 간격을 돌려준다.
   한쪽만 남은 차례가 있으면 그쪽이, 아니면 언제나 B가 나중이다 (CHG-064~066) */
static int32_t judge_turns(judge_t *ja, judge_t *jb, int32_t room_da)
{
    const bool both_rested = conn_a.session == S_PAUSED && conn_b.session == S_PAUSED;
    /* 조금만 남았으면 한쪽만 세워 두지 않게, 다 찼던 차의 차례만 지킨다 */
    const bool both_low = both_rested && room_da < GAP_ROOM_DA;
    const bool due_a = ja->hold_left > 0 && (conn_a.was_full || !both_low);
    const bool due_b = jb->hold_left > 0 && (conn_b.was_full || !both_low);
    int32_t gap = 0;

    if (ja->start_sig && jb->start_sig) {
        gap = START_GAP;                                 /* 신고 3-2 */
    } else if (both_rested && !both_low) {
        gap = RESUME_GAP;                                /* 신고 3-1 */
    }
    if (ja->enter && jb->enter) {
        ja->later = due_a && !due_b;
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
    if (c->session == S_PAUSED) {
        return j->start_sig ? S_IDLE : S_PAUSED;         /* CHG-029, 031, 036 */
    }
    if (c->session == S_CHARGING && x->car == CAR_REQUEST && !j->overcut) {
        return j->power_ok ? S_CHARGING : S_PAUSED;      /* CHG-022, 028, 051 */
    }
    if (j->start_sig) {                                  /* CHG-002, 026 */
        return (x->car == CAR_NOT_READY || j->overcut) ? S_WAITING : S_PAUSED;
    }
    if (c->session == S_WAITING && (c->wait_cnt <= WAIT_LIMIT || j->sched_live)) {
        return (x->car == CAR_NOT_READY) ? S_WAITING : S_PAUSED;      /* CHG-004, 024, 027 */
    }
    if (c->session == S_QUEUED || c->session == S_JOINING) {
        return S_PAUSED;                                 /* CHG-045, 046 */
    }
    return S_IDLE;                                       /* CHG-008, 009, 023, 024 */
}

/* 차례와 다 찬 기록. 기다릴 까닭이 없어진 차례는 지운다 (CHG-054, 055) */
static void settle_turn(conn_t *c, const judge_t *j, int32_t car, session_t other, int32_t gap)
{
    const bool pending = c->session != S_IDLE && c->session != S_DONE
                         && c->session != S_CHARGING;
    const bool other_active = other != S_IDLE && other != S_DONE && other != S_WAITING;

    if (!pending || !other_active) {
        c->hold_cnt = 0;
    } else {
        c->hold_cnt = j->later ? max_i32(j->hold_left, gap) : j->hold_left;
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
                     && ((c->sched_spent && !window_ended && !booked_again)
                         || (j->plugged && j->stop) || (j->sched_open && finished));
    c->sched_prev = j->sched_open;
    c->sched_ready = c->session == S_IDLE && j->plugged && j->sched_block && !x->sched_empty
                     && !c->sched_spent && c->user != 0;
}

/* 잠금과 인증에 딸린 저장값 (CHG-068, 072, 074, 089). c->session은 이번 session이다 */
static void track_auth(conn_t *c, const conn_in_t *x, const judge_t *j)
{
    const bool charging = c->session == S_CHARGING;
    const bool fault_unlock = j->faulted && c->locked;
    /* 리셋을 기다리다 예약 시작 시각이 지나면 시작 버튼만으로 되게 한다. 고장으로 풀린 뒤
       주인이 그만둔 차는 그대로 카드를 다시 대야 한다 */
    const bool forget_stop = j->miss_new && !c->fault_rest;

    c->locked = x->car != CAR_NONE && !j->release && !j->faulted
                && (c->locked || charging);
    c->booked = (j->auth_keep && (c->booked || (x->sched_on && j->auth_held)))
                || (x->sched_on && c->user != 0 && (j->press || is_active(c->session)));
    c->self_stop = j->auth_keep && !charging && (j->own_stop || (c->self_stop && !forget_stop));
    c->fault_rest = j->auth_keep && !charging && (c->fault_rest || fault_unlock);
}

/* 쉼의 기록 (CHG-040~042). 충전하다가 집에 남는 전류가 모자라 쉰 것만 센다. 고장은 세지 않는다 */
static void track_rests(conn_t *c, int32_t car, bool faulted, session_t prev, bool home_known)
{
    const bool home_rest = prev == S_CHARGING && c->session == S_PAUSED && home_known && !faulted;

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

/* 커넥터 하나의 몫. 줄일 때는 바로, 충전 중에 늘릴 때는 조금씩 (CHG-037).
   offered_da는 아직 직전 주기의 값이다 */
static void update_share(session_t prev_a, session_t prev_b, int32_t room_da)
{
    const session_t a = conn_a.session;
    const session_t b = conn_b.session;
    const bool split = uses_share(a) && uses_share(b);
    const bool was_split = uses_share(prev_a) && uses_share(prev_b);
    const bool keep_any = (prev_a == S_CHARGING && a == S_CHARGING)
                          || (prev_b == S_CHARGING && b == S_CHARGING);
    const int32_t max_da = split ? room_da / 2 : room_da; /* 충전 중이면 room_da는 60 이상이다 */
    int32_t base_da = home_share_da;

    if (was_split && !split) {
        /* 작은 케이블에 묶여 있던 쪽이 혼자가 되면 실제로 내주던 전류부터 올린다 */
        base_da = min_i32(base_da, max_i32(conn_a.offered_da, conn_b.offered_da));
    }

    if (a != S_CHARGING && b != S_CHARGING) {
        home_share_da = 0;
    } else if (!keep_any) {
        home_share_da = max_da;
    } else {
        home_share_da = min_i32(max_da, base_da + RAMP_DA);
    }
}

/* 뜨거운 커넥터의 상한 (CHG-087, 088). 낮출 때는 그때 주던 전류의 절반으로 한 번만 낮추고,
   식으면 충전 중에는 조금씩 되돌린다. cool_da는 뜨겁지 않으면 이번에 내줄 전류이고,
   offered_da는 아직 직전 주기의 값이다 */
static void update_heat(conn_t *c, const conn_in_t *x, session_t prev, int32_t cool_da)
{
    const bool was_hot = c->hot;
    const bool charging = c->session == S_CHARGING;

    c->hot = x->temp_dc > HOT_ON_DC || (was_hot && x->temp_dc >= HOT_OFF_DC);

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
    const conn_in_t xa = {
        in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
        in->sched_on_a != 0, in->sched_start_a_min == in->sched_end_a_min,
        in_window(in->clock_min, in->sched_start_a_min, in->sched_end_a_min),
        in->leak_a != 0, in->temp_a_dc
    };
    const conn_in_t xb = {
        in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
        in->sched_on_b != 0, in->sched_start_b_min == in->sched_end_b_min,
        in_window(in->clock_min, in->sched_start_b_min, in->sched_end_b_min),
        in->leak_b != 0, in->temp_b_dc
    };
    const session_t prev_a = conn_a.session;
    const session_t prev_b = conn_b.session;
    const int32_t card = in->card_id;
    const bool tap = card != 0 && card != reader.seen;
    const bool reset = in->reset_btn != 0 && !reset_seen;
    const bool faulted_a = track_fault(&conn_a, &xa, reset);
    const bool faulted_b = track_fault(&conn_b, &xb, reset);
    judge_t ja = judge_inputs(&conn_a, &xa, faulted_a, card, tap);
    judge_t jb = judge_inputs(&conn_b, &xb, faulted_b, card, tap);
    const home_t home = read_home(in->home_load_da, in->home_limit_da);

    judge_recard(&conn_a, &ja, card, tap);
    judge_recard(&conn_b, &jb, card, tap);
    assign_card(&ja, &jb, card, tap);
    judge_start(&ja, &conn_a, &xa);
    judge_start(&jb, &conn_b, &xb);

    count_times(&conn_a, &xa, &ja, &home);
    count_times(&conn_b, &xb, &jb, &home);
    const bool burst_a = is_burst(&conn_a, &xa, &conn_b, &xb, &jb, &home);
    const bool burst_b = is_burst(&conn_b, &xb, &conn_a, &xa, &ja, &home);
    if (burst_a) {
        conn_a.over_cnt = OVER_LIMIT + 1;
    }
    if (burst_b) {
        conn_b.over_cnt = OVER_LIMIT + 1;
    }

    /* 둘 다 상대의 직전 값만 보고 판단을 마친 뒤에 한꺼번에 바꾼다 */
    judge_stay(&ja, &conn_a, &xa);
    judge_stay(&jb, &conn_b, &xb);
    judge_enter(&ja, &conn_a, &xa, &home, jb.stay);
    judge_enter(&jb, &conn_b, &xb, &home, ja.stay);
    const int32_t gap = judge_turns(&ja, &jb, home.room_da);
    ja.attached = attach(&conn_a, &ja, jb.stay);
    jb.attached = attach(&conn_b, &jb, ja.stay);
    const session_t next_a = next_session(&conn_a, &xa, &ja);
    const session_t next_b = next_session(&conn_b, &xb, &jb);
    conn_a.session = next_a;
    conn_b.session = next_b;

    settle_turn(&conn_a, &ja, xa.car, next_b, gap);
    settle_turn(&conn_b, &jb, xb.car, next_a, gap);
    track_schedule(&conn_a, &xa, &ja, prev_a);
    track_schedule(&conn_b, &xb, &jb, prev_b);
    track_auth(&conn_a, &xa, &ja);
    track_auth(&conn_b, &xb, &jb);
    track_rests(&conn_a, xa.car, ja.faulted, prev_a, home.known);
    track_rests(&conn_b, xb.car, jb.faulted, prev_b, home.known);
    update_share(prev_a, prev_b, home.room_da);

    /* 나눠 쓰면 작은 케이블에 맞추고, 뜨거운 커넥터만 더 낮춘다 (CHG-011~013, 034, 050, 088) */
    const int32_t thin_da = min_i32(xa.cable_da, xb.cable_da);
    const int32_t cable_a_da = uses_share(next_b) ? thin_da : xa.cable_da;
    const int32_t cable_b_da = uses_share(next_a) ? thin_da : xb.cable_da;
    const int32_t cool_a_da = min_i32(cable_a_da, home_share_da);
    const int32_t cool_b_da = min_i32(cable_b_da, home_share_da);
    update_heat(&conn_a, &xa, prev_a, cool_a_da);
    update_heat(&conn_b, &xb, prev_b, cool_b_da);
    conn_a.offered_da = (next_a == S_CHARGING) ? min_i32(cool_a_da, conn_a.heat_lim_da) : 0;
    conn_b.offered_da = (next_b == S_CHARGING) ? min_i32(cool_b_da, conn_b.heat_lim_da) : 0;

    out->relay_a = (next_a == S_CHARGING) ? 1 : 0;                /* CHG-010 */
    out->offer_a_da = conn_a.offered_da;
    out->lamp_a = lamp_for(&conn_a, xa.car);                      /* CHG-014~018, 035, 047, 058, 059, 069 */
    out->lock_a = conn_a.locked ? 1 : 0;
    out->user_a = conn_a.user;
    out->relay_b = (next_b == S_CHARGING) ? 1 : 0;
    out->offer_b_da = conn_b.offered_da;
    out->lamp_b = lamp_for(&conn_b, xb.car);
    out->lock_b = conn_b.locked ? 1 : 0;
    out->user_b = conn_b.user;
    out->card_msg = reader.msg;
    out->fault_a = conn_a.fault;
    out->need_reset_a = conn_a.need_reset ? 1 : 0;
    out->fault_b = conn_b.fault;
    out->need_reset_b = conn_b.need_reset ? 1 : 0;

    conn_a.start_seen = ja.ask;                       /* CHG-019 */
    conn_b.start_seen = jb.ask;
    reset_seen = in->reset_btn != 0;                  /* CHG-090 */
}
