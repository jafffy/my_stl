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

#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>
#include <vector>

// ---------------------------------------------------------------- 미니 테스트 틀
//
// 실패했을 때 "무엇이 틀렸다"까지 찍는다. 조건식만 찍으면 all_ok 하나 보고
// 다시 디버거를 켜야 하니까, 실제 값과 기대 값을 같이 남긴다.
//
//   CHECK(cond)                  조건만 확인
//   CHECK_EQ(actual, expected)   실패하면 양쪽 값을 찍는다
//   CHECK_INFO(cond, fmt, ...)   실패하면 원하는 값을 직접 찍는다
//   CHECK_ELEMS(elem_check)      원소를 한 칸씩 비교하고 첫 실패 자리를 찍는다
//   CHECK_NO_LEAK()              counted::alive 와 생성/소멸 횟수를 찍는다

static int g_checks = 0;
static int g_failed = 0;
static const char* g_section = "";

inline void fail_head(const char* expr, int line)
{
    std::printf("  [FAIL] %s:%d  %s\n", g_section, line, expr);
}

inline void check(bool ok, const char* expr, int line)
{
    ++g_checks;
    if (!ok) {
        ++g_failed;
        fail_head(expr, line);
    }
}

// 값을 문자열로 바꾸는 포매터. 마지막 템플릿이 받아주니까
// 찍을 방법이 없는 타입이 와도 컴파일은 된다.
inline void fmt_value(char* buf, std::size_t n, bool v)               { std::snprintf(buf, n, "%s", v ? "true" : "false"); }
inline void fmt_value(char* buf, std::size_t n, char v)               { std::snprintf(buf, n, "'%c'", v); }
inline void fmt_value(char* buf, std::size_t n, int v)                { std::snprintf(buf, n, "%d", v); }
inline void fmt_value(char* buf, std::size_t n, long v)               { std::snprintf(buf, n, "%ld", v); }
inline void fmt_value(char* buf, std::size_t n, long long v)          { std::snprintf(buf, n, "%lld", v); }
inline void fmt_value(char* buf, std::size_t n, unsigned v)           { std::snprintf(buf, n, "%u", v); }
inline void fmt_value(char* buf, std::size_t n, unsigned long v)      { std::snprintf(buf, n, "%lu", v); }
inline void fmt_value(char* buf, std::size_t n, unsigned long long v) { std::snprintf(buf, n, "%llu", v); }
inline void fmt_value(char* buf, std::size_t n, double v)             { std::snprintf(buf, n, "%g", v); }

template <class T>
inline void fmt_value(char* buf, std::size_t n, T* v)                 { std::snprintf(buf, n, "%p", static_cast<const void*>(v)); }

template <class T>
inline void fmt_value(char* buf, std::size_t n, const T&)             { std::snprintf(buf, n, "%s", "<값을 찍을 수 없는 타입>"); }

