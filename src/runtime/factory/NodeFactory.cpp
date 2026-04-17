#include "NodeFactory.h"
#include "../core/NodeMetadata.h"
#include "../nodes/AddNode.h"
#include "../nodes/AndNode.h"
#include "../nodes/BranchNode.h"
#include "../nodes/DelayNode.h"
#include "../nodes/DivNode.h"
#include "../nodes/HttpNode.h"
#include "../nodes/LoopNode.h"
#include "../nodes/MulNode.h"
#include "../nodes/NotNode.h"
#include "../nodes/OrNode.h"
#include "../nodes/GetVariableNode.h"
#include "../nodes/PrintNode.h"
#include "../nodes/SequenceNode.h"
#include "../nodes/SetVariableNode.h"
#include "../nodes/SubNode.h"
#include <unordered_map>

static std::unordered_map<std::string, NodeFactory::Creator>& node_registry() {
    static std::unordered_map<std::string, NodeFactory::Creator> r;
    return r;
}

bool NodeFactory::registerType(const std::string& type_id, Creator fn) {
    if (type_id.empty() || !fn) {
        return false;
    }
    node_registry()[type_id] = std::move(fn);
    return true;
}

void NodeFactory::ensureBuiltinsRegistered() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerAllBuiltinMetadata();
    registerType("Print", [] { return std::make_shared<PrintNode>(); });
    registerType("Delay", [] { return std::make_shared<DelayNode>(); });
    registerType("Http", [] { return std::make_shared<HttpNode>(); });
    registerType("Add", [] { return std::make_shared<AddNode>(); });
    registerType("Sub", [] { return std::make_shared<SubNode>(); });
    registerType("Mul", [] { return std::make_shared<MulNode>(); });
    registerType("Div", [] { return std::make_shared<DivNode>(); });
    registerType("And", [] { return std::make_shared<AndNode>(); });
    registerType("Or", [] { return std::make_shared<OrNode>(); });
    registerType("Not", [] { return std::make_shared<NotNode>(); });
    registerType("Branch", [] { return std::make_shared<BranchNode>(); });
    registerType("Sequence", [] { return std::make_shared<SequenceNode>(); });
    registerType("Loop", [] { return std::make_shared<LoopNode>(); });
    registerType("GetVariable", [] { return std::make_shared<GetVariableNode>(); });
    registerType("SetVariable", [] { return std::make_shared<SetVariableNode>(); });
}

std::shared_ptr<GraphNode> NodeFactory::create(const std::string& type_id) {
    ensureBuiltinsRegistered();
    const auto it = node_registry().find(type_id);
    if (it == node_registry().end()) {
        return nullptr;
    }
    return it->second();
}
