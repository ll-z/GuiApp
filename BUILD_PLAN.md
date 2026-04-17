# IGLE（MyGuiApp）— 与代码库对齐的重新设计



本文档在 **`.cursorrules` 架构原则** 与 **当前仓库** 之间建立映射：哪些是已有雏形、哪些需要按阶段替换或新增，避免「计划写 0%、代码已能跑」的脱节。



**文档同步说明（与仓库一致）**：运行时以 `ExecutionContext` + `DataValue` 为主；旧版 `Context`（`std::any` 单层）仍存在于 `src/runtime/core/Context.h`，**未**作为图执行主路径。插件 ABI 以 `NodePlugin.h` / `NodeMetadataRegistry::registerNodeType` 为雏形。



---



## 0. 设计边界（与规则一致）



| 原则 | 当前落实 | 下一步 |

|------|----------|--------|

| 逻辑 / UI 分离 | `GraphController` + `FlowExecutor` / `FlowGraphRuntime` + Slint；执行在 C++ 侧 | 长耗时节点（Delay/Http/子图）用 **Asio `post`/`spawn`** 与 UI 线程解耦，禁止在 `onExecute` 内直接改 UI |

| 全局 / 局部作用域 | **`ExecutionContext`**：`global_` + **`scope_stack_`**（`push_scope` / `pop_scope`），`get` 先局部后全局 | 可选：线程安全 `VariableTable`、或保持单线程执行器假设 |

| 子图节点 | **`SubGraph`** 类型 + `NodeModel::subgraph`（`shared_ptr<GraphModel>`）；`subgraph` 内独立调度；`FlowExecutor` 内递归 `flow_graph_run` | 子图 **UI**（进入/退出、面包屑）仍缺 |

| 数据流 / Pin | **`NodeMetadata`** + **`PortLayout`**（`PortKind`）；运行时 **`DataValue`**（`std::variant`），连线传递 `DataValue`；`FlowNodeContext` 与节点仍用 **string** 桥接 | 扩展 `DataValue`（list/大对象 `shared_ptr`）；可选独立 **`Pin`** 结构体 |

| 插件 DLL | `NodePlugin.h`、`NodeFactory`、**`BuiltinMetaRegister`** + 各 `nodes/*Node.cpp` 注册 | `include/api/` 稳定 C ABI + `PluginManager`（第三阶段） |

| 序列化 | **`nlohmann/json`**（`JsonHelper`），`GraphModel` 含 `global_variables`、子图嵌套 | 按规则迁移 **RapidJSON** + 版本化 schema（1.4） |

| 蓝图式 VM（实验） | **`src/runtime/vm/`**：`IgleStackVm`（opcode + native 表）、`IgleGraphVmRunner`（与 `FlowGraphStepper` 同步）、`IgleAddChainCompiler`（纯 Add 树 → RPN 字节码） | 与主流程可选融合、扩展 opcode / 编译范围 |



---



## 1. 目标目录与现状目录（迁移策略）



**规则目标**：`src/core/`、`include/api/`、`src/ui/`。



**当前仓库**（过渡期保留，按文件逐步搬迁/改名，避免 Big Bang）：



- **运行时核心**：`src/runtime/core/`（`GraphNode`、`ExecutionContext`、`DataValue`、`NodeMetadata`、`NodePlugin.h`…）

- **调度**：`src/runtime/flow/`（`FlowExecutor`、`FlowGraphRuntime`、`FlowGraphStepper`）

- **虚拟机（实验）**：`src/runtime/vm/`（`IgleStackVm`、字节码发射、`IgleGraphVmRunner`、`IgleAddChainCompiler`）

- **节点与工厂**：`src/runtime/nodes/`、`src/runtime/factory/`

- **编辑器模型与交互**：`src/editor/`（`GraphModel`、`GraphController`、`PortLayout`）

- **界面**：`src/ui/`（`main.slint`、`components/*.slint`）

- **网络 / 工具**：`src/network/`、`src/utils/`

- **其它**：`src/service/DataService.h`（示例数据服务）、`src/viewmodel/`（占位）



**建议顺序**：待类型与插件契约稳定后，再批量改 include 路径到 `src/core/`，并增设 **`include/api/`** 仅暴露插件契约头文件。



---



## 2. 模块依赖示意图



```mermaid

flowchart TB

    subgraph ui [src/ui Slint]

        V[视图与交互]

    end

    subgraph editor [src/editor]

        GM[GraphModel]

        GC[GraphController]

    end

    subgraph runtime [src/runtime]

        CTX[ExecutionContext]

        DV[DataValue]

        EX[FlowExecutor / FlowGraphRuntime]

        VM[IgleStackVm 可选]

    end

    subgraph api [include/api 未来]

        PI[插件 ABI]

    end

    V --> GC

    GC --> GM

    GC --> EX

    EX --> CTX

    EX --> DV

    VM -.-> EX

    PI -.-> EX

```



---



## 3. 分阶段任务（`[x]` 已落实，`[ ]` 未开始；保留 **部分** 说明）



### 第一阶段：微内核与原子调度



#### 1.1 基础数据模型

