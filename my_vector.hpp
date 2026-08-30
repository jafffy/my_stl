#ifndef MY_VECTOR_HPP_
#define MY_VECTOR_HPP_

#include <cstddef>

template <class T>
class my_vector {
public:
    typedef T                 value_type;
    typedef std::size_t       size_type;
    typedef std::ptrdiff_t    difference_type;
    typedef T&                reference;
    typedef const T&          const_reference;
    typedef T*                pointer;
    typedef const T*          const_pointer;
    typedef T*                iterator;
    typedef const T*          const_iterator;

    my_vector();
    explicit my_vector(size_type count);
    my_vector(size_type count, const T& value);
    ~my_vector();

    my_vector(const my_vector& other);
    my_vector& operator=(const my_vector& other);

    // capacity
    size_type size() const;
    size_type capacity() const;
    bool empty() const;
    void reserve(size_type new_cap);

    // element access
    reference operator[](size_type idx);
    const_reference operator[](size_type idx) const;
    reference front();
    const_reference front() const;
    reference back();
    const_reference back() const;
    pointer data();
    const_pointer data() const;

    // iterators
    iterator begin();
    iterator end();
    const_iterator begin() const;
    const_iterator end() const;

    // modifiers
    void push_back(const T& value);
    void pop_back();
    void resize(size_type count);
    void resize(size_type count, const T& value);
    void clear();
    void swap(my_vector& other);

private:
    static pointer allocate(size_type n);     // ::operator new, 생성자는 호출하지 않는다
    static void deallocate(pointer p);        // ::operator delete
    static void construct_at(pointer p, const T& value);  // placement new
    static void destroy_at(pointer p);        // p->~T()

    void reallocate(size_type new_cap);       // 새 버퍼 확보 -> 이주 -> 옛 버퍼 파괴/해제
    size_type next_capacity() const;          // 성장 정책

    pointer   data_;
    size_type size_;
    size_type capacity_;
};

// 구현은 여기 아래에 두면 된다.
//
//   template <class T>
//   my_vector<T>::my_vector()
//       : data_(0), size_(0), capacity_(0)
//   {
//   }
//
// 불변식(invariant): 0 <= size_ <= capacity_ 이고,
// [data_, data_ + size_) 구간만 살아 있는 객체이며
// [data_ + size_, data_ + capacity_) 구간은 아직 생성되지 않은 raw memory다.

#endif // MY_VECTOR_HPP_
