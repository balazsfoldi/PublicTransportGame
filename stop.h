#pragma once

#include <string>
#include <vector>
#include <memory>

struct Stop {
    struct Edge {
        std::shared_ptr<Stop> to;
        std::string line_id;
    };

    std::string id;
    std::string name;
    std::vector<Edge> edges;

    // helper
    void add_edge(const std::shared_ptr<Stop>& to, const std::string& line_id);
};
