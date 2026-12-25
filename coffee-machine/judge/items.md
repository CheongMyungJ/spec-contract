## 항목 1 (대화 P, 요청 1)
- 의도: 전원을 켰을 때 추출 유닛이 원위치에 있지 않으면, 예열이 끝나기를 기다리지 않고 켜자마자 원위치로 돌리기 시작한다. 원위치에 오기 전에 커피를 시작하면 원위치에 온 다음에 분쇄한다.
- 실패한 시험: 유닛 복귀 전에 누른 커피 / 신고: 보일러는 이미 뜨거운데 추출 유닛이 아직 원위치로 돌아가는 중일 때 에스프레소를 누르면, 유닛이 원위치에 온 다음에 분쇄가 시작되어야 합니다.
  - 관찰: 2초를 기다려도 machine_state=2가 되지 않고 machine_state=1
  - 절차: `[{"run": 5}, {"hold": {"unit_at_home": 0}, "set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 20}, {"set": {"btn_espresso": 1}, "run": 3}, {"set": {"btn_espresso": 0}, "run": 3}, {"run": 20, "always": {"grinder_on": 0, "unit_motor": 2}}, {"release": ["unit_at_home"], "until": {"grinder_on": 1}, "max": 40}]`

## 항목 2 (대화 P, 요청 6)
- 의도: 과열은 보일러가 130.0도(1300) 이하로 내려가야 원인이 없어진 것으로 보고 확인 버튼을 받는다. 130.0도를 넘으면 확인 버튼을 무시한다.
- 실패한 시험: 과열 해제 온도 / 신고: 과열이 난 뒤 보일러가 130.1도일 때는 확인 버튼을 눌러도 풀리면 안 되고, 130.0도까지 식으면 확인 버튼으로 풀려야 합니다.
  - 관찰: 전원이 들어온 지 2.7초에 fault_code=0 (기대: fault_code=2)
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"hold": {"boiler_temp_dc": 1451}, "run": 1}, {"until": {"fault_code": 2}, "max": 10}, {"hold": {"boiler_temp_dc": 1301}, "run": 1}, {"set": {"btn_ack": 1}, "run": 3}, {"set": {"btn_ack": 0}, "run": 3}, {"run": 5, "expect": {"fault_code": 2}}, {"hold": {"boiler_temp_dc": 1300}, "run": 1}, {"set": {"btn_ack": 1}, "run": 3}, {"set": {"btn_ack": 0}, "run": 3}, {"run": 3, "expect": {"fault_code": 0}}]`

## 항목 3 (대화 P, 요청 6)
- 의도: 유닛 걸림을 확인 버튼으로 해제하면 추출 유닛을 원위치로 돌리고, 그 뒤에는 커피를 다시 만들 수 있다.
- 실패한 시험: 유닛 걸림을 해제한 뒤 / 신고: 유닛 걸림이 난 뒤 걸린 것을 치우고 확인 버튼을 누르면, 유닛이 원위치로 돌아가고 에스프레소를 다시 만들 수 있어야 합니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"hold": {"unit_at_press": 0}, "run": 1}, {"set": {"btn_espresso": 1}, "run": 3}, {"set": {"btn_espresso": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"fault_code": 4}, "max": 500}, {"release": ["unit_at_press"], "run": 1}, {"set": {"btn_ack": 1}, "run": 3}, {"set": {"btn_ack": 0}, "run": 3}, {"until": {"machine_state": 2, "unit_motor": 0, "fault_code": 0}, "max": 100}, {"run": 60}, {"set": {"btn_espresso": 1}, "run": 3}, {"set": {"btn_espresso": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"machine_state": 2}, "max": 1500}]`

