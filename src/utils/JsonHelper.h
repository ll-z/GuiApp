#pragma once
#include "../editor/GraphModel.h"
#include <string>

class JsonHelper {
public:
    static void save(const GraphModel& model, const std::string& path = "graph.json");
    static GraphModel load(const std::string& path = "graph.json");
};
