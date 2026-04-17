#pragma once
#include "../core/Graph.h"
#include "../factory/NodeFactory.h"
#include "../nodes/DelayNode.h"
#include "../nodes/HttpNode.h"
#include "../nodes/PrintNode.h"
#include "../../network/HttpClient.h"
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <unordered_set>

class GraphLoader {
public:
    static Graph load(const std::string& path, HttpClient* http_client = nullptr) {
        (void)http_client;
        std::ifstream f(path);
        if (!f.is_open()) {
            return {};
        }

        nlohmann::json j;
        f >> j;

        std::unordered_map<std::string, std::shared_ptr<GraphNode>> nodeMap;
        std::unordered_set<std::string> linked_to;
        std::string first_node_id;

        if (j.contains("nodes") && j["nodes"].is_array()) {
            for (const auto& n : j["nodes"]) {
                const std::string node_id = n.value("id", "");
                const std::string node_type = n.value("type", "");
                if (node_id.empty() || node_type.empty()) {
                    continue;
                }

                auto node = NodeFactory::create(node_type);
                if (!node) {
                    continue;
                }

                if (first_node_id.empty()) {
                    first_node_id = node_id;
                }

                node->instance_id = node_id;

                if (node_type == "Print") {
                    auto p = std::static_pointer_cast<PrintNode>(node);
                    p->attributes["message"] = "Print";
                    if (n.contains("params") && n["params"].contains("message")) {
                        p->attributes["message"] = n["params"]["message"].get<std::string>();
                    }
                } else if (node_type == "Delay") {
                    auto d = std::static_pointer_cast<DelayNode>(node);
                    d->attributes["ms"] = "1000";
                    if (n.contains("params") && n["params"].contains("ms")) {
                        const auto raw_ms = n["params"]["ms"];
                        if (raw_ms.is_number_integer()) {
                            d->attributes["ms"] = std::to_string(raw_ms.get<int>());
                        } else if (raw_ms.is_string()) {
                            d->attributes["ms"] = raw_ms.get<std::string>();
                        }
                    }
                } else if (node_type == "Http") {
                    auto h = std::static_pointer_cast<HttpNode>(node);
                    if (n.contains("params") && n["params"].contains("host")) {
                        h->attributes["host"] = n["params"]["host"].get<std::string>();
                    }
                    if (n.contains("params") && n["params"].contains("path")) {
                        h->attributes["path"] = n["params"]["path"].get<std::string>();
                    }
                }

                nodeMap[node_id] = node;
            }
        }

        if (j.contains("links") && j["links"].is_array()) {
            for (const auto& l : j["links"]) {
                const std::string from = l.value("from", "");
                const std::string to = l.value("to", "");
                if (from.empty() || to.empty()) {
                    continue;
                }

                const auto it_from = nodeMap.find(from);
                const auto it_to = nodeMap.find(to);
                if (it_from == nodeMap.end() || it_to == nodeMap.end()) {
                    continue;
                }

                it_from->second->flow_next = it_to->second;
                it_to->second->flow_prev = it_from->second;
                linked_to.insert(to);
            }
        }

        Graph graph;
        if (!nodeMap.empty()) {
            std::string entry_id = first_node_id;
            for (const auto& [id, _] : nodeMap) {
                if (!linked_to.contains(id)) {
                    entry_id = id;
                    break;
                }
            }
            graph.entry = nodeMap[entry_id];
        }
        return graph;
    }
};
