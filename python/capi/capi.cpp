#include "capi.h"

#include "yatrices/errors.hpp"
#include "yatrices/matrix.hpp"
#include "yatrices/vector.hpp"

#include <algorithm>
#include <cstring>
#include <exception>
#include <new>
#include <string>

#include "internal.hpp"

#ifndef YATRICES_VERSION_STRING
#define YATRICES_VERSION_STRING "unknown"
#endif

struct yt_vec {
    yatrices::Vecd v;
};
struct yt_mat {
    yatrices::Matrixd m;
};

namespace {

using yatrices::Matrixd;
using yatrices::Vecd;

thread_local char g_last_error[512] = "";

yt_status fail(yt_status s, const char* message) noexcept {
    std::strncpy(g_last_error, message, sizeof g_last_error - 1);
    g_last_error[sizeof g_last_error - 1] = '\0';
    return s;
}

yt_status null_argument(const char* name) noexcept {
    char buf[96];
    std::strcpy(buf, "yatrices C API: argument '");
    std::strncat(buf, name, 40);
    std::strcat(buf, "' is NULL.");
    return fail(YT_ERR_NULL_ARGUMENT, buf);
}

template <typename F>
yt_status guard(F&& f) noexcept {
    try {
        f();
        return YT_OK;
    } catch (const yatrices::IndexError& e) {
        return fail(YT_ERR_INDEX, e.what());
    } catch (const yatrices::SizeMismatchError& e) {
        return fail(YT_ERR_SIZE_MISMATCH, e.what());
    } catch (const yatrices::EmptyVectorError& e) {
        return fail(YT_ERR_EMPTY, e.what());
    } catch (const yatrices::EmptyMatrixError& e) {
        return fail(YT_ERR_EMPTY, e.what());
    } catch (const yatrices::WrongSizeError& e) {
        return fail(YT_ERR_WRONG_SIZE, e.what());
    } catch (const yatrices::ZeroVectorError& e) {
        return fail(YT_ERR_ZERO_VECTOR, e.what());
    } catch (const yatrices::ShapeMismatchError& e) {
        return fail(YT_ERR_SHAPE_MISMATCH, e.what());
    } catch (const yatrices::RaggedRowsError& e) {
        return fail(YT_ERR_SHAPE_MISMATCH, e.what());
    } catch (const yatrices::NotSquareError& e) {
        return fail(YT_ERR_NOT_SQUARE, e.what());
    } catch (const yatrices::AllocationSizeError& e) {
        return fail(YT_ERR_OUT_OF_MEMORY, e.what());
    } catch (const std::bad_alloc& e) {
        return fail(YT_ERR_OUT_OF_MEMORY, e.what());
    } catch (const std::exception& e) {
        return fail(YT_ERR_UNKNOWN, e.what());
    } catch (...) {
        return fail(YT_ERR_UNKNOWN, "yatrices C API: unknown error");
    }
}


template <typename Make>
yt_status make_vec(yt_vec** out, Make make) noexcept {
    if (out == nullptr) return null_argument("out");
    *out = nullptr;
    return guard([&] { *out = new yt_vec{make()}; });
}

template <typename Make>
yt_status make_mat(yt_mat** out, Make make) noexcept {
    if (out == nullptr) return null_argument("out");
    *out = nullptr;
    return guard([&] { *out = new yt_mat{make()}; });
}

template <typename U, typename Get>
yt_status get_value(U* out, Get get) noexcept {
    if (out == nullptr) return null_argument("out");
    return guard([&] { *out = get(); });
}

std::size_t copy_text(const std::string& text, char* buf, std::size_t capacity) noexcept {
    if (buf != nullptr && capacity > 0) {
        const std::size_t n = std::min(text.size(), capacity - 1);
        std::memcpy(buf, text.data(), n);
        buf[n] = '\0';
    }
    return text.size();
}

template <typename F>
std::size_t text_of(F make, char* buf, std::size_t capacity) noexcept {
    try {
        return copy_text(make(), buf, capacity);
    } catch (...) {
        if (buf != nullptr && capacity > 0) buf[0] = '\0';
        return 0;
    }
}

}

