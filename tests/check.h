#ifndef CHECK_H
#define CHECK_H

#include <iostream>

// Unlike assert, this also works in Release builds and shows every failure.
inline int failures = 0;

#define CHECK(condition)                                              \
    do                                                                \
    {                                                                 \
        if (!(condition))                                             \
        {                                                             \
            std::cerr << __FILE__ << ":" << __LINE__                  \
                      << ": failed: " << #condition << "\n";          \
            failures++;                                               \
        }                                                             \
    } while (false)

inline int finish_tests(const char *name)
{
    if (failures > 0)
    {
        std::cerr << failures << " " << name << " check(s) failed.\n";
        return 1;
    }
    std::cout << "All " << name << " tests passed.\n";
    return 0;
}

#endif
