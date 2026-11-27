#pragma once



#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>

#include "bitsection.h"
#include "math_func.h"

static int g_failed = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            ++g_failed;                                                      \
            std::cout << "    FAIL line " << __LINE__ << ": " #cond "\n";    \
        }                                                                    \
    } while (0)

#define RUN(test)                                                            \
    do {                                                                     \
        int before = g_failed;                                               \
        test();                                                              \
        std::cout << (g_failed == before ? "[ok]   " : "[FAIL] ")            \
                  << #test << "\n";                                          \
    } while (0)

static const double TEST_EPS = 1e-5;
static const double TEST_H   = 1e-6;

static std::string to_str(RESULT r) {
    std::ostringstream o;
    o << r;
    return o.str();
}

// ---------------------------------------------------------------- статусы

// Все статусы должны печататься по имени, иначе в CSV будет UNKNOWN
void test_result_names() {
    const RESULT all[] = {
        RESULT::SUCCESS, RESULT::NO_SIGN_CHANGE, RESULT::ITER_LIMIT,
        RESULT::INCORRECT_INPUT, RESULT::INIT_APROX_NOT_FOUND,
        RESULT::BAD_DERIVATIVE, RESULT::STAGNATION,
        RESULT::OUT_OF_INTERVAL, RESULT::ERROR
    };
    for (RESULT r : all) {
        CHECK(to_str(r) != "UNKNOWN");
    }
    CHECK(to_str(RESULT::STAGNATION) == "STAGNATION");
    CHECK(to_str(RESULT::OUT_OF_INTERVAL) == "OUT_OF_INTERVAL");
}

// ---------------------------------------------------------------- бисекция

void test_bisection_simple_root() {
    auto f = [](double x) { return x - 1; };
    bisection b(TEST_EPS, TEST_EPS, 100);
    auto r = b(f, 0.0, 3.0);
    CHECK(r.res == RESULT::SUCCESS);
    CHECK(r.root.has_value());
    CHECK(r.discrepancy.has_value());
    if (r.root) CHECK(std::abs(*r.root - 1.0) < 2 * TEST_EPS);
}

void test_bisection_swapped_ends() {
    auto f = [](double x) { return x - 1; };
    bisection b(TEST_EPS, TEST_EPS, 100);
    auto r = b(f, 3.0, 0.0);
    CHECK(r.res == RESULT::SUCCESS);
    if (r.root) CHECK(std::abs(*r.root - 1.0) < 2 * TEST_EPS);
}

void test_bisection_no_sign_change() {
    auto f = [](double x) { return x * x + 1; };
    bisection b(TEST_EPS, TEST_EPS, 100);
    CHECK(b(f, -1.0, 1.0).res == RESULT::NO_SIGN_CHANGE);
}

void test_bisection_zero_at_endpoint() {
    auto f = [](double x) { return x - 1; };
    bisection b(TEST_EPS, TEST_EPS, 100);

    auto left = b(f, 1.0, 3.0);
    CHECK(left.res == RESULT::SUCCESS);
    CHECK(left.iter_count == 0);
    if (left.root) CHECK(std::abs(*left.root - 1.0) < TEST_EPS);

    auto right = b(f, -1.0, 1.0);
    CHECK(right.res == RESULT::SUCCESS);
    CHECK(right.iter_count == 0);
}

void test_bisection_zero_in_middle() {
    auto f = [](double x) { return x - 1; };
    bisection b(TEST_EPS, TEST_EPS, 100);
    auto r = b(f, 0.0, 2.0);   // первая же середина = 1
    CHECK(r.res == RESULT::SUCCESS);
    CHECK(r.iter_count == 1);
}

void test_bisection_incorrect_input() {
    auto f = [](double x) { return x - 1; };
    bisection b(TEST_EPS, TEST_EPS, 100);
    CHECK(b(f, 2.0, 2.0).res == RESULT::INCORRECT_INPUT);
}

void test_bisection_iter_limit() {
    auto f = [](double x) { return x - 1; };
    bisection b(1e-12, 1e-12, 3);
    auto r = b(f, 0.0, 3.0);
    CHECK(r.res == RESULT::ITER_LIMIT);
    CHECK(r.iter_count == 3);
}

// Критерий бисекции - длина отрезка. На крутой функции невязка в конце
// может быть больше eps_y, но это всё равно успех по аргументу.
void test_bisection_steep_function() {
    auto f = [](double x) { return 1000.0 * (x - 1.0); };
    bisection b(TEST_EPS, TEST_EPS, 100);
    auto r = b(f, 0.0, 3.3);
    CHECK(r.res == RESULT::SUCCESS);
    CHECK(r.discrepancy.has_value());
    if (r.root) CHECK(std::abs(*r.root - 1.0) < 2 * TEST_EPS);
}

