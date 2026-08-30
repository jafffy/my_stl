#ifndef MY_LIST_EASY_HPP_
#define MY_LIST_EASY_HPP_

// 연습용 쉬운 버전.
// 단순하게 가려고 일부러 타협한 부분:
//   1) 단방향 연결 리스트다. prev가 없어서 pop_back은 못 넣었다.
//      (뒤에서 빼려면 앞에서부터 훑어야 해서 O(n)이 된다. 이게 doubly가 필요한 이유다)
//   2) sentinel 노드 없이 head_ 가 널이면 빈 리스트다. 그래서 널 체크가 필요하다.
//   3) const_iterator 없이 iterator만 있다.
//   4) 복사를 막아둔다.

template <class T>
class my_list_easy {
private:
    struct node {
        T     value;
        node* next;
    };

public:
    class iterator {
    public:
        iterator();
        explicit iterator(node* p);

        T& operator*();
        iterator& operator++();     // ++it

        bool operator==(const iterator& other) const;
        bool operator!=(const iterator& other) const;

    private:
        node* node_;
    };

    my_list_easy();
    ~my_list_easy();

    void push_front(const T& value);
    void push_back(const T& value);
    void pop_front();

    T& front();
    const T& front() const;
    T& back();
    const T& back() const;

    iterator begin();
    iterator end();       // 널을 가리키는 반복자

    int size() const;
    bool empty() const;

    void clear();

private:
    // 2단계에서 직접 구현해볼 것. 지금은 막아둔다.
    my_list_easy(const my_list_easy&);
    my_list_easy& operator=(const my_list_easy&);

    node* head_;   // 첫 노드. 비어 있으면 0
    node* tail_;   // 마지막 노드. 비어 있으면 0. push_back을 O(1)로 만들기 위한 것
    int   size_;
};

// 구현은 여기 아래에.
//
// 규칙: 비어 있으면 head_ == 0 이고 tail_ == 0 이고 size_ == 0.
//       비어 있지 않으면 tail_->next == 0 이고,
//       head_ 에서 next 를 size_ 번 따라가면 정확히 0 에 닿는다.
//
// 함정: push_back 과 pop_front 에서 "원소가 하나뿐일 때" 를 꼭 따로 확인할 것.
//       head_ 와 tail_ 을 둘 다 갱신해야 하는 경우가 거기다.
//
// 구현 순서: 생성자 -> push_front -> front/size/empty -> 반복자 -> push_back
//            -> pop_front -> clear -> 소멸자

#endif // MY_LIST_EASY_HPP_
