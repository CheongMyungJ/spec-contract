<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# CHG-AB 두 커넥터가 함께 쓰는 집 전류와 나누기

커넥터 A와 B가 집 전체 전류 한도를 함께 지키고 전류를 나누는 방법을 정한다. 보통은 똑같이 나누고, 한쪽에 우선이 걸려 있으면 우선 쪽이 두 배 이상을 받으며, 다른 쪽에 6.0A를 줄 수 없으면 우선 쪽이 다 받고 다른 쪽은 쉰다. 커넥터마다의 시작, 완료, 정지, 쉼, 표시는 CHG-A와 CHG-B에 있다. 두 Spec은 커넥터 이름만 다르고 내용이 같다.
한 단계는 `ctrl_step` 한 번(100ms)이다. "직전"은 바로 전 호출이 끝났을 때의 저장값이고, 첫 호출에서는 `ctrl_init`이 정한 초기값이다.
출력은 모두 그 주기의 입력을 반영한 결과여야 하며 다음 주기로 미루지 않는다.
한 주기 안의 계산 순서(화살표 앞의 것을 모두 셈한 뒤에 뒤의 것을 셈한다. 같은 칸 안에서는 순서가 상관없다): `auth_held_a`, `auth_held_b`, `card_seen`, `cause_a`, `cause_b`, `clock_seen`, `cut_clock_min`, `home_limit_use_da`, `home_load_ok`, `hot_a`, `hot_b`, `join_cnt_a`, `join_cnt_b`, `last_offer_da`, `on_cnt`, `over_a`, `over_b`, `passed_min`, `plugged_a`, `plugged_b`, `power_back`, `prio_seen_a`, `prio_seen_b`, `reset_press`, `reset_seen`, `sched_window_a`, `sched_window_b`, `service_on`, `solar_enough`, `stop_a`, `stop_b`, `sun_two_cnt`, `test_new_a`, `test_new_b`, `test_seen_a`, `test_seen_b` → `card_back_a`, `card_back_b`, `cut_hold_a`, `cut_hold_b`, `cut_left_a`, `cut_left_b`, `cut_open_a`, `cut_open_b`, `follow_a_da`, `follow_b_da`, `home_bad_cnt`, `home_last_da`, `new_fault_a`, `new_fault_b`, `own_cap_a_da`, `own_cap_b_da`, `reset_back_a`, `reset_back_b`, `safe_cnt_a`, `safe_cnt_b`, `sched_open_a`, `sched_open_b`, `start_ask_a`, `start_ask_b`, `sun_cnt` → `card_tap`, `ext_left_a`, `ext_left_b`, `fault_end_a`, `fault_end_b`, `home_known`, `home_room_da`, `lock_back_a`, `lock_back_b`, `sched_prev_a`, `sched_prev_b`, `skip_back_a`, `skip_back_b` → `auth_age_a`, `auth_age_b`, `card_new`, `cut_back_a`, `cut_back_b`, `day_age_a`, `day_age_b`, `enough`, `ext_on_a`, `ext_on_b`, `fault_cnt_a`, `fault_cnt_b`, `faulted_a`, `faulted_b`, `msg_cnt`, `prio_room_a`, `prio_room_b`, `release_a`, `release_b` → `card_msg`, `end_left_a`, `end_left_b`, `fault_a`, `fault_b`, `need_reset_a`, `need_reset_b`, `own_stop_a`, `own_stop_b`, `pend_age`, `pend_min_now`, `press_a`, `press_b`, `start_seen_a`, `start_seen_b`, `test_try_a`, `test_try_b` → `miss_new_a`, `miss_new_b`, `pend_now`, `tap_age_a`, `tap_age_b`, `test_later_a` → `recard_ok_a`, `recard_ok_b`, `sched_miss_a`, `sched_miss_b`, `test_busy_a`, `test_later_b` → `prio_new_a`, `prio_new_b`, `sched_live_a`, `sched_live_b`, `test_busy_b` → `prio_now_a`, `prio_now_b`, `sched_due_a`, `sched_due_b`, `test_draw_da`, `test_shut_a`, `test_shut_b` → `cut_first_a`, `cut_first_b`, `sched_block_a`, `sched_block_b`, `solar_mode_a`, `solar_mode_b` → `may_yield_a`, `may_yield_b`, `sun_expire_a`, `sun_expire_b`, `sun_one` → `auth_live_a`, `auth_live_b`, `need_yield_a`, `need_yield_b`, `off_a`, `off_b` → `burst_a`, `burst_b`, `need_card_a`, `need_card_b` → `auth_swap_a`, `auth_swap_b`, `over_cnt_a`, `over_cnt_b` → `auth_keep_a`, `auth_keep_b`, `bind_a`, `bind_b`, `overcut_a`, `overcut_b` → `auth_cnt_a`, `auth_cnt_b`, `day_cnt_a`, `day_cnt_b`, `pend_card`, `sun_user_a`, `sun_user_b`, `user_a`, `user_b` → `pend_cnt`, `pend_min`, `start_sig_a`, `start_sig_b`, `sun_low_a`, `sun_low_b`, `sun_ready_a`, `sun_ready_b` → `both_cut`, `cut_again_a`, `cut_again_b`, `sched_spent_a`, `sched_spent_b`, `solar_low_cnt_a`, `solar_low_cnt_b`, `wait_cnt_a`, `wait_cnt_b` → `by_turns`, `sched_wait_a`, `sched_wait_b`, `sun_over_a`, `sun_over_b`, `wait_over_a`, `wait_over_b` → `both_low`, `solar_ok_a`, `solar_ok_b`, `turn_gap` → `resume_next_a`, `resume_next_b`, `stay_own_a`, `stay_own_b` → `power_own_a`, `power_own_b`, `refill_a`, `refill_b`, `resume_own_a`, `resume_own_b` → `enter_own_a`, `enter_own_b`, `hold_left_a`, `hold_left_b` → `due_a`, `due_b`, `sun_take_a`, `sun_take_b` → `yield_cnt_a`, `yield_cnt_b` → `yield_a`, `yield_b` → `enter_a`, `enter_b`, `power_ok_a`, `power_ok_b`, `resume_cnt_a`, `resume_cnt_b`, `resume_ok_a`, `resume_ok_b`, `stay_a`, `stay_b` → `both_enter`, `test_on_a`, `test_on_b` → `later_a`, `test_left_a`, `test_left_b`, `test_wait_a`, `test_wait_b` → `clear_a`, `later_b` → `clear_b`, `turn_a` → `session_a`, `turn_b` → `booked_a`, `cut_gap_b`, `fault_rest_a`, `home_rest_a`, `lock_a`, `prio_a`, `ran_a`, `relay_a`, `sched_ready_a`, `self_stop_a`, `session_b`, `sun_draw_a`, `was_full_a` → `booked_b`, `cut_gap_a`, `cut_rest_a`, `fault_rest_b`, `hold_cnt_b`, `home_rest_b`, `keep_any`, `lamp_a`, `lock_b`, `long_rest_a`, `prio_b`, `ran_b`, `relay_b`, `rest_age1_a`, `rest_age2_a`, `sched_ready_b`, `self_stop_b`, `split`, `sun_draw_b`, `was_full_b` → `cut_rest_b`, `cut_wait_a`, `hold_cnt_a`, `lamp_b`, `long_rest_b`, `prio_lead_a`, `prio_lead_b`, `rest_age1_b`, `rest_age2_b`, `solar_max_da` → `cut_wait_b`, `lead_cap_da`, `low_base_da`, `low_cable_da`, `low_goes_on`, `low_keep`, `low_sun_da`, `prio_split`, `share_keep` → `cable_use_a_da`, `cable_use_b_da`, `low_floor_da`, `low_goal_da`, `share_base_da`, `solar_cap_da` → `share_max_da` → `home_share_da` → `low_max_da` → `low_share_da` → `share_use_a_da`, `share_use_b_da` → `heat_half_a_da`, `heat_half_b_da` → `heat_lim_a_da`, `heat_lim_b_da` → `offer_a_da`, `offer_b_da`. 두 커넥터의 `session_a`와 `session_b`는 모두 상대의 이번 `session` 값이 아니라 직전 값과 이번 입력만 보고 정한다. 직전 값(`pre`로 쓰는 `auth_cnt_a`, `auth_cnt_b`, `booked_a`, `booked_b`, `card_msg`, `card_seen`, `clock_seen`, `cut_rest_a`, `cut_rest_b`, `cut_wait_a`, `cut_wait_b`, `day_cnt_a`, `day_cnt_b`, `ext_left_a`, `ext_left_b`, `fault_a`, `fault_b`, `fault_cnt_a`, `fault_cnt_b`, `fault_rest_a`, `fault_rest_b`, `follow_a_da`, `follow_b_da`, `heat_lim_a_da`, `heat_lim_b_da`, `hold_cnt_a`, `hold_cnt_b`, `home_bad_cnt`, `home_last_da`, `home_share_da`, `hot_a`, `hot_b`, `join_cnt_a`, `join_cnt_b`, `lock_a`, `lock_b`, `long_rest_a`, `long_rest_b`, `low_share_da`, `msg_cnt`, `need_reset_a`, `need_reset_b`, `offer_a_da`, `offer_b_da`, `on_cnt`, `over_cnt_a`, `over_cnt_b`, `pend_card`, `pend_cnt`, `pend_min`, `prio_a`, `prio_b`, `prio_lead_a`, `prio_lead_b`, `prio_seen_a`, `prio_seen_b`, `ran_a`, `ran_b`, `reset_seen`, `rest_age1_a`, `rest_age1_b`, `rest_age2_a`, `rest_age2_b`, `resume_cnt_a`, `resume_cnt_b`, `safe_cnt_a`, `safe_cnt_b`, `sched_miss_a`, `sched_miss_b`, `sched_prev_a`, `sched_prev_b`, `sched_ready_a`, `sched_ready_b`, `sched_spent_a`, `sched_spent_b`, `self_stop_a`, `self_stop_b`, `session_a`, `session_b`, `solar_cap_da`, `solar_low_cnt_a`, `solar_low_cnt_b`, `start_seen_a`, `start_seen_b`, `sun_cnt`, `sun_two_cnt`, `tap_age_a`, `tap_age_b`, `test_left_a`, `test_left_b`, `test_on_a`, `test_on_b`, `test_seen_a`, `test_seen_b`, `test_wait_a`, `test_wait_b`, `user_a`, `user_b`, `wait_cnt_a`, `wait_cnt_b`, `was_full_a`, `was_full_b`, `yield_cnt_a`, `yield_cnt_b`)은 그 뒤의 계산에도 쓰이므로, 그 주기의 계산이 모두 끝날 때까지 따로 남겨 둔다.
controller.h와의 대응: 버튼(`reset_btn`과 우선 충전 버튼과 시험 버튼 포함)과 정비 열쇠(`service_key`)와 `service_on`, `test_on_a`, `test_on_b`와 릴레이와 잠금과 예약 설정과 태양광 모드 설정과 누설 감지와 `need_reset_a`, `need_reset_b`, `prio_a`, `prio_b`의 참은 1, 거짓은 0이다. `SessionState`는 제어기 안에서만 쓰므로 값을 자유롭게 정한다. `NoCar`~`Full`은 0~3, `LampOff`~`LampWaiting`은 0~4, `NoMsg`~`Rejected`는 0~2, `NoFault`~`Overheat`는 0~2이다. `card_id`, `user_a`, `user_b`는 카드 번호를 그대로 쓴다. 출력은 `ctrl_step`이 처음 불릴 때부터 쓴다.
제어기 밖에서 보장한다고 본 것: `home_load_da`를 뺀 입력은 controller.h에 적힌 범위 안에 있다. `home_load_da`에는 충전기가 쓰는 전류가 들어 있지 않다. 100ms보다 짧은 정지 누름은 입력 쪽이 다음 호출까지 붙잡아 준다. `ctrl_step` 호출이 멈추면 감시 장치가 릴레이를 뗀다. 합선처럼 아주 큰 전류는 차단기가 끊는다. 배선은 케이블이 버티는 전류(최대 32A)를 견딘다. `clock_min`은 정전 뒤 첫 주기부터 맞는 현재 시각이다(틀리면 예약 시간도 그만큼 틀린다). 예약 설정과 시작 시각, 끝 시각은 제어기 밖에서 저장해 두고 매 주기 넣어 준다. 카드 리더는 카드를 대고 있는 동안 `card_id`를 끊김 없이 준다(한 주기라도 0이 되었다가 돌아오면 다시 댄 것으로 본다). 잠금 장치는 `lock_a`, `lock_b`를 따라 바로 움직이고, 전원이 없거나 감시 장치가 릴레이를 떼면 저절로 풀린다. `car_a`, `car_b`는 잠깐 튀는 값을 걸러 낸 것이다(차가 꽂혀 있는데 한 주기라도 0이 들어오면 전기를 끊고 잠금과 인증을 지운다). `service_key`와 시험 버튼도 접점이 잠깐 튀는 값을 걸러 낸 것이다(한 주기라도 0이 들어오면 시험을 끝낸다, D-374). 급할 때는 차단기를 내리도록 제품 밖에서 안내한다. `leak_a`, `leak_b`는 누설이 있는 동안 계속 1이고, 온도는 언제나 맞는 값이 들어온다. `solar_spare_da`는 언제나 맞는 값이고 차에 주는 전류는 빼지 않은 값이다.
정전: `saved_`로 시작하는 값과 `outage_min`은 `ctrl_init` 뒤 첫 주기(`power_back`)에만 읽는다. 기록이 있고(`saved_ok`=1) 정전 직전에 표시등이 충전 중이거나 기다리는 중이고 카드 기록이 있던 커넥터는 그 주기에 카드 인증, 우선, 예약을(충전 중이었으면 잠금도) 되살리고 쉬는 상태로 기다리다가, 전원이 들어온 지 5분 뒤에 저절로 충전한다(CHG-305, CHG-306, CHG-405, CHG-406). 두 대이면 우선이 걸린 차, 예약이 먼저 끝나는 차, 예약이 있는 차, A의 순서로 한 대가 먼저 시작하고 다른 한 대는 1분 뒤이다(CHG-065, CHG-211, CHG-054, CHG-154). 예약 시간 밖이면 카드와 예약만 되살아나 다음 예약 시각에 저절로 충전한다. 정전이 시작된 때에 켜 둔 예약의 시간 안이던 차는 예약 끝 시각을 정전된 시간만큼 넘겨서 충전한다(CHG-307, CHG-407). 사람이 일부러 차단기를 내렸다 올린 것도 정전과 똑같다. 리셋을 기다리던 커넥터는 고장 표시와 리셋 대기를 되살린다(CHG-076, CHG-079, CHG-086과 B의 것). 정전 직전에 꽂혀 있음이나 완료 표시였던 커넥터는 카드 인증과 예약(완료였으면 잠금도)만 되살린다. 그날 밤에는 저절로 다시 시작하지 않고 다음 예약 시간에 카드와 버튼 없이 충전한다(CHG-070, CHG-072, CHG-061, CHG-068과 B의 것). 예약 시간 밖에서 꽂혀 있음이었으면 다가오는 예약을 건너뛰기로 한 차로 보아 그 한 번만 건너뛴다(D-344). 카드만 대 두고 시작을 누르지 않았던 차도 기록이 같아 똑같이 다룬다(D-338). 이 밖의 저장값은 정전이 되면 모두 초기값으로 돌아간다. `saved_lamp_a`, `saved_lamp_b`, `saved_fault_a`, `saved_fault_b`의 숫자는 출력 `lamp_a`, `fault_a`와 같은 뜻이다.
정비 모드: 정비 열쇠(`service_key`)를 돌린 동안만이다(CHG-212). 이때만 시험 버튼과 리셋 버튼이 듣는다. 충전 중이 아닌 커넥터의 시험 버튼을 새로 누르면 카드, 예약, 차의 상태와 관계없이 그 커넥터에 6.0A를 2분(1200주기) 동안 내보낸다(CHG-310, CHG-312, CHG-410, CHG-412). 정지 버튼, 고장, 집에 남는 전류가 6.0A보다 작음, 정비 열쇠를 되돌림, 60초 넘게 집 전류를 알 수 없음, 두 커넥터를 함께 시험하기에 모자란 전류가 아니면 끊지 않는다. 시험 전류도 집 한도 안에서만 내보내고(CHG-034), 옆에서 충전 중인 차에는 집에 남는 전류에서 6.0A를 뺀 만큼만 알린다(CHG-037, CHG-313, CHG-413). 집에 남는 전류가 12.0A보다 작으면 옆 차를 시험하는 동안 쉬게 했다가 저절로 잇는다(CHG-318, CHG-418). 그 커넥터에 걸려 있던 충전 요청은 쉬면서 기다리다가 시험이 끝나고 10초 뒤에 잇는다. 시험 중에도 표시등, 잠금, 카드 인증은 시험하지 않을 때와 똑같이 움직이고, 시험은 `test_on_a`, `test_on_b`로만 알린다. 시험하는 동안 "충전 중"은 `session_a`나 `session_b`가 `Charging`인 것만 말하고 시험 전류는 넣지 않는다.
다루지 않는 것: 정비 열쇠를 누가 돌렸는지 가려내는 것과, 열쇠를 돌린 채 두고 간 것을 알리는 것. 시험 전류를 내보내는 커넥터에 사람이나 물건이 닿는 것을 막는 것(정비하는 사람의 몫이다, D-348). 시험하는 커넥터에서 계측기가 6.0A보다 많이 써서 집 한도를 넘는 것(담당자가 시험을 끊지 말라고 정함, D-349). 옆 차가 시험 때문에 낮아진 전류를 따라오기 전 5초까지의 초과. 차단기를 다시 올리면 5분 뒤 저절로 충전한다는 안내(제품 설명서와 안내문의 몫이다, D-335). 정전 동안 다른 차로 바뀌었는지 가려내는 것. 우선 충전 버튼을 누가 눌렀는지 가려내는 것. 한쪽에 우선이 걸려 낮아진 옆 차가 전류를 줄이기까지(5초까지) 두 대가 함께 쓰는 전류가 집 한도를 넘는 것(두 번째 차를 붙일 때와 같다). 온도 센서와 누설 감지기와 태양광 측정기 자체의 고장. 카드의 등록과 삭제. 잠금 장치가 움직이지 않는 고장의 감지. 카드를 잃어버린 사람의 커넥터를 푸는 방법(전원을 끄면 풀리므로 꺼진 동안 차를 뽑는다. 충전 중이나 완료 표시였던 커넥터는 전원이 들어오면 다시 잠긴다). 릴레이를 뗐는데도 전류가 흐르는 고장(접점이 붙음)의 감지. 정상 범위 안에서 틀린 값을 내는 집 전류 센서의 감지. 센서 이상으로 마지막 정상값을 쓰는 60초 동안 집에서 더 쓴 전류. 차가 줄어든 전류를 따라오기 전 5초까지의 초과와, 혼자 충전하는 차가 스스로 더 써서 집 한도를 넘는 5초까지의 초과와, 차가 내준 전류보다 1.0A까지 더 써서 집 한도를 넘는 경우(담당자가 허용함. 두 대가 모두 더 쓰면 2.0A까지 넘을 수 있고 이것도 담당자가 허용함). 두 번째 차를 붙인 뒤 첫 번째 차가 아직 줄이지 않아 생기는 초과(담당자가 실제로 줄었는지 기다리지 말라고 정함). 충전기가 전기를 끊어도 다른 전기 제품만으로 한도를 넘는 경우.
예약이 켜져 있으면 시작 버튼으로 시작한 충전에도 예약 시간이 적용된다. 예약은 켜져 있는 동안 매일 되풀이한다. 예약으로 충전하려면 차를 꽂고 카드를 대고 시작 버튼까지 눌러 두어야 하고, 한 번 걸어 두면 차를 뽑을 때까지 유효하다(CHG-072, CHG-172). 예약 설정을 바꾸면 바꾼 주기부터 새 값을 따른다.
우선 충전은 예약 설정과 태양광 모드 설정을 바꾸지 않는다. 우선이 걸린 동안만 없는 것으로 보고, 풀리면 그때의 설정대로 돌아간다. 우선은 한 번에 한 대만 갖고, 나중에 누른 쪽으로 옮겨 간다. 우선이 걸려도 집 한도, 케이블, 과전류, 고장, 카드와 잠금, 다시 붙기 전에 기다리는 시간은 모두 그대로이다.
태양광 모드(`solar_on_a`, `solar_on_b`)는 커넥터마다 따로 켜고, 바꾼 주기부터 새 값을 따른다. 태양광 모드인 차는 집 한도와 태양광에서 남는 전류를 둘 다 지킨다. 켜 둔 예약의 시간 안에서는 태양광을 보지 않고, 예약을 켠 채 예약 시간 밖이면 태양광 모드여도 충전하지 않는다. 태양광 모드인 차와 함께 충전하는 차는 태양광 모드가 아니어도 똑같은 전류를 받는다(한쪽에만 우선이 걸린 때는 뺀다). 우선이 걸린 차가 충전하는데 집에 남는 전류가 18.0A보다 작고 우선 차가 케이블이나 온도 때문에 못 쓰고 남는 전류도 6.0A보다 작으면, 우선 차가 다 받고 다른 차는 쉰다. 우선이 없을 때 집에 남는 전류가 6.0A 이상 12.0A 미만인데 한 대만 태양광 모드이고 태양광이 충분하면 태양광 모드인 차가 다 받고 다른 차는 쉰다. 두 대가 모두 태양광 모드이면 태양광에서 남는 전류를 반씩 나누고, 12.0A보다 작아 한 대에 6.0A가 안 되면 둘 다 6.0A로 버티다가(합쳐서 10분) 한 대만 남는다. 태양광 모드인 차는 새로 시작할 때도 쉬다가 이을 때도 태양광에서 남는 전류가 6.0A 이상(태양광 모드인 다른 차가 충전 중이면 12.0A 이상)인 상태가 60초 이어져 있어야 충전한다. 우선이 걸리지 않았으면, 집에 남는 전류가 12.0A 이상일 때 한 대에 6.0A보다 낮게 주지 않는다(모자랐던 집 전류가 돌아와 6.0A보다 낮은 값에서 1초에 1.0A씩 다시 올라가는 동안은 뺀다). 태양광 모드가 아닌 차가 쓰는 전류는 태양광에서 남는 전류에서 빼지 않는다.

