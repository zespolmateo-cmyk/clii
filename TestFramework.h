// Mateo Clipper Pro – minimalny framework testów (bez zależności), raport w Markdown.
#pragma once

#include <atomic>
#include <cmath>
#include <cstdio>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace mtest
{
struct Registry
{
    struct Test { std::string name, title; std::function<void()> fn; };
    std::vector<Test> tests;
    static Registry& get() { static Registry r; return r; }
};

struct State
{
    int checks = 0, failures = 0, testFailures = 0;
    std::string current;
    std::vector<std::string> report;     // linie raportu Markdown
    std::vector<std::string> failedList;
    static State& get() { static State s; return s; }
};

inline void note (const std::string& line) { State::get().report.push_back (line); }

inline void check (bool ok, const std::string& what, const char* file, int line)
{
    auto& s = State::get();
    ++s.checks;
    if (! ok)
    {
        ++s.failures;
        std::ostringstream os;
        os << "BŁĄD [" << s.current << "] " << what << "  (" << file << ":" << line << ")";
        std::printf ("%s\n", os.str().c_str());
        s.failedList.push_back (os.str());
    }
}

struct AutoReg
{
    AutoReg (const char* name, const char* title, std::function<void()> fn)
    {
        Registry::get().tests.push_back ({ name, title, std::move (fn) });
    }
};

inline std::string fmt (double v, int prec = 2)
{
    char b[64];
    std::snprintf (b, sizeof (b), "%.*f", prec, v);
    return b;
}
} // namespace mtest

#define MT_CAT2(a, b) a##b
#define MT_CAT(a, b) MT_CAT2(a, b)
#define TEST_CASE(name, title)                                                   \
    static void MT_CAT(test_fn_, name)();                                        \
    static mtest::AutoReg MT_CAT(test_reg_, name) (#name, title, MT_CAT(test_fn_, name)); \
    static void MT_CAT(test_fn_, name)()

#define CHECK(cond, msg) mtest::check ((cond), (msg), __FILE__, __LINE__)
#define CHECK_NEAR(a, b, tol, msg)                                                         \
    do {                                                                                   \
        const double mt_a = (a), mt_b = (b);                                               \
        mtest::check (std::fabs (mt_a - mt_b) <= (tol),                                    \
                      std::string (msg) + " (jest " + mtest::fmt (mt_a, 6) + ", oczekiwano " \
                          + mtest::fmt (mt_b, 6) + " ± " + mtest::fmt ((tol), 6) + ")",   \
                      __FILE__, __LINE__);                                                 \
    } while (0)
