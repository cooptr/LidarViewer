#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <sstream>
#include <glm/glm.hpp>
#include <algorithm>

#include "ply_loader.hpp"

PlyHeader read_header(const std::string& ply_file) {
    PlyHeader h;
    std::ifstream file(ply_file);
    if (!file) return h;                      

    std::string line;
    bool inVertex = false;

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line == "end_header") break;

        std::istringstream iss(line);
        std::string keyword;
        iss >> keyword;                      

        if (keyword == "format") {
            iss >> h.format;
        }
        else if (keyword == "element") {
            std::string name;
            size_t count = 0;
            iss >> name >> count;
            inVertex = (name == "vertex");
            if (inVertex) h.vertexCount = count;
        }
        else if (keyword == "property" && inVertex) {
            std::string type, prop;
            iss >> type >> prop;
            h.props.push_back(prop);
        }
    }
    file.close();
    //for (const auto& p : h.props) std::cout << p << '\n';
    return h;
}

int find_col(const PlyHeader& h, const std::string& name){
    for (size_t i = 0; i < h.props.size(); ++i){
        if (h.props[i] == name) return static_cast<size_t>(i);
    }
    return -1;
}

void normalize(std::vector<Point>& pts) {
    if (pts.empty()) return;

    glm::vec3 mn(pts[0].x, pts[0].y, pts[0].z);
    glm::vec3 mx = mn;
    for (const auto& p : pts) {
        mn = glm::min(mn, glm::vec3(p.x, p.y, p.z));
        mx = glm::max(mx, glm::vec3(p.x, p.y, p.z));
    }

    glm::vec3 center = (mn + mx) * 0.5f;
    glm::vec3 size   = mx - mn;
    float maxExtent  = std::max({size.x, size.y, size.z});
    if (maxExtent <= 0.0f) maxExtent = 1.0f;   

    float scale = 2.0f / maxExtent;              

    for (auto& p : pts) {
        p.x = (p.x - center.x) * scale;
        p.y = (p.y - center.y) * scale;
        p.z = (p.z - center.z) * scale;
    }
}

std::vector<Point> get_points(const std::string& ply_file){
    if (!std::ifstream(ply_file)) {
        std::cout << "PLY: couldn't open " << ply_file << '\n';
        return {};
    }
    PlyHeader h = read_header(ply_file);
    if (h.format != "ascii") {
        std::cout << "PLY: only ASCII PLY is supported (file is '"
                  << (h.format.empty() ? "not a PLY file" : h.format) << "'): " << ply_file << '\n';
        return {};
    }

    const int ix = find_col(h, "x");
    const int iy = find_col(h, "y");
    const int iz = find_col(h, "z");
    if (ix < 0 || iy < 0 || iz < 0) {
        std::cout << "PLY: vertex has no x/y/z properties: " << ply_file << '\n';
        return {};
    }
    const int ii = find_col(h, "intensity");
    const int ic = find_col(h, "confidence");
    const int ir = find_col(h, "red");
    const int ig = find_col(h, "green");
    const int ib = find_col(h, "blue");
    const bool hasRgb = ir >= 0 && ig >= 0 && ib >= 0;

    std::ifstream file(ply_file);
    std::string line;
    while (std::getline(file, line)) {            // skip the header
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line == "end_header") break;
    }

    // Each ASCII vertex row takes at least 2 bytes per property, so a header
    // claiming more vertices than the file can hold is corrupt.
    const std::streampos bodyStart = file.tellg();
    file.seekg(0, std::ios::end);
    const std::streamoff bodyBytes = bodyStart >= 0 ? file.tellg() - bodyStart : 0;
    file.seekg(bodyStart);
    const size_t maxVertices = static_cast<size_t>(bodyBytes) / (2 * std::max<size_t>(h.props.size(), 1)) + 1;
    if (h.vertexCount > maxVertices) {
        std::cout << "PLY: header claims " << h.vertexCount << " vertices but the file is too small: " << ply_file << '\n';
        return {};
    }

    std::vector<Point> result;
    result.reserve(h.vertexCount);
    std::vector<float> row(h.props.size());
    size_t skipped = 0;

    for (size_t i = 0; i < h.vertexCount && std::getline(file, line); ++i) {
        std::istringstream iss(line);
        bool ok = true;
        for (float& v : row) {
            if (!(iss >> v)) { ok = false; break; }   // short row or not a number
        }
        if (!ok) { ++skipped; continue; }

        Point p;
        p.x = row[ix];
        p.y = row[iy];
        p.z = row[iz];
        if (ii >= 0) p.intensity = row[ii];
        if (ic >= 0) p.confidence = row[ic];
        if (hasRgb) p.rgb = glm::clamp(glm::vec3(row[ir], row[ig], row[ib]) / 255.0f, 0.0f, 1.0f);
        result.push_back(p);
    }
    if (skipped) std::cout << "PLY: skipped " << skipped << " malformed vertex rows\n";
    if (result.size() < h.vertexCount)
        std::cout << "PLY: expected " << h.vertexCount << " vertices, read " << result.size() << '\n';

    normalize(result);
    return result;
}
