#pragma once

#include <cstddef>

// Both functions compute result = left * right (A x B in the README) for square matrices.
//
// Each matrix is one flat array of matrix_size * matrix_size floats, stored row-major:
// row i, column j is at index i * matrix_size + j.
//
// matrix_size can be any size, not just a multiple of your tile size.
// result may hold old values when the function is called, and must be completely overwritten.
// The three arrays never overlap. Neither function may allocate memory.

void multiply_ikj(const float* left, const float* right, float* result, size_t matrix_size);
void multiply_blocked(const float* left, const float* right, float* result, size_t matrix_size);
