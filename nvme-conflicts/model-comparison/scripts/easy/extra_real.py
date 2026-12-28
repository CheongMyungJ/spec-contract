"""The real conflicts nobody planted, merged by hand (after the results were known). Which model named each."""
from itertools import combinations
from math import comb
X = {"N-03 온도로 멈춘 sanitize": "osh", "T1-04 연결 안 된 네임스페이스까지 포맷": "oh", "T1-04 포맷 중 Offline": "6os", "T2-03 펌웨어 교체로 멈춘 시간": "6", "T2-03 완료 응답을 산 증거로 셈": "6", "T2-08 한 번에 한 묶음": "6os",
     "T3-02 진행 중 sanitize": "o", "T3-02 자체 시험": "os", "T3-02 5초 안 복구": "6o", "T3-05 부 컨트롤러 스트림 없음": "6osh", "T3-05 전송 크기 512KiB": "6osh", "T3-06 예약 변경이 쓰기를 기다림": "6osh", "T3-06 Security Receive": "o", "T3-06 Compare and Write": "s", "T3-08 포맷 뒤 옛 데이터": "6oh", "T3-08 예약 10초와 포맷 8초": "6"}
N = {"6": "reference", "o": "previous", "s": "middle", "h": "small"}   # T1-04 Offline: the 기준 모델 wording was judged false, the same point of the others real; counted for 기준 모델
print(len(X), {N[m]: sum(m in v for v in X.values()) for m in N})
for a, b in combinations(N, 2):
    p, q = sum(a in v and b not in v for v in X.values()), sum(b in v and a not in v for v in X.values()); n = p + q; print(N[a], "only", p, N[b], "only", q, "one-sided p", round(sum(comb(n, k) for k in range(max(p, q), n + 1)) / 2 ** n, 3))
