#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

void igle_register_HttpNode_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"Http",
         "Http",
         "网络",
         10,
         "发起 HTTP GET 请求（示例节点）。",
         {in_flow("in", "流程入口")},
         {out_flow("out", "请求完成后的流程出口"), out_str("body", "响应正文（节选）")}}
    );
}
