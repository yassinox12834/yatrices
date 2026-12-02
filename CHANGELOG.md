# Changelog

All notable changes to Yatrices are recorded in this file, with the most recent first.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and version numbers follow [Semantic Versioning](https://semver.org/). Whilst the version number begins with `0.`, any part of the library may still change between releases.


## [0.0.6] - 2026-12-01

Five speed methods for every `Vec` and `Matrix` loop, a filled-in C interface, and pybind11 on by default. The public C++ and Python APIs are unchanged: code that worked with 0.0.5 works with 0.0.6.

### Added

**YatricesEngine (C++20)**
- A choice of five speed methods at the top of `cpp/src/internal.hpp`, selected by one line (`#define YATRICES_SPEED ...`) or by CMake (`-DYATRICES_SPEED=THREADS`), which wins over the line:
  1. `SCALAR`: one plain loop and one running total, the reference for debugging;
  2. `UNROLL`: the loop body written out 4 times per turn, with 4 running totals;
  3. `ACCUMULATORS`: 128 bytes of running totals mapped onto SIMD registers (the default, and the 0.0.5 behaviour);
  4. `OMP_SIMD`: `#pragma omp simd` on every loop, with `-fopenmp-simd`, which needs no OpenMP runtime;
  5. `THREADS`: arrays of at least `YATRICES_THREAD_MIN` (65,536) elements are split between the CPU cores with `std::jthread`; each core runs method 3, and smaller arrays stay on one core.
- Exactly one method must be selected: an unknown value stops the build with a message saying where to choose.
- Three tuning knobs next to it: `YATRICES_THREAD_MIN`, `YATRICES_MAX_THREADS` (64) and `YATRICES_TILE` (32, the tile side used by the transposes).
- New CMake cache variable `YATRICES_SPEED` (`SCALAR`, `UNROLL`, `ACCUMULATORS`, `OMP_SIMD` or `THREADS`); CMake prints the method in use when it configures.

**C interface (`python/capi`)**
- `capi.h` and `capi.cpp` are no longer empty: about 100 `yt_` functions give C, `ctypes` and any language that can call C access to everything `Vecd` and `Matrixd` can do, through opaque `yt_vec*` and `yt_mat*` handles.
- Every function that can fail returns a `yt_status` code (`YT_ERR_INDEX`, `YT_ERR_SIZE_MISMATCH`, ...); `yt_last_error()` gives the engine's message, kept per thread. No C++ exception ever crosses into C.
- `yt_version()` and `yt_speed_method()` report the version and the speed method the library was built with.
- The row operations (`yt_mat_swap_rows`, `yt_mat_scale_row`, `yt_mat_add_row_multiple`) check their indices, unlike their unchecked C++ counterparts.
- Only the `yt_` functions are exported from the shared library (hidden visibility, `__declspec(dllexport)` on Windows); MinGW builds link the C++ runtime statically, as the Python module already did.

### Changed

**YatricesEngine (C++20)**
- Every kernel in `internal.hpp` is now built from two loop shapes, "do something at every index" (`for_each_index`) and "combine one value per index" (`reduce_index`, `sum_index`), which apply the selected method.
- Loops that used to be written by hand inside the classes now go through the kernels, so they benefit from the chosen method: `Vec::scale`, `/=`, `fill`, `prod`, `norm_inf`, `count_nonzero`, `has_nan`, `all_finite`, `linspace`, the fallback of `norm2`, `distance_inf`, the self-aliasing cases of `+=`, `-=` and `axpy`; `Matrix::scale`, `/=`, `fill`, `scale_row`, `max_abs`, `all_finite` and `-=` with itself.
- `norm_inf`, `max_abs` and `distance_inf` compare the bit patterns of `|x|` as unsigned integers, which keeps their answer (NaN wins, as before) but lets the compiler vectorise them: about 4 times faster on 3 million doubles.
- `all_finite` and `has_nan` count instead of stopping at the first bad value, which lets them vectorise; `all_finite` uses the fact that `x - x` is `0` only for finite `x`.
- With `THREADS`, `Matrix::transposed`, `transpose_in_place`, `sum_rows`, `sum_cols`, `add_to_rows`, `subtract_from_rows` and `centre_columns` split their rows, tiles or columns between threads. A kernel called from inside a thread never splits again.
- The engine now links `Threads::Threads`, and GCC and Clang builds get `-fopenmp-simd`.

**Build**
- `YATRICES_BUILD_PYTHON` is now `ON` by default: pybind11 is the default way into Python. If Python or pybind11 isn't found, the module is skipped with a warning explaining how to point CMake at pybind11, instead of stopping the build.
- `YATRICES_BUILD_CAPI` stays `OFF`; turn it on with `-DYATRICES_BUILD_CAPI=ON`.
- The version number is now 0.0.6 in `CMakeLists.txt`, `pyproject.toml`, `yatricespy.__version__` and `_yatricespy.pyi`.

**Documentation**
- `cpp/README.md` has a new section, "Choosing a speed method", with a table of the five methods and when to pick each, and an updated options table; its quick `g++` command now lists `matrix.cpp` and `-pthread`.
- `python/README.md` explains how to pass a speed method to pip (`-Ccmake.define.YATRICES_SPEED=THREADS`) and how to build and use the C interface, from C and from `ctypes`.
- The main README mentions both.

### Notes
- Verified on Linux (g++ 13.3): the 230 C++ checks and the 54 Python tests pass with each of the five methods, and a stress test on 3 million elements (sums, dot, norms with NaN and infinity, transposes, row and column sums) gives the same results with all five.
- Methods 2 to 5 add numbers in a different order from method 1, so a sum of floats can differ in its last digits between methods. This was already true of 0.0.5's method 3.
- `std::min_element` and `std::max_element` still serve `min` and `max`, and `argmin`, `argmax`, `allclose` and `==` keep their early exit, so their behaviour with NaN is unchanged.

## [0.0.5] - 2026-11-21

A documentation release for yatricespy. No behaviour changes: the compiled module and the C++ engine are exactly as in 0.0.4.

### Added

**yatricespy (Python)**
- `_yatricespy.pyi` now describes every class, method, property, operator, module function and error, with a worked example wherever one helps, so that your editor shows the explanation when you hover over a name.
- The same file opens with the version and a short NumPy-style guide to using the package (`import yatricespy as yt`, `Vec`, `Matrix`, `@`, `.T`).

### Changed
- The version number is now 0.0.5 in `CMakeLists.txt`, `pyproject.toml` and `yatricespy.__version__`.
- `python/README.md` says that the type hints carry these descriptions.

### Notes
- The descriptions were checked against `bindings/bindings.cpp` and `cpp/src`, which led to three corrections: `set_diagonal` raises `WrongSizeError`, and `add_to_rows` and `subtract_from_rows` raise `SizeMismatchError`.

## [0.0.4] - 2026-11-21

`Matrix` reaches Python. Everything the C++ `Matrix` could do in 0.0.3 can now be done from yatricespy.

### Added

**yatricespy (Python)**
- `yt.Matrix` (float64, also `yt.Matrixd`) and `yt.Matrixf` (float32), bound to `Matrix<double>` and `Matrix<float>`.
  - Constructors for zeros (`Matrix(2, 3)`), a constant (`Matrix(2, 3, 7.0)`) and a list of rows (`Matrix([[1, 2], [3, 4]])`, which also accepts a 2-D NumPy array).
  - `shape`, `rows`, `cols`, `size`, `len`, `empty` and `is_square`.
  - `A[i, j]` for reading and writing, with negative indices; row and column indices are checked separately and the error names the axis.
  - `tolist`, `flatten`, `reshape`, `copy`, `copy.copy` and `copy.deepcopy`.
  - `repr` and `str` with aligned columns, for example `Matrix([[1, 2],\n        [3, 4]])`.
  - Arithmetic, entry by entry: `+`, `-`, unary `-` and `+`, `*` and `/` by a scalar, and `+=`, `-=`, `*=`, `/=` in place. Also `fill`, `scale` and `apply(f)`.
  - `transposed()`, the NumPy-style property `A.T`, and `transpose_in_place()`.
  - `trace`, `diagonal(k)` and `set_diagonal(d, k)`.
  - The three row operations `swap_rows`, `scale_row` and `add_row_multiple`, with checked indices.
  - Reductions: `sum`, `mean`, `min`, `max`, `max_abs`, `all_finite`, `sum_rows`, `sum_cols`, `mean_rows` and `mean_cols`.
  - `dtype`, `alignment` and `default_tolerance()`, as on `Vec`.
- New module functions `yt.add_to_rows`, `yt.subtract_from_rows` and `yt.centre_columns`; `yt.hadamard` and `yt.allclose` now accept two matrices as well as two vectors.
- The four matrix errors as Python classes: `yt.ShapeMismatchError`, `yt.NotSquareError`, `yt.RaggedRowsError` and `yt.EmptyMatrixError`. Each inherits from `yt.YatricesError` and from `ValueError`.
- Type hints for all of the above in `_yatricespy.pyi`.
- `python/examples/matrix_tour.py` and `python/tests/test_matrix.py` (29 tests against NumPy, run for both `Matrix` and `Matrixf`).

### Changed
- The version number is now 0.0.4 in `CMakeLists.txt`, `pyproject.toml` and `yatricespy.__version__`.
- The main README, `python/README.md` and `TESTING.md` describe the Python `Matrix`; `TESTING.md` no longer claims that the C++ tests are empty.

### Notes
- Verified on Linux (g++ 11.4, Python 3.10): 54 Python tests pass (25 for `Vec`, 29 for `Matrix`) and both Python examples run.
- `A @ B` and `A @ x` are still missing; the matrix products are the first item of `ROADMAP.md`.

## [0.0.3] - 2026-11-20

The whole project moves from C++17 to C++20. The public API is unchanged: code that compiled against 0.0.2 compiles against 0.0.3 with a C++20 compiler.

### Changed

**YatricesEngine (C++20)**
- The required standard is now C++20, in `CMakeLists.txt` (`CMAKE_CXX_STANDARD 20`) and in `cpp/CMakeLists.txt` (`cxx_std_20`, which propagates to anything that links against the engine). Supported compilers: GCC 10, Clang 15 and Visual Studio 2019 16.10, or newer.
- A new concept, `Scalar`, replaces the `static_assert` inside `Vec` and `Matrix`. Every class template and free function that takes a `Vec<T>` or a `Matrix<T>` is now written `template <Scalar T>`, so `Vec<int>` is rejected at the point of use with "constraints not satisfied" instead of an error from deep inside the class.
- `apply` is constrained with `std::invocable<T>`; `default_tolerance` with `std::floating_point`; `approx_equal` with a `requires` clause in place of its `static_assert`.
- `non_deduced_t<T>` is now an alias for the standard `std::type_identity_t<T>`; the hand-written `non_deduced` struct is gone.
- The alignment hint in `cpp/src/internal.hpp` uses the portable `std::assume_aligned<64>` rather than the GCC/Clang built-in, so MSVC now receives it too.
- The version number is now 0.0.3 in `CMakeLists.txt`, `pyproject.toml` and `yatricespy.__version__`.

**Project**
- The READMEs, the badge, the SVG banners, the VS Code build task and the lessons (`run_lessons.py`, `README.txt`) now say C++20 and pass `-std=c++20` or `/std:c++20`.
- `cpp/README.md` gains a "Language standard" section listing the C++20 features the engine uses.

### Removed
- `operator!=` for `Vec`. C++20 rewrites `a != b` as `!(a == b)` automatically, so `!=` keeps working in C++ and in Python.

### Notes
- Verified on Linux (g++ 11.4, Python 3.10): 230 C++ checks, the three examples and the 25 Python tests pass; the `should_fail` lessons still fail to compile as intended.
- The PNG banners in `assets/github/images/` still read C++17; they must be re-exported from the updated SVGs.

## [0.0.2] - 2026-11-18

Matrices arrive in the C++ engine, the C++ tests become real, and the source code loses its comments. Python bindings for `Matrix` come in a later release.

### Added

**YatricesEngine (C++17)**
- `Matrix<T>` for `float` and `double`, with the aliases `Matrixf` and `Matrixd`. It follows the design of `Vec`.
  - Row-major storage in a single buffer aligned on a 64-byte boundary; each object occupies 24 bytes (a pointer, the number of rows and the number of columns).
  - Constructors for zeros, a constant, uninitialised memory and a nested list such as `{{1, 2}, {3, 4}}`.
  - A complete rule of five; a copy reuses the existing buffer whenever the element count matches.
  - Element access through `(i, j)` (unchecked) and `at(i, j)` (checked), along with `data()`, `row_data(i)`, `begin()` and `end()`.
  - Shape: `rows`, `cols`, `size`, `empty`, `is_square`, `reshape` and `flatten`.
  - Arithmetic, entry by entry: `+`, `-`, unary `-`, `*` and `/` by a scalar, with `+=`, `-=`, `*=` and `/=`; temporaries are reused, as with `Vec`. Also `fill`, `scale`, `apply` and `hadamard`.
  - `transposed()` (cache-blocked, about 5 to 8 times faster than the plain double loop on 1024 x 1024 and 2048 x 2048 matrices) and `transpose_in_place()`.
  - `trace`, `diagonal(k)` and `set_diagonal(d, k)`.
  - The three elementary row operations: `swap_rows`, `scale_row` and `add_row_multiple`.
  - Reductions: `sum`, `mean`, `min`, `max`, `max_abs`, `all_finite`, `sum_rows`, `sum_cols`, `mean_rows` and `mean_cols`. `sum_cols` adds whole rows rather than walking down columns, which makes it about 20 times faster on large matrices.
  - Broadcasting: `add_to_rows`, `subtract_from_rows` and `centre_columns`.
  - `allclose`, `to_string` (columns aligned) and `operator<<`.
- New `Vec` features: `ones`, `unit` and `linspace`; `apply`; `argmin` and `argmax`; `prod`, `variance` and `stddev`; `normalise` and `normalised`; `count_nonzero` and `has_nan`; the free functions `lincomb`, `lerp`, `distance`, `distance1`, `distance_inf` and `cosine_similarity`; exact `==` and `!=`.
- New error types: `ShapeMismatchError`, `NotSquareError`, `RaggedRowsError` and `EmptyMatrixError`. `IndexError` can now name the axis (row or column) and `AllocationSizeError` reports a matrix whose `rows * cols` overflows.
- An example program, `example_matrix_ops`, and the first real engine tests (230 checks) in `cpp/tests/test_main.cpp`.

### Changed
- The version number is now 0.0.2 everywhere it appears: `CMakeLists.txt`, `pyproject.toml`, `yatricespy.__version__` and the README badge.
- The main README now describes the state of 0.0.2 (Matrix in C++, real C++ tests, what is still missing) and announces the planned PyPI and vcpkg releases.
- `cpp/README.md` lists the `Matrix` type, the new `Vec` functions, the new errors and the `matrix_ops` example; `python/README.md` explains that yatricespy is not on PyPI yet.
- The aligned allocator and the fast loops moved from `vector.cpp` into the private header `cpp/src/internal.hpp`, so that `Vec` and `Matrix` share them.

### Removed
- Every comment in the source code: all `.cpp`, `.hpp` and `.h` files of YatricesEngine, the pybind11 bindings and the C API, plus the comments in the CMake files and the Python package, tests and examples. The code is meant to read on its own; explanations live in the READMEs. A copy of the commented files is kept on my computer, outside the repository. The stubs in `after/` keep their comments, since they are nothing but comments.

### Planned
- yatricespy will be published on [PyPI](https://pypi.org/), so that `pip install yatricespy` works without cloning the repository.
- YatricesEngine will be published on [vcpkg](https://vcpkg.io/), so that C++ projects can depend on it directly.

### Fixed
- `Vec::operator+=` and `Vec::operator-=` passed the same pointer twice to a kernel whose arguments are marked `__restrict__`. That is undefined behaviour, even though the results happened to be correct. They now use a dedicated in-place kernel.

## [0.0.1] - 2026-11-16

The first release. It provides a vector type in C++, which is also available from Python. Matrices are the next step; the order of work is set out in `ROADMAP.md`.

### Added

**YatricesEngine (C++17)**
- `Vec<T>` for `float` and `double`, with the aliases `Vecf` and `Vecd`.
  - Each object occupies 16 bytes (a pointer and a size), and its buffer is aligned on a 64-byte boundary.
  - Constructors for `n` zeros, `n` copies of a value, `n` uninitialised elements (via the `uninitialised` tag), and an initialiser list such as `{1.0, 2.0, 3.0}`.
  - A complete rule of five: copies reuse the existing buffer where the sizes match, and moves never copy.
  - Element access through `[]` (unchecked) and `at()` (checked).
- Arithmetic: `+`, `-`, unary `-`, and `*` and `/` by a scalar, together with `+=`, `-=`, `*=` and `/=`.
  - Temporaries are reused, so that `x + y + z` allocates memory only once.
  - `2 * v` is accepted even when `v` holds doubles.
- Kernels: `fill`, `scale`, `axpy` and `dot`.
- Products: `hadamard`, and `cross` for three-dimensional vectors only.
- Norms: `norm1`, `norm2` (protected against overflow) and `norm_inf`.
- Reductions: `sum`, `mean`, `min` and `max`.
- Geometry: `angle` and `project`.
- Floating-point helpers: `approx_equal`, `allclose`, `default_tolerance` and `all_finite`.
- Printing through `to_string` and `operator<<`. Values are rounded only on output, never in storage.
- Error types: `IndexError`, `SizeMismatchError`, `EmptyVectorError`, `WrongSizeError`, `ZeroVectorError`, `AllocationSizeError` and `OutOfMemoryError`.
- A single umbrella header, `yatrices/yatrices.hpp`, which includes the entire engine.
- Two example programs: `example_vector_ops` and `example_float_sum`.

**yatricespy (Python 3.10+)**
- Python bindings for the whole of the engine, built with scikit-build-core and pybind11.
  - `Vec` (double precision, also available as `Vecd`) and `Vecf` (single precision), each of which may be constructed from a size, from a size and a value, or from any sequence of numbers.
  - Element access by index, including negative indices, together with iteration, `len()`, `tolist()` and copying.
  - All arithmetic operators: `+`, `-`, unary `-` and `+`, multiplication and division by a scalar, and the in-place forms `+=`, `-=`, `*=` and `/=`, which modify the existing object rather than creating a new one.
  - The `@` operator as a shorthand for the dot product, in keeping with NumPy.
  - Every method of the C++ vector: `fill`, `scale`, `axpy`, `dot`, `norm1`, `norm2`, `norm_inf`, `sum`, `mean`, `min`, `max` and `all_finite`.
  - The free functions `hadamard`, `cross`, `angle`, `project`, `allclose` and `approx_equal`.
- Each engine error is raised in Python as an exception class of its own. Every class derives both from `YatricesError` and from the corresponding built-in exception (`IndexError`, `ValueError` or `MemoryError`), so that existing `except` clauses behave as expected.
- Type hints (`_yatricespy.pyi` and `py.typed`), enabling editors to offer autocompletion and to check calls.
- A suite of 25 tests, in which every numerical result is verified against NumPy, and an example script, `python/examples/vector_tour.py`.

**Project**
- A CMake build, with options to build only the parts required (tests, examples, Python module, C API).
- A README for each library, together with `TESTING.md` and `ROADMAP.md`, which sets out the next ten algorithms and the order in which they depend upon one another.
- The logo and three banners.
- The C++ tests and the C API are placeholders for the time being.

### Notes
- Verified on Windows (MSYS2 g++, Python 3.14) and on Linux (g++, Python 3.13).

[Unreleased]: https://github.com/yassinox12834/yatrices/compare/v0.0.5...HEAD
[0.0.5]: https://github.com/yassinox12834/yatrices/compare/v0.0.4...v0.0.5
[0.0.4]: https://github.com/yassinox12834/yatrices/compare/v0.0.3...v0.0.4
[0.0.3]: https://github.com/yassinox12834/yatrices/compare/v0.0.2...v0.0.3
[0.0.2]: https://github.com/yassinox12834/yatrices/compare/v0.0.1...v0.0.2
[0.0.1]: https://github.com/yassinox12834/yatrices/releases/tag/v0.0.1
