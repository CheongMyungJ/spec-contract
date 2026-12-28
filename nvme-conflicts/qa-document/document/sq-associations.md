# SQ Associations

I/O Submission Queue를 만들 때 NVM Set과 연결해, 그 큐의 명령이 어느 NVM Set을 쓰는지 컨트롤러에 미리 알리는 선택 기능이다. [8.23]

## 지원하지 않음

`[결정]` [NVM Set이 하나뿐이라](nvm-sets.md#지원-범위와-구성) 연결로 구별할 것이 없다. [Predictable Latency Mode](predictable-latency.md)는 이 기능 없이도 동작한다. [8.23]

| 대상 | 처리 |
|---|---|
| [CTRATT](identify-controller.md#ctratt-바이트-9996) 비트 8 | 0 |
| Create I/O Submission Queue의 NVMSETID | [무시한다](queue-creation.md#필드). 값이 무엇이든 큐는 NVM Set과 연결되지 않는다 [5.4] |

Predictable Latency Mode를 켰을 때 NVM Set 안의 모든 네임스페이스의 I/O 명령이 같은 품질과 예측할 수 있는 지연을 보여야 한다는 요구는 이 기능과 관계없이 지킨다. [8.18, 8.23] [predictable-latency.md](predictable-latency.md)를 따른다.

## 지원하게 되면

- CTRATT의 다음 비트가 모두 1이어야 한다. [8.23]
  - 비트 8 (SQ Associations)
  - 비트 2 (NVM Sets). 지금도 1이다
  - 비트 5 (Predictable Latency Mode). 지금도 1이다
- NVMSETID가 0h이면 연결하지 않는다. 0h가 아니면서 NVM Set List에 없으면 Invalid Field in Command로 중단한다. [5.4]
- 연결은 힌트이다. 호스트가 아래를 지키지 않아도 명령을 거절하지 않는다. 지연의 예측만 나빠질 수 있다. [8.23]

호스트는 다음을 지켜야 효과를 얻는다. [8.23]

- 모든 I/O Submission Queue를 저마다 어떤 NVM Set과 연결한다.
- I/O 명령은 그 네임스페이스가 있는 NVM Set과 연결된 큐로만 보낸다.
