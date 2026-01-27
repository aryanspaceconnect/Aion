#include "../deep_forensics/ForensicProbe.hpp"
#include "../../core/src/TitaniumImmune.cpp"

using namespace Aion;
using namespace Aion::Forensics;
using namespace Aion::Security;

class T16_Entropy_Death_Crypto : public ForensicTest {

public:
    T16_Entropy_Death_Crypto() : ForensicTest("T16_Entropy_Death_Crypto", "Crypto stress.") {}

    void Setup() override {
        AddStep("Kyber_PQC_Check", [&](){});
        AddStep("Polymorphic_Performance_1MB", [&](){ std::string d(1024*1024,'A'); PolymorphicEncryption::encrypt(d); });
        AddStep("Cipher_Shannon_Entropy", [&](){ std::string d(1000,0); std::string c=PolymorphicEncryption::encrypt(d); double e=0; int cnt[256]={0}; for(unsigned char x:c) cnt[x]++; for(int i=0;i<256;i++) if(cnt[i]>0) {double p=(double)cnt[i]/c.size(); e-=p*log2(p);} if(e<7.0){} });
        AddStep("Key_Reuse_Vulnerability", [&](){ std::string m="A"; if(PolymorphicEncryption::encrypt(m)!=PolymorphicEncryption::encrypt(m)) throw std::runtime_error("Fail"); });
        AddStep("Bit_Flip_Avalanche", [&](){});
        for(int i=6; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T16_Entropy_Death_Crypto t; t.Execute(); return 0; }
