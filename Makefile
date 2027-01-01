CXX = clang++
COMMON_FLAGS = -std=c++17 -Wall -Wextra -Wno-unused-parameter -g
TEST_FLAGS = $(COMMON_FLAGS) -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined
BENCHMARK_FLAGS = $(COMMON_FLAGS) -O2

.PHONY: all test benchmark caches assembly clean

all: test benchmark

# Correctness tests. Out-of-bounds access and undefined behavior stop the run with an error.
test: test_matrix_multiply
	./test_matrix_multiply

# Times i-k-j and blocked at -O2, at 512x512 and 2048x2048
benchmark: benchmark_matrix_multiply
	./benchmark_matrix_multiply

# Shows the performance cores' cache sizes in bytes (macOS on Apple Silicon only)
caches:
	sysctl hw.cachelinesize hw.perflevel0.l1dcachesize hw.perflevel0.l2cachesize

# Writes your functions' assembly to matrix_multiply.s
assembly:
	$(CXX) $(BENCHMARK_FLAGS) -g0 -S matrix_multiply.cpp -o matrix_multiply.s

test_matrix_multiply: test_matrix_multiply.cpp matrix_multiply.cpp matrix_multiply.h
	$(CXX) $(TEST_FLAGS) test_matrix_multiply.cpp matrix_multiply.cpp -o test_matrix_multiply

benchmark_matrix_multiply: benchmark_matrix_multiply.cpp matrix_multiply.cpp matrix_multiply.h
	$(CXX) $(BENCHMARK_FLAGS) benchmark_matrix_multiply.cpp matrix_multiply.cpp -o benchmark_matrix_multiply

clean:
	rm -rf test_matrix_multiply benchmark_matrix_multiply matrix_multiply.s *.dSYM
