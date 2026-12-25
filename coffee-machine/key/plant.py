"""단순한 커피머신 모형. 출력에 따라 보일러 온도, 유닛 위치, 유량, 물통 수위를 바꾼다."""

TRAVEL = 20      # 유닛이 끝에서 끝까지 가는 틱
FLOW = 5         # 펌프 유량, 0.1mL/틱
ROOM = 250


class Plant:
    def __init__(self, x):
        self.temp = float(x.boiler_temp_dc)
        self.pos = 0 if x.unit_at_home else TRAVEL if x.unit_at_press else TRAVEL // 2
        self.tank = hasattr(x, "tank_level_ml")
        self.level = float(x.tank_level_ml) if self.tank else 0.0

    def set(self, name, value):
        if name == "boiler_temp_dc":
            self.temp = float(value)
        elif name == "tank_level_ml":
            self.level = float(value)
        elif name == "unit_at_home":
            self.pos = 0 if value else TRAVEL // 2
        elif name == "unit_at_press":
            self.pos = TRAVEL if value else TRAVEL // 2

    def step(self, x, y):
        t = self.temp
        if y.heater_on:
            t += 4
        elif t > ROOM:
            t -= 0.2
        if y.unit_motor == 1:
            self.pos = min(TRAVEL, self.pos + 1)
        elif y.unit_motor == 2:
            self.pos = max(0, self.pos - 1)
        flow = 0
        if y.pump_on:
            hot = getattr(y, "valve_hot_water", 0)
            if (y.valve_brew or hot) and not (self.tank and (not x.tank_present or self.level <= 0)):
                flow = FLOW
                t -= 3 if hot else 1
                if self.tank:
                    self.level = max(0.0, self.level - FLOW / 10)
                    x.tank_level_ml = int(self.level)
        if getattr(y, "valve_steam", 0):
            t -= 2
        self.temp = t = max(t, 100.0)
        x.boiler_temp_dc = int(t)
        x.flow_dml = flow
        x.unit_at_home = 1 if self.pos <= 0 else 0
        x.unit_at_press = 1 if self.pos >= TRAVEL else 0
