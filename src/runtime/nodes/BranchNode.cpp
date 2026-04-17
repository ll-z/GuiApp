#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_BranchNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Branch",
         "Branch",
         "控制",
         10,
         "条件分支：根据布尔条件选择不同出口（流程语义由运行时解释）。",
         {in_flow("exec", "流程入口"), in_bool("cond", "条件")},
         {out_flow("true_out", "条件为真时的出口"), out_flow("false_out", "条件为假时的出口")}}
    );
}
