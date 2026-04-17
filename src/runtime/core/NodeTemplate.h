#pragma once
#include "NodePlugin.h"

/// 插件式节点开发约定（模板）：
/// 1. 实现继承 GraphNode：实现 nodeTypeId() 与 protected onExecute(FlowNodeContext&) ；
///    对外由基类 executeFlow 统一 try/catch；输入是否可预设由基类 inputPresettable() 根据元数据推断，可 override。
/// 2. 内置类型：在对应 nodes/<Name>Node.cpp 中用 registerNodeType 注册元数据（与 igle_register_* 命名一致），
///    并在 core/BuiltinMetaRegister.cpp 中按顺序加入一次调用；插件则用 registerPluginNode(meta, creator)。
/// 3. 若节点有新的端口类型组合，请在 editor/PortLayout.h 中为该 type_id 补充 inputPortKind /
///    outputPortKind（或后续改为完全由元数据驱动端口类型）。
/// 4. 线性链可使用 flow_prev / flow_next；一般 DAG 由 FlowExecutor 调度。
/// 5. 自定义侧栏分组顺序：NodeMetadataRegistry::setGroupDisplayOrder。