- [x] **`DataValue`**（`DataValue.h`）：`bool` / `int64_t` / `double` / `string` / `monostate`；**未**含 `std::any` 扩展槽、list/array、图像 `shared_ptr`。

- [ ] `Pin` 独立结构体 + `DataTypeId`；**部分**用 **`PortKind` + 端口索引**（`PortLayout.h` + 元数据）完成连线匹配。

- [ ] **`VariableTable`** 抽象；当前 **`ExecutionContext`** 内直接 `unordered_map`。

- [x] **`ExecutionContext`**：全局 `set_global` + 栈式 `set_local` / `get`（局部优先）；子图内 `push_scope` / `pop_scope`。

- **遗留**：`Context.h`（单层 `std::any`）非主路径，可后续删除或迁移示例。



#### 1.2 节点基类与内置节点

- [x] **`GraphNode`**：`executeFlow` 统一 try-catch，子类实现 `onExecute`；元数据来自 **`NodeMetadataRegistry`**。

- [x] 内置节点：Print、Delay、Http、算术、逻辑、Branch、Sequence、Loop、Get/SetVariable、SubGraph（元数据 `SubGraphType_meta.cpp`）等。

- [x] **SubGraph**：`type == "SubGraph"` + **`subgraph`** 嵌套 `GraphModel`；flow/data 端口与 `FlowExecutor` 特判一致。

- [ ] 显式 **Start** / **End** 节点（可选用 `Sequence` / 流程边代替）。



#### 1.3 递归调度引擎

- [x] **`FlowGraphStepper`** + 队列：按 **exec 边** 与 **数据前驱** 调度；**非**纯静态 DAG 拓扑排序。

- [x] **子图嵌套**：`run_node` 内对 SubGraph 调用 **`flow_graph_run`**，与 `ExecutionContext` 作用域对齐。

- [x] **`DataValue`** 在连线与 `wire_to_port` 中传递。

- [x] **实验**：`FlowExecutor::runViaBytecodeVm`、`IgleGraphVmRunner`（字节码 `CallNative` 逐步等价于 `step`）；`IgleAddChainCompiler`（纯 Add 树算术快路径）。



#### 1.4 序列化系统

- [ ] **RapidJSON** + 版本化 schema。

- [x] **`JsonHelper`**（nlohmann）：`GraphModel`、链接、全局变量、**子图递归** 读写。

- [ ] **CMake** 引入 `rapidjson` 与并行迁移策略。



---



### 第二阶段：Slint 可视化编辑器



#### 2.1 画布基础交互

- [x] 画布 **平移 / 缩放**（`viewport_x/y`、`zoom`）。

- [x] 节点从 **左侧节点库（Palette + 分组）** 点击添加；**非**拖拽到画布。

- [x] 顶栏 **仅** 删除/视图/保存/加载/执行；**不**重复节点类型按钮（与节点库树分工）。



#### 2.2 子画布进入 / 退出

- [ ] 双击子图节点进入局部编辑视图。

- [ ] 面包屑 `Root > SubGraph_A > ...`。

- **已有**：数据模型中 `subgraph` 存储；**缺** UI。



#### 2.4 变量管理器 UI

- [ ] 左侧：**全局变量** + **当前图画布局部变量**（与 `ExecutionContext` 栈一致）。



#### 2.5 连线逻辑

- [ ] **贝塞尔**连线绘制。

- [x] **连接合法性**：`PortLayout::portKindsMatch`（`GraphController::connectNodes`）。

- [x] 折线连线、拖拽连线预览（`LinkDrag`）。



#### 2.6 属性反射面板

- [ ] 选中节点后按元数据 **动态表单** 编辑 `params`。

- **部分已有**：`AppInspector` 只读说明文本；输入端口弹窗（`input_port_popup`）可改预设等。



---



### 第三阶段：插件化与工业接口

- [ ] `PluginManager`：扫描并 `LoadLibrary` / 注册节点。

- [ ] Asio：**MQTT / TCP** 节点（与现有 `HttpClient` 并存）。

- [ ] 视觉 / 运动控制节点（长耗时 worker + `shared_ptr` 图像）。

- **已有**：`asio`、`HttpNode`；**缺**统一插件 ABI 目录 `include/api/`。



---



### 第四阶段：高级运行与调试

- [ ] 运行状态机：`Auto` / `Step` / `Pause` / `Stop`。

- [ ] 连线/端口上 **实时数据** 显示。



---



## 4. 近期可执行切片（建议按周）



1. ~~**类型层**：`DataValue` / `ExecutionContext` 落地~~（**已完成**；可继续扩展 `DataValue` 能力）。

2. **CMake**：加入 `rapidjson`（vcpkg），与 `nlohmann` 并存；新代码逐步迁移。

3. **子图 UI**：双击进入、面包屑 + 与 `GraphController` 同步当前编辑子图。

4. **文档 / 插件**：在 `GraphNode` 或 `NodePlugin.h` 注释中对齐 `BUILD_PLAN` 与未来 `include/api/` 契约。



---



*最后更新时间: 2026-04-03*  

*当前任务: Phase 2.x — 子图编辑 UI / Inspector 可编辑 / 执行与 UI 线程解耦（择一推进）*


