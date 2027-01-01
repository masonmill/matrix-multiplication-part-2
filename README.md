# Matrix multiplication, part 2 of 2

Write a blocked (tiled) version of your i-k-j code from part 1, and explain when blocking helps. Allow about 45 minutes.

## Requirements

- **Correctness:** `multiply_blocked` matches `multiply_ikj` within 1e-3
- **Any size:** it works when the matrix size isn't a multiple of the tile size
- **Old values:** `result` may already hold data when your function is called
- **Memory:** neither function allocates
- **Speed at 512x512:** blocked is at least as fast as i-k-j. The benchmark allows 5% for timing noise.
- **Speed at 2048x2048:** blocked is clearly faster than i-k-j. The benchmark asks for 10%.

The speed limits are estimates. If you miss one, finding out why is part of the exercise.

## What to do

1. **Design (10 min).** Run `make caches`. Choose which loops to tile and how large the tiles are, and say which data you want to stay in which cache.
2. **Implement (15 min).** In `matrix_multiply.cpp`, copy in your i-k-j code from part 1, then write `multiply_blocked`. Run `make test`.
3. **Measure (10 min).** Run `make benchmark`, then try at least three other tile sizes and write down the times.
4. **Explain (10 min).** Answer the follow-ups aloud.

`left` is A and `right` is B.

## Follow-ups

1. How did you pick the tile size from the M2's caches?
2. Why is the gain different at 512 and 2048?
3. How do you handle a size that isn't a multiple of the tile?

## Commands

| Command | What it does |
|---|---|
| `make caches` | Shows your Mac's cache line, L1 and L2 sizes in bytes |
| `make test` | Checks correctness, with address and undefined behavior sanitizers |
| `make benchmark` | Times both versions at `-O2`, at 512x512 and 2048x2048 |
| `make assembly` | Writes your functions' assembly to `matrix_multiply.s` |
| `make clean` | Removes build output |

This kit is set up for macOS on Apple Silicon and uses Apple's `clang++`. If it's missing, run `xcode-select --install`.

For steadier timings, plug in your Mac, turn off Low Power Mode and close heavy apps.

## Files

| File | Purpose |
|---|---|
| `matrix_multiply.cpp` | **Your code goes here** |
| `matrix_multiply.h` | The function declarations and the matrix layout |
| `test_matrix_multiply.cpp` | Correctness tests |
| `benchmark_matrix_multiply.cpp` | Timing at both sizes |
