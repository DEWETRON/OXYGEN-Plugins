// Minimal unit-test helper: no dependencies, header only.
// Use in one .cpp file per test executable:
//
//   #include "mini_test.h"
//   TEST_CASE(adds_numbers) { CHECK_EQUAL(1 + 1, 2); }
//
// A failed check prints file, line and values, and the test keeps running.
// The executable returns non-zero if any check failed, which makes ctest fail.
#pragma once

#include <cstdio>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace mini_test
{
    struct Case
    {
        const char* name;
        std::function<void()> run;
    };

    inline std::vector<Case>& cases()
    {
        static std::vector<Case> list;
        return list;
    }

    inline int& failures()
    {
        static int count = 0;
        return count;
    }

    struct Registrar
    {
        Registrar(const char* name, std::function<void()> run) { cases().push_back({name, std::move(run)}); }
    };

    inline void fail(const char* file, int line, const std::string& message)
    {
        ++failures();
        std::cerr << file << ":" << line << ": check failed: " << message << std::endl;
    }

    template <typename T>
    std::string str(const T& value)
    {
        std::ostringstream out;
        out.precision(17);
        out << value;
        return out.str();
    }

    template <typename A, typename B, typename Compare>
    void compare(const char* file, int line, const A& a, const B& b, const char* text, Compare ok)
    {
        if (!ok(a, b))
        {
            fail(file, line, std::string(text) + " [" + str(a) + " vs " + str(b) + "]");
        }
    }
}

#define TEST_CASE(name)                                                       \
    static void name();                                                       \
    static const mini_test::Registrar registrar_##name(#name, &name);         \
    static void name()

#define CHECK(expr) \
    do { if (!(expr)) mini_test::fail(__FILE__, __LINE__, #expr); } while (false)

#define CHECK_COMPARE(a, b, op)                                                          \
    mini_test::compare(__FILE__, __LINE__, (a), (b), #a " " #op " " #b,                  \
                       [](const auto& x, const auto& y) { return x op y; })
#define CHECK_EQUAL(a, b) CHECK_COMPARE(a, b, ==)
#define CHECK_LT(a, b) CHECK_COMPARE(a, b, <)
#define CHECK_GT(a, b) CHECK_COMPARE(a, b, >)

int main()
{
    for (const auto& c : mini_test::cases())
    {
        const int before = mini_test::failures();
        c.run();
        std::printf("[%s] %s\n", mini_test::failures() == before ? " ok " : "FAIL", c.name);
    }
    std::printf("%zu test case(s), %d failed check(s)\n", mini_test::cases().size(), mini_test::failures());
    return mini_test::failures() == 0 ? 0 : 1;
}
