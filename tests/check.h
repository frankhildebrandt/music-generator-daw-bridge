#pragma once

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace check {

struct Test {
    std::string name;
    std::function<void()> run;
};

inline std::vector<Test>& tests() {
    static std::vector<Test> all;
    return all;
}

inline int& failures() {
    static int count = 0;
    return count;
}

struct Registration {
    Registration(const char* name, std::function<void()> run) { tests().push_back({name, std::move(run)}); }
};

inline void that(bool holds, const char* text, const char* file, int line) {
    if (holds)
        return;
    ++failures();
    std::fprintf(stderr, "    %s:%d: %s\n", file, line, text);
}

/// Run every test of this program and report how many conditions failed.
inline int runAll() {
    for (const auto& test : tests()) {
        const int before = failures();
        try {
            test.run();
        } catch (const std::exception& error) {
            that(false, error.what(), test.name.c_str(), 0);
        }
        std::printf("%s %s\n", failures() == before ? "ok    " : "FAILED", test.name.c_str());
    }
    return failures() == 0 ? 0 : 1;
}

} // namespace check

#define CHECK_JOIN2(a, b) a##b
#define CHECK_JOIN(a, b) CHECK_JOIN2(a, b)
#define TEST(name) static const check::Registration CHECK_JOIN(registration, __LINE__)(name, []
#define END_TEST );
#define CHECK(...) check::that((__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__)

/// The message of the exception a call throws, or an empty text.
template <typename Call>
std::string problemOf(Call&& call) {
    try {
        call();
    } catch (const std::exception& error) {
        return error.what();
    }
    return {};
}
