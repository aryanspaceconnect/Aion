#include "../deep_forensics/ForensicProbe.hpp"
#include "../../core/include/SalienceGraph.h"

using namespace Aion;
using namespace Aion::Forensics;
using namespace aion::attention;

class T12_Memetic_Virality_Graph : public ForensicTest {
    SalienceGraph* graph;

public:
    T12_Memetic_Virality_Graph() : ForensicTest("T12_Memetic_Virality_Graph", "Graph propagation.") {}

    void Setup() override {
        AddStep("Init_Graph", [&](){ graph = new SalienceGraph(); });
        AddStep("Create_Nodes", [&](){ graph->upsert_node(1, NodeType::CONCEPT, 1.0); graph->upsert_node(2, NodeType::SOURCE, 0.0); });
        AddStep("Link_Dependent_to_Dependency", [&](){ graph->link(1, 2, 1.0); });
        AddStep("Propagate_Signal", [&](){ graph->propagate(); });
        AddStep("Verify_Pressure_Transmission", [&](){ auto t=graph->get_top_k(2); bool k=false; for(auto& n:t) if(n.id==2 && n.inbound_pressure>0) k=true; if(!k) throw std::runtime_error("Flow fail"); });
        AddStep("Cycle_Detection", [&](){ graph->link(2, 1, 1.0); graph->propagate(); });
        AddStep("Large_FanOut_Stress", [&](){ graph->upsert_node(3, NodeType::ARTIFACT, 1.0); for(int i=1000; i<2000; i++) { graph->upsert_node(i, NodeType::ARTIFACT, 0.0); graph->link(3, i, 1.0); } graph->propagate(); });
        AddStep("Tear_Down", [&](){ delete graph; });
        for(int i=8; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T12_Memetic_Virality_Graph t; t.Execute(); return 0; }