// ---------------------------------------------------------------- Ньютон

void test_newton_sqrt2() {
    auto f = [](double x) { return x * x - 2; };
    newton n(TEST_EPS, TEST_EPS, 100, TEST_H);
    auto r = n(f, 1.0);
    CHECK(r.res == RESULT::SUCCESS);
    if (r.root) CHECK(std::abs(*r.root - std::sqrt(2.0)) < 1e-4);
    if (r.discrepancy) CHECK(*r.discrepancy < TEST_EPS);
}

void test_newton_start_at_root() {
    auto f = [](double x) { return x - 1; };
    newton n(TEST_EPS, TEST_EPS, 100, TEST_H);
    auto r = n(f, 1.0);
    CHECK(r.res == RESULT::SUCCESS);
    CHECK(r.iter_count == 0);
}

void test_newton_zero_derivative() {
    auto f = [](double x) { return x * x + 1; };
    newton n(TEST_EPS, TEST_EPS, 100, TEST_H);
    CHECK(n(f, 0.0).res == RESULT::BAD_DERIVATIVE);   // f'(0) = 0, делить нельзя
}

void test_newton_iter_limit() {
    auto f = [](double x) { return x * x - 2; };
    newton n(1e-12, 1e-12, 2, TEST_H);
    CHECK(n(f, 100.0).res == RESULT::ITER_LIMIT);
}

// Пункт ТЗ: малый шаг при большой невязке - не успех.
// f = x^2, корень двойной, шаг Ньютона = x/2, невязка падает медленно.
void test_newton_small_step_large_residual() {
    auto f = [](double x) { return x * x; };
    newton n(1e-3, 1e-9, 100, TEST_H);
    auto r = n(f, 1.0);
    CHECK(r.res == RESULT::STAGNATION);
    CHECK(r.res != RESULT::SUCCESS);
    if (r.discrepancy) CHECK(*r.discrepancy > 1e-9);
}

// ---------------------------------------------------------------- root_scaner

static root_scaner make_scanner() {
    return root_scaner(bisection(TEST_EPS, TEST_EPS, 200), newton(TEST_EPS, TEST_EPS, 200, TEST_H));
}

void test_scan_two_simple_roots() {
    auto f = [](double x) { return x * x - 2; };
    auto ex = make_scanner();
    const double r2 = std::sqrt(2.0);

    auto bis = ex.scan_bisection(f, 0.0, -3.0, 3.0, 0.5);
    auto m_b = ex.merge_root(bis);
    CHECK(m_b.size() == 2);

    auto newt = ex.scan_newton(f, 0.0, -3.0, 3.0, 0.5);
    auto m_n = ex.merge_root(newt);
    CHECK(m_n.size() == 2);

    for (double x : m_b) CHECK(std::abs(std::abs(x) - r2) < 1e-4);
    for (double x : m_n) CHECK(std::abs(std::abs(x) - r2) < 1e-4);
}

// Каждый запуск должен попасть в лог, даже неудачный (x0 = 0 -> BAD_DERIVATIVE)
void test_scan_newton_logs_every_start() {
    auto f = [](double x) { return x * x - 2; };
    auto ex = make_scanner();
    auto res = ex.scan_newton(f, 0.0, -3.0, 3.0, 0.5);
    CHECK(res.size() == 13);   // узлы -3, -2.5, ..., 3
    bool has_bad = false;
    for (const auto& r : res) {
        CHECK(r.type == METHOD_TYPE::NEWTON);
        if (r.res.res == RESULT::BAD_DERIVATIVE) has_bad = true;
    }
    CHECK(has_bad);
}

// Двойной корень: узел сетки точно в нуле. Дубли должны склеиться в один корень.
void test_scan_double_root_merged() {
    auto f = [](double x) { return x * x; };
    auto ex = make_scanner();

    auto bis = ex.scan_bisection(f, 0.0, -1.0, 1.0, 0.25);
    CHECK(ex.merge_root(bis).size() == 1);

    auto newt = ex.scan_newton(f, 0.0, -1.0, 1.0, 0.25);
    CHECK(ex.merge_root(newt).size() == 1);
}

// Корень вне отрезка не должен попасть в результат
void test_scan_newton_out_of_interval() {
    auto f = [](double x) { return x - 5; };
    auto ex = make_scanner();
    auto res = ex.scan_newton(f, 0.0, 0.0, 3.0, 0.5);
    CHECK(!res.empty());
    for (const auto& r : res) CHECK(r.res.res == RESULT::OUT_OF_INTERVAL);
    CHECK(ex.merge_root(res).empty());
}