#define YT_NEED(p) \
    do { if ((p) == nullptr) return null_argument(#p); } while (0)

extern "C" {


const char* yt_version(void) { return YATRICES_VERSION_STRING; }

const char* yt_speed_method(void) { return yatrices::detail::speed_name(); }

const char* yt_status_name(yt_status s) {
    switch (s) {
        case YT_OK:                 return "YT_OK";
        case YT_ERR_NULL_ARGUMENT:  return "YT_ERR_NULL_ARGUMENT";
        case YT_ERR_INDEX:          return "YT_ERR_INDEX";
        case YT_ERR_SIZE_MISMATCH:  return "YT_ERR_SIZE_MISMATCH";
        case YT_ERR_EMPTY:          return "YT_ERR_EMPTY";
        case YT_ERR_WRONG_SIZE:     return "YT_ERR_WRONG_SIZE";
        case YT_ERR_ZERO_VECTOR:    return "YT_ERR_ZERO_VECTOR";
        case YT_ERR_SHAPE_MISMATCH: return "YT_ERR_SHAPE_MISMATCH";
        case YT_ERR_NOT_SQUARE:     return "YT_ERR_NOT_SQUARE";
        case YT_ERR_OUT_OF_MEMORY:  return "YT_ERR_OUT_OF_MEMORY";
        case YT_ERR_UNKNOWN:        return "YT_ERR_UNKNOWN";
    }
    return "YT_ERR_UNKNOWN";
}

const char* yt_last_error(void) { return g_last_error; }


yt_status yt_vec_new(size_t n, yt_vec** out) {
    return make_vec(out, [&] { return Vecd(n); });
}

yt_status yt_vec_full(size_t n, double value, yt_vec** out) {
    return make_vec(out, [&] { return Vecd(n, value); });
}

yt_status yt_vec_from(const double* xs, size_t n, yt_vec** out) {
    if (n != 0) YT_NEED(xs);
    return make_vec(out, [&] {
        Vecd v(n, yatrices::uninitialised);
        if (n != 0) std::memcpy(v.data(), xs, n * sizeof(double));
        return v;
    });
}

yt_status yt_vec_linspace(double a, double b, size_t n, yt_vec** out) {
    return make_vec(out, [&] { return Vecd::linspace(a, b, n); });
}

yt_status yt_vec_copy(const yt_vec* v, yt_vec** out) {
    YT_NEED(v);
    return make_vec(out, [&] { return v->v; });
}

void yt_vec_free(yt_vec* v) { delete v; }


size_t yt_vec_size(const yt_vec* v) { return v == nullptr ? 0 : v->v.size(); }

double* yt_vec_data(yt_vec* v) { return v == nullptr ? nullptr : v->v.data(); }

yt_status yt_vec_get(const yt_vec* v, size_t i, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.at(i); });
}

yt_status yt_vec_set(yt_vec* v, size_t i, double value) {
    YT_NEED(v);
    return guard([&] { v->v.at(i) = value; });
}

yt_status yt_vec_to_array(const yt_vec* v, double* dst, size_t capacity) {
    YT_NEED(v);
    if (v->v.size() != 0) YT_NEED(dst);
    return guard([&] {
        if (capacity < v->v.size()) {
            throw yatrices::SizeMismatchError("yt_vec_to_array", v->v.size(), capacity);
        }
        if (v->v.size() != 0) std::memcpy(dst, v->v.data(), v->v.size() * sizeof(double));
    });
}


yt_status yt_vec_fill(yt_vec* v, double value) {
    YT_NEED(v);
    return guard([&] { v->v.fill(value); });
}

yt_status yt_vec_scale(yt_vec* v, double alpha) {
    YT_NEED(v);
    return guard([&] { v->v.scale(alpha); });
}

yt_status yt_vec_axpy(yt_vec* y, double alpha, const yt_vec* x) {
    YT_NEED(y);
    YT_NEED(x);
    return guard([&] { y->v.axpy(alpha, x->v); });
}

yt_status yt_vec_add_inplace(yt_vec* a, const yt_vec* b) {
    YT_NEED(a);
    YT_NEED(b);
    return guard([&] { a->v += b->v; });
}

yt_status yt_vec_sub_inplace(yt_vec* a, const yt_vec* b) {
    YT_NEED(a);
    YT_NEED(b);
    return guard([&] { a->v -= b->v; });
}

yt_status yt_vec_normalise(yt_vec* v) {
    YT_NEED(v);
    return guard([&] { v->v.normalise(); });
}


yt_status yt_vec_add(const yt_vec* a, const yt_vec* b, yt_vec** out) {
    YT_NEED(a);
    YT_NEED(b);
    return make_vec(out, [&] { return a->v + b->v; });
}

yt_status yt_vec_sub(const yt_vec* a, const yt_vec* b, yt_vec** out) {
    YT_NEED(a);
    YT_NEED(b);
    return make_vec(out, [&] { return a->v - b->v; });
}

yt_status yt_vec_neg(const yt_vec* a, yt_vec** out) {
    YT_NEED(a);
    return make_vec(out, [&] { return -a->v; });
}

yt_status yt_vec_mul_scalar(const yt_vec* a, double alpha, yt_vec** out) {
    YT_NEED(a);
    return make_vec(out, [&] { return a->v * alpha; });
}

yt_status yt_vec_div_scalar(const yt_vec* a, double alpha, yt_vec** out) {
    YT_NEED(a);
    return make_vec(out, [&] { return a->v / alpha; });
}

yt_status yt_vec_hadamard(const yt_vec* a, const yt_vec* b, yt_vec** out) {
    YT_NEED(a);
    YT_NEED(b);
    return make_vec(out, [&] { return yatrices::hadamard(a->v, b->v); });
}

yt_status yt_vec_cross(const yt_vec* a, const yt_vec* b, yt_vec** out) {
    YT_NEED(a);
    YT_NEED(b);
    return make_vec(out, [&] { return yatrices::cross(a->v, b->v); });
}

yt_status yt_vec_project(const yt_vec* v, const yt_vec* onto, yt_vec** out) {
    YT_NEED(v);
    YT_NEED(onto);
    return make_vec(out, [&] { return yatrices::project(v->v, onto->v); });
}

yt_status yt_vec_lincomb(double alpha, const yt_vec* u, double beta, const yt_vec* v,
                         yt_vec** out) {
    YT_NEED(u);
    YT_NEED(v);
    return make_vec(out, [&] { return yatrices::lincomb(alpha, u->v, beta, v->v); });
}

yt_status yt_vec_lerp(const yt_vec* u, const yt_vec* v, double t, yt_vec** out) {
    YT_NEED(u);
    YT_NEED(v);
    return make_vec(out, [&] { return yatrices::lerp(u->v, v->v, t); });
}


yt_status yt_vec_dot(const yt_vec* a, const yt_vec* b, double* out) {
    YT_NEED(a);
    YT_NEED(b);
    return get_value(out, [&] { return a->v.dot(b->v); });
}

yt_status yt_vec_norm1(const yt_vec* v, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.norm1(); });
}

