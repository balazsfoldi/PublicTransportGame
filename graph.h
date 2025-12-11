#pragma once

#include <unordered_map>
#include <memory>
#include <string>
#include "stop.h"
#include "line.h"

class Graph {
public:
    std::shared_ptr<Stop> get_or_create_stop(const std::string& id, const std::string& name);
    Line& get_or_create_line(const std::string& line_id);

    const std::unordered_map<std::string, std::shared_ptr<Stop>>& stops() const;
    const std::unordered_map<std::string, Line>& lines() const;

    void build_edges_from_lines(); // a vonalak alapján felépíti az éleket

private:
    //Itt tároljuk a megállókat. A kulcs az azonosító (string), az érték pedig egy shared_ptr, ami a megállóra mutat.
    //A Graph  a fő tulajdonos, de máshol is hivatkozhassunk ugyanerre a megállóra.
    std::unordered_map<std::string, std::shared_ptr<Stop>> stops_by_id_;

    //Itt tároljuk a járatokat.
    std::unordered_map<std::string, Line> lines_by_id_;
};
