#ifndef LAS_LOADER_H
#define LAS_LOADER_H

#include <cstring>
#include <string>
#include <vector>

#include "ply_loader.hpp"

template <typename T>
T read_at(const std::vector<char>& buf, size_t offset) {
    T value;
    std::memcpy(&value, buf.data() + offset, sizeof(T));
    return value;
}

std::vector<Point> load_las(const std::string& las_file);
std::vector<Point> load_points(const std::string& path);

#endif
