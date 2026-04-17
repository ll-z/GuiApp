#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_NotNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Not",
         "Not",
         "逻辑",
         30,
         "逻辑非。",
         {in_flow("exec", "流程入口"), in_bool("a", "布尔输入")},
         {out_flow("then", "流程出口"), out_bool("r", "!a")}}
    );
}
