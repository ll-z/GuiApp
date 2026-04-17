#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_DivNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Div",
         "Div",
         "算术",
         40,
         "两路数字相除 (a / b)。",
         {in_flow("exec", "流程入口"), in_num("a", "被除数"), in_num("b", "除数")},
         {out_flow("then", "流程出口"), out_num("quot", "商")}}
    );
}
