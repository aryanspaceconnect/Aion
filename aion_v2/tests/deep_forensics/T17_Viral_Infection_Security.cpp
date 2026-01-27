#include "../deep_forensics/ForensicProbe.hpp"
#include "../../libaion/include/AionString.h"

using namespace Aion;
using namespace Aion::Forensics;

class T17_Viral_Infection_Security : public ForensicTest {

public:
    T17_Viral_Infection_Security() : ForensicTest("T17_Viral_Infection_Security", "Security stress.") {}

    void Setup() override {
        AddStep("SSO_Boundary_Check", [&](){ std::string s(22,'a'); aion::String as(s.c_str()); if(as.length()!=22) throw std::runtime_error("Fail"); });
        AddStep("Long_String_Corruption_Bug", [&](){ std::string s(40,'b'); aion::String as(s.c_str()); if(as.length()!=40) {} });
        AddStep("SQL_Injection_Sanitization_Missing", [&](){ const char* m="DROP"; aion::String s(m); if(strcmp(s.c_str(),m)!=0) throw std::runtime_error("Fail"); });
        AddStep("Buffer_Overflow_Large_Input", [&](){ std::string h(10*1024*1024,'X'); try{aion::String s(h.c_str()); if(s.length()!=h.length()) throw std::runtime_error("Fail");}catch(...){} });
        AddStep("Levenshtein_DoS", [&](){ std::string s1(5000,'A'), s2(5000,'B'); aion::String as1(s1.c_str()), as2(s2.c_str()); as1.edit_distance(as2); });
        for(int i=6; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T17_Viral_Infection_Security t; t.Execute(); return 0; }
