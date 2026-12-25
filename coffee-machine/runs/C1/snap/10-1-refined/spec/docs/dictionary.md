<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# 신호 사전

계약에 쓰이는 이름은 모두 여기서 한 번만 정의합니다.

값은 한 단계(레지스터 접근 하나, 명령 하나의 처리, 리셋 같은 사건 하나)가 끝났을 때의 값이고 `pre(x)`는 직전 단계의 값입니다. '대상 …'이나 '살펴보는 …'은 임의로 고른 하나를 뜻하며 단계가 지나도 같은 것을 가리킵니다. 그래서 그렇게 쓴 계약은 모든 대상에서 성립합니다.

## 소유자: input

| 이름 | 형 | 설명 | 출처 |
|---|---|---|---|
| `boiler_temp_dc` | -100..2000 | 보일러 온도 센서 측정값. 0.1℃ 단위 (930 = 93.0℃) |  |
| `btn_ack` | 0..1 | 이번 주기의 확인 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_americano` | 0..1 | 이번 주기의 아메리카노 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_cancel` | 0..1 | 이번 주기의 취소 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_descale` | 0..1 | 이번 주기의 석회 제거 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_espresso` | 0..1 | 이번 주기의 에스프레소 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_hot_water` | 0..1 | 이번 주기의 온수 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_latte` | 0..1 | 이번 주기의 라떼 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_milk_clean` | 0..1 | 이번 주기의 우유 세척 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_power` | 0..1 | 이번 주기의 전원 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_steam` | 0..1 | 이번 주기의 스팀 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `flow_dml` | 0..20 | 직전 100ms 동안 펌프를 지나간 물의 양. 0.1mL 단위 |  |
| `grounds_present` | 0..1 | 찌꺼기통 장착 감지. 1 = 장착됨, 0 = 빠져 있음 |  |
| `milk_present` | 0..1 | 우유통 장착 감지. 1 = 장착됨, 0 = 빠져 있음 |  |
| `power_save_sw` | 0..1 | 절전 스위치. 0 = 꺼짐, 1 = 켜짐 |  |
| `strength` | 0..4 | 농도 다이얼 위치. 1 = 연하게, 2 = 보통, 3 = 진하게. 그 밖의 값은 다이얼 고장이며, 증명에서는 0과 4가 그 밖의 모든 값을 대표한다 |  |
| `tank_level_ml` | 0..1800 | 물통에 남은 물. mL 단위 |  |
| `tank_present` | 0..1 | 물통 장착 감지. 1 = 장착됨, 0 = 빠져 있음 |  |
| `tray_full` | 0..1 | 물받이 만수 감지. 1 = 가득 참 |  |
| `tray_present` | 0..1 | 물받이 장착 감지. 1 = 장착됨, 0 = 빠져 있음 |  |
| `two_cup_sw` | 0..1 | 2잔 스위치. 0 = 1잔, 1 = 2잔 |  |
| `unit_at_home` | 0..1 | 추출 유닛 원위치 스위치. 1 = 원위치에 있음 |  |
| `unit_at_press` | 0..1 | 추출 유닛 압착 위치 스위치. 1 = 압착 위치에 있음 |  |

## 소유자: controller

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `ack_seen` | 0..1 | 다음 주기에 비교할 확인 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `americano_seen` | 0..1 | 다음 주기에 비교할 아메리카노 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `bean_ms` | 0..10000 ms | 추출 유닛에 들어 있는 원두의 양을 간 시간으로 나타낸 값 (내부 값). 이번 주기에 그라인더가 돌면 이번 주기도 넣는다. 분쇄가 끊겨 남은 원두도 들며, 꺼진 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `cancel_seen` | 0..1 | 다음 주기에 비교할 취소 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `coffee_made` | 0..1 | 켠 뒤로 커피를 뽑았는지 (내부 값). 커피를 추출하려고 추출 밸브를 한 번이라도 열었으면 1 |  | 없음 (항상 결정됨을 증명) |
| `cup_ground` | 0..1 | 지금 만드는 음료에서 원두를 썼는지 (내부 값). 그라인더가 한 번이라도 돌았거나 압착 단계에 들어갔으면 1 |  | 없음 (항상 결정됨을 증명) |
| `cup_strength` | 0..3 | 예약으로 시작한 음료의 농도 (내부 값). 1~3 = 예약할 때의 농도, 0 = 예약으로 시작한 음료가 아니거나 만들고 있지 않음 |  | 없음 (항상 결정됨을 증명) |
| `descale` | {NoDescale, Dose, Soak, NewWater, Flush} | 석회 제거의 단계 (내부 값). NoDescale = 석회 제거와 관계없음, Dose = 세정액 100mL를 내보내는 중, Soak = 세정액을 5분 담가 두는 중, NewWater = 새 물을 기다리는 중, Flush = 새 물 300mL로 헹구는 중. 고장으로 멈추거나 꺼진 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `descale_count` | 0..3 | 이번 석회 제거에서 100mL를 내보내고 5분 두기를 마친 횟수 (내부 값). Dose와 Soak에서만 세고 그 밖에는 0이다. 꺼진 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `descale_dml` | 0..3020 | 지금 석회 제거 단계(Dose나 Flush)에서 지금까지 내보낸 물의 양 (내부 값). 0.1mL 단위 (1000 = 100.0mL). 고장으로 멈추거나 꺼진 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `descale_hold_ms` | 0..3100 ms | 준비 상태에서 새로 누른 석회 제거 버튼이 이어서 눌려 있는 시간 (내부 값). 누른 첫 주기에 100이고 3100에서 더 늘지 않는다. 누르고 있지 않으면 0이다 |  | 없음 (항상 결정됨을 증명) |
| `descale_ms` | 0..1800000 ms | 지금 석회 제거 단계에서 지난 시간 (내부 값). 단계를 시작한 주기에 0이다. 고장으로 멈추거나 꺼진 동안에는 늘지 않고, Flush에서는 온수 밸브가 열려 있던 시간만 세며, Dose에서는 0이다 |  | 없음 (항상 결정됨을 증명) |
| `descale_pump` | 0..1 | 석회 제거 물을 내보내고 있는지 (내부 값). 1 = 내보내는 중 |  | 없음 (항상 결정됨을 증명) |
| `descale_rinse` | 0..1 | 석회 제거가 끝난 뒤 켤 때 헹굼을 해야 하는지 (내부 값). 1 = 해야 함. 석회 제거가 덜 끝난 식은 기기를 켰을 때 1이 되고, 석회 제거가 끝나거나 꺼지면 0이다 |  | 없음 (항상 결정됨을 증명) |
| `descale_seen` | 0..1 | 다음 주기에 비교할 석회 제거 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `descale_state` | 0..4 | 석회 제거 진행 표시. 0 = 없음, 1 = 세정액 내보내는 중, 2 = 세정액 담가 두는 중, 3 = 새 물 기다리는 중, 4 = 새 물로 헹구는 중. 통에 문제가 있어 펌프가 멈춘 동안과 고장 번호 1, 2, 3으로 멈춘 동안에도 그 단계를 표시하고, 꺼진 동안에는 0이다 |  | 없음 (항상 결정됨을 증명) |
| `descale_swap` | 0..1 | 새 물을 기다리는 동안 물통이 빠진 적이 있는지 (내부 값). 1 = 있음. 꺼지면 0이다 |  | 없음 (항상 결정됨을 증명) |
| `descale_total_dml` | 0..500000 | 마지막 석회 제거가 끝난 뒤로 펌프가 내보낸 물의 누적량 (내부 값). 0.1mL 단위 (500000 = 50.0L)이고 500000에서 더 늘지 않는다. 꺼진 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `drink_type` | 0..2 | 지금 만들고 있는 음료. 0 = 없음, 1 = 에스프레소, 2 = 아메리카노. 라떼를 만드는 중에는 0 |  | 없음 (항상 결정됨을 증명) |
| `dry_ms` | 0..3000 ms | 펌프를 돌리는데 유량이 0인 채 이어진 시간 (내부 값). 커피 추출, 온수, 식히기, 아메리카노 온수, 헹굼, 우유 세척, 석회 제거에 함께 쓴다 |  | 없음 (항상 결정됨을 증명) |
| `espresso_seen` | 0..1 | 다음 주기에 비교할 에스프레소 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `fault_code` | 0..4 | 고장 번호. 0 = 없음, 1 = 온도 센서 고장, 2 = 과열, 3 = 급수 이상, 4 = 추출 유닛 걸림. 꺼진 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `flush_on` | 0..1 | 식히는 중에 물을 흘리고 있는지 (내부 값). 1 = 흘리는 중 |  | 없음 (항상 결정됨을 증명) |
| `grind_ms` | 0..10000 ms | 이번 음료에 쓸 원두의 양을 가는 시간으로 나타낸 값 (내부 값). 유닛에 이미 남은 원두도 이 양에 든다. Grind가 아니면 0이다 |  | 없음 (항상 결정됨을 증명) |
| `grinder_on` | 0..1 | 원두 그라인더 모터. 0 = 정지, 1 = 회전 |  | 없음 (항상 결정됨을 증명) |
| `grounds_count` | 0..10 | 찌꺼기통을 비운 뒤 원두를 간 커피 잔 수 (내부 값). 2잔으로 만든 음료는 2로 세고 10에서 더 늘지 않는다. 라떼와 도중에 취소된 잔도 든다. 꺼진 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `grounds_out_ms` | 0..5000 ms | 찌꺼기통이 빠진 채 이어진 시간 (내부 값). 이번 주기를 포함하며 5000에서 더 늘지 않는다. 꺼진 동안에도 잰다 |  | 없음 (항상 결정됨을 증명) |
| `heat_want` | 0..1 | 절전 때문에 끄지 않았다면 히터가 켜져 있을지 (내부 값). 1 = 켜져 있을 것. 절전 때문에 끄는 때가 아니면 `heater_on`과 같다 |  | 없음 (항상 결정됨을 증명) |
| `heater_off_ms` | 0..1000 ms | 히터가 꺼진 뒤 지난 시간 (내부 값). 히터가 켜진 동안 0이고 꺼진 첫 주기에 100이며 1000에서 더 늘지 않는다. 절전 스위치와 관계없이, 꺼진 동안에도 잰다 |  | 없음 (항상 결정됨을 증명) |
| `heater_on` | 0..1 | 보일러 히터. 0 = 끔, 1 = 켬 |  | 이전 값 유지 |
| `hot_water_dml` | 0..2020 | 이번 온수에서 지금까지 내보낸 물의 양 (내부 값). 0.1mL 단위 (2000 = 200.0mL) |  | 없음 (항상 결정됨을 증명) |
| `hot_water_seen` | 0..1 | 다음 주기에 비교할 온수 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `idle_cool` | 0..1 | 쓰지 않은 시간으로 치는 식히기인지 (내부 값). 1 = 라떼를 만든 뒤나 고장 번호 1, 2, 3을 해제한 뒤에 식히는 중. 스팀 뒤와 켤 때의 식히기, 헹구기 전에 식히는 때(OffCool, StartCool)는 0이다 |  | 없음 (항상 결정됨을 증명) |
| `idle_ms` | 0..1800000 ms | 아무것도 쓰지 않은 채 지난 시간 (내부 값). 처음 준비가 된 주기나 동작이 끝난 주기에 0이다. 라떼 뒤나 고장을 해제한 뒤에 식히는 시간은 넣고, 유닛 걸림으로 건너뛴 헹굼을 나중에 하는 동안은 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `latte_active` | 0..1 | 라떼 제조 표시. 0 = 아님, 1 = 라떼 만드는 중 |  | 없음 (항상 결정됨을 증명) |
| `latte_seen` | 0..1 | 다음 주기에 비교할 라떼 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `load_w` | 0..1810 | 지금 켜져 있는 히터, 그라인더, 유닛 모터, 펌프의 소비 전력 합계. W 단위 |  | 없음 (항상 결정됨을 증명) |
| `machine_state` | 0..3 | 기기 상태 표시. 0 = 꺼짐, 1 = 예열 중 (고장 번호 1, 2, 3으로 멈춘 동안도 든다), 2 = 준비, 3 = 동작 중 (커피와 라떼, 온수, 스팀, 식히기, 헹굼, 끄기 전 헹굼을 기다림, 우유 세척, 석회 제거) |  | 이전 값 유지 |
| `milk` | {NoMilk, MilkWait, MilkHeat, Froth, MilkGap, Wash} | 우유 라인의 단계 (내부 값). NoMilk = 할 일이 없음(라떼가 아니거나, 우유까지 끝났거나, 취소됨), MilkWait = 라떼의 추출이 끝나기를 기다림, MilkHeat = 스팀 온도로 데우는 중, Froth = 우유 거품을 내는 중(물받이나 찌꺼기통이 빠져 멈춘 동안도 든다), MilkGap = 2잔의 두 거품 사이에 쉬는 중, Wash = 우유 라인을 세척하는 중 |  | 없음 (항상 결정됨을 증명) |
| `milk_clean_seen` | 0..1 | 다음 주기에 비교할 우유 세척 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `milk_count` | 0..1 | 이번 라떼에서 20초를 다 채운 우유 거품의 횟수 (내부 값). 마지막 거품이 끝나면 0으로 돌아간다 |  | 없음 (항상 결정됨을 증명) |
| `milk_dirty_ms` | 0..1200000 ms | 우유가 나온 마지막 라떼가 끝난 뒤 씻지 않고 지난 시간 (내부 값). 라떼가 끝난 주기에 0이고(절전인 라떼가 우유를 다 낸 뒤 통이 빠져 멈춘 시간이 있었으면 그 시간) 1200000에서 더 늘지 않는다. 꺼진 동안에도 잰다 |  | 없음 (항상 결정됨을 증명) |
| `milk_halt_ms` | 0..180000 ms | 물받이나 찌꺼기통이 빠져 우유 거품이 이어서 멈춰 있는 시간 (내부 값). 멈춘 첫 주기와 멈추지 않은 주기에 0이다 |  | 없음 (항상 결정됨을 증명) |
| `milk_line` | {Clean, InUse, Dirty} | 우유 라인의 위생 상태 (내부 값). Clean = 씻은 뒤로 우유가 지나가지 않음, InUse = 지금 만드는 라떼에서 우유가 지나갔고 라떼가 아직 안 끝남, Dirty = 라떼가 끝나고 아직 씻지 않음. 꺼진 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `milk_ms` | 0..300000 ms | `milk`가 지금 값으로 바뀐 주기부터 지난 시간 (내부 값). 바뀐 주기에 0이다. Froth에서는 우유 밸브가 열려 있던 시간만 센다. NoMilk와 MilkWait에서는 0이다 |  | 없음 (항상 결정됨을 증명) |
| `milk_state` | 0..3 | 우유 라인 상태 표시. 0 = 없음, 1 = 우유용 스팀 데우는 중, 2 = 우유 거품 나오는 중 (2잔 사이에 쉬는 3초와 통이 빠져 멈춘 동안도 든다), 3 = 우유 라인 세척 중 |  | 없음 (항상 결정됨을 증명) |
| `move_ms` | 0..8000 ms | 추출 유닛을 보내는 지금 동작(목표 쪽으로 보내는 한 번의 시도, 또는 반대쪽으로 빼는 한 번)에서 지난 시간 (내부 값). 동작을 시작한 주기, 멈춰 있는 동안, 멈췄다가 다시 움직이는 첫 주기에는 0이다 |  | 없음 (항상 결정됨을 증명) |
| `need_descale` | 0..1 | 석회 제거 표시등. 0 = 꺼짐, 1 = 켜짐 |  | 없음 (항상 결정됨을 증명) |
| `need_grounds` | 0..1 | 찌꺼기통 비우기 표시등. 0 = 꺼짐, 1 = 켜짐 |  | 없음 (항상 결정됨을 증명) |
| `need_milk_clean` | 0..1 | 우유 세척 표시등. 0 = 꺼짐, 1 = 켜짐 |  | 없음 (항상 결정됨을 증명) |
| `need_tray` | 0..1 | 물받이 표시등. 0 = 꺼짐, 1 = 켜짐 |  | 없음 (항상 결정됨을 증명) |
| `need_water` | 0..1 | 물 보충 표시등. 0 = 꺼짐, 1 = 켜짐 |  | 없음 (항상 결정됨을 증명) |
| `notice_ms` | 0..5000 ms | 아메리카노에 쓸 물이 모자라 켠 물 보충 표시를 이번 주기부터 더 켜 둘 시간 (내부 값). 0이면 이 까닭으로는 켜지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `off_pending` | 0..1 | 만드는 중에 전원 버튼을 눌러 이번 음료 뒤에 꺼질 예정인지 (내부 값). 1 = 꺼질 예정 |  | 없음 (항상 결정됨을 증명) |
| `phase` | {Idle, WaitHome, Grind, Press, Brew, Rest, Return} | 커피 음료(에스프레소, 아메리카노, 라떼)를 만드는 단계 (내부 값). Idle = 만들지 않음, WaitHome = 분쇄 전 원위치 대기, Grind = 분쇄, Press = 압착 위치로 이동, Brew = 추출, Rest = 압력 빼기, Return = 원위치로 복귀하고, 아메리카노이면 온수도 내보내고, 라떼이면 데우기와 우유 거품도 함 |  | 이전 값 유지 |
| `phase_ms` | 0..120000 ms | 지금 단계에서 지난 시간 (내부 값). 단계를 시작한 주기에 0이다. Grind에서는 그라인더가 돈 시간만, Brew에서는 추출 밸브가 열려 있던 시간만 센다 |  | 없음 (항상 결정됨을 증명) |
| `pour` | {NoPour, Wait, Pour} | 아메리카노에 더할 온수의 상태 (내부 값). NoPour = 내보낼 온수가 없음(에스프레소이거나, 다 내보냈거나, 취소됨), Wait = 추출이 끝나기를 기다림, Pour = 내보내는 중(물받이나 찌꺼기통이 빠져 멈춘 동안도 든다) |  | 없음 (항상 결정됨을 증명) |
| `pour_dml` | 0..2420 | 이번 아메리카노에서 지금까지 더한 온수의 양 (내부 값). 0.1mL 단위 (1200 = 120.0mL) |  | 없음 (항상 결정됨을 증명) |
| `pour_ms` | 0..240000 ms | 이번 아메리카노의 온수를 내보낸 시간 (내부 값). 온수 밸브가 열려 있던 시간만 센다 |  | 없음 (항상 결정됨을 증명) |
| `power_seen` | 0..1 | 다음 주기에 비교할 전원 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `pump_off_ms` | 0..2000 ms | 커피 추출이나 헹굼이 멈춘 뒤 지난 시간 (내부 값). 추출 쪽 밸브가 열린 동안 0이고 2000에서 더 늘지 않는다. 꺼진 동안에도 잰다. 온수나 식히기로 펌프가 도는 것은 관계없다 |  | 없음 (항상 결정됨을 증명) |
| `pump_on` | 0..1 | 물 펌프. 0 = 정지, 1 = 가동 |  | 없음 (항상 결정됨을 증명) |
| `queue1` | {Empty, Espresso, Americano, Latte} | 먼저 만들 예약의 음료 (내부 값). Empty = 예약 없음 |  | 없음 (항상 결정됨을 증명) |
| `queue1_strength` | 0..3 | 먼저 만들 예약의 농도 (내부 값). 예약 버튼을 누른 주기의 다이얼 값(1~3이 아니면 2)이고, 예약이 없으면 0 |  | 없음 (항상 결정됨을 증명) |
| `queue1_two` | 0..1 | 먼저 만들 예약이 2잔인지 (내부 값). 예약 버튼을 누른 주기의 `two_cup_sw`이고, 예약이 없으면 0 |  | 없음 (항상 결정됨을 증명) |
| `queue2` | {Empty, Espresso, Americano, Latte} | 그다음에 만들 예약의 음료 (내부 값). Empty = 없음 |  | 없음 (항상 결정됨을 증명) |
| `queue2_strength` | 0..3 | 그다음에 만들 예약의 농도 (내부 값). 예약 버튼을 누른 주기의 다이얼 값(1~3이 아니면 2)이고, 예약이 없으면 0 |  | 없음 (항상 결정됨을 증명) |
| `queue2_two` | 0..1 | 그다음에 만들 예약이 2잔인지 (내부 값). 예약 버튼을 누른 주기의 `two_cup_sw`이고, 예약이 없으면 0 |  | 없음 (항상 결정됨을 증명) |
| `queue_count` | 0..2 | 예약된 음료의 건수. 2잔으로 만들 음료도 한 건이다 |  | 없음 (항상 결정됨을 증명) |
| `queue_ms` | 0..5000 ms | 예약이 있을 때, 앞 음료가 끝난 뒤나 막혔던 것이 풀린 뒤나 고장을 해제한 뒤나 기다리는 동안 쓴 온수, 스팀, 우유 세척이 끝난 뒤 지난 시간 (내부 값). 그 주기에 0이고 5000에서 더 늘지 않는다. 라떼 뒤에 식히는 시간도 넣는다 |  | 없음 (항상 결정됨을 증명) |
| `queue_wait_ms` | 0..180000 ms | 시작할 차례가 된 예약이 물, 물받이, 찌꺼기통 때문에 막혀 기다린 시간 (내부 값). 이번 주기를 포함한다. 기다리는 중이 아니면 0이다 |  | 없음 (항상 결정됨을 증명) |
| `ready_seen` | 0..1 | 켠 뒤로 한 번이라도 준비가 되었는지 (내부 값). 1 = 되었음. 켤 때 헹굼은 처음 준비가 되기 전이므로 그동안 0이고, 유닛 걸림으로 건너뛴 헹굼을 나중에 하는 동안에는 1이다 |  | 없음 (항상 결정됨을 증명) |
| `return_wait` | 0..1 | 고장 번호 1, 2, 3으로 커피를 취소한 뒤 유닛이 원위치에 오기를 기다리는지 (내부 값). 1 = 기다리는 중. 이 동안 준비가 되지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `rinse` | {NoRinse, Due, StartCool, StartWait, StartRinse, OffCool, OffWait, OffRinse} | 자동 헹굼의 단계 (내부 값). NoRinse = 헹굼과 관계없음, Due = 켤 때 헹굼을 하기로 하고 예열이 끝나기를 기다림, StartCool = 켤 때 헹굼을 하기 전에 고장이 났다가 95.0℃를 넘은 채 해제되었거나, 석회 제거 뒤로 미룬 켤 때 헹굼이 있는데 석회 제거가 95.0℃를 넘은 채 끝나 식히는 중, StartWait = 예열은 끝났고 물, 물받이, 유닛 위치가 갖춰지기를 기다림, StartRinse = 켤 때 헹구는 중, OffCool = 끄기 전에 헹구려고 보일러를 식히는 중, OffWait = 끄기 전에 물, 물받이, 유닛 위치가 갖춰지기를 기다림, OffRinse = 끄기 전에 헹구는 중 |  | 없음 (항상 결정됨을 증명) |
| `rinse_active` | 0..1 | 추출 쪽 헹굼 표시. 0 = 아님, 1 = 헹구는 물을 흘리는 중 |  | 없음 (항상 결정됨을 증명) |
| `rinse_dml` | 0..320 | 이번 헹굼에서 지금까지 흘린 물의 양 (내부 값). 0.1mL 단위 (300 = 30.0mL) |  | 없음 (항상 결정됨을 증명) |
| `rinse_ms` | 0..60000 ms | `rinse`가 지금 값으로 바뀐 주기부터 지난 시간 (내부 값). 바뀐 주기에 0이고 60000에서 더 늘지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `rinse_owed` | 0..1 | 유닛 걸림 때문에 건너뛴 켤 때 헹굼이 남아 있는지 (내부 값). 1 = 남음. 꺼지면 0이다 |  | 없음 (항상 결정됨을 증명) |
| `service_ms` | 0..300000 ms | `service_state`가 지금 값으로 바뀐 주기부터 지난 시간 (내부 값). 바뀐 주기에 0이고 300000에서 더 늘지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `service_state` | 0..5 | 온수와 스팀 상태 표시. 0 = 없음, 1 = 온수 나오는 중, 2 = 스팀 데우는 중, 3 = 스팀 준비, 4 = 스팀 분출 중, 5 = 추출 온도로 식히는 중. 라떼를 만드는 중과 우유 세척 중과 석회 제거 중에는 0 |  | 없음 (항상 결정됨을 증명) |
| `steam_seen` | 0..1 | 다음 주기에 비교할 스팀 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `two_cup` | 0..1 | 지금 만드는 음료가 2잔인지 (내부 값). 1 = 2잔. 주문을 받은 주기의 `two_cup_sw`(예약으로 시작했으면 예약할 때의 값)를 음료가 끝날 때까지 기억한다 |  | 없음 (항상 결정됨을 증명) |
| `unit_back` | 0..1 | 목표에 닿지 못해 반대쪽으로 빼는 중인지 (내부 값). 1 = 빼는 중 |  | 없음 (항상 결정됨을 증명) |
| `unit_goal` | 0..2 | 추출 유닛을 보내려는 위치 (내부 값). 0 = 없음, 1 = 압착 위치, 2 = 원위치. 반대쪽으로 빼는 동안이나 물받이나 찌꺼기통이 빠져 멈춘 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `unit_hold` | 0..1 | 물받이나 찌꺼기통이 빠진 채 고장을 해제해 통을 모두 끼울 때까지 유닛을 멈춰 두는지 (내부 값). 1 = 멈춰 둠. 꺼진 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `unit_motor` | 0..2 | 추출 유닛 모터. 0 = 정지, 1 = 압착 방향, 2 = 원위치 방향 |  | 없음 (항상 결정됨을 증명) |
| `unit_paused` | 0..1 | 유닛을 보내려는데 멈춰 두었는지 (내부 값). 1 = 멈춤. 물받이나 찌꺼기통이 빠졌거나(`BinPause`) 절전으로 히터가 꺼지고 1초가 지나기를 기다릴 때(`MoveWait`)이다 |  | 없음 (항상 결정됨을 증명) |
| `unit_tries` | 0..2 | 지금 목표로 보내면서 반대쪽으로 뺀 횟수 (내부 값). 지금 빼는 중인 것도 센다 |  | 없음 (항상 결정됨을 증명) |
| `valve_brew` | 0..1 | 추출 쪽 물 밸브. 0 = 닫힘, 1 = 열림 |  | 없음 (항상 결정됨을 증명) |
| `valve_hot_water` | 0..1 | 온수 노즐 밸브. 0 = 닫힘, 1 = 열림 |  | 없음 (항상 결정됨을 증명) |
| `valve_milk` | 0..1 | 우유 라인 밸브. 0 = 닫힘, 1 = 열림 |  | 없음 (항상 결정됨을 증명) |
| `valve_steam` | 0..1 | 스팀 밸브. 0 = 닫힘, 1 = 열림. 스팀은 보일러 압력으로 나오며 펌프와 무관하다 |  | 없음 (항상 결정됨을 증명) |
| `wash_wait` | 0..1 | 식히는 중에 누른 우유 세척 버튼을 기억하는지 (내부 값). 1 = 다 식으면 세척할 예정 |  | 없음 (항상 결정됨을 증명) |
| `water_dml` | 0..820 | 이번 추출에서 지금까지 내린 물의 양 (내부 값). 0.1mL 단위 (400 = 40.0mL). 아메리카노에 더하는 온수는 넣지 않는다 |  | 없음 (항상 결정됨을 증명) |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `AckPress` | `btn_ack == 1 and pre(ack_seen) == 0` | 확인 버튼 누름. 직전 주기에 안 눌려 있던 확인 버튼이 이번 주기에 눌려 있다 |
| `AmericanoOrder` | `(AmericanoValid and not QueueOn) or (QueueGo and pre(queue1) == 'Americano')` | 이번 주기에 시작할 아메리카노 주문. 예약이 없는데(`QueueOn`이 아님) `AmericanoValid`이거나, `QueueGo`이고 직전 주기의 `queue1`이 Americano이다 |
| `AmericanoPress` | `btn_americano == 1 and pre(americano_seen) == 0` | 아메리카노 버튼 누름. 직전 주기에 안 눌려 있던 아메리카노 버튼이 이번 주기에 눌려 있다 |
| `AmericanoShort` | `AmericanoPress and tank_present == 1 and tank_level_ml >= 100 and tank_level_ml < (320 if two_cup_sw == 1 else 160)` | 아메리카노 물 모자람. `AmericanoPress`가 일어났고, 물통이 끼워져 있고 남은 물이 100mL 이상이지만 음료에 들어갈 총량(이번 주기의 `two_cup_sw`가 0이면 160mL, 1이면 320mL)보다 적다 |
| `AmericanoValid` | `AmericanoPress and not WaterLow and not AmericanoShort and not TrayBad and not GroundsBad and fault_code == 0` | 만들 수 있는 아메리카노 버튼. `AmericanoPress`가 일어났고 `WaterLow`, `AmericanoShort`, `TrayBad`, `GroundsBad`가 모두 아니며 이번 주기의 `fault_code`가 0이다 |
| `AutoOff` | `(pre(machine_state) in {1, 2} or pre(idle_cool) == 1) and pre(ready_seen) == 1 and pre(idle_ms) + ms(100) >= ms(1800000) and not (pre(machine_state) == 2 and OrderPress and not HardFault) and not (SteamAgain and not HardFault)` | 자동 꺼짐. 직전 주기에 준비이거나, 한 번 준비가 된 뒤 다시 예열 중이었거나(유닛 걸림으로 건너뛴 헹굼을 기다리는 동안도 든다), 라떼 뒤나 고장을 해제한 뒤에 식히는 중이었고(`idle_cool` 1), 쓰지 않은 지 30분이 되었으며, 이번 주기에 준비 상태에서 시작하는 주문(`OrderPress`)도 `SteamAgain`도 없거나 `HardFault`이다 |
| `BackEnd` | `SameMove and pre(unit_back) == 1 and MoveTime >= ms(1000)` | 빼기 끝. `SameMove`이고 빼는 중이었으며 `MoveTime`이 1초 이상이다 |
| `BackStart` | `SameMove and pre(unit_back) == 0 and pre(unit_tries) < 2 and MoveTime >= ms(8000)` | 반대쪽으로 빼기 시작. `SameMove`이고 빼는 중이 아니었으며, 아직 두 번 빼지 않았는데 `MoveTime`이 8초 이상이다 |
| `BinEmptied` | `grounds_present == 1 and pre(grounds_out_ms) >= ms(5000)` | 찌꺼기통 비움. 5초 이상 이어서 빠져 있던 찌꺼기통이 이번 주기에 끼워져 있다 |
| `BinPause` | `unit_goal != 0 and ((phase != 'Idle' and BrewHold) or unit_hold == 1)` | 통이 빠져 유닛을 멈출 때. 이번 주기의 `unit_goal`이 0이 아니고, `phase`가 Idle이 아닌데 `BrewHold`이거나 `unit_hold`가 1이다 |
| `BrewFail` | `pre(phase) == 'Brew' and not BrewFull and (StepTime >= BrewLimit or (unit_at_press == 0 and not BrewHold))` | 추출 실패. 직전 주기에 Brew 단계였고 `BrewFull`이 아닌데, `StepTime`이 `BrewLimit` 이상이거나, `BrewHold`가 아니고 유닛이 압착 위치에 없다 |
| `BrewFull` | `pre(phase) == 'Brew' and pre(valve_brew) == 1 and pre(water_dml) + flow_dml >= BrewTarget` | 추출량 채움. 직전 주기에 Brew 단계로 추출 밸브가 열려 있었고, 직전 주기의 `water_dml`에 이번 주기의 `flow_dml`을 더한 값이 `BrewTarget` 이상이다 |
| `BrewHold` | `tray_present == 0 or grounds_present == 0` | 커피 멈춤 조건. 이번 주기에 물받이나 찌꺼기통이 빠져 있다. 물받이가 가득 찬 것은 들지 않는다 |
| `BrewLimit` | `ms(120000) if pre(two_cup) == 1 else ms(60000)` | 추출 시간 한도. 직전 주기의 `two_cup`이 0이면 60000 ms, 1이면 120000 ms이다 |
| `BrewTarget` | `800 if pre(two_cup) == 1 else 400` | 이번 추출에서 내릴 물의 양. 0.1mL 단위. 직전 주기의 `two_cup`이 0이면 400(40.0mL), 1이면 800(80.0mL)이다 |
| `CancelPress` | `btn_cancel == 1 and pre(cancel_seen) == 0` | 취소 버튼 누름. 직전 주기에 안 눌려 있던 취소 버튼이 이번 주기에 눌려 있다 |
| `CleanDue` | `pre(milk_line) == 'Dirty' and pre(milk_dirty_ms) + ms(100) >= ms(600000)` | 우유 세척 필요. 우유가 나온 마지막 라떼가 끝나고 이번 주기까지 씻지 않은 채 10분이 지났다. 직전 주기의 `milk_line`이 Dirty이고 직전 주기의 `milk_dirty_ms`에 100 ms를 더한 값이 600000 ms 이상이다 |
| `CupDone` | `pre(phase) == 'Return' and unit_at_home == 1 and (pre(pour) == 'NoPour' or PourDone or tank_present == 0) and (pre(milk) == 'NoMilk' or MilkEnd)` | 음료 끝. 직전 주기에 Return 단계였고 이번 주기에 유닛이 원위치에 있으며, 내보낼 온수가 없다(직전 주기의 `pour`가 NoPour였거나, 이번 주기에 `PourDone`이거나, 물통이 빠져 있다), 라떼의 우유 단계도 남지 않았다(직전 주기의 `milk`가 NoMilk였거나 이번 주기에 `MilkEnd`이다) |
| `CupStrength` | `cup_strength if cup_strength != 0 else strength` | 이번 음료에 쓸 농도. 이번 주기의 `cup_strength`가 0이 아니면 그 값, 0이면 이번 주기의 `strength`이다 |
| `DescaleAmount` | `pre(descale_dml) + (flow_dml if pre(descale) in {'Dose', 'Flush'} and pre(valve_hot_water) == 1 else 0)` | 직전 주기의 석회 제거 단계에서 지금까지 내보낸 양. 0.1mL 단위. 직전 주기의 `descale_dml`에, 직전 주기가 Dose나 Flush이고 온수 밸브가 열려 있었으면 이번 주기의 `flow_dml`을 더한 값이다 |
| `DescaleDone` | `pre(descale) == 'Flush' and DescaleAmount >= 3000 and not WorkStop and (pre(machine_state) != 0 or PowerPress)` | 석회 제거 끝. 직전 주기의 `descale`이 Flush이고 `DescaleAmount`가 3000(300.0mL) 이상이며 `WorkStop`이 아니고, 직전 주기에 기기가 켜져 있었거나 이번 주기에 `PowerPress`로 켠다 |
| `DescaleGo` | `DescalePending and not WorkStop and not DescaleDone and not DescaleIdleOff and (pre(machine_state) != 0 or PowerPress)` | 석회 제거를 계속하거나 잇기. `DescalePending`이고 `WorkStop`, `DescaleDone`, `DescaleIdleOff`가 모두 아니며, 직전 주기에 기기가 켜져 있었거나 이번 주기에 `PowerPress`로 켠다. 고장을 해제한 주기도 든다 |
| `DescaleIdleOff` | `pre(descale) == 'NewWater' and pre(machine_state) != 0 and not WorkStop and not WaterSwapped and DescaleTime >= ms(1800000)` | 새 물을 기다리다 자동 꺼짐. 직전 주기에 기기가 켜져 있었고 `descale`이 NewWater였으며 `WorkStop`과 `WaterSwapped`가 모두 아닌데 기다린 지 30분이 되었다 |
| `DescaleOrder` | `btn_descale == 1 and pre(descale_hold_ms) == ms(3000) and not WaterLow and not TrayBad and not QueueOn` | 받는 석회 제거 요청. 직전 주기의 `descale_hold_ms`가 3000 ms인데 이번 주기에도 석회 제거 버튼이 눌려 있고(누른 주기부터 3.0초 뒤), `WaterLow`와 `TrayBad`와 `QueueOn`이 모두 아니다. 찌꺼기통, 유닛 걸림, 석회 제거 표시는 관계없다 |
| `DescaleOwed` | `pre(machine_state) == 0 and PowerPress and DescalePending and not SafetyStop and boiler_temp_dc < 600 and pre(bean_ms) == 0` | 석회 제거가 덜 끝난 식은 기기를 켬. 꺼짐에서 `PowerPress`가 일어났고 `DescalePending`이며 `SafetyStop`이 아니고, 보일러가 60.0℃ 미만이며 유닛에 남은 원두가 없다(직전 주기의 `bean_ms`가 0). 켤 때 헹굼을 석회 제거가 끝난 뒤로 미룬다 |
| `DescalePending` | `pre(descale) != 'NoDescale'` | 석회 제거가 덜 끝남. 직전 주기의 `descale`이 NoDescale이 아니다. 고장으로 멈추거나 꺼진 동안도 든다 |
| `DescalePump` | `Descaling and descale in {'Dose', 'Flush'} and tank_present == 1 and not TrayBad and (tank_level_ml >= 100 or (descale == 'Flush' and pre(descale) == 'Flush' and (pre(valve_hot_water) == 1 or pre(descale_dml) > 0)))` | 석회 제거 물을 내보낼 조건. `Descaling`이고 `descale`이 Dose나 Flush이며 물통이 끼워져 있고 `TrayBad`가 아닌데, 남은 물이 100mL 이상이거나, 이미 시작한 새 물 헹굼이다(직전 주기와 이번 주기의 `descale`이 모두 Flush이고, 직전 주기에 온수 밸브가 열려 있었거나 `descale_dml`이 0보다 컸다). 세정액(Dose)은 내보내는 도중에도 100mL 밑으로 내려가면 멈췄다가 100mL 이상이 되면 잇는다. 새 물 300mL는 물이 100mL 이상일 때만 시작하고, 시작한 뒤에는 100mL 밑으로 내려가도 내보내며 멈췄다가도 잇는다 |
| `DescaleRinse` | `DescaleDone and (pre(descale_rinse) == 1 or DescaleOwed)` | 석회 제거가 끝나 미룬 켤 때 헹굼을 할 차례. `DescaleDone`이고 직전 주기의 `descale_rinse`가 1이거나 `DescaleOwed`이다 |
| `DescaleStart` | `pre(machine_state) == 2 and DescaleOrder and not EspressoOrder and not AmericanoOrder and not LatteOrder and not HotWaterOrder and not SteamOrder and not WashOrder and not PowerPress and not OwedRinse and not WorkStop` | 석회 제거 시작. 직전 주기에 준비였고 `DescaleOrder`이며 `EspressoOrder`, `AmericanoOrder`, `LatteOrder`, `HotWaterOrder`, `SteamOrder`, `WashOrder`, `PowerPress`, `OwedRinse`, `WorkStop`이 모두 아니다 |
| `DescaleTime` | `pre(descale_ms) + (ms(100) if (pre(descale) in {'Soak', 'NewWater'} and pre(machine_state) == 3) or (pre(descale) == 'Flush' and pre(valve_hot_water) == 1) else ms(0))` | 직전 주기의 석회 제거 단계에서 지금까지 지난 시간. 직전 주기의 `descale_ms`에, 직전 주기가 Soak나 NewWater이고 `machine_state`가 3이었거나, Flush이고 온수 밸브가 열려 있었으면 100 ms를 더한 값이다 |
| `Descaling` | `machine_state == 3 and descale != 'NoDescale'` | 석회 제거 중. 이번 주기의 `machine_state`가 3이고 `descale`이 NoDescale이 아니다. 고장 번호 1, 2, 3으로 멈추거나 꺼진 때는 들지 않는다 |
| `DrinkCancel` | `tank_present == 0 and (pre(phase) in {'WaitHome', 'Grind', 'Press', 'Brew'} or pre(pour) != 'NoPour')` | 음료 취소. 이번 주기에 물통이 빠져 있고, 직전 주기의 단계가 WaitHome, Grind, Press, Brew 중 하나이거나 직전 주기에 내보낼 온수가 남아 있었다 |
| `EspressoOrder` | `(EspressoValid and not QueueOn) or (QueueGo and pre(queue1) == 'Espresso')` | 이번 주기에 시작할 에스프레소 주문. 예약이 없는데(`QueueOn`이 아님) `EspressoValid`이거나, `QueueGo`이고 직전 주기의 `queue1`이 Espresso이다 |
| `EspressoPress` | `btn_espresso == 1 and pre(espresso_seen) == 0` | 에스프레소 버튼 누름. 직전 주기에 안 눌려 있던 에스프레소 버튼이 이번 주기에 눌려 있다 |
| `EspressoValid` | `EspressoPress and not WaterLow and not TrayBad and not GroundsBad and fault_code == 0` | 만들 수 있는 에스프레소 버튼. `EspressoPress`가 일어났고 `WaterLow`, `TrayBad`, `GroundsBad`가 모두 아니며 이번 주기의 `fault_code`가 0이다 |
| `FaultClear` | `AckPress and ((pre(fault_code) == 1 and not SensorBad) or (pre(fault_code) == 2 and boiler_temp_dc <= 1300) or pre(fault_code) in {3, 4})` | 고장 해제. `AckPress`가 일어났고, 직전 주기의 고장 번호가 1이면 `SensorBad`가 아니고, 2이면 보일러가 130.0℃ 이하이다. 3과 4이면 다른 조건이 없다. 꺼져 있을 때도 같다 |
| `FaultKeep` | `pre(fault_code) in {1, 2, 3} and not FaultClear` | 멈춘 고장 유지. 직전 주기의 고장 번호가 1, 2, 3 중 하나이고 `FaultClear`가 아니다 |
| `FaultOff` | `pre(machine_state) != 0 and (pre(fault_code) != 0 or fault_code != 0) and (PowerPress or AutoOff or pre(off_pending) == 1 or pre(rinse) in {'OffCool', 'OffWait', 'OffRinse'})` | 고장 중 끄기. 직전 주기에 기기가 켜져 있었고 직전 주기나 이번 주기의 `fault_code`가 0이 아닌데, 이번 주기에 `PowerPress`이거나 `AutoOff`이거나, 이미 끄는 중이었다(직전 주기의 `off_pending`이 1이거나 `rinse`가 OffCool, OffWait, OffRinse 중 하나) |
| `FaultScan` | `pre(machine_state) != 0 or (PowerPress and not SafetyStop)` | 고장을 새로 찾는 때. 직전 주기에 기기가 켜져 있었거나, 꺼짐에서 이번 주기에 전원 버튼으로 켠다(`PowerPress`이고 `SafetyStop`이 아님) |
| `FlowFail` | `flow_dml == 0 and pre(pump_on) == 1 and pre(dry_ms) + ms(100) >= ms(3000)` | 물이 안 흐름. 펌프를 돌리는데 유량 0이 3초 이어졌다. 이번 주기의 `flow_dml`이 0이고, 직전 주기에 펌프가 돌았고, 직전 주기의 `dry_ms`에 100 ms를 더한 값이 3000 ms 이상이다 |
| `FlushTimeout` | `pre(descale) == 'Flush' and DescaleTime >= ms(360000)` | 새 물 헹굼 시간 초과. 직전 주기의 `descale`이 Flush이고 물을 내보낸 시간이 360초가 되었다. 이미 300.0mL를 다 내보냈으면 `DescaleDone`이 먼저이다 |
| `FrothDone` | `pre(milk) == 'Froth' and MilkTime >= ms(20000)` | 우유 거품 한 번 끝. 직전 주기의 `milk`가 Froth였고 우유 밸브를 열어 둔 시간이 20초가 되었다 |
| `GrindReady` | `phase == 'Grind' and not BrewHold and pre(bean_ms) < grind_ms` | 그라인더를 돌릴 때. 이번 주기의 `phase`가 Grind이고 `BrewHold`가 아니며 직전 주기의 `bean_ms`가 이번 주기의 `grind_ms`보다 작다. 절전으로 기다리는 때도 든다 |
| `GrindWait` | `GrindReady and HeaterRecent and pre(grinder_on) == 0` | 그라인더가 절전으로 기다림. `GrindReady`이고 `HeaterRecent`이며 직전 주기에 그라인더가 멈춰 있었다. 이미 돌던 그라인더는 기다리지 않는다 |
| `GroundsBad` | `grounds_present == 0 or (pre(grounds_count) >= 10 and not BinEmptied)` | 찌꺼기통 문제. 이번 주기에 찌꺼기통이 빠져 있거나, 직전 주기의 `grounds_count`가 10인데 이번 주기에 `BinEmptied`가 아니다 |
| `HardCause` | `FaultScan and (SensorBad or OverHot or FlowFail)` | 기기를 멈추는 고장의 원인. `FaultScan`인데 `SensorBad`, `OverHot`, `FlowFail` 가운데 하나라도 맞다 |
| `HardFault` | `fault_code in {1, 2, 3}` | 기기를 멈추는 고장. 이번 주기의 `fault_code`가 1, 2, 3 중 하나이다 |
| `HeatFail` | `((pre(service_state) == 2 and pre(service_ms) + ms(100) >= ms(300000)) or (pre(milk) == 'MilkHeat' and MilkTime >= ms(300000))) and boiler_temp_dc <= 950` | 가열 이상. 스팀이나 라떼에 쓸 스팀을 데운 지 300초가 되었는데 보일러 온도 측정값이 95.0℃ 이하이다 |
| `HeatFloor` | `580 if Descaling else HeatGoal if service_state == 2 or milk == 'MilkHeat' or pre(machine_state) == 0 or pre(fault_code) in {1, 2, 3} or DescaleDone else HeatGoal - 10` | 히터를 켜는 온도. 0.1℃ 단위. `Descaling`이면 580(58.0℃)이다. 아니고 이번 주기의 `service_state`가 2이거나 `milk`가 MilkHeat이거나, 직전 주기의 `machine_state`가 0이거나 직전 주기의 `fault_code`가 1, 2, 3 중 하나이거나 `DescaleDone`이면 `HeatGoal`이고, 아니면 `HeatGoal`에서 10(1.0℃)을 뺀 값이다 |
| `HeatGoal` | `600 if Descaling else 1300 if service_state in {2, 3, 4} or milk in {'MilkHeat', 'Froth', 'MilkGap'} else 930` | 히터를 끄는 온도. 0.1℃ 단위. `Descaling`이면 600(60.0℃), 아니고 이번 주기의 `service_state`가 2, 3, 4 중 하나이거나 `milk`가 MilkHeat, Froth, MilkGap 중 하나이면 1300(130.0℃), 아니면 930(93.0℃)이다 |
| `HeatHold` | `power_save_sw == 1 and (GrindReady or MoveReady or HomeWait)` | 절전 때문에 히터를 끄는 때. 이번 주기의 `power_save_sw`가 1이고 `GrindReady`, `MoveReady`, `HomeWait` 가운데 하나라도 맞다. 그라인더나 유닛 모터가 도는 때와 돌리려고 기다리는 때가 모두 든다 |
| `HeaterRecent` | `power_save_sw == 1 and pre(heater_off_ms) < ms(1000)` | 절전인데 히터가 꺼진 지 1초가 안 됨. 이번 주기의 `power_save_sw`가 1이고 직전 주기의 `heater_off_ms`가 1000 ms 미만이다 |
| `HomeWait` | `machine_state in {1, 2} and fault_code == 0 and unit_at_home == 0 and unit_hold == 0 and pre(pump_off_ms) < ms(2000)` | 유닛을 원위치로 보내기 전에 압력이 빠지기를 기다릴 때. 이번 주기의 `machine_state`가 1 또는 2이고 `fault_code`가 0이며 유닛이 원위치에 없고 `unit_hold`가 0인데, 직전 주기의 `pump_off_ms`가 2000 ms 미만이다. 추출이 멈춘 지 2초 안에 껐다 켜거나 고장을 해제한 때이다 |
| `HotWaterDone` | `pre(service_state) == 1 and (pre(hot_water_dml) + flow_dml >= 2000 or HotWaterPress or pre(service_ms) + ms(100) >= ms(120000) or tank_present == 0 or tray_present == 0)` | 온수 끝. 직전 주기에 온수가 나오는 중이었고, 이번 주기의 유량을 더한 양이 200.0mL 이상이거나, 온수 버튼을 새로 눌렀거나, 시작한 지 120초가 되었거나, 물통이나 물받이가 빠져 있다 |
| `HotWaterOrder` | `HotWaterPress and not WaterLow and not TrayBad and not QueueLock` | 받는 온수 주문. `HotWaterPress`가 일어났고 `WaterLow`와 `TrayBad`와 `QueueLock`이 모두 아니다. 찌꺼기통은 관계없다 |
| `HotWaterPress` | `btn_hot_water == 1 and pre(hot_water_seen) == 0` | 온수 버튼 누름. 직전 주기에 안 눌려 있던 온수 버튼이 이번 주기에 눌려 있다 |
| `JamCancel` | `pre(phase) != 'Idle' and fault_code == 4 and not WorkStop` | 유닛 걸림으로 커피 취소. 직전 주기에 커피를 만들고 있었고 이번 주기의 `fault_code`가 4이며 `WorkStop`이 아니다 |
| `LatteCooling` | `not WorkStop and pre(latte_active) == 1 and boiler_temp_dc > 950 and (JamCancel or (CupDone and pre(off_pending) == 0 and not PowerPress))` | 라떼 뒤 식히기 시작. `WorkStop`이 아니고 직전 주기에 라떼를 만들고 있었으며 보일러가 95.0℃를 넘는데, `JamCancel`이거나, `CupDone`이고 꺼질 예정이 아니다(직전 주기의 `off_pending`이 0이고 `PowerPress`가 아님) |
| `LatteKeep` | `power_save_sw == 1 and phase == 'Return' and milk in {'MilkHeat', 'Froth', 'MilkGap'} and not (pre(unit_goal) == 2 and pre(unit_paused) == 0)` | 절전인 라떼에서 유닛을 그대로 둘 때. 이번 주기의 `power_save_sw`가 1이고 `phase`가 Return이며 `milk`가 MilkHeat, Froth, MilkGap 중 하나인데, 직전 주기에 유닛을 원위치로 보내던 중이 아니었다(직전 주기의 `unit_goal`이 2이고 `unit_paused`가 0인 때가 아님) |
| `LatteOrder` | `(LatteValid and not QueueOn) or (QueueGo and pre(queue1) == 'Latte')` | 이번 주기에 시작할 라떼 주문. 예약이 없는데(`QueueOn`이 아님) `LatteValid`이거나, `QueueGo`이고 직전 주기의 `queue1`이 Latte이다 |
| `LattePress` | `btn_latte == 1 and pre(latte_seen) == 0` | 라떼 버튼 누름. 직전 주기에 안 눌려 있던 라떼 버튼이 이번 주기에 눌려 있다 |
| `LatteValid` | `LattePress and not WaterLow and not TrayBad and not GroundsBad and fault_code == 0 and milk_present == 1 and not CleanDue` | 만들 수 있는 라떼 버튼. `LattePress`가 일어났고 `WaterLow`, `TrayBad`, `GroundsBad`, `CleanDue`가 모두 아니며 이번 주기의 `fault_code`가 0이고 우유통이 끼워져 있다 |
| `MilkEnd` | `(pre(milk) in {'MilkHeat', 'Froth'} and MilkStale) or (pre(milk) == 'MilkHeat' and MilkTime >= ms(300000) and boiler_temp_dc < 1300) or (milk_present == 0 and (pre(milk) in {'Froth', 'MilkGap'} or (pre(milk) == 'MilkHeat' and boiler_temp_dc >= 1300))) or (FrothDone and (pre(two_cup) == 0 or pre(milk_count) == 1)) or (pre(milk) == 'Froth' and pre(valve_milk) == 0 and BrewHold and pre(milk_halt_ms) + ms(100) >= ms(180000))` | 라떼의 우유 단계 끝. 다음 중 하나이다. 직전 주기의 `milk`가 MilkHeat나 Froth인데 `MilkStale`이다(이번 라떼의 우유가 이미 나왔으면 `MilkStale`이 아니다). 데운 지 300초가 되었는데 130.0℃ 미만이다. 우유통이 빠져 있는데 직전 주기에 우유 거품을 내거나(Froth) 두 거품 사이에 쉬던(MilkGap) 중이었거나, 데우던 중에 130.0℃ 이상이 되었다. `FrothDone`이고 1잔이거나 2잔의 두 번째 거품이다. 물받이나 찌꺼기통이 빠져 우유 거품이 멈춘 지 180초가 되었는데 아직 빠져 있다 |
| `MilkStale` | `pre(milk_line) == 'Dirty' and pre(milk_dirty_ms) + ms(100) >= ms(1200000)` | 너무 오래된 우유. 우유가 나온 마지막 라떼가 끝나고 이번 주기까지 씻지 않은 채 20분이 지났다. 직전 주기의 `milk_line`이 Dirty이고 직전 주기의 `milk_dirty_ms`에 100 ms를 더한 값이 1200000 ms 이상이다 |
| `MilkTime` | `pre(milk_ms) + (ms(0) if pre(milk) == 'Froth' and pre(valve_milk) == 0 else ms(100))` | 직전 주기의 우유 단계에서 지금까지 지난 시간. 직전 주기의 `milk_ms`에 100 ms를 더한 값이다. 다만 직전 주기가 Froth인데 우유 밸브가 닫혀 있었으면 더하지 않는다 |
| `MoveReady` | `unit_goal != 0 and not BinPause` | 유닛을 보낼 때. 이번 주기의 `unit_goal`이 0이 아니고 `BinPause`가 아니다. 절전으로 기다리는 때와, 반대쪽으로 빼다가 끝에 닿아 모터가 멈춘 때도 든다 |
| `MoveTime` | `ms(0) if pre(unit_paused) == 1 else pre(move_ms) + ms(100)` | 유닛의 직전 동작에서 지금까지 지난 시간. 직전 주기의 `move_ms`에 100 ms를 더한 값이고, 직전 주기에 멈춰 있었으면(`unit_paused`가 1. 절전으로 기다린 때도 든다) 0 ms이다 |
| `MoveWait` | `MoveReady and HeaterRecent and pre(unit_motor) == 0` | 유닛 모터가 절전으로 기다림. `MoveReady`이고 `HeaterRecent`이며 직전 주기에 유닛 모터가 멈춰 있었다. 이미 돌던 모터는 기다리지 않는다 |
| `OffCooling` | `not WorkStop and boiler_temp_dc > 950 and ((pre(rinse) == 'OffCool' and not PowerPress) or (OffRequest and RinseNeeded and (pre(service_state) != 0 or pre(latte_active) == 1)))` | 끄기 전 식히기. `WorkStop`이 아니고 보일러가 95.0℃를 넘으며, 직전 주기의 `rinse`가 OffCool이고 `PowerPress`가 아니거나, 온수, 스팀, 식히는 중이거나 라떼를 만들던 중에 `OffRequest`가 일어났고 `RinseNeeded`이다 |
| `OffRequest` | `(pre(machine_state) in {1, 2} and (PowerPress or AutoOff)) or (CupDone and (pre(off_pending) == 1 or PowerPress)) or (pre(service_state) != 0 and pre(rinse) != 'OffCool' and (PowerPress or AutoOff)) or (pre(rinse) == 'StartRinse' and PowerPress) or (pre(milk) == 'Wash' and PowerPress)` | 끄기 시작. 예열 중이나 준비였는데 `PowerPress`이거나 `AutoOff`이다, 또는 `CupDone`이고 직전 주기의 `off_pending`이 1이거나 `PowerPress`이다, 또는 온수, 스팀, 식히는 중(끄려고 식히는 OffCool은 뺀다)에 `PowerPress`이거나 `AutoOff`이다, 또는 켤 때 헹구는 중(StartRinse)이나 우유 세척 중에 `PowerPress`이다 |
| `OffTimeout` | `pre(rinse) == 'OffWait' and pre(rinse_ms) + ms(100) >= ms(60000) and not RinseOk` | 끄기 전 기다림 끝. 직전 주기의 `rinse`가 OffWait였고 기다린 지 60초가 되었는데 이번 주기에도 `RinseOk`가 아니다 |
| `OffTurn` | `not WorkStop and not OffCooling and ((pre(rinse) in {'OffCool', 'OffWait'} and not PowerPress) or (OffRequest and RinseNeeded))` | 끄기 전 헹굴 차례. `WorkStop`과 `OffCooling`이 모두 아니고, 직전 주기의 `rinse`가 OffCool 또는 OffWait이고 `PowerPress`가 아니거나, `OffRequest`가 일어났고 `RinseNeeded`이다 |
| `OrderPress` | `EspressoOrder or AmericanoOrder or LatteOrder or HotWaterOrder or SteamOrder or WashOrder or DescaleOrder` | 이번 주기에 시작하는 주문(예약의 차례도 든다). `EspressoOrder`, `AmericanoOrder`, `LatteOrder`, `HotWaterOrder`, `SteamOrder`, `WashOrder`, `DescaleOrder` 가운데 하나라도 일어났다 |
| `OverHot` | `boiler_temp_dc > 1450 and boiler_temp_dc <= 1600` | 과열. 보일러 온도 측정값이 145.0℃를 넘고 160.0℃ 이하이다 |
| `OwedRinse` | `pre(rinse_owed) == 1 and pre(rinse) == 'NoRinse' and fault_code == 0 and pre(machine_state) in {1, 2} and not PowerPress and not AutoOff and not WorkStop and not ReleaseHot and not DescalePending and not WaterLow and not TrayBad and grounds_present == 1` | 건너뛴 헹굼을 할 차례. 직전 주기의 `rinse_owed`가 1이고 `rinse`가 NoRinse였으며, 이번 주기의 `fault_code`가 0이며, 직전 주기에 예열 중이나 준비였고, `PowerPress`와 `AutoOff`와 `WorkStop`과 `ReleaseHot`과 `DescalePending`이 모두 아니고, `WaterLow`와 `TrayBad`가 모두 아니며 찌꺼기통이 끼워져 있다 |
| `PourDone` | `pre(pour) == 'Pour' and ((pre(valve_hot_water) == 1 and pre(pour_dml) + flow_dml >= (2400 if pre(two_cup) == 1 else 1200)) or (pre(valve_hot_water) == 1 and pre(pour_ms) + ms(100) >= (ms(240000) if pre(two_cup) == 1 else ms(120000))))` | 아메리카노 온수 끝. 직전 주기의 `pour`가 Pour였고 다음 중 하나이다. 직전 주기에 온수 밸브가 열려 있었고 이번 주기의 유량을 더한 온수가 1잔이면 120.0mL, 2잔이면 240.0mL 이상이다. 직전 주기에 온수 밸브가 열려 있었고 온수를 내보낸 시간이 1잔이면 120초, 2잔이면 240초가 되었다 |
| `PowerPress` | `btn_power == 1 and pre(power_seen) == 0` | 전원 버튼 누름. 직전 주기에 안 눌려 있던 전원 버튼이 이번 주기에 눌려 있다 |
| `QueueAdd` | `(EspressoValid or AmericanoValid or LatteValid) and pre(queue2) == 'Empty' and not QueueClear and ((pre(phase) != 'Idle' and pre(off_pending) == 0 and not LatteCooling) or (QueueOn and pre(machine_state) == 2))` | 예약을 받음. `EspressoValid`, `AmericanoValid`, `LatteValid` 가운데 하나라도 맞고 예약이 두 건이 아니며(직전 주기의 `queue2`가 Empty) `QueueClear`가 아니고, 다음 중 하나이다. 직전 주기에 커피를 만들고 있었고(`phase`가 Idle이 아님) 꺼질 예정이 아니었으며(직전 주기의 `off_pending`이 0) `LatteCooling`이 아니다. `QueueOn`이고 직전 주기에 준비였다 |
| `QueueBlocked` | `WaterLow or TrayBad or GroundsBad or QueueHeadShort` | 예약이 물이나 통 때문에 막힘. `WaterLow`, `TrayBad`, `GroundsBad`, `QueueHeadShort` 가운데 하나라도 맞다 |
| `QueueClear` | `CancelPress or PowerPress or AutoOff or QueueExpire or machine_state == 0` | 예약을 모두 지움. `CancelPress`, `PowerPress`, `AutoOff`, `QueueExpire` 가운데 하나라도 맞거나 이번 주기의 `machine_state`가 0(꺼짐)이다 |
| `QueueDrop` | `QueueTurn and pre(queue1) == 'Latte' and (milk_present == 0 or CleanDue)` | 만들 수 없는 라떼 예약을 지움. `QueueTurn`이고 직전 주기의 `queue1`이 Latte인데, 이번 주기에 우유통이 빠져 있거나 `CleanDue`이다 |
| `QueueExpire` | `QueueStuck and pre(queue_wait_ms) >= ms(180000)` | 막힌 예약의 시간 초과. `QueueStuck`이고 기다리기 시작한 지 180초가 지났다(직전 주기의 `queue_wait_ms`가 180000 ms 이상) |
| `QueueFirst` | `QueueAdd and (not QueueOn or ((QueueGo or QueueDrop) and pre(queue2) == 'Empty'))` | 새 예약이 첫째가 됨. `QueueAdd`이고, 예약이 없었거나(`QueueOn`이 아님) 하나뿐이던 예약이 이번 주기에 시작되거나 지워진다(`QueueGo`이거나 `QueueDrop`) |
| `QueueGo` | `QueueTurn and not QueueDrop and not QueueBlocked and not CancelPress and not PowerPress and not SafetyStop and pre(rinse_owed) == 0 and pre(queue_wait_ms) == ms(0)` | 예약된 음료를 시작함. `QueueTurn`이고 `QueueDrop`, `QueueBlocked`, `CancelPress`, `PowerPress`, `SafetyStop`이 모두 아니며 건너뛴 켤 때 헹굼이 남아 있지 않고(직전 주기의 `rinse_owed`가 0) 직전 주기에 막혀 기다리던 중이 아니다(직전 주기의 `queue_wait_ms`가 0). 막혔던 것이 풀린 주기에는 시작하지 않고 5초를 다시 센다 |
| `QueueHeadShort` | `pre(queue1) == 'Americano' and tank_present == 1 and tank_level_ml >= 100 and tank_level_ml < (320 if pre(queue1_two) == 1 else 160)` | 먼저 만들 예약이 아메리카노인데 물이 모자람. 직전 주기의 `queue1`이 Americano이고, 이번 주기에 물통이 끼워져 있고 남은 물이 100mL 이상이지만 1잔(직전 주기의 `queue1_two`가 0)이면 160mL, 2잔이면 320mL보다 적다 |
| `QueueLock` | `QueueOn and fault_code == 0 and not QueueStuck` | 예약 때문에 다른 버튼을 듣지 않는 때. `QueueOn`이고 이번 주기의 `fault_code`가 0이며 `QueueStuck`이 아니다. 5초를 기다리는 중과 라떼 뒤에 식히는 중이 든다 |
| `QueueNewStrength` | `strength if strength in {1, 2, 3} else 2` | 새로 예약할 음료의 농도. 이번 주기의 `strength`가 1, 2, 3이면 그 값, 아니면 2이다 |
| `QueueOk` | `implies(queue2 != 'Empty', queue1 != 'Empty') and queue_count == (1 if queue1 != 'Empty' else 0) + (1 if queue2 != 'Empty' else 0) and implies(phase != 'Idle', queue_wait_ms == ms(0) and queue_ms == ms(0))` | 예약 값의 앞뒤가 맞음. 둘째 예약은 첫째 예약이 있을 때만 있고, `queue_count`는 두 예약 가운데 Empty가 아닌 것의 수이며, 커피를 만드는 동안(`phase`가 Idle이 아님) `queue_wait_ms`와 `queue_ms`는 0이다 |
| `QueueOn` | `pre(queue1) != 'Empty'` | 예약이 있음. 직전 주기의 `queue1`이 Empty가 아니다 |
| `QueueShort` | `QueueStuck and QueueHeadShort and queue1 != 'Empty'` | 예약한 아메리카노가 물을 기다림. `QueueStuck`이고 `QueueHeadShort`이며 이번 주기의 `queue1`이 Empty가 아니다 |
| `QueueStuck` | `QueueOn and fault_code == 0 and QueueBlocked and (QueueTurn or pre(queue_wait_ms) > ms(0))` | 막힌 예약이 기다리는 중. `QueueOn`이고 이번 주기의 `fault_code`가 0이며 `QueueBlocked`이고, `QueueTurn`이거나 이미 기다리던 중이다(직전 주기의 `queue_wait_ms`가 0보다 큼). 기다리기 시작한 뒤 온수나 스팀을 쓰는 동안도 든다 |
| `QueueTurn` | `QueueOn and pre(machine_state) == 2 and pre(fault_code) == 0 and fault_code == 0 and pre(queue_ms) + ms(100) >= ms(5000)` | 예약의 차례. `QueueOn`이고 직전 주기에 준비였으며 직전 주기와 이번 주기의 `fault_code`가 모두 0이고, 직전 주기의 `queue_ms`에 100 ms를 더한 값이 5000 ms 이상이다 |
| `QueueUse` | `pre(service_state) in {1, 2, 3, 4} or pre(milk) == 'Wash'` | 온수, 스팀, 우유 세척을 쓰던 중. 직전 주기의 `service_state`가 1, 2, 3, 4 중 하나이거나 직전 주기의 `milk`가 Wash이다. 식히는 중은 들지 않는다 |
| `ReleaseHot` | `pre(machine_state) == 1 and pre(fault_code) in {1, 2, 3} and not WorkStop and not DescalePending and boiler_temp_dc > 950` | 고장을 해제했는데 뜨거움. 직전 주기에 고장 번호 1, 2, 3으로 멈춰 있었는데(`machine_state` 1) 이번 주기에 `WorkStop`과 `DescalePending`이 모두 아니고 보일러가 95.0℃를 넘는다 |
| `RinseDone` | `pre(rinse) in {'StartRinse', 'OffRinse'} and (pre(rinse_dml) + flow_dml >= 300 or tank_present == 0 or tray_present == 0 or unit_at_home == 0 or pre(rinse_ms) + ms(100) >= ms(60000))` | 헹굼 끝. 직전 주기에 헹구는 중이었고(StartRinse 또는 OffRinse), 이번 주기의 유량을 더한 물이 30.0mL 이상이거나, 물통이나 물받이가 빠져 있거나, 유닛이 원위치에 없거나, 헹군 지 60초가 되었다 |
| `RinseNeeded` | `pre(coffee_made) == 1 and pre(bean_ms) == 0` | 끌 때 헹굼 필요. 직전 주기의 `coffee_made`가 1이고 유닛에 남은 원두가 없다(직전 주기의 `bean_ms`가 0) |
| `RinseOk` | `not WaterLow and not TrayBad and unit_at_home == 1` | 헹굴 수 있음. 이번 주기에 `WaterLow`와 `TrayBad`가 모두 아니고 유닛이 원위치에 있다. 찌꺼기통은 관계없다 |
| `RinseSkip` | `StartHeated and fault_code == 4 and unit_at_home == 0` | 유닛 걸림으로 켤 때 헹굼 생략. `StartHeated`인데 이번 주기의 `fault_code`가 4이고 유닛이 원위치에 없다 |
| `RinseStay` | `pre(rinse) in {'StartRinse', 'OffRinse'} and not WorkStop and not RinseDone and not (pre(rinse) == 'StartRinse' and PowerPress)` | 헹굼 계속. 직전 주기에 헹구는 중이었고(StartRinse 또는 OffRinse) `WorkStop`과 `RinseDone`이 모두 아니며, StartRinse이면 `PowerPress`도 아니다 |
| `SafetyStop` | `SwitchFault or HeatFail` | 안전 정지 조건. 스위치 이상이나 가열 이상 가운데 하나라도 맞다. 고장 번호 없이 꺼진다 |
| `SameMove` | `unit_goal != 0 and unit_goal == pre(unit_goal)` | 같은 위치로 계속 보내는 중. 이번 주기의 `unit_goal`이 0이 아니고 직전 주기와 같다 |
| `SensorBad` | `boiler_temp_dc <= 0 or boiler_temp_dc > 1600` | 온도 센서 이상. 보일러 온도 측정값이 0.0℃ 이하이거나 160.0℃를 넘는다 |
| `ServiceDone` | `HotWaterDone or (SteamEnd and boiler_temp_dc <= 950) or (pre(service_state) == 5 and not (pre(rinse) in {'OffCool', 'StartCool'}) and not SteamAgain and boiler_temp_dc <= 950)` | 온수와 스팀 기능이 모두 끝남. 온수가 끝났거나, 스팀이 끝났는데 95.0℃ 이하이거나, 식히는 중(헹구기 전에 식히는 OffCool과 StartCool은 뺀다)에 `SteamAgain`이 아니고 95.0℃ 이하가 되었다 |
| `StartCooling` | `not WorkStop and boiler_temp_dc > 950 and ((not PowerPress and (pre(rinse) == 'StartCool' or (ReleaseHot and pre(bean_ms) == 0 and pre(rinse) in {'Due', 'StartWait'}))) or DescaleRinse)` | 켤 때 헹구기 전 식히기. `WorkStop`이 아니고 보일러가 95.0℃를 넘으며, `DescaleRinse`이거나, `PowerPress`가 아니고 직전 주기의 `rinse`가 StartCool이거나, `PowerPress`가 아니고 `ReleaseHot`인데 직전 주기의 `bean_ms`가 0이고 직전 주기의 `rinse`가 Due나 StartWait이다 |
| `StartDue` | `not SafetyStop and not FaultOff and ((PowerPress and pre(machine_state) == 0 and not DescalePending and boiler_temp_dc < 600) or (not PowerPress and not AutoOff and pre(machine_state) == 1 and ((pre(rinse) == 'Due' and (boiler_temp_dc < 930 or HardFault)) or (pre(rinse) == 'StartWait' and (boiler_temp_dc < 880 or HardFault)))) or (not PowerPress and pre(rinse) == 'StartCool' and HardFault) or (DescaleRinse and boiler_temp_dc <= 950))` | 켤 때 헹굼 예정. `SafetyStop`과 `FaultOff`가 모두 아니고, 꺼짐에서 `DescalePending`이 아닌데 `PowerPress`가 일어난 주기에 보일러가 60.0℃ 미만이거나, 직전 주기에 예열 중이었고 `PowerPress`와 `AutoOff`가 모두 아니며 직전 주기의 `rinse`가 Due인데 93.0℃ 미만이거나 `HardFault`이거나, 직전 주기의 `rinse`가 StartWait인데 88.0℃ 미만이거나 `HardFault`이거나, `PowerPress`가 아니고 직전 주기의 `rinse`가 StartCool인데 `HardFault`이거나, `DescaleRinse`인데 보일러가 95.0℃ 이하이다 |
| `StartHeated` | `not PowerPress and not AutoOff and not WorkStop and not ReleaseHot and ((pre(machine_state) == 1 and ((pre(rinse) == 'Due' and pre(bean_ms) == 0 and boiler_temp_dc >= 930) or (pre(rinse) == 'StartWait' and boiler_temp_dc >= 880))) or (pre(rinse) == 'StartCool' and boiler_temp_dc <= 950))` | 켤 때 헹굴 차례. `PowerPress`와 `AutoOff`와 `WorkStop`과 `ReleaseHot`이 모두 아니며, 직전 주기에 예열 중이었고 직전 주기의 `rinse`가 Due이고 직전 주기의 `bean_ms`가 0이고 보일러가 93.0℃ 이상이거나, 직전 주기에 예열 중이었고 직전 주기의 `rinse`가 StartWait이고 보일러가 88.0℃ 이상이거나, 직전 주기의 `rinse`가 StartCool이고 보일러가 95.0℃ 이하이다 |
| `StateOk` | `iff(phase != 'Idle', machine_state == 3 and service_state == 0 and rinse == 'NoRinse' and milk != 'Wash' and descale == 'NoDescale') and implies(phase in {'Idle', 'WaitHome'}, cup_ground == 0) and implies(phase == 'Grind', grind_ms >= ms(5000) and implies(cup_ground == 1, bean_ms < grind_ms + ms(100))) and pump_off_ms >= min(bean_ms, ms(2000)) and implies(pour == 'Wait', drink_type == 2 and phase in {'WaitHome', 'Grind', 'Press', 'Brew', 'Rest'}) and implies(pour == 'Pour', drink_type == 2 and phase == 'Return') and implies(rinse in {'Due', 'StartWait'}, machine_state == 1) and implies(rinse in {'StartRinse', 'OffWait', 'OffRinse'}, machine_state == 3 and service_state == 0) and implies(rinse in {'OffCool', 'StartCool'}, service_state == 5) and implies(rinse != 'NoRinse' and rinse != 'Due', bean_ms == 0) and implies(rinse in {'Due', 'StartCool', 'StartWait', 'StartRinse'}, coffee_made == 0) and implies(machine_state == 2 or phase != 'Idle' or coffee_made == 1, ready_seen == 1) and implies(fault_code != 0, phase == 'Idle') and implies(HardFault, machine_state in {0, 1}) and implies(return_wait == 1, machine_state != 0 and machine_state != 2 and phase == 'Idle' and ready_seen == 1 and fault_code != 4 and unit_at_home == 0) and implies(rinse_owed == 1, machine_state != 0 and phase == 'Idle' and rinse == 'NoRinse' and bean_ms == 0 and coffee_made == 0 and return_wait == 0) and implies(unit_goal == 1, phase == 'Press') and implies(unit_back == 1, unit_goal != 0 and unit_tries >= 1) and implies(unit_goal == 0, unit_tries == 0) and implies(off_pending == 1, phase != 'Idle') and implies(pump_on == 0, dry_ms == ms(0)) and implies(unit_back == 1, move_ms < ms(1000)) and implies(latte_active == 1, phase != 'Idle' and drink_type == 0) and implies(milk == 'MilkWait', latte_active == 1 and phase in {'WaitHome', 'Grind', 'Press', 'Brew', 'Rest'}) and implies(milk in {'MilkHeat', 'Froth', 'MilkGap'}, latte_active == 1 and phase == 'Return' and pour == 'NoPour') and implies(milk == 'Wash', machine_state == 3 and service_state == 0 and rinse == 'NoRinse' and phase == 'Idle') and implies(idle_cool == 1, service_state == 5 and rinse == 'NoRinse') and implies(milk_line == 'InUse', latte_active == 1) and implies(descale != 'NoDescale', phase == 'Idle' and service_state == 0 and rinse == 'NoRinse' and milk == 'NoMilk' and return_wait == 0 and (machine_state in {0, 3} or (machine_state == 1 and HardFault))) and implies(descale == 'NewWater' and machine_state == 3, descale_ms < ms(1800000)) and implies(descale in {'Dose', 'Flush'} and valve_hot_water == 1, descale_dml < (1000 if descale == 'Dose' else 3000)) and implies(descale_swap == 1, descale == 'NewWater') and implies(descale_rinse == 1, descale != 'NoDescale' and machine_state != 0 and coffee_made == 0 and bean_ms == 0)` | 내부 값의 앞뒤가 맞음. 커피 단계가 Idle이 아닌 것과 커피를 만드는 중(`machine_state` 3, `service_state` 0, `rinse` NoRinse이고 우유 세척이 아님)인 것이 같고, Idle과 WaitHome에서는 `cup_ground`가 0이고, Grind에서는 `grind_ms`가 5000 ms 이상이며 이번 음료에서 원두를 갈았으면 `bean_ms`가 `grind_ms`보다 100 ms 이상 크지 않고, `pump_off_ms`는 `bean_ms`와 2000 ms 중 작은 값 이상이고, 온수를 기다리는 중이면 아메리카노의 WaitHome부터 Rest까지이고, 내보내는 중이면 아메리카노의 Return이다. `rinse`가 Due나 StartWait이면 예열 중이고, StartRinse, OffWait, OffRinse이면 `machine_state`는 3, `service_state`는 0이며, OffCool이나 StartCool이면 식히는 중이다. `rinse`가 NoRinse와 Due가 아니면 유닛에 남은 원두가 없고, Due, StartCool, StartWait, StartRinse이면 켠 뒤로 커피를 뽑은 적이 없다. 준비이거나 커피를 만드는 중이거나 커피를 뽑았으면 `ready_seen`이 1이다. 고장이면 커피 단계가 Idle이고, `HardFault`이면 꺼짐이나 예열 중이다. `return_wait`이 1이면 켜져 있고 준비가 아니며, 커피 단계가 Idle이고 준비가 된 적이 있고 유닛 걸림이 아니고 유닛이 원위치에 없다. `rinse_owed`가 1이면 켜져 있고 커피 단계가 Idle, `rinse`가 NoRinse이고 유닛에 남은 원두가 없으며 켠 뒤로 커피를 뽑지 않았고 `return_wait`이 0이다. 유닛의 목표가 압착 위치이면 Press이고, 빼는 중이면 목표가 있고 뺀 횟수가 1 이상이며 `move_ms`가 1000 ms 미만이고, 목표가 없으면 뺀 횟수가 0이다. 꺼질 예정(`off_pending` 1)이면 커피를 만드는 중이다. 펌프가 멈춰 있으면 `dry_ms`가 0이다. 라떼를 만드는 중이면 커피 단계가 Idle이 아니고 `drink_type`이 0이며, `milk`가 MilkWait이면 라떼의 WaitHome부터 Rest까지이고, MilkHeat, Froth, MilkGap이면 라떼의 Return이고 아메리카노 온수가 없다. 우유 세척 중이면 동작 중이고 온수, 스팀, 헹굼, 커피가 모두 아니다. `idle_cool`이 1이면 식히는 중이고 `rinse`가 NoRinse이다. `milk_line`이 InUse이면 라떼를 만드는 중이다. `descale`이 NoDescale이 아니면 커피를 만드는 중이 아니고(앞의 커피를 만드는 중에서도 뺀다) 커피 단계는 Idle, `service_state`는 0, `rinse`는 NoRinse, `milk`는 NoMilk, `return_wait`은 0이며, 기기는 꺼짐이나 동작 중이거나 `HardFault`인 예열 중이다. 켜진 채 새 물을 기다리는 중이면 기다린 시간은 30분 미만이고, 석회 제거 물이 나오는 동안 내보낸 양은 Dose이면 100.0mL, Flush이면 300.0mL 미만이며, `descale_swap`이 1이면 새 물을 기다리는 중이다. `descale_rinse`가 1이면 석회 제거가 덜 끝난 채 켜져 있고 켠 뒤로 커피를 뽑지 않았으며 유닛에 남은 원두가 없다 |
| `SteamAgain` | `pre(service_state) == 5 and not (pre(rinse) in {'OffCool', 'StartCool'}) and SteamOrder` | 식히는 중 다시 데우기. 직전 주기에 식히는 중이었고(헹구기 전에 식히는 OffCool과 StartCool은 뺀다) `SteamOrder`이다 |
| `SteamEnd` | `(pre(service_state) == 2 and (SteamPress or pre(service_ms) + ms(100) >= ms(300000))) or (pre(service_state) == 3 and pre(service_ms) + ms(100) >= ms(180000) and not SteamPress) or (pre(service_state) == 4 and (SteamPress or pre(service_ms) + ms(100) >= ms(120000)))` | 스팀 끝. 데우는 중에 스팀 버튼을 새로 눌렀거나 데운 지 300초가 되었다, 또는 스팀 준비가 된 지 180초가 되었고 이번 주기에 스팀 버튼을 새로 누르지 않았다, 또는 분출 중에 스팀 버튼을 새로 눌렀거나 분출한 지 120초가 되었다 |
| `SteamOrder` | `SteamPress and not QueueLock` | 받는 스팀 시작 버튼. `SteamPress`가 일어났고 `QueueLock`이 아니다 |
| `SteamPress` | `btn_steam == 1 and pre(steam_seen) == 0` | 스팀 버튼 누름. 직전 주기에 안 눌려 있던 스팀 버튼이 이번 주기에 눌려 있다 |
| `StepDone` | `(pre(phase) == 'WaitHome' and unit_at_home == 1) or (pre(phase) == 'Grind' and pre(bean_ms) >= pre(grind_ms)) or (pre(phase) == 'Press' and unit_at_press == 1) or (pre(phase) == 'Brew' and (BrewFull or BrewFail)) or (pre(phase) == 'Rest' and StepTime >= ms(2000)) or (pre(phase) in {'WaitHome', 'Grind', 'Press', 'Brew'} and tank_present == 0)` | 단계가 끝나는 조건. 직전 주기의 단계에 따라 BREW-006부터 BREW-010, SAFE-004, SAFE-005, SUP-009, SUP-010 가운데 하나의 조건이 맞는다 |
| `StepTime` | `pre(phase_ms) + (ms(0) if (pre(phase) == 'Grind' and pre(grinder_on) == 0) or (pre(phase) == 'Brew' and pre(valve_brew) == 0) else ms(100))` | 직전 주기의 단계에서 지금까지 지난 시간. 직전 주기의 `phase_ms`에 100 ms를 더한 값이다. 다만 직전 주기가 Grind인데 그라인더가 멈춰 있었거나 Brew인데 추출 밸브가 닫혀 있었으면 더하지 않는다 |
| `SwitchFault` | `unit_at_home == 1 and unit_at_press == 1` | 스위치 이상. 원위치 스위치와 압착 위치 스위치가 이번 주기에 모두 1이다 |
| `TrayBad` | `tray_present == 0 or tray_full == 1` | 물받이 문제. 이번 주기에 물받이가 빠져 있거나 가득 찼다 |
| `UnitJam` | `pre(unit_back) == 0 and pre(unit_tries) == 2 and pre(unit_paused) == 0 and pre(move_ms) + ms(100) >= ms(8000) and ((pre(unit_goal) == 1 and unit_at_press == 0) or (pre(unit_goal) == 2 and unit_at_home == 0))` | 유닛 걸림. 반대쪽으로 두 번 뺀 뒤 목표 쪽으로 다시 보낸 지 8초가 되었는데 가려던 위치의 스위치가 이번 주기에도 0이다 |
| `UnwashedPause` | `power_save_sw == 1 and phase == 'Return' and milk == 'NoMilk' and BrewHold` | 절전인 라떼가 우유를 다 낸 뒤 통이 빠져 멈춘 때. 이번 주기의 `power_save_sw`가 1이고 `phase`가 Return이며 `milk`가 NoMilk이고 `BrewHold`이다 |
| `WashCut` | `pre(milk) == 'Wash' and not WashDone and (tank_present == 0 or tray_present == 0)` | 우유 세척 끊김. 직전 주기에 세척 중이었고 `WashDone`이 아닌데 물통이나 물받이가 빠져 있다 |
| `WashDone` | `pre(milk) == 'Wash' and pre(milk_ms) + ms(100) >= ms(15000)` | 우유 세척 끝. 직전 주기에 세척 중이었고 세척을 시작한 지 15초가 되었다 |
| `WashOrder` | `WashPress and not WaterLow and not TrayBad` | 받는 우유 세척 요청. `WashPress`가 일어났고 `WaterLow`와 `TrayBad`가 모두 아니다. 찌꺼기통, 유닛 걸림, 우유통, 세척 표시는 관계없다 |
| `WashPress` | `btn_milk_clean == 1 and pre(milk_clean_seen) == 0 and not QueueLock` | 받는 우유 세척 버튼 누름. 직전 주기에 안 눌려 있던 우유 세척 버튼이 이번 주기에 눌려 있고 `QueueLock`이 아니다 |
| `WashStart` | `not PowerPress and not WorkStop and not WaterLow and not TrayBad and ((pre(machine_state) == 2 and WashPress and not EspressoOrder and not AmericanoOrder and not LatteOrder and not HotWaterOrder and not SteamOrder and not OwedRinse) or (pre(service_state) == 5 and pre(rinse) == 'NoRinse' and (pre(wash_wait) == 1 or WashPress) and not SteamAgain and not AutoOff and boiler_temp_dc <= 950))` | 우유 세척 시작. `PowerPress`, `WorkStop`, `WaterLow`, `TrayBad`가 모두 아니고 다음 중 하나이다. 직전 주기에 준비였고 `WashPress`가 일어났으며 `EspressoOrder`, `AmericanoOrder`, `LatteOrder`, `HotWaterOrder`, `SteamOrder`, `OwedRinse`가 모두 아니다. 직전 주기에 식히는 중이었고(`rinse`는 NoRinse) 직전 주기의 `wash_wait`이 1이거나 `WashPress`가 일어났으며 `SteamAgain`과 `AutoOff`가 아니고 보일러가 95.0℃ 이하이다 |
| `WashStay` | `pre(milk) == 'Wash' and not WashDone and not WashCut and not PowerPress and not WorkStop` | 우유 세척 계속. 직전 주기에 세척 중이었고 `WashDone`, `WashCut`, `PowerPress`, `WorkStop`이 모두 아니다 |
| `WaterLow` | `tank_present == 0 or tank_level_ml < 100` | 물 부족. 이번 주기에 물통이 빠져 있거나 남은 물이 100mL 미만이다 |
| `WaterSwapped` | `pre(descale) == 'NewWater' and pre(descale_swap) == 1 and not WaterLow and not TrayBad` | 새 물로 바꿈. 직전 주기의 `descale`이 NewWater이고 그 단계에서 물통이 빠진 적이 있으며(직전 주기의 `descale_swap`이 1), 이번 주기에 물통이 끼워져 있고 물이 100mL 이상이며(`WaterLow`가 아님) `TrayBad`가 아니다 |
| `WorkStop` | `SafetyStop or HardFault or FaultOff` | 하던 일 중단. `SafetyStop`, `HardFault`, `FaultOff` 가운데 하나라도 맞다. 유닛 걸림(고장 번호 4)만 난 것은 들지 않는다 |

## 용어

| 용어 | 뜻 |
|---|---|
| ctrl_init | `controller.h`의 함수. 전원이 들어올 때 한 번 불린다 |
| ctrl_step | `controller.h`의 함수. 100ms마다 한 번 불린다 |
| in | `ctrl_step`이 받는 입력 구조체 `ctrl_in_t` |
| out | `ctrl_step`이 쓰는 출력 구조체 `ctrl_out_t` |
| 주기 | `ctrl_step` 호출 한 번. 100ms이다 |