yt_status yt_vec_norm2(const yt_vec* v, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.norm2(); });
}

yt_status yt_vec_norm_inf(const yt_vec* v, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.norm_inf(); });
}

yt_status yt_vec_sum(const yt_vec* v, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.sum(); });
}

yt_status yt_vec_prod(const yt_vec* v, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.prod(); });
}

yt_status yt_vec_mean(const yt_vec* v, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.mean(); });
}

yt_status yt_vec_min(const yt_vec* v, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.min(); });
}

yt_status yt_vec_max(const yt_vec* v, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.max(); });
}

yt_status yt_vec_argmin(const yt_vec* v, size_t* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.argmin(); });
}

yt_status yt_vec_argmax(const yt_vec* v, size_t* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.argmax(); });
}

yt_status yt_vec_variance(const yt_vec* v, int sample, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.variance(sample != 0); });
}

yt_status yt_vec_stddev(const yt_vec* v, int sample, double* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.stddev(sample != 0); });
}

yt_status yt_vec_count_nonzero(const yt_vec* v, double tol, size_t* out) {
    YT_NEED(v);
    return get_value(out, [&] { return v->v.count_nonzero(tol); });
}

yt_status yt_vec_angle(const yt_vec* a, const yt_vec* b, double* out) {
    YT_NEED(a);
    YT_NEED(b);
    return get_value(out, [&] { return yatrices::angle(a->v, b->v); });
}

