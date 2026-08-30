// 네 구현을 검증하는 테스트.
//
// 컨테이너 하나씩 켜서 돌린다. 아직 구현하지 않은 것까지 켜면 링크 에러가 나니까
// 지금 만들고 있는 것만 켤 것.
//
//   make vector-easy    -> my_vector_easy
//   make list-easy      -> my_list_easy
//   make vector         -> my_vector
//   make list           -> my_list
//   make                -> 넷 다
//   make clean

#include <cstdio>

// ---------------------------------------------------------------- 미니 테스트 틀

static int g_checks = 0;
static int g_failed = 0;
static const char* g_section = "";

static void check(bool ok, const char* expr, int line)
{
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("  [FAIL] %s:%d  %s\n", g_section, line, expr);
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)

static void section(const char* name)
{
    g_section = name;
    std::printf("[ %s ]\n", name);
}

// -------------------------------------------------------------------- 계측용 타입
//
// 생성/복사/소멸 횟수를 세는 타입. 이걸로 누수와 이중 해제를 잡는다.
// 스코프를 벗어난 뒤 alive 가 0이 아니면 소멸자를 빠뜨린 것이고,
// 음수면 같은 객체를 두 번 파괴한 것이다.

struct counted {
    int value;

    counted() : value(0) { ++default_ctor; ++alive; }
    explicit counted(int v) : value(v) { ++value_ctor; ++alive; }
    counted(const counted& other) : value(other.value) { ++copy_ctor; ++alive; }
    counted& operator=(const counted& other) { value = other.value; ++copy_assign; return *this; }
    ~counted() { ++dtor; --alive; }

    static int default_ctor;
    static int value_ctor;
    static int copy_ctor;
    static int copy_assign;
    static int dtor;
    static int alive;

    static void reset()
    {
        default_ctor = 0;
        value_ctor = 0;
        copy_ctor = 0;
        copy_assign = 0;
        dtor = 0;
        alive = 0;
    }
};

int counted::default_ctor = 0;
int counted::value_ctor = 0;
int counted::copy_ctor = 0;
int counted::copy_assign = 0;
int counted::dtor = 0;
int counted::alive = 0;

// 기본 생성자가 없는 타입. raw memory + placement new 로 만든 컨테이너만 이걸 담을 수 있다.
struct no_default {
    int value;
    explicit no_default(int v) : value(v) {}
};

// ================================================================ my_vector_easy

#if defined(TEST_MY_VECTOR_EASY)
#include "my_vector_easy.hpp"

static void test_my_vector_easy()
{
    section("my_vector_easy");

    {
        my_vector_easy<int> v;
        CHECK(v.size() == 0);
        CHECK(v.empty());
        CHECK(v.capacity() >= 0);
    }

    {   // push_back 과 인덱싱
        my_vector_easy<int> v;
        for (int i = 0; i < 10; ++i) {
            v.push_back(i * i);
        }

        CHECK(v.size() == 10);
        CHECK(!v.empty());
        CHECK(v.capacity() >= v.size());

        bool all_ok = true;
        for (int i = 0; i < 10; ++i) {
            if (v[i] != i * i) {
                all_ok = false;
            }
        }
        CHECK(all_ok);
    }

    {   // 재할당이 몇 번 일어나는지. 매번 늘어나면 성장 정책이 잘못된 것이다.
        my_vector_easy<int> v;
        int grow_count = 0;
        int last_cap = v.capacity();

        for (int i = 0; i < 1000; ++i) {
            v.push_back(i);
            if (v.capacity() != last_cap) {
                ++grow_count;
                last_cap = v.capacity();
            }
        }
        CHECK(v.size() == 1000);
        CHECK(grow_count < 20);   // 2배씩 늘리면 넉넉히 이 안에 들어온다
    }

    {   // pop_back 과 clear
        my_vector_easy<int> v;
        v.push_back(1);
        v.push_back(2);
        v.push_back(3);

        v.pop_back();
        CHECK(v.size() == 2);
        CHECK(v[1] == 2);

        v.clear();
        CHECK(v.size() == 0);
        CHECK(v.empty());

        v.push_back(42);          // clear 뒤에도 멀쩡히 쓸 수 있어야 한다
        CHECK(v.size() == 1);
        CHECK(v[0] == 42);
    }

    {   // const 버전 operator[]
        my_vector_easy<int> v;
        v.push_back(7);
        const my_vector_easy<int>& cv = v;
        CHECK(cv[0] == 7);
        CHECK(cv.size() == 1);
    }

    {   // 누수와 이중 해제
        counted::reset();
        {
            my_vector_easy<counted> v;
            for (int i = 0; i < 50; ++i) {
                v.push_back(counted(i));
            }
            CHECK(v.size() == 50);
            CHECK(v[49].value == 49);
        }
        CHECK(counted::alive == 0);
    }
}
#endif

