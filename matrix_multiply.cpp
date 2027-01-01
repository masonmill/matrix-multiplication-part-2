#include "matrix_multiply.h"

#include <algorithm>
#include <cstring>

// Taken from previous exercise
void multiply_ikj(const float* left, const float* right, float* result,
                  size_t matrix_size) {
  std::memset(result, 0, sizeof(float) * matrix_size * matrix_size);

  for (size_t i = 0; i < matrix_size; i++) {
    for (size_t k = 0; k < matrix_size; k++) {
      const float left_element = left[(i * matrix_size) + k];
      for (size_t j = 0; j < matrix_size; j++) {
        result[(i * matrix_size) + j] +=
            left_element * right[j + (k * matrix_size)];
      }
    }
  }
}

/*
 * Apple M2
 * L1 D-cache size: 131,072 B = 128 KB
 * L2 cache size: 16,777,212 B = 16 MB
 */

void multiply_blocked(const float* left, const float* right, float* result,
                      size_t matrix_size) {
  std::memset(result, 0, sizeof(float) * matrix_size * matrix_size);

  const size_t tile_bytes = 64 * 1024;  // Half of L1
  const size_t row_bytes = matrix_size * sizeof(float);
  const size_t tile_size = std::max<size_t>(1, tile_bytes / row_bytes);

  for (size_t k_start = 0; k_start < matrix_size; k_start += tile_size) {
    const size_t k_end = std::min(k_start + tile_size, matrix_size);

    // for (size_t j_start = 0; j_start < matrix_size; j_start += tile_size) {
    //   const size_t j_end = std::min(j_start + tile_size, matrix_size);

    for (size_t i = 0; i < matrix_size; i++) {
      for (size_t k = k_start; k < k_end; k++) {
        const float left_element = left[(i * matrix_size) + k];

        // for (size_t j = j_start; j < j_end; j++) {
        for (size_t j = 0; j < matrix_size; j++) {
          result[(i * matrix_size) + j] +=
              left_element * right[(k * matrix_size) + j];
        }
      }
    }
  }
}