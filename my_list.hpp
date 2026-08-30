#ifndef MY_LIST_HPP_
#define MY_LIST_HPP_

#include <cstddef>
#include <type_traits>

template <class T>
class my_list {
private:
    // 값을 갖지 않는 연결 정보만의 노드. sentinel(end 노드)은 이 타입으로 만든다.
    // 그래야 T가 기본 생성 가능하지 않아도 빈 리스트를 만들 수 있다.
    struct node_base {
        node_base* prev;
        node_base* next;
    };

    struct node : node_base {
        T value;
    };

public:
    typedef T              value_type;
    typedef std::size_t    size_type;
    typedef std::ptrdiff_t difference_type;
    typedef T&             reference;
    typedef const T&       const_reference;
    typedef T*             pointer;
    typedef const T*       const_pointer;

    // IsConst 하나로 iterator / const_iterator를 동시에 만든다.
    template <bool IsConst>
    class iterator_impl {
    public:
        typedef T value_type;
        typedef std::ptrdiff_t difference_type;
        typedef typename std::conditional<IsConst, const T*, T*>::type pointer;
        typedef typename std::conditional<IsConst, const T&, T&>::type reference;

        iterator_impl();
        explicit iterator_impl(node_base* p);
        // IsConst == false 일 때는 이게 복사 생성자가 되고,
        // IsConst == true 일 때는 iterator -> const_iterator 변환 생성자가 된다.
        iterator_impl(const iterator_impl<false>& other);

        reference operator*() const;
        pointer operator->() const;

        iterator_impl& operator++();      // ++it
        iterator_impl operator++(int);    // it++
        iterator_impl& operator--();      // --it
        iterator_impl operator--(int);    // it--

        bool operator==(const iterator_impl& other) const;
        bool operator!=(const iterator_impl& other) const;

    private:
        friend class my_list;
        node_base* node_;
    };

    typedef iterator_impl<false> iterator;
    typedef iterator_impl<true>  const_iterator;

    my_list();
    explicit my_list(size_type count);
    my_list(size_type count, const T& value);
    ~my_list();

    my_list(const my_list& other);
    my_list& operator=(const my_list& other);

    // capacity
    size_type size() const;
    bool empty() const;

    // element access
    reference front();
    const_reference front() const;
    reference back();
    const_reference back() const;

    // iterators
    iterator begin();
    iterator end();
    const_iterator begin() const;
    const_iterator end() const;

    // modifiers
    void push_back(const T& value);
    void push_front(const T& value);
    void pop_back();
    void pop_front();
    iterator insert(iterator pos, const T& value);   // pos 앞에 삽입
    iterator erase(iterator pos);                    // 다음 원소를 가리키는 반복자 반환
    void clear();
    void swap(my_list& other);

private:
    static node* create_node(const T& value);
    static void destroy_node(node* p);

    static void link(node_base* pos, node_base* new_node);  // pos 앞에 끼워넣기
    static void unlink(node_base* p);                       // 앞뒤를 이어붙이고 p를 떼어내기

    void init_sentinel();

    node_base sentinel_;   // sentinel_.next == 첫 원소, sentinel_.prev == 마지막 원소
    size_type size_;
};

// 구현은 여기 아래에.
//
// 불변식(invariant): 리스트는 sentinel_을 포함한 원형 이중 연결 리스트다.
//   - 비어 있으면 sentinel_.next == sentinel_.prev == &sentinel_
//   - end()는 &sentinel_ 을 가리키는 반복자
//   - 모든 노드 n에 대해 n->next->prev == n 이고 n->prev->next == n
//   - size_ 는 sentinel_ 을 제외한 노드 개수
//
// 주의: sentinel_ 은 node_base 라서 value가 없다.
//       반복자를 역참조할 때만 static_cast<node*>(node_) 로 내려서 value에 접근한다.
//       end() 를 역참조하면 안 되는 이유가 바로 이것.

#endif // MY_LIST_HPP_
