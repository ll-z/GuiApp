#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_PrintNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Print",
         "Print",
         "流程",
         10,
         "将字符串输出到控制台，用于调试或展示。",
         {in_flow("exec", "流程入口"), in_str("message", "要打印的文本")},
         {out_flow("out", "流程出口，执行完后传递给下游")},
         {{"hint_print", "提示：输出到控制台"}}}
    );
}