// ================================================================== my_list_easy

#if defined(TEST_MY_LIST_EASY)
#include "my_list_easy.hpp"

static void test_my_list_easy()
{
    section("my_list_easy");

    {
        my_list_easy<int> l;
        CHECK(l.size() == 0);
        CHECK(l.empty());
        CHECK(l.begin() == l.end());
    }

    {   // push_front 는 앞에 쌓인다
        my_list_easy<int> l;
        l.push_front(1);
        l.push_front(2);
        l.push_front(3);

        CHECK(l.size() == 3);
        CHECK(l.front() == 3);
        CHECK(l.back() == 1);
    }

    {   // push_back 은 뒤에 쌓인다
        my_list_easy<int> l;
        l.push_back(1);
        l.push_back(2);
        l.push_back(3);

        CHECK(l.size() == 3);
        CHECK(l.front() == 1);
        CHECK(l.back() == 3);
    }

    {   // 반복자로 순회한 순서
        my_list_easy<int> l;
        for (int i = 0; i < 5; ++i) {
            l.push_back(i);
        }

        int expected = 0;
        bool order_ok = true;
        int visited = 0;
        for (my_list_easy<int>::iterator it = l.begin(); it != l.end(); ++it) {
            if (*it != expected) {
                order_ok = false;
            }
            ++expected;
            ++visited;
        }
        CHECK(order_ok);
        CHECK(visited == 5);
    }

    {   // pop_front. 원소가 하나뿐일 때 tail_ 도 같이 정리되는지가 핵심이다.
        my_list_easy<int> l;
        l.push_back(1);
        l.push_back(2);

        l.pop_front();
        CHECK(l.size() == 1);
        CHECK(l.front() == 2);
        CHECK(l.back() == 2);

        l.pop_front();
        CHECK(l.empty());
        CHECK(l.begin() == l.end());

        l.push_back(9);           // 비웠다가 다시 넣어도 멀쩡해야 한다
        CHECK(l.size() == 1);
        CHECK(l.front() == 9);
        CHECK(l.back() == 9);
    }

    {   // clear
        my_list_easy<int> l;
        for (int i = 0; i < 10; ++i) {
            l.push_back(i);
        }
        l.clear();
        CHECK(l.empty());
        CHECK(l.size() == 0);
        CHECK(l.begin() == l.end());
    }

    {   // 누수와 이중 해제
        counted::reset();
        {
            my_list_easy<counted> l;
            for (int i = 0; i < 50; ++i) {
                l.push_back(counted(i));
            }
            CHECK(l.size() == 50);
            CHECK(l.back().value == 49);
            l.pop_front();
            CHECK(l.front().value == 1);
        }
        CHECK(counted::alive == 0);
    }
}
#endif

// ===================================================================== my_vector

#if defined(TEST_MY_VECTOR)
#include <algorithm>
#include "my_vector.hpp"

