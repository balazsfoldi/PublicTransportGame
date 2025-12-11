#include <iostream>
#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <random>
#include <algorithm>
#include <sstream>

#include "Graph.h"
#include "CsvLoader.h"
#include "bfs.h"
#include "Stop.h"
#include "Line.h"

int main() {
    Graph graph;
    if (!CsvLoader::load_file("lines.csv", graph)) {
        return 1;
    }

    const auto& stops = graph.stops();
    const auto& lines = graph.lines();

    if (stops.size() < 2) {
        std::cerr << "Tul keves megallo a halozatban.\n";
        return 1;
    }

    //összegyűjtjük a vonal-id-ket, hogy ki tudjuk majd írni
    std::vector<std::string> line_ids;
    line_ids.reserve(lines.size());
    //Key-Value pair
    for (const auto& kv : lines) {
        line_ids.push_back(kv.first);
    }

    //sorbarakjuk őket, lambda
    std::sort(line_ids.begin(), line_ids.end(), [](const std::string& a, const std::string& b) {
        // ha mindkettő teljesen szám numerikusan hasonlítsuk össze
        bool a_num = !a.empty() && std::all_of(a.begin(), a.end(), ::isdigit);
        bool b_num = !b.empty() && std::all_of(b.begin(), b.end(), ::isdigit);

        if (a_num && b_num) {
            return std::stoi(a) < std::stoi(b);
        }

        // különben egyszerű betűszerinti rendezés
        return a < b;
    });

    //kiírás
    std::cout << "Elerheto villamosvonalak:\n";
    for (const auto& lid : line_ids) {
        std::cout << " - " << lid << "\n";
    }

    //vonal böngészés
    //megállók + átszállások
    while (true) {
        std::cout << "\nAdj meg egy vonalazonositot, hogy lathasd a megallok listajat\n"
                     "(0 = tovabblepes a jatekra): ";

        std::string input_line_id;
        if (!(std::cin >> input_line_id)) {
            std::cerr << "Input hiba.\n";
            return 1;
        }

        if (input_line_id == "0") {
            // kilépünk a böngészésből, indul a játék
            break;
        }

        auto it = lines.find(input_line_id);
        if (it == lines.end()) {
            std::cout << "Nincs ilyen vonal: " << input_line_id << "\n";
            continue;
        }

        const Line& line = it->second;

        if (line.stops_in_order.empty()) {
            std::cout << "Ennek a vonalnak nincs megallolistaja.\n";
            continue;
        }

        std::cout << "\nVonal: " << input_line_id << " - megallok es atszallasi lehetosegek:\n";

        //végigmegyünk a vonal megállóin, és kiírjuk, hogy hol mire lehet átszállni
        for (size_t idx = 0; idx < line.stops_in_order.size(); ++idx) {
            auto stop_ptr = line.stops_in_order[idx];
            if (!stop_ptr) continue;

            //vonallista az adott megállóban
            std::unordered_set<std::string> lines_here;
            for (const auto& edge : stop_ptr->edges) {
                if (!edge.line_id.empty()) {
                    lines_here.insert(edge.line_id);
                }
            }

            //átszállási lehetőségek
            //minden vonal, ami nem az aktuális
            std::vector<std::string> transfer_lines;
            for (const auto& lid : lines_here) {
                if (lid != input_line_id) {
                    transfer_lines.push_back(lid);
                }
            }

            std::cout << " " << (idx + 1) << ". " << stop_ptr->name;

            if (!transfer_lines.empty()) {
                std::cout << "  (atszallas: ";
                for (size_t j = 0; j < transfer_lines.size(); ++j) {
                    if (j > 0) std::cout << ", ";
                    std::cout << transfer_lines[j];
                }
                std::cout << ")";
            }

            std::cout << "\n";
        }
    }

    //Innen indul a játék rész – random start/cél, user választ vonalakat, ellenőrzés + legjobb út
    std::vector<std::shared_ptr<Stop>> stop_list;
    stop_list.reserve(stops.size());
    for (const auto& kv : stops) {
        stop_list.push_back(kv.second);
    }

    std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<size_t> dist(0, stop_list.size() - 1);

    RouteFinder finder(graph);

    std::cout << "\n=== JATEK KEZDETE ===\n";
    std::cout << "(0 beirasa a vonalak helyett: kilepes a jatekbol)\n";

    while (true) {
        auto start = stop_list[dist(rng)];
        auto goal  = stop_list[dist(rng)];

        //ne legyen ugyanaz a start és goal
        while (goal == start && stop_list.size() > 1) {
            goal = stop_list[dist(rng)];
        }

        std::cout << "\nUj feladat:\n";
        std::cout << "Kezdo megallo: " << start->name << "\n";
        std::cout << "Cel megallo:   " << goal->name << "\n\n";

        std::cout << "Add meg a hasznalni kivant villamosvonalakat egy sorban\n"
                     "(pl.: 4 2 49) vagy 0 a kilepeshez:\n";

        std::string line_input;
        //beolvassuk az egész sort
        std::getline(std::cin >> std::ws, line_input); //whitespace skipper megeszi az ott maradt üres helyeket és entereket

        if (line_input == "0") {
            std::cout << "Kilepes a jatekbol.\n";
            break;
        }

        std::unordered_set<std::string> allowed_lines;
        {
            std::istringstream iss(line_input);
            std::string line_id;
            while (iss >> line_id) { //stream-ből mindig a következő szóközig olvas
                allowed_lines.insert(line_id);
            }
        }

        if (allowed_lines.empty()) {
            std::cout << "Nem adtal meg egyetlen vonalat sem, probald ujra egy kovetkezo feladatnal.\n";
        } else {
            bool reachable = finder.is_reachable_with_lines(start, goal, allowed_lines);
            std::cout << "\nAz altalad valasztott vonalakkal "
                      << (reachable ? "ELERHETO" : "NEM Elerheto")
                      << " a cel.\n";
        }

        auto best_route = finder.find_min_transfer_route(start, goal);

        if (best_route.empty()) {
            std::cout << "Nincs elerheto utvonal a teljes halozaton sem.\n";
        } else {
            //átszállások számának kiszámítása
            int transfers = 0;
            std::string current_line;

            for (size_t i = 0; i < best_route.size(); ++i) {
                const auto& step = best_route[i];
                //Indulás - Ez nem számít átszállásnak, ez a felszállás.
                if (i == 0) {
                    current_line = step.line_id;
                //Útközben
                } else {
                    //Ha van vonalinfó és az nem egyezik meg azzal, amin eddig ültünk akkor átszállás történt
                    if (!step.line_id.empty() && step.line_id != current_line) {
                        ++transfers;
                        current_line = step.line_id; //Innentől az új járaton ülünk
                    }
                }
            }

            std::cout << "\nLegjobb (min. atszaallasos) utvonal:\n";
            std::cout << "Atszaallasok szama: " << transfers << "\n\n";

            current_line.clear();

            //Ez a rész felele a... 
            //..."- Kőbánya-Kispest  [jelenlegi vonal: M3]  (atszallas: 200E, 98)"...
            //...formátumért
            for (size_t i = 0; i < best_route.size(); ++i) {
                const auto& step = best_route[i];

                //frissítjük a jelenlegi vonal infot
                if (i == 0) {
                    current_line = step.line_id; // Induláskor felvesszük az első járatot
                } else if (!step.line_id.empty()) {
                    current_line = step.line_id; // Ha váltás történt, frissítjük
                }

                //vonalak az adott megállóban
                std::unordered_set<std::string> lines_here;
                for (const auto& edge : step.stop->edges) {
                    if (!edge.line_id.empty()) {
                        lines_here.insert(edge.line_id);
                    }
                }

                std::vector<std::string> transfer_lines;
                // Csak azt írjuk ki átszállásnak, ami NEM a jelenlegi járatunk
                for (const auto& lid : lines_here) {
                    if (current_line.empty() || lid != current_line) {
                        transfer_lines.push_back(lid);
                    }
                }

                std::cout << " - " << step.stop->name;

                if (!current_line.empty()) {
                    std::cout << "  [jelenlegi vonal: " << current_line << "]";
                }

                if (!transfer_lines.empty()) {
                    std::cout << "  (atszallas: ";
                    for (size_t j = 0; j < transfer_lines.size(); ++j) {
                        if (j > 0) std::cout << ", ";
                        std::cout << transfer_lines[j];
                    }
                    std::cout << ")";
                }

                std::cout << "\n";
            }
        }

        //itt a while(true) folytatódik, új random feladattal
    }

    return 0;
}
