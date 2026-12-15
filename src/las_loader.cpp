#include <iostream>
#include <cstring>
#include <string>
#include <fstream>
#include <cstdint>
#include <vector>
#include <glm/glm.hpp>
#include <filesystem>
#include <cctype>
#include <algorithm>

#include "ply_loader.hpp"
#include "las_loader.hpp"

constexpr int MIN_HEADER_LENGTH = 227;
constexpr int POINT_DATA_RECORD_LENGTH = 105;
constexpr int HEADER_SIZE = 94;
constexpr int OFFSET_TO_POINT_DATA = 96;
constexpr int POINT_DATA_FORMAT = 104;
constexpr int XYZ_SCALE_FACTORS = 131;
constexpr int XYZ_OFFSETS = 155;
constexpr int POINT_COUNT = 247;
constexpr int MAX_START = 179;
constexpr int MIN_START = 187; 
constexpr int LEGACY_COUNT = 107;

enum class ClassificationTag {
    Never_Classified,
    Unassigned,
    Ground,
    Low_Veg,
    Med_Veg,
    High_Veg,
    Building,
    Noise,
    Water = 9,
    Rail,
    Road,
    Wire_Guard = 13,
    Wire_Conductor,
    Transmission_Tower,
    Wire_Structure,
    Bridge_Deck,
    High_Noise
};

glm::vec3 ctag_convert(uint8_t ctag){
    switch (static_cast<ClassificationTag>(ctag)) {
        case (ClassificationTag::Never_Classified):
        return glm::vec3{0.50f, 0.50f, 0.50f};
        break;
        case (ClassificationTag::Unassigned):
        return glm::vec3{0.70f, 0.70f, 0.70f};
        break;
        case (ClassificationTag::Ground):
        return glm::vec3{0.60f, 0.40f, 0.20f};
        break;
        case (ClassificationTag::Low_Veg):
        return glm::vec3{0.60f, 0.90f, 0.40f};
        break;
        case (ClassificationTag::Med_Veg):
        return glm::vec3{0.20f, 0.70f, 0.20f};
        break;
        case (ClassificationTag::High_Veg):
        return glm::vec3{0.00f, 0.40f, 0.10f};
        break;
        case (ClassificationTag::Building):
        return glm::vec3{0.90f, 0.30f, 0.30f};
        break;
        case (ClassificationTag::Noise):
        return glm::vec3{1.00f, 0.00f, 1.00f};
        break;
        case (ClassificationTag::Water):
        return glm::vec3{0.20f, 0.40f, 1.00f};
        break;
        case (ClassificationTag::Rail):
        return glm::vec3{0.40f, 0.30f, 0.30f};
        break;
        case (ClassificationTag::Road):
        return glm::vec3{0.30f, 0.30f, 0.35f};
        break;
        case (ClassificationTag::Wire_Guard):
        return glm::vec3{1.00f, 1.00f, 0.50f};
        break;
        case (ClassificationTag::Wire_Conductor):
        return glm::vec3{1.00f, 0.90f, 0.00f};
        break;
        case (ClassificationTag::Transmission_Tower):
        return glm::vec3{1.00f, 0.60f, 0.00f};
        break;
        case (ClassificationTag::Wire_Structure):
        return glm::vec3{0.90f, 0.70f, 0.40f};
        break;
        case (ClassificationTag::Bridge_Deck):
        return glm::vec3{0.50f, 0.50f, 0.70f};
        break;
        case (ClassificationTag::High_Noise):
        return glm::vec3{1.00f, 0.00f, 0.60f};
        break;
        default:
        return glm::vec3{0.50f, 0.50f, 0.50f};
    }
}

int rgb_offset(uint8_t format) {
    switch (format) {
        case 2:             return 20;
        case 3: case 5:     return 28;
        case 7: case 8: case 10: return 30;
        default:            return -1;
    }
}

