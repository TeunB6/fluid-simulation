#pragma once
// Lightweight scope profiler. (timming utility)
//
//   void foo() {
//       PROFILE_SCOPE("foo");
//       ...
//   }
//   ...
//   profiler::report();   // prints a table at the end of the program
//
// "total" is inclusive (includes time in nested scopes), "self" excludes nested
// scopes. Self times add up to the program's wall time (plus an "untracked" row).
// NOT thread-safe: only place scopes on the main thread, outside OpenMP regions.
// Define FLUID_NO_PROFILE (CMake: -DFLUID_PROFILING=OFF) to compile it all out.

#ifdef FLUID_NO_PROFILE

#define PROFILE_SCOPE(name) ((void)0)
namespace profiler {
inline void report() {}
inline void reset() {}
}

#else

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

namespace profiler {

using Clock = std::chrono::steady_clock;

struct Entry {
    std::string name;
    std::uint64_t calls = 0;
    double totalNs = 0.0; // inclusive
    double selfNs = 0.0;  // exclusive of nested scopes
};

struct Registry {
    std::vector<Entry> entries;
    std::unordered_map<std::string, std::size_t> index;
    Clock::time_point start = Clock::now();
    double* childAccum = nullptr; // child-time accumulator of the innermost open scope

    Entry& get(const char* name) {
        auto it = index.find(name);
        if (it == index.end()) {
            it = index.emplace(name, entries.size()).first;
            entries.push_back(Entry{name});
        }
        return entries[it->second];
    }
};

inline Registry& registry() {
    static Registry r;
    return r;
}

inline void reset() {
    Registry& r = registry();
    r.entries.clear();
    r.index.clear();
    r.start = Clock::now();
    r.childAccum = nullptr;
}

class Scope {
public:
    explicit Scope(const char* name) : m_name(name), m_start(Clock::now()) {
        Registry& r = registry();
        m_parentChild = r.childAccum;
        r.childAccum = &m_child;
    }
    ~Scope() {
        const double elapsed =
            std::chrono::duration<double, std::nano>(Clock::now() - m_start).count();
        Registry& r = registry();
        Entry& e = r.get(m_name);
        e.calls += 1;
        e.totalNs += elapsed;
        e.selfNs += elapsed - m_child;
        r.childAccum = m_parentChild;
        if (m_parentChild) *m_parentChild += elapsed;
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

private:
    const char* m_name;
    Clock::time_point m_start;
    double m_child = 0.0;
    double* m_parentChild = nullptr;
};

inline void report() {
    Registry& r = registry();
    const double wallNs =
        std::chrono::duration<double, std::nano>(Clock::now() - r.start).count();

    std::vector<Entry> rows = r.entries;
    std::sort(rows.begin(), rows.end(),
              [](const Entry& a, const Entry& b) { return a.selfNs > b.selfNs; });

    double trackedSelf = 0.0;
    std::size_t nameWidth = 8;
    for (const Entry& e : rows) {
        trackedSelf += e.selfNs;
        nameWidth = std::max(nameWidth, e.name.size());
    }
    const double untracked = std::max(0.0, wallNs - trackedSelf);
    const int w = static_cast<int>(nameWidth);

    std::printf("\n=== Profile (wall time %.2f s) ===\n", wallNs * 1e-9);
    std::printf("%-*s %9s %11s %7s %11s %7s %10s\n", w, "function", "calls",
                "total ms", "total%", "self ms", "self%", "avg us");
    for (const Entry& e : rows) {
        std::printf("%-*s %9llu %11.2f %6.1f%% %11.2f %6.1f%% %10.2f\n", w, e.name.c_str(),
                    static_cast<unsigned long long>(e.calls), e.totalNs * 1e-6,
                    100.0 * e.totalNs / wallNs, e.selfNs * 1e-6, 100.0 * e.selfNs / wallNs,
                    e.totalNs / e.calls * 1e-3);
    }
    std::printf("%-*s %9s %11s %7s %11.2f %6.1f%%\n", w, "(untracked)", "", "", "",
                untracked * 1e-6, 100.0 * untracked / wallNs);
    std::printf("(total%% is inclusive of nested calls, so it can add up to more than 100%%; "
                "self%% adds up to 100%%)\n");
}

} // namespace profiler

#define PROFILE_CONCAT_INNER(a, b) a##b
#define PROFILE_CONCAT(a, b) PROFILE_CONCAT_INNER(a, b)
#define PROFILE_SCOPE(name) \
    ::profiler::Scope PROFILE_CONCAT(profileScope_, __LINE__)(name)

#endif
