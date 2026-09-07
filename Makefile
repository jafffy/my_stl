CXX        = g++
CXXFLAGS   = -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined
TSAN_FLAGS = -std=c++17 -Wall -Wextra -g -fsanitize=thread
TEST_SRC   = test.cpp

# 구현한 것만 골라서 돌린다.
#   make vector-easy / list-easy / vector / list
#   make concurrent-easy / concurrent / concurrent-tsan
#   make             -> 전부
#   make clean
all: vector-easy list-easy vector list concurrent-easy concurrent

vector-easy: test_my_vector_easy
	./test_my_vector_easy

list-easy: test_my_list_easy
	./test_my_list_easy

vector: test_my_vector
	./test_my_vector

list: test_my_list
	./test_my_list

concurrent-easy: test_my_concurrent_queue_easy
	./test_my_concurrent_queue_easy

concurrent: test_my_concurrent_queue
	./test_my_concurrent_queue

concurrent-tsan: test_my_concurrent_queue_tsan
	./test_my_concurrent_queue_tsan

test_my_vector_easy: $(TEST_SRC) my_vector_easy.hpp
	$(CXX) $(CXXFLAGS) -DTEST_MY_VECTOR_EASY -o $@ $(TEST_SRC)

test_my_list_easy: $(TEST_SRC) my_list_easy.hpp
	$(CXX) $(CXXFLAGS) -DTEST_MY_LIST_EASY -o $@ $(TEST_SRC)

test_my_vector: $(TEST_SRC) my_vector.hpp
	$(CXX) $(CXXFLAGS) -DTEST_MY_VECTOR -o $@ $(TEST_SRC)

test_my_list: $(TEST_SRC) my_list.hpp
	$(CXX) $(CXXFLAGS) -DTEST_MY_LIST -o $@ $(TEST_SRC)

test_my_concurrent_queue_easy: $(TEST_SRC) my_concurrent_queue_easy.hpp
	$(CXX) $(CXXFLAGS) -DTEST_MY_CONCURRENT_QUEUE_EASY -o $@ $(TEST_SRC)

test_my_concurrent_queue: $(TEST_SRC) my_concurrent_queue.hpp
	$(CXX) $(CXXFLAGS) -DTEST_MY_CONCURRENT_QUEUE -o $@ $(TEST_SRC)

test_my_concurrent_queue_tsan: $(TEST_SRC) my_concurrent_queue.hpp
	$(CXX) $(TSAN_FLAGS) -DTEST_MY_CONCURRENT_QUEUE -o $@ $(TEST_SRC)

clean:
	rm -rf test_my_vector_easy test_my_list_easy test_my_vector test_my_list test_my_concurrent_queue_easy test_my_concurrent_queue test_my_concurrent_queue_tsan *.dSYM

.PHONY: all vector-easy list-easy vector list concurrent-easy concurrent concurrent-tsan clean