static void test_my_vector()
{
    section("my_vector");

    typedef my_vector<int>::size_type size_type;

    {
        my_vector<int> v;
        CHECK(v.size() == 0u);
        CHECK(v.empty());
    }

    {   // 개수 생성자
        my_vector<int> v(5u, 7);
        CHECK(v.size() == 5u);
        CHECK(v.capacity() >= 5u);
        CHECK(v[0] == 7);
        CHECK(v[4] == 7);
    }

    {   // push_back, 인덱싱, front/back/data
        my_vector<int> v;
        for (int i = 0; i < 10; ++i) {
            v.push_back(i * i);
        }
        CHECK(v.size() == 10u);
        CHECK(v.front() == 0);
        CHECK(v.back() == 81);
        CHECK(v.data()[3] == 9);

        bool all_ok = true;
        for (size_type i = 0; i < v.size(); ++i) {
            if (v[i] != static_cast<int>(i * i)) {
                all_ok = false;
            }
        }
        CHECK(all_ok);
    }

    {   // reserve 하면 그만큼은 재할당이 없어야 한다.
        // 버퍼 주소가 안 변하는 것으로 확인한다.
        my_vector<int> v;
        v.reserve(100u);
        CHECK(v.capacity() >= 100u);
        CHECK(v.size() == 0u);

        v.push_back(0);
        const int* before = v.data();
        for (int i = 1; i < 100; ++i) {
            v.push_back(i);
        }
        CHECK(v.data() == before);
        CHECK(v.size() == 100u);
    }

    {   // 성장 정책
        my_vector<int> v;
        int grow_count = 0;
        size_type last_cap = v.capacity();

        for (int i = 0; i < 1000; ++i) {
            v.push_back(i);
            if (v.capacity() != last_cap) {
                ++grow_count;
                last_cap = v.capacity();
            }
        }
        CHECK(grow_count < 20);
    }

    {   // resize
        my_vector<int> v;
        v.resize(3u, 8);
        CHECK(v.size() == 3u);
        CHECK(v[2] == 8);

        v.resize(1u);             // 줄이기
        CHECK(v.size() == 1u);
        CHECK(v[0] == 8);

        v.resize(4u);             // 늘리기. 새로 생긴 자리는 값 초기화라 0이다.
        CHECK(v.size() == 4u);
        CHECK(v[3] == 0);
    }

    {   // pop_back / clear
        my_vector<int> v;
        v.push_back(1);
        v.push_back(2);
        v.pop_back();
        CHECK(v.size() == 1u);

        v.clear();
        CHECK(v.empty());
        CHECK(v.capacity() >= 1u);   // clear 는 용량을 줄이지 않는다
    }

    {   // 깊은 복사. 복사본을 고쳐도 원본이 안 변해야 한다.
        my_vector<int> a;
        a.push_back(1);
        a.push_back(2);

        my_vector<int> b(a);
        CHECK(b.size() == 2u);
        CHECK(b[1] == 2);
        CHECK(b.data() != a.data());

        b[1] = 99;
        CHECK(a[1] == 2);

        my_vector<int> c;
        c.push_back(1000);
        c = a;
        CHECK(c.size() == 2u);
        CHECK(c[0] == 1);
        CHECK(c.data() != a.data());

        my_vector<int>& a_ref = a;   // 자기 대입
        a = a_ref;
        CHECK(a.size() == 2u);
        CHECK(a[0] == 1);
    }

    {   // swap
        my_vector<int> a;
        a.push_back(1);
        my_vector<int> b;
        b.push_back(2);
        b.push_back(3);

        a.swap(b);
        CHECK(a.size() == 2u);
        CHECK(b.size() == 1u);
        CHECK(a[1] == 3);
        CHECK(b[0] == 1);
    }

    {   // 반복자. std::sort 가 돌아가면 random access 요구사항을 만족한 것이다.
        my_vector<int> v;
        v.push_back(3);
        v.push_back(1);
        v.push_back(2);

        CHECK(v.end() - v.begin() == 3);

        std::sort(v.begin(), v.end());
        CHECK(v[0] == 1);
        CHECK(v[2] == 3);

        int sum = 0;
        const my_vector<int>& cv = v;
        for (my_vector<int>::const_iterator it = cv.begin(); it != cv.end(); ++it) {
            sum += *it;
        }
        CHECK(sum == 6);
    }

    {   // 쓰지 않는 자리를 미리 만들면 안 된다.
        // push_back 만 했는데 default_ctor 가 0보다 크면 new T[n] 을 쓴 것이다.
        counted::reset();
        {
            my_vector<counted> v;
            v.reserve(100u);
            for (int i = 0; i < 50; ++i) {
                v.push_back(counted(i));
            }
            CHECK(counted::default_ctor == 0);
            CHECK(v.size() == 50u);
            CHECK(v[49].value == 49);
        }
        CHECK(counted::alive == 0);
    }

    {   // 기본 생성자가 없는 타입도 담을 수 있어야 한다.
        my_vector<no_default> v;
        v.push_back(no_default(7));
        v.push_back(no_default(8));
        CHECK(v.size() == 2u);
        CHECK(v[1].value == 8);
    }

    {   // 자기 자신의 원소를 push_back. 재할당 중에 원본이 파괴되면 깨진다.
        my_vector<int> v;
        v.reserve(2u);
        v.push_back(11);
        for (int i = 0; i < 200; ++i) {
            v.push_back(v[0]);
        }
        CHECK(v.back() == 11);
    }
}
#endif

// ======================================================================= my_list

#if defined(TEST_MY_LIST)
#include "my_list.hpp"

