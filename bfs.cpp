#include "bfs.h"
#include "stop.h"
#include "graph.h"

#include <queue>
#include <deque>
#include <unordered_set>
#include <unordered_map>
#include <algorithm>

RouteFinder::RouteFinder(const Graph& graph)
    : graph_(graph)
{
}

bool RouteFinder::is_reachable_with_lines(
    const std::shared_ptr<Stop>& start,
    const std::shared_ptr<Stop>& goal,
    const std::unordered_set<std::string>& allowed_lines //A felhasználó által megadott vonalak
) const
{
    if (!start || !goal) {
        return false;
    }
    if (start == goal) {
        return true;
    }
    if (allowed_lines.empty()) {
        //ha egy vonalat sem engedélyezett, akkor csak akkor érhető el ha a start == goal
        return false;
    }

    std::queue<std::shared_ptr<Stop>> q; //Ebbe tesszük a megállókat, amiket meg kell vizsgálni
    std::unordered_set<std::string> visited_ids; //Hogy ne kerüljünk végtelen ciklusba, nyilvántartjuk, hol jártunk már

    q.push(start);
    visited_ids.insert(start->id);

    while (!q.empty()) {
        auto current = q.front();
        q.pop();

        if (current == goal) {
            return true;
        }

        for (const auto& edge : current->edges) {
            //csak az allowed_lines-ben lévő vonalakkal lehet menni
            if (allowed_lines.find(edge.line_id) == allowed_lines.end()) {
                continue;
            }
            auto next = edge.to;
            if (!next) continue;

            if (visited_ids.insert(next->id).second) { //első alkalom
                q.push(next);
            }
        }
    }

    return false;
}


//segédfüggvény a kulcsgeneráláshoz (stop_id + '|' + line_id)
static std::string make_key(const std::string& stop_id, const std::string& line_id)
{
    return stop_id + "|" + line_id;
}

//minimális átszállás-számú út keresése
std::vector<RouteStep> RouteFinder::find_min_transfer_route(
    const std::shared_ptr<Stop>& start,
    const std::shared_ptr<Stop>& goal
) const
{
    std::vector<RouteStep> result; //Végeredmény lista

    if (!start || !goal) {
        return result;
    }

    if (start == goal) {
        //már a célmegállóban vagyunk
        RouteStep step;
        step.stop = start;
        step.line_id = "";
        result.push_back(step);
        return result;
    }

    std::unordered_map<std::string, int> dist; //az adott állapotba (megálló + vonal) mennyi a minimális átszállás a starttól
    std::unordered_map<std::string, std::string> prev;      // key -> előző állapot kulcsa
    std::unordered_map<std::string, std::string> key_line;  // key -> current_line
    std::unordered_map<std::string, std::shared_ptr<Stop>> key_stop; // key -> stop pointer

    std::deque<std::string> dq;

    const std::string start_line = ""; //induláskor még nem ülünk semmilyen vonalon
    const std::string start_key = make_key(start->id, start_line);

    dist[start_key] = 0;
    key_line[start_key] = start_line;
    key_stop[start_key] = start;
    dq.push_front(start_key);

    bool found = false;
    std::string best_goal_key;

    while (!dq.empty()) {
        std::string current_key = dq.front();
        dq.pop_front();

        auto current_stop_it = key_stop.find(current_key);
        if (current_stop_it == key_stop.end()) {
            continue;
        }

        std::shared_ptr<Stop> current_stop = current_stop_it->second;
        const std::string& current_line = key_line[current_key];
        int current_dist = dist[current_key];

        //ha elértük a célmegállót akkor a 0–1 BFS tulajdonsága miatt ez a minimális átszállás-számú út
        if (current_stop->id == goal->id) {
            found = true;
            best_goal_key = current_key;
            break;
        }

        for (const auto& edge : current_stop->edges) {
            if (!edge.to) continue;

            const std::string& next_line = edge.line_id;
            const std::string& next_stop_id = edge.to->id;

            //ha ugyanazon a vonalon maradunk 0 ha váltunk 1 a költség
            int cost = 0;
            if (!current_line.empty() && current_line != next_line) {
                cost = 1;
            }
            //ha még nincs vonalunk induláskor, akkor az első felszállás nem számít átszállásnak

            int new_dist = current_dist + cost;
            std::string next_key = make_key(next_stop_id, next_line);

            auto it = dist.find(next_key);
            if (it == dist.end() || new_dist < it->second) {
                dist[next_key] = new_dist;
                key_line[next_key] = next_line;
                key_stop[next_key] = edge.to;
                prev[next_key] = current_key;

                if (cost == 0) {
                    dq.push_front(next_key); //nincs költség, előre soroljuk
                } else {
                    dq.push_back(next_key); //van költség (átszállás), a végére áll
                }
            }
        }
    }

    if (!found) {
        //nincs kapcsolat a start és a goal között
        return result;
    }

    //útvonal visszafejtése a best_goal_key-ből
    std::vector<RouteStep> reversed;
    std::string current_key = best_goal_key;

    while (true) {
        auto stop_it = key_stop.find(current_key);
        auto line_it = key_line.find(current_key);
        if (stop_it == key_stop.end() || line_it == key_line.end()) {
            break;
        }

        RouteStep step;
        step.stop = stop_it->second;
        step.line_id = line_it->second;

        reversed.push_back(step);

        auto prev_it = prev.find(current_key);
        if (prev_it == prev.end()) {
            //elértük a kiinduló állapotot
            break;
        }
        current_key = prev_it->second;
    }

    //fordítva kell
    std::reverse(reversed.begin(), reversed.end());

    //Start megállónak a line_id-ja üres string (még nem ültünk semmin). 
    //A kiíratásnál szép, ha már az első megállónál is kiírjuk, melyik járattal indulunk el,
    //ezért átmásoljuk a következő lépés vonalát
    if (reversed.size() >= 2 && reversed.front().line_id.empty()) {
        reversed.front().line_id = reversed[1].line_id;
    }

    return reversed;
}
