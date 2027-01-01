#include "matrix_multiply.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

using MultiplyFunction = void (*)(const float*, const float*, float*, size_t);

static const double part_1_ikj_milliseconds = 9.33;
static const float largest_allowed_difference = 1e-3f;

static double time_multiply(MultiplyFunction multiply_function, const std::vector<float>& left,
                            const std::vector<float>& right, std::vector<float>& result, size_t matrix_size) {
    auto start_time = std::chrono::steady_clock::now();
    multiply_function(left.data(), right.data(), result.data(), matrix_size);
    std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start_time;
    return elapsed.count();
}

static double median(std::vector<double> run_times) {
    std::sort(run_times.begin(), run_times.end());
    return run_times[run_times.size() / 2];
}

// Times both versions at one size. Passes if blocked is at least required_speedup times as fast
// as i-k-j, and the results match.
static bool compare_versions(size_t matrix_size, int run_count, double required_speedup) {
    std::mt19937 random_generator(12345);
    std::uniform_real_distribution<float> random_element(-1.0f, 1.0f);
    std::vector<float> left(matrix_size * matrix_size);
    std::vector<float> right(matrix_size * matrix_size);
    for (float& element : left) {
        element = random_element(random_generator);
    }
    for (float& element : right) {
        element = random_element(random_generator);
    }
    std::vector<float> ikj_result(matrix_size * matrix_size, 0.0f);
    std::vector<float> blocked_result(matrix_size * matrix_size, 0.0f);

    // Take turns, so that a change in clock speed affects both versions equally.
    std::vector<double> ikj_times;
    std::vector<double> blocked_times;
    for (int run_index = 0; run_index < run_count; run_index++) {
        ikj_times.push_back(time_multiply(multiply_ikj, left, right, ikj_result, matrix_size));
        blocked_times.push_back(time_multiply(multiply_blocked, left, right, blocked_result, matrix_size));
    }

    std::printf("%zux%zu, median of %d runs\n", matrix_size, matrix_size, run_count);
    if (ikj_result[0] == 0.0f || blocked_result[0] == 0.0f) {
        std::printf("  A result is still zero. Get `make test` passing first.\n\n");
        return false;
    }

    float largest_difference = 0.0f;
    for (size_t element_index = 0; element_index < ikj_result.size(); element_index++) {
        largest_difference =
            std::max(largest_difference, std::fabs(ikj_result[element_index] - blocked_result[element_index]));
    }

    double ikj_time = median(ikj_times);
    double blocked_time = median(blocked_times);
    double speedup = ikj_time / blocked_time;
    bool fast_enough = speedup >= required_speedup;
    bool results_match = largest_difference <= largest_allowed_difference;
    std::printf("  i-k-j    %8.2f ms\n", ikj_time);
    std::printf("  blocked  %8.2f ms\n", blocked_time);
    std::printf("  blocked is %.2fx as fast (needs %.2fx)   %s\n", speedup, required_speedup,
                fast_enough ? "PASS" : "FAIL");
    std::printf("  largest difference %g   %s\n\n", largest_difference, results_match ? "PASS" : "FAIL");
    return fast_enough && results_match;
}

int main() {
    std::printf("Your part 1 i-k-j time at 512x512 was %.2f ms\n\n", part_1_ikj_milliseconds);
    // At 512, "at least as fast" allows 5% for timing noise. At 2048, "clearly faster" means 10%.
    bool small_size_passed = compare_versions(512, 21, 0.95);
    bool large_size_passed = compare_versions(2048, 5, 1.10);
    return small_size_passed && large_size_passed ? 0 : 1;
}
