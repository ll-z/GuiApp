#pragma once
#include "GraphModel.h"
#include "PortLayout.h"
#include "runtime/core/NodeMetadata.h"
#include <cmath>
#include <limits>
#include <string>

struct LinkDragSnap {
    std::string hover_to_id;
    int hover_to_port = 0;
    bool near_port = false;
    bool type_ok = false;
    float end_x = 0;
    float end_y = 0;
};

inline void recomputeLinkDrag(
    const GraphModel& model,
    float world_x,
    float world_y,
    float zoom,
    float snap_screen_px,
    const std::string& from_id,
    int from_port,
    PortKind from_kind,
    LinkDragSnap& out
) {
    const float snap_r = snap_screen_px / std::max(zoom, 0.01f);
    const float snap_r2 = snap_r * snap_r;

    out.near_port = false;
    out.type_ok = false;
    out.end_x = world_x;
    out.end_y = world_y;
    out.hover_to_id.clear();
    out.hover_to_port = 0;

    float best_d2 = std::numeric_limits<float>::infinity();

    for (const auto& n : model.nodes) {
        if (n.id == from_id) {
            continue;
        }
        const auto counts = NodeMetadataRegistry::portCounts(n.type);
        const int ic = counts.first;
        const int oc = counts.second;
        const float inner_h = nodeInnerBodyHeight(ic, oc);

        for (int pi = 0; pi < ic; ++pi) {
            const float px = n.x;
            const float py = portCenterWorldY(n.y, inner_h, ic, pi);
            const float dx = world_x - px;
            const float dy = world_y - py;
            const float d2 = dx * dx + dy * dy;
            if (d2 < snap_r2 && d2 < best_d2) {
                best_d2 = d2;
                const PortKind in_k = inputPortKind(n.type, pi);
                out.near_port = true;
                out.hover_to_id = n.id;
                out.hover_to_port = pi;
                out.type_ok = portKindsMatch(from_kind, in_k);
                out.end_x = px;
                out.end_y = py;
            }
        }
    }
}
