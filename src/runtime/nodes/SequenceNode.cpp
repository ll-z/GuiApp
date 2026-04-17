#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_SequenceNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Sequence",
         "Sequence",
         "流程控制",
         10,
         "顺序流程：单一流程入口，三个流程出口（Then0→Then1→Then2）。用于拉直执行链；实际执行顺序仍由图依赖与调度器决定。",
         {in_flow("In", "流程进入")},
         {out_flow("Then0", "第一路出口"), out_flow("Then1", "第二路出口"), out_flow("Then2", "第三路出口")}}
    );
}