yt_status yt_vec_cosine_similarity(const yt_vec* a, const yt_vec* b, double* out) {
    YT_NEED(a);
    YT_NEED(b);
    return get_value(out, [&] { return yatrices::cosine_similarity(a->v, b->v); });
}

yt_status yt_vec_distance(const yt_vec* a, const yt_vec* b, double* out) {
    YT_NEED(a);
    YT_NEED(b);
    return get_value(out, [&] { return yatrices::distance(a->v, b->v); });
}

yt_status yt_vec_distance1(const yt_vec* a, const yt_vec* b, double* out) {
    YT_NEED(a);
    YT_NEED(b);
    return get_value(out, [&] { return yatrices::distance1(a->v, b->v); });
}

yt_status yt_vec_distance_inf(const yt_vec* a, const yt_vec* b, double* out) {
    YT_NEED(a);
    YT_NEED(b);
    return get_value(out, [&] { return yatrices::distance_inf(a->v, b->v); });
}


int yt_vec_equal(const yt_vec* a, const yt_vec* b) {
    return a != nullptr && b != nullptr && a->v == b->v;
}

int yt_vec_allclose(const yt_vec* a, const yt_vec* b, double rtol, double atol) {
    return a != nullptr && b != nullptr && yatrices::allclose(a->v, b->v, rtol, atol);
}

int yt_vec_all_finite(const yt_vec* v) { return v != nullptr && v->v.all_finite(); }

int yt_vec_has_nan(const yt_vec* v) { return v != nullptr && v->v.has_nan(); }

size_t yt_vec_to_string(const yt_vec* v, char* buf, size_t capacity) {
    if (v == nullptr) return copy_text("", buf, capacity);
    return text_of([&] { return yatrices::to_string(v->v); }, buf, capacity);
}


yt_status yt_mat_new(size_t rows, size_t cols, yt_mat** out) {
    return make_mat(out, [&] { return Matrixd(rows, cols); });
}

yt_status yt_mat_full(size_t rows, size_t cols, double value, yt_mat** out) {
    return make_mat(out, [&] { return Matrixd(rows, cols, value); });
}

yt_status yt_mat_from(const double* data, size_t rows, size_t cols, yt_mat** out) {
    if (rows != 0 && cols != 0) YT_NEED(data);
    return make_mat(out, [&] {
        Matrixd A(rows, cols, yatrices::uninitialised);
        if (A.size() != 0) std::memcpy(A.data(), data, A.size() * sizeof(double));
        return A;
    });
}

yt_status yt_mat_copy(const yt_mat* A, yt_mat** out) {
    YT_NEED(A);
    return make_mat(out, [&] { return A->m; });
}

void yt_mat_free(yt_mat* A) { delete A; }


size_t yt_mat_rows(const yt_mat* A) { return A == nullptr ? 0 : A->m.rows(); }

size_t yt_mat_cols(const yt_mat* A) { return A == nullptr ? 0 : A->m.cols(); }

double* yt_mat_data(yt_mat* A) { return A == nullptr ? nullptr : A->m.data(); }

yt_status yt_mat_get(const yt_mat* A, size_t i, size_t j, double* out) {
    YT_NEED(A);
    return get_value(out, [&] { return A->m.at(i, j); });
}

