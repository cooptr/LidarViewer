#ifndef PLY_LOADER_H
#define PLY_LOADER_H

#include <string>
#include <vector>
#include <glm/glm.hpp>

struct PlyHeader {
    size_t vertexCount = 0;
    std::string format;              // "ascii", "binary_little_endian", ...
    std::vector<std::string> props;
};

struct Point {
    glm::vec3 ctag_rgb{0.5f};
    glm::vec3 rgb{0.0f};
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float intensity = 0.0f, confidence = 0.0f;
};

PlyHeader read_header(const std::string& ply_file);

int find_col(const PlyHeader& h, const std::string& name);

void normalize(std::vector<Point>& pts);

std::vector<Point> get_points(const std::string& ply_file);
#endif