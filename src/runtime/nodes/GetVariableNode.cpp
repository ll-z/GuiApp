#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_GetVariableNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"GetVariable",
         "Get Variable",
         "变量",
         10,
         "读取当前作用域或全局变量（参数 var 为变量名）。无连线输入，适合作为纯数据源。",
         {},
         {out_str("value", "当前变量值（字符串形式）")}}
    );
}