static void test_my_list()
{
    section("my_list");

    {
        my_list<int> l;
        CHECK(l.size() == 0u);
        CHECK(l.empty());
        CHECK(l.begin() == l.end());
    }

    {   // 개수 생성자
        my_list<int> l(3u, 5);
        CHECK(l.size() == 3u);
        CHECK(l.front() == 5);
        CHECK(l.back() == 5);
    }

    {   // 양쪽으로 넣고 빼기
        my_list<int> l;
        l.push_back(2);
        l.push_front(1);
        l.push_back(3);

        CHECK(l.size() == 3u);
        CHECK(l.front() == 1);
        CHECK(l.back() == 3);

        l.pop_front();
        CHECK(l.front() == 2);
        l.pop_back();
        CHECK(l.back() == 2);
        CHECK(l.size() == 1u);

        l.pop_back();
        CHECK(l.empty());
        CHECK(l.begin() == l.end());
    }

    {   // 앞뒤 순회
        my_list<int> l;
        for (int i = 0; i < 5; ++i) {
            l.push_back(i);
        }

        int expected = 0;
        bool forward_ok = true;
        for (my_list<int>::iterator it = l.begin(); it != l.end(); ++it) {
            if (*it != expected) {
                forward_ok = false;
            }
            ++expected;
        }
        CHECK(forward_ok);
        CHECK(expected == 5);

        my_list<int>::iterator it = l.end();
        --it;
        CHECK(*it == 4);
        --it;
        CHECK(*it == 3);
    }

    {   // insert 는 pos 앞에 넣는다
        my_list<int> l;
        l.push_back(1);
        l.push_back(3);

        my_list<int>::iterator it = l.begin();
        ++it;                                  // 3 을 가리킴
        my_list<int>::iterator inserted = l.insert(it, 2);
        CHECK(*inserted == 2);
        CHECK(l.size() == 3u);

        int values[3] = { 0, 0, 0 };
        int i = 0;
        for (my_list<int>::iterator j = l.begin(); j != l.end(); ++j, ++i) {
            values[i] = *j;
        }
        CHECK(values[0] == 1);
        CHECK(values[1] == 2);
        CHECK(values[2] == 3);

        l.insert(l.begin(), 0);                // 맨 앞
        CHECK(l.front() == 0);
        l.insert(l.end(), 4);                  // 맨 뒤
        CHECK(l.back() == 4);
        CHECK(l.size() == 5u);
    }

    {   // erase 는 다음 원소를 가리키는 반복자를 돌려준다
        my_list<int> l;
        for (int i = 0; i < 5; ++i) {
            l.push_back(i);
        }

        my_list<int>::iterator it = l.begin();
        ++it;                                  // 1
        my_list<int>::iterator next = l.erase(it);
        CHECK(*next == 2);
        CHECK(l.size() == 4u);

        // 지운 자리 말고는 반복자가 살아 있어야 한다.
        // vector 와 달리 list 는 insert/erase 로 다른 반복자가 무효화되지 않는다.
        my_list<int>::iterator first = l.begin();
        l.erase(next);
        CHECK(*first == 0);
        CHECK(l.size() == 3u);
    }

    {   // const 순회와 iterator -> const_iterator 변환
        my_list<int> l;
        l.push_back(1);
        l.push_back(2);

        const my_list<int>& cl = l;
        int sum = 0;
        for (my_list<int>::const_iterator it = cl.begin(); it != cl.end(); ++it) {
            sum += *it;
        }
        CHECK(sum == 3);

        my_list<int>::const_iterator from_mutable = l.begin();
        CHECK(*from_mutable == 1);
    }

    {   // 깊은 복사
        my_list<int> a;
        a.push_back(1);
        a.push_back(2);

        my_list<int> b(a);
        CHECK(b.size() == 2u);
        CHECK(b.front() == 1);
        b.front() = 99;
        CHECK(a.front() == 1);

        my_list<int> c;
        c.push_back(1000);
        c = a;
        CHECK(c.size() == 2u);
        CHECK(c.back() == 2);

        my_list<int>& a_ref = a;               // 자기 대입
        a = a_ref;
        CHECK(a.size() == 2u);
        CHECK(a.front() == 1);
    }

    {   // swap
        my_list<int> a;
        a.push_back(1);
        my_list<int> b;
        b.push_back(2);
        b.push_back(3);

        a.swap(b);
        CHECK(a.size() == 2u);
        CHECK(b.size() == 1u);
        CHECK(a.front() == 2);
        CHECK(b.front() == 1);
    }

    {   // clear 와 누수
        counted::reset();
        {
            my_list<counted> l;
            for (int i = 0; i < 50; ++i) {
                l.push_back(counted(i));
            }
            CHECK(l.size() == 50u);
            l.clear();
            CHECK(l.empty());
            CHECK(counted::alive == 0);

            l.push_back(counted(1));           // 비운 뒤에도 멀쩡해야 한다
            CHECK(l.size() == 1u);
        }
        CHECK(counted::alive == 0);
    }

    {   // 기본 생성자가 없는 타입
        my_list<no_default> l;
        l.push_back(no_default(7));
        CHECK(l.front().value == 7);
    }
}
#endif

// ========================================================================== main

int main()
{
#if defined(TEST_MY_VECTOR_EASY)
    test_my_vector_easy();
#endif
#if defined(TEST_MY_LIST_EASY)
    test_my_list_easy();
#endif
#if defined(TEST_MY_VECTOR)
    test_my_vector();
#endif
#if defined(TEST_MY_LIST)
    test_my_list();
#endif

    std::printf("\n%d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
