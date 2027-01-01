#include "matrix_multiply.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <new>
#include <random>
#include <vector>

using MultiplyFunction = void (*)(const float*, const float*, float*, size_t);

// Count every heap allocation so a test can check that multiplying never allocates.
static size_t allocation_count = 0;

void* operator new(size_t byte_count) {
    allocation_count++;
    void* memory = std::malloc(byte_count);
    if (memory == nullptr) {
        throw std::bad_alloc();
    }
    return memory;
}

void operator delete(void* memory) noexcept {
    std::free(memory);
}

void operator delete(void* memory, size_t) noexcept {
    std::free(memory);
}

// The array versions are listed too, because the address sanitizer replaces them separately.
void* operator new[](size_t byte_count) {
    return operator new(byte_count);
}

void operator delete[](void* memory) noexcept {
    operator delete(memory);
}

void operator delete[](void* memory, size_t) noexcept {
    operator delete(memory);
}

// Prints a message and makes the current test return false on the first failure.
#define CHECK(condition)                                                 \
    if (!(condition)) {                                                  \
        std::printf("    line %d: expected %s\n", __LINE__, #condition); \
        return false;                                                    \
    }

// The result starts out full of NaN, so any element that isn't overwritten fails the test.
static std::vector<float> multiply(MultiplyFunction multiply_function, const std::vector<float>& left,
                                   const std::vector<float>& right, size_t matrix_size) {
    std::vector<float> result(matrix_size * matrix_size, std::numeric_limits<float>::quiet_NaN());
    multiply_function(left.data(), right.data(), result.data(), matrix_size);
    return result;
}

static bool test_1x1(MultiplyFunction multiply_function) {
    std::vector<float> expected = {-6};
    CHECK(multiply(multiply_function, {2}, {-3}, 1) == expected);
    return true;
}

// Worked out by hand. No matrix here is symmetric, so mixing up rows and columns fails.
static bool test_2x2_by_hand(MultiplyFunction multiply_function) {
    std::vector<float> left = {1, 2,
                               3, 4};
    std::vector<float> right = {5, 6,
                                7, 8};
    std::vector<float> expected = {19, 22,
                                   43, 50};
    CHECK(multiply(multiply_function, left, right, 2) == expected);
    return true;
}

static bool test_3x3_by_hand(MultiplyFunction multiply_function) {
    std::vector<float> left = {1, 2, 3,
                               4, 5, 6,
                               7, 8, 10};
    std::vector<float> right = {2, 0, 1,
                                1, 3, 0,
                                0, 1, 4};
    std::vector<float> expected = {4, 9, 13,
                                   13, 21, 28,
                                   22, 34, 47};
    CHECK(multiply(multiply_function, left, right, 3) == expected);
    return true;
}

static bool test_identity_changes_nothing(MultiplyFunction multiply_function) {
    const size_t matrix_size = 37;
    std::vector<float> identity(matrix_size * matrix_size, 0.0f);
    std::vector<float> matrix(matrix_size * matrix_size);
    for (size_t row = 0; row < matrix_size; row++) {
        identity[row * matrix_size + row] = 1.0f;
    }
    for (size_t element_index = 0; element_index < matrix.size(); element_index++) {
        matrix[element_index] = static_cast<float>(element_index);
    }
    CHECK(multiply(multiply_function, matrix, identity, matrix_size) == matrix);
    CHECK(multiply(multiply_function, identity, matrix, matrix_size) == matrix);
    return true;
}

static std::vector<double> multiply_by_vector(const std::vector<float>& matrix, const std::vector<double>& vector) {
    std::vector<double> product(vector.size(), 0.0);
    for (size_t row = 0; row < vector.size(); row++) {
        for (size_t column = 0; column < vector.size(); column++) {
            product[row] += static_cast<double>(matrix[row * vector.size() + column]) * vector[column];
        }
    }
    return product;
}

// Checks a product without computing it again: for any vector, (left * right) * vector must
// equal left * (right * vector). The values are small whole numbers, so nothing is rounded.
static bool test_random_matrices(MultiplyFunction multiply_function) {
    std::mt19937 random_generator(12345);  // fixed seed, so failures repeat
    std::uniform_int_distribution<int> random_element(-8, 8);
    std::uniform_int_distribution<int> random_weight(-1000, 1000);

    // Mostly sizes that aren't a multiple of a likely tile size, including ones just above and below.
    for (size_t matrix_size : {2, 3, 7, 8, 9, 15, 16, 17, 31, 33, 63, 64, 65, 100, 127, 129, 200, 255, 257, 300, 511, 513}) {
        std::vector<float> left(matrix_size * matrix_size);
        std::vector<float> right(matrix_size * matrix_size);
        std::vector<double> weights(matrix_size);
        for (float& element : left) {
            element = static_cast<float>(random_element(random_generator));
        }
        for (float& element : right) {
            element = static_cast<float>(random_element(random_generator));
        }
        for (double& weight : weights) {
            weight = random_weight(random_generator);
        }
        std::vector<float> result = multiply(multiply_function, left, right, matrix_size);
        CHECK(multiply_by_vector(result, weights) == multiply_by_vector(left, multiply_by_vector(right, weights)));
    }
    return true;
}

static bool test_never_allocates(MultiplyFunction multiply_function) {
    const size_t matrix_size = 64;
    std::vector<float> left(matrix_size * matrix_size, 1.0f);
    std::vector<float> right(matrix_size * matrix_size, 1.0f);
    std::vector<float> result(matrix_size * matrix_size, 0.0f);
    size_t allocation_count_before = allocation_count;
    multiply_function(left.data(), right.data(), result.data(), matrix_size);
    size_t allocation_count_after = allocation_count;
    CHECK(result[0] == 64.0f);
    CHECK(allocation_count_after == allocation_count_before);
    return true;
}

static bool test_blocked_matches_ikj() {
    std::mt19937 random_generator(12345);
    std::uniform_real_distribution<float> random_element(-1.0f, 1.0f);
    for (size_t matrix_size : {500, 512}) {
        std::vector<float> left(matrix_size * matrix_size);
        std::vector<float> right(matrix_size * matrix_size);
        for (float& element : left) {
            element = random_element(random_generator);
        }
        for (float& element : right) {
            element = random_element(random_generator);
        }
        std::vector<float> ikj_result = multiply(multiply_ikj, left, right, matrix_size);
        std::vector<float> blocked_result = multiply(multiply_blocked, left, right, matrix_size);
        size_t mismatch_count = 0;
        for (size_t element_index = 0; element_index < ikj_result.size(); element_index++) {
            // Written this way around so that NaN counts as a mismatch.
            if (!(std::fabs(ikj_result[element_index] - blocked_result[element_index]) <= 1e-3f)) {
                mismatch_count++;
            }
        }
        CHECK(mismatch_count == 0);
    }
    return true;
}

static int failed_test_count = 0;

static void report(const char* function_name, const char* test_name, bool passed) {
    std::printf("%s  %s  %s\n", passed ? "PASS" : "FAIL", function_name, test_name);
    if (!passed) {
        failed_test_count++;
    }
}

static void test_function(const char* function_name, MultiplyFunction multiply_function) {
    report(function_name, "1x1", test_1x1(multiply_function));
    report(function_name, "2x2 by hand", test_2x2_by_hand(multiply_function));
    report(function_name, "3x3 by hand", test_3x3_by_hand(multiply_function));
    report(function_name, "identity changes nothing", test_identity_changes_nothing(multiply_function));
    report(function_name, "random matrices up to 513x513", test_random_matrices(multiply_function));
    report(function_name, "never allocates", test_never_allocates(multiply_function));
}

int main() {
    test_function("ikj    ", multiply_ikj);
    test_function("blocked", multiply_blocked);
    report("both   ", "match within 1e-3 at 500x500 and 512x512", test_blocked_matches_ikj());

    if (failed_test_count > 0) {
        std::printf("\n%d tests failed\n", failed_test_count);
        return 1;
    }
    std::printf("\nAll tests passed\n");
    return 0;
}
