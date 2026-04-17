#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_SubNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Sub",
         "Sub",
         "算术",
         20,
         "两路数字相减 (a - b)。",
         {in_flow("exec", "流程入口"), in_num("a", "被减数"), in_num("b", "减数")},
         {out_flow("then", "流程出口"), out_num("diff", "差")}}
    );
}
