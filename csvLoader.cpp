#include "csvLoader.h"
#include "graph.h"

#include <fstream>
#include <sstream>
#include <iostream>

bool CsvLoader::load_file(const std::string& filename, Graph& graph) {
    std::ifstream in(filename);
    if (!in) {
        std::cerr << "Nem sikerült megnyitni a fajlt: " << filename << "\n";
        return false;
    }

    std::string line;
    // átugorhat egy fejlécsort
    while (std::getline(in, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string line_id, stop_order_str, stop_id, stop_name;

        if (!std::getline(ss, line_id, ';')) continue;
        if (!std::getline(ss, stop_order_str, ';')) continue;
        if (!std::getline(ss, stop_id, ';')) continue;
        if (!std::getline(ss, stop_name, ';')) continue;

        //Ha ez az első alkalom, hogy látja az adott megállót, akkor a Gráf létrehozza (make_shared)
        //Ha később jön egy másik sor ua. megállóval, a Gráf a már létező pointert adja vissza. Így lesz a megálló közös pont.
        auto stop_ptr = graph.get_or_create_stop(stop_id, stop_name);

        //Lekérjük a járat referenciáját. Ha új járat, létrejön.
        //A kapott megálló pointert beteszi a járat megállóinak listájába.
        Line& line_ref = graph.get_or_create_line(line_id);
        line_ref.add_stop(stop_ptr);
    }

    //Gráf felépítése
    graph.build_edges_from_lines();
    return true;
}
