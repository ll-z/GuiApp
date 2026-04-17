#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_SetVariableNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"SetVariable",
         "Set Variable",
         "变量",
         20,
         "写入当前局部变量（参数 var）；流程经端口 0 进入/离开。",
         {in_flow("in", "流程入口"), in_str("value", "要写入的值")},
         {out_flow("out", "流程出口")}}
    );
}
