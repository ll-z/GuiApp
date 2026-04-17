#include "NodeMetadata.h"

// 各类型元数据定义在对应 nodes/*.cpp 中，此处仅保证注册顺序与原先大表一致。

void igle_register_PrintNode_metadata();
void igle_register_DelayNode_metadata();
void igle_register_HttpNode_metadata();
void igle_register_AddNode_metadata();
void igle_register_SubNode_metadata();
void igle_register_MulNode_metadata();
void igle_register_DivNode_metadata();
void igle_register_AndNode_metadata();
void igle_register_OrNode_metadata();
void igle_register_NotNode_metadata();
void igle_register_BranchNode_metadata();
void igle_register_SequenceNode_metadata();
void igle_register_LoopNode_metadata();
void igle_register_SubGraph_type_metadata();
void igle_register_GetVariableNode_metadata();
void igle_register_SetVariableNode_metadata();

void NodeMetadataRegistry::registerAllBuiltinMetadata() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;

    igle_register_PrintNode_metadata();
    igle_register_DelayNode_metadata();
    igle_register_HttpNode_metadata();
    igle_register_AddNode_metadata();
    igle_register_SubNode_metadata();
    igle_register_MulNode_metadata();
    igle_register_DivNode_metadata();
    igle_register_AndNode_metadata();
    igle_register_OrNode_metadata();
    igle_register_NotNode_metadata();
    igle_register_BranchNode_metadata();
    igle_register_SequenceNode_metadata();
    igle_register_LoopNode_metadata();
    igle_register_SubGraph_type_metadata();
    igle_register_GetVariableNode_metadata();
    igle_register_SetVariableNode_metadata();
}
