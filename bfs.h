#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_set>

struct Stop;
class Graph;

struct RouteStep {
    std::shared_ptr<Stop> stop;
    std::string line_id; // az a vonal, amivel ide jutottunk 
};

class RouteFinder {
public:
    explicit RouteFinder(const Graph& graph);

    //Egyszerű BFS: elérhető-e a cél a megadott vonalakkal
    bool is_reachable_with_lines(
        const std::shared_ptr<Stop>& start,
        const std::shared_ptr<Stop>& goal,
        const std::unordered_set<std::string>& allowed_lines
    ) const;

    //0–1 BFS: legkevesebb átszállásos út keresése
    //Ha nincs út, üres vektort ad vissza.
    std::vector<RouteStep> find_min_transfer_route(
        const std::shared_ptr<Stop>& start,
        const std::shared_ptr<Stop>& goal
    ) const;

private:
    const Graph& graph_;
};
