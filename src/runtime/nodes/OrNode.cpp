#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_OrNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Or",
         "Or",
         "逻辑",
         20,
         "逻辑或。",
         {in_flow("exec", "流程入口"), in_bool("a", "布尔 a"), in_bool("b", "布尔 b")},
         {out_flow("then", "流程出口"), out_bool("r", "a || b")}}
    );
}
