#include "image.h"
#include <opencv2/opencv.hpp>
#include <stdexcept> // std::runtime_error

// ImageRGB struct corresponds to a ready-to-use image representation for the pipeline.
// Normalize r, g, b values to be in [0, 1], not [0, 255].
ImageRGB read_image(const std::string& path) {
    cv::Mat img = cv::imread(path, cv::IMREAD_COLOR);
    if (img.empty()) {
        throw std::runtime_error("Failed to load image: " + path);
    }

    ImageRGB out;
    out.rows = img.rows;
    out.cols = img.cols;

    const int N = out.rows * out.cols;
    out.r.resize(N);
    out.g.resize(N);
    out.b.resize(N);

    for (int r = 0; r < out.rows; ++r) {
        const cv::Vec3b* row = img.ptr<cv::Vec3b>(r);
        for (int c = 0; c < out.cols; ++c) {
            const int idx = r * out.cols + c;
            // Normalize the values to be in [0, 1].
            out.b[idx] = static_cast<float>(row[c][0]) / 255.f;
            out.g[idx] = static_cast<float>(row[c][1]) / 255.f;
            out.r[idx] = static_cast<float>(row[c][2]) / 255.f;
        }
    }

    return out;
}
