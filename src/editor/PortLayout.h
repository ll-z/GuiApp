#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

// 各节点类型的输入/输出端口数量（与 main.slint 中几何布局一致）
inline std::pair<int, int> nodePortCounts(const std::string& type) {
    if (type == "Delay") {
        return {1, 1};
    }
    if (type == "Http") {
        return {1, 2};
    }
    if (type == "Print") {
        return {2, 1};
    }
    if (type == "Add" || type == "Sub" || type == "Mul" || type == "Div") {
        return {3, 2};
    }
    if (type == "And" || type == "Or") {
        return {3, 2};
    }
    if (type == "Not") {
        return {2, 2};
    }
    if (type == "Branch") {
        return {2, 2};
    }
    if (type == "Sequence") {
        return {1, 3};
    }
    if (type == "Loop") {
        return {2, 2};
    }
    if (type == "SubGraph") {
        return {3, 2};
    }
    if (type == "GetVariable") {
        return {0, 1};
    }
    if (type == "SetVariable") {
        return {2, 1};
    }
    return {1, 1};
}

/// 与 graph_canvas.slint 中 `inner_nh` 一致：端口区高度（不含标题栏）。
inline float nodeInnerBodyHeight(int in_count, int out_count) {
    const int m = std::max(in_count, out_count);
    return std::max(72.0f, 36.0f + static_cast<float>(m) * 28.0f);
}

inline constexpr float kNodeTitleBarWorldHeight = 32.0f;

/// 画布上节点整体高度（含标题栏），与 Slint `nh_for` 一致。
inline float nodeCanvasHeight(int in_count, int out_count) {
    return nodeInnerBodyHeight(in_count, out_count) + kNodeTitleBarWorldHeight;
}

inline float portCenterWorldY(float node_y, float inner_h, int count, int idx) {
    if (count <= 0) {
        return node_y + kNodeTitleBarWorldHeight * 0.5f;
    }
    return node_y + kNodeTitleBarWorldHeight
        + static_cast<float>(idx + 1) * inner_h / static_cast<float>(count + 1);
}

// 兼容旧名：整卡高度（含标题栏）
inline float nodeBodyHeight(int in_count, int out_count) {
    return nodeCanvasHeight(in_count, out_count);
}

// 端口类型（用于连线匹配）
enum class PortKind { Number, Bool, String, Flow };

inline PortKind inputPortKind(const std::string& type, int idx) {
    if (type == "Add" || type == "Sub" || type == "Mul" || type == "Div") {
        return idx == 0 ? PortKind::Flow : PortKind::Number;
    }
    if (type == "And" || type == "Or") {
        return idx == 0 ? PortKind::Flow : PortKind::Bool;
    }
    if (type == "Not") {
        return idx == 0 ? PortKind::Flow : PortKind::Bool;
    }
    if (type == "Branch") {
        return idx == 0 ? PortKind::Flow : PortKind::Bool;
    }
    if (type == "Sequence") {
        return PortKind::Flow;
    }
    if (type == "Loop") {
        return idx == 0 ? PortKind::Flow : PortKind::Number;
    }
    if (type == "Print") {
        return idx == 0 ? PortKind::Flow : PortKind::String;
    }
    if (type == "Delay" || type == "Http") {
        return PortKind::Flow;
    }
    if (type == "SubGraph") {
        return idx == 0 ? PortKind::Flow : PortKind::Number;
    }
    if (type == "SetVariable") {
        return idx == 0 ? PortKind::Flow : PortKind::String;
    }
    return PortKind::Flow;
}

inline PortKind outputPortKind(const std::string& type, int idx) {
    if (type == "Add" || type == "Sub" || type == "Mul" || type == "Div") {
        return idx == 0 ? PortKind::Flow : PortKind::Number;
    }
    if (type == "And" || type == "Or" || type == "Not") {
        return idx == 0 ? PortKind::Flow : PortKind::Bool;
    }
    if (type == "Branch") {
        return PortKind::Flow;
    }
    if (type == "Sequence") {
        return PortKind::Flow;
    }
    if (type == "Loop") {
        return PortKind::Flow;
    }
    if (type == "Print" || type == "Delay") {
        return PortKind::Flow;
    }
    if (type == "Http") {
        return idx == 0 ? PortKind::Flow : PortKind::String;
    }
    if (type == "SubGraph") {
        return idx == 0 ? PortKind::Flow : PortKind::Number;
    }
    if (type == "GetVariable") {
        return PortKind::String;
    }
    if (type == "SetVariable") {
        return PortKind::Flow;
    }
    return PortKind::Flow;
}

inline bool portKindsMatch(PortKind out_k, PortKind in_k) {
    return out_k == in_k;
}

inline const char* portKindLabel(PortKind k) {
    switch (k) {
    case PortKind::Number:
        return "number";
    case PortKind::Bool:
        return "bool";
    case PortKind::String:
        return "string";
    case PortKind::Flow:
        return "flow";
    default:
        return "?";
    }
}

inline std::string defaultInputParamKey(int idx) {
    return "in_default_" + std::to_string(idx);
}

/// 画布上该输入端口显示名称（可覆盖元数据默认）
inline std::string inputDescriptionParamKey(int idx) {
    return "in_desc_" + std::to_string(idx);
}

/// "1"：有连线时必须等上游数据；"0"：不等待连线数据，流程到达时用预设值参与执行
inline std::string inputMustWaitWireParamKey(int idx) {
    return "in_must_wait_wire_" + std::to_string(idx);
}

inline std::string defaultInputValueFor(const std::string& type, int idx) {
    const PortKind k = inputPortKind(type, idx);
    if (k == PortKind::Number) {
        return "0";
    }
    if (k == PortKind::Bool) {
        return "false";
    }
    if (k == PortKind::String) {
        return "";
    }
    return "";
}
