#pragma once

#include <string>

class Graph;

class CsvLoader {
public:
    static bool load_file(const std::string& filename, Graph& graph);
};
