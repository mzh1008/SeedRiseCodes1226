#include "CanvasSaving.h"
#include <fstream>

Canvas::Canvas(std::string path) {
    std::ifstream file(path, std::ios::binary);
    size_t height, width;
    file.read(reinterpret_cast<char*>(&height), sizeof(height));
    file.read(reinterpret_cast<char*>(&width), sizeof(width));
    pixels.resize(height);
    for (auto& row : pixels) {
        row.resize(width);
        file.read(reinterpret_cast<char*>(row.data()), width * sizeof(Pixel));
    }
}
bool Canvas::SaveToFile(std::string path) {
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) return false;
    // 写入尺寸信息
    size_t height = pixels.size();
    size_t width = (height > 0) ? pixels[0].size() : 0;
    file.write(reinterpret_cast<const char*>(&height), sizeof(height));
    file.write(reinterpret_cast<const char*>(&width), sizeof(width));
    // 写入像素数据
    for (const auto& row : pixels) {
        file.write(reinterpret_cast<const char*>(row.data()), row.size() * sizeof(Pixel));
    }
    return file.good();
}
std::vector<std::vector<Pixel>> Canvas::LoadFromFile() {
    return pixels;
}