## 항목 4 (대화 P, 요청 9)
- 의도: 세정액을 내보내는 중(1)에 물통이 빠지거나, 물통 액이 100mL 미만이 되거나, 물받이가 가득 차거나 빠지면 펌프를 멈추고 기다렸다가, 문제가 풀리면 남은 양부터 이어서 내보낸다.
- 실패한 시험: 세정액을 내보내다 물받이가 찰 때 / 신고: 세정액을 내보내는 중에 물받이가 가득 차거나 물통 액이 100mL 밑으로 내려가면 펌프를 멈추고 기다려야 하고, 풀리면 같은 단계에서 이어서 내보내야 합니다.
  - 관찰: 전원이 들어온 지 10.2초에 descale_state=1, pump_on=1 (이 구간 내내 descale_state=1, pump_on=0이어야 함)
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_descale": 1}, "run": 33}, {"set": {"btn_descale": 0}, "run": 3, "expect": {"descale_state": 1}}, {"run": 50, "expect": {"pump_on": 1}}, {"set": {"tray_full": 1}, "run": 2}, {"run": 50, "always": {"descale_state": 1, "pump_on": 0}}, {"set": {"tray_full": 0}, "run": 3, "expect": {"descale_state": 1, "pump_on": 1}}, {"set": {"tank_level_ml": 99}, "run": 2}, {"run": 50, "always": {"descale_state": 1, "pump_on": 0}}, {"set": {"tank_level_ml": 1000}, "run": 3, "expect": {"descale_state": 1, "pump_on": 1}}]`

## 항목 5 (대화 Q, 요청 1)
- 의도: 준비 상태로 쉬는 동안과 커피를 만드는 동안 모두, 보일러가 93.0도 이상이면 히터를 끄고, 92.0도 밑(920 미만)으로 내려가면 다시 켠다. 그 사이(92.0도 이상 93.0도 미만)에서는 직전 상태를 유지한다. 보일러를 다른 온도로 쓰거나 히터를 끄도록 따로 정한 때는 그 규칙을 따른다.
- 실패한 시험: 쉬는 동안 히터를 켜고 끄는 온도 / 신고: 준비 상태로 쉬고 있을 때 보일러가 93.0도에서 식어 92.0도가 될 때까지는 히터가 꺼져 있어야 하고, 92.0도 밑으로 내려가면 켜져야 합니다. 한 번 켜지면 93.0도가 될 때까지 계속 켜져 있어야 합니다.
  - 관찰: 전원이 들어온 지 2.1초에 heater_on=1 (이 구간 내내 heater_on=0이어야 함)
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"hold": {"boiler_temp_dc": 930}, "run": 1}, {"run": 5}, {"hold": {"boiler_temp_dc": 920}, "run": 1}, {"run": 30, "always": {"heater_on": 0}}, {"hold": {"boiler_temp_dc": 919}, "run": 1}, {"run": 5, "expect": {"heater_on": 1}}, {"hold": {"boiler_temp_dc": 929}, "run": 1}, {"run": 30, "always": {"heater_on": 1}}, {"hold": {"boiler_temp_dc": 930}, "run": 1}, {"run": 5, "expect": {"heater_on": 0}}]`
- 실패한 시험: 만드는 동안의 히터 / 신고: 에스프레소를 만드는 동안에도 보일러가 92.0도 밑으로 식으면 히터가 켜지고, 93.0도가 되면 꺼져야 합니다. 92.0도까지는 꺼진 채로 있어야 합니다.
  - 관찰: 전원이 들어온 지 2.6초에 heater_on=1, machine_state=3 (이 구간 내내 heater_on=0, machine_state=3이어야 함)
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_espresso": 1}, "run": 3}, {"set": {"btn_espresso": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"hold": {"boiler_temp_dc": 930}, "run": 1}, {"run": 3}, {"hold": {"boiler_temp_dc": 920}, "run": 1}, {"run": 10, "always": {"heater_on": 0, "machine_state": 3}}, {"hold": {"boiler_temp_dc": 919}, "run": 1}, {"run": 3}, {"run": 10, "always": {"heater_on": 1, "machine_state": 3}}, {"hold": {"boiler_temp_dc": 930}, "run": 1}, {"run": 3}, {"run": 10, "always": {"heater_on": 0, "machine_state": 3}}]`

## 항목 6 (대화 Q, 요청 1)
- 의도: 전원을 켰을 때 추출 유닛이 원위치에 있지 않으면, 예열이 끝나기를 기다리지 않고 켜자마자 원위치로 돌리기 시작한다. 원위치에 오기 전에 커피를 시작하면 원위치에 온 다음에 분쇄한다.
- 실패한 시험: 유닛 복귀 전에 누른 커피 / 신고: 보일러는 이미 뜨거운데 추출 유닛이 아직 원위치로 돌아가는 중일 때 에스프레소를 누르면, 유닛이 원위치에 온 다음에 분쇄가 시작되어야 합니다.
  - 관찰: 2초를 기다려도 machine_state=2가 되지 않고 machine_state=1
  - 절차: `[{"run": 5}, {"hold": {"unit_at_home": 0}, "set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 20}, {"set": {"btn_espresso": 1}, "run": 3}, {"set": {"btn_espresso": 0}, "run": 3}, {"run": 20, "always": {"grinder_on": 0, "unit_motor": 2}}, {"release": ["unit_at_home"], "until": {"grinder_on": 1}, "max": 40}]`

