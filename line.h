#pragma once

#include <string>
#include <vector>
#include <memory>

struct Stop; // forward declaration

struct Line {
    std::string id;
    std::vector<std::shared_ptr<Stop>> stops_in_order;

    void add_stop(const std::shared_ptr<Stop>& stop);
};
