#include "stop.h"

//A 'to' egy már létező, közös megállóra mutat.
//A shared_ptr biztosítja, hogy az edge valódi, élő objektumra hivatkozzon a hálózaton belül, másolás nélkül
void Stop::add_edge(const std::shared_ptr<Stop>& to, const std::string& line_id) {
    edges.push_back(Edge{to, line_id});
}
