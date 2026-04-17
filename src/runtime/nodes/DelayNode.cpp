#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_DelayNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Delay",
         "Delay",
         "流程",
         20,
         "暂停指定毫秒数，用于节流或模拟耗时操作。",
         {in_flow("in", "流程入口")},
         {out_flow("out", "延时结束后的流程出口")}}
    );
}
