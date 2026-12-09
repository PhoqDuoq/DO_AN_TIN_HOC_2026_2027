CXX      = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -Iinclude

SRC = src/Date.cpp src/FileIO.cpp src/InputUtils.cpp src/Library.cpp src/SampleData.cpp

all: library

library: $(SRC) src/Menu.cpp src/main.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

test: tests/test_week5.cpp $(SRC)
	$(CXX) $(CXXFLAGS) $^ -o run_tests
	./run_tests

clean:
	rm -f library run_tests library.exe run_tests.exe

.PHONY: all test clean
