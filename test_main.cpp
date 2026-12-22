// Mateo Clipper Pro – uruchamianie testów DSP + licznik alokacji (globalny operator new).
#include "TestHelpers.h"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <new>

namespace th
{
std::atomic<long long> gAllocCount { 0 };
std::atomic<bool> gCountAllocs { false };
}

static void* countedAlloc (std::size_t n)
{
    if (th::gCountAllocs.load (std::memory_order_relaxed)) th::gAllocCount.fetch_add (1);
    if (void* p = std::malloc (n == 0 ? 1 : n)) return p;
    throw std::bad_alloc();
}

void* operator new (std::size_t n) { return countedAlloc (n); }
void* operator new[] (std::size_t n) { return countedAlloc (n); }
void* operator new (std::size_t n, const std::nothrow_t&) noexcept { try { return countedAlloc (n); } catch (...) { return nullptr; } }
void* operator new[] (std::size_t n, const std::nothrow_t&) noexcept { try { return countedAlloc (n); } catch (...) { return nullptr; } }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

int main (int argc, char** argv)
{
    std::string reportPath = "test_results_dsp.md";
    std::string only;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--report" && i + 1 < argc) reportPath = argv[++i];
        else if (a == "--only" && i + 1 < argc) only = argv[++i];
    }

    auto& reg = mtest::Registry::get();
    auto& st = mtest::State::get();
    std::vector<std::string> summary;
    int run = 0;

    for (auto& t : reg.tests)
    {
        if (! only.empty() && t.name.find (only) == std::string::npos) continue;
        ++run;
        st.current = t.name;
        const int failBefore = st.failures;
        st.report.push_back ("\n### " + t.title + " (`" + t.name + "`)\n");
        const auto t0 = std::chrono::steady_clock::now();
        t.fn();
        const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        const bool ok = st.failures == failBefore;
        if (! ok) ++st.testFailures;
        std::printf ("[%s] %s (%.1f s)\n", ok ? "OK  " : "BŁĄD", t.name.c_str(), sec);
        summary.push_back (std::string ("| ") + (ok ? "✅" : "❌") + " | " + t.title + " | `" + t.name + "` | " + mtest::fmt (sec, 1) + " s |");
    }

    std::ofstream md (reportPath);
    md << "# Wyniki testów DSP – Mateo Clipper Pro\n\n";
    md << "Testy: " << run << ", nieudane: " << st.testFailures << ", sprawdzeń: " << st.checks
       << ", nieudanych sprawdzeń: " << st.failures << "\n\n";
    md << "| Wynik | Test | Nazwa | Czas |\n|---|---|---|---|\n";
    for (auto& s : summary) md << s << "\n";
    if (! st.failedList.empty())
    {
        md << "\n## Błędy\n\n";
        for (auto& f : st.failedList) md << "- " << f << "\n";
    }
    md << "\n## Szczegóły pomiarów\n";
    for (auto& l : st.report) md << l << "\n";

    std::printf ("\nTesty: %d, nieudane: %d, sprawdzeń: %d, nieudanych sprawdzeń: %d\nRaport: %s\n",
                 run, st.testFailures, st.checks, st.failures, reportPath.c_str());
    return st.failures == 0 && run > 0 ? 0 : 1;
}