yt_status yt_mat_set(yt_mat* A, size_t i, size_t j, double value) {
    YT_NEED(A);
    return guard([&] { A->m.at(i, j) = value; });
}

yt_status yt_mat_to_array(const yt_mat* A, double* dst, size_t capacity) {
    YT_NEED(A);
    if (A->m.size() != 0) YT_NEED(dst);
    return guard([&] {
        if (capacity < A->m.size()) {
            throw yatrices::SizeMismatchError("yt_mat_to_array", A->m.size(), capacity);
        }
        if (A->m.size() != 0) std::memcpy(dst, A->m.data(), A->m.size() * sizeof(double));
    });
}

yt_status yt_mat_reshape(yt_mat* A, size_t rows, size_t cols) {
    YT_NEED(A);
    return guard([&] { A->m.reshape(rows, cols); });
}

yt_status yt_mat_flatten(const yt_mat* A, yt_vec** out) {
    YT_NEED(A);
    return make_vec(out, [&] { return A->m.flatten(); });
}


yt_status yt_mat_fill(yt_mat* A, double value) {
    YT_NEED(A);
    return guard([&] { A->m.fill(value); });
}

yt_status yt_mat_scale(yt_mat* A, double alpha) {
    YT_NEED(A);
    return guard([&] { A->m.scale(alpha); });
}

yt_status yt_mat_add_inplace(yt_mat* A, const yt_mat* B) {
    YT_NEED(A);
    YT_NEED(B);
    return guard([&] { A->m += B->m; });
}

yt_status yt_mat_sub_inplace(yt_mat* A, const yt_mat* B) {
    YT_NEED(A);
    YT_NEED(B);
    return guard([&] { A->m -= B->m; });
}

yt_status yt_mat_transpose_in_place(yt_mat* A) {
    YT_NEED(A);
    return guard([&] { A->m.transpose_in_place(); });
}

yt_status yt_mat_set_diagonal(yt_mat* A, const yt_vec* d, ptrdiff_t k) {
    YT_NEED(A);
    YT_NEED(d);
    return guard([&] { A->m.set_diagonal(d->v, k); });
}

static void check_row(const char* who, const Matrixd& A, size_t i) {
    if (i >= A.rows()) throw yatrices::IndexError(who, "row", i, A.rows());
}

yt_status yt_mat_swap_rows(yt_mat* A, size_t i, size_t j) {
    YT_NEED(A);
    return guard([&] {
        check_row("yt_mat_swap_rows", A->m, i);
        check_row("yt_mat_swap_rows", A->m, j);
        A->m.swap_rows(i, j);
    });
}

yt_status yt_mat_scale_row(yt_mat* A, size_t i, double alpha) {
    YT_NEED(A);
    return guard([&] {
        check_row("yt_mat_scale_row", A->m, i);
        A->m.scale_row(i, alpha);
    });
}

yt_status yt_mat_add_row_multiple(yt_mat* A, size_t target, size_t source, double alpha) {
    YT_NEED(A);
    return guard([&] {
        check_row("yt_mat_add_row_multiple", A->m, target);
        check_row("yt_mat_add_row_multiple", A->m, source);
        A->m.add_row_multiple(target, source, alpha);
    });
}

yt_status yt_mat_add_to_rows(yt_mat* A, const yt_vec* v) {
    YT_NEED(A);
    YT_NEED(v);
    return guard([&] { yatrices::add_to_rows(A->m, v->v); });
}

yt_status yt_mat_subtract_from_rows(yt_mat* A, const yt_vec* v) {
    YT_NEED(A);
    YT_NEED(v);
    return guard([&] { yatrices::subtract_from_rows(A->m, v->v); });
}

yt_status yt_mat_centre_columns(yt_mat* A, yt_vec** out_means) {
    YT_NEED(A);
    if (out_means != nullptr) *out_means = nullptr;
    return guard([&] {
        Vecd means = yatrices::centre_columns(A->m);
        if (out_means != nullptr) *out_means = new yt_vec{std::move(means)};
    });
}


