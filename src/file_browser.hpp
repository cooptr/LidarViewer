#pragma once
#include <filesystem>
#include <string>
#include <vector>

struct FileBrowser {
    struct Entry { std::string name; bool isDir; };

    std::filesystem::path dir = std::filesystem::current_path();
    std::vector<Entry> entries;
    bool dirty = true;                      

    void refresh();
    bool draw(std::string& chosenPath);
};