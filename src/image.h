#pragma once
#include <string>
#include <vector>


// This is a host‑side struct containing device pointers.
struct ImageRGB {
    int rows = 0;
    int cols = 0;

    std::vector<float> r;
    std::vector<float> g;
    std::vector<float> b;
};

ImageRGB read_image(const std::string& path);