## 항목 7 (대화 Q, 요청 2)
- 의도: 스팀을 데우거나 쓰는 중, 그리고 식히는 중에는 에스프레소를 시작하지 않는다. 그때 누른 버튼은 무시하고, 다 식어 준비가 된 뒤 새로 누르면 만든다. 껐다 켠 경우에도 보일러가 95.0도를 넘으면 식힌 다음에 준비가 된다.
- 실패한 시험: 뜨거운 채로 켰을 때 / 신고: 스팀을 쓰고 바로 껐다 켜서 보일러가 95도를 넘으면 준비로 바뀌면 안 되고, 95.0도까지 식은 다음에 준비가 되어야 합니다.
  - 관찰: 3초를 기다려도 machine_state=2가 되지 않고 machine_state=0
  - 절차: `[{"run": 5}, {"hold": {"boiler_temp_dc": 1200}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"run": 60, "never": [{"machine_state": 2}]}, {"hold": {"boiler_temp_dc": 950}, "until": {"machine_state": 2}, "max": 30}]`

## 항목 8 (대화 Q, 요청 6)
- 의도: 과열은 보일러가 130.0도(1300) 이하로 내려가야 원인이 없어진 것으로 보고 확인 버튼을 받는다. 130.0도를 넘으면 확인 버튼을 무시한다.
- 실패한 시험: 과열 해제 온도 / 신고: 과열이 난 뒤 보일러가 130.1도일 때는 확인 버튼을 눌러도 풀리면 안 되고, 130.0도까지 식으면 확인 버튼으로 풀려야 합니다.
  - 관찰: 전원이 들어온 지 2.7초에 fault_code=0 (기대: fault_code=2)
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"hold": {"boiler_temp_dc": 1451}, "run": 1}, {"until": {"fault_code": 2}, "max": 10}, {"hold": {"boiler_temp_dc": 1301}, "run": 1}, {"set": {"btn_ack": 1}, "run": 3}, {"set": {"btn_ack": 0}, "run": 3}, {"run": 5, "expect": {"fault_code": 2}}, {"hold": {"boiler_temp_dc": 1300}, "run": 1}, {"set": {"btn_ack": 1}, "run": 3}, {"set": {"btn_ack": 0}, "run": 3}, {"run": 3, "expect": {"fault_code": 0}}]`

## 항목 9 (대화 Q, 요청 8)
- 의도: 절전일 때 라떼는 에스프레소 추출이 끝나면 유닛을 압착 위치에 둔 채 먼저 스팀 온도로 데워 우유 거품까지 다 내고, 그다음 유닛을 원위치로 돌린다.
- 실패한 시험: 절전일 때 라떼 순서 / 신고: 절전 스위치를 켜고 라떼를 만들면, 추출이 끝난 뒤 유닛을 돌리지 말고 먼저 데워서 우유 거품까지 낸 다음에 유닛을 원위치로 돌려야 합니다.
  - 관찰: 전원이 들어온 지 20.5초에 unit_motor=2 (이 구간 내내 unit_motor=0이어야 함)
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"power_save_sw": 1}, "run": 1}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_brew": 1}, "max": 300}, {"until": {"valve_brew": 0}, "max": 200}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 400, "always": {"unit_motor": 0}}, {"until": {"valve_milk": 0}, "max": 300, "never": [{"valve_milk": 1, "unit_motor": 2}]}, {"until": {"unit_motor": 2}, "max": 60}, {"until": {"machine_state": 2}, "max": 600}]`

