#include "../core/NodeMetadata.h"
#include "../core/NodeMetaBuilders.h"

using namespace node_meta;

/// SubGraph 无独立 GraphNode 实现类，仅类型元数据（与 FlowExecutor 中特判一致）。
void igle_register_SubGraph_type_metadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    NodeMetadataRegistry::registerNodeType(
        {"SubGraph",
         "SubGraph",
         "子图",
         10,
         "嵌套子图：内部独立调度与局部变量；引脚 in0/in1 映射为内部 __sub_in0/__sub_in1，输出 out1 读取内部 __sub_out0。",
         {in_flow("in", "流程入口"), in_num("in0", "传入内部 __sub_in0"), in_num("in1", "传入内部 __sub_in1")},
         {out_flow("out", "流程出口"), out_num("out0", "来自内部 __sub_out0")},
         {{"edit_subgraph", "编辑子图"}}}
    );
}
