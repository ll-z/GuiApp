# MyGuiApp / IGLE

**IGLE**（Industrial Graph Logic Engine）——面向工业低代码场景的图形化逻辑原型：在 **Slint** 画布上编辑节点图，由 **C++20 Runtime** 做 DAG 调度与子图递归执行，逻辑与 UI 分离。

## 当前能力

- **可视化编辑**：平移/缩放画布，节点库拖拽放置，端口连线，选中与高亮。
- **运行与调试**：在独立线程执行图，日志输出到控制台；HTTP 等节点可走 Asio。
- **蓝图式运行时**：
  - **`DataValue`**：连线上的标量/字符串等（与现有算术、逻辑节点字符串入参兼容）。
  - **`ExecutionContext`**：**全局表** + **栈式局部表**；子图内默认**不可见**外层局部变量，仅通过边界变量（如 `__sub_in0` / `__sub_out0`）与父图交换。
  - **子图节点 `SubGraph`**：嵌套 `GraphModel`，递归调度。
  - **变量节点**：`GetVariable` / `SetVariable`（参数 `var` 为变量名）。
- **序列化**：`graph.json` 保存/加载节点、连线；支持根级 **`globals`** 与节点内嵌 **`subgraph`**（见 `src/utils/JsonHelper.cpp`）。

更长期的阶段划分与迁移说明见 **`BUILD_PLAN.md`**；面向 AI/协作的架构约定见 **`.cursorrules`**。

## 仓库布局

| 路径 | 说明 |
|------|------|
| `src/ui/` | Slint 入口 `main.slint`、共享类型 `graph_types.slint` |
| `src/ui/components/` | 可复用块：`app_toolbar`、`app_sidebar`、`graph_canvas`、`app_inspector`、`app_statusbar`、`input_port_popup` |
| `src/editor/` | 编辑模型 `GraphModel`、 `GraphController`、端口布局 |
| `src/runtime/core/` | `DataValue`、`ExecutionContext`、`GraphNode`、元数据注册 |
| `src/runtime/flow/` | `FlowExecutor`（拓扑调度 + 子图） |
| `src/runtime/nodes/` | 内置节点头文件 |
| `src/runtime/factory/` | `NodeFactory` |
| `src/network/` | HTTP 客户端 |
| `src/utils/` | JSON 读写 |

（目标目录与过渡期说明见 `.cursorrules` 第 5 节。）

## 依赖

- **CMake** ≥ 3.20  
- **MSVC**（建议 **x64**；与 vcpkg 中 `asio` 等包的 triplet 一致）  
- **vcpkg**：至少安装 **`asio:x64-windows`**（或与你所用 triplet 对应）  
- **Slint C++**：`CMakeLists.txt` 若检测到本地路径 `D:/soft/lib/slint/api/cpp` 则优先使用，否则 **FetchContent** 拉取 `v1.16.0`（需本机 **Rust** 工具链以编译 Slint）  
- **nlohmann_json**：由 CMake `FetchContent` 拉取；图序列化当前使用该库（规划中可向 **RapidJSON** 迁移，见 `BUILD_PLAN.md`）

## 构建（Windows）

1. 安装 **Visual Studio 2022/2026** 的 **使用 C++ 的桌面开发** 工作负载，并确保 **Windows SDK**。  
2. 准备好 **vcpkg**，并安装 Asio（示例 triplet 为 `x64-windows`）：

   ```powershell
   path\to\vcpkg\vcpkg.exe install asio:x64-windows
   ```

3. **不要使用** 命中 x86 `cl.exe` 的环境配置 Ninja（除非你同时安装了 `asio:x86-windows`）。推荐使用 **x64** 的 VS 生成器，例如：

   ```powershell
   cmake -S . -B build -G "Visual Studio 18 2026" -A x64 `
     -DCMAKE_TOOLCHAIN_FILE="D:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake"
   cmake --build build --config Debug
   ```

若 `CMAKE_TOOLCHAIN_FILE` 未传入，且本机存在 `D:/soft/lib/vcpkg/scripts/buildsystems/vcpkg.cmake`，`CMakeLists.txt` 会尝试自动使用该 toolchain（可按你的实际路径修改 `CMakeLists.txt` 中的默认值）。

生成产物示例（多配置生成器）：

- `build/Debug/MyGuiApp.exe`

## 路径与首跑提示

- **Slint 本地路径**：在 `CMakeLists.txt` 中调整 `_LOCAL_SLINT_CPP` 指向你的 `slint` 仓库 `api/cpp`。  
- **默认图保存路径**：由应用内保存逻辑决定（一般为当前工作目录下的 `graph.json`，以实际 UI 为准）。

## 故障排除

### `CU4X data error: No segmentation model for language: ja`

这条信息来自 **Slint 依赖的文本布局栈（Parley / ICU4x）**，不是你的图逻辑或 `FlowExecutor` 抛出的异常。当系统或内容区域被识别为 **日语 (`ja`)** 时，分词/断行会尝试加载 **日语专用分词数据**；当前 Slint 随依赖打包的 **ICU 数据为精简集**，可能 **不包含** 日语等需要词典的模型，于是出现该提示。

**可行处理：**

1. **Windows 区域（优先）**  
   - **设置 → 时间和语言 → 语言和区域 → 区域格式**：改为 **中文（简体，中国）** 或 **英语（美国）** 等与日语无关的格式，再启动应用。  
   - 若显示语言为日语且仍报错，可同时将 **区域格式** 设为非日语（显示语言可保留，视系统版本而定）。

2. **确认是否影响使用**  
   - 若仅为控制台/调试输出、界面仍正常，可暂时忽略；若文本排版异常，再按上一步调整区域。

3. **长期**  
   - 关注 [Slint 发行说明](https://github.com/slint-ui/slint/releases) 与上游对 **ICU/Parley 数据包** 的更新；或向 [slint-ui/slint](https://github.com/slint-ui/slint/issues) 反馈「日语区域下 ICU4x segmentation 缺失」。

---

## 文档索引

- **`BUILD_PLAN.md`** — 分阶段路线图（数据模型、编辑器、插件、调试模式等）  
- **`.cursorrules`** — IGLE 架构原则与目录迁移约定  

## 许可证

若未另行添加 `LICENSE` 文件，默认以你本地/公司政策为准；开源发布时请自行补充许可证文本。