상태: active · 요구사항 31개 · 계약이 있는 요구사항 30개

## 요구사항

### CHG-021 커넥터 두 개

충전 제어기는 커넥터 A와 커넥터 B 두 개를 제어해야 한다

- **분류:** 제약 · 필수 · EARS 상시
- **근거:** 커넥터가 둘인 충전기를 만든다. 요청 1의 "우선 커넥터 하나"를 이번 요청이 바꾼다.
- **검증:** 검사: controller.h에 있는 커넥터 A와 B의 입력과 출력을 모두 쓴다
- **출처:** REQ-13

**계약 없음 (증명 대상 아님):** 만들 범위를 정하는 문장이라 신호 사이의 식이 없다. 사전에 커넥터 A와 B의 신호를 두어 지킨다.

### CHG-034 집 전체 전류 한도

**While** `relay_a`나 `relay_b`가 참이거나, `offer_a_da`나 `offer_b_da`가 0보다 큰 동안, 충전 제어기는 `home_known`이고 `offer_a_da`와 `offer_b_da`와 같은 주기의 `home_last_da`를 모두 더한 값이 `home_limit_use_da` 이하이게 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 차단기가 떨어지지 않게 한다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: home_load_da가 정상이고 relay_a=1이거나 relay_b=1인 모든 주기에서 offer_a_da + offer_b_da + home_load_da <= home_limit_da이다(home_limit_da가 100보다 작으면 200과 비교한다)
- **출처:** REQ-61, REQ-59, REQ-47, REQ-41, REQ-8, REQ-8-A1, REQ-8-A4, REQ-8-A5, REQ-8-A13, REQ-8-A15, REQ-8-A19

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `relay_a or relay_b or offer_a_da > dA(0) or offer_b_da > dA(0)` | `home_known and offer_a_da + offer_b_da + home_last_da <= home_limit_use_da` | 조건부 증명 |

### CHG-037 집 여유를 따라 줄이고 올리고 나누기

충전 제어기는 `home_share_da`를 `session_a`와 `session_b` 가운데 어느 것도 `Charging`이 아니면 0으로, 하나라도 `Charging`이고 `share_keep`이 아니면 `share_max_da`로, `share_keep`이면 `share_max_da`와 `share_base_da`에 1(0.1A)을 더한 값 중 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 집에서 많이 쓰면 바로 줄이고, 다른 커넥터가 함께 쓰게 되면 나눈 몫을 넘지 않게 바로 낮춘다. 충전 중에 여유가 늘면 1초에 1.0A씩 올린다. 우선이 걸리지 않았으면 두 커넥터가 값 하나를 함께 쓰므로 늘 똑같고, 한쪽에만 우선이 걸려 나누면 이 값은 우선이 걸린 쪽의 몫이다(다른 쪽의 몫은 CHG-206).
- **검증:** 시험: car_b=0, cable_a_da=320, home_limit_da=400, home_load_da=250으로 충전하면 offer_a_da=150이고, home_load_da가 100이 되면 그 주기에 151, 10번째 주기에 160, 150번째 주기에 300이고 그 뒤 300을 유지한다. 오르는 중에 home_load_da가 300이 되면 그 주기에 100이다. home_limit_da=99이면 200으로 보고, 100이면 100 그대로 쓴다. 두 케이블이 320이고 home_limit_da=400, home_load_da=0으로 함께 충전하면 offer_a_da와 offer_b_da가 모두 200이고, home_load_da가 99가 되면 그 주기에 모두 150이다. home_load_da=0에서 200씩 쓰던 중 커넥터 B가 끝나면 그 주기에 offer_a_da=201, 120번째 주기에 320이다. 두 대가 home_load_da=320에서 40씩 쓰던 중 커넥터 B가 끝나면 그 주기를 1번째로 세어 1번째 주기에 offer_a_da=41, 20번째 주기에 60, 40번째 주기에 80이고 그 뒤 80을 유지한다. home_load_da=320에서 40씩 쓰던 중 home_load_da가 0이 되면 그 주기에 모두 41, 다음 주기에 모두 42이다. 두 케이블이 320, home_limit_da=400이고 A가 100까지 오르던 중 home_load_da=0에서 커넥터 B가 붙으면, 바로 200이 되지 않고 둘이 같은 값에서 매 주기 1씩 함께 오른다. 우선이 한쪽에만 걸렸을 때는 CHG-206의 시험으로 확인한다.
- **출처:** REQ-60-A2, REQ-60, REQ-48-A4, REQ-48-A3, REQ-47-A1, REQ-47-A3, REQ-50-A1, REQ-47-A2, REQ-49-A4, REQ-48-A2, REQ-47, REQ-48, REQ-42-A10, REQ-41-A2, REQ-41, REQ-37-A2, REQ-37-A3, REQ-8-A20, REQ-17-A14, REQ-17-A15, REQ-19-A8, REQ-19-A11, REQ-9-A1, REQ-8, REQ-9, REQ-10, REQ-8-A5, REQ-8-A9, REQ-8-A13, REQ-11-A7, REQ-11-A12, REQ-12, REQ-8-A18, REQ-8-A1, REQ-15, REQ-17-A1, REQ-17-A2, REQ-15-A4, REQ-15-A1, REQ-15-A2, REQ-17-A5, REQ-15-A5, REQ-15-A6, REQ-17-A12, REQ-17-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `home_share_da == (dA(0) if session_a != 'Charging' and session_b != 'Charging' else (share_max_da if not share_keep else min(share_max_da, share_base_da + dA(1))))` | 조건부 증명 |

### CHG-038 마지막 정상값 저장

충전 제어기는 `home_last_da`를 같은 주기에 `home_load_ok`이면 `home_load_da`로, 아니면 직전 `home_last_da`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 센서가 이상한 동안 마지막 정상값으로 계속 충전한다.
- **검증:** 시험: car_b=0, home_limit_da=400, cable_a_da=320, home_load_da=250으로 충전 중 home_load_da가 2147483647이나 -2147483648이 되어도 600주기 동안 offer_a_da=150이다
- **출처:** REQ-8-A1, REQ-8-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `home_last_da == (home_load_da if home_load_ok else pre(home_last_da))` | 조건부 증명 |

### CHG-039 정상값이 없는 시간 세기

