# my_stl

`std::vector`, `std::list`, 그리고 멀티스레드 동시성 큐인 `concurrent_queue` 를 직접 구현해보는 연습용 저장소.

헤더에는 **선언만** 들어 있다. 구현은 직접 채우는 것이 과제이고,
`test.cpp` 가 채운 결과를 검증한다.

## 파일

| 파일 | 내용 |
|---|---|
| `my_vector_easy.hpp` | 쉬운 버전 벡터. `new T[n]`, `int` 인덱스, 복사 금지 |
| `my_list_easy.hpp` | 쉬운 버전 리스트. 단방향, sentinel 없음, 복사 금지 |
| `my_concurrent_queue_easy.hpp` | 쉬운 버전 동시성 큐. `std::deque` + 1 뮤텍스 + 1 조건변수, 블로킹/드레인 |
| `my_vector.hpp` | 본 버전 벡터. raw memory + placement new, capacity/reserve, 복사 |
| `my_list.hpp` | 본 버전 리스트. 양방향, sentinel, `node_base`/`node` 분리, const_iterator |
| `my_concurrent_queue.hpp` | 본 버전 동시성 큐. 링 버퍼 + 조건변수 분리(not_full/not_empty) + Move-only |
| `test.cpp` | 모두 검증하는 테스트. 컨테이너별 매크로로 켜고 끈다 |

각 헤더 맨 위에 "무엇을 왜 타협했는지", 맨 아래에 **불변식(invariant)** 과
**구현 순서** 를 적어뒀다. 막히면 거기부터 다시 읽을 것.

## 빌드와 실행

```sh
make vector-easy        # my_vector_easy 빌드 + 테스트 실행
make list-easy
make concurrent-easy    # my_concurrent_queue_easy (멀티스레딩)

make vector
make list
make concurrent         # my_concurrent_queue (멀티스레딩 완성형)
make concurrent-tsan    # ThreadSanitizer 로 데이터 레이스 검사

make                    # 전부 다
make clean
```

구현하지 않은 컨테이너를 켜면 **링크 에러**가 난다. 이건 정상이고,
링커가 뱉는 undefined symbol 목록이 곧 "아직 구현 안 한 함수 목록" 이다.
지금 작업 중인 것 하나만 돌리면 된다.

컴파일 플래그에 `-Wall -Wextra -g -fsanitize=address,undefined` 가 들어 있다.
포인터를 직접 다루는 과제라 잘못된 해제나 범위 초과를 실행 즉시 잡아준다.
동시성 버전의 경우 `make concurrent-tsan` 을 통해 `-fsanitize=thread` (TSan) 로
스레드 간 데이터 레이스를 직접 잡아낼 수 있다.

## 진행 순서

1. **`my_vector_easy`** — 재할당과 amortized O(1) push_back
2. **`my_list_easy`** — 노드 연결/해제, `head_`/`tail_` 동기화
3. **`my_concurrent_queue_easy`** — 뮤텍스 1개 + 조건변수 1개, 블로킹 push/pop, close 와 드레인
4. easy 들에 복사 생성자와 복사 대입 직접 추가해보기 (지금은 막혀 있다)
5. **`my_vector`** — raw memory 와 객체 수명 분리, capacity/reserve, Rule of 3
6. **`my_list`** — sentinel, 양방향 반복자, `template <bool IsConst>` const_iterator
7. **`my_concurrent_queue`** — 조건변수 분리(not_full/not_empty), 고정 링 버퍼 기반, move-only 타입 지원, TSan 무결성

easy 를 먼저 끝내고 본 버전으로 넘어가면, 본 버전의 설계 선택들이
각각 *어떤 문제를 풀려고 있는 것인지* 대응이 붙는다.

## 테스트가 잡아주는 것

단순 동작 확인 말고 실제로 틀리기 쉬운 지점들:

- **누수 / 이중 해제** — `counted` 계측 타입. 스코프를 벗어난 뒤 `alive != 0`
  이면 소멸자를 빠뜨린 것이고, 음수면 같은 객체를 두 번 파괴한 것이다.
- **성장 정책** — push_back 1000번에 재할당 20회 미만. 매번 늘리면 여기서 걸린다.
- **`reserve` 후 재할당 없음** — `data()` 포인터가 그대로인지로 확인한다.
- **불필요한 기본 생성 없음** — `my_vector<counted>` 에
  push 만 했는데 `default_ctor > 0` 이면 `new T[n]` 을 쓴 것이다. placement new 를 강제한다.
- **기본 생성자 없는 타입** — `my_vector<no_default>`, `my_concurrent_queue<no_default>`. `new T[]` 로 짜면 컴파일조차 안 된다.
- **자기 참조 push_back** — `v.push_back(v[0])`. 재할당 도중 원본이 파괴되면 깨진다.
- **깊은 복사와 자기 대입** — 복사본을 고쳐도 원본이 그대로여야 한다.
- **SPSC / MPMC 동시성 무결성** — 다수의 생산자/소비자 스레드가 동시에 접근해도 데이터 유실이나 중복이 없어야 한다.
- **종료 시 블록 해제** — 가득 차거나 빈 큐에서 대기 중인 모든 스레드가 `close()` 시 즉시 깨어나서 종료되어야 한다 (데드락 방지).
- **드레인(Drain) 시맨틱** — 닫힌 뒤에도 큐에 남아 있던 값은 모두 정상 전달된 뒤 `nullopt` 가 반환되어야 한다.
- **데이터 레이스 (TSan)** — `make concurrent-tsan` 실행 시 레이스가 없어야 한다.
- **`pop_front` 후 `tail_` 정리** — easy 리스트에서 가장 흔한 버그.
- **반복자 무효화** — 리스트는 `erase` 해도 지운 자리 말고는 반복자가 살아 있어야 한다.

## 나중 단계

여기까지 끝나면 이어서 해볼 것:

- 이동 생성자 / 이동 대입 (Rule of 5)
- 강한 예외 보장 — 재할당 중 예외가 나도 원본이 그대로여야 한다
- `std::move_if_noexcept` — 이동 생성자가 `noexcept` 가 아니면 왜 복사로 폴백해야 하는가
- `emplace_back` 과 완벽 전달
- `insert` / `erase` (vector 쪽)
- 범위 생성자와 `initializer_list` — `my_vector<int> v(10, 5)` 의 모호성 문제
- allocator 인지 컨테이너, `std::allocator_traits`
