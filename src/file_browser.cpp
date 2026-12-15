#include "file_browser.hpp"
#include "imgui.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace fs = std::filesystem;

static std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}

void FileBrowser::refresh() {
    entries.clear();
    std::error_code ec;                                      
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        std::string name = e.path().filename().string();
        if (name.empty() || name[0] == '.') continue;        

        bool isDir = e.is_directory(ec);
        if (!isDir) {
            std::string ext = lower(e.path().extension().string());
            if (ext != ".las" && ext != ".ply") continue;    
        }
        entries.push_back({name, isDir});
    }
    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
        if (a.isDir != b.isDir) return a.isDir;              
        return a.name < b.name;
    });
    dirty = false;
}

bool FileBrowser::draw(std::string& chosenPath) {
    if (dirty) refresh();
    bool picked = false;

    ImGui::TextWrapped("%s", dir.string().c_str());
    if (ImGui::Button("Home"))  { if (const char* h = getenv("HOME")) { dir = h; dirty = true; } }
    // WSL: shortcut to the Windows C: drive, only where it exists.
    static const bool hasWindowsDrive = [] { std::error_code ec; return std::filesystem::is_directory("/mnt/c", ec); }();
    if (hasWindowsDrive) {
        ImGui::SameLine();
        if (ImGui::Button("/mnt/c")) { dir = "/mnt/c"; dirty = true; }
    }

    ImGui::BeginChild("files", ImVec2(0, 220), true);
    if (dir != dir.root_path() && ImGui::Selectable("[ .. ]")) {
        dir = dir.parent_path();
        dirty = true;
    } else {
        for (const auto& e : entries) {
            std::string label = e.isDir ? "[" + e.name + "]" : e.name;
            if (ImGui::Selectable(label.c_str())) {
                if (e.isDir) { dir /= e.name; dirty = true; }
                else         { chosenPath = (dir / e.name).string(); picked = true; }
                break;                                       
            }
        }
    }
    ImGui::EndChild();
    return picked;
}