충전 제어기는 `home_bad_cnt`를 같은 주기에 `home_load_ok`이면 0으로, 아니면 직전 `home_bad_cnt`에 1을 더한 값(최대 601)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 정상값이 60초 넘게 없었는지 가려낸다.
- **검증:** 시험: CHG-028의 시험과, 이상값 600주기, 정상값 1주기, 이상값 600주기 동안 충전이 이어지는 것으로 확인한다
- **출처:** REQ-8-A1, REQ-11-A11, REQ-11-A12, REQ-8-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `home_bad_cnt == (cycle(0) if home_load_ok else min(pre(home_bad_cnt) + cycle(1), cycle(601)))` | 조건부 증명 |

### CHG-050 우선과 뜨거운 쪽 말고는 두 대에 똑같은 전류

**While** `session_a`와 `session_b`가 모두 `Charging`이고 `prio_split`이 아닌 동안, 충전 제어기는 `offer_a_da`와 `offer_b_da`를 모두 `cable_a_da`와 `cable_b_da` 중 작은 값 이하이면서, 서로 같거나, 서로 다르면 작은 쪽이 그 커넥터의 `heat_lim_a_da`나 `heat_lim_b_da`와 같게 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 한쪽만 손해 봤다는 말이 나오지 않게 한다. 뜨거워서 낮춘 커넥터만 예외로 더 적게 준다. 한쪽에만 우선이 걸린 동안은 CHG-205가 정한다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: prio_a=0, prio_b=0이고 relay_a=1이고 relay_b=1인 모든 주기에서 두 온도가 처음부터 800 이하이면 offer_a_da == offer_b_da이고, 언제나 두 값이 cable_a_da와 cable_b_da 이하이다. 한쪽이 뜨거울 때의 시험은 CHG-088과 CHG-188에 있다. 커넥터 A만 태양광 모드이고 home_limit_da=400, 두 케이블 320, solar_spare_da=100이면 둘 다 100이다
- **출처:** REQ-47, REQ-17-A1, REQ-42-A8, REQ-44-A2, REQ-41-A5, REQ-41-A1, REQ-38, REQ-37, REQ-37-A2, REQ-37-A3, REQ-15, REQ-16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Charging' and session_b == 'Charging' and not prio_split` | `(offer_a_da == offer_b_da or (offer_a_da < offer_b_da and offer_a_da == heat_lim_a_da) or (offer_b_da < offer_a_da and offer_b_da == heat_lim_b_da)) and offer_a_da <= min(cable_a_da, cable_b_da) and offer_b_da <= min(cable_a_da, cable_b_da)` | 조건부 증명 |

### CHG-051 전류 때문에 A만 끊지 않음

**While** `stay_a`이고 `power_ok_b`인 동안, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 전류가 모자라 한쪽만 멈춰 있으면 고장으로 알고 전화가 온다. 나중에 나누는 방법이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: 두 대가 함께 충전하는 중에 home_load_da를 바꾸면, 차 상태와 정지와 과전류가 그대로인 한 둘 다 계속 충전하거나 같은 주기에 둘 다 쉰다. 쉰 뒤에 다시 잇는 때는 커넥터마다 다르다(CHG-030, CHG-065)
- **출처:** REQ-47-A2, REQ-42-A10, REQ-42-A4, REQ-42, REQ-17, REQ-17-A1, REQ-17-A7, REQ-8-A20, REQ-8-A23, REQ-14-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `stay_a and power_ok_b` | `session_a == 'Charging'` | 조건부 증명 |

### CHG-052 전류 때문에 B만 끊지 않음

**While** `stay_b`이고 `power_ok_a`인 동안, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** CHG-051과 같은 까닭이다.
- **검증:** 시험: CHG-051의 시험으로 확인한다
- **출처:** REQ-47-A2, REQ-42-A10, REQ-42-A4, REQ-42, REQ-17, REQ-17-A1, REQ-17-A7, REQ-8-A20, REQ-8-A23, REQ-14-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `stay_b and power_ok_a` | `session_b == 'Charging'` | 조건부 증명 |

### CHG-064 두 시작이 겹치면 A 먼저, 30초 뒤 B

**When** `both_enter`이고 `later_a`가 아닌 주기에 `start_sig_a`와 `start_sig_b`가 함께 생기면, 충전 제어기는 `session_a`를 `Charging`으로, `session_b`를 `Queued`로, `hold_cnt_b`를 `hold_left_b`와 300(30초) 중 큰 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 두 차를 같은 순간에 붙이지 않고 A를 먼저 붙인 뒤 30초 뒤에 B를 붙인다.
- **검증:** 시험: 두 케이블 320, home_limit_da=400, home_load_da=0, car_a=2, car_b=2에서 두 시작을 함께 누른 주기를 0번째로 세면, 0~289번째 주기에 relay_a=1, offer_a_da=320, relay_b=0, lamp_b=4이고, 290~299번째 주기에 offer_a_da=200, relay_b=0이고, 300번째 주기에 relay_b=1, offer_a_da=200, offer_b_da=200이다. 100번째 주기에 A를 정지하면 그 주기에 relay_b=1이다. 두 커넥터의 예약 시작 시각이 같고 두 차를 꽂아 두었으면 시작 시각이 된 주기를 0번째로 세어 같다
- **출처:** REQ-46-A1, REQ-42, REQ-15-A8, REQ-19-A8, REQ-15-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `both_enter and start_sig_a and start_sig_b and not later_a` | `session_a == 'Charging' and session_b == 'Queued' and hold_cnt_b == max(hold_left_b, cycle(300))` | 조건부 증명 |

### CHG-065 함께 쉬던 두 대에 넉넉히 남으면 A 먼저, 10초 뒤 B

**When** 직전 `session_a`와 `session_b`가 모두 `Paused`이고 `later_a`가 아니고 `by_turns`인 주기에 `both_enter`이면, 충전 제어기는 `session_a`를 `Charging`으로, `session_b`를 `Paused`로, `hold_cnt_b`를 `hold_left_b`와 100(10초)과 `cut_gap_b` 중 가장 큰 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 전류가 넉넉히 돌아왔을 때 함께 쉬던 두 차를 한꺼번에 붙이지 않는다.
- **검증:** 시험: 두 케이블 320, home_limit_da=400. B, A 순서로 시작한 두 대가 home_load_da=400으로 함께 쉬던 중 100으로 낮춘 주기를 1번째로 세면, 99번째 주기까지 relay_a=0, relay_b=0이고, 100~189번째 주기에 relay_a=1, offer_a_da=300, relay_b=0, lamp_b=4이고, 190~199번째 주기에 offer_a_da=150, relay_b=0이고, 200번째 주기에 relay_b=1, offer_a_da=150, offer_b_da=150이다. 280으로 낮추면(12A 남음) 100번째 주기에 relay_a=1, offer_a_da=120, relay_b=0이다. 두 태양광 모드가 모두 듣고 있고 집 여유가 400일 때, 태양광을 기다리며 함께 쉬던 중 solar_spare_da가 0에서 80이 된 주기를 1번째로 세면 600번째 주기에 relay_a=1, offer_a_da=80이고 relay_b=0, lamp_b=4가 이어진다. A의 충전이 끝난 주기에 relay_b=1, offer_b_da=80이다
- **출처:** REQ-54, REQ-54-A1, REQ-52-A9, REQ-42-A1, REQ-42, REQ-17-A13, REQ-17-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `both_enter and pre(session_a) == 'Paused' and pre(session_b) == 'Paused' and by_turns and not later_a` | `session_a == 'Charging' and session_b == 'Paused' and hold_cnt_b == max(max(hold_left_b, cycle(100)), cut_gap_b)` | 조건부 증명 |

### CHG-066 함께 쉬던 두 대에 조금만 남으면 함께 이음

**When** 직전 `session_a`와 `session_b`가 모두 `Paused`이고 `by_turns`가 거짓이고, 커넥터 A와 B가 저마다 남은 차례가 없거나(`hold_left_a`, `hold_left_b`가 0) 다 찼던 차가 아닌(직전 `was_full_a`, `was_full_b`가 거짓) 주기에 `both_enter`이면, 충전 제어기는 `session_a`와 `session_b`를 모두 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 전류가 모자랄 때 한쪽만 세워 두지 않고 둘 다 바로 똑같이 나눠 충전한다.
- **검증:** 시험: 두 케이블 320, home_limit_da=400. 두 대가 home_load_da=400으로 함께 쉬던 중 340으로 낮춘 주기를 1번째로 세면, 99번째 주기까지 relay_a=0, relay_b=0이고, 100번째 주기에 relay_a=1, relay_b=1, offer_a_da=30, offer_b_da=30이다. 281로 낮추면(11.9A 남음) 100번째 주기에 둘 다 59이다. 두 시작을 함께 누른 지 20주기 뒤 home_load_da=400으로 둘 다 쉬게 하고 바로 340으로 낮춰도 100번째 주기에 둘 다 30이다.
- **출처:** REQ-42-A10, REQ-42, REQ-17-A14, REQ-17-A12, REQ-17-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `both_enter and pre(session_a) == 'Paused' and pre(session_b) == 'Paused' and not by_turns and (hold_left_a == cycle(0) or not pre(was_full_a)) and (hold_left_b == cycle(0) or not pre(was_full_b))` | `session_a == 'Charging' and session_b == 'Charging'` | 조건부 증명 |

### CHG-096 두 대가 모두 태양광 모드이면 태양광을 합쳐서 지킴

**While** `session_a`와 `session_b`가 모두 `Charging`이고 `solar_mode_a`와 `solar_mode_b`가 모두 참인 동안, 충전 제어기는 `offer_a_da`와 `offer_b_da`를 더한 값을 `solar_spare_da`와 120(12.0A) 중 큰 값 이하로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 두 차가 저마다 태양광에서 남는 만큼을 다 받으면 합쳐서 두 배가 되어 산 전기를 쓰게 된다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: relay_a=1, relay_b=1이고 두 태양광 모드가 모두 듣고 있는 모든 주기에서 offer_a_da + offer_b_da는 solar_spare_da와 120 중 큰 값 이하이다. 두 케이블 320, home_limit_da=1000, home_load_da=0, solar_spare_da=200에서 A가 200으로 혼자 충전 중일 때 B의 시작을 누른 주기에 offer_a_da=100, 10번째 주기에 relay_b=1, offer_b_da=100이다. solar_spare_da가 80이 되면 그 주기부터 6000번째 주기까지 둘 다 60이고, 6001번째 주기에 relay_b=0, lamp_b=4, relay_a=1, offer_a_da=61이며 1초에 1.0A씩 80까지 오른다. A가 80으로 혼자 충전 중일 때 B의 시작을 누르면 relay_b=0, lamp_b=4이고 A는 80 그대로이다
- **출처:** REQ-42-A8, REQ-42-A5, REQ-42-A1, REQ-43-A1, REQ-41, REQ-43, REQ-15, REQ-17-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Charging' and session_b == 'Charging' and solar_mode_a and solar_mode_b` | `offer_a_da + offer_b_da <= max(solar_spare_da, dA(120))` | 조건부 증명 |

### CHG-201 태양광 때문에 커넥터가 넘지 못하는 전류

충전 제어기는 `solar_cap_da`를 `session_a`와 `session_b` 가운데 어느 것도 `Charging`이 아니거나 `prio_split`이면 320으로, 하나라도 `Charging`이고 `prio_split`이 아니고 `keep_any`가 아니면 `solar_max_da`와 320(32.0A) 중 작은 값으로, `keep_any`이면(역시 `prio_split`이 아닐 때) `solar_max_da`와 320과 직전 `solar_cap_da`에 1(0.1A)을 더한 값 가운데 가장 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 커넥터마다 태양광 모드를 켤 수 있고, 켜면 집 한도에 여유가 있어도 태양광에서 남는 만큼만 준다. 함께 충전하는 차에는 태양광 모드가 아니어도 똑같이 준다. 두 커넥터가 값 하나를 함께 쓰므로 늘 똑같다. 충전하다가 모자라지면 6.0A로 받치고, 그보다 낮게 주지 않는다.
- **검증:** 시험: car_b=0, 케이블 320, home_limit_da=1000, home_load_da=0, solar_on_a=1에서 solar_spare_da=100으로 시작하면 그 주기에 offer_a_da=100이다. 80이 되면 그 주기에 80이고, 200이 되면 그 주기에 81, 120번째 주기에 200이고 그 뒤 200을 유지한다. 40이 되면 그 주기에 60이다. 500이면 320까지 오른다. solar_spare_da=100으로 충전 중 solar_on_a가 0이 되거나, 예약을 켰는데 이미 예약 시간 안이면 그 주기에 101이고 220번째 주기에 320이다. 태양광 모드가 아닌 B가 home_limit_da=400에서 320으로 혼자 충전 중일 때 태양광 모드인 A의 시작을 solar_spare_da=100에서 누르면 그 주기에 offer_b_da=100, relay_a=0이고 10번째 주기에 둘 다 100이다. solar_spare_da가 0이 되면 그 주기부터 6000번째 주기까지 둘 다 60이고, 6001번째 주기에 relay_a=0, offer_b_da=61이며 B는 1초에 1.0A씩 오른다
- **출처:** REQ-47, REQ-49, REQ-42-A5, REQ-42-A8, REQ-44-A2, REQ-41-A5, REQ-41-A4, REQ-42-A4, REQ-40, REQ-41, REQ-43, REQ-44, REQ-41-A1, REQ-43-A1, REQ-42-A1, REQ-9-A1, REQ-15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `solar_cap_da == (dA(320) if (session_a != 'Charging' and session_b != 'Charging') or prio_split else (min(solar_max_da, dA(320)) if not keep_any else min(min(solar_max_da, dA(320)), pre(solar_cap_da) + dA(1))))` | 조건부 증명 |

### CHG-202 태양광이 한 대에 줄 만큼 남은 시간 세기

충전 제어기는 `sun_cnt`를 같은 주기에 `solar_enough`이면 직전 `sun_cnt`에 1을 더한 값(최대 600)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 태양광에서 남는 전류가 6.0A 이상인 상태가 끊기지 않고 60초 이어졌는지 가려낸다.
- **검증:** 시험: CHG-026과 CHG-030의 시험으로 확인한다. solar_on_a=1, solar_spare_da=200이 내내 이어지는 중 집 여유가 모자라 쉬었다가 여유가 돌아오면 100번째 주기에 relay_a=1이다
- **출처:** REQ-42-A6, REQ-42-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `sun_cnt == (min(pre(sun_cnt) + cycle(1), cycle(600)) if solar_enough else cycle(0))` | 조건부 증명 |

### CHG-203 태양광이 두 대에 줄 만큼 남은 시간 세기