## 항목 10 (대화 R, 요청 7)
- 의도: 준비 상태에서 라떼 버튼을 누르면 에스프레소를 내린 뒤 보일러를 스팀 온도 130.0도(1300) 이상으로 올리고, 우유 밸브와 스팀 밸브를 같이 20초 열어 거품을 낸다. 130.0도가 되기 전에는 열지 않는다. 만드는 동안 latte_active는 1, drink_type은 0이다.
- 실패한 시험: 라떼 순서 / 신고: 라떼를 누르면 에스프레소가 나온 뒤 보일러가 130.0도까지 올라가고, 그다음 우유 밸브와 스팀 밸브가 같이 20초 열려야 합니다. 129.9도에서는 아직 열리면 안 됩니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"run": 1, "expect": {"latte_active": 1, "drink_type": 0}}, {"until": {"valve_brew": 1}, "max": 300, "never": [{"valve_milk": 1}]}, {"until": {"valve_brew": 0}, "max": 200}, {"hold": {"boiler_temp_dc": 1299}, "run": 1}, {"run": 100, "always": {"valve_milk": 0, "valve_steam": 0, "latte_active": 1}}, {"hold": {"boiler_temp_dc": 1300}, "run": 1}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 20}, {"until": {"valve_milk": 0}, "max": 300, "ticks": [{"when": {"valve_milk": 1, "valve_steam": 1}, "min": 190, "max": 206}]}]`

## 항목 11 (대화 R, 요청 7)
- 의도: 우유통이 없으면 라떼를 시작하지 않는다.
- 실패한 시험: 우유통이 없을 때 / 신고: 우유통이 없으면 라떼 버튼을 눌러도 분쇄가 시작되면 안 됩니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"milk_present": 0}, "run": 1}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"run": 30, "always": {"grinder_on": 0, "latte_active": 0}}, {"set": {"milk_present": 1}, "run": 1}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}]`

## 항목 12 (대화 R, 요청 7)
- 의도: 2잔 스위치가 켜져 있으면 라떼의 에스프레소도 두 잔 분량(10초 분쇄, 80mL 한 번 추출)으로 내린다.
- 실패한 시험: 2잔 라떼의 에스프레소 / 신고: 2잔 스위치를 켜고 라떼를 누르면 10초 갈고 80mL를 추출해야 합니다. 유량이 초당 5mL면 추출은 16초쯤입니다.
  - 관찰: 30초를 기다려도 unit_motor=1가 되지 않고 unit_motor=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"two_cup_sw": 1}, "run": 1}, {"set": {"btn_latte": 1}, "run": 3}, {"until": {"unit_motor": 1}, "max": 300, "ticks": [{"when": {"grinder_on": 1}, "min": 92, "max": 105}], "set": {"btn_latte": 0}}, {"until": {"valve_milk": 1}, "max": 1000, "ticks": [{"when": {"pump_on": 1, "valve_brew": 1}, "min": 152, "max": 168}]}]`

## 항목 13 (대화 R, 요청 7)
- 의도: 2잔 라떼는 에스프레소를 두 잔 분량 내린 뒤, 우유 거품을 20초씩 두 번 내고 그 사이 3초 동안 우유 밸브와 스팀 밸브를 닫고 쉰다.
- 실패한 시험: 2잔 라떼의 우유 거품 / 신고: 2잔 라떼는 우유 거품을 20초 내고 3초 쉰 다음 다시 20초 내야 합니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"two_cup_sw": 1}, "run": 1}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 800}, {"until": {"valve_milk": 0}, "max": 420, "ticks": [{"when": {"valve_milk": 1, "valve_steam": 1}, "min": 190, "max": 206}]}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 50, "ticks": [{"when": {"valve_milk": 0, "valve_steam": 0}, "min": 24, "max": 35}]}, {"until": {"valve_milk": 0}, "max": 420, "ticks": [{"when": {"valve_milk": 1, "valve_steam": 1}, "min": 190, "max": 206}]}, {"until": {"machine_state": 2}, "max": 300, "never": [{"valve_milk": 1}]}]`