template <class A, class B>
inline void check_eq(const A& actual, const B& expected, const char* expr, int line)
{
    ++g_checks;
    if (!(actual == expected)) {
        ++g_failed;
        char abuf[64];
        char ebuf[64];
        fmt_value(abuf, sizeof(abuf), actual);
        fmt_value(ebuf, sizeof(ebuf), expected);
        fail_head(expr, line);
        std::printf("         실제 %s,  기대 %s\n", abuf, ebuf);
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)
#define CHECK_EQ(actual, expected) \
    check_eq((actual), (expected), #actual " == " #expected, __LINE__)

// 실패했을 때 찍을 값을 직접 정하고 싶을 때. 범위나 부등식 확인에 쓴다.
inline void check_info(bool ok, const char* expr, int line, const char* fmt, ...)
{
    ++g_checks;
    if (!ok) {
        ++g_failed;
        fail_head(expr, line);
        std::va_list args;
        va_start(args, fmt);
        std::printf("         ");
        std::vprintf(fmt, args);
        std::printf("\n");
        va_end(args);
    }
}

#define CHECK_INFO(cond, ...) check_info((cond), #cond, __LINE__, __VA_ARGS__)

// 원소를 한 칸씩 비교한 결과. bool 하나로 뭉개지 말고
// 몇 자리가 틀렸는지, 첫 실패가 몇 번째이고 값이 뭐였는지 남긴다.
struct elem_check {
    int  compared;
    int  bad;
    int  first_index;
    char first_actual[64];
    char first_expected[64];

    elem_check() : compared(0), bad(0), first_index(-1)
    {
        first_actual[0] = '\0';
        first_expected[0] = '\0';
    }

    template <class A, class B>
    void at(int index, const A& actual, const B& expected)
    {
        ++compared;
        if (actual == expected) {
            return;
        }
        if (bad == 0) {
            first_index = index;
            fmt_value(first_actual, sizeof(first_actual), actual);
            fmt_value(first_expected, sizeof(first_expected), expected);
        }
        ++bad;
    }
};

inline void check_elems(const elem_check& e, const char* expr, int line)
{
    ++g_checks;
    if (e.bad != 0) {
        ++g_failed;
        fail_head(expr, line);
        std::printf("         %d/%d 자리가 다름. 첫 실패 [%d]: 실제 %s, 기대 %s\n",
                    e.bad, e.compared, e.first_index, e.first_actual, e.first_expected);
    }
}

#define CHECK_ELEMS(e) check_elems((e), #e ": 모든 원소 일치", __LINE__)

inline void section(const char* name)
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

// alive 가 0이 아니면 숫자를 다 펼쳐서 보여준다.
// alive > 0 이면 소멸자를 안 부른 것이고, alive < 0 이면 같은 객체를 두 번 파괴한 것이다.
inline void check_no_leak(int line)
{
    ++g_checks;
    if (counted::alive != 0) {
        ++g_failed;
        fail_head("counted::alive == 0", line);
        std::printf("         alive=%d  (%s)\n", counted::alive,
                    counted::alive > 0 ? "소멸자 누락" : "이중 파괴");
        std::printf("         default_ctor=%d value_ctor=%d copy_ctor=%d copy_assign=%d dtor=%d\n",
                    counted::default_ctor, counted::value_ctor, counted::copy_ctor,
                    counted::copy_assign, counted::dtor);
    }
}

#define CHECK_NO_LEAK() check_no_leak(__LINE__)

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
        CHECK_EQ(v.size(), 0);
        CHECK(v.empty());
        CHECK_INFO(v.capacity() >= 0, "capacity()=%d", v.capacity());
    }

    {   // push_back 과 인덱싱
        my_vector_easy<int> v;
        for (int i = 0; i < 10; ++i) {
            v.push_back(i * i);
        }

        CHECK_EQ(v.size(), 10);
        CHECK(!v.empty());
        CHECK_INFO(v.capacity() >= v.size(), "capacity()=%d, size()=%d", v.capacity(), v.size());

        elem_check elems;
        for (int i = 0; i < 10; ++i) {
            elems.at(i, v[i], i * i);
        }
        CHECK_ELEMS(elems);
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
        CHECK_EQ(v.size(), 1000);
        // 2배씩 늘리면 넉넉히 이 안에 들어온다
        CHECK_INFO(grow_count < 20, "grow_count=%d, 최종 capacity=%d, size=%d",
                   grow_count, v.capacity(), v.size());
    }

    {   // pop_back 과 clear
        my_vector_easy<int> v;
        v.push_back(1);
        v.push_back(2);
        v.push_back(3);

        v.pop_back();
        CHECK_EQ(v.size(), 2);
        CHECK_EQ(v[1], 2);

        v.clear();
        CHECK_EQ(v.size(), 0);
        CHECK(v.empty());

        v.push_back(42);          // clear 뒤에도 멀쩡히 쓸 수 있어야 한다
        CHECK_EQ(v.size(), 1);
        CHECK_EQ(v[0], 42);
    }

    {   // const 버전 operator[]
        my_vector_easy<int> v;
        v.push_back(7);
        const my_vector_easy<int>& cv = v;
        CHECK_EQ(cv[0], 7);
        CHECK_EQ(cv.size(), 1);
    }

    {   // 누수와 이중 해제
        counted::reset();
        {
            my_vector_easy<counted> v;
            for (int i = 0; i < 50; ++i) {
                v.push_back(counted(i));
            }
            CHECK_EQ(v.size(), 50);
            CHECK_EQ(v[49].value, 49);
        }
        CHECK_NO_LEAK();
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
        CHECK_EQ(l.size(), 0);
        CHECK(l.empty());
        CHECK_EQ(l.begin(), l.end());
    }

    {   // push_front 는 앞에 쌓인다
        my_list_easy<int> l;
        l.push_front(1);
        l.push_front(2);
        l.push_front(3);

        CHECK_EQ(l.size(), 3);
        CHECK_EQ(l.front(), 3);
        CHECK_EQ(l.back(), 1);
    }

    {   // push_back 은 뒤에 쌓인다
        my_list_easy<int> l;
        l.push_back(1);
        l.push_back(2);
        l.push_back(3);

        CHECK_EQ(l.size(), 3);
        CHECK_EQ(l.front(), 1);
        CHECK_EQ(l.back(), 3);
    }

    {   // 반복자로 순회한 순서
        my_list_easy<int> l;
        for (int i = 0; i < 5; ++i) {
            l.push_back(i);
        }

        elem_check elems;
        int expected = 0;
        int visited = 0;
        for (my_list_easy<int>::iterator it = l.begin(); it != l.end(); ++it) {
            elems.at(visited, *it, expected);
            ++expected;
            ++visited;
        }
        CHECK_ELEMS(elems);
        CHECK_EQ(visited, 5);
    }

    {   // pop_front. 원소가 하나뿐일 때 tail_ 도 같이 정리되는지가 핵심이다.
        my_list_easy<int> l;
        l.push_back(1);
        l.push_back(2);

        l.pop_front();
        CHECK_EQ(l.size(), 1);
        CHECK_EQ(l.front(), 2);
        CHECK_EQ(l.back(), 2);

        l.pop_front();
        CHECK(l.empty());
        CHECK_EQ(l.begin(), l.end());

        l.push_back(9);           // 비웠다가 다시 넣어도 멀쩡해야 한다
        CHECK_EQ(l.size(), 1);
        CHECK_EQ(l.front(), 9);
        CHECK_EQ(l.back(), 9);
    }

    {   // clear
        my_list_easy<int> l;
        for (int i = 0; i < 10; ++i) {
            l.push_back(i);
        }
        l.clear();
        CHECK(l.empty());
        CHECK_EQ(l.size(), 0);
        CHECK_EQ(l.begin(), l.end());
    }

    {   // 누수와 이중 해제
        counted::reset();
        {
            my_list_easy<counted> l;
            for (int i = 0; i < 50; ++i) {
                l.push_back(counted(i));
            }
            CHECK_EQ(l.size(), 50);
            CHECK_EQ(l.back().value, 49);
            l.pop_front();
            CHECK_EQ(l.front().value, 1);
        }
        CHECK_NO_LEAK();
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
        CHECK_EQ(v.size(), 0u);
        CHECK(v.empty());
    }

    {   // 개수 생성자
        my_vector<int> v(5u, 7);
        CHECK_EQ(v.size(), 5u);
        CHECK_INFO(v.capacity() >= 5u, "capacity()=%lu", (unsigned long)v.capacity());
        CHECK_EQ(v[0], 7);
        CHECK_EQ(v[4], 7);
    }

    {   // push_back, 인덱싱, front/back/data
        my_vector<int> v;
        for (int i = 0; i < 10; ++i) {
            v.push_back(i * i);
        }
        CHECK_EQ(v.size(), 10u);
        CHECK_EQ(v.front(), 0);
        CHECK_EQ(v.back(), 81);
        CHECK_EQ(v.data()[3], 9);

        elem_check elems;
        for (size_type i = 0; i < v.size(); ++i) {
            elems.at(static_cast<int>(i), v[i], static_cast<int>(i * i));
        }
        CHECK_ELEMS(elems);
    }

    {   // reserve 하면 그만큼은 재할당이 없어야 한다.
        // 버퍼 주소가 안 변하는 것으로 확인한다.
        my_vector<int> v;
        v.reserve(100u);
        CHECK_INFO(v.capacity() >= 100u, "capacity()=%lu", (unsigned long)v.capacity());
        CHECK_EQ(v.size(), 0u);

        v.push_back(0);
        const int* before = v.data();
        for (int i = 1; i < 100; ++i) {
            v.push_back(i);
        }
        CHECK_EQ(v.data(), before);
        CHECK_EQ(v.size(), 100u);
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
        CHECK_INFO(grow_count < 20, "grow_count=%d, 최종 capacity=%lu, size=%lu",
                   grow_count, (unsigned long)v.capacity(), (unsigned long)v.size());
    }

    {   // resize
        my_vector<int> v;
        v.resize(3u, 8);
        CHECK_EQ(v.size(), 3u);
        CHECK_EQ(v[2], 8);

        v.resize(1u);             // 줄이기
        CHECK_EQ(v.size(), 1u);
        CHECK_EQ(v[0], 8);

        v.resize(4u);             // 늘리기. 새로 생긴 자리는 값 초기화라 0이다.
        CHECK_EQ(v.size(), 4u);
        CHECK_EQ(v[3], 0);
    }

    {   // pop_back / clear
        my_vector<int> v;
        v.push_back(1);
        v.push_back(2);
        v.pop_back();
        CHECK_EQ(v.size(), 1u);

        v.clear();
        CHECK(v.empty());
        // clear 는 용량을 줄이지 않는다
        CHECK_INFO(v.capacity() >= 1u, "capacity()=%lu", (unsigned long)v.capacity());
    }

    {   // 깊은 복사. 복사본을 고쳐도 원본이 안 변해야 한다.
        my_vector<int> a;
        a.push_back(1);
        a.push_back(2);

        my_vector<int> b(a);
        CHECK_EQ(b.size(), 2u);
        CHECK_EQ(b[1], 2);
        CHECK(b.data() != a.data());

        b[1] = 99;
        CHECK_EQ(a[1], 2);

        my_vector<int> c;
        c.push_back(1000);
        c = a;
        CHECK_EQ(c.size(), 2u);
        CHECK_EQ(c[0], 1);
        CHECK(c.data() != a.data());

        my_vector<int>& a_ref = a;   // 자기 대입
        a = a_ref;
        CHECK_EQ(a.size(), 2u);
        CHECK_EQ(a[0], 1);
    }

    {   // swap
        my_vector<int> a;
        a.push_back(1);
        my_vector<int> b;
        b.push_back(2);
        b.push_back(3);

        a.swap(b);
        CHECK_EQ(a.size(), 2u);
        CHECK_EQ(b.size(), 1u);
        CHECK_EQ(a[1], 3);
        CHECK_EQ(b[0], 1);
    }

    {   // 반복자. std::sort 가 돌아가면 random access 요구사항을 만족한 것이다.
        my_vector<int> v;
        v.push_back(3);
        v.push_back(1);
        v.push_back(2);

        CHECK_EQ(v.end() - v.begin(), 3);

        std::sort(v.begin(), v.end());
        CHECK_EQ(v[0], 1);
        CHECK_EQ(v[2], 3);

        int sum = 0;
        const my_vector<int>& cv = v;
        for (my_vector<int>::const_iterator it = cv.begin(); it != cv.end(); ++it) {
            sum += *it;
        }
        CHECK_EQ(sum, 6);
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
            CHECK_EQ(counted::default_ctor, 0);
            CHECK_EQ(v.size(), 50u);
            CHECK_EQ(v[49].value, 49);
        }
        CHECK_NO_LEAK();
    }

    {   // 기본 생성자가 없는 타입도 담을 수 있어야 한다.
        my_vector<no_default> v;
        v.push_back(no_default(7));
        v.push_back(no_default(8));
        CHECK_EQ(v.size(), 2u);
        CHECK_EQ(v[1].value, 8);
    }

    {   // 자기 자신의 원소를 push_back. 재할당 중에 원본이 파괴되면 깨진다.
        my_vector<int> v;
        v.reserve(2u);
        v.push_back(11);
        for (int i = 0; i < 200; ++i) {
            v.push_back(v[0]);
        }
        CHECK_EQ(v.back(), 11);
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
        CHECK_EQ(l.size(), 0u);
        CHECK(l.empty());
        CHECK_EQ(l.begin(), l.end());
    }

    {   // 개수 생성자
        my_list<int> l(3u, 5);
        CHECK_EQ(l.size(), 3u);
        CHECK_EQ(l.front(), 5);
        CHECK_EQ(l.back(), 5);
    }

    {   // 양쪽으로 넣고 빼기
        my_list<int> l;
        l.push_back(2);
        l.push_front(1);
        l.push_back(3);

        CHECK_EQ(l.size(), 3u);
        CHECK_EQ(l.front(), 1);
        CHECK_EQ(l.back(), 3);

        l.pop_front();
        CHECK_EQ(l.front(), 2);
        l.pop_back();
        CHECK_EQ(l.back(), 2);
        CHECK_EQ(l.size(), 1u);

        l.pop_back();
        CHECK(l.empty());
        CHECK_EQ(l.begin(), l.end());
    }

    {   // 앞뒤 순회
        my_list<int> l;
        for (int i = 0; i < 5; ++i) {
            l.push_back(i);
        }

        elem_check elems;
        int expected = 0;
        for (my_list<int>::iterator it = l.begin(); it != l.end(); ++it) {
            elems.at(expected, *it, expected);
            ++expected;
        }
        CHECK_ELEMS(elems);
        CHECK_EQ(expected, 5);

        my_list<int>::iterator it = l.end();
        --it;
        CHECK_EQ(*it, 4);
        --it;
        CHECK_EQ(*it, 3);
    }

    {   // insert 는 pos 앞에 넣는다
        my_list<int> l;
        l.push_back(1);
        l.push_back(3);

        my_list<int>::iterator it = l.begin();
        ++it;                                  // 3 을 가리킴
        my_list<int>::iterator inserted = l.insert(it, 2);
        CHECK_EQ(*inserted, 2);
        CHECK_EQ(l.size(), 3u);

        int values[3] = { 0, 0, 0 };
        int i = 0;
        for (my_list<int>::iterator j = l.begin(); j != l.end(); ++j, ++i) {
            values[i] = *j;
        }
        elem_check elems;
        for (int k = 0; k < 3; ++k) {
            elems.at(k, values[k], k + 1);
        }
        CHECK_ELEMS(elems);

        l.insert(l.begin(), 0);                // 맨 앞
        CHECK_EQ(l.front(), 0);
        l.insert(l.end(), 4);                  // 맨 뒤
        CHECK_EQ(l.back(), 4);
        CHECK_EQ(l.size(), 5u);
    }

    {   // erase 는 다음 원소를 가리키는 반복자를 돌려준다
        my_list<int> l;
        for (int i = 0; i < 5; ++i) {
            l.push_back(i);
        }

        my_list<int>::iterator it = l.begin();
        ++it;                                  // 1
        my_list<int>::iterator next = l.erase(it);
        CHECK_EQ(*next, 2);
        CHECK_EQ(l.size(), 4u);

        // 지운 자리 말고는 반복자가 살아 있어야 한다.
        // vector 와 달리 list 는 insert/erase 로 다른 반복자가 무효화되지 않는다.
        my_list<int>::iterator first = l.begin();
        l.erase(next);
        CHECK_EQ(*first, 0);
        CHECK_EQ(l.size(), 3u);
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
        CHECK_EQ(sum, 3);

        my_list<int>::const_iterator from_mutable = l.begin();
        CHECK_EQ(*from_mutable, 1);
    }

    {   // 깊은 복사
        my_list<int> a;
        a.push_back(1);
        a.push_back(2);

        my_list<int> b(a);
        CHECK_EQ(b.size(), 2u);
        CHECK_EQ(b.front(), 1);
        b.front() = 99;
        CHECK_EQ(a.front(), 1);

        my_list<int> c;
        c.push_back(1000);
        c = a;
        CHECK_EQ(c.size(), 2u);
        CHECK_EQ(c.back(), 2);

        my_list<int>& a_ref = a;               // 자기 대입
        a = a_ref;
        CHECK_EQ(a.size(), 2u);
        CHECK_EQ(a.front(), 1);
    }

    {   // swap
        my_list<int> a;
        a.push_back(1);
        my_list<int> b;
        b.push_back(2);
        b.push_back(3);

        a.swap(b);
        CHECK_EQ(a.size(), 2u);
        CHECK_EQ(b.size(), 1u);
        CHECK_EQ(a.front(), 2);
        CHECK_EQ(b.front(), 1);
    }

    {   // clear 와 누수
        counted::reset();
        {
            my_list<counted> l;
            for (int i = 0; i < 50; ++i) {
                l.push_back(counted(i));
            }
            CHECK_EQ(l.size(), 50u);
            l.clear();
            CHECK(l.empty());
            CHECK_NO_LEAK();

            l.push_back(counted(1));           // 비운 뒤에도 멀쩡해야 한다
            CHECK_EQ(l.size(), 1u);
        }
        CHECK_NO_LEAK();
    }

    {   // 기본 생성자가 없는 타입
        my_list<no_default> l;
        l.push_back(no_default(7));
        CHECK_EQ(l.front().value, 7);
    }
}
#endif

