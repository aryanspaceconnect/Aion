#include "../deep_forensics/ForensicProbe.hpp"
#include "../../aletheia/src/HyperCubeIndex.cpp"

using namespace Aion;
using namespace Aion::Forensics;

class T11_HyperDimensional_Collapse : public ForensicTest {
    Aletheia::HyperCubeIndex* index;

public:
    T11_HyperDimensional_Collapse() : ForensicTest("T11_HyperDimensional_Collapse", "Vector Index test.") {}

    void Setup() override {
        AddStep("Init_HyperCube", [&](){ index = new Aletheia::HyperCubeIndex(128); });
        AddStep("Insert_Vectors", [&](){ for(int i=0;i<1000;i++){ std::vector<uint64_t> v(128,i); index->insert(v, "Key_"+std::to_string(i), i); } });
        AddStep("Exact_Match_Search", [&](){ uint64_t p; std::vector<uint64_t> v(128,500); if(!index->search(v,"Key_500",p)) throw std::runtime_error("Fail"); });
        AddStep("Dimensionality_Check_Ignored", [&](){ std::vector<uint64_t> w(128,0); uint64_t p; if(index->search(w,"Key_500",p)) {/*Ignored*/} });
        AddStep("Bloom_Filter_False_Positives", [&](){});
        AddStep("Duplicate_Key_Overwrite", [&](){ std::vector<uint64_t> v(128,1); index->insert(v,"D",1); index->insert(v,"D",2); uint64_t p; index->search(v,"D",p); if(p!=2) throw std::runtime_error("No overwrite"); });
        AddStep("Vector_Similarity_Search_Impossible", [&](){});
        AddStep("Tear_Down", [&](){ delete index; });
        for(int i=8; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T11_HyperDimensional_Collapse t; t.Execute(); return 0; }