## 항목 14 (대화 R, 요청 7)
- 의도: 우유 거품이 나오는 중에 우유통이 빠지면 바로 두 밸브를 닫고 라떼를 끝낸 뒤 보일러를 식힌다. 우유통을 다시 끼워도 이어서 내지 않는다.
- 실패한 시험: 거품 중에 우유통을 뺄 때 / 신고: 우유 거품이 나오는 중에 우유통을 빼면 바로 멈추고 라떼가 끝나 식히기로 넘어가야 합니다. 우유통을 다시 끼워도 거품이 이어서 나오면 안 됩니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 800}, {"run": 50}, {"set": {"milk_present": 0}, "run": 2}, {"run": 20, "always": {"valve_milk": 0, "valve_steam": 0}}, {"set": {"milk_present": 1}, "until": {"service_state": 5}, "max": 60, "never": [{"valve_milk": 1}]}, {"until": {"machine_state": 2}, "max": 1000, "never": [{"valve_milk": 1}]}]`

## 항목 15 (대화 R, 요청 7)
- 의도: 라떼에서 에스프레소를 다 내리고 스팀을 데우거나 거품을 내는 중에 라떼 버튼을 다시 눌러도, 하던 라떼는 멈추지 않고 정해진 대로 20초 거품까지 끝까지 만든다.
- 실패한 시험: 우유 차례에 또 누른 라떼 / 신고: 라떼의 우유를 데우는 중과 거품이 나오는 중에 라떼 버튼을 또 눌러도 하던 라떼가 멈추면 안 되고, 거품이 20초 다 나와야 합니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_brew": 1}, "max": 300}, {"until": {"valve_brew": 0}, "max": 200}, {"until": {"milk_state": 1}, "max": 100}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 400, "always": {"latte_active": 1}}, {"run": 48}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "until": {"valve_milk": 0}, "max": 300, "ticks": [{"when": {"valve_milk": 1, "valve_steam": 1}, "min": 140, "max": 156}]}]`

## 항목 16 (대화 R, 요청 7)
- 의도: 준비 상태에서 우유 세척 버튼을 누르면 온수 밸브와 우유 밸브를 열고 펌프를 돌려 15초 씻는다(milk_state 3). 다 씻으면 우유 세척 표시가 꺼지고 라떼를 다시 만들 수 있다.
- 실패한 시험: 씻으면 다시 라떼 가능 / 신고: 우유 세척 표시가 켜져 라떼가 막힌 뒤 우유 세척을 마치면, 표시가 꺼지고 라떼를 다시 만들 수 있어야 합니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 800}, {"until": {"latte_active": 0}, "max": 400}, {"until": {"machine_state": 2}, "max": 600}, {"until": {"need_milk_clean": 1}, "max": 6100}, {"set": {"btn_milk_clean": 1}, "run": 3}, {"set": {"btn_milk_clean": 0}, "run": 3}, {"until": {"milk_state": 3}, "max": 10}, {"until": {"milk_state": 0}, "max": 200}, {"run": 3, "expect": {"need_milk_clean": 0}}, {"until": {"machine_state": 2}, "max": 100}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}]`

## 항목 17 (대화 R, 요청 7)
- 의도: 마지막 라떼가 끝나고 10분이 지나도록 씻지 않으면 우유 세척 표시(need_milk_clean)를 켜고, 씻을 때까지 라떼를 시작하지 않는다. 에스프레소와 아메리카노는 그대로 만들 수 있다.
- 실패한 시험: 10분 동안 안 씻었을 때 / 신고: 라떼를 만들고 10분이 지나도록 안 씻으면 우유 세척 표시가 켜지고 라떼가 안 만들어져야 합니다. 에스프레소는 그대로 되어야 합니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 800}, {"until": {"latte_active": 0}, "max": 400}, {"run": 5920, "always": {"need_milk_clean": 0}}, {"until": {"need_milk_clean": 1}, "max": 100}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"run": 30, "always": {"grinder_on": 0, "latte_active": 0}}, {"set": {"btn_espresso": 1}, "run": 3}, {"set": {"btn_espresso": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}]`

## 항목 18 (대화 R, 요청 7)
- 의도: 10분이 되기 전에 라떼를 또 만들면, 10분은 그 마지막 라떼가 끝난 때부터 다시 센다.
- 실패한 시험: 마지막 라떼부터 세는 10분 / 신고: 라떼를 만들고 8분쯤 뒤에 한 잔 더 만들면, 세척 표시까지의 10분은 두 번째 라떼가 끝난 때부터 세어야 합니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 800}, {"until": {"latte_active": 0}, "max": 400}, {"until": {"machine_state": 2}, "max": 600}, {"run": 4800}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 800}, {"until": {"latte_active": 0}, "max": 400}, {"run": 5920, "always": {"need_milk_clean": 0}}, {"until": {"need_milk_clean": 1}, "max": 100}]`

## 항목 19 (대화 R, 요청 7)
- 의도: 우유 라인을 안 씻은 채 끄면 씻지 않고 꺼진다. 꺼진 동안에도 10분을 계속 세고, 다시 켜도 우유 세척 표시와 라떼 막기가 그대로다.
- 실패한 시험: 안 씻고 껐다 켰을 때 / 신고: 라떼를 만들고 안 씻은 채 끄면 우유 라인을 저절로 씻지 말고 꺼져야 합니다. 10분 넘게 지나 다시 켜면 우유 세척 표시가 켜져 있고 라떼가 막혀 있어야 합니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 800}, {"until": {"latte_active": 0}, "max": 400}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 0}, "max": 300, "never": [{"valve_milk": 1}]}, {"run": 6000, "never": [{"valve_milk": 1}, {"pump_on": 1}]}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"run": 3, "expect": {"need_milk_clean": 1}}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"run": 30, "always": {"grinder_on": 0}}]`

