#ifndef MY_CONCURRENT_QUEUE_HPP_
#define MY_CONCURRENT_QUEUE_HPP_

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <new>
#include <optional>
#include <utility>

// 본 버전 멀티스레드 Bounded Queue.
// 쉬운 버전과의 차이점:
//   1) 조건변수를 not_full_ (생산자용) 과 not_empty_ (소비자용) 둘로 분리한다.
//      - push 성공 시 소비자를 향해 not_empty_.notify_one() 만 호출 (불필요한 생산자 기상 방지).
//      - pop 성공 시 생산자를 향해 not_full_.notify_one() 만 호출 (불필요한 소비자 기상 방지).
//      - close() 시에는 두 조건변수 모두 notify_all() 로 전원 기상.
//   2) 내부 동적 할당(std::deque)을 제거하고, 고정 용량 링 버퍼(Raw Storage + placement new)를 사용한다.
//      - 런타임에 노드를 동적 할당하지 않아 레이턴시가 균일하고 캐시 친화적이다.
//      - 기본 생성자가 없는 타입(no_default) 및 복사 불가능한 move-only 타입(std::unique_ptr)을 완벽 지원한다.
//   3) 객체 수명 관리:
//      - pop 시점에 소멸자를 즉시 호출하여 슬롯의 객체를 파괴한다.
//   4) 복사와 이동은 금지한다. 여러 스레드가 참조로 공유해서 쓴다.

template <class T>
class my_concurrent_queue {
public:
    typedef T                 value_type;
    typedef std::size_t       size_type;
    typedef T*                pointer;

    explicit my_concurrent_queue(size_type capacity);
    ~my_concurrent_queue();

    my_concurrent_queue(const my_concurrent_queue&) = delete;
    my_concurrent_queue& operator=(const my_concurrent_queue&) = delete;
    my_concurrent_queue(my_concurrent_queue&&) = delete;
    my_concurrent_queue& operator=(my_concurrent_queue&&) = delete;

    // push: 값을 큐에 넣는다.
    //   - 큐가 가득 차 있으면 빈자리가 생길 때까지 블록한다.
    //   - 성공하면 true.
    //   - 큐가 이미 닫혀 있거나 대기 도중 닫히면 false 를 반환한다 (값은 버려진다).
    bool push(T value);

    // pop: 값을 하나 꺼낸다.
    //   - 큐가 비어 있으면 값이 들어올 때까지 블록한다.
    //   - 값이 있으면 꺼내어 std::optional<T> 로 반환한다.
    //   - 큐가 닫혔고 '그리고' 비어 있을 때만 std::nullopt 를 반환한다 (Drain 보장).
    std::optional<T> pop();

    // close: 더 이상 값이 들어오지 않음을 알린다.
    //   - 멱등적(여러 번 호출해도 안전)이어야 한다.
    //   - not_full_ 과 not_empty_ 에 대기 중인 모든 스레드를 깨운다.
    void close();

    // 관측용 메서드
    bool closed() const noexcept;
    size_type size() const noexcept;
    size_type capacity() const noexcept;

private:
    static pointer allocate(size_type n);
    static void deallocate(pointer p);
    static void construct_at(pointer p, T&& value);
    static void destroy_at(pointer p);

    size_type               capacity_;
    bool                    closed_;
    pointer                 data_;
    size_type               head_;
    size_type               tail_;
    size_type               size_;

    mutable std::mutex      mutex_;
    std::condition_variable not_full_;   // 생산자가 대기하는 조건변수
    std::condition_variable not_empty_;  // 소비자가 대기하는 조건변수
};

// 구현은 여기 아래에.
//
//   template <class T>
//   my_concurrent_queue<T>::my_concurrent_queue(size_type capacity)
//       : capacity_(capacity), closed_(false), data_(allocate(capacity)),
//         head_(0), tail_(0), size_(0)
//   {
//   }
//
// 불변식(invariant):
//   1) size_ <= capacity_
//   2) tail_ == (head_ + size_) % capacity_
//   3) [data_ + head_, ...] 에만 유효한 객체가 존재하며, pop 되면 즉시 destroy_at 된다.
//   4) closed_ == true 이후 push 는 false, pop 은 남은 원소가 소진될 때까지 꺼낸 뒤 nullopt.
//
// 핵심 주의사항:
//   - notify 위치:
//     락을 잡은 채로 notify 할 수도 있고, 락을 풀고 난 뒤 notify 할 수도 있다.
//     어떤 차이가 있는지 고민해볼 것 (Woken thread 가 즉시 락 획득을 시도할 때의 경합).
//   - close() 알림:
//     생산자와 소비자가 서로 다른 조건변수(not_full_, not_empty_)에서 기다리고 있으므로,
//     close() 에서는 반드시 양쪽 모두에 notify_all() 을 날려야 한다!
//     한쪽이라도 빠뜨리면 해당 스레드는 영원히 블록되어 데드락(TIMEOUT)이 발생한다.
//   - move 시맨틱:
//     T 가 std::unique_ptr 처럼 복사 불가능한 타입일 수 있으므로,
//     내부 이동 시 std::move(value) 를 적극적으로 활용해야 한다.

#endif // MY_CONCURRENT_QUEUE_HPP_