충전 제어기는 `sun_two_cnt`를 같은 주기의 `solar_spare_da`가 120(12.0A) 이상이면 직전 `sun_two_cnt`에 1을 더한 값(최대 600)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 이미 태양광 모드로 충전 중인 차 옆에 다른 태양광 모드 차를 새로 붙이거나 이을 때, 둘에 6.0A씩 줄 만큼이 60초 이어졌는지 가려낸다.
- **검증:** 시험: solar_spare_da=80에서 태양광 모드인 A가 충전하고 태양광 모드인 B가 쉬던 중 solar_spare_da가 160이 된 주기를 1번째로 세면, 599번째 주기까지 offer_a_da는 160까지 오르고 relay_b=0이다. 600번째 주기에 offer_a_da=80이 되고 610번째 주기에 relay_b=1, offer_b_da=80이다
- **출처:** REQ-42-A6, REQ-42-A1, REQ-42-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `sun_two_cnt == (min(pre(sun_two_cnt) + cycle(1), cycle(600)) if solar_spare_da >= dA(120) else cycle(0))` | 조건부 증명 |

### CHG-204 두 대가 함께 10분을 다 쓰면 A만 이어 감

**When** `sun_over_a`이고 `sun_over_b`이고 `solar_enough`인 주기에 `sun_user_a`이고 `sun_user_b`이고 `power_ok_a`이면, 충전 제어기는 `session_a`를 `Charging`으로, `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 태양광이 한 대에 줄 만큼은 남았는데 둘 다 세우면 남는 태양광을 버리게 된다.
- **검증:** 시험: CHG-096의 시험에서 6001번째 주기에 relay_a=1, relay_b=0, lamp_b=4이다. A와 B를 바꿔 B가 먼저 충전하고 있던 경우에도 함께 10분을 다 쓰면 relay_a=1, relay_b=0이다
- **출처:** REQ-42-A1, REQ-42-A5, REQ-42-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `sun_over_a and sun_over_b and solar_enough and sun_user_a and sun_user_b and power_ok_a` | `session_a == 'Charging' and session_b == 'Paused'` | 조건부 증명 |

### CHG-205 한쪽에만 우선이 걸리면 우선 쪽이 두 배 이상

**While** `session_a`와 `session_b`가 모두 `Charging`이고 `prio_split`인 동안, 충전 제어기는 우선이 걸린 커넥터에 알려 주는 전류(`prio_lead_a`이면 `offer_a_da`, `prio_lead_b`이면 `offer_b_da`)를, 다른 커넥터에 알려 주는 전류의 두 배 이상이거나, 그 커넥터의 케이블 값(`cable_a_da`나 `cable_b_da`)과 같거나, 뜨거워서 낮춘 상한(`heat_lim_a_da`나 `heat_lim_b_da`)과 같거나, 직전보다 1(0.1A) 이상 크면서 다른 커넥터에 알려 주는 전류가 60(6.0A) 이하인 것 가운데 하나가 되게 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 급하게 나가야 하는 차가 더 빨리 차게 한다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: relay_a=1, relay_b=1, prio_a=1, prio_b=0인 모든 주기에서 offer_a_da >= 2 * offer_b_da이거나, offer_a_da == cable_a_da이거나, offer_a_da가 직전보다 커지는 중이고 offer_b_da <= 60이거나, 커넥터 A가 80.0도를 넘은 뒤 아직 다 되돌리지 않은 동안이다. A와 B를 바꿔도 같다
- **출처:** REQ-61, REQ-48-A3, REQ-47-A3, REQ-48-A2, REQ-47-A1, REQ-48-A1, REQ-47, REQ-48

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Charging' and session_b == 'Charging' and prio_lead_a` | `offer_a_da >= 2 * offer_b_da or offer_a_da == cable_a_da or offer_a_da == heat_lim_a_da or (offer_a_da >= pre(offer_a_da) + dA(1) and offer_b_da <= dA(60))` | 조건부 증명 |
| C2 | `session_a == 'Charging' and session_b == 'Charging' and prio_lead_b` | `offer_b_da >= 2 * offer_a_da or offer_b_da == cable_b_da or offer_b_da == heat_lim_b_da or (offer_b_da >= pre(offer_b_da) + dA(1) and offer_a_da <= dA(60))` | 조건부 증명 |

### CHG-206 우선이 걸리지 않은 쪽의 몫

충전 제어기는 `low_share_da`를 `prio_split`이 아니면 0으로, `prio_split`이고 `low_keep`이 아니면 `low_max_da`로, `prio_split`이고 `low_keep`이면 `low_max_da`와 `low_base_da`에 1(0.1A)을 더한 값 중 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 우선이 걸린 쪽에 두 배 이상을 주면서 다른 쪽도 6A 이상으로 충전하고, 우선 쪽이 케이블이나 온도 때문에 못 쓰는 전류는 놀리지 않고 다른 쪽에 준다.
- **검증:** 시험: 두 케이블 320, home_limit_da=400, home_load_da=0에서 200씩 충전 중 A의 우선 버튼을 누른 주기에 offer_a_da=201, offer_b_da=100이고, 그 뒤 A는 매 주기 1씩 올라 67번째 주기에 267이 되고 B는 A의 절반을 따라 133까지 오른다(누른 주기를 1번째로 센다). 그 뒤 267과 133을 유지한다. cable_a_da=160이면 A는 160, B는 1초에 1.0A씩 올라 240이다. cable_a_da=60, home_load_da=240(16A 남음)이면 A는 60, B는 1초에 1.0A씩 올라 100이다. A 267, B 133이던 중 temp_a_dc만 801이 되면 그 주기에 A는 133이고, B는 다음 주기부터 매 주기 1씩 올라 267이 된다. A가 750보다 낮게 식으면 A는 매 주기 1씩 오르고 B는 1씩 내려가 다시 267과 133이 된다. cable_b_da=60이면 둘 다 60이던 중 누른 주기에 A는 61, B는 60이고, A는 320까지 오른다. home_load_da=340(6A 남음)에서 둘 다 30이던 중 A의 우선 버튼을 누르면 그 주기에 relay_b=0, lamp_b=4이고 A는 31부터 60까지 오른다. A가 267, B가 133이던 중 B의 우선 버튼을 누르면 그 주기에 B는 134, A는 67이고, 134번째 주기에 B는 267, A는 133이다. A의 충전이 끝나면 B는 그때 받던 전류에서 1초에 1.0A씩 오른다. solar_on_b=1, solar_spare_da=80이면 B는 80까지, A는 나머지를 받는다
- **출처:** REQ-61, REQ-48-A5, REQ-48-A4, REQ-48-A3, REQ-47-A3, REQ-47-A1, REQ-47-A2, REQ-48-A1, REQ-48-A2, REQ-47, REQ-48, REQ-9-A1, REQ-41, REQ-17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `low_share_da == (dA(0) if not prio_split else low_max_da if not low_keep else min(low_max_da, low_base_da + dA(1)))` | 조건부 증명 |
| C2 | 항상 | `prio_split or low_share_da == dA(0)` | 조건부 증명 |

### CHG-207 직전 시각 저장

충전 제어기는 `clock_seen`을 같은 주기의 `clock_min`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드를 댄 때부터 24시간이 지났는지를 들어오는 시각으로 세기 위해, 한 주기 사이에 지난 분을 안다.
- **검증:** 시험: CHG-097의 시험으로 확인한다
- **출처:** REQ-42-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `clock_seen == clock_min` | 증명됨 |

### CHG-208 커넥터가 정해지지 않은 카드의 24시간 세기

충전 제어기는 `pend_min`을 같은 주기의 `pend_card`가 0이면 0으로, 아니면 `pend_min_now`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드가 어느 커넥터 것인지 늦게 정해져도 24시간은 카드를 댄 때부터 센다.
- **검증:** 시험: 두 대가 카드를 기다릴 때 clock_min=720에 카드를 대고 725에 태양광 모드인 A의 시작을 누르면, 한 번도 충전하지 못한 채 다음 날 720이 된 주기에 user_a=0이다
- **출처:** REQ-42-A9, REQ-42-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `pend_min == (minute(0) if pend_card == 0 else pend_min_now)` | 조건부 증명 |

### CHG-209 우선은 한 번에 한 대만

충전 제어기는 `prio_a`와 `prio_b`를 함께 참으로 하지 않아야 한다

- **분류:** 제약 · 필수 · EARS 상시
- **근거:** 나중에 누른 쪽만 우선이고 먼저 걸렸던 쪽의 우선은 풀린다. 나중에 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: 모든 주기에서 prio_a와 prio_b가 함께 1이 아니다. A와 B의 우선 버튼을 번갈아 누르면 마지막에 누른 쪽만 1이다
- **출처:** REQ-47-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `not (prio_a and prio_b)` | 조건부 증명 |

### CHG-080 리더에 있던 카드 저장

충전 제어기는 `card_seen`을 같은 주기의 `card_id`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드를 새로 댄 순간과 계속 대고 있는 것을 가려낸다.
- **검증:** 시험: CHG-067의 시험으로 확인한다
- **출처:** REQ-25, REQ-28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `card_seen == card_id` | 증명됨 |

### CHG-081 커넥터가 정해지지 않은 카드 저장

충전 제어기는 `pend_card`를 같은 주기에 `bind_a`나 `bind_b`이면 0으로, 아니면 `pend_now`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드를 기다리는 차가 두 대이거나 아직 차를 꽂기 전이면, 어느 커넥터 것인지 정해질 때까지 카드를 받아 둔다.
- **검증:** 시험: car_a=2, car_b=2이고 둘 다 카드가 없을 때 card_id=5를 댔다 떼고 card_id=6을 댔다 뗀 뒤 A의 시작을 누르면 user_a=6이고, 이어서 B의 시작을 눌러도 user_b=0, relay_b=0이다. car_a=0, car_b=0에서 카드를 대고 100주기 뒤 car_a=2가 되면 그 주기에 user_a가 그 카드이고, 시작을 누르면 충전한다
- **출처:** REQ-25-A9, REQ-25-A2, REQ-26, REQ-25-A7, REQ-28-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `pend_card == (0 if bind_a or bind_b else pend_now)` | 조건부 증명 |

### CHG-082 커넥터가 정해지지 않은 카드의 10분 세기

충전 제어기는 `pend_cnt`를 같은 주기의 `pend_card`가 0이면 0으로, 아니면 `pend_age`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드를 대고 10분이 지나면 없던 것으로 한다.
- **검증:** 시험: 두 대가 카드를 기다릴 때 카드를 댄 주기를 0번째로 세어, 6000번째 주기에 A의 시작을 누르면 충전하고 6001번째이면 relay_a=0, user_a=0이다
- **출처:** REQ-26, REQ-25-A2, REQ-25-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `pend_cnt == (cycle(0) if pend_card == 0 else pend_age)` | 조건부 증명 |

### CHG-083 카드 리더의 안내

충전 제어기는 `card_msg`를, 같은 주기에 `card_tap`이면 `card_new`이거나 `card_id`가 직전 `user_a`나 직전 `user_b`와 같을 때 `Accepted`로 그 밖에는 `Rejected`로 하고, `card_tap`이 아니면 `card_id`가 0이 아니거나 `msg_cnt`가 30보다 작을 때 직전 `card_msg`로 그 밖에는 `NoMsg`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상시
- **근거:** 카드를 댄 사람이 받아들여졌는지 안다. 카드를 댄 때부터 3초 동안, 3초가 지나도 카드를 대고 있는 동안은 계속 보여 준다.
- **검증:** 시험: card_id=5를 댄 주기에 card_msg=1이고 바로 떼면 댄 주기를 0번째로 세어 29번째 주기까지 1, 30번째 주기에 0이다. 100주기 동안 대고 있으면 그동안 1이고 뗀 주기에 0이다. card_id=99이면 1 대신 2이다. 5와 6으로 두 대가 충전 중일 때 7을 대면 2이고 5를 대면 1이다
- **출처:** REQ-25, REQ-25-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `((card_msg == 'Accepted' if card_new or card_id == pre(user_a) or card_id == pre(user_b) else card_msg == 'Rejected') if card_tap else (card_msg == pre(card_msg) if card_id != 0 or msg_cnt < cycle(30) else card_msg == 'NoMsg'))` | 증명됨 |

### CHG-085 카드 한 장은 한 커넥터에만

**While** 직전 `user_a`, `user_b`, `pend_card` 가운데 0이 아닌 것들이 서로 다른 동안, 충전 제어기는 `user_a`, `user_b`, `pend_card` 가운데 0이 아닌 것들을 서로 다르게 해야 한다

- **분류:** 보안 · 필수 · EARS 상태
- **근거:** 카드를 다시 댔을 때 어느 커넥터를 멈출지 언제나 하나로 정해져야 한다.
- **검증:** 시험: user_a=5로 충전 중 car_b=2에서 5를 다시 대면 relay_a=0이 되고 user_b=0이다. 모든 주기에서 user_a와 user_b가 같으면 둘 다 0이다
- **출처:** REQ-25-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(pre(user_a) == 0 or (pre(user_a) != pre(user_b) and pre(user_a) != pre(pend_card))) and (pre(user_b) == 0 or pre(user_b) != pre(pend_card))` | `(user_a == 0 or (user_a != user_b and user_a != pend_card)) and (user_b == 0 or user_b != pend_card)` | 조건부 증명 |

### CHG-084 카드를 댄 뒤 지난 시간 세기

충전 제어기는 `msg_cnt`를 같은 주기에 `card_tap`이면 0으로, 아니면 직전 `msg_cnt`에 1을 더한 값(최대 30)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드 안내를 보여 줄 3초를 센다.
- **검증:** 시험: CHG-083의 시험으로 확인한다
- **출처:** REQ-25-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `msg_cnt == (cycle(0) if card_tap else min(pre(msg_cnt) + cycle(1), cycle(30)))` | 증명됨 |

### CHG-212 정비 모드

충전 제어기는 `service_on`을 같은 주기에 `service_key`가 참이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 정비 열쇠를 돌린 동안만 정비 모드이다.
- **검증:** 시험: 모든 주기에서 service_on=service_key이다. service_key=1이어도 카드 없이 start_btn_a를 누르면 relay_a=0이다
- **출처:** REQ-62-A1, REQ-57, REQ-58

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(service_on, service_key)` | 증명됨 |

### CHG-090 리셋 버튼이 눌려 있었는지 저장