// ==================================================== my_concurrent_queue_easy

#if defined(TEST_MY_CONCURRENT_QUEUE_EASY)
#include "my_concurrent_queue_easy.hpp"

static void test_my_concurrent_queue_easy()
{
    section("my_concurrent_queue_easy");

    {   // SPSC: 생산자 1, 소비자 1. 전량 도착 + 순서 보존
        constexpr int N = 20000;
        my_concurrent_queue_easy<int> q(32);

        std::atomic<int> push_failures{0};
        std::thread producer([&] {
            for (int i = 0; i < N; ++i) {
                if (!q.push(i)) {
                    push_failures.fetch_add(1, std::memory_order_relaxed);
                }
            }
            q.close();
        });

        int expected = 0;
        int received = 0;
        while (auto v = q.pop()) {
            if (*v != expected) {
                CHECK_EQ(*v, expected);
                break;
            }
            ++expected;
            ++received;
        }
        producer.join();

        CHECK_EQ(push_failures.load(), 0);
        CHECK_EQ(received, N);
        CHECK(q.closed());
    }

    {   // MPMC: 생산자 4, 소비자 4. 중복 없이 전량 도착
        constexpr int kProducers = 4;
        constexpr int kConsumers = 4;
        constexpr int kPerProducer = 5000;
        constexpr int N = kProducers * kPerProducer;

        my_concurrent_queue_easy<int> q(32);
        std::vector<std::atomic<int>> seen(N);
        for (int i = 0; i < N; ++i) {
            seen[i].store(0);
        }

        std::vector<std::thread> producers;
        for (int p = 0; p < kProducers; ++p) {
            producers.emplace_back([&, p] {
                int start = p * kPerProducer;
                for (int i = 0; i < kPerProducer; ++i) {
                    q.push(start + i);
                }
            });
        }

        std::atomic<int> total_received{0};
        std::atomic<int> duplicates{0};
        std::vector<std::thread> consumers;
        for (int c = 0; c < kConsumers; ++c) {
            consumers.emplace_back([&] {
                while (auto v = q.pop()) {
                    total_received.fetch_add(1, std::memory_order_relaxed);
                    if (*v >= 0 && *v < N) {
                        if (seen[*v].fetch_add(1, std::memory_order_relaxed) > 0) {
                            duplicates.fetch_add(1, std::memory_order_relaxed);
                        }
                    }
                }
            });
        }

        for (auto& t : producers) {
            t.join();
        }
        q.close();

        for (auto& t : consumers) {
            t.join();
        }

        CHECK_EQ(total_received.load(), N);
        CHECK_EQ(duplicates.load(), 0);
    }

    {   // 용량 초과 시 블록되고 소비자가 꺼내면 진행
        my_concurrent_queue_easy<int> q(2);
        CHECK(q.push(1));
        CHECK(q.push(2));
        CHECK_EQ(q.size(), 2u);

        std::atomic<bool> push_done{false};
        std::thread producer([&] {
            q.push(3); // 큐가 가득 찼으므로 여기서 블록되어야 함
            push_done.store(true);
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        CHECK_EQ(push_done.load(), false);

        auto v = q.pop();
        CHECK(v.has_value());
        CHECK_EQ(*v, 1);

        producer.join();
        CHECK_EQ(push_done.load(), true);
        CHECK_EQ(q.size(), 2u);
    }

    {   // 가득 찬 큐에서 close() 하면 블록된 생산자가 false 를 받고 풀려남
        my_concurrent_queue_easy<int> q(1);
        CHECK(q.push(10));

        std::atomic<bool> push_returned{false};
        std::atomic<bool> push_result{true};
        std::thread producer([&] {
            bool ok = q.push(20); // 블록됨
            push_result.store(ok);
            push_returned.store(true);
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        CHECK_EQ(push_returned.load(), false);

        q.close();
        producer.join();

        CHECK_EQ(push_returned.load(), true);
        CHECK_EQ(push_result.load(), false);
    }

    {   // 빈 큐에서 close() 하면 블록된 소비자가 nullopt 를 받고 풀려남
        my_concurrent_queue_easy<int> q(4);

        std::atomic<bool> pop_returned{false};
        std::atomic<bool> got_nullopt{false};
        std::thread consumer([&] {
            auto v = q.pop(); // 블록됨
            if (!v.has_value()) {
                got_nullopt.store(true);
            }
            pop_returned.store(true);
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        CHECK_EQ(pop_returned.load(), false);

        q.close();
        consumer.join();

        CHECK_EQ(pop_returned.load(), true);
        CHECK_EQ(got_nullopt.load(), true);
    }

    {   // Drain: 닫혀도 큐에 남아 있는 값은 전부 꺼낸 뒤에 nullopt
        my_concurrent_queue_easy<int> q(5);
        CHECK(q.push(1));
        CHECK(q.push(2));
        CHECK(q.push(3));

        q.close();
        CHECK(q.closed());
        CHECK(!q.push(4)); // 닫힌 뒤 push 는 즉시 실패

        auto v1 = q.pop();
        CHECK(v1.has_value() && *v1 == 1);
        auto v2 = q.pop();
        CHECK(v2.has_value() && *v2 == 2);
        auto v3 = q.pop();
        CHECK(v3.has_value() && *v3 == 3);

        auto v4 = q.pop();
        CHECK(!v4.has_value()); // 다 비운 뒤에 비로소 nullopt
        auto v5 = q.pop();
        CHECK(!v5.has_value()); // 이후 계속 nullopt
    }

    {   // close() 여러 번 호출해도 안전 (멱등)
        my_concurrent_queue_easy<int> q(4);
        q.close();
        q.close();
        q.close();
        CHECK(q.closed());
        CHECK(!q.push(1));
        CHECK(!q.pop().has_value());
    }
}
#endif

// ========================================================= my_concurrent_queue

#if defined(TEST_MY_CONCURRENT_QUEUE)
#include "my_concurrent_queue.hpp"

static void test_my_concurrent_queue()
{
    section("my_concurrent_queue");

    {   // SPSC: 생산자 1, 소비자 1. 전량 도착 + 순서 보존
        constexpr int N = 20000;
        my_concurrent_queue<int> q(32);

        std::atomic<int> push_failures{0};
        std::thread producer([&] {
            for (int i = 0; i < N; ++i) {
                if (!q.push(i)) {
                    push_failures.fetch_add(1, std::memory_order_relaxed);
                }
            }
            q.close();
        });

        int expected = 0;
        int received = 0;
        while (auto v = q.pop()) {
            if (*v != expected) {
                CHECK_EQ(*v, expected);
                break;
            }
            ++expected;
            ++received;
        }
        producer.join();

        CHECK_EQ(push_failures.load(), 0);
        CHECK_EQ(received, N);
        CHECK(q.closed());
    }

    {   // MPMC: 생산자 4, 소비자 4. 중복 없이 전량 도착
        constexpr int kProducers = 4;
        constexpr int kConsumers = 4;
        constexpr int kPerProducer = 5000;
        constexpr int N = kProducers * kPerProducer;

        my_concurrent_queue<int> q(32);
        std::vector<std::atomic<int>> seen(N);
        for (int i = 0; i < N; ++i) {
            seen[i].store(0);
        }

        std::vector<std::thread> producers;
        for (int p = 0; p < kProducers; ++p) {
            producers.emplace_back([&, p] {
                int start = p * kPerProducer;
                for (int i = 0; i < kPerProducer; ++i) {
                    q.push(start + i);
                }
            });
        }

        std::atomic<int> total_received{0};
        std::atomic<int> duplicates{0};
        std::vector<std::thread> consumers;
        for (int c = 0; c < kConsumers; ++c) {
            consumers.emplace_back([&] {
                while (auto v = q.pop()) {
                    total_received.fetch_add(1, std::memory_order_relaxed);
                    if (*v >= 0 && *v < N) {
                        if (seen[*v].fetch_add(1, std::memory_order_relaxed) > 0) {
                            duplicates.fetch_add(1, std::memory_order_relaxed);
                        }
                    }
                }
            });
        }

        for (auto& t : producers) {
            t.join();
        }
        q.close();

        for (auto& t : consumers) {
            t.join();
        }

        CHECK_EQ(total_received.load(), N);
        CHECK_EQ(duplicates.load(), 0);
    }

    {   // 용량 초과 시 블록되고 소비자가 꺼내면 진행
        my_concurrent_queue<int> q(2);
        CHECK(q.push(1));
        CHECK(q.push(2));
        CHECK_EQ(q.size(), 2u);

        std::atomic<bool> push_done{false};
        std::thread producer([&] {
            q.push(3); // 큐가 가득 찼으므로 여기서 블록되어야 함
            push_done.store(true);
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        CHECK_EQ(push_done.load(), false);

        auto v = q.pop();
        CHECK(v.has_value());
        CHECK_EQ(*v, 1);

        producer.join();
        CHECK_EQ(push_done.load(), true);
        CHECK_EQ(q.size(), 2u);
    }

    {   // 가득 찬 큐에서 close() 하면 블록된 생산자가 false 를 받고 풀려남
        my_concurrent_queue<int> q(1);
        CHECK(q.push(10));

        std::atomic<bool> push_returned{false};
        std::atomic<bool> push_result{true};
        std::thread producer([&] {
            bool ok = q.push(20); // 블록됨
            push_result.store(ok);
            push_returned.store(true);
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        CHECK_EQ(push_returned.load(), false);

        q.close();
        producer.join();

        CHECK_EQ(push_returned.load(), true);
        CHECK_EQ(push_result.load(), false);
    }

    {   // 빈 큐에서 close() 하면 블록된 소비자가 nullopt 를 받고 풀려남
        my_concurrent_queue<int> q(4);

        std::atomic<bool> pop_returned{false};
        std::atomic<bool> got_nullopt{false};
        std::thread consumer([&] {
            auto v = q.pop(); // 블록됨
            if (!v.has_value()) {
                got_nullopt.store(true);
            }
            pop_returned.store(true);
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        CHECK_EQ(pop_returned.load(), false);

        q.close();
        consumer.join();

        CHECK_EQ(pop_returned.load(), true);
        CHECK_EQ(got_nullopt.load(), true);
    }

    {   // Drain: 닫혀도 큐에 남아 있는 값은 전부 꺼낸 뒤에 nullopt
        my_concurrent_queue<int> q(5);
        CHECK(q.push(1));
        CHECK(q.push(2));
        CHECK(q.push(3));

        q.close();
        CHECK(q.closed());
        CHECK(!q.push(4));

        auto v1 = q.pop();
        CHECK(v1.has_value() && *v1 == 1);
        auto v2 = q.pop();
        CHECK(v2.has_value() && *v2 == 2);
        auto v3 = q.pop();
        CHECK(v3.has_value() && *v3 == 3);

        auto v4 = q.pop();
        CHECK(!v4.has_value());
        auto v5 = q.pop();
        CHECK(!v5.has_value());
    }

    {   // move-only 타입 (std::unique_ptr) 지원
        my_concurrent_queue<std::unique_ptr<int>> q(8);
        constexpr int N = 1000;

        std::thread producer([&] {
            for (int i = 0; i < N; ++i) {
                q.push(std::make_unique<int>(i));
            }
            q.close();
        });

        int received = 0;
        while (auto v = q.pop()) {
            CHECK_EQ(**v, received);
            ++received;
        }
        producer.join();
        CHECK_EQ(received, N);
    }

    {   // 기본 생성자가 없는 타입 지원
        my_concurrent_queue<no_default> q(4);
        q.push(no_default(77));
        q.close();
        auto v = q.pop();
        CHECK(v.has_value());
        CHECK_EQ(v->value, 77);
    }

    {   // 큐 소멸 시 남아 있는 원소들 누수 없이 소멸
        counted::reset();
        {
            my_concurrent_queue<counted> q(10);
            q.push(counted(1));
            q.push(counted(2));
            q.push(counted(3));
            CHECK_EQ(counted::alive, 3);
            q.close();
        }
        CHECK_NO_LEAK();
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
#if defined(TEST_MY_CONCURRENT_QUEUE_EASY)
    test_my_concurrent_queue_easy();
#endif
#if defined(TEST_MY_CONCURRENT_QUEUE)
    test_my_concurrent_queue();
#endif

    std::printf("\n%d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
