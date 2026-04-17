#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_AndNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"And",
         "And",
         "逻辑",
         10,
         "逻辑与。",
         {in_flow("exec", "流程入口"), in_bool("a", "布尔 a"), in_bool("b", "布尔 b")},
         {out_flow("then", "流程出口"), out_bool("r", "a && b")}}
    );
}