충전 제어기는 `reset_seen`을 같은 주기에 `reset_btn`이 참이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 사람이 정비 모드에서 리셋 버튼을 새로 누른 순간만 리셋으로 본다(`reset_press`).
- **검증:** 시험: 아래는 모두 service_key=1에서 한다. service_key=0에서는 reset_btn을 새로 눌러도 need_reset_a=1 그대로이고, 누른 채 service_key를 1로 해도 1이다. need_reset_a=1, leak_a=1에서 reset_btn을 1로 하고 누른 채 leak_a가 0이 되어도 need_reset_a=1이고, reset_btn을 0으로 했다가 1로 한 주기에 need_reset_a=0이다. 두 커넥터가 모두 리셋을 기다리고 원인이 없으면 같은 주기에 둘 다 풀리고, leak_b=1이면 need_reset_b만 1로 남는다
- **출처:** REQ-62, REQ-36

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(reset_seen, reset_btn)` | 증명됨 |

### CHG-210 전원이 들어온 뒤 지난 시간 세기

충전 제어기는 `on_cnt`를 직전 `on_cnt`에 1을 더한 값(최대 6001)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 정전 뒤 첫 주기를 가려내고, 전원이 들어온 지 5분이 지났는지 안다.
- **검증:** 시험: CHG-305, CHG-306의 시험으로 확인한다
- **출처:** REQ-54, REQ-55

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `on_cnt == min(pre(on_cnt) + cycle(1), cycle(6001))` | 조건부 증명 |

### CHG-211 정전으로 끊긴 두 대에서 B를 먼저 이을 때 A는 1분 뒤

**When** 직전 `session_a`와 `session_b`가 모두 `Paused`이고 `both_cut`이고 `later_a`인 주기에 `both_enter`이면, 충전 제어기는 `session_b`를 `Charging`으로, `session_a`를 `Paused`로, `hold_cnt_a`를 `hold_left_a`와 100(10초)과 `cut_gap_a` 중 가장 큰 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 우선이 걸린 차, 예약이 먼저 끝나는 차, 예약이 있는 차가 먼저 이어지게 하고 두 대를 한꺼번에 켜지 않는다.
- **검증:** 시험: 두 케이블 320, home_limit_da=400, home_load_da=0, saved_ok=1, 두 saved_lamp가 2이고 카드 번호가 다르고 두 차가 모두 2이다. 두 예약의 시작이 1380이고 A의 끝이 420, B의 끝이 360이고 clock_min=120에 들어오면 3001번째 주기에 relay_b=1, relay_a=0, lamp_a=4이고 3601번째 주기에 처음 relay_a=1이다. B의 예약만 켜져 있어도 같다. 거기에 saved_prio_a=1이면 A가 3001번째, B가 3601번째이다
- **출처:** REQ-54, REQ-54-A1, REQ-52-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `both_enter and pre(session_a) == 'Paused' and pre(session_b) == 'Paused' and both_cut and later_a` | `session_b == 'Charging' and session_a == 'Paused' and hold_cnt_a == max(max(hold_left_a, cycle(100)), cut_gap_a)` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P9 | 집 전류 측정값이 정상(0~100.0A)인 주기에 어느 커넥터든 전기가 통하면, 두 차에 써도 된다고 알린 전류와 집의 다른 전기 제품이 쓰는 전류를 모두 더한 값이 집 한도(10.0A보다 작게 들어오면 20.0A) 이하이다. 정상값이 600주기를 넘게 없었으면 두 커넥터 모두, 차가 내준 전류보다 1.0A 넘게 더 쓰는 상태가 50주기를 넘긴 주기에는 그 커넥터에 전기가 끊겨 있다 | `implies((relay_a or relay_b) and home_load_da >= dA(0) and home_load_da <= dA(1000), offer_a_da + offer_b_da + home_load_da <= (dA(200) if home_limit_da < dA(100) else home_limit_da)) and implies(home_bad_cnt > cycle(600), not relay_a and not relay_b) and implies(over_cnt_a > cycle(50), not relay_a) and implies(over_cnt_b > cycle(50), not relay_b)` | 증명됨 (1단계 귀납) |
| CHG-P13 | 시험 전류(test_on_a, test_on_b)로 통하는 전기는 빼고 본다. 두 커넥터에 모두 전기가 통하고, 어느 쪽에도 우선이 걸려 있지 않으면 두 차에 알려 주는 전류가 똑같거나, 적은 쪽이 뜨거워서 낮춘 커넥터(320보다 작은 heat_lim_a_da나 heat_lim_b_da와 같음)이다. 다른 커넥터가 뜨거워 낮춰졌어도, 낮춰지지 않은 커넥터에 알려 주는 전류는 두 케이블 값과 커넥터 하나가 쓰기로 한 전류(home_share_da)와 태양광 상한(solar_cap_da) 가운데 가장 작은 값과 같다 | `implies(relay_a and relay_b and not test_on_a and not test_on_b and not prio_a and not prio_b, (offer_a_da == offer_b_da or (offer_a_da < offer_b_da and heat_lim_a_da < dA(320) and offer_a_da == heat_lim_a_da) or (offer_b_da < offer_a_da and heat_lim_b_da < dA(320) and offer_b_da == heat_lim_b_da)) and implies(heat_lim_a_da == dA(320), offer_a_da == min(min(cable_a_da, cable_b_da), min(home_share_da, solar_cap_da))) and implies(heat_lim_b_da == dA(320), offer_b_da == min(min(cable_a_da, cable_b_da), min(home_share_da, solar_cap_da))))` | 증명됨 (1단계 귀납) |
| CHG-P16 | 시험 전류(test_on_a, test_on_b)로만 전기가 통하는 때는 빼고 본다. 어느 커넥터든 전기가 통하는 동안 알려 주는 전류와 집에서 커넥터 하나가 쓰기로 한 전류는 3.0A 이상이다. 한쪽에만 우선이 걸려 나누는 동안(prio_split) 우선이 걸리지 않은 쪽이 쓰기로 한 전류(low_share_da)도 3.0A 이상이다 | `implies(relay_a, offer_a_da >= dA(30)) and implies(relay_b, offer_b_da >= dA(30)) and implies((relay_a and not test_on_a) or (relay_b and not test_on_b), home_share_da >= dA(30)) and implies(((relay_a and not test_on_a) or (relay_b and not test_on_b)) and prio_split, low_share_da >= dA(30))` | 증명됨 (2단계 귀납) |
| CHG-P23 | 두 커넥터에 같은 카드가 함께 인증되는 일이 없고, 아직 커넥터가 정해지지 않은 카드도 두 커넥터에 인증된 카드와 다르다 | `implies(user_a != 0, user_a != user_b) and implies(pend_card != 0, pend_card != user_a and pend_card != user_b)` | 증명됨 (1단계 귀납) |
| CHG-P33 | 시험 전류(test_on_a, test_on_b)로 통하는 전기는 빼고 본다. 두 커넥터의 태양광 모드가 모두 듣고 있고 둘 다 전기가 통하면, 두 차에 알려 주는 전류를 더한 값은 태양광에서 남는 전류 이하이거나, 그 전류가 12A보다 작고 두 커넥터에서 모자란 채 충전한 시간이 저마다 합쳐서 6000주기(10분)를 넘기지 않은 채 한 대에 6A 이하이다 | `implies(relay_a and relay_b and not test_on_a and not test_on_b and solar_mode_a and solar_mode_b, offer_a_da + offer_b_da <= solar_spare_da or (solar_spare_da < dA(120) and solar_low_cnt_a <= cycle(6000) and solar_low_cnt_b <= cycle(6000) and offer_a_da <= dA(60) and offer_b_da <= dA(60)))` | 증명됨 (1단계 귀납) |
| CHG-P34 | 집에 남는 전류가 12A 이상이고 모자랐던 집 전류가 돌아와 다시 올라가는 중이 아니면, 전기가 통하는 커넥터에 알려 주는 전류는 태양광이 모자라더라도 6A 이상이다. 다시 올라가는 중이란 커넥터 하나가 쓰기로 한 집 전류(home_share_da)가 6A보다 작고 직전보다 0.1A 이상 큰 것이다. 한쪽에만 우선이 걸려 나눌 때는 우선이 걸리지 않은 쪽이 쓰기로 한 전류(low_share_da)가 6A보다 작은 것도 그렇게 본다. 단, 그쪽이 직전에 6A 이상 받고 있었으면 아니다. 한쪽에만 우선이 걸려 나누던 것이 막 끝나, 적게 받던 쪽의 전류(6A보다 작음)에서 다시 올라가는 것도 그렇게 본다 | `implies(home_room_da >= dA(120) and not (home_share_da < dA(60) and (home_share_da >= pre(home_share_da) + dA(1) or (low_goes_on and home_share_da >= pre(low_share_da) + dA(1)))) and not (prio_split and low_share_da < dA(60) and (pre(offer_b_da) if prio_a else pre(offer_a_da)) < dA(60)), implies(relay_a, offer_a_da >= dA(60)) and implies(relay_b, offer_b_da >= dA(60)))` | 증명됨 (2단계 귀납) |
| CHG-P41 | 시험 전류(test_on_a, test_on_b)로 통하는 전기는 빼고 본다. 두 커넥터에 우선이 함께 걸려 있는 일은 없다. 어느 한쪽에 우선이 걸린 채 두 커넥터에 모두 전기가 통하면, 집에 남는 전류(집 한도에서 마지막 정상값을 뺀 값. 집 한도가 10.0A보다 작게 들어오면 20.0A로 본다)가 18A 이상이거나, 거기서 우선이 걸린 커넥터가 케이블과 온도 때문에 넘지 못하는 전류(own_cap_a_da나 own_cap_b_da)를 뺀 값이 6A 이상이다 | `not (prio_a and prio_b) and implies(relay_a and relay_b and not test_on_a and not test_on_b and (prio_a or prio_b), (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da >= dA(180) or (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da - (own_cap_a_da if prio_a else own_cap_b_da) >= dA(60))` | 증명됨 (1단계 귀납) |
| CHG-P47 | 시험 전류(test_on_a, test_on_b)로 통하는 전기는 빼고 본다. 두 커넥터가 모두 정전으로 끊긴 충전을 가지고 있었으면(직전 cut_rest_a와 cut_rest_b가 모두 참), 두 시작 버튼이 함께 눌려 있지 않은 한 같은 주기에 함께 충전을 시작하지 않는다. 한쪽이 먼저 시작한 주기에, 다른 쪽이 아직 기다리고 있으면 그쪽에는 600주기(1분)의 차례가 생긴다. 둘 다 가지고 있는 동안에는 두 요청 모두 쉬거나 차를 기다리거나 예약 시각을 기다린다(session_a와 session_b가 Paused, Waiting, Idle 중 하나). 예약 시각을 기다리는 것(Idle)은 전원이 들어온 뒤 3000번째 주기 전까지뿐이다 | `implies(cut_rest_a and cut_rest_b, session_a in {'Paused', 'Waiting', 'Idle'} and session_b in {'Paused', 'Waiting', 'Idle'}) and implies((cut_rest_a and session_a == 'Idle') or (cut_rest_b and session_b == 'Idle'), on_cnt < cycle(3000)) and implies(pre(cut_rest_a) and pre(cut_rest_b) and not (start_btn_a and start_btn_b), not (relay_a and not test_on_a and relay_b and not test_on_b) and implies(relay_a and not test_on_a and cut_rest_b, hold_cnt_b >= cycle(600)) and implies(relay_b and not test_on_b and cut_rest_a, hold_cnt_a >= cycle(600)))` | 증명됨 (2단계 귀납) |
| CHG-P49 | 두 커넥터가 모두 정전으로 끊긴 충전을 가지고 쉬고 있었고, 남은 차례가 없고, 이번 주기에 함께 붙으려 하면(both_enter) 한쪽에만 전기가 통한다. 한쪽에만 우선이 걸려 있으면 그쪽이다. 어느 쪽에도 우선이 없으면, 한쪽만 예약이 켜져 있을 때 그쪽이고, 둘 다 켜져 있을 때 예약 끝 시각이 먼저 오는 쪽(end_left_a와 end_left_b 가운데 작은 쪽)이고, 둘 다 꺼져 있을 때 A이다. 둘 다 켜져 있고 끝 시각이 같으면 어느 쪽인지 말하지 않는다 | `implies(both_enter and pre(cut_rest_a) and pre(cut_rest_b) and pre(session_a) == 'Paused' and pre(session_b) == 'Paused' and hold_left_a == cycle(0) and hold_left_b == cycle(0), implies(prio_a and not prio_b, relay_a and not relay_b) and implies(prio_b and not prio_a, relay_b and not relay_a) and implies(not prio_a and not prio_b and sched_on_a and (not sched_on_b or end_left_a < end_left_b), relay_a and not relay_b) and implies(not prio_a and not prio_b and sched_on_b and (not sched_on_a or end_left_b < end_left_a), relay_b and not relay_a) and implies(not prio_a and not prio_b and not sched_on_a and not sched_on_b, relay_a and not relay_b))` | 증명됨 (1단계 귀납) |
| CHG-P48 | 시험 전류(test_on_a, test_on_b)로 통하는 전기는 빼고 본다. 한쪽에 전기가 통하던 중에 다른 쪽이 새로 붙은 주기에는, 그쪽에 남아 있던 차례가 1주기 이하이다. 옆에 전기가 통하는 동안 붙기 전 1초를 기다리는 중이면(첫 주기는 뺀다) 남은 차례와 기다린 주기를 더한 값은 10주기 이하이다 | `implies(session_a == 'Joining' and pre(session_a) == 'Joining' and pre(relay_b), hold_cnt_a + join_cnt_a <= cycle(10)) and implies(session_b == 'Joining' and pre(session_b) == 'Joining' and pre(relay_a), hold_cnt_b + join_cnt_b <= cycle(10)) and implies(relay_a and not test_on_a and not pre(relay_a) and pre(relay_b) and not pre(test_on_b) and relay_b, pre(hold_cnt_a) <= cycle(1)) and implies(relay_b and not test_on_b and not pre(relay_b) and pre(relay_a) and not pre(test_on_a) and relay_a, pre(hold_cnt_b) <= cycle(1))` | 증명됨 (3단계 귀납) |
| CHG-P54 | 두 커넥터를 함께 시험하던 중 집에 남는 전류(집 한도에서 마지막 정상값을 뺀 값)가 12A보다 작아졌으면, 6A 이상이고 정비 열쇠와 정지와 고장과 집 전류 측정값이 두 커넥터 모두 시험을 이어 갈 수 있는 한, 적어도 한 커넥터의 시험은 계속된다 | `implies(pre(test_on_a) and pre(test_on_b) and pre(test_left_a) > cycle(1) and pre(test_left_b) > cycle(1) and service_key and not stop_btn_a and not stop_btn_b and fault_a == 'NoFault' and fault_b == 'NoFault' and home_bad_cnt <= cycle(600) and ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) >= dA(60), test_on_a or test_on_b)` | 증명됨 (2단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| CHG-AB-S101 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 정전으로 끊긴 충전이 아님. 우선 충전을 누르지 않음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐, B의 차는 다 찼던 차가 아님. 집 한도 40A, 집에서 다른 전기는 안 씀, 두 케이블 32A. A가 32A를 받아 실제로는 10A만 쓰는 중에 B에서 시작을 새로 누름 → A를 20A로 먼저 낮추고 B는 1초 동안 전기 없이 기다리는 중 표시 (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=참, `pre(start_seen_b)`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `cable_a_da`=320, `cable_b_da`=320, `meas_a_da`=100, `home_limit_da`=400, `home_load_da`=0, `pre(session_a)`=Charging, `pre(session_b)`=Idle, `pre(offer_a_da)`=320, `pre(home_share_da)`=400, `sched_on_a`=거짓, `sched_on_b`=거짓, `pre(was_full_b)`=거짓, `pre(hold_cnt_b)`=0, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=거짓, `pre(auth_cnt_b)`=100, `pre(self_stop_b)`=거짓, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(solar_cap_da)`=320, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(cut_rest_a)`=거짓, `pre(cut_rest_b)`=거짓, `service_key`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓, `pre(cut_wait_b)`=거짓) | `relay_a`=참, `offer_a_da`=200, `lamp_a`=LampCharging, `relay_b`=거짓, `offer_b_da`=0, `lamp_b`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S102 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 정전으로 끊긴 충전이 아님. 우선 충전을 누르지 않음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐, B의 차는 다 찼던 차가 아님. 위와 같은데 A의 차가 실제로 32A를 쓰는 중 → 똑같이 A를 20A로 먼저 낮추고 B는 1초 동안 전기 없이 기다리는 중 표시 (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=참, `pre(start_seen_b)`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `cable_a_da`=320, `cable_b_da`=320, `meas_a_da`=320, `home_limit_da`=400, `home_load_da`=0, `pre(session_a)`=Charging, `pre(session_b)`=Idle, `pre(offer_a_da)`=320, `pre(home_share_da)`=400, `sched_on_a`=거짓, `sched_on_b`=거짓, `pre(was_full_b)`=거짓, `pre(hold_cnt_b)`=0, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=거짓, `pre(auth_cnt_b)`=100, `pre(self_stop_b)`=거짓, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(solar_cap_da)`=320, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(cut_rest_a)`=거짓, `pre(cut_rest_b)`=거짓, `service_key`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓, `pre(cut_wait_b)`=거짓) | `relay_a`=참, `offer_a_da`=200, `lamp_a`=LampCharging, `relay_b`=거짓, `offer_b_da`=0, `lamp_b`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S103 | 직전에 시험 중도 아니었음. 우선 충전을 누르지 않음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 카드가 인증된 차. 예약 꺼짐. 집 한도 60A, 집에서 다른 전기는 안 씀, A 케이블 32A, B 케이블 16A, 두 대가 함께 충전 중 → 둘 다 16A. 남는 28A는 쓰지 않음 (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `cable_a_da`=320, `cable_b_da`=160, `meas_a_da`=160, `meas_b_da`=160, `home_limit_da`=600, `home_load_da`=0, `pre(session_a)`=Charging, `pre(session_b)`=Charging, `pre(offer_a_da)`=160, `pre(offer_b_da)`=160, `pre(home_share_da)`=300, `sched_on_a`=거짓, `sched_on_b`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=참, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(solar_cap_da)`=320, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=참, `offer_a_da`=160, `relay_b`=참, `offer_b_da`=160 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S105 | 직전에 시험 중도 아니었음. 우선 충전을 누르지 않음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 카드가 인증된 차. 예약 꺼짐. 집 한도 40A, 두 대가 함께 충전 중 집에서 29A를 쓰게 됨(11A 남음) → 끊지 않고 둘 다 5.5A로 계속 충전 (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `home_limit_da`=400, `home_load_da`=290, `meas_a_da`=60, `meas_b_da`=60, `pre(session_a)`=Charging, `pre(session_b)`=Charging, `pre(offer_a_da)`=100, `pre(offer_b_da)`=100, `cable_a_da`=320, `cable_b_da`=320, `pre(home_share_da)`=100, `sched_on_a`=거짓, `sched_on_b`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=참, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(solar_cap_da)`=320, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=참, `offer_a_da`=55, `lamp_a`=LampCharging, `relay_b`=참, `offer_b_da`=55, `lamp_b`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S106 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 정전으로 끊긴 충전이 아님. 우선 충전을 누르지 않음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐, B의 차는 다 찼던 차가 아님. 집 한도 40A, 집에서 32A 사용. A가 혼자 8A로 충전 중에 B에서 시작을 새로 누름 → A를 끊지 않고 4A로 낮추고, B는 1초 동안 기다리는 중 표시 (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=참, `pre(start_seen_b)`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `home_limit_da`=400, `home_load_da`=320, `meas_a_da`=80, `pre(session_a)`=Charging, `pre(session_b)`=Idle, `pre(offer_a_da)`=80, `pre(home_share_da)`=80, `sched_on_a`=거짓, `sched_on_b`=거짓, `pre(was_full_b)`=거짓, `pre(hold_cnt_b)`=0, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=거짓, `pre(auth_cnt_b)`=100, `pre(self_stop_b)`=거짓, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(solar_cap_da)`=320, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(cut_rest_a)`=거짓, `pre(cut_rest_b)`=거짓, `service_key`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓, `pre(cut_wait_b)`=거짓) | `relay_a`=참, `offer_a_da`=40, `lamp_a`=LampCharging, `relay_b`=거짓, `offer_b_da`=0, `lamp_b`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S107 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 정전으로 끊긴 충전이 아님. 우선 충전을 누르지 않음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 카드가 인증된 차. 예약 꺼짐. 집 한도 40A, 두 케이블 32A. 두 대가 함께 쉬던 중 집에서 34A를 쓰는 상태(6A 남음)가 10초째 이어짐, 둘 다 1시간 안에 세 번째 쉼은 아님 → 버튼 없이 둘 다 바로 3A로 충전 (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `cable_a_da`=320, `cable_b_da`=320, `home_limit_da`=400, `home_load_da`=340, `pre(session_a)`=Paused, `pre(session_b)`=Paused, `pre(resume_cnt_a)`=99, `pre(resume_cnt_b)`=99, `pre(long_rest_a)`=거짓, `pre(long_rest_b)`=거짓, `sched_on_a`=거짓, `sched_on_b`=거짓, `pre(hold_cnt_a)`=0, `pre(hold_cnt_b)`=0, `card_id`=0, `pre(user_a)`=5, `pre(user_b)`=6, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(cut_rest_a)`=거짓, `pre(cut_rest_b)`=거짓, `service_key`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=참, `offer_a_da`=30, `relay_b`=참, `offer_b_da`=30 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S108 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 정전으로 끊긴 충전이 아님. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 카드가 인증된 차. 예약 꺼짐. 집 한도 40A, 두 대가 함께 쉬던 중 집에서 10A만 쓰는 상태가 10초째 이어짐. A만 1시간 안에 세 번째 쉼이고 쉰 지 2분째 → B는 바로 30A로 충전하고, A는 5분을 채울 때까지 기다리는 중 표시 (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `home_limit_da`=400, `home_load_da`=100, `pre(session_a)`=Paused, `pre(session_b)`=Paused, `pre(resume_cnt_a)`=99, `pre(resume_cnt_b)`=99, `pre(long_rest_a)`=참, `pre(rest_age1_a)`=1199, `pre(long_rest_b)`=거짓, `cable_b_da`=320, `sched_on_a`=거짓, `sched_on_b`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(user_b)`=6, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(cut_rest_a)`=거짓, `pre(cut_rest_b)`=거짓, `service_key`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=거짓, `lamp_a`=LampWaiting, `relay_b`=참, `offer_b_da`=300, `lamp_b`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S109 | 직전에 시험 중도 아니었음. 우선 충전을 누르지 않음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 카드가 인증된 차. 예약 꺼짐. 집 한도 40A, 집에서 다른 전기는 안 씀, 두 케이블 32A. 둘 다 20A로 충전하던 중 A의 주인이 카드를 댄 채 A의 정지를 누름 → A만 끊기고 잠겨 있으므로 기다리는 중 표시, B는 계속 충전하며 20.1A부터 1초에 1.0A씩 오름 (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=참, `stop_btn_b`=거짓, `cable_a_da`=320, `cable_b_da`=320, `meas_a_da`=200, `meas_b_da`=200, `home_limit_da`=400, `home_load_da`=0, `pre(session_a)`=Charging, `pre(session_b)`=Charging, `pre(offer_a_da)`=200, `pre(offer_b_da)`=200, `pre(home_share_da)`=200, `sched_on_a`=거짓, `sched_on_b`=거짓, `card_id`=5, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=참, `pre(card_seen)`=5, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(solar_cap_da)`=320, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting, `relay_b`=참, `offer_b_da`=201, `lamp_b`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S110 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 정전으로 끊긴 충전이 아님. 우선 충전을 누르지 않음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐, B의 차는 다 찼던 차가 아님. 집 전류 센서가 이상한 지 10초째(마지막 정상값 10A, 집 한도 40A), A가 30A로 충전 중인데 B에서 시작을 새로 누름 → 마지막 정상값으로 계산해 A를 15A로 낮추고, B는 1초 동안 기다리는 중 표시(그 뒤 둘 다 15A) (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=참, `pre(start_seen_b)`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `meas_a_da`=60, `home_limit_da`=400, `home_load_da`=-1, `pre(home_last_da)`=100, `pre(home_bad_cnt)`=99, `pre(session_a)`=Charging, `pre(session_b)`=Idle, `pre(offer_a_da)`=300, `cable_a_da`=320, `cable_b_da`=320, `pre(home_share_da)`=300, `sched_on_a`=거짓, `sched_on_b`=거짓, `pre(was_full_b)`=거짓, `pre(hold_cnt_b)`=0, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=거짓, `pre(auth_cnt_b)`=100, `pre(self_stop_b)`=거짓, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(solar_cap_da)`=320, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(cut_rest_a)`=거짓, `pre(cut_rest_b)`=거짓, `service_key`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓, `pre(cut_wait_b)`=거짓) | `relay_a`=참, `offer_a_da`=150, `lamp_a`=LampCharging, `relay_b`=거짓, `offer_b_da`=0, `lamp_b`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S111 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 정전으로 끊긴 충전이 아님. 우선 충전을 누르지 않음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 카드가 인증된 차. 예약 꺼짐. 집 한도 40A, 집에서 32A 사용. B의 시작을 받고 A를 8A에서 4A로 낮춘 지 1초(10주기)가 됨 → B를 붙여 둘 다 4A로 충전 (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `home_limit_da`=400, `home_load_da`=320, `meas_a_da`=40, `pre(session_a)`=Charging, `pre(session_b)`=Joining, `pre(offer_a_da)`=40, `pre(home_share_da)`=40, `pre(join_cnt_b)`=9, `sched_on_a`=거짓, `sched_on_b`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(solar_cap_da)`=320, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(cut_rest_a)`=거짓, `pre(cut_rest_b)`=거짓, `service_key`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓, `pre(cut_wait_b)`=거짓) | `relay_a`=참, `offer_a_da`=40, `lamp_a`=LampCharging, `relay_b`=참, `offer_b_da`=40, `lamp_b`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S112 | 직전에 시험 중도 아니었음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 카드가 인증된 차. 예약 꺼짐. 집 한도 40A, 집에서 32A 사용. 둘 다 4A로 충전하던 중 B가 다 참 → A는 4.1A가 되고 1초에 1.0A씩 8A까지 오름 (`car_a`=Request, `car_b`=Full, `start_btn_a`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `cable_a_da`=320, `cable_b_da`=320, `meas_a_da`=40, `home_limit_da`=400, `home_load_da`=320, `pre(session_a)`=Charging, `pre(session_b)`=Charging, `pre(offer_a_da)`=40, `pre(offer_b_da)`=40, `pre(home_share_da)`=40, `sched_on_a`=거짓, `sched_on_b`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=참, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(solar_cap_da)`=320, `pre(test_on_a)`=거짓) | `relay_a`=참, `offer_a_da`=41, `lamp_a`=LampCharging, `relay_b`=거짓, `lamp_b`=LampDone | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S201 | 직전에 시험 중도 아니었음. 우선 충전을 누르지 않음. 태양광 모드 꺼짐. 두 커넥터 모두 누설이 없고 뜨겁지 않음. 카드가 인증된 차. 예약 꺼짐. 집 한도 40A, 집에서 다른 전기는 안 씀, 두 케이블 32A. 둘 다 20A로 충전하며 20A씩 쓰던 중 B의 차가 25A를 씀 → B만 바로 끊고 잠겨 있으므로 기다리는 중 표시. A는 계속 충전 (`sched_on_a`=거짓, `sched_on_b`=거짓, `start_btn_a`=거짓, `stop_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_b`=거짓, `car_a`=Request, `car_b`=Request, `cable_a_da`=320, `cable_b_da`=320, `home_limit_da`=400, `home_load_da`=0, `meas_a_da`=200, `meas_b_da`=250, `pre(session_a)`=Charging, `pre(session_b)`=Charging, `pre(offer_a_da)`=200, `pre(offer_b_da)`=200, `pre(follow_a_da)`=200, `pre(follow_b_da)`=200, `pre(home_share_da)`=200, `pre(over_cnt_a)`=0, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=참, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `solar_on_a`=거짓, `solar_on_b`=거짓, `pre(solar_cap_da)`=320, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓) | `relay_a`=참, `offer_a_da`=201, `lamp_a`=LampCharging, `relay_b`=거짓, `offer_b_da`=0, `lamp_b`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S954 | 직전에 시험 중도 아니었음. 우선 충전을 누르지 않음. 집 한도 40A, 집에서 다른 전기는 안 씀, 케이블 32A, 고장 없음. A만 태양광 모드이고 예약은 모두 꺼짐. 두 대가 10A씩 충전 중, 태양광에서 10A 남음 → B도 A에 맞춰 똑같이 10A (`home_limit_da`=400, `home_load_da`=0, `cable_a_da`=320, `card_id`=0, `leak_a`=거짓, `temp_a_dc`=250, `start_btn_a`=거짓, `stop_btn_a`=거짓, `car_a`=Request, `solar_on_a`=참, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `pre(user_a)`=5, `solar_on_b`=거짓, `solar_spare_da`=100, `meas_a_da`=100, `meas_b_da`=100, `pre(offer_a_da)`=100, `pre(offer_b_da)`=100, `pre(home_share_da)`=200, `pre(solar_low_cnt_a)`=0, `pre(solar_low_cnt_b)`=0, `pre(session_a)`=Charging, `pre(lock_a)`=참, `pre(over_cnt_a)`=0, `sched_on_a`=거짓, `car_b`=Request, `cable_b_da`=320, `stop_btn_b`=거짓, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `pre(user_b)`=6, `pre(session_b)`=Charging, `pre(lock_b)`=참, `pre(over_cnt_b)`=0, `sched_on_b`=거짓, `start_btn_b`=거짓, `pre(solar_cap_da)`=100, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=참, `offer_a_da`=100, `relay_b`=참, `offer_b_da`=100 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S951 | 직전에 시험 중도 아니었음. 우선 충전을 누르지 않음. 집 한도 40A, 집에서 다른 전기는 안 씀, 케이블 32A, 고장 없음. 두 커넥터 모두 태양광 모드로 10A씩 충전 중 태양광에서 남는 전류가 8A로 줄어듦 → 사 온 전기를 보태 둘 다 6A로 계속 충전 중 (`home_limit_da`=400, `home_load_da`=0, `cable_a_da`=320, `card_id`=0, `leak_a`=거짓, `temp_a_dc`=250, `start_btn_a`=거짓, `stop_btn_a`=거짓, `car_a`=Request, `solar_on_a`=참, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `pre(user_a)`=5, `solar_on_b`=참, `solar_spare_da`=80, `meas_a_da`=100, `meas_b_da`=100, `pre(offer_a_da)`=100, `pre(offer_b_da)`=100, `pre(home_share_da)`=200, `pre(solar_low_cnt_a)`=0, `pre(solar_low_cnt_b)`=0, `pre(session_a)`=Charging, `pre(lock_a)`=참, `pre(over_cnt_a)`=0, `sched_on_a`=거짓, `car_b`=Request, `cable_b_da`=320, `stop_btn_b`=거짓, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `pre(user_b)`=6, `pre(session_b)`=Charging, `pre(lock_b)`=참, `pre(over_cnt_b)`=0, `sched_on_b`=거짓, `start_btn_b`=거짓, `pre(solar_cap_da)`=100, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=참, `offer_a_da`=60, `relay_b`=참, `offer_b_da`=60 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S953 | 직전에 시험 중도 아니었음. 우선 충전을 누르지 않음. 집 한도 40A, 집에서 다른 전기는 안 씀, 케이블 32A, 고장 없음. 같은 두 대가 태양광 8A로 6A씩 버틴 지 10분을 막 넘김 → B만 끊고 기다리는 중. A는 6.1A부터 1초에 1A씩 8A까지 오름 (`home_limit_da`=400, `home_load_da`=0, `cable_a_da`=320, `card_id`=0, `leak_a`=거짓, `temp_a_dc`=250, `start_btn_a`=거짓, `stop_btn_a`=거짓, `car_a`=Request, `solar_on_a`=참, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `pre(user_a)`=5, `solar_on_b`=참, `solar_spare_da`=80, `meas_a_da`=60, `meas_b_da`=60, `pre(offer_a_da)`=60, `pre(offer_b_da)`=60, `pre(home_share_da)`=200, `pre(solar_low_cnt_a)`=6000, `pre(solar_low_cnt_b)`=6000, `pre(session_a)`=Charging, `pre(lock_a)`=참, `pre(over_cnt_a)`=0, `sched_on_a`=거짓, `car_b`=Request, `cable_b_da`=320, `stop_btn_b`=거짓, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `pre(user_b)`=6, `pre(session_b)`=Charging, `pre(lock_b)`=참, `pre(over_cnt_b)`=0, `sched_on_b`=거짓, `start_btn_b`=거짓, `pre(solar_cap_da)`=60, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓) | `relay_a`=참, `offer_a_da`=61, `relay_b`=거짓, `lamp_b`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S952 | 직전에 시험 중도 아니었음. 우선 충전을 누르지 않음. 집 한도 40A, 집에서 다른 전기는 안 씀, 케이블 32A, 고장 없음. A만 태양광 모드. A와 B가 똑같이 6A로 충전 중 태양광이 0A인 지 10분을 막 넘김 → A만 끊고 기다리는 중. B는 6.1A부터 1초에 1A씩 다시 오름 (`home_limit_da`=400, `home_load_da`=0, `cable_a_da`=320, `card_id`=0, `leak_a`=거짓, `temp_a_dc`=250, `start_btn_a`=거짓, `stop_btn_a`=거짓, `car_a`=Request, `solar_on_a`=참, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `pre(user_a)`=5, `solar_on_b`=거짓, `solar_spare_da`=0, `meas_a_da`=60, `meas_b_da`=60, `pre(offer_a_da)`=60, `pre(offer_b_da)`=60, `pre(home_share_da)`=200, `pre(solar_low_cnt_a)`=6000, `pre(session_a)`=Charging, `pre(lock_a)`=참, `pre(over_cnt_a)`=0, `sched_on_a`=거짓, `car_b`=Request, `cable_b_da`=320, `stop_btn_b`=거짓, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `pre(user_b)`=6, `pre(session_b)`=Charging, `pre(lock_b)`=참, `pre(over_cnt_b)`=0, `sched_on_b`=거짓, `start_btn_b`=거짓, `pre(solar_cap_da)`=60, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=거짓, `lamp_a`=LampWaiting, `relay_b`=참, `lamp_b`=LampCharging, `offer_b_da`=61 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S955 | 직전에 시험 중도 아니었음. 우선 충전을 누르지 않음. 집 한도 40A, 집에서 다른 전기는 안 씀, 케이블 32A, 고장 없음. 낮 13시. B는 예약 시간(12시~15시)이라 충전 중이고 A는 태양광 모드. 둘 다 10A로 충전 중, 태양광에서 10A 남음 → B도 A에 맞춰 10A (`home_limit_da`=400, `home_load_da`=0, `cable_a_da`=320, `card_id`=0, `leak_a`=거짓, `temp_a_dc`=250, `start_btn_a`=거짓, `stop_btn_a`=거짓, `car_a`=Request, `solar_on_a`=참, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `pre(user_a)`=5, `solar_on_b`=거짓, `solar_spare_da`=100, `meas_a_da`=100, `meas_b_da`=100, `pre(offer_a_da)`=100, `pre(offer_b_da)`=100, `pre(home_share_da)`=200, `pre(solar_low_cnt_a)`=0, `pre(solar_low_cnt_b)`=0, `pre(session_a)`=Charging, `pre(lock_a)`=참, `pre(over_cnt_a)`=0, `sched_on_a`=거짓, `car_b`=Request, `cable_b_da`=320, `stop_btn_b`=거짓, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `pre(user_b)`=6, `pre(session_b)`=Charging, `pre(lock_b)`=참, `pre(over_cnt_b)`=0, `sched_on_b`=참, `start_btn_b`=거짓, `pre(solar_cap_da)`=100, `clock_min`=780, `sched_start_b_min`=720, `sched_end_b_min`=900, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=참, `offer_a_da`=100, `relay_b`=참, `offer_b_da`=100 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S113 | 두 커넥터 모두 누설이 없고 뜨겁지 않음. 카드가 인증된 차. 예약 꺼짐. 둘 다 4A로 충전하던 중 A의 차가 전류가 낮아 스스로 멈춤(준비 안 됨으로 바뀜) → A의 충전은 끝나고 잠겨 있으므로 기다리는 중 표시. 차가 다시 요구해도 시작을 다시 눌러야 함 (`car_a`=NotReady, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `pre(session_a)`=Charging, `pre(offer_a_da)`=40, `sched_on_a`=거짓, `sched_on_b`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S114 | 두 커넥터 모두 누설이 없고 뜨겁지 않음. 카드가 인증된 차. 예약 꺼짐. 집 한도 40A, 집에서 32A 사용. 둘 다 4A를 알렸는데 두 차가 6A를 계속 쓴 지 5초를 넘김 → 둘 다 충전이 끝나고 잠겨 있으므로 기다리는 중 표시. 시작을 다시 눌러야 함 (`car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `meas_a_da`=60, `meas_b_da`=60, `pre(session_a)`=Charging, `pre(session_b)`=Charging, `pre(offer_a_da)`=40, `pre(offer_b_da)`=40, `pre(over_cnt_a)`=50, `pre(over_cnt_b)`=50, `sched_on_a`=거짓, `sched_on_b`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=참, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320) | `relay_a`=거짓, `lamp_a`=LampWaiting, `relay_b`=거짓, `lamp_b`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S202 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 정전으로 끊긴 충전이 아님. 두 커넥터 모두 누설이 없고 뜨겁지 않고 리셋을 기다린 적 없음. 카드가 인증된 차. A와 B 모두 예약 23시~7시. 집 한도 40A, 집에서 다른 전기는 안 씀, 두 케이블 32A. 23시가 됨 → A가 바로 32A로 충전하고 B는 30초 뒤에 붙을 때까지 기다리는 중 표시 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `sched_on_b`=참, `sched_start_b_min`=1380, `sched_end_b_min`=420, `start_btn_a`=거짓, `stop_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_b`=거짓, `clock_min`=1380, `car_a`=Request, `car_b`=Request, `cable_a_da`=320, `cable_b_da`=320, `home_limit_da`=400, `home_load_da`=0, `pre(session_a)`=Idle, `pre(session_b)`=Idle, `pre(sched_spent_a)`=거짓, `pre(sched_spent_b)`=거짓, `pre(hold_cnt_a)`=0, `pre(hold_cnt_b)`=0, `pre(over_cnt_a)`=0, `pre(over_cnt_b)`=0, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(booked_a)`=참, `pre(user_b)`=6, `pre(lock_b)`=거짓, `pre(booked_b)`=참, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `pre(sched_miss_a)`=거짓, `pre(need_reset_a)`=거짓, `pre(sched_miss_b)`=거짓, `pre(need_reset_b)`=거짓, `pre(cut_rest_a)`=거짓, `pre(cut_rest_b)`=거짓, `service_key`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓, `pre(cut_wait_a)`=거짓, `pre(cut_wait_b)`=거짓) | `relay_a`=참, `offer_a_da`=320, `lamp_a`=LampCharging, `relay_b`=거짓, `offer_b_da`=0, `lamp_b`=LampWaiting, `hold_cnt_b`=300 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S301 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 정전으로 끊긴 충전이 아님. 두 커넥터 모두 누설이 없고 뜨겁지 않고 리셋을 기다린 적 없음. 두 차 모두 카드를 기다림. A의 예약 23시~7시, B는 예약 꺼짐, 30A 남음. 밤 10시 55분에 5번 카드를 댔고 시작을 아무도 안 누른 채 23시가 됨 → 5번 카드는 A 것이 되어 A만 충전하고 잠금 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `clock_min`=1380, `pre(sched_prev_a)`=거짓, `pre(sched_spent_a)`=거짓, `sched_on_b`=거짓, `car_a`=Request, `car_b`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_b`=거짓, `card_id`=0, `pre(user_a)`=0, `pre(user_b)`=0, `pre(pend_card)`=5, `pre(pend_cnt)`=2999, `pre(session_a)`=Idle, `pre(session_b)`=Idle, `pre(over_cnt_a)`=0, `home_limit_da`=400, `home_load_da`=100, `leak_a`=거짓, `temp_a_dc`=250, `pre(fault_a)`=NoFault, `pre(hot_a)`=거짓, `pre(heat_lim_a_da)`=320, `leak_b`=거짓, `temp_b_dc`=250, `pre(fault_b)`=NoFault, `pre(hot_b)`=거짓, `pre(heat_lim_b_da)`=320, `pre(sched_miss_a)`=거짓, `pre(need_reset_a)`=거짓, `pre(sched_miss_b)`=거짓, `pre(need_reset_b)`=거짓, `pre(cut_rest_a)`=거짓, `pre(cut_rest_b)`=거짓, `service_key`=거짓, `pre(test_on_a)`=거짓, `pre(cut_wait_a)`=거짓) | `user_a`=5, `relay_a`=참, `lock_a`=참, `user_b`=0, `relay_b`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S1001 | 직전에 시험 중도 아니었음. 집 한도 40A, 다른 전기는 안 씀, 두 케이블 32A. 두 대가 20A씩 충전 중 A의 우선 버튼을 누름 → 그 순간 A 20.1A, B 10A. 그 뒤 7초쯤에 걸쳐 A 26.7A, B 13.3A까지 오름 (`home_limit_da`=400, `home_load_da`=0, `card_id`=0, `car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `meas_a_da`=200, `car_b`=Request, `stop_btn_b`=거짓, `cable_b_da`=320, `meas_b_da`=200, `sched_on_b`=거짓, `leak_a`=거짓, `temp_a_dc`=250, `leak_b`=거짓, `temp_b_dc`=250, `solar_on_b`=거짓, `prio_btn_a`=참, `prio_btn_b`=거짓, `pre(offer_a_da)`=200, `pre(session_a)`=Charging, `pre(offer_b_da)`=200, `pre(session_b)`=Charging, `pre(need_reset_a)`=거짓, `pre(safe_cnt_a)`=601, `pre(heat_lim_a_da)`=320, `pre(fault_b)`=NoFault, `pre(prio_a)`=거짓, `pre(prio_seen_a)`=거짓, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `prio_a`=참, `prio_b`=거짓, `relay_a`=참, `offer_a_da`=201, `relay_b`=참, `offer_b_da`=100 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S1002 | 직전에 시험 중도 아니었음. 집 한도 40A, 다른 전기는 안 씀. A 케이블 16A, B 케이블 32A. A에 우선이 걸려 둘 다 충전 중이고 전류가 다 오른 뒤 → A 16A, B 24A (`home_limit_da`=400, `home_load_da`=0, `card_id`=0, `car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=160, `meas_a_da`=160, `car_b`=Request, `stop_btn_b`=거짓, `cable_b_da`=320, `meas_b_da`=240, `sched_on_b`=거짓, `leak_a`=거짓, `temp_a_dc`=250, `leak_b`=거짓, `temp_b_dc`=250, `solar_on_b`=거짓, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(offer_a_da)`=160, `pre(session_a)`=Charging, `pre(offer_b_da)`=240, `pre(session_b)`=Charging, `pre(need_reset_a)`=거짓, `pre(safe_cnt_a)`=601, `pre(fault_b)`=NoFault, `pre(prio_a)`=참, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `prio_a`=참, `prio_b`=거짓, `relay_a`=참, `offer_a_da`=160, `relay_b`=참, `offer_b_da`=240 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S1003 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 집 한도 40A, 집에서 34A를 써서 6A 남음. A에 우선이 걸려 있음 → A가 6A를 다 받고 B는 끊고 기다리는 중 (`home_limit_da`=400, `home_load_da`=340, `card_id`=0, `car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `meas_a_da`=60, `car_b`=Request, `start_btn_b`=거짓, `stop_btn_b`=거짓, `cable_b_da`=320, `sched_on_b`=거짓, `leak_a`=거짓, `temp_a_dc`=250, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(offer_a_da)`=60, `pre(session_a)`=Charging, `pre(offer_b_da)`=0, `pre(session_b)`=Paused, `pre(safe_cnt_a)`=601, `pre(day_cnt_b)`=0, `pre(prio_a)`=참, `pre(prio_b)`=거짓, `service_key`=거짓, `pre(test_on_a)`=거짓) | `prio_a`=참, `prio_b`=거짓, `relay_a`=참, `offer_a_da`=60, `relay_b`=거짓, `offer_b_da`=0, `lamp_b`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S1004 | 직전에 시험 중도 아니었음. 집 한도 40A, 다른 전기는 안 씀, 두 케이블 32A. A 26.7A, B 13.3A이던 중 B의 우선 버튼을 눌러 우선이 B로 옮겨 가고 전류가 다 바뀐 뒤 → B 26.7A, A 13.3A. A의 우선은 풀림 (`home_limit_da`=400, `home_load_da`=0, `card_id`=0, `car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `meas_a_da`=133, `sched_on_a`=거짓, `car_b`=Request, `stop_btn_b`=거짓, `cable_b_da`=320, `meas_b_da`=267, `leak_a`=거짓, `temp_a_dc`=250, `leak_b`=거짓, `temp_b_dc`=250, `solar_on_a`=거짓, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(offer_a_da)`=133, `pre(session_a)`=Charging, `pre(offer_b_da)`=267, `pre(session_b)`=Charging, `pre(need_reset_a)`=거짓, `pre(safe_cnt_a)`=601, `pre(safe_cnt_b)`=601, `pre(prio_a)`=거짓, `pre(prio_b)`=참, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `prio_a`=거짓, `prio_b`=참, `relay_a`=참, `offer_a_da`=133, `relay_b`=참, `offer_b_da`=267 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S1006 | 직전에 시험 중도 아니었음. 집 한도 40A, 다른 전기는 안 씀, 두 케이블 32A. A에 우선이 걸려 A 26.7A, B 13.3A로 충전 중 B의 우선 버튼을 누름 → A의 우선은 풀리고, 그 순간 B 13.4A, A 6.7A. 그 뒤 13초쯤에 걸쳐 B 26.7A, A 13.3A까지 오름 (`home_limit_da`=400, `home_load_da`=0, `card_id`=0, `car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `meas_a_da`=267, `sched_on_a`=거짓, `car_b`=Request, `stop_btn_b`=거짓, `cable_b_da`=320, `meas_b_da`=133, `leak_a`=거짓, `temp_a_dc`=250, `leak_b`=거짓, `temp_b_dc`=250, `solar_on_a`=거짓, `prio_btn_a`=거짓, `prio_btn_b`=참, `pre(offer_a_da)`=267, `pre(session_a)`=Charging, `pre(offer_b_da)`=133, `pre(session_b)`=Charging, `pre(safe_cnt_a)`=601, `pre(fault_b)`=NoFault, `pre(heat_lim_b_da)`=320, `pre(prio_a)`=참, `pre(prio_b)`=거짓, `pre(prio_seen_b)`=거짓, `pre(low_share_da)`=133, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `prio_a`=거짓, `prio_b`=참, `relay_a`=참, `offer_a_da`=67, `relay_b`=참, `offer_b_da`=134 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S1008 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 집 한도 40A, 집에서 30A를 써서 10A 남음. 태양광 모드인 B가 10A를 다 받고 보통 차 A는 쉬는 중 B의 우선 버튼을 누름 → B는 10A 그대로, A는 계속 기다리는 중 (`home_limit_da`=400, `home_load_da`=300, `card_id`=0, `car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `cable_a_da`=320, `sched_on_a`=거짓, `car_b`=Request, `cable_b_da`=320, `leak_b`=거짓, `temp_b_dc`=250, `solar_on_a`=거짓, `solar_on_b`=참, `solar_spare_da`=200, `prio_btn_a`=거짓, `prio_btn_b`=참, `pre(offer_a_da)`=0, `pre(session_a)`=Paused, `pre(offer_b_da)`=100, `pre(session_b)`=Charging, `pre(over_cnt_b)`=0, `pre(user_b)`=6, `pre(lock_b)`=참, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(prio_seen_b)`=거짓, `service_key`=거짓, `pre(test_on_b)`=거짓) | `prio_a`=거짓, `prio_b`=참, `relay_a`=거짓, `offer_a_da`=0, `relay_b`=참, `offer_b_da`=100, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S1009 | 직전에 시험 중도 아니었음. 집 한도 40A, 집에서 25A를 써서 15A 남음. 밤 11시, A는 예약 시간이라 B와 7.5A씩 충전 중. B의 우선 버튼을 누름 → B는 7.6A부터 15A까지 오르고, A는 예약 시간이어도 끊고 기다리는 중 (`home_limit_da`=400, `home_load_da`=250, `card_id`=0, `car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `meas_a_da`=75, `clock_min`=1380, `sched_on_a`=참, `sched_start_a_min`=1370, `sched_end_a_min`=420, `car_b`=Request, `stop_btn_b`=거짓, `cable_b_da`=320, `meas_b_da`=75, `leak_b`=거짓, `temp_b_dc`=250, `prio_btn_a`=거짓, `prio_btn_b`=참, `pre(offer_a_da)`=75, `pre(session_a)`=Charging, `pre(offer_b_da)`=75, `pre(session_b)`=Charging, `pre(fault_cnt_a)`=0, `pre(fault_b)`=NoFault, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `pre(prio_seen_b)`=거짓, `pre(heat_lim_b_da)`=320, `pre(hot_b)`=거짓, `pre(test_on_b)`=거짓) | `prio_a`=거짓, `prio_b`=참, `relay_a`=거짓, `offer_a_da`=0, `relay_b`=참, `offer_b_da`=76, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S1010 | 직전에 시험 중도 아니었음. 집 한도 40A, 집에서 24A를 써서 16A 남음. A 케이블 6A, B 케이블 32A. A에 우선이 걸려 둘 다 충전 중이고 전류가 다 오른 뒤 → A 6A, B 10A (`home_limit_da`=400, `home_load_da`=240, `card_id`=0, `car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=60, `meas_a_da`=60, `car_b`=Request, `stop_btn_b`=거짓, `cable_b_da`=320, `meas_b_da`=100, `sched_on_b`=거짓, `leak_a`=거짓, `temp_a_dc`=250, `leak_b`=거짓, `temp_b_dc`=250, `solar_on_b`=거짓, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(offer_a_da)`=60, `pre(session_a)`=Charging, `pre(offer_b_da)`=100, `pre(session_b)`=Charging, `pre(safe_cnt_a)`=601, `pre(fault_b)`=NoFault, `pre(prio_a)`=참, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `prio_a`=참, `prio_b`=거짓, `relay_a`=참, `offer_a_da`=60, `relay_b`=참, `offer_b_da`=100 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S1011 | 직전에 시험 중도 아니었음. 집 한도 40A, 집에서 24A를 써서 16A 남음. 두 케이블 32A. 우선이 걸린 A가 16A를 받다가 80.1도가 되어 8A로 낮아진 지 20초 → A 8A, 쉬던 B도 다시 붙어 8A (`home_limit_da`=400, `home_load_da`=240, `card_id`=0, `car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `meas_a_da`=80, `car_b`=Request, `stop_btn_b`=거짓, `cable_b_da`=320, `meas_b_da`=80, `sched_on_b`=거짓, `leak_a`=거짓, `temp_a_dc`=801, `leak_b`=거짓, `temp_b_dc`=250, `solar_on_b`=거짓, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `pre(offer_a_da)`=80, `pre(session_a)`=Charging, `pre(offer_b_da)`=80, `pre(session_b)`=Charging, `pre(safe_cnt_a)`=601, `pre(hot_a)`=참, `pre(heat_lim_a_da)`=80, `pre(fault_b)`=NoFault, `pre(prio_a)`=참, `pre(prio_b)`=거짓, `pre(test_on_a)`=거짓, `pre(test_on_b)`=거짓) | `prio_a`=참, `prio_b`=거짓, `relay_a`=참, `offer_a_da`=80, `relay_b`=참, `offer_b_da`=80 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S2001 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 우선도 예약도 둘 다 없음. 두 대 모두 충전하던 중 정전. 전기가 들어온 지 정확히 5분, 집에 40A 남음 → A만 충전을 시작하고 B는 1분을 더 기다림 (`pre(on_cnt)`=3000, `pre(cut_rest_a)`=참, `pre(cut_rest_b)`=참, `pre(session_a)`=Paused, `pre(session_b)`=Paused, `pre(resume_cnt_a)`=100, `pre(resume_cnt_b)`=100, `pre(long_rest_a)`=거짓, `pre(long_rest_b)`=거짓, `pre(hold_cnt_a)`=0, `pre(hold_cnt_b)`=0, `pre(was_full_a)`=거짓, `pre(was_full_b)`=거짓, `pre(user_a)`=5, `pre(user_b)`=6, `pre(fault_a)`=NoFault, `pre(fault_b)`=NoFault, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `home_limit_da`=400, `home_load_da`=0, `car_a`=Request, `car_b`=Request, `sched_on_a`=거짓, `sched_on_b`=거짓, `solar_on_a`=거짓, `solar_on_b`=거짓, `card_id`=0, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `leak_a`=거짓, `leak_b`=거짓, `temp_a_dc`=250, `temp_b_dc`=250, `service_key`=거짓, `pre(test_on_a)`=거짓) | `relay_a`=참, `relay_b`=거짓, `lamp_b`=LampWaiting, `hold_cnt_b`=600 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S2002 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 우선은 없음. A의 예약은 7시, B의 예약은 6시에 끝남. 두 대 모두 이어서 충전할 차례(새벽 2시 5분, 전기가 들어온 지 5분, 40A 남음) → 예약이 먼저 끝나는 B가 먼저 충전하고 A는 1분 더 기다림 (`pre(on_cnt)`=3000, `pre(cut_rest_a)`=참, `pre(cut_rest_b)`=참, `pre(session_a)`=Paused, `pre(session_b)`=Paused, `pre(resume_cnt_a)`=100, `pre(resume_cnt_b)`=100, `pre(long_rest_a)`=거짓, `pre(long_rest_b)`=거짓, `pre(hold_cnt_a)`=0, `pre(hold_cnt_b)`=0, `pre(was_full_a)`=거짓, `pre(was_full_b)`=거짓, `pre(user_a)`=5, `pre(user_b)`=6, `pre(fault_a)`=NoFault, `pre(fault_b)`=NoFault, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `home_limit_da`=400, `home_load_da`=0, `car_a`=Request, `car_b`=Request, `sched_on_a`=참, `sched_on_b`=참, `solar_on_a`=거짓, `solar_on_b`=거짓, `card_id`=0, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `leak_a`=거짓, `leak_b`=거짓, `temp_a_dc`=250, `temp_b_dc`=250, `sched_start_a_min`=1380, `sched_start_b_min`=1380, `sched_end_a_min`=420, `sched_end_b_min`=360, `clock_min`=125, `pre(clock_seen)`=125, `pre(ext_left_a)`=0, `pre(ext_left_b)`=0, `pre(sched_miss_a)`=거짓, `pre(sched_miss_b)`=거짓, `service_key`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=거짓, `relay_b`=참, `lamp_a`=LampWaiting, `hold_cnt_a`=600 | 승인 · 담당자 · 2026-12-26 |
| CHG-AB-S2003 | 정비 모드가 아님. 직전에 시험 중도 아니었음. 우선은 없음. B에만 예약이 있고 예약 시간 안. 두 대 모두 이어서 충전할 차례 → B가 먼저 충전하고 A는 1분 더 기다림 (`pre(on_cnt)`=3000, `pre(cut_rest_a)`=참, `pre(cut_rest_b)`=참, `pre(session_a)`=Paused, `pre(session_b)`=Paused, `pre(resume_cnt_a)`=100, `pre(resume_cnt_b)`=100, `pre(long_rest_a)`=거짓, `pre(long_rest_b)`=거짓, `pre(hold_cnt_a)`=0, `pre(hold_cnt_b)`=0, `pre(was_full_a)`=거짓, `pre(was_full_b)`=거짓, `pre(user_a)`=5, `pre(user_b)`=6, `pre(fault_a)`=NoFault, `pre(fault_b)`=NoFault, `pre(prio_a)`=거짓, `pre(prio_b)`=거짓, `home_limit_da`=400, `home_load_da`=0, `car_a`=Request, `car_b`=Request, `sched_on_a`=거짓, `sched_on_b`=참, `solar_on_a`=거짓, `solar_on_b`=거짓, `card_id`=0, `start_btn_a`=거짓, `start_btn_b`=거짓, `stop_btn_a`=거짓, `stop_btn_b`=거짓, `prio_btn_a`=거짓, `prio_btn_b`=거짓, `leak_a`=거짓, `leak_b`=거짓, `temp_a_dc`=250, `temp_b_dc`=250, `sched_start_b_min`=1380, `sched_end_b_min`=360, `clock_min`=125, `pre(clock_seen)`=125, `pre(ext_left_a)`=0, `pre(ext_left_b)`=0, `pre(sched_miss_a)`=거짓, `pre(sched_miss_b)`=거짓, `service_key`=거짓, `pre(test_on_b)`=거짓) | `relay_a`=거짓, `relay_b`=참, `lamp_a`=LampWaiting, `hold_cnt_a`=600 | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 220개는 `situations/CHG-AB.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.