yt_status yt_mat_add(const yt_mat* A, const yt_mat* B, yt_mat** out) {
    YT_NEED(A);
    YT_NEED(B);
    return make_mat(out, [&] { return A->m + B->m; });
}

yt_status yt_mat_sub(const yt_mat* A, const yt_mat* B, yt_mat** out) {
    YT_NEED(A);
    YT_NEED(B);
    return make_mat(out, [&] { return A->m - B->m; });
}

yt_status yt_mat_neg(const yt_mat* A, yt_mat** out) {
    YT_NEED(A);
    return make_mat(out, [&] { return -A->m; });
}

yt_status yt_mat_mul_scalar(const yt_mat* A, double alpha, yt_mat** out) {
    YT_NEED(A);
    return make_mat(out, [&] { return A->m * alpha; });
}

yt_status yt_mat_div_scalar(const yt_mat* A, double alpha, yt_mat** out) {
    YT_NEED(A);
    return make_mat(out, [&] { return A->m / alpha; });
}

yt_status yt_mat_hadamard(const yt_mat* A, const yt_mat* B, yt_mat** out) {
    YT_NEED(A);
    YT_NEED(B);
    return make_mat(out, [&] { return yatrices::hadamard(A->m, B->m); });
}

yt_status yt_mat_transposed(const yt_mat* A, yt_mat** out) {
    YT_NEED(A);
    return make_mat(out, [&] { return A->m.transposed(); });
}

yt_status yt_mat_diagonal(const yt_mat* A, ptrdiff_t k, yt_vec** out) {
    YT_NEED(A);
    return make_vec(out, [&] { return A->m.diagonal(k); });
}

yt_status yt_mat_sum_rows(const yt_mat* A, yt_vec** out) {
    YT_NEED(A);
    return make_vec(out, [&] { return A->m.sum_rows(); });
}

yt_status yt_mat_sum_cols(const yt_mat* A, yt_vec** out) {
    YT_NEED(A);
    return make_vec(out, [&] { return A->m.sum_cols(); });
}

yt_status yt_mat_mean_rows(const yt_mat* A, yt_vec** out) {
    YT_NEED(A);
    return make_vec(out, [&] { return A->m.mean_rows(); });
}

yt_status yt_mat_mean_cols(const yt_mat* A, yt_vec** out) {
    YT_NEED(A);
    return make_vec(out, [&] { return A->m.mean_cols(); });
}


yt_status yt_mat_trace(const yt_mat* A, double* out) {
    YT_NEED(A);
    return get_value(out, [&] { return A->m.trace(); });
}

yt_status yt_mat_sum(const yt_mat* A, double* out) {
    YT_NEED(A);
    return get_value(out, [&] { return A->m.sum(); });
}

yt_status yt_mat_mean(const yt_mat* A, double* out) {
    YT_NEED(A);
    return get_value(out, [&] { return A->m.mean(); });
}

yt_status yt_mat_min(const yt_mat* A, double* out) {
    YT_NEED(A);
    return get_value(out, [&] { return A->m.min(); });
}

yt_status yt_mat_max(const yt_mat* A, double* out) {
    YT_NEED(A);
    return get_value(out, [&] { return A->m.max(); });
}

yt_status yt_mat_max_abs(const yt_mat* A, double* out) {
    YT_NEED(A);
    return get_value(out, [&] { return A->m.max_abs(); });
}

int yt_mat_all_finite(const yt_mat* A) { return A != nullptr && A->m.all_finite(); }

int yt_mat_allclose(const yt_mat* A, const yt_mat* B, double rtol, double atol) {
    return A != nullptr && B != nullptr && yatrices::allclose(A->m, B->m, rtol, atol);
}

size_t yt_mat_to_string(const yt_mat* A, char* buf, size_t capacity) {
    if (A == nullptr) return copy_text("", buf, capacity);
    return text_of([&] { return yatrices::to_string(A->m); }, buf, capacity);
}

}
