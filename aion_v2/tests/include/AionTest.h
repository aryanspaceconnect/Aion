#ifndef AION_TEST_H
#define AION_TEST_H

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <cmath>

namespace aion {
namespace test {

    class TestSuite {
    private:
        struct TestCase {
            std::string name;
            std::function<void()> func;
        };
        std::vector<TestCase> tests;
        int passed = 0;
        int failed = 0;

    public:
        void add(const std::string& name, std::function<void()> func) {
            tests.push_back({name, func});
        }

        void run() {
            std::cout << "\n[AION TEST] Running " << tests.size() << " tests..." << std::endl;
            for (const auto& test : tests) {
                try {
                    test.func();
                    std::cout << "  [PASS] " << test.name << std::endl;
                    passed++;
                } catch (const std::exception& e) {
                    std::cout << "  [FAIL] " << test.name << " : " << e.what() << std::endl;
                    failed++;
                } catch (...) {
                    std::cout << "  [FAIL] " << test.name << " : Unknown Error" << std::endl;
                    failed++;
                }
            }
            std::cout << "[AION TEST] Result: " << passed << " Passed, " << failed << " Failed." << std::endl;
            if (failed > 0) throw std::runtime_error("Test Suite Failed");
        }
    };

    inline void assert_true(bool condition, const std::string& msg) {
        if (!condition) throw std::runtime_error(msg);
    }

    template<typename T>
    void assert_eq(T a, T b, const std::string& msg) {
        if (a != b) throw std::runtime_error(msg + " (Expected " + std::to_string(a) + ", got " + std::to_string(b) + ")");
    }

}
}

#endif
