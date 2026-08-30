CXX      = g++
CXXFLAGS = -std=c++14 -Wall -Wextra -g -fsanitize=address,undefined
TEST_SRC = test.cpp

# 구현한 것만 골라서 돌린다.
#   make vector-easy / list-easy / vector / list
#   make             -> 넷 다
#   make clean
all: vector-easy list-easy vector list

vector-easy: test_my_vector_easy
	./test_my_vector_easy

list-easy: test_my_list_easy
	./test_my_list_easy

vector: test_my_vector
	./test_my_vector

list: test_my_list
	./test_my_list

test_my_vector_easy: $(TEST_SRC) my_vector_easy.hpp
	$(CXX) $(CXXFLAGS) -DTEST_MY_VECTOR_EASY -o $@ $(TEST_SRC)

test_my_list_easy: $(TEST_SRC) my_list_easy.hpp
	$(CXX) $(CXXFLAGS) -DTEST_MY_LIST_EASY -o $@ $(TEST_SRC)

test_my_vector: $(TEST_SRC) my_vector.hpp
	$(CXX) $(CXXFLAGS) -DTEST_MY_VECTOR -o $@ $(TEST_SRC)

test_my_list: $(TEST_SRC) my_list.hpp
	$(CXX) $(CXXFLAGS) -DTEST_MY_LIST -o $@ $(TEST_SRC)

clean:
	rm -rf test_my_vector_easy test_my_list_easy test_my_vector test_my_list *.dSYM

.PHONY: all vector-easy list-easy vector list clean