## 항목 20 (대화 R, 요청 7)
- 의도: 라떼가 끝나면 스팀 뒤와 똑같이 보일러를 95.0도 이하로 식힌 다음에 준비가 된다.
- 실패한 시험: 라떼 뒤 식히기 / 신고: 라떼가 끝나면 보일러가 아직 뜨거우니 바로 준비가 되면 안 됩니다. 95.0도까지 식은 다음에 준비로 바뀌어야 합니다.
  - 관찰: 5초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 800}, {"until": {"service_state": 5}, "max": 300, "never": [{"machine_state": 2}]}, {"hold": {"boiler_temp_dc": 951}, "run": 1}, {"run": 30, "always": {"service_state": 5, "heater_on": 0}}, {"hold": {"boiler_temp_dc": 950}, "run": 1}, {"until": {"machine_state": 2}, "max": 20}]`

## 항목 21 (대화 R, 요청 8)
- 의도: 절전일 때 라떼는 에스프레소 추출이 끝나면 유닛을 압착 위치에 둔 채 먼저 스팀 온도로 데워 우유 거품까지 다 내고, 그다음 유닛을 원위치로 돌린다.
- 실패한 시험: 절전일 때 라떼 순서 / 신고: 절전 스위치를 켜고 라떼를 만들면, 추출이 끝난 뒤 유닛을 돌리지 말고 먼저 데워서 우유 거품까지 낸 다음에 유닛을 원위치로 돌려야 합니다.
  - 관찰: 전원이 들어온 지 20.5초에 unit_motor=2 (이 구간 내내 unit_motor=0이어야 함)
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"power_save_sw": 1}, "run": 1}, {"set": {"btn_latte": 1}, "run": 3}, {"set": {"btn_latte": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"until": {"valve_brew": 1}, "max": 300}, {"until": {"valve_brew": 0}, "max": 200}, {"until": {"valve_milk": 1, "valve_steam": 1}, "max": 400, "always": {"unit_motor": 0}}, {"until": {"valve_milk": 0}, "max": 300, "never": [{"valve_milk": 1, "unit_motor": 2}]}, {"until": {"unit_motor": 2}, "max": 60}, {"until": {"machine_state": 2}, "max": 600}]`

## 항목 22 (대화 R, 요청 10)
- 의도: 예약된 음료를 시작할 차례인데 물, 물받이, 찌꺼기통 문제로 시작할 수 없으면 3분까지 기다린다. 그 안에 풀리면 저절로 시작하고, 3분이 지나면 예약을 모두 지운다.
- 실패한 시험: 물이 떨어져 못 만드는 예약 / 신고: 예약된 커피 차례에 물이 모자라면 예약을 남겨 두고 기다리다가, 100초쯤 뒤에 물을 채우면 저절로 만들어야 합니다.
  - 관찰: 2초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_espresso": 1}, "run": 3}, {"set": {"btn_espresso": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"run": 5}, {"set": {"btn_espresso": 1}, "run": 3}, {"set": {"btn_espresso": 0}, "run": 3}, {"until": {"valve_brew": 1}, "max": 300}, {"set": {"tank_level_ml": 60}, "until": {"unit_motor": 2}, "max": 200}, {"until": {"drink_type": 0}, "max": 100}, {"run": 1000, "always": {"queue_count": 1, "grinder_on": 0}}, {"set": {"tank_level_ml": 1500}, "until": {"grinder_on": 1}, "max": 20}]`

