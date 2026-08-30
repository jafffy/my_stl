#ifndef MY_VECTOR_EASY_HPP_
#define MY_VECTOR_EASY_HPP_

// 연습용 쉬운 버전.
// 단순하게 가려고 일부러 타협한 부분:
//   1) 메모리를 new T[n] 으로 잡는다. 그래서 T는 기본 생성이 가능해야 하고,
//      아직 쓰지 않는 자리의 원소까지 미리 만들어진다. (진짜 vector는 이렇게 안 한다)
//   2) 크기/인덱스를 int로 쓴다. size() - 1 같은 식에서 unsigned 언더플로가 안 나서 편하다.
//   3) 복사를 막아둔다. 얕은 복사로 인한 이중 해제를 신경 쓰지 않아도 된다.

template <class T>
class my_vector_easy {
public:
    my_vector_easy();
    ~my_vector_easy();

    void push_back(const T& value);
    void pop_back();

    T& operator[](int idx);
    const T& operator[](int idx) const;

    int size() const;
    int capacity() const;
    bool empty() const;

    void clear();

private:
    // 2단계에서 직접 구현해볼 것. 지금은 막아둔다.
    my_vector_easy(const my_vector_easy&);
    my_vector_easy& operator=(const my_vector_easy&);

    // capacity_ 가 모자랄 때 더 큰 배열을 새로 잡고 옮긴다.
    // new -> 복사 -> delete[] -> 포인터 교체 순서.
    void grow();

    T*  data_;
    int size_;
    int capacity_;
};

// 구현은 여기 아래에.
//
//   template <class T>
//   my_vector_easy<T>::my_vector_easy()
//       : data_(0), size_(0), capacity_(0)
//   {
//   }
//
// 규칙: 항상 0 <= size_ <= capacity_ 이고,
//       capacity_ > 0 이면 data_ 는 T가 capacity_ 개 들어가는 배열을 가리킨다.
//       capacity_ == 0 이면 data_ 는 0(널)이다.
//
// 구현 순서: 생성자 -> size/capacity/empty -> grow -> push_back
//            -> operator[] -> pop_back/clear -> 소멸자

#endif // MY_VECTOR_EASY_HPP_
