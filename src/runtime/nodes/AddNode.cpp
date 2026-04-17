#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_AddNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Add",
         "Add",
         "算术",
         10,
         "两路数字相加。",
         {in_flow("exec", "流程入口（上游执行完后触发）"), in_num("a", "加数 a"), in_num("b", "加数 b")},
         {out_flow("then", "执行完毕后流程出口"), out_num("sum", "a + b")}}
    );
}
