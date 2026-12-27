"""가상 기기: 차가 쓰는 전류와 커넥터 온도를 단순하게 흉내 낸다. 나머지 입력은 시험이 정한다."""

ROOM_DC = 250


class Plant:
    def __init__(self, x):
        self.temp = {}
        for c in "ab":
            if hasattr(x, f"meas_{c}_da"):
                setattr(x, f"meas_{c}_da", 0)
            if hasattr(x, f"temp_{c}_dc"):
                self.temp[c] = float(ROOM_DC)
                setattr(x, f"temp_{c}_dc", ROOM_DC)
        self.sides = [c for c in "ab" if hasattr(x, f"meas_{c}_da")]

    def set(self, name, value):
        if name.startswith("temp_") and name[5] in self.temp:
            self.temp[name[5]] = float(value)

    def step(self, x, y):
        for c in self.sides:
            # 릴레이가 붙어 있고 차가 충전을 요구하면 내준 만큼 쓴다
            on = getattr(y, f"relay_{c}", 0) and getattr(x, f"car_{c}") == 2
            draw = getattr(y, f"offer_{c}_da", 0) if on else 0
            setattr(x, f"meas_{c}_da", draw)
            if c in self.temp:
                # 32A에서 45도로 올라가는 1차 지연
                self.temp[c] += (ROOM_DC + draw * 0.625 - self.temp[c]) / 3000
                setattr(x, f"temp_{c}_dc", int(self.temp[c]))
