#ifndef TESTS_TESTFRAMEWORK_H
#define TESTS_TESTFRAMEWORK_H

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace testfw {

struct TestReport
{
    int total = 0;
    int passed = 0;
    int failed = 0;
    std::vector<std::string> failures;

    void record(const std::string& name, bool ok, const std::string& detail = "")
    {
        ++total;
        if (ok) {
            ++passed;
            std::cout << "[PASS] " << name;
            if (!detail.empty()) {
                std::cout << " -- " << detail;
            }
            std::cout << "\n";
        } else {
            ++failed;
            std::ostringstream oss;
            oss << "[FAIL] " << name;
            if (!detail.empty()) {
                oss << " -- " << detail;
            }
            std::cout << oss.str() << "\n";
            failures.push_back(oss.str());
        }
    }

    int summaryExitCode(const std::string& suiteName) const
    {
        std::cout << "\n=== " << suiteName << " Summary ===\n";
        std::cout << "Total: " << total << " | Passed: " << passed << " | Failed: " << failed << "\n";
        return (failed == 0) ? 0 : 1;
    }
};

inline bool nearVal(double actual, double expected, double tol = 1e-9)
{
    return std::isfinite(actual) && std::isfinite(expected) && std::abs(actual - expected) <= tol;
}

} // namespace testfw

#endif // TESTS_TESTFRAMEWORK_H
