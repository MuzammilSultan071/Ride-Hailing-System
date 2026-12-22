CXX ?= g++
FLAGS = -std=c++20 -pthread -Wall -Wextra -Wpedantic -Iinclude
CXXFLAGS ?= -O2
HEADERS = $(wildcard include/*.hpp)
.PHONY: all test tsan sanitize clean bench
all: build/ride build/tests build/bench
build:
	mkdir -p build
build/storage.o: src/storage.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CXXFLAGS) -c $< -o $@
build/ride: src/main.cpp build/storage.o $(HEADERS)
	$(CXX) $(FLAGS) $(CXXFLAGS) $< build/storage.o -o $@
build/tests: tests/tests.cpp build/storage.o $(HEADERS)
	$(CXX) $(FLAGS) $(CXXFLAGS) $< build/storage.o -o $@
build/bench: src/bench.cpp build/storage.o $(HEADERS)
	$(CXX) $(FLAGS) $(CXXFLAGS) $< build/storage.o -o $@
test: build/tests
	timeout 120 ./build/tests
tsan: | build
	$(CXX) $(FLAGS) -g -O1 -fsanitize=thread -no-pie tests/tests.cpp src/storage.cpp -o build/tsan
	timeout 180 ./build/tsan
sanitize: | build
	$(CXX) $(FLAGS) -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie tests/tests.cpp src/storage.cpp -o build/sanitize
	timeout 180 ./build/sanitize
bench: build/bench
	bash tests/runbench.sh
clean:
	rm -rf build