std::vector<Point> load_las(const std::string& las_file){
    std::vector<Point> pts;
    std::ifstream file(las_file, std::ios::binary);
    if (!file){
        std::cout << "couldn't open " << las_file << '\n';
        return pts;
    }
    std::vector<char> las_data(MIN_HEADER_LENGTH);
    file.read(las_data.data(), las_data.size());
    if (file.gcount() != MIN_HEADER_LENGTH || std::string(las_data.data(), 4) != "LASF") {
        std::cout << "too short" << '\n';
        return pts;
    }

    uint8_t format = read_at<uint8_t>(las_data, POINT_DATA_FORMAT);
    uint16_t recordLength = read_at<uint16_t>(las_data, POINT_DATA_RECORD_LENGTH);
    uint16_t headerLength = read_at<uint16_t>(las_data, HEADER_SIZE);

    // LAZ (LASzip) marks compressed point data by setting bit 7 (and 6) of the format byte.
    if (format & 0xC0) {
        std::cout << "LAS: compressed (LAZ) point data is not supported: " << las_file << '\n';
        return {};
    }
    if (format > 10) {
        std::cout << "LAS: unknown point data format " << int(format) << ": " << las_file << '\n';
        return {};
    }
    // Smallest legal record for each point format (LAS 1.4 spec, table of record lengths).
    static constexpr uint16_t MIN_RECORD[11] = {20, 28, 26, 34, 57, 63, 30, 36, 38, 59, 67};
    if (headerLength < MIN_HEADER_LENGTH || recordLength < MIN_RECORD[format]) {
        std::cout << "LAS: header or record length is invalid: " << las_file << '\n';
        return {};
    }

    if (headerLength > MIN_HEADER_LENGTH){
        las_data.resize(headerLength);
        file.read(las_data.data() + MIN_HEADER_LENGTH, headerLength - MIN_HEADER_LENGTH);
        if (file.gcount() != headerLength - MIN_HEADER_LENGTH) return {};    
    }
    uint32_t dataOffset = read_at<uint32_t>(las_data, OFFSET_TO_POINT_DATA);
    uint64_t pointCount = read_at<uint32_t>(las_data, LEGACY_COUNT);
    if (headerLength >= 375) pointCount = read_at<uint64_t>(las_data, POINT_COUNT);

    double xyz_scale[3], xyz_offsets[3], center[3];
    for (int i = 0; i < 3; i++){
        xyz_offsets[i] = read_at<double>(las_data, XYZ_OFFSETS + (i * sizeof(double)));
        xyz_scale[i] = read_at<double>(las_data, XYZ_SCALE_FACTORS + (i * sizeof(double)));
    }
    constexpr size_t BOUNDS_STRIDE = 2 * sizeof(double);
    for (int i = 0; i < 3; i++){
        double mx = read_at<double>(las_data, MAX_START + (i * BOUNDS_STRIDE));
        double mn = read_at<double>(las_data, MIN_START + (i * BOUNDS_STRIDE));
        center[i] = (mx + mn)/2;
    }

    if (dataOffset < headerLength) {
        std::cout << "LAS: point data offset is inside the header: " << las_file << '\n';
        return {};
    }
    // Check the points fit in the file before allocating, so a corrupt count
    // can't overflow or ask for terabytes.
    file.seekg(0, std::ios::end);
    const uint64_t fileSize = static_cast<uint64_t>(file.tellg());
    if (dataOffset > fileSize || pointCount > (fileSize - dataOffset) / recordLength) {
        std::cout << "LAS: file is truncated (header says " << pointCount << " points): " << las_file << '\n';
        return {};
    }
    file.seekg(dataOffset);
    std::vector<char> block(static_cast<size_t>(pointCount) * recordLength);
    file.read(block.data(), block.size());
    if ((size_t)file.gcount() != block.size()) return {};

    pts.reserve(pointCount);
    const int rgbOff = rgb_offset(format);
    const bool extended = format >= 6;   // formats 6-10 moved the flags and classification

    // The spec says RGB is 16-bit, but many writers store 0-255. Scale by what the file uses.
    float rgbScale = 65535.0f;
    if (rgbOff >= 0) {
        uint16_t maxChannel = 0;
        for (size_t i = 0; i < pointCount; i++) {
            const size_t rec = i * recordLength + rgbOff;
            maxChannel = std::max({maxChannel, read_at<uint16_t>(block, rec),
                                   read_at<uint16_t>(block, rec + 2), read_at<uint16_t>(block, rec + 4)});
        }
        if (maxChannel <= 255) rgbScale = 255.0f;
    }
    // Scanners store intensity as 8-, 12- or 16-bit values; stretch to what the file uses.
    uint16_t maxIntensity = 0;
    for (size_t i = 0; i < pointCount; i++)
        maxIntensity = std::max(maxIntensity, read_at<uint16_t>(block, i * recordLength + 12));
    const float intensityScale = maxIntensity > 0 ? static_cast<float>(maxIntensity) : 1.0f;

    for (size_t i = 0; i < pointCount; i++){
        size_t current_record = i * recordLength;

        uint8_t cls;
        if (extended) {
            // byte 15: classification flags (bit 2 = withheld), byte 16: classification
            if (read_at<uint8_t>(block, current_record + 15) & 0x04) continue;
            cls = read_at<uint8_t>(block, current_record + 16);
        } else {
            // byte 15: bits 0-4 classification, bit 7 withheld
            uint8_t flags = read_at<uint8_t>(block, current_record + 15);
            if (flags & 0x80) continue;
            cls = flags & 0x1F;
        }
        if (cls > 18) cls = 0;

        uint16_t r = 0, g = 0, b = 0;
        if (rgbOff >= 0) {
            r = read_at<uint16_t>(block, current_record + rgbOff);
            g = read_at<uint16_t>(block, current_record + rgbOff + 2);
            b = read_at<uint16_t>(block, current_record + rgbOff + 4);
        }
        int32_t rx = read_at<int32_t>(block, current_record + 0);
        int32_t ry = read_at<int32_t>(block, current_record + 4);
        int32_t rz = read_at<int32_t>(block, current_record + 8);

        double x = rx * xyz_scale[0] + xyz_offsets[0] - center[0];
        double y = ry * xyz_scale[1] + xyz_offsets[1] - center[1];
        double z = rz * xyz_scale[2] + xyz_offsets[2] - center[2];

        Point p;
        glm::vec3 rgb(r / rgbScale, g / rgbScale, b / rgbScale);
        p.ctag_rgb  = ctag_convert(cls);
        p.rgb = rgb;
        p.x = static_cast<float>(x);
        p.y = static_cast<float>(z);
        p.z = static_cast<float>(-y);
        p.intensity = read_at<uint16_t>(block, current_record + 12) / intensityScale;
        pts.push_back(p);
    }
    normalize(pts);
    return pts;
}

std::vector<Point> load_points(const std::string& path) {
    std::string path_extension = std::filesystem::path(path).extension().string();
    std::transform(path_extension.begin(), path_extension.end(), path_extension.begin(), [](unsigned char c) { return std::tolower(c); });
    if (path_extension == ".ply"){
        return get_points(path);
    }
    if (path_extension == ".las"){
        return load_las(path);
    }
    if (path_extension == ".laz"){
        std::cout << "LAZ (compressed LAS) is not supported; decompress it to .las first: " << path << '\n';
        return {};
    }
    std::cout << "Unsupported file type: ext='" << path_extension
          << "' path='" << path << "'\n";
    return {};
}