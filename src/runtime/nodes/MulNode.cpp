#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_MulNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Mul",
         "Mul",
         "算术",
         30,
         "两路数字相乘。",
         {in_flow("exec", "流程入口"), in_num("a", "因数 a"), in_num("b", "因数 b")},
         {out_flow("then", "流程出口"), out_num("prod", "积")}}
    );
}
