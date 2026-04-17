#include "JsonHelper.h"
#include <fstream>
#include <memory>
#include <nlohmann/json.hpp>

static void params_from_json(const nlohmann::json& n, NodeModel& node) {
    if (n.contains("params") && n["params"].is_object()) {
        for (auto it = n["params"].begin(); it != n["params"].end(); ++it) {
            node.params[it.key()] = it.value().is_string() ? it.value().get<std::string>() : it.value().dump();
        }
    }
}

static GraphModel graph_from_json_object(const nlohmann::json& j);

static NodeModel node_from_json(const nlohmann::json& n) {
    NodeModel node;
    node.id = n.value("id", "");
    node.type = n.value("type", "Print");
    node.x = n.value("x", 0.0f);
    node.y = n.value("y", 0.0f);
    node.pinned = n.value("pinned", false);
    node.disabled = n.value("disabled", false);
    params_from_json(n, node);
    if (n.contains("subgraph") && n["subgraph"].is_object()) {
        GraphModel inner = graph_from_json_object(n["subgraph"]);
        node.subgraph = std::make_shared<GraphModel>(std::move(inner));
    }
    return node;
}

static GraphModel graph_from_json_object(const nlohmann::json& j) {
    GraphModel model;
    if (j.contains("globals") && j["globals"].is_object()) {
        for (auto it = j["globals"].begin(); it != j["globals"].end(); ++it) {
            model.global_variables[it.key()] =
                it.value().is_string() ? it.value().get<std::string>() : it.value().dump();
        }
    }
    if (j.contains("nodes") && j["nodes"].is_array()) {
        for (const auto& n : j["nodes"]) {
            NodeModel node = node_from_json(n);
            if (!node.id.empty()) {
                model.nodes.push_back(std::move(node));
            }
        }
    }
    if (j.contains("links") && j["links"].is_array()) {
        for (const auto& l : j["links"]) {
            const std::string from = l.value("from", "");
            const std::string to = l.value("to", "");
            if (!from.empty() && !to.empty()) {
                LinkModel lm;
                lm.from = from;
                lm.to = to;
                lm.from_port = l.value("from_port", 0);
                lm.to_port = l.value("to_port", 0);
                model.links.push_back(std::move(lm));
            }
        }
    }
    return model;
}

static nlohmann::json graph_to_json_object(const GraphModel& model) {
    nlohmann::json j;
    if (!model.global_variables.empty()) {
        j["globals"] = nlohmann::json::object();
        for (const auto& [k, v] : model.global_variables) {
            j["globals"][k] = v;
        }
    }
    j["nodes"] = nlohmann::json::array();
    j["links"] = nlohmann::json::array();
    for (const auto& n : model.nodes) {
        nlohmann::json nj;
        nj["id"] = n.id;
        nj["type"] = n.type;
        nj["x"] = n.x;
        nj["y"] = n.y;
        if (n.pinned) {
            nj["pinned"] = true;
        }
        if (n.disabled) {
            nj["disabled"] = true;
        }
        if (!n.params.empty()) {
            nj["params"] = n.params;
        }
        if (n.subgraph) {
            nj["subgraph"] = graph_to_json_object(*n.subgraph);
        }
        j["nodes"].push_back(std::move(nj));
    }
    for (const auto& l : model.links) {
        j["links"].push_back({
            {"from", l.from},
            {"to", l.to},
            {"from_port", l.from_port},
            {"to_port", l.to_port},
        });
    }
    return j;
}

void JsonHelper::save(const GraphModel& model, const std::string& path) {
    std::ofstream(path) << graph_to_json_object(model).dump(2);
}

GraphModel JsonHelper::load(const std::string& path) {
    GraphModel model;
    std::ifstream f(path);
    if (!f.is_open()) {
        return model;
    }
    nlohmann::json j;
    f >> j;
    if (!j.is_object()) {
        return model;
    }
    return graph_from_json_object(j);
}
