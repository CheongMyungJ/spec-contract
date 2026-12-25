/* gen_checks.py가 만든 파일입니다. 직접 고치지 마세요. */
#define D_CancelPress ((n.btn_cancel == 1) && (p.cancel_seen == 0))
#define D_EspressoValid (D_EspressoPress && (!D_WaterLow) && (!D_TrayBad) && (!D_GroundsBad) && (n.fault_code == 0))
#define D_AmericanoValid (D_AmericanoPress && (!D_WaterLow) && (!D_AmericanoShort) && (!D_TrayBad) && (!D_GroundsBad) && (n.fault_code == 0))
#define D_LatteValid (D_LattePress && (!D_WaterLow) && (!D_TrayBad) && (!D_GroundsBad) && (n.fault_code == 0) && (n.milk_present == 1) && (!D_CleanDue))
#define D_QueueOn (p.queue1 != 0)
#define D_QueueTurn (D_QueueOn && (p.machine_state == 2) && (p.fault_code == 0) && (n.fault_code == 0) && ((p.queue_ms + 100) >= 5000))
#define D_QueueHeadShort ((p.queue1 == 2) && (n.tank_present == 1) && (n.tank_level_ml >= 100) && (n.tank_level_ml < ((p.queue1_two == 1) ? 320 : 160)))
#define D_QueueBlocked (D_WaterLow || D_TrayBad || D_GroundsBad || D_QueueHeadShort)
#define D_QueueStuck (D_QueueOn && (n.fault_code == 0) && D_QueueBlocked && (D_QueueTurn || (p.queue_wait_ms > 0)))
#define D_QueueExpire (D_QueueStuck && (p.queue_wait_ms >= 180000))
#define D_QueueDrop (D_QueueTurn && (p.queue1 == 3) && ((n.milk_present == 0) || D_CleanDue))
#define D_QueueGo (D_QueueTurn && (!D_QueueDrop) && (!D_QueueBlocked) && (!D_CancelPress) && (!D_PowerPress) && (!D_SafetyStop) && (p.rinse_owed == 0) && ((p.queue_wait_ms == 0) || (n.bin_ok_ms >= 5000)))
#define D_QueueLock (D_QueueOn && (n.fault_code == 0) && (!D_QueueStuck))
#define D_QueueClear (D_CancelPress || D_PowerPress || D_AutoOff || D_QueueExpire || (n.machine_state == 0))
#define D_QueueAdd ((D_EspressoValid || D_AmericanoValid || D_LatteValid) && (p.queue2 == 0) && (!D_QueueClear) && (((p.phase != 0) && (p.off_pending == 0) && (!D_LatteCooling)) || (D_QueueOn && (p.machine_state == 2))))
#define D_QueueNewStrength ((n.strength == 1 || n.strength == 2 || n.strength == 3) ? n.strength : 2)
#define D_QueueFirst (D_QueueAdd && ((!D_QueueOn) || ((D_QueueGo || D_QueueDrop) && (p.queue2 == 0))))
#define D_QueueUse ((p.service_state == 1 || p.service_state == 2 || p.service_state == 3 || p.service_state == 4) || (p.milk == 5))
#define D_QueueOk ((!(n.queue2 != 0) || (n.queue1 != 0)) && (n.queue_count == (((n.queue1 != 0) ? 1 : 0) + ((n.queue2 != 0) ? 1 : 0))) && (!(n.phase != 0) || ((n.queue_wait_ms == 0) && (n.queue_ms == 0))))
#define D_QueueShort (D_QueueStuck && D_QueueHeadShort && (n.queue1 != 0))
#define D_CupStrength ((n.cup_strength != 0) ? n.cup_strength : n.strength)
#define D_SteamOrder (D_SteamPress && (!D_QueueLock))
#define D_DescalePending (p.descale != 0)
#define D_Descaling ((n.machine_state == 3) && (n.descale != 0))
#define D_DescaleOrder ((n.btn_descale == 1) && (p.descale_hold_ms == 3000) && (!D_WaterLow) && (!D_TrayBad) && (!D_QueueOn))
#define D_DescaleStart ((p.machine_state == 2) && D_DescaleOrder && (!D_EspressoOrder) && (!D_AmericanoOrder) && (!D_LatteOrder) && (!D_HotWaterOrder) && (!D_SteamOrder) && (!D_WashOrder) && (!D_PowerPress) && (!D_OwedRinse) && (!D_WorkStop))
#define D_DescaleAmount (p.descale_dml + (((p.descale == 1 || p.descale == 4) && (p.valve_hot_water == 1)) ? n.flow_dml : 0))
#define D_DescaleTime (p.descale_ms + ((((p.descale == 2 || p.descale == 3) && (p.machine_state == 3)) || ((p.descale == 4) && (p.valve_hot_water == 1))) ? 100 : 0))
#define D_WaterSwapped ((p.descale == 3) && (p.descale_swap == 1) && (!D_WaterLow) && (!D_TrayBad))
#define D_DescaleIdleOff ((p.descale == 3) && (p.machine_state != 0) && (!D_WorkStop) && (!D_WaterSwapped) && (D_DescaleTime >= 1800000))
#define D_DescaleDone ((p.descale == 4) && (D_DescaleAmount >= 3000) && (!D_WorkStop) && ((p.machine_state != 0) || D_PowerPress))
#define D_DescaleGo (D_DescalePending && (!D_WorkStop) && (!D_DescaleDone) && (!D_DescaleIdleOff) && ((p.machine_state != 0) || D_PowerPress))
#define D_FlushTimeout ((p.descale == 4) && (D_DescaleTime >= 360000))
#define D_DescalePump (D_Descaling && (n.descale == 1 || n.descale == 4) && (n.tank_present == 1) && (!D_TrayBad) && ((n.tank_level_ml >= 100) || ((n.descale == 4) && (p.descale == 4) && ((p.valve_hot_water == 1) || (p.descale_dml > 0)))))
#define D_DescaleRinse (D_DescaleDone && ((p.descale_rinse == 1) || D_DescaleOwed))
#define D_DescaleOwed ((p.machine_state == 0) && D_PowerPress && D_DescalePending && (!D_SafetyStop) && (n.boiler_temp_dc < 600) && (p.bean_ms == 0))
#define D_GrindReady ((n.phase == 2) && (!D_BrewHold) && (p.bean_ms < n.grind_ms))
#define D_BinPause ((n.unit_goal != 0) && (((n.phase != 0) && D_BrewHold) || (n.unit_hold == 1)))
#define D_MoveReady ((n.unit_goal != 0) && (!D_BinPause))
#define D_HeaterRecent ((n.power_save_sw == 1) && (p.heater_off_ms < 1000))
#define D_GrindWait (D_GrindReady && D_HeaterRecent && (p.grinder_on == 0))
#define D_MoveWait (D_MoveReady && D_HeaterRecent && (p.unit_motor == 0))
#define D_HomeWait ((n.machine_state == 1 || n.machine_state == 2) && (n.fault_code == 0) && (n.unit_at_home == 0) && (n.unit_hold == 0) && (p.pump_off_ms < 2000))
#define D_HeatHold ((n.power_save_sw == 1) && (D_GrindReady || D_MoveReady || D_HomeWait))
#define D_UnwashedPause ((n.power_save_sw == 1) && (n.phase == 6) && (n.milk == 0) && D_BrewHold)
#define D_LatteKeep ((n.power_save_sw == 1) && (n.phase == 6) && (n.milk == 2 || n.milk == 3 || n.milk == 4) && (!((p.unit_goal == 2) && (p.unit_paused == 0))))
#define D_HeatGoal (D_Descaling ? 600 : (((n.service_state == 2 || n.service_state == 3 || n.service_state == 4) || (n.milk == 2 || n.milk == 3 || n.milk == 4)) ? 1300 : 930))
#define D_HeatFloor (D_Descaling ? 580 : (((n.service_state == 2) || (n.milk == 2) || (p.machine_state == 0) || (p.fault_code == 1 || p.fault_code == 2 || p.fault_code == 3) || D_DescaleDone) ? D_HeatGoal : (D_HeatGoal - 10)))
#define D_PowerPress ((n.btn_power == 1) && (p.power_seen == 0))
#define D_EspressoPress ((n.btn_espresso == 1) && (p.espresso_seen == 0))
#define D_HotWaterPress ((n.btn_hot_water == 1) && (p.hot_water_seen == 0))
#define D_SteamPress ((n.btn_steam == 1) && (p.steam_seen == 0))
#define D_AmericanoPress ((n.btn_americano == 1) && (p.americano_seen == 0))
#define D_AmericanoShort (D_AmericanoPress && (n.tank_present == 1) && (n.tank_level_ml >= 100) && (n.tank_level_ml < ((n.two_cup_sw == 1) ? 320 : 160)))
#define D_AmericanoOrder ((D_AmericanoValid && (!D_QueueOn)) || (D_QueueGo && (p.queue1 == 2)))
#define D_LattePress ((n.btn_latte == 1) && (p.latte_seen == 0))
#define D_WashPress ((n.btn_milk_clean == 1) && (p.milk_clean_seen == 0) && (!D_QueueLock))
#define D_CleanDue ((p.milk_line == 2) && ((p.milk_dirty_ms + 100) >= 600000))
#define D_LatteOrder ((D_LatteValid && (!D_QueueOn)) || (D_QueueGo && (p.queue1 == 3)))
#define D_WashOrder (D_WashPress && (!D_WaterLow) && (!D_TrayBad))
#define D_WashStart ((!D_PowerPress) && (!D_WorkStop) && (!D_WaterLow) && (!D_TrayBad) && (((p.machine_state == 2) && D_WashPress && (!D_EspressoOrder) && (!D_AmericanoOrder) && (!D_LatteOrder) && (!D_HotWaterOrder) && (!D_SteamOrder) && (!D_OwedRinse)) || ((p.service_state == 5) && (p.rinse == 0) && ((p.wash_wait == 1) || D_WashPress) && (!D_SteamAgain) && (!D_AutoOff) && (n.boiler_temp_dc <= 950))))
#define D_WashDone ((p.milk == 5) && ((p.milk_ms + 100) >= 15000))
#define D_WashCut ((p.milk == 5) && (!D_WashDone) && ((n.tank_present == 0) || (n.tray_present == 0)))
#define D_WashStay ((p.milk == 5) && (!D_WashDone) && (!D_WashCut) && (!D_PowerPress) && (!D_WorkStop))
#define D_MilkTime (p.milk_ms + (((p.milk == 3) && (p.valve_milk == 0)) ? 0 : 100))
#define D_FrothDone ((p.milk == 3) && (D_MilkTime >= 20000))
#define D_MilkStale ((p.milk_line == 2) && ((p.milk_dirty_ms + 100) >= 1200000))
#define D_MilkEnd (((p.milk == 2 || p.milk == 3) && D_MilkStale) || ((p.milk == 2) && (D_MilkTime >= 300000) && (n.boiler_temp_dc < 1300)) || ((n.milk_present == 0) && ((p.milk == 3 || p.milk == 4) || ((p.milk == 2) && (n.boiler_temp_dc >= 1300)))) || (D_FrothDone && ((p.two_cup == 0) || (p.milk_count == 1))) || ((p.milk == 3) && (p.valve_milk == 0) && D_BrewHold && ((p.milk_halt_ms + 100) >= 180000)))
#define D_LatteCooling ((!D_WorkStop) && (p.latte_active == 1) && (n.boiler_temp_dc > 950) && (D_JamCancel || (D_CupDone && (p.off_pending == 0) && (!D_PowerPress))))
#define D_OrderPress (D_EspressoOrder || D_AmericanoOrder || D_LatteOrder || D_HotWaterOrder || D_SteamOrder || D_WashOrder || D_DescaleOrder)
#define D_WaterLow ((n.tank_present == 0) || (n.tank_level_ml < 100))
#define D_TrayBad ((n.tray_present == 0) || (n.tray_full == 1))
#define D_BinEmptied ((n.grounds_present == 1) && (p.grounds_out_ms >= 5000))
#define D_GroundsBad ((n.grounds_present == 0) || ((p.grounds_count >= 10) && (!D_BinEmptied)))
#define D_EspressoOrder ((D_EspressoValid && (!D_QueueOn)) || (D_QueueGo && (p.queue1 == 1)))
#define D_HotWaterOrder (D_HotWaterPress && (!D_WaterLow) && (!D_TrayBad) && (!D_QueueLock))
#define D_BrewHold ((n.tray_present == 0) || (n.grounds_present == 0))
#define D_StepTime (p.phase_ms + ((((p.phase == 2) && (p.grinder_on == 0)) || ((p.phase == 4) && (p.valve_brew == 0))) ? 0 : 100))
#define D_AckPress ((n.btn_ack == 1) && (p.ack_seen == 0))
#define D_FaultScan ((p.machine_state != 0) || (D_PowerPress && (!D_SafetyStop)))
#define D_SensorBad ((n.boiler_temp_dc <= 0) || (n.boiler_temp_dc > 1600))
#define D_OverHot ((n.boiler_temp_dc > 1450) && (n.boiler_temp_dc <= 1600))
#define D_FlowFail ((n.flow_dml == 0) && (p.pump_on == 1) && ((p.dry_ms + 100) >= 3000))
#define D_UnitJam ((p.unit_back == 0) && (p.unit_tries == 2) && (p.unit_paused == 0) && ((p.move_ms + 100) >= 8000) && (((p.unit_goal == 1) && (n.unit_at_press == 0)) || ((p.unit_goal == 2) && (n.unit_at_home == 0))))
#define D_FaultClear (D_AckPress && (((p.fault_code == 1) && (!D_SensorBad)) || ((p.fault_code == 2) && (n.boiler_temp_dc <= 1300)) || (p.fault_code == 3 || p.fault_code == 4)))
#define D_FaultKeep ((p.fault_code == 1 || p.fault_code == 2 || p.fault_code == 3) && (!D_FaultClear))
#define D_HardCause (D_FaultScan && (D_SensorBad || D_OverHot || D_FlowFail))
#define D_HardFault (n.fault_code == 1 || n.fault_code == 2 || n.fault_code == 3)
#define D_FaultOff ((p.machine_state != 0) && ((p.fault_code != 0) || (n.fault_code != 0)) && (D_PowerPress || D_AutoOff || (p.off_pending == 1) || (p.rinse == 5 || p.rinse == 6 || p.rinse == 7)))
#define D_WorkStop (D_SafetyStop || D_HardFault || D_FaultOff)
#define D_JamCancel ((p.phase != 0) && (n.fault_code == 4) && (!D_WorkStop))
#define D_ReleaseHot ((p.machine_state == 1) && (p.fault_code == 1 || p.fault_code == 2 || p.fault_code == 3) && (!D_WorkStop) && (!D_DescalePending) && (n.boiler_temp_dc > 950))
#define D_MoveTime ((p.unit_paused == 1) ? 0 : (p.move_ms + 100))
#define D_SameMove ((n.unit_goal != 0) && (n.unit_goal == p.unit_goal))
#define D_BackStart (D_SameMove && (p.unit_back == 0) && (p.unit_tries < 2) && (D_MoveTime >= 8000))
#define D_BackEnd (D_SameMove && (p.unit_back == 1) && (D_MoveTime >= 1000))
#define D_SwitchFault ((n.unit_at_home == 1) && (n.unit_at_press == 1))
#define D_HeatFail ((((p.service_state == 2) && ((p.service_ms + 100) >= 300000)) || ((p.milk == 2) && (D_MilkTime >= 300000))) && (n.boiler_temp_dc <= 950))
#define D_SafetyStop (D_SwitchFault || D_HeatFail)
#define D_BrewTarget ((p.two_cup == 1) ? 800 : 400)
#define D_BrewLimit ((p.two_cup == 1) ? 120000 : 60000)
#define D_BrewFull ((p.phase == 4) && (p.valve_brew == 1) && ((p.water_dml + n.flow_dml) >= D_BrewTarget))
#define D_BrewFail ((p.phase == 4) && (!D_BrewFull) && ((D_StepTime >= D_BrewLimit) || ((n.unit_at_press == 0) && (!D_BrewHold))))
#define D_PourDone ((p.pour == 2) && (((p.valve_hot_water == 1) && ((p.pour_dml + n.flow_dml) >= ((p.two_cup == 1) ? 2400 : 1200))) || ((p.valve_hot_water == 1) && ((p.pour_ms + 100) >= ((p.two_cup == 1) ? 240000 : 120000)))))
#define D_DrinkCancel ((n.tank_present == 0) && ((p.phase == 1 || p.phase == 2 || p.phase == 3 || p.phase == 4) || (p.pour != 0)))
#define D_CupDone ((p.phase == 6) && (n.unit_at_home == 1) && ((p.pour == 0) || D_PourDone || (n.tank_present == 0)) && ((p.milk == 0) || D_MilkEnd))
#define D_StepDone (((p.phase == 1) && (n.unit_at_home == 1)) || ((p.phase == 2) && (p.bean_ms >= p.grind_ms)) || ((p.phase == 3) && (n.unit_at_press == 1)) || ((p.phase == 4) && (D_BrewFull || D_BrewFail)) || ((p.phase == 5) && (D_StepTime >= 2000)) || ((p.phase == 1 || p.phase == 2 || p.phase == 3 || p.phase == 4) && (n.tank_present == 0)))
#define D_SteamAgain ((p.service_state == 5) && (!(p.rinse == 5 || p.rinse == 2)) && D_SteamOrder)
#define D_HotWaterDone ((p.service_state == 1) && (((p.hot_water_dml + n.flow_dml) >= 2000) || D_HotWaterPress || ((p.service_ms + 100) >= 120000) || (n.tank_present == 0) || (n.tray_present == 0)))
#define D_SteamEnd (((p.service_state == 2) && (D_SteamPress || ((p.service_ms + 100) >= 300000))) || ((p.service_state == 3) && ((p.service_ms + 100) >= 180000) && (!D_SteamPress)) || ((p.service_state == 4) && (D_SteamPress || ((p.service_ms + 100) >= 120000))))
#define D_ServiceDone (D_HotWaterDone || (D_SteamEnd && (n.boiler_temp_dc <= 950)) || ((p.service_state == 5) && (!(p.rinse == 5 || p.rinse == 2)) && (!D_SteamAgain) && (n.boiler_temp_dc <= 950)))
#define D_RinseOk ((!D_WaterLow) && (!D_TrayBad) && (n.unit_at_home == 1))
#define D_StartDue ((!D_SafetyStop) && (!D_FaultOff) && ((D_PowerPress && (p.machine_state == 0) && (!D_DescalePending) && (n.boiler_temp_dc < 600)) || ((!D_PowerPress) && (!D_AutoOff) && (p.machine_state == 1) && (((p.rinse == 1) && ((n.boiler_temp_dc < 930) || D_HardFault)) || ((p.rinse == 3) && ((n.boiler_temp_dc < 880) || D_HardFault)))) || ((!D_PowerPress) && (p.rinse == 2) && D_HardFault) || (D_DescaleRinse && (n.boiler_temp_dc <= 950))))
#define D_StartCooling ((!D_WorkStop) && (n.boiler_temp_dc > 950) && (((!D_PowerPress) && ((p.rinse == 2) || (D_ReleaseHot && (p.bean_ms == 0) && (p.rinse == 1 || p.rinse == 3)))) || D_DescaleRinse))
#define D_RinseStay ((p.rinse == 4 || p.rinse == 7) && (!D_WorkStop) && (!D_RinseDone) && (!((p.rinse == 4) && D_PowerPress)))
#define D_StartHeated ((!D_PowerPress) && (!D_AutoOff) && (!D_WorkStop) && (!D_ReleaseHot) && (((p.machine_state == 1) && (((p.rinse == 1) && (p.bean_ms == 0) && (n.boiler_temp_dc >= 930)) || ((p.rinse == 3) && (n.boiler_temp_dc >= 880)))) || ((p.rinse == 2) && (n.boiler_temp_dc <= 950))))
#define D_RinseSkip (D_StartHeated && (n.fault_code == 4) && (n.unit_at_home == 0))
#define D_OwedRinse ((p.rinse_owed == 1) && (p.rinse == 0) && (n.fault_code == 0) && (p.machine_state == 1 || p.machine_state == 2) && (!D_PowerPress) && (!D_AutoOff) && (!D_WorkStop) && (!D_ReleaseHot) && (!D_DescalePending) && (!D_WaterLow) && (!D_TrayBad) && (n.grounds_present == 1))
#define D_RinseDone ((p.rinse == 4 || p.rinse == 7) && (((p.rinse_dml + n.flow_dml) >= 300) || (n.tank_present == 0) || (n.tray_present == 0) || (n.unit_at_home == 0) || ((p.rinse_ms + 100) >= 60000)))
#define D_AutoOff (((p.machine_state == 1 || p.machine_state == 2) || (p.idle_cool == 1)) && (p.ready_seen == 1) && ((p.idle_ms + 100) >= 1800000) && (!((p.machine_state == 2) && D_OrderPress && (!D_HardFault))) && (!(D_SteamAgain && (!D_HardFault))))
#define D_OffRequest (((p.machine_state == 1 || p.machine_state == 2) && (D_PowerPress || D_AutoOff)) || (D_CupDone && ((p.off_pending == 1) || D_PowerPress)) || ((p.service_state != 0) && (p.rinse != 5) && (D_PowerPress || D_AutoOff)) || ((p.rinse == 4) && D_PowerPress) || ((p.milk == 5) && D_PowerPress))
#define D_RinseNeeded ((p.coffee_made == 1) && (p.bean_ms == 0))
#define D_OffCooling ((!D_WorkStop) && (n.boiler_temp_dc > 950) && (((p.rinse == 5) && (!D_PowerPress)) || (D_OffRequest && D_RinseNeeded && ((p.service_state != 0) || (p.latte_active == 1)))))
#define D_OffTurn ((!D_WorkStop) && (!D_OffCooling) && (((p.rinse == 5 || p.rinse == 6) && (!D_PowerPress)) || (D_OffRequest && D_RinseNeeded)))
#define D_OffTimeout ((p.rinse == 6) && ((p.rinse_ms + 100) >= 60000) && (!D_RinseOk))
#define D_StateOk ((!(n.phase != 0) == !((n.machine_state == 3) && (n.service_state == 0) && (n.rinse == 0) && (n.milk != 5) && (n.descale == 0))) && (!(n.phase == 0 || n.phase == 1) || (n.cup_ground == 0)) && (!(n.phase == 2) || ((n.grind_ms >= 5000) && (!(n.cup_ground == 1) || (n.bean_ms < (n.grind_ms + 100))))) && (n.pump_off_ms >= imin(n.bean_ms, 2000)) && (!(n.pour == 1) || ((n.drink_type == 2) && (n.phase == 1 || n.phase == 2 || n.phase == 3 || n.phase == 4 || n.phase == 5))) && (!(n.pour == 2) || ((n.drink_type == 2) && (n.phase == 6))) && (!(n.rinse == 1 || n.rinse == 3) || (n.machine_state == 1)) && (!(n.rinse == 4 || n.rinse == 6 || n.rinse == 7) || ((n.machine_state == 3) && (n.service_state == 0))) && (!(n.rinse == 5 || n.rinse == 2) || (n.service_state == 5)) && (!((n.rinse != 0) && (n.rinse != 1)) || (n.bean_ms == 0)) && (!(n.rinse == 1 || n.rinse == 2 || n.rinse == 3 || n.rinse == 4) || (n.coffee_made == 0)) && (!((n.machine_state == 2) || (n.phase != 0) || (n.coffee_made == 1)) || (n.ready_seen == 1)) && (!(n.fault_code != 0) || (n.phase == 0)) && (!D_HardFault || (n.machine_state == 0 || n.machine_state == 1)) && (!(n.return_wait == 1) || ((n.machine_state != 0) && (n.machine_state != 2) && (n.phase == 0) && (n.ready_seen == 1) && (n.fault_code != 4) && (n.unit_at_home == 0))) && (!(n.rinse_owed == 1) || ((n.machine_state != 0) && (n.phase == 0) && (n.rinse == 0) && (n.bean_ms == 0) && (n.coffee_made == 0) && (n.return_wait == 0))) && (!(n.unit_goal == 1) || (n.phase == 3)) && (!(n.unit_back == 1) || ((n.unit_goal != 0) && (n.unit_tries >= 1))) && (!(n.unit_goal == 0) || (n.unit_tries == 0)) && (!(n.off_pending == 1) || (n.phase != 0)) && (!(n.pump_on == 0) || (n.dry_ms == 0)) && (!(n.unit_back == 1) || (n.move_ms < 1000)) && (!(n.latte_active == 1) || ((n.phase != 0) && (n.drink_type == 0))) && (!(n.milk == 1) || ((n.latte_active == 1) && (n.phase == 1 || n.phase == 2 || n.phase == 3 || n.phase == 4 || n.phase == 5))) && (!(n.milk == 2 || n.milk == 3 || n.milk == 4) || ((n.latte_active == 1) && (n.phase == 6) && (n.pour == 0))) && (!(n.milk == 5) || ((n.machine_state == 3) && (n.service_state == 0) && (n.rinse == 0) && (n.phase == 0))) && (!(n.idle_cool == 1) || ((n.service_state == 5) && (n.rinse == 0))) && (!(n.milk_line == 1) || (n.latte_active == 1)) && (!(n.descale != 0) || ((n.phase == 0) && (n.service_state == 0) && (n.rinse == 0) && (n.milk == 0) && (n.return_wait == 0) && ((n.machine_state == 0 || n.machine_state == 3) || ((n.machine_state == 1) && D_HardFault)))) && (!((n.descale == 3) && (n.machine_state == 3)) || (n.descale_ms < 1800000)) && (!((n.descale == 1 || n.descale == 4) && (n.valve_hot_water == 1)) || (n.descale_dml < ((n.descale == 1) ? 1000 : 3000))) && (!(n.descale_swap == 1) || (n.descale == 3)) && (!(n.descale_rinse == 1) || ((n.descale != 0) && (n.machine_state != 0) && (n.coffee_made == 0) && (n.bean_ms == 0))))
#define SPEC_CHECKS \
    CONTRACT("BREW-001/C1", ((p.machine_state == 2) && D_EspressoOrder && (!D_PowerPress) && (!D_OwedRinse) && (!D_WorkStop)), ((n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("BREW-002/C1", ((D_EspressoPress || D_AmericanoPress || D_LattePress) && (p.machine_state != 2)), ((n.phase == 0) || (p.phase != 0))) \
    CONTRACT("BREW-003/C1", ((n.machine_state != 3) || (n.service_state != 0) || (n.rinse != 0) || (n.milk == 5) || (n.descale != 0)), (n.phase == 0)) \
    CONTRACT("BREW-004/C1", ((n.machine_state == 3) && (p.machine_state != 3) && (n.service_state == 0) && (n.rinse == 0) && (n.milk != 5) && (n.descale == 0) && (n.unit_at_home == 1)), (n.phase == 2)) \
    CONTRACT("BREW-005/C1", ((n.machine_state == 3) && (p.machine_state != 3) && (n.service_state == 0) && (n.rinse == 0) && (n.milk != 5) && (n.descale == 0) && (n.unit_at_home == 0)), (n.phase == 1)) \
    CONTRACT("BREW-006/C1", ((n.machine_state == 3) && (n.service_state == 0) && (p.phase == 1) && (n.tank_present == 1) && (n.unit_at_home == 1)), (n.phase == 2)) \
    CONTRACT("BREW-007/C1", ((n.machine_state == 3) && (n.service_state == 0) && (p.phase == 2) && (n.tank_present == 1) && (p.bean_ms >= p.grind_ms)), (n.phase == 3)) \
    CONTRACT("BREW-008/C1", ((n.machine_state == 3) && (n.service_state == 0) && (p.phase == 3) && (n.tank_present == 1) && (n.unit_at_press == 1)), (n.phase == 4)) \
    CONTRACT("BREW-009/C1", ((n.machine_state == 3) && (n.service_state == 0) && D_BrewFull), (n.phase == 5)) \
    CONTRACT("BREW-010/C1", ((n.machine_state == 3) && (n.service_state == 0) && (p.phase == 5) && (D_StepTime >= 2000)), (n.phase == 6)) \
    CONTRACT("BREW-011/C1", (D_CupDone && (p.off_pending == 0) && (!D_PowerPress) && (!D_WorkStop) && (!D_LatteCooling) && (n.boiler_temp_dc >= 880)), (n.machine_state == 2)) \
    CONTRACT("BREW-012/C1", (D_CupDone && (p.off_pending == 0) && (!D_PowerPress) && (!D_WorkStop) && (!D_LatteCooling) && (n.boiler_temp_dc < 880)), (n.machine_state == 1)) \
    CONTRACT("BREW-013/C1", ((n.machine_state == 3) && (n.rinse == 0) && (!D_DescalePending) && (p.machine_state == 3) && ((p.off_pending == 1) || D_PowerPress)), (n.off_pending == 1)) \
    CONTRACT("BREW-013/C2", (!((n.machine_state == 3) && (n.rinse == 0) && (!D_DescalePending) && (p.machine_state == 3) && ((p.off_pending == 1) || D_PowerPress))), (n.off_pending == 0)) \
    CONTRACT("BREW-014/C1", (D_CupDone && ((p.off_pending == 1) || D_PowerPress) && (!D_RinseNeeded)), (n.machine_state == 0)) \
    CONTRACT("BREW-015/C1", (D_GrindReady && (!D_GrindWait)), (n.grinder_on == 1)) \
    CONTRACT("BREW-015/C2", (!(D_GrindReady && (!D_GrindWait))), (n.grinder_on == 0)) \
    CONTRACT("BREW-016/C1", ((n.unit_paused == 0) && (((n.unit_goal == 1) && (n.unit_back == 0)) || ((n.unit_goal == 2) && (n.unit_back == 1) && (n.unit_at_press == 0)))), (n.unit_motor == 1)) \
    CONTRACT("BREW-016/C2", (!((n.unit_paused == 0) && (((n.unit_goal == 1) && (n.unit_back == 0)) || ((n.unit_goal == 2) && (n.unit_back == 1) && (n.unit_at_press == 0))))), (n.unit_motor != 1)) \
    CONTRACT("BREW-017/C1", ((n.unit_paused == 0) && (((n.unit_goal == 2) && (n.unit_back == 0)) || ((n.unit_goal == 1) && (n.unit_back == 1) && (n.unit_at_home == 0)))), (n.unit_motor == 2)) \
    CONTRACT("BREW-017/C2", (!((n.unit_paused == 0) && (((n.unit_goal == 2) && (n.unit_back == 0)) || ((n.unit_goal == 1) && (n.unit_back == 1) && (n.unit_at_home == 0))))), (n.unit_motor != 2)) \
    CONTRACT("BREW-018/C1", ((n.valve_brew == 1) || (n.valve_hot_water == 1)), (n.pump_on == 1)) \
    CONTRACT("BREW-018/C2", (!((n.valve_brew == 1) || (n.valve_hot_water == 1))), (n.pump_on == 0)) \
    CONTRACT("BREW-019/C1", (((n.phase == 4) && (!D_BrewHold)) || (n.rinse == 4 || n.rinse == 7)), (n.valve_brew == 1)) \
    CONTRACT("BREW-019/C2", (!(((n.phase == 4) && (!D_BrewHold)) || (n.rinse == 4 || n.rinse == 7))), (n.valve_brew == 0)) \
    CONTRACT("BREW-020/C1", (n.phase != p.phase), (n.phase_ms == 0)) \
    CONTRACT("BREW-020/C2", (!(n.phase != p.phase)), (n.phase_ms == imin(D_StepTime, 120000))) \
    CONTRACT("BREW-021/C1", ((n.phase == 4) && (p.valve_brew == 1)), (n.water_dml == imin((p.water_dml + n.flow_dml), 820))) \
    CONTRACT("BREW-021/C2", ((n.phase == 4) && (p.phase == 4) && (p.valve_brew == 0)), (n.water_dml == p.water_dml)) \
    CONTRACT("BREW-021/C3", (!((n.phase == 4) && (p.phase == 4))), (n.water_dml == 0)) \
    CONTRACT("BREW-022/C1", ((p.machine_state == 3) && (p.service_state == 0) && (p.rinse == 0) && (p.milk != 5) && (!D_DescalePending) && (!D_WorkStop) && (!D_CupDone) && (!D_JamCancel)), (n.machine_state == 3)) \
    CONTRACT("BREW-023/C1", ((n.machine_state == 3) && (n.service_state == 0) && (n.rinse == 0) && (p.machine_state == 3) && (!D_StepDone)), (n.phase == p.phase)) \
    CONTRACT("BREW-024/C1", (n.valve_brew == 1), (n.pump_off_ms == 0)) \
    CONTRACT("BREW-024/C2", (!(n.valve_brew == 1)), (n.pump_off_ms == imin((p.pump_off_ms + 100), 2000))) \
    CONTRACT("BREW-025/C1", ((p.machine_state == 2) && D_AmericanoOrder && (!D_EspressoOrder) && (!D_PowerPress) && (!D_OwedRinse) && (!D_WorkStop)), ((n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("BREW-026/C1", ((n.machine_state == 3) && (n.service_state == 0) && (n.rinse == 0) && (n.descale == 0) && (!D_DrinkCancel) && (p.machine_state != 3) && D_EspressoOrder), (n.drink_type == 1)) \
    CONTRACT("BREW-026/C2", ((n.machine_state == 3) && (n.service_state == 0) && (n.rinse == 0) && (n.descale == 0) && (!D_DrinkCancel) && (p.machine_state != 3) && (!D_EspressoOrder) && D_AmericanoOrder), (n.drink_type == 2)) \
    CONTRACT("BREW-026/C3", ((n.machine_state == 3) && (n.service_state == 0) && (n.rinse == 0) && (n.descale == 0) && (!D_DrinkCancel) && (p.machine_state != 3) && (!D_EspressoOrder) && (!D_AmericanoOrder)), (n.drink_type == 0)) \
    CONTRACT("BREW-026/C4", ((n.machine_state == 3) && (n.service_state == 0) && (n.rinse == 0) && (n.descale == 0) && (!D_DrinkCancel) && (p.machine_state == 3)), (n.drink_type == p.drink_type)) \
    CONTRACT("BREW-026/C5", (!((n.machine_state == 3) && (n.service_state == 0) && (n.rinse == 0) && (n.descale == 0) && (!D_DrinkCancel))), (n.drink_type == 0)) \
    CONTRACT("BREW-027/C1", ((n.phase != 0) && (p.phase == 0) && D_QueueGo), (n.two_cup == p.queue1_two)) \
    CONTRACT("BREW-027/C2", ((n.phase != 0) && (p.phase == 0) && (!D_QueueGo)), (n.two_cup == n.two_cup_sw)) \
    CONTRACT("BREW-027/C3", ((n.phase != 0) && (p.phase != 0)), (n.two_cup == p.two_cup)) \
    CONTRACT("BREW-027/C4", (n.phase == 0), (n.two_cup == 0)) \
    CONTRACT("BREW-028/C1", ((n.phase == 2) && (p.cup_ground == 0) && (n.two_cup == 1)), (n.grind_ms == 10000)) \
    CONTRACT("BREW-028/C2", ((n.phase == 2) && (p.cup_ground == 0) && (n.two_cup == 0) && (D_CupStrength == 1)), (n.grind_ms == 5000)) \
    CONTRACT("BREW-028/C3", ((n.phase == 2) && (p.cup_ground == 0) && (n.two_cup == 0) && (D_CupStrength == 3)), (n.grind_ms == 9000)) \
    CONTRACT("BREW-028/C4", ((n.phase == 2) && (p.cup_ground == 0) && (n.two_cup == 0) && (D_CupStrength != 1) && (D_CupStrength != 3)), (n.grind_ms == 7000)) \
    CONTRACT("BREW-028/C5", ((n.phase == 2) && (p.cup_ground == 1)), (n.grind_ms == p.grind_ms)) \
    CONTRACT("BREW-028/C6", (n.phase != 2), (n.grind_ms == 0)) \
    CONTRACT("BREW-029/C1", ((n.phase != 0) && (!D_DrinkCancel) && (!D_BrewFail) && (!D_PourDone) && (p.phase == 0) && (n.drink_type == 2)), (n.pour == 1)) \
    CONTRACT("BREW-029/C2", ((n.phase != 0) && (!D_DrinkCancel) && (!D_BrewFail) && (!D_PourDone) && (p.phase == 0) && (n.drink_type != 2)), (n.pour == 0)) \
    CONTRACT("BREW-029/C3", ((n.phase != 0) && (!D_DrinkCancel) && (!D_BrewFail) && (!D_PourDone) && (p.phase != 0) && (p.pour == 1) && (n.phase == 6)), (n.pour == 2)) \
    CONTRACT("BREW-029/C4", ((n.phase != 0) && (!D_DrinkCancel) && (!D_BrewFail) && (!D_PourDone) && (p.phase != 0) && (!((p.pour == 1) && (n.phase == 6)))), (n.pour == p.pour)) \
    CONTRACT("BREW-029/C5", ((n.phase == 0) || D_DrinkCancel || D_BrewFail || D_PourDone), (n.pour == 0)) \
    CONTRACT("BREW-030/C1", ((n.pour == 2) && (p.pour == 2) && (p.valve_hot_water == 1)), (n.pour_dml == imin((p.pour_dml + n.flow_dml), 2420))) \
    CONTRACT("BREW-030/C2", ((n.pour == 2) && (p.pour == 2) && (p.valve_hot_water == 0)), (n.pour_dml == p.pour_dml)) \
    CONTRACT("BREW-030/C3", (!((n.pour == 2) && (p.pour == 2))), (n.pour_dml == 0)) \
    CONTRACT("BREW-031/C1", ((n.pour == 2) && (p.pour == 2) && (p.valve_hot_water == 1)), (n.pour_ms == imin((p.pour_ms + 100), 240000))) \
    CONTRACT("BREW-031/C2", ((n.pour == 2) && (p.pour == 2) && (p.valve_hot_water == 0)), (n.pour_ms == p.pour_ms)) \
    CONTRACT("BREW-031/C3", (!((n.pour == 2) && (p.pour == 2))), (n.pour_ms == 0)) \
    CONTRACT("BREW-032/C1", 1, (n.americano_seen == n.btn_americano)) \
    CONTRACT("BREW-033/C1", (n.grinder_on == 1), (n.bean_ms == imin((p.bean_ms + 100), 10000))) \
    CONTRACT("BREW-033/C2", ((n.grinder_on == 0) && (n.phase != 2) && (n.unit_at_home == 0)), (n.bean_ms == 0)) \
    CONTRACT("BREW-033/C3", ((n.grinder_on == 0) && (!((n.phase != 2) && (n.unit_at_home == 0)))), (n.bean_ms == p.bean_ms)) \
    CONTRACT("BREW-P1", 1, (!((n.valve_brew == 1) && (n.rinse_active == 0)) || ((n.unit_at_press == 1) && (n.unit_motor == 0)))) \
    CONTRACT("BREW-P2", 1, ((!(n.unit_motor != 0) || ((n.valve_brew == 0) && (p.pump_off_ms >= 2000))) && (!(n.phase == 3) || (n.pump_off_ms >= 2000)) && D_StateOk)) \
    CONTRACT("BREW-P7", 1, (!((n.valve_brew == 1) && (n.rinse_active == 0)) || (n.unit_at_home == 0))) \
    CONTRACT("BREW-P3", 1, (!((n.phase != 0) && (p.phase == 0)) || ((p.machine_state == 2) && (D_EspressoPress || D_AmericanoPress || D_LattePress || ((p.queue_count > 0) && (p.queue_ms >= 4900)))))) \
    CONTRACT("BREW-P4", 1, (!((p.phase != 0) && (n.phase == 0) && (!D_WorkStop) && (n.fault_code != 4)) || ((p.phase == 6) && (n.unit_at_home == 1)))) \
    CONTRACT("BREW-P5", 1, (!((n.valve_brew == 1) || (n.phase == 4)) || (n.water_dml < ((n.two_cup == 1) ? 800 : 400)))) \
    CONTRACT("BREW-P6", 1, ((!(n.grinder_on == 1) || ((n.unit_motor == 0) && (n.pump_on == 0))) && D_StateOk)) \
    CONTRACT("BREW-P8", 1, ((!(n.grinder_on == 1) || (p.bean_ms < 10000)) && (!((n.phase == 2) && (p.phase != 2)) || (p.cup_ground == 0)) && D_StateOk)) \
    CONTRACT("BREW-P9", 1, ((!(n.pour == 2) || ((n.pour_dml < ((n.two_cup == 1) ? 2400 : 1200)) && (n.phase == 6) && (n.drink_type == 2) && (n.valve_brew == 0))) && D_StateOk)) \
    CONTRACT("BREW-P10", 1, (!(n.pour == 2) || (n.pour_ms < ((n.two_cup == 1) ? 240000 : 120000)))) \
    CONTRACT("BREW-P11", 1, ((!((p.phase == 2) && (n.phase == 3)) || ((p.bean_ms >= p.grind_ms) && (!(p.cup_ground == 1) || (p.bean_ms < (p.grind_ms + 100))))) && (!((n.phase == 2) && (p.cup_ground == 1)) || ((n.grind_ms == p.grind_ms) && (n.two_cup == p.two_cup))) && D_StateOk)) \
    CONTRACT("BREW-P12", 1, ((!((p.drink_type == 2) && (n.machine_state != 3) && (!D_WorkStop) && (n.fault_code != 4) && (n.tank_present == 1)) || ((p.pour == 0) || D_PourDone)) && (!((p.phase == 5) && (n.phase == 6) && (p.pour == 1) && (n.tank_present == 1)) || (n.pour == 2)))) \
    CONTRACT("DSC-001/C1", ((!D_DescaleDone) && (p.pump_on == 1)), (n.descale_total_dml == imin((p.descale_total_dml + n.flow_dml), 500000))) \
    CONTRACT("DSC-001/C2", ((!D_DescaleDone) && (p.pump_on == 0)), (n.descale_total_dml == p.descale_total_dml)) \
    CONTRACT("DSC-001/C3", D_DescaleDone, (n.descale_total_dml == 0)) \
    CONTRACT("DSC-002/C1", ((n.machine_state != 0) && (n.descale_total_dml >= 500000)), (n.need_descale == 1)) \
    CONTRACT("DSC-002/C2", (!((n.machine_state != 0) && (n.descale_total_dml >= 500000))), (n.need_descale == 0)) \
    CONTRACT("DSC-003/C1", ((n.machine_state == 2) && (p.machine_state == 2) && (n.btn_descale == 1) && ((p.descale_hold_ms > 0) || (p.descale_seen == 0))), (n.descale_hold_ms == imin((p.descale_hold_ms + 100), 3100))) \
    CONTRACT("DSC-003/C2", (!((n.machine_state == 2) && (p.machine_state == 2) && (n.btn_descale == 1) && ((p.descale_hold_ms > 0) || (p.descale_seen == 0)))), (n.descale_hold_ms == 0)) \
    CONTRACT("DSC-004/C1", D_DescaleStart, ((n.descale == 1) && (n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("DSC-005/C1", D_DescaleGo, ((n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("DSC-006/C1", (D_DescaleGo && (p.descale == 1) && (D_DescaleAmount >= 1000)), (n.descale == 2)) \
    CONTRACT("DSC-006/C2", (D_DescaleGo && (p.descale == 1) && (D_DescaleAmount < 1000)), (n.descale == 1)) \
    CONTRACT("DSC-007/C1", (D_DescaleGo && (p.descale == 2) && (D_DescaleTime < 300000)), (n.descale == 2)) \
    CONTRACT("DSC-007/C2", (D_DescaleGo && (p.descale == 2) && (D_DescaleTime >= 300000) && (p.descale_count == 3)), (n.descale == 3)) \
    CONTRACT("DSC-007/C3", (D_DescaleGo && (p.descale == 2) && (D_DescaleTime >= 300000) && (p.descale_count < 3)), (n.descale == 1)) \
    CONTRACT("DSC-008/C1", ((n.descale == 1 || n.descale == 2) && D_DescalePending && (p.descale == 2) && (n.descale == 1)), (n.descale_count == imin((p.descale_count + 1), 3))) \
    CONTRACT("DSC-008/C2", ((n.descale == 1 || n.descale == 2) && D_DescalePending && (!((p.descale == 2) && (n.descale == 1)))), (n.descale_count == p.descale_count)) \
    CONTRACT("DSC-008/C3", (!((n.descale == 1 || n.descale == 2) && D_DescalePending)), (n.descale_count == 0)) \
    CONTRACT("DSC-009/C1", (D_DescaleGo && D_WaterSwapped), (n.descale == 4)) \
    CONTRACT("DSC-009/C2", (D_DescaleGo && (p.descale == 3) && (!D_WaterSwapped)), (n.descale == 3)) \
    CONTRACT("DSC-010/C1", ((n.machine_state != 0) && (n.descale == 3) && ((n.tank_present == 0) || (p.descale_swap == 1))), (n.descale_swap == 1)) \
    CONTRACT("DSC-010/C2", (!((n.machine_state != 0) && (n.descale == 3) && ((n.tank_present == 0) || (p.descale_swap == 1)))), (n.descale_swap == 0)) \
    CONTRACT("DSC-011/C1", (D_DescaleGo && D_FlushTimeout), (n.descale == 3)) \
    CONTRACT("DSC-011/C2", (D_DescaleGo && (p.descale == 4) && (!D_FlushTimeout)), (n.descale == 4)) \
    CONTRACT("DSC-012/C1", (D_DescalePending && (!D_DescaleGo) && (!D_DescaleDone)), (n.descale == p.descale)) \
    CONTRACT("DSC-013/C1", (D_DescaleDone || ((!D_DescalePending) && (!D_DescaleStart))), (n.descale == 0)) \
    CONTRACT("DSC-014/C1", (D_DescaleDone && (n.boiler_temp_dc < 930)), (n.machine_state == 1)) \
    CONTRACT("DSC-014/C2", (D_DescaleDone && (n.boiler_temp_dc >= 930) && (n.boiler_temp_dc <= 950) && (!D_DescaleRinse)), (n.machine_state == 2)) \
    CONTRACT("DSC-014/C3", (D_DescaleDone && (n.boiler_temp_dc >= 930) && (n.boiler_temp_dc <= 950) && D_DescaleRinse), (n.machine_state == 1)) \
    CONTRACT("DSC-014/C4", (D_DescaleDone && (n.boiler_temp_dc > 950)), (n.service_state == 5)) \
    CONTRACT("DSC-015/C1", D_DescaleIdleOff, (n.machine_state == 0)) \
    CONTRACT("DSC-016/C1", ((n.descale == 1 || n.descale == 4) && (n.descale == p.descale)), (n.descale_dml == imin(D_DescaleAmount, 3020))) \
    CONTRACT("DSC-016/C2", (!((n.descale == 1 || n.descale == 4) && (n.descale == p.descale))), (n.descale_dml == 0)) \
    CONTRACT("DSC-022/C1", D_DescalePump, (n.descale_pump == 1)) \
    CONTRACT("DSC-022/C2", (!D_DescalePump), (n.descale_pump == 0)) \
    CONTRACT("DSC-022/C3", (n.descale_pump == 1), ((n.machine_state == 3) && (n.descale == 1 || n.descale == 4))) \
    CONTRACT("DSC-017/C1", ((n.descale == 2 || n.descale == 3 || n.descale == 4) && (n.descale == p.descale) && (!((n.descale == 3) && (n.machine_state == 0)))), (n.descale_ms == imin(D_DescaleTime, 1800000))) \
    CONTRACT("DSC-017/C2", (!((n.descale == 2 || n.descale == 3 || n.descale == 4) && (n.descale == p.descale) && (!((n.descale == 3) && (n.machine_state == 0))))), (n.descale_ms == 0)) \
    CONTRACT("DSC-018/C1", ((n.machine_state != 0) && (n.descale == 1)), (n.descale_state == 1)) \
    CONTRACT("DSC-018/C2", ((n.machine_state != 0) && (n.descale == 2)), (n.descale_state == 2)) \
    CONTRACT("DSC-018/C3", ((n.machine_state != 0) && (n.descale == 3)), (n.descale_state == 3)) \
    CONTRACT("DSC-018/C4", ((n.machine_state != 0) && (n.descale == 4)), (n.descale_state == 4)) \
    CONTRACT("DSC-018/C5", ((n.machine_state == 0) || (n.descale == 0)), (n.descale_state == 0)) \
    CONTRACT("DSC-019/C1", (D_Descaling && (n.boiler_temp_dc >= 600)), (n.heater_on == 0)) \
    CONTRACT("DSC-019/C2", (D_Descaling && (!D_HeatHold) && (n.boiler_temp_dc < 580)), (n.heater_on == 1)) \
    CONTRACT("DSC-019/C3", (D_Descaling && (!D_HeatHold) && (n.boiler_temp_dc >= 580) && (n.boiler_temp_dc < 600)), (n.heater_on == p.heat_want)) \
    CONTRACT("DSC-020/C1", 1, (n.descale_seen == n.btn_descale)) \
    CONTRACT("DSC-023/C1", ((n.machine_state != 0) && D_DescalePending && (!D_DescaleDone) && (D_DescaleOwed || ((p.machine_state != 0) && (p.descale_rinse == 1)))), (n.descale_rinse == 1)) \
    CONTRACT("DSC-023/C2", (!((n.machine_state != 0) && D_DescalePending && (!D_DescaleDone) && (D_DescaleOwed || ((p.machine_state != 0) && (p.descale_rinse == 1))))), (n.descale_rinse == 0)) \
    CONTRACT("DSC-023/C3", (n.descale_rinse == 1), ((n.rinse_owed == 0) && (n.coffee_made == 0))) \
    CONTRACT("DSC-021/C1", (n.descale != 0), (((n.machine_state == 0 || n.machine_state == 3) || ((n.machine_state == 1) && D_HardFault)) && (n.service_state == 0) && (n.rinse == 0) && (n.milk == 0))) \
    CONTRACT("DSC-P1", 1, ((!(n.descale != 0) || ((n.valve_brew == 0) && (n.valve_steam == 0) && (n.valve_milk == 0) && (n.service_state == 0))) && (!((p.descale != 0) && (n.descale == 0)) || ((p.descale == 4) && (D_DescaleAmount >= 3000) && (n.valve_brew == 0))) && D_StateOk)) \
    CONTRACT("DSC-P2", 1, ((!((n.descale == 4) && (p.descale != 4)) || ((p.descale == 3) && (p.descale_swap == 1) && (n.tank_present == 1) && (n.tank_level_ml >= 100))) && (!((n.descale_swap == 1) && (p.descale_swap == 0)) || ((n.tank_present == 0) && (n.descale == 3))))) \
    CONTRACT("DSC-P3", 1, ((!((p.need_descale == 1) && (n.need_descale == 0)) || ((n.machine_state == 0) || ((p.descale == 4) && (n.descale == 0)))) && (!(n.descale_total_dml < p.descale_total_dml) || ((p.descale == 4) && (n.descale == 0))) && (!((n.descale == 3) && (p.descale != 3)) || (((p.descale == 2) && (p.descale_count == 3) && (p.descale_ms >= 299900)) || ((p.descale == 4) && (p.descale_ms >= 359900)))))) \
    CONTRACT("DSC-P4", 1, ((!((n.descale != 0) && (p.descale == 0)) || ((p.machine_state == 2) && (n.btn_descale == 1) && (p.descale_seen == 1) && (p.descale_hold_ms >= 3000))) && (!((n.descale != 0) && (n.valve_hot_water == 1)) || ((n.tank_present == 1) && (n.tray_present == 1) && (n.tray_full == 0) && (n.descale_dml < ((n.descale == 1) ? 1000 : 3000)))) && (!((n.descale == 3) && (n.machine_state == 3)) || (n.descale_ms < 1800000)) && (!(p.descale_hold_ms > 0) || (p.descale_seen == 1)) && D_StateOk && (!((n.descale == 1) && (n.valve_hot_water == 1)) || (n.tank_level_ml >= 100)))) \
    CONTRACT("FLT-001/C1", (D_FaultScan && (!D_FaultKeep) && D_SensorBad), (n.fault_code == 1)) \
    CONTRACT("FLT-002/C1", (D_FaultScan && (!D_FaultKeep) && D_OverHot), (n.fault_code == 2)) \
    CONTRACT("FLT-003/C1", (D_FaultScan && (!D_FaultKeep) && (!D_SensorBad) && (!D_OverHot) && D_FlowFail), (n.fault_code == 3)) \
    CONTRACT("FLT-004/C1", (D_FaultScan && (!D_FaultKeep) && (!D_HardCause) && D_UnitJam), (n.fault_code == 4)) \
    CONTRACT("FLT-005/C1", D_FaultKeep, (n.fault_code == p.fault_code)) \
    CONTRACT("FLT-006/C1", ((p.fault_code == 4) && (!D_FaultClear) && (!D_HardCause)), (n.fault_code == 4)) \
    CONTRACT("FLT-007/C1", (((p.fault_code == 0) || D_FaultClear) && (!D_HardCause) && (!(D_FaultScan && D_UnitJam))), (n.fault_code == 0)) \
    CONTRACT("FLT-008/C1", 1, (n.ack_seen == n.btn_ack)) \
    CONTRACT("FLT-009/C1", (D_HardFault && (!D_SafetyStop) && (!D_FaultOff) && ((p.machine_state != 0) || D_PowerPress)), (n.machine_state == 1)) \
    CONTRACT("FLT-010/C1", D_FaultOff, (n.machine_state == 0)) \
    CONTRACT("FLT-011/C1", D_HardFault, (n.heater_on == 0)) \
    CONTRACT("FLT-011/C2", D_HardFault, ((n.grinder_on == 0) && (n.pump_on == 0) && (n.unit_motor == 0) && (n.valve_brew == 0) && (n.valve_hot_water == 0) && (n.valve_steam == 0) && (n.valve_milk == 0))) \
    CONTRACT("FLT-012/C1", D_ReleaseHot, (n.service_state == 5)) \
    CONTRACT("FLT-013/C1", (D_JamCancel && (!D_LatteCooling) && (n.boiler_temp_dc >= 880)), (n.machine_state == 2)) \
    CONTRACT("FLT-013/C2", (D_JamCancel && (!D_LatteCooling) && (n.boiler_temp_dc < 880)), (n.machine_state == 1)) \
    CONTRACT("FLT-014/C1", ((n.machine_state != 0) && (n.unit_at_home == 0) && (n.fault_code != 4) && ((p.return_wait == 1) || ((p.phase != 0) && D_HardFault))), (n.return_wait == 1)) \
    CONTRACT("FLT-014/C2", (!((n.machine_state != 0) && (n.unit_at_home == 0) && (n.fault_code != 4) && ((p.return_wait == 1) || ((p.phase != 0) && D_HardFault)))), (n.return_wait == 0)) \
    CONTRACT("FLT-015/C1", ((p.machine_state == 1) && (n.return_wait == 1) && (!D_PowerPress) && (!D_AutoOff) && (!D_WorkStop) && (!D_ReleaseHot) && (!D_StartHeated) && (!D_DescalePending) && (n.boiler_temp_dc >= 930)), (n.machine_state == 1)) \
    CONTRACT("FLT-016/C1", ((n.fault_code == 0) && (n.phase == 3) && (n.unit_at_press == 0)), (n.unit_goal == 1)) \
    CONTRACT("FLT-016/C2", ((n.fault_code == 0) && (n.unit_at_home == 0) && (p.pump_off_ms >= 2000) && (!D_LatteKeep) && ((n.machine_state == 1 || n.machine_state == 2) || (n.service_state != 0) || (n.rinse != 0) || (n.phase == 1 || n.phase == 6) || (n.milk == 5) || D_Descaling)), (n.unit_goal == 2)) \
    CONTRACT("FLT-016/C3", ((!((n.fault_code == 0) && (n.phase == 3) && (n.unit_at_press == 0))) && (!((n.fault_code == 0) && (n.unit_at_home == 0) && (p.pump_off_ms >= 2000) && (!D_LatteKeep) && ((n.machine_state == 1 || n.machine_state == 2) || (n.service_state != 0) || (n.rinse != 0) || (n.phase == 1 || n.phase == 6) || (n.milk == 5) || D_Descaling)))), (n.unit_goal == 0)) \
    CONTRACT("FLT-017/C1", (D_BinPause || D_MoveWait), (n.unit_paused == 1)) \
    CONTRACT("FLT-017/C2", (!(D_BinPause || D_MoveWait)), (n.unit_paused == 0)) \
    CONTRACT("FLT-018/C1", (D_BackStart || (D_SameMove && (p.unit_back == 1) && (!D_BackEnd))), (n.unit_back == 1)) \
    CONTRACT("FLT-018/C2", (!(D_BackStart || (D_SameMove && (p.unit_back == 1) && (!D_BackEnd)))), (n.unit_back == 0)) \
    CONTRACT("FLT-019/C1", (D_SameMove && D_BackStart), (n.unit_tries == (p.unit_tries + 1))) \
    CONTRACT("FLT-019/C2", (D_SameMove && (!D_BackStart)), (n.unit_tries == p.unit_tries)) \
    CONTRACT("FLT-019/C3", (!D_SameMove), (n.unit_tries == 0)) \
    CONTRACT("FLT-020/C1", (n.fault_code == 4), ((n.phase == 0) && (n.grinder_on == 0) && (n.unit_motor == 0))) \
    CONTRACT("FLT-021/C1", (D_BrewHold && (D_FaultClear || (p.unit_hold == 1))), (n.unit_hold == 1)) \
    CONTRACT("FLT-021/C2", (!(D_BrewHold && (D_FaultClear || (p.unit_hold == 1)))), (n.unit_hold == 0)) \
    CONTRACT("FLT-P6", 1, (!(((n.tray_present == 0) || (n.grounds_present == 0)) && (((p.fault_code != 0) && (n.fault_code == 0)) || (p.unit_hold == 1))) || (n.unit_motor == 0))) \
    CONTRACT("FLT-P1", 1, ((!(n.fault_code == 1 || n.fault_code == 2 || n.fault_code == 3) || ((((((((n.heater_on + n.grinder_on) + n.pump_on) + n.unit_motor) + n.valve_brew) + n.valve_hot_water) + n.valve_steam) + n.valve_milk) == 0)) && (!(n.fault_code == 4) || ((n.unit_motor == 0) && (n.grinder_on == 0))) && D_StateOk)) \
    CONTRACT("FLT-P2", 1, ((!(n.pump_on == 1) || (n.dry_ms < 3000)) && D_StateOk)) \
    CONTRACT("FLT-P3", 1, (!((p.fault_code != 0) && (n.fault_code == 0)) || D_AckPress)) \
    CONTRACT("FLT-P4", 1, ((!((n.machine_state != 0) && ((n.boiler_temp_dc <= 0) || (n.boiler_temp_dc > 1450))) || (n.fault_code != 0)) && (!((p.phase != 0) && (n.phase == 0) && (n.machine_state != 0) && (!((p.phase == 6) && (n.unit_at_home == 1)))) || (n.fault_code != 0)))) \
    CONTRACT("FLT-P5", 1, (!((n.fault_code == 4) && (p.fault_code != 4)) || ((p.unit_tries == 2) && (p.unit_back == 0) && (((p.unit_goal == 1) && (n.unit_at_press == 0)) || ((p.unit_goal == 2) && (n.unit_at_home == 0)))))) \
    CONTRACT("MILK-001/C1", ((p.machine_state == 2) && D_LatteOrder && (!D_EspressoOrder) && (!D_AmericanoOrder) && (!D_PowerPress) && (!D_OwedRinse) && (!D_WorkStop)), ((n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("MILK-002/C1", ((p.machine_state == 2) && D_LattePress && (!D_EspressoOrder) && (!D_AmericanoOrder) && ((n.milk_present == 0) || D_CleanDue || D_WaterLow || D_TrayBad || D_GroundsBad || (n.fault_code != 0))), (n.phase == 0)) \
    CONTRACT("MILK-003/C1", ((n.phase != 0) && (!D_DrinkCancel) && (((p.phase == 0) && (!D_EspressoOrder) && (!D_AmericanoOrder)) || ((p.phase != 0) && (p.latte_active == 1)))), (n.latte_active == 1)) \
    CONTRACT("MILK-003/C2", (!((n.phase != 0) && (!D_DrinkCancel) && (((p.phase == 0) && (!D_EspressoOrder) && (!D_AmericanoOrder)) || ((p.phase != 0) && (p.latte_active == 1))))), (n.latte_active == 0)) \
    CONTRACT("MILK-004/C1", ((n.phase != 0) && (p.phase == 0) && (!D_DrinkCancel) && (!D_BrewFail) && (n.latte_active == 1)), (n.milk == 1)) \
    CONTRACT("MILK-004/C2", ((n.phase != 0) && (p.phase == 0) && (!D_DrinkCancel) && (!D_BrewFail) && (n.latte_active == 0)), (n.milk == 0)) \
    CONTRACT("MILK-004/C3", ((n.phase != 0) && (p.phase != 0) && (!D_DrinkCancel) && (!D_BrewFail) && (p.milk == 1) && (n.phase == 6)), (n.milk == 2)) \
    CONTRACT("MILK-004/C4", ((n.phase != 0) && (p.phase != 0) && (!D_DrinkCancel) && (!D_BrewFail) && (p.milk == 1 || p.milk == 0) && (!((p.milk == 1) && (n.phase == 6)))), (n.milk == p.milk)) \
    CONTRACT("MILK-005/C1", ((n.phase != 0) && (p.milk == 2) && (!D_MilkEnd) && (n.boiler_temp_dc >= 1300)), (n.milk == 3)) \
    CONTRACT("MILK-005/C2", ((n.phase != 0) && (p.milk == 2) && (!D_MilkEnd) && (n.boiler_temp_dc < 1300)), (n.milk == 2)) \
    CONTRACT("MILK-006/C1", ((n.phase != 0) && (p.milk == 3) && (!D_MilkEnd) && D_FrothDone), (n.milk == 4)) \
    CONTRACT("MILK-006/C2", ((n.phase != 0) && (p.milk == 3) && (!D_MilkEnd) && (!D_FrothDone)), (n.milk == 3)) \
    CONTRACT("MILK-007/C1", ((n.phase != 0) && (p.milk == 4) && (!D_MilkEnd) && (D_MilkTime >= 3000)), (n.milk == 3)) \
    CONTRACT("MILK-007/C2", ((n.phase != 0) && (p.milk == 4) && (!D_MilkEnd) && (D_MilkTime < 3000)), (n.milk == 4)) \
    CONTRACT("MILK-008/C1", ((n.phase == 0) && (!D_WashStart) && (!D_WashStay)), (n.milk == 0)) \
    CONTRACT("MILK-008/C2", ((n.phase != 0) && (D_DrinkCancel || D_BrewFail || D_MilkEnd)), (n.milk == 0)) \
    CONTRACT("MILK-009/C1", (((n.milk == 3) && (!D_BrewHold)) || (n.milk == 5)), (n.valve_milk == 1)) \
    CONTRACT("MILK-009/C2", (!(((n.milk == 3) && (!D_BrewHold)) || (n.milk == 5))), (n.valve_milk == 0)) \
    CONTRACT("MILK-010/C1", D_LatteCooling, (n.service_state == 5)) \
    CONTRACT("MILK-011/C1", ((n.milk == 2) && (!D_HeatHold) && (n.boiler_temp_dc < 1300)), (n.heater_on == 1)) \
    CONTRACT("MILK-012/C1", ((n.milk == 2 || n.milk == 3 || n.milk == 4) && (n.boiler_temp_dc >= 1300)), (n.heater_on == 0)) \
    CONTRACT("MILK-013/C1", ((n.milk == 3 || n.milk == 4) && (!D_HeatHold) && (n.boiler_temp_dc < 1290)), (n.heater_on == 1)) \
    CONTRACT("MILK-014/C1", ((n.milk == 3 || n.milk == 4) && (!D_HeatHold) && (n.boiler_temp_dc >= 1290) && (n.boiler_temp_dc < 1300)), (n.heater_on == p.heat_want)) \
    CONTRACT("MILK-015/C1", (n.milk == 2), (n.milk_state == 1)) \
    CONTRACT("MILK-015/C2", (n.milk == 3 || n.milk == 4), (n.milk_state == 2)) \
    CONTRACT("MILK-015/C3", (n.milk == 5), (n.milk_state == 3)) \
    CONTRACT("MILK-015/C4", (!(n.milk == 2 || n.milk == 3 || n.milk == 4 || n.milk == 5)), (n.milk_state == 0)) \
    CONTRACT("MILK-016/C1", (D_WashStart || D_WashStay), ((n.milk == 5) && (n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("MILK-017/C1", ((D_WashDone || D_WashCut) && (!D_PowerPress) && (!D_WorkStop) && (n.boiler_temp_dc >= 880) && (n.return_wait == 0)), (n.machine_state == 2)) \
    CONTRACT("MILK-017/C2", ((D_WashDone || D_WashCut) && (!D_PowerPress) && (!D_WorkStop) && ((n.boiler_temp_dc < 880) || (n.return_wait == 1))), (n.machine_state == 1)) \
    CONTRACT("MILK-018/C1", ((p.milk == 5) && D_PowerPress && (!D_RinseNeeded)), (n.machine_state == 0)) \
    CONTRACT("MILK-019/C1", ((n.service_state == 5) && (p.service_state == 5) && (n.rinse == 0) && (p.rinse == 0) && ((p.wash_wait == 1) || D_WashPress)), (n.wash_wait == 1)) \
    CONTRACT("MILK-019/C2", (!((n.service_state == 5) && (p.service_state == 5) && (n.rinse == 0) && (p.rinse == 0) && ((p.wash_wait == 1) || D_WashPress))), (n.wash_wait == 0)) \
    CONTRACT("MILK-020/C1", ((n.latte_active == 1) && ((p.milk_line == 1) || ((n.milk == 3) && (n.valve_milk == 1)))), (n.milk_line == 1)) \
    CONTRACT("MILK-020/C2", ((!((n.latte_active == 1) && ((p.milk_line == 1) || ((n.milk == 3) && (n.valve_milk == 1))))) && D_WashDone), (n.milk_line == 0)) \
    CONTRACT("MILK-020/C3", ((!((n.latte_active == 1) && ((p.milk_line == 1) || ((n.milk == 3) && (n.valve_milk == 1))))) && (!D_WashDone) && (p.milk_line == 1)), (n.milk_line == 2)) \
    CONTRACT("MILK-020/C4", ((!((n.latte_active == 1) && ((p.milk_line == 1) || ((n.milk == 3) && (n.valve_milk == 1))))) && (!D_WashDone) && (p.milk_line != 1)), (n.milk_line == p.milk_line)) \
    CONTRACT("MILK-021/C1", (((n.milk_line == 2) && (p.milk_line == 2)) || ((n.milk_line == 1) && (p.milk_line == 1) && D_UnwashedPause)), (n.milk_dirty_ms == imin((p.milk_dirty_ms + 100), 1200000))) \
    CONTRACT("MILK-021/C2", ((p.milk_line == 1) && ((n.milk_line == 2) || ((n.milk_line == 1) && (!D_UnwashedPause)))), (n.milk_dirty_ms == p.milk_dirty_ms)) \
    CONTRACT("MILK-021/C3", ((!((p.milk_line == 2) && (n.milk_line == 2))) && (!((p.milk_line == 1) && (n.milk_line == 2 || n.milk_line == 1)))), (n.milk_dirty_ms == 0)) \
    CONTRACT("MILK-022/C1", ((n.machine_state != 0) && (n.latte_active == 0) && (n.milk_line == 2) && (n.milk_dirty_ms >= 600000)), (n.need_milk_clean == 1)) \
    CONTRACT("MILK-022/C2", (!((n.machine_state != 0) && (n.latte_active == 0) && (n.milk_line == 2) && (n.milk_dirty_ms >= 600000))), (n.need_milk_clean == 0)) \
    CONTRACT("MILK-023/C1", ((n.milk == 2 || n.milk == 3 || n.milk == 4 || n.milk == 5) && (n.milk == p.milk)), (n.milk_ms == imin(D_MilkTime, 300000))) \
    CONTRACT("MILK-023/C2", (!((n.milk == 2 || n.milk == 3 || n.milk == 4 || n.milk == 5) && (n.milk == p.milk))), (n.milk_ms == 0)) \
    CONTRACT("MILK-024/C1", ((n.milk == 4) || ((n.milk == 3) && (p.milk_count == 1))), (n.milk_count == 1)) \
    CONTRACT("MILK-024/C2", (!((n.milk == 4) || ((n.milk == 3) && (p.milk_count == 1)))), (n.milk_count == 0)) \
    CONTRACT("MILK-025/C1", ((n.milk == 3) && (p.milk == 3) && (n.valve_milk == 0) && (p.valve_milk == 0)), (n.milk_halt_ms == imin((p.milk_halt_ms + 100), 180000))) \
    CONTRACT("MILK-025/C2", (!((n.milk == 3) && (p.milk == 3) && (n.valve_milk == 0) && (p.valve_milk == 0))), (n.milk_halt_ms == 0)) \
    CONTRACT("MILK-026/C1", ((n.service_state == 5) && (n.rinse == 0) && (D_LatteCooling || D_ReleaseHot || (p.idle_cool == 1))), (n.idle_cool == 1)) \
    CONTRACT("MILK-026/C2", (!((n.service_state == 5) && (n.rinse == 0) && (D_LatteCooling || D_ReleaseHot || (p.idle_cool == 1)))), (n.idle_cool == 0)) \
    CONTRACT("MILK-027/C1", 1, ((n.latte_seen == n.btn_latte) && (n.milk_clean_seen == n.btn_milk_clean))) \
    CONTRACT("MILK-028/C1", (n.milk == 5), ((n.machine_state == 3) && (n.service_state == 0) && (n.rinse == 0) && (n.phase == 0))) \
    CONTRACT("MILK-028/C2", (n.milk == 1 || n.milk == 2 || n.milk == 3 || n.milk == 4), ((n.latte_active == 1) && (n.pour == 0))) \
    CONTRACT("MILK-028/C3", (n.milk == 2 || n.milk == 3 || n.milk == 4), (n.phase == 6)) \
    CONTRACT("MILK-028/C4", (n.idle_cool == 1), ((n.service_state == 5) && (n.rinse == 0))) \
    CONTRACT("MILK-P1", 1, ((!((n.latte_active == 1) && (p.latte_active == 0)) || ((n.milk_line == 0) || (n.milk_dirty_ms < 600000))) && (!((n.milk_line == 0) && (p.milk_line != 0)) || ((p.milk == 5) && (p.milk_ms >= 14900))) && (!(n.milk == 5) || ((n.valve_hot_water == 1) && (n.valve_milk == 1) && (n.pump_on == 1))) && D_StateOk)) \
    CONTRACT("MILK-P8", 1, ((!((n.valve_milk == 1) && (n.valve_steam == 1) && (p.milk_line == 2)) || ((p.milk_dirty_ms + 100) < 1200000)) && (!(n.milk == 4) || (n.milk_line == 1)))) \
    CONTRACT("MILK-P9", 1, ((!((p.milk_line == 1 || p.milk_line == 2) && (n.milk_line == 2)) || (n.milk_dirty_ms >= p.milk_dirty_ms)) && (!((n.power_save_sw == 1) && (p.milk_line == 1) && (n.milk_line == 1) && (n.milk == 0) && (n.phase == 6) && ((n.tray_present == 0) || (n.grounds_present == 0))) || ((n.milk_dirty_ms > p.milk_dirty_ms) || (n.milk_dirty_ms == 1200000))))) \
    CONTRACT("MILK-P2", 1, ((!((p.need_milk_clean == 1) && (n.need_milk_clean == 0)) || ((n.machine_state == 0) || D_WashDone)) && D_StateOk)) \
    CONTRACT("MILK-P3", 1, ((!((n.milk == 3) && (!(p.milk == 3 || p.milk == 4))) || (n.boiler_temp_dc >= 1300)) && (!((n.valve_milk == 1) && (n.valve_steam == 1)) || (n.milk_present == 1)))) \
    CONTRACT("MILK-P4", 1, ((!(n.milk == 3) || (n.milk_ms < 20000)) && (!(n.milk_count == 1) || (n.two_cup == 1)) && (!(n.valve_milk == 1) || ((n.valve_steam + n.valve_hot_water) == 1)) && D_StateOk)) \
    CONTRACT("MILK-P5", 1, ((!(n.milk == 5) || (n.milk_ms < 15000)) && (!((n.milk == 5) && (p.service_state == 5)) || (n.boiler_temp_dc <= 950)) && D_StateOk)) \
    CONTRACT("MILK-P6", 1, ((!(n.milk == 2) || (n.milk_ms < 300000)) && (!(n.milk == 3) || (n.milk_halt_ms < 180000)))) \
    CONTRACT("MILK-P7", 1, ((!((p.latte_active == 1) && (n.phase == 0) && (!D_WorkStop) && (n.fault_code != 4)) || ((p.milk == 0) || D_MilkEnd)) && (!((p.milk == 1) && (p.phase == 5) && (n.phase == 6)) || (n.milk == 2)) && D_StateOk)) \
    CONTRACT("PWR-001/C1", ((p.machine_state == 0) && D_PowerPress && (n.boiler_temp_dc < 930) && (!D_WorkStop) && (!D_DescalePending)), (n.machine_state == 1)) \
    CONTRACT("PWR-002/C1", ((p.machine_state == 0) && D_PowerPress && (n.boiler_temp_dc >= 930) && (n.boiler_temp_dc <= 950) && (!D_WorkStop) && (!D_DescalePending)), (n.machine_state == 2)) \
    CONTRACT("PWR-003/C1", ((p.machine_state == 1 || p.machine_state == 2) && (D_PowerPress || D_AutoOff) && (!D_RinseNeeded)), (n.machine_state == 0)) \
    CONTRACT("PWR-004/C1", ((p.machine_state == 1) && (!D_PowerPress) && (!D_AutoOff) && (!D_OwedRinse) && (!D_WorkStop) && (!D_DescalePending) && (n.return_wait == 0) && (!D_ReleaseHot) && (n.boiler_temp_dc >= 930) && ((p.rinse == 0) || ((p.rinse == 1) && (p.bean_ms > 0)))), (n.machine_state == 2)) \
    CONTRACT("PWR-005/C1", ((p.machine_state == 2) && (!D_PowerPress) && (!D_AutoOff) && (!D_OrderPress) && (!D_OwedRinse) && (!D_WorkStop) && (n.boiler_temp_dc < 880)), (n.machine_state == 1)) \
    CONTRACT("PWR-006/C1", (n.machine_state == 0), (n.heater_on == 0)) \
    CONTRACT("PWR-007/C1", ((n.machine_state != 0) && (!D_Descaling) && (n.service_state == 0 || n.service_state == 1) && (!(n.milk == 2 || n.milk == 3 || n.milk == 4)) && (n.boiler_temp_dc >= 930)), (n.heater_on == 0)) \
    CONTRACT("PWR-008/C1", ((n.machine_state != 0) && (!D_Descaling) && (n.service_state == 0 || n.service_state == 1) && (!(n.milk == 2 || n.milk == 3 || n.milk == 4)) && (!D_HardFault) && (!D_HeatHold) && (n.boiler_temp_dc < 920)), (n.heater_on == 1)) \
    CONTRACT("PWR-009/C1", ((p.machine_state != 0) && (n.machine_state != 0) && (!D_Descaling) && (!D_DescaleDone) && (n.service_state == 0 || n.service_state == 1) && (!(n.milk == 2 || n.milk == 3 || n.milk == 4)) && (!D_HardFault) && (!(p.fault_code == 1 || p.fault_code == 2 || p.fault_code == 3)) && (!D_HeatHold) && (n.boiler_temp_dc >= 920) && (n.boiler_temp_dc < 930)), (n.heater_on == p.heat_want)) \
    CONTRACT("PWR-010/C1", 1, (n.power_seen == n.btn_power)) \
    CONTRACT("PWR-011/C1", 1, (n.espresso_seen == n.btn_espresso)) \
    CONTRACT("PWR-012/C1", (((p.machine_state == 0) || (p.fault_code == 1 || p.fault_code == 2 || p.fault_code == 3) || D_DescaleDone) && (n.machine_state != 0) && (!D_HardFault) && (!D_HeatHold) && (!D_Descaling) && (n.boiler_temp_dc < 930)), (n.heater_on == 1)) \
    CONTRACT("PWR-013/C1", ((p.machine_state == 0) && (!D_PowerPress)), (n.machine_state == 0)) \
    CONTRACT("PWR-014/C1", ((p.machine_state == 1) && (!D_PowerPress) && (!D_AutoOff) && (!D_WorkStop) && (!D_StartHeated) && (!D_DescalePending) && (n.boiler_temp_dc < 930)), (n.machine_state == 1)) \
    CONTRACT("PWR-015/C1", ((p.machine_state == 2) && (!D_PowerPress) && (!D_AutoOff) && (!D_OrderPress) && (!D_OwedRinse) && (!D_WorkStop) && (n.boiler_temp_dc >= 880)), (n.machine_state == 2)) \
    CONTRACT("PWR-P1", 1, (!(n.machine_state == 0) || ((n.heater_on == 0) && (n.grinder_on == 0) && (n.unit_motor == 0) && (n.pump_on == 0) && (n.valve_brew == 0) && (n.valve_hot_water == 0) && (n.valve_steam == 0) && (n.valve_milk == 0)))) \
    CONTRACT("PWR-P2", 1, (!(n.machine_state == 2) || (n.boiler_temp_dc >= 880))) \
    CONTRACT("PSV-001/C1", D_HeatHold, (n.heater_on == 0)) \
    CONTRACT("PSV-002/C1", (n.heater_on == 1), (n.heater_off_ms == 0)) \
    CONTRACT("PSV-002/C2", (!(n.heater_on == 1)), (n.heater_off_ms == imin((p.heater_off_ms + 100), 1000))) \
    CONTRACT("PSV-003/C1", (D_HeatHold && ((n.service_state == 5) || (n.boiler_temp_dc >= D_HeatGoal))), (n.heat_want == 0)) \
    CONTRACT("PSV-003/C2", (D_HeatHold && (n.service_state != 5) && (n.boiler_temp_dc < D_HeatFloor)), (n.heat_want == 1)) \
    CONTRACT("PSV-003/C3", (D_HeatHold && (n.service_state != 5) && (n.boiler_temp_dc >= D_HeatFloor) && (n.boiler_temp_dc < D_HeatGoal)), (n.heat_want == p.heat_want)) \
    CONTRACT("PSV-003/C4", (!D_HeatHold), (n.heat_want == n.heater_on)) \
    CONTRACT("PSV-004/C1", 1, (n.load_w == (((((n.heater_on == 1) ? 1300 : 0) + ((n.grinder_on == 1) ? 250 : 0)) + ((n.unit_motor != 0) ? 200 : 0)) + ((n.pump_on == 1) ? 60 : 0)))) \
    CONTRACT("PSV-P1", 1, ((!(n.power_save_sw == 1) || (((((1300 * n.heater_on) + (250 * n.grinder_on)) + ((n.unit_motor != 0) ? 200 : 0)) + (60 * n.pump_on)) <= 1400)) && D_StateOk)) \
    CONTRACT("PSV-P2", 1, ((!((n.power_save_sw == 1) && (((n.grinder_on == 1) && (p.grinder_on == 0)) || ((n.unit_motor != 0) && (p.unit_motor == 0)))) || ((n.heater_on == 0) && (p.heater_on == 0) && (p.heater_off_ms >= 1000))) && (!(n.heater_on == 1) || (n.heater_off_ms == 0)))) \
    CONTRACT("PSV-P3", 1, (!((D_GrindReady && (n.grinder_on == 0)) || (D_MoveReady && (n.unit_paused == 1))) || ((n.power_save_sw == 1) && (n.heater_on == 0) && (p.heater_off_ms < 1000) && (n.heater_off_ms == imin((p.heater_off_ms + 100), 1000))))) \
    CONTRACT("PSV-P4", 1, ((!(n.load_w >= 1300) == !(n.heater_on == 1)) && (!(n.load_w == 0) == !((n.heater_on == 0) && (n.grinder_on == 0) && (n.unit_motor == 0) && (n.pump_on == 0))) && (!(n.machine_state == 0) || (n.load_w == 0)) && D_StateOk)) \
    CONTRACT("PSV-P6", 1, (!((n.power_save_sw == 1) && (n.machine_state == 1 || n.machine_state == 2) && (n.unit_at_home == 0) && (n.fault_code == 0) && (n.unit_hold == 0)) || (n.heater_on == 0))) \
    CONTRACT("PSV-P5", 1, (!((n.power_save_sw == 1) && (n.milk == 2 || n.milk == 3 || n.milk == 4) && (!((p.unit_goal == 2) && (p.unit_paused == 0)))) || ((n.unit_motor == 0) && (!D_HeatHold)))) \
    CONTRACT("QUE-001/C1", 1, (n.queue_count == (((n.queue1 != 0) ? 1 : 0) + ((n.queue2 != 0) ? 1 : 0)))) \
    CONTRACT("QUE-002/C1", ((!D_QueueClear) && D_QueueOn && (!D_QueueGo) && (!D_QueueDrop)), ((n.queue1 == p.queue1) && (n.queue1_two == p.queue1_two) && (n.queue1_strength == p.queue1_strength))) \
    CONTRACT("QUE-002/C2", ((!D_QueueClear) && (D_QueueGo || D_QueueDrop) && (p.queue2 != 0)), ((n.queue1 == p.queue2) && (n.queue1_two == p.queue2_two) && (n.queue1_strength == p.queue2_strength))) \
    CONTRACT("QUE-002/C3", ((!D_QueueClear) && D_QueueFirst), ((!(n.queue1 == 1) == !D_EspressoValid) && (!(n.queue1 == 2) == !(D_AmericanoValid && (!D_EspressoValid))) && (!(n.queue1 == 3) == !((!D_EspressoValid) && (!D_AmericanoValid))) && (n.queue1_two == n.two_cup_sw) && (n.queue1_strength == D_QueueNewStrength))) \
    CONTRACT("QUE-002/C4", (D_QueueClear || (!((D_QueueOn && (!D_QueueGo) && (!D_QueueDrop)) || ((D_QueueGo || D_QueueDrop) && (p.queue2 != 0)) || D_QueueFirst))), ((n.queue1 == 0) && (n.queue1_two == 0) && (n.queue1_strength == 0))) \
    CONTRACT("QUE-003/C1", ((!D_QueueClear) && (!D_QueueGo) && (!D_QueueDrop) && (p.queue2 != 0)), ((n.queue2 == p.queue2) && (n.queue2_two == p.queue2_two) && (n.queue2_strength == p.queue2_strength))) \
    CONTRACT("QUE-003/C2", ((!D_QueueClear) && (!D_QueueGo) && (!D_QueueDrop) && D_QueueAdd && D_QueueOn), ((!(n.queue2 == 1) == !D_EspressoValid) && (!(n.queue2 == 2) == !(D_AmericanoValid && (!D_EspressoValid))) && (!(n.queue2 == 3) == !((!D_EspressoValid) && (!D_AmericanoValid))) && (n.queue2_two == n.two_cup_sw) && (n.queue2_strength == D_QueueNewStrength))) \
    CONTRACT("QUE-003/C3", (D_QueueClear || D_QueueGo || D_QueueDrop || ((p.queue2 == 0) && (!(D_QueueAdd && D_QueueOn)))), ((n.queue2 == 0) && (n.queue2_two == 0) && (n.queue2_strength == 0))) \
    CONTRACT("QUE-004/C1", ((n.phase != 0) && (p.phase == 0) && D_QueueGo), (n.cup_strength == p.queue1_strength)) \
    CONTRACT("QUE-004/C2", ((n.phase != 0) && (p.phase == 0) && (!D_QueueGo)), (n.cup_strength == 0)) \
    CONTRACT("QUE-004/C3", ((n.phase != 0) && (p.phase != 0)), (n.cup_strength == p.cup_strength)) \
    CONTRACT("QUE-004/C4", (n.phase == 0), (n.cup_strength == 0)) \
    CONTRACT("QUE-005/C1", ((n.queue1 != 0) && (n.phase == 0) && (p.phase == 0) && (p.fault_code == 0) && (!D_QueueUse) && ((p.queue_wait_ms == 0) || D_QueueStuck)), (n.queue_ms == imin((p.queue_ms + 100), 5000))) \
    CONTRACT("QUE-005/C2", (!((n.queue1 != 0) && (n.phase == 0) && (p.phase == 0) && (p.fault_code == 0) && (!D_QueueUse))), (n.queue_ms == 0)) \
    CONTRACT("QUE-005/C3", ((n.queue1 != 0) && (n.phase == 0) && (p.phase == 0) && (p.fault_code == 0) && (!D_QueueUse) && (p.queue_wait_ms > 0) && (!D_QueueStuck)), (n.queue_ms == imax(imin((p.queue_ms + 100), n.bin_ok_ms), 0))) \
    CONTRACT("QUE-005/C4", 1, (n.bin_ok_ms == ((D_TrayBad || D_GroundsBad) ? (0 - 100) : imin((p.bin_ok_ms + 100), 5000)))) \
    CONTRACT("QUE-006/C1", (D_QueueStuck && (n.queue1 != 0)), (n.queue_wait_ms == imin((p.queue_wait_ms + 100), 180000))) \
    CONTRACT("QUE-006/C2", (!(D_QueueStuck && (n.queue1 != 0))), (n.queue_wait_ms == 0)) \
    CONTRACT("QUE-007/C1", 1, (n.cancel_seen == n.btn_cancel)) \
    CONTRACT("QUE-P1", 1, ((!((p.phase != 0) && (p.off_pending == 0) && (p.queue_count < 2) && (D_EspressoValid || D_AmericanoValid || D_LatteValid) && (!D_PowerPress) && (!D_CancelPress) && (!D_LatteCooling) && (n.machine_state != 0)) || (n.queue_count == (p.queue_count + 1))) && D_QueueOk)) \
    CONTRACT("QUE-P2", 1, ((!((p.queue_count > 0) && (p.phase == 0) && (n.phase != 0)) || ((p.machine_state == 2) && (p.queue_ms >= 4900) && ((p.queue_wait_ms == 0) || (n.bin_ok_ms >= 5000)))) && (!((p.queue_wait_ms > 0) && (n.queue_wait_ms == 0)) || (n.queue_ms <= imax(n.bin_ok_ms, 0))) && (!(((p.phase != 0) && (n.phase == 0)) || (p.service_state == 1 || p.service_state == 2 || p.service_state == 3 || p.service_state == 4) || (p.milk == 5)) || (n.queue_ms == 0)) && (n.queue_ms <= (p.queue_ms + 100)) && (!((n.queue_count > 0) && (n.machine_state == 2)) || ((n.valve_brew == 0) && (n.valve_hot_water == 0) && (n.valve_steam == 0) && (n.valve_milk == 0))) && D_QueueOk)) \
    CONTRACT("QUE-P3", 1, ((!((p.queue1 != 0) && (p.phase == 0) && (n.phase != 0)) || ((n.two_cup == p.queue1_two) && (!(p.queue1 == 1) == !(n.drink_type == 1)) && (!(p.queue1 == 2) == !(n.drink_type == 2)) && (!(p.queue1 == 3) == !(n.latte_active == 1)))) && (!(n.queue_count < p.queue_count) || (D_CancelPress || D_PowerPress || D_AutoOff || (n.machine_state == 0) || ((p.phase == 0) && (n.phase != 0)) || (p.queue_wait_ms >= 180000) || ((p.queue1 == 3) && ((n.milk_present == 0) || D_CleanDue)))) && D_QueueOk)) \
    CONTRACT("QUE-P4", 1, ((!D_CancelPress || (n.queue_count == 0)) && (!(D_CancelPress && (p.phase != 0) && (n.phase == 0)) || (D_CupDone || D_WorkStop || (n.fault_code == 4))))) \
    CONTRACT("RIN-001/C1", D_StartDue, (n.rinse == 1)) \
    CONTRACT("RIN-002/C1", (D_StartHeated && D_RinseOk), ((n.rinse == 4) && (n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("RIN-003/C1", (D_StartHeated && (!D_RinseOk) && (!D_RinseSkip)), ((n.rinse == 3) && (n.machine_state == 1))) \
    CONTRACT("RIN-004/C1", ((p.rinse == 4) && D_RinseDone && (!D_PowerPress) && (!D_WorkStop) && (n.boiler_temp_dc >= 880)), (n.machine_state == 2)) \
    CONTRACT("RIN-004/C2", ((p.rinse == 4) && D_RinseDone && (!D_PowerPress) && (!D_WorkStop) && (n.boiler_temp_dc < 880)), (n.machine_state == 1)) \
    CONTRACT("RIN-005/C1", D_OffCooling, ((n.rinse == 5) && (n.service_state == 5))) \
    CONTRACT("RIN-006/C1", (D_OffTurn && D_RinseOk), ((n.rinse == 7) && (n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("RIN-007/C1", (D_OffTurn && (!D_RinseOk) && (!D_OffTimeout)), ((n.rinse == 6) && (n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("RIN-008/C1", D_OffTimeout, (n.machine_state == 0)) \
    CONTRACT("RIN-009/C1", ((p.rinse == 7) && D_RinseDone), (n.machine_state == 0)) \
    CONTRACT("RIN-010/C1", D_RinseStay, ((n.rinse == p.rinse) && (n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("RIN-011/C1", ((p.rinse == 4) && D_PowerPress), (n.machine_state == 0)) \
    CONTRACT("RIN-012/C1", ((!D_StartDue) && (!D_StartCooling) && (!(D_StartHeated && (!D_RinseSkip))) && (!D_OffCooling) && (!D_RinseStay) && (!D_OwedRinse) && (!(D_OffTurn && (!D_OffTimeout)))), (n.rinse == 0)) \
    CONTRACT("RIN-013/C1", (n.rinse == 4 || n.rinse == 7), (n.rinse_active == 1)) \
    CONTRACT("RIN-013/C2", (!(n.rinse == 4 || n.rinse == 7)), (n.rinse_active == 0)) \
    CONTRACT("RIN-014/C1", ((n.rinse_active == 1) && (p.rinse_active == 1)), (n.rinse_dml == imin((p.rinse_dml + n.flow_dml), 320))) \
    CONTRACT("RIN-014/C2", (!((n.rinse_active == 1) && (p.rinse_active == 1))), (n.rinse_dml == 0)) \
    CONTRACT("RIN-015/C1", (n.rinse != p.rinse), (n.rinse_ms == 0)) \
    CONTRACT("RIN-015/C2", (!(n.rinse != p.rinse)), (n.rinse_ms == imin((p.rinse_ms + 100), 60000))) \
    CONTRACT("RIN-016/C1", ((n.machine_state != 0) && (p.machine_state != 0) && ((p.coffee_made == 1) || ((n.phase == 4) && (n.valve_brew == 1)))), (n.coffee_made == 1)) \
    CONTRACT("RIN-016/C2", (!((n.machine_state != 0) && (p.machine_state != 0) && ((p.coffee_made == 1) || ((n.phase == 4) && (n.valve_brew == 1))))), (n.coffee_made == 0)) \
    CONTRACT("RIN-017/C1", ((n.machine_state != 0) && ((p.ready_seen == 1) || (n.machine_state == 2))), (n.ready_seen == 1)) \
    CONTRACT("RIN-017/C2", (!((n.machine_state != 0) && ((p.ready_seen == 1) || (n.machine_state == 2)))), (n.ready_seen == 0)) \
    CONTRACT("RIN-018/C1", (((n.machine_state == 1 || n.machine_state == 2) || (n.idle_cool == 1)) && ((p.machine_state == 1 || p.machine_state == 2) || (p.idle_cool == 1)) && (p.ready_seen == 1) && (!D_OwedRinse)), (n.idle_ms == imin((p.idle_ms + 100), 1800000))) \
    CONTRACT("RIN-018/C2", ((!(((n.machine_state == 1 || n.machine_state == 2) || (n.idle_cool == 1)) && ((p.machine_state == 1 || p.machine_state == 2) || (p.idle_cool == 1)) && (p.ready_seen == 1) && (!D_OwedRinse))) && (p.ready_seen == 1) && (n.machine_state != 0) && (D_OwedRinse || (n.rinse == 2 || n.rinse == 4) || (p.rinse == 2 || p.rinse == 4))), (n.idle_ms == p.idle_ms)) \
    CONTRACT("RIN-018/C3", ((!(((n.machine_state == 1 || n.machine_state == 2) || (n.idle_cool == 1)) && ((p.machine_state == 1 || p.machine_state == 2) || (p.idle_cool == 1)) && (p.ready_seen == 1) && (!D_OwedRinse))) && (!((p.ready_seen == 1) && (n.machine_state != 0) && (D_OwedRinse || (n.rinse == 2 || n.rinse == 4) || (p.rinse == 2 || p.rinse == 4))))), (n.idle_ms == 0)) \
    CONTRACT("RIN-019/C1", (n.rinse == 1 || n.rinse == 3), ((n.machine_state == 1) && (n.coffee_made == 0))) \
    CONTRACT("RIN-019/C2", (n.rinse == 4 || n.rinse == 6 || n.rinse == 7), ((n.machine_state == 3) && (n.service_state == 0))) \
    CONTRACT("RIN-019/C3", (n.rinse == 4 || n.rinse == 2), (n.coffee_made == 0)) \
    CONTRACT("RIN-019/C4", (n.rinse == 5 || n.rinse == 2), (n.service_state == 5)) \
    CONTRACT("RIN-020/C1", ((p.rinse == 5 || p.rinse == 6) && D_PowerPress), (n.machine_state == 0)) \
    CONTRACT("RIN-021/C1", (D_RinseSkip && (n.boiler_temp_dc >= 880)), (n.machine_state == 2)) \
    CONTRACT("RIN-021/C2", (D_RinseSkip && (n.boiler_temp_dc < 880)), (n.machine_state == 1)) \
    CONTRACT("RIN-022/C1", D_StartCooling, ((n.rinse == 2) && (n.service_state == 5))) \
    CONTRACT("RIN-023/C1", ((n.machine_state != 0) && (D_RinseSkip || ((p.machine_state != 0) && (p.rinse_owed == 1) && (!D_OwedRinse)))), (n.rinse_owed == 1)) \
    CONTRACT("RIN-023/C2", (!((n.machine_state != 0) && (D_RinseSkip || ((p.machine_state != 0) && (p.rinse_owed == 1) && (!D_OwedRinse))))), (n.rinse_owed == 0)) \
    CONTRACT("RIN-023/C3", (n.rinse_owed == 1), ((n.rinse == 0) && (n.phase == 0) && (n.coffee_made == 0))) \
    CONTRACT("RIN-024/C1", D_OwedRinse, ((n.rinse == 3) && (n.machine_state == 1))) \
    CONTRACT("RIN-P6", 1, ((!((n.rinse_owed == 1) || (p.rinse_owed == 1)) || (n.phase == 0)) && D_StateOk)) \
    CONTRACT("RIN-P1", 1, ((!((p.coffee_made == 1) && (n.machine_state == 0) && (!D_WorkStop)) || (((p.rinse == 7) && D_RinseDone) || D_OffTimeout || ((p.rinse == 5 || p.rinse == 6) && D_PowerPress) || (p.bean_ms > 0) || D_DescaleIdleOff)) && D_StateOk)) \
    CONTRACT("RIN-P2", 1, ((!((p.rinse == 1 || p.rinse == 2 || p.rinse == 3) && ((n.machine_state == 2) || (n.phase != 0))) || ((p.bean_ms > 0) || (n.fault_code == 4))) && D_StateOk)) \
    CONTRACT("RIN-P3", 1, ((!(n.rinse_active == 1) || ((n.unit_at_home == 1) && (n.unit_motor == 0) && (n.tank_present == 1) && (n.tray_present == 1) && (n.rinse_dml < 300) && (n.rinse_ms < 60000))) && D_StateOk)) \
    CONTRACT("RIN-P4", 1, ((!(n.ready_seen == 1) || (n.idle_ms < 1800000)) && D_StateOk)) \
    CONTRACT("RIN-P5", 1, ((!((n.rinse_active == 1) && ((p.service_state != 0) || (p.latte_active == 1))) || (n.boiler_temp_dc <= 950)) && D_StateOk)) \
    CONTRACT("SAFE-003/C1", (D_SameMove && (!D_BackStart) && (!D_BackEnd) && (n.unit_paused == 0)), (n.move_ms == imin(D_MoveTime, 8000))) \
    CONTRACT("SAFE-003/C2", (!(D_SameMove && (!D_BackStart) && (!D_BackEnd) && (n.unit_paused == 0))), (n.move_ms == 0)) \
    CONTRACT("SAFE-004/C1", ((n.machine_state == 3) && (n.service_state == 0) && (p.phase == 4) && (D_StepTime >= D_BrewLimit)), (n.phase == 5)) \
    CONTRACT("SAFE-005/C1", ((n.machine_state == 3) && (n.service_state == 0) && (p.phase == 4) && (!D_BrewHold) && (n.unit_at_press == 0)), (n.phase == 5)) \
    CONTRACT("SAFE-006/C1", D_SwitchFault, (n.machine_state == 0)) \
    CONTRACT("SAFE-007/C1", D_HeatFail, (n.machine_state == 0)) \
    CONTRACT("SAFE-P1", 1, (!((n.valve_brew == 1) && (n.rinse_active == 0)) || (n.phase_ms < ((n.two_cup == 1) ? 120000 : 60000)))) \
    CONTRACT("SAFE-P2", 1, ((!(n.unit_motor != 0) || (n.move_ms < 8000)) && D_StateOk)) \
    CONTRACT("SAFE-P3", 1, ((!((n.boiler_temp_dc <= 0) || (n.boiler_temp_dc > 1450)) || ((n.heater_on == 0) && (n.valve_brew == 0) && (n.valve_steam == 0))) && D_StateOk)) \
    CONTRACT("SVC-001/C1", ((p.machine_state == 2) && D_HotWaterOrder && (!D_EspressoOrder) && (!D_AmericanoOrder) && (!D_LatteOrder) && (!D_PowerPress) && (!D_OwedRinse) && (!D_WorkStop)), (n.service_state == 1)) \
    CONTRACT("SVC-002/C1", ((p.machine_state == 2) && D_SteamOrder && (!D_EspressoOrder) && (!D_AmericanoOrder) && (!D_LatteOrder) && (!D_HotWaterOrder) && (!D_PowerPress) && (!D_OwedRinse) && (!D_WorkStop)), (n.service_state == 2)) \
    CONTRACT("SVC-003/C1", (n.service_state != 0), (n.machine_state == 3)) \
    CONTRACT("SVC-003/C2", (n.machine_state != 3), (n.service_state == 0)) \
    CONTRACT("SVC-004/C1", ((p.machine_state == 3) && (p.service_state == 0) && (!D_LatteCooling) && (!D_OffCooling) && (!D_DescaleDone)), (n.service_state == 0)) \
    CONTRACT("SVC-005/C1", ((p.service_state == 1) && (!D_PowerPress) && (!D_WorkStop) && (!D_HotWaterDone)), (n.service_state == 1)) \
    CONTRACT("SVC-006/C1", (D_ServiceDone && (!D_PowerPress) && (!D_AutoOff) && (!D_WorkStop) && (!D_WashStart) && (n.return_wait == 0) && (n.boiler_temp_dc >= 880)), (n.machine_state == 2)) \
    CONTRACT("SVC-007/C1", (D_ServiceDone && (!D_PowerPress) && (!D_AutoOff) && (!D_WorkStop) && (!D_WashStart) && ((n.boiler_temp_dc < 880) || (n.return_wait == 1))), (n.machine_state == 1)) \
    CONTRACT("SVC-008/C1", ((p.service_state != 0) && (p.rinse != 5) && (D_PowerPress || D_AutoOff) && (!D_RinseNeeded)), (n.machine_state == 0)) \
    CONTRACT("SVC-009/C1", ((p.service_state == 2) && (!D_PowerPress) && (!D_WorkStop) && (!D_SteamEnd) && (n.boiler_temp_dc < 1300)), (n.service_state == 2)) \
    CONTRACT("SVC-010/C1", ((p.service_state == 2) && (!D_PowerPress) && (!D_WorkStop) && (!D_SteamEnd) && (n.boiler_temp_dc >= 1300)), (n.service_state == 3)) \
    CONTRACT("SVC-011/C1", (D_SteamEnd && (!D_PowerPress) && (!D_WorkStop) && (n.boiler_temp_dc > 950)), (n.service_state == 5)) \
    CONTRACT("SVC-012/C1", ((p.service_state == 3) && D_SteamPress && (!D_PowerPress) && (!D_WorkStop)), (n.service_state == 4)) \
    CONTRACT("SVC-014/C1", ((p.service_state == 3) && (!D_PowerPress) && (!D_WorkStop) && (!D_SteamPress) && (!D_SteamEnd)), (n.service_state == 3)) \
    CONTRACT("SVC-015/C1", ((p.service_state == 4) && (!D_PowerPress) && (!D_WorkStop) && (!D_SteamEnd)), (n.service_state == 4)) \
    CONTRACT("SVC-016/C1", ((p.service_state == 5) && D_SteamAgain && (!D_PowerPress) && (!D_WorkStop)), (n.service_state == 2)) \
    CONTRACT("SVC-017/C1", ((p.service_state == 5) && (!D_PowerPress) && (!D_AutoOff) && (!D_WorkStop) && (!D_SteamAgain) && (n.boiler_temp_dc > 950)), (n.service_state == 5)) \
    CONTRACT("SVC-018/C1", ((p.machine_state == 0) && D_PowerPress && (n.boiler_temp_dc > 950) && (!D_WorkStop) && (!D_DescalePending)), (n.service_state == 5)) \
    CONTRACT("SVC-019/C1", ((n.service_state == 2) && (!D_HeatHold) && (n.boiler_temp_dc < 1300)), (n.heater_on == 1)) \
    CONTRACT("SVC-020/C1", ((n.service_state == 2 || n.service_state == 3 || n.service_state == 4) && (n.boiler_temp_dc >= 1300)), (n.heater_on == 0)) \
    CONTRACT("SVC-021/C1", ((n.service_state == 3 || n.service_state == 4) && (!D_HeatHold) && (n.boiler_temp_dc < 1290)), (n.heater_on == 1)) \
    CONTRACT("SVC-022/C1", ((n.service_state == 3 || n.service_state == 4) && (!D_HeatHold) && (n.boiler_temp_dc >= 1290) && (n.boiler_temp_dc < 1300)), (n.heater_on == p.heat_want)) \
    CONTRACT("SVC-023/C1", (n.service_state == 5), (n.heater_on == 0)) \
    CONTRACT("SVC-024/C1", ((n.service_state == 5) && (!D_WaterLow) && (!D_TrayBad)), (n.flush_on == 1)) \
    CONTRACT("SVC-024/C2", (!((n.service_state == 5) && (!D_WaterLow) && (!D_TrayBad))), (n.flush_on == 0)) \
    CONTRACT("SVC-025/C1", ((n.pump_on == 1) && (p.pump_on == 1) && (n.flow_dml == 0)), (n.dry_ms == imin((p.dry_ms + 100), 3000))) \
    CONTRACT("SVC-025/C2", (!((n.pump_on == 1) && (p.pump_on == 1) && (n.flow_dml == 0))), (n.dry_ms == 0)) \
    CONTRACT("SVC-026/C1", ((n.service_state == 1) || (n.flush_on == 1) || ((n.pour == 2) && (!D_BrewHold)) || (n.milk == 5) || (n.descale_pump == 1)), (n.valve_hot_water == 1)) \
    CONTRACT("SVC-026/C2", (!((n.service_state == 1) || (n.flush_on == 1) || ((n.pour == 2) && (!D_BrewHold)) || (n.milk == 5) || (n.descale_pump == 1))), (n.valve_hot_water == 0)) \
    CONTRACT("SVC-027/C1", ((n.service_state == 4) || ((n.milk == 3) && (!D_BrewHold))), (n.valve_steam == 1)) \
    CONTRACT("SVC-027/C2", (!((n.service_state == 4) || ((n.milk == 3) && (!D_BrewHold)))), (n.valve_steam == 0)) \
    CONTRACT("SVC-028/C1", ((n.service_state == 1) && (p.service_state == 1)), (n.hot_water_dml == imin((p.hot_water_dml + n.flow_dml), 2020))) \
    CONTRACT("SVC-028/C2", (!((n.service_state == 1) && (p.service_state == 1))), (n.hot_water_dml == 0)) \
    CONTRACT("SVC-029/C1", (n.service_state != p.service_state), (n.service_ms == 0)) \
    CONTRACT("SVC-029/C2", (!(n.service_state != p.service_state)), (n.service_ms == imin((p.service_ms + 100), 300000))) \
    CONTRACT("SVC-030/C1", 1, (n.hot_water_seen == n.btn_hot_water)) \
    CONTRACT("SVC-031/C1", 1, (n.steam_seen == n.btn_steam)) \
    CONTRACT("SVC-P1", 1, (!((n.machine_state == 2) && ((p.service_state == 2 || p.service_state == 3 || p.service_state == 4 || p.service_state == 5) || (p.machine_state == 0) || (p.latte_active == 1) || (p.fault_code == 1 || p.fault_code == 2 || p.fault_code == 3) || (p.descale != 0))) || (n.boiler_temp_dc <= 950))) \
    CONTRACT("SVC-P2", 1, ((!((n.valve_steam == 1) && (p.valve_steam == 0)) || (((p.service_state == 3) && D_SteamPress) || ((p.latte_active == 1) && (n.latte_active == 1)))) && D_StateOk)) \
    CONTRACT("SVC-P3", 1, ((!((n.valve_hot_water == 1) && (p.valve_hot_water == 0)) || (((p.machine_state == 2) && D_HotWaterPress) || ((n.service_state == 5) && (p.service_state != 5)) || ((n.service_state == 5) && ((p.tank_present == 0) || (p.tank_level_ml < 100) || (p.tray_present == 0) || (p.tray_full == 1)) && (!D_WaterLow) && (!D_TrayBad)) || ((n.drink_type == 2) && (p.phase == 5) && (n.phase == 6)) || ((n.drink_type == 2) && ((p.tray_present == 0) || (p.grounds_present == 0)) && (!D_BrewHold)) || ((n.milk == 5) && (p.milk != 5)) || ((n.machine_state == 3) && (n.descale == 1 || n.descale == 4)))) && D_StateOk)) \
    CONTRACT("SVC-P4", 1, (!(n.service_state == 1 || n.service_state == 4) || (n.service_ms < 120000))) \
    CONTRACT("SVC-P5", 1, ((!((n.service_state == 3) && (p.service_state != 3)) || (n.boiler_temp_dc >= 1300)) && (!((n.service_state == 3) && (n.boiler_temp_dc < 1250) && (!D_HeatHold)) || (n.heater_on == 1)))) \
    CONTRACT("SVC-P6", 1, (!(n.service_state == 1) || (n.hot_water_dml < 2000))) \
    CONTRACT("SVC-P7", 1, ((!(n.boiler_temp_dc >= 1300) || (n.heater_on == 0)) && (!(n.boiler_temp_dc > 1450) || (n.service_state == 0)))) \
    CONTRACT("SVC-P8", 1, ((!(n.service_state == 2) || (n.service_ms < 300000)) && (!(n.service_state == 3) || (n.service_ms < 180000)))) \
    CONTRACT("SVC-P9", 1, (((n.valve_brew + n.valve_hot_water) == n.pump_on) && D_StateOk)) \
    CONTRACT("SVC-P10", 1, ((!((n.valve_hot_water == 1) && (n.service_state != 1) && (n.drink_type != 2) && (n.milk != 5) && (!D_Descaling)) || ((n.boiler_temp_dc > 950) && (n.heater_on == 0))) && D_StateOk)) \
    CONTRACT("SUP-001/C1", ((n.machine_state != 0) && (D_WaterLow || (n.notice_ms > 0) || D_QueueShort)), (n.need_water == 1)) \
    CONTRACT("SUP-001/C2", (!((n.machine_state != 0) && (D_WaterLow || (n.notice_ms > 0) || D_QueueShort))), (n.need_water == 0)) \
    CONTRACT("SUP-002/C1", ((n.machine_state != 0) && D_TrayBad), (n.need_tray == 1)) \
    CONTRACT("SUP-002/C2", (!((n.machine_state != 0) && D_TrayBad)), (n.need_tray == 0)) \
    CONTRACT("SUP-003/C1", ((n.machine_state != 0) && (n.grounds_count >= 10)), (n.need_grounds == 1)) \
    CONTRACT("SUP-003/C2", (!((n.machine_state != 0) && (n.grounds_count >= 10))), (n.need_grounds == 0)) \
    CONTRACT("SUP-004/C1", (n.grounds_present == 0), (n.grounds_out_ms == imin((p.grounds_out_ms + 100), 5000))) \
    CONTRACT("SUP-004/C2", (n.grounds_present == 1), (n.grounds_out_ms == 0)) \
    CONTRACT("SUP-005/C1", ((n.phase != 0) && ((p.cup_ground == 1) || (n.grinder_on == 1) || (n.phase == 3))), (n.cup_ground == 1)) \
    CONTRACT("SUP-005/C2", (!((n.phase != 0) && ((p.cup_ground == 1) || (n.grinder_on == 1) || (n.phase == 3)))), (n.cup_ground == 0)) \
    CONTRACT("SUP-006/C1", (D_BinEmptied && (p.cup_ground == 1) && (n.phase == 0)), (n.grounds_count == (1 + p.two_cup))) \
    CONTRACT("SUP-006/C2", (D_BinEmptied && (!((p.cup_ground == 1) && (n.phase == 0)))), (n.grounds_count == 0)) \
    CONTRACT("SUP-006/C3", ((!D_BinEmptied) && (p.cup_ground == 1) && (n.phase == 0)), (n.grounds_count == imin(((p.grounds_count + 1) + p.two_cup), 10))) \
    CONTRACT("SUP-006/C4", ((!D_BinEmptied) && (!((p.cup_ground == 1) && (n.phase == 0)))), (n.grounds_count == p.grounds_count)) \
    CONTRACT("SUP-007/C1", ((p.machine_state == 2) && D_EspressoPress && (D_WaterLow || D_TrayBad || D_GroundsBad || (n.fault_code != 0))), (n.phase == 0)) \
    CONTRACT("SUP-008/C1", ((p.machine_state == 2) && D_HotWaterPress && (D_WaterLow || D_TrayBad)), (n.service_state != 1)) \
    CONTRACT("SUP-009/C1", ((n.machine_state == 3) && (n.service_state == 0) && (p.phase == 1 || p.phase == 2 || p.phase == 3) && (n.tank_present == 0)), (n.phase == 6)) \
    CONTRACT("SUP-010/C1", ((n.machine_state == 3) && (n.service_state == 0) && (p.phase == 4) && (n.tank_present == 0)), (n.phase == 5)) \
    CONTRACT("SUP-011/C1", ((p.machine_state == 2) && D_AmericanoPress && (!D_EspressoOrder) && (!D_LatteOrder) && (!D_QueueGo) && (D_WaterLow || D_AmericanoShort || D_TrayBad || D_GroundsBad || (n.fault_code != 0))), (n.phase == 0)) \
    CONTRACT("SUP-012/C1", ((p.machine_state == 2) && D_AmericanoShort && (!D_PowerPress) && (!D_AutoOff) && (!D_EspressoOrder) && (!D_WorkStop)), (n.notice_ms == 5000)) \
    CONTRACT("SUP-012/C2", ((!((p.machine_state == 2) && D_AmericanoShort && (!D_PowerPress) && (!D_AutoOff) && (!D_EspressoOrder) && (!D_WorkStop))) && (n.machine_state == 0)), (n.notice_ms == 0)) \
    CONTRACT("SUP-012/C3", ((!((p.machine_state == 2) && D_AmericanoShort && (!D_PowerPress) && (!D_AutoOff) && (!D_EspressoOrder) && (!D_WorkStop))) && (n.machine_state != 0)), (n.notice_ms == imax((p.notice_ms - 100), 0))) \
    CONTRACT("SUP-P1", 1, ((!(n.tank_present == 0) || (n.pump_on == 0)) && (!((n.tank_level_ml < 100) && (n.pump_on == 1) && (p.pump_on == 0)) || ((p.phase != 0) || ((n.descale == 1 || n.descale == 4) && (p.descale_dml > 0)))))) \
    CONTRACT("SUP-P2", 1, ((!(n.tray_present == 0) || (n.pump_on == 0)) && (!((n.tray_full == 1) && (n.service_state == 5)) || (n.valve_hot_water == 0)))) \
    CONTRACT("SUP-P3", 1, ((!(n.grinder_on == 1) || (n.grounds_present == 1)) && (!(n.phase != 0) || (n.grounds_count <= 9)))) \
    CONTRACT("SUP-P4", 1, (!((n.phase != 0) && (n.unit_motor == 2)) || (n.grounds_present == 1))) \
    CONTRACT("SUP-P5", 1, (!((p.machine_state == 2) && (D_EspressoPress || D_AmericanoPress) && (n.machine_state == 1 || n.machine_state == 2)) || ((n.need_water == 1) || (n.need_tray == 1) || (n.need_grounds == 1) || (n.grounds_present == 0) || (n.fault_code != 0) || ((n.machine_state == 1) && (n.rinse == 3)) || D_QueueOn))) \
    CONTRACT("SUP-P6", 1, (!((p.machine_state == 2) && D_SteamPress && (n.machine_state != 0) && (!D_HardFault) && (n.rinse != 3) && (!D_QueueLock)) || (n.machine_state == 3))) \
    /* 끝 */