// Влияние шага сетки (пункт 6 ТЗ): два близких корня 1.1 и 1.3.
// Грубая сетка бисекции их пропускает (нет смены знака), мелкая находит,
// Ньютон находит оба и на грубой сетке.
void test_scan_grid_step_effect() {
    auto f = [](double x) { return (x - 1.1) * (x - 1.3); };
    auto ex = make_scanner();

    auto coarse = ex.scan_bisection(f, 0.0, 0.0, 3.0, 0.5);
    CHECK(ex.merge_root(coarse).size() == 0);

    auto fine = ex.scan_bisection(f, 0.0, 0.0, 3.0, 0.01);
    CHECK(ex.merge_root(fine).size() == 2);

    auto newt = ex.scan_newton(f, 0.0, 0.0, 3.0, 0.5);
    CHECK(ex.merge_root(newt).size() == 2);
}

// ---------------------------------------------------------------- math_func

void test_intervals_are_ordered() {
    square  a(0, 0, 1);
    cube    b(0, 0, 1);
    qwadro  c(0, 0, 1);
    trigon  d(0, 0, 1);
    CHECK(a.x_interval.first < a.x_interval.second && a.mu_interval.first < a.mu_interval.second);
    CHECK(b.x_interval.first < b.x_interval.second && b.mu_interval.first < b.mu_interval.second);
    CHECK(c.x_interval.first < c.x_interval.second && c.mu_interval.first < c.mu_interval.second);
    CHECK(d.x_interval.first < d.x_interval.second && d.mu_interval.first < d.mu_interval.second);
}

template<typename Func>
static size_t count_roots(Func& func, double mu, double step, bool use_newton) {
    auto f = [&func, mu](double x) { return func(x, mu); };
    auto ex = make_scanner();
    if (use_newton) {
        auto res = ex.scan_newton(f, mu, func.x_interval.first, func.x_interval.second, step);
        return ex.merge_root(res).size();
    }
    auto res = ex.scan_bisection(f, mu, func.x_interval.first, func.x_interval.second, step);
    return ex.merge_root(res).size();
}

// Известное число корней для p = 0, q = 0, s = 1: оба метода должны совпасть с ним
void test_known_root_counts() {
    for (bool nw : { false, true }) {
        square s(0, 0, 1);
        CHECK(count_roots(s, 1.0, 0.1, nw) == 2);    // x^2 = 1
        CHECK(count_roots(s, -0.5, 0.1, nw) == 0);   // x^2 = -0.5

        cube c(0, 0, 1);
        CHECK(count_roots(c, 0.0, 0.1, nw) == 3);    // x^3 - 3x = 0
        CHECK(count_roots(c, 2.5, 0.1, nw) == 1);    // x^3 - 3x + 2.5 = 0

        qwadro q(0, 0, 1);
        CHECK(count_roots(q, 0.5, 0.1, nw) == 4);    // x^4 - 2x^2 + 0.5 = 0
        CHECK(count_roots(q, 1.5, 0.1, nw) == 0);    // корней нет

        trigon t(0, 0, 1);
        CHECK(count_roots(t, 0.0, 0.1, nw) == 4);    // cos x = 0 на [-2pi, 2pi]
    }
}

// ---------------------------------------------------------------- main

inline int run_tests() {
    RUN(test_result_names);

    RUN(test_bisection_simple_root);
    RUN(test_bisection_swapped_ends);
    RUN(test_bisection_no_sign_change);
    RUN(test_bisection_zero_at_endpoint);
    RUN(test_bisection_zero_in_middle);
    RUN(test_bisection_incorrect_input);
    RUN(test_bisection_iter_limit);
    RUN(test_bisection_steep_function);

    RUN(test_newton_sqrt2);
    RUN(test_newton_start_at_root);
    RUN(test_newton_zero_derivative);
    RUN(test_newton_iter_limit);
    RUN(test_newton_small_step_large_residual);

    RUN(test_scan_two_simple_roots);
    RUN(test_scan_newton_logs_every_start);
    RUN(test_scan_double_root_merged);
    RUN(test_scan_newton_out_of_interval);
    RUN(test_scan_grid_step_effect);

    RUN(test_intervals_are_ordered);
    RUN(test_known_root_counts);

    std::cout << (g_failed == 0 ? "\nALL PASSED\n" : "\nFAILED checks: ")
              << (g_failed == 0 ? "" : std::to_string(g_failed) + "\n");
    return g_failed == 0 ? 0 : 1;
}