#include "graph.h"

std::shared_ptr<Stop> Graph::get_or_create_stop(const std::string& id, const std::string& name) {
    //Megnézzük, létezik-e már a megálló a map-ben
    auto it = stops_by_id_.find(id);

    //Ha megtaláltuk, visszaadjuk a meglévőt.
    if (it != stops_by_id_.end()) {
        return it->second;
    }

    //Ha nincs ilyen, akkor létrehozunk egy újat (make_shared).
    auto stop = std::make_shared<Stop>();
    stop->id = id;
    stop->name = name;

    //Eltároljuk a map-ben és visszaadjuk.
    stops_by_id_[id] = stop;
    return stop;
}

Line& Graph::get_or_create_line(const std::string& line_id) {
    return lines_by_id_[line_id]; // default-constructed Line, utólag állítjuk be az id-t
}

const std::unordered_map<std::string, std::shared_ptr<Stop>>& Graph::stops() const {
    return stops_by_id_;
}

const std::unordered_map<std::string, Line>& Graph::lines() const {
    return lines_by_id_;
}

void Graph::build_edges_from_lines() {
    for (auto& kv : lines_by_id_) {
        Line& line = kv.second;
        line.id = kv.first;
        auto& stops = line.stops_in_order;
        for (size_t i = 1; i < stops.size(); ++i) {
            auto& a = stops[i - 1]; // Előző megálló (A)
            auto& b = stops[i];     // Jelenlegi megálló (B)

            // Összeköti őket oda-vissza:
            a->add_edge(b, line.id); // A -> B
            b->add_edge(a, line.id); // B -> A
        }
    }
}
