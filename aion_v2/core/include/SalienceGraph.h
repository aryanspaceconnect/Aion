#ifndef AION_SALIENCE_GRAPH_H
#define AION_SALIENCE_GRAPH_H
#include "../../helixdb/include/PageManager.h"
namespace aion { namespace attention {
    using NodeID = uint64_t;
    enum class NodeType { ARTIFACT, SOURCE };
    class SalienceGraph {
    public:
        void upsert_node(NodeID id, NodeType t, double e) {}
        void link(NodeID s, NodeID d, double w) {}
        void propagate() {}
    };
}}
#endif
