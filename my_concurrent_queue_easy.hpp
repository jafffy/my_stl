#ifndef MY_CONCURRENT_QUEUE_EASY_HPP_
#define MY_CONCURRENT_QUEUE_EASY_HPP_

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>

// 연습용 쉬운 버전 멀티스레드 Bounded Queue.
// 동시성에만 집중할 수 있도록 의도적으로 단순화한 부분:
//   1) 내부 저장소로 std::deque<T> 를 사용한다.
//      따라서 메모리 할당, 슬롯 수명, 링 버퍼 인덱스 산술을 신경 쓰지 않아도 된다.
//   2) 조건변수(condition_variable)를 1개만 사용한다.
//      (진짜 고성능 큐는 not_full 과 not_empty 로 분리하지만, 여기서는 cv_ 하나로 notify_all 한다)
//   3) 복사와 이동은 금지한다. 여러 스레드가 참조로 공유해서 사용한다.

template <class T>
class my_concurrent_queue_easy {
public:
    explicit my_concurrent_queue_easy(std::size_t capacity);
    ~my_concurrent_queue_easy();

    // 큐는 복사도 이동도 되지 않는다. 여러 스레드가 참조로 공유해서 쓴다.
    my_concurrent_queue_easy(const my_concurrent_queue_easy&) = delete;
    my_concurrent_queue_easy& operator=(const my_concurrent_queue_easy&) = delete;
    my_concurrent_queue_easy(my_concurrent_queue_easy&&) = delete;
    my_concurrent_queue_easy& operator=(my_concurrent_queue_easy&&) = delete;

    // push: 값을 큐에 넣는다.
    //   - 큐가 가득 차 있으면 자리가 날 때까지 블록한다.
    //   - 성공하면 true.
    //   - 큐가 이미 닫혀 있거나 대기 도중 닫히면 false 를 반환한다 (값은 들어가지 않는다).
    bool push(T value);

    // pop: 값을 하나 꺼낸다.
    //   - 큐가 비어 있으면 값이 들어올 때까지 블록한다.
    //   - 값이 있으면 꺼내어 std::optional<T> 로 반환한다.
    //   - 큐가 닫혔고 '그리고' 비어 있을 때만 std::nullopt 를 반환한다.
    //     (닫혔더라도 남은 값이 있으면 전부 꺼낸 뒤에 nullopt 를 반환해야 한다 - Drain)
    std::optional<T> pop();

    // close: 더 이상 값이 들어오지 않음을 알린다.
    //   - 여러 번 불러도 안전해야 한다 (멱등).
    //   - 대기 중인 모든 스레드를 깨워야 한다.
    void close();

    // 관측용 메서드
    bool closed() const noexcept;
    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;

private:
    std::size_t             capacity_;
    bool                    closed_;
    std::deque<T>           queue_;
    mutable std::mutex      mutex_;
    std::condition_variable cv_;
};

// 구현은 여기 아래에.
//
//   template <class T>
//   my_concurrent_queue_easy<T>::my_concurrent_queue_easy(std::size_t capacity)
//       : capacity_(capacity), closed_(false)
//   {
//   }
//
// 불변식(invariant):
//   1) queue_.size() <= capacity_
//   2) 큐가 닫힌 뒤(closed_ == true)에는 push 가 항상 false 를 반환한다.
//   3) 큐가 닫혔더라도 queue_ 에 남은 원소가 있으면 pop 은 값을 반환해야 한다.
//      queue_.empty() && closed_ 인 순간부터 비로소 std::nullopt 를 반환한다.
//
// 흔한 버그:
//   1) wait(lock, predicate) 조건식에 closed_ 조건을 빠뜨리면,
//      close() 가 깨워도 "어 아직 큐가 비었네/가득 찼네" 하고 도로 잠들어 데드락이 난다.
//   2) notify_all() 을 빼먹으면 대기 중인 스레드가 영원히 깨어나지 못한다.
//   3) size() 나 closed() 에서 락을 안 잡으면 TSan 에서 Data Race 가 발생한다.
//
// 구현 순서: 생성자/기초조회 -> push (블로킹) -> pop (블로킹) -> close (종료 및 전원 기상)

#endif // MY_CONCURRENT_QUEUE_EASY_HPP_
