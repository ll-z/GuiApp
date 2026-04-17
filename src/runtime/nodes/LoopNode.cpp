#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_LoopNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Loop",
         "Loop",
         "控制",
         20,
         "循环控制块：入口与迭代相关端口。",
         {in_flow("body_in", "循环体入口"), in_num("max_iter", "最大迭代次数")},
         {out_flow("next", "下一轮"), out_flow("done", "结束")}}
    );
}