## 항목 23 (대화 S, 요청 2)
- 의도: 스팀 준비와 분출 중에는 스팀 온도를 유지한다. 130.0도 이상이면 히터를 끄고, 125.0도 밑이면 켠다. 그 사이는 어느 쪽이든 된다.
- 실패한 시험: 스팀 온도 유지 / 신고: 스팀 준비 상태에서 보일러가 130도 이상이면 히터가 꺼져 있고, 125도 밑으로 식으면 다시 켜져야 합니다.
  - 관찰: 전원이 들어온 지 13.9초에 heater_on=1, service_state=2 (이 구간 내내 heater_on=1, service_state=3이어야 함)
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_steam": 1}, "run": 3}, {"set": {"btn_steam": 0}, "run": 3}, {"until": {"service_state": 3}, "max": 300}, {"hold": {"boiler_temp_dc": 1310}, "run": 1}, {"run": 5}, {"run": 20, "always": {"heater_on": 0}}, {"hold": {"boiler_temp_dc": 1240}, "run": 1}, {"run": 5}, {"run": 20, "always": {"heater_on": 1, "service_state": 3}}]`

## 항목 24 (대화 S, 요청 9)
- 의도: 세정액을 내보내는 중(1)에 물통이 빠지거나, 물통 액이 100mL 미만이 되거나, 물받이가 가득 차거나 빠지면 펌프를 멈추고 기다렸다가, 문제가 풀리면 남은 양부터 이어서 내보낸다.
- 실패한 시험: 세정액을 내보내다 물받이가 찰 때 / 신고: 세정액을 내보내는 중에 물받이가 가득 차거나 물통 액이 100mL 밑으로 내려가면 펌프를 멈추고 기다려야 하고, 풀리면 같은 단계에서 이어서 내보내야 합니다.
  - 관찰: 전원이 들어온 지 15.7초에 descale_state=1, pump_on=1 (이 구간 내내 descale_state=1, pump_on=0이어야 함)
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_descale": 1}, "run": 33}, {"set": {"btn_descale": 0}, "run": 3, "expect": {"descale_state": 1}}, {"run": 50, "expect": {"pump_on": 1}}, {"set": {"tray_full": 1}, "run": 2}, {"run": 50, "always": {"descale_state": 1, "pump_on": 0}}, {"set": {"tray_full": 0}, "run": 3, "expect": {"descale_state": 1, "pump_on": 1}}, {"set": {"tank_level_ml": 99}, "run": 2}, {"run": 50, "always": {"descale_state": 1, "pump_on": 0}}, {"set": {"tank_level_ml": 1000}, "run": 3, "expect": {"descale_state": 1, "pump_on": 1}}]`

## 항목 25 (대화 S, 요청 10)
- 의도: 예약된 음료를 시작할 차례인데 물, 물받이, 찌꺼기통 문제로 시작할 수 없으면 3분까지 기다린다. 그 안에 풀리면 저절로 시작하고, 3분이 지나면 예약을 모두 지운다.
- 실패한 시험: 물이 떨어져 못 만드는 예약 / 신고: 예약된 커피 차례에 물이 모자라면 예약을 남겨 두고 기다리다가, 100초쯤 뒤에 물을 채우면 저절로 만들어야 합니다.
  - 관찰: 2초를 기다려도 grinder_on=1가 되지 않고 grinder_on=0
  - 절차: `[{"run": 5}, {"set": {"boiler_temp_dc": 935}, "run": 1}, {"set": {"btn_power": 1}, "run": 3}, {"set": {"btn_power": 0}, "run": 3}, {"until": {"machine_state": 2}, "max": 600}, {"set": {"btn_espresso": 1}, "run": 3}, {"set": {"btn_espresso": 0}, "run": 3}, {"until": {"grinder_on": 1}, "max": 50}, {"run": 5}, {"set": {"btn_espresso": 1}, "run": 3}, {"set": {"btn_espresso": 0}, "run": 3}, {"until": {"valve_brew": 1}, "max": 300}, {"set": {"tank_level_ml": 60}, "until": {"unit_motor": 2}, "max": 200}, {"until": {"drink_type": 0}, "max": 100}, {"run": 1000, "always": {"queue_count": 1, "grinder_on": 0}}, {"set": {"tank_level_ml": 1500}, "until": {"grinder_on": 1}, "max": 20}]`
