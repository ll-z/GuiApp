#pragma once
#include "GraphNode.h"
#include <memory>

struct Graph {
    std::shared_ptr<GraphNode> entry;
};
