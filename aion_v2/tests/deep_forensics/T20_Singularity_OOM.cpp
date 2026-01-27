#include "../deep_forensics/ForensicProbe.hpp"
#include <vector>

using namespace Aion;
using namespace Aion::Forensics;

class T20_Singularity_OOM : public ForensicTest {

public:
    T20_Singularity_OOM() : ForensicTest("T20_Singularity_OOM", "OOM test.") {}

    void Setup() override {
        AddStep("Allocate_Until_Fail", [&](){
            std::vector<void*> ptrs;
            size_t total = 0;
            try {
                while(true) {
                    void* p = malloc(1024 * 1024 * 10);
                    if(!p) break;
                    std::memset(p, 1, 1024 * 1024 * 10);
                    ptrs.push_back(p);
                    total += 10;
                    if(total > 8000) break;
                }
            } catch(...) {}
            for(void* p : ptrs) free(p);
        });
        for(int i=2; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T20_Singularity_OOM t; t.Execute(); return 0; }
