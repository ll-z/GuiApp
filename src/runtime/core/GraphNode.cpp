#include "GraphNode.h"
#include "NodeMetadata.h"

void GraphNode::executeFlow(FlowNodeContext& ctx) {
    try {
        onExecute(ctx);
    } catch (const std::exception& e) {
        if (ctx.log) {
            *ctx.log << "[node " << nodeTypeId() << "] exception: " << e.what() << "\n";
        }
    } catch (...) {
        if (ctx.log) {
            *ctx.log << "[node " << nodeTypeId() << "] unknown exception\n";
        }
    }
}

std::pair<int, int> GraphNode::ioPortCounts() const {
    return NodeMetadataRegistry::portCounts(nodeTypeId());
}

bool GraphNode::inputPresettable(int port_index) const {
    const auto* m = typeMetadata();
    if (!m || port_index < 0 || port_index >= static_cast<int>(m->inputs.size())) {
        return true;
    }
    return m->inputs[static_cast<size_t>(port_index)].kind != PortKind::Flow;
}

const NodeTypeMetadata* GraphNode::typeMetadata() const {
    return NodeMetadataRegistry::find(nodeTypeId());
}
