#pragma once
#include <cmath>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>

class TestRunner {
    struct Case {
        std::string suite, name;
        std::function<void()> run;
    };
    std::vector<Case> cases_;
public:
    void add(const char* suite, const char* name, std::function<void()> run) {
        cases_.push_back({suite, name, std::move(run)});
    }
    int run(const std::string& suite) const {
        int total = 0, failed = 0;
        for (const auto& c : cases_) {
            if (!suite.empty() && c.suite != suite) continue;
            ++total;
            try {
                c.run();
                std::cout << "[PASS] " << c.suite << "." << c.name << '\n';
            } catch (const std::exception& e) {
                ++failed;
                std::cout << "[FAIL] " << c.suite << "." << c.name << ": " << e.what() << '\n';
            } catch (...) {
                ++failed;
                std::cout << "[FAIL] " << c.suite << "." << c.name << ": unknown exception\n";
            }
        }
        std::cout << "\nTotal: " << total << "\nPassed: " << total-failed
                  << "\nFailed: " << failed << '\n';
        return failed || !total ? 1 : 0;
    }
};
inline void require(bool result, const char* expression, int line) {
    if (!result) throw std::runtime_error("line " + std::to_string(line) + ": " + expression);
}
#define CHECK(...) require(static_cast<bool>((__VA_ARGS__)), #__VA_ARGS__, __LINE__)
#define NEAR(a,b) CHECK(std::abs((a)-(b)) <= 1e-9)
