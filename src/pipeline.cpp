#include "pipeline.h"
#include "cuda_utils.h"
#include "image.h"
#include "kernels.h"
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits> // std::numeric_limits
#include <opencv2/opencv.hpp>
#include <sstream>
#include <stdexcept>
#include <utility> // std::swap

void normalize_minmax(std::vector<float>& v) {
    float v_max = std::numeric_limits<float>::lowest();
    float v_min = std::numeric_limits<float>::max();
    for (const float x : v) {
        v_max = v_max > x ? v_max : x;
        v_min = v_min < x ? v_min : x;
    }
    if (v_max != v_min) {
        float scale = v_max - v_min;
        for (float& x : v) {
            x = (x - v_min) / scale;
        }
    } else {
        std::fill(v.begin(), v.end(), 0.f);
    }
}

int num_digits(int n) {
    int d = 1;
    while (n >= 10) {
        n /= 10;
        d++;
    }
    return d;
}

float run_pipeline(const Config& cfg) {
    // Fail fast if the input data is missing.
    if (!std::filesystem::exists(cfg.input)) {
        throw std::runtime_error("Input file does not exist: " + cfg.input);
    }

    std::filesystem::remove_all(cfg.tmp);
    std::filesystem::create_directories(cfg.tmp);

    // ----------

    // Read an input image into a structure of arrays (SoA).
    // The r, g, b values are normalized to be in [0, 1].
    ImageRGB img = read_image(cfg.input);
    {
        int n = img.rows * img.cols;
        n = 10 < n ? 10 : n;
        std::cout << "red: ";
        for (int i = 0; i < n; ++i) {
            std::cout << img.r[i] << ',';
        }
        std::cout << "...\n";
        std::cout << "green: ";
        for (int i = 0; i < n; ++i) {
            std::cout << img.g[i] << ',';
        }
        std::cout << "...\n";
        std::cout << "blue: ";
        for (int i = 0; i < n; ++i) {
            std::cout << img.b[i] << ',';
        }
        std::cout << "...\n";
    }

    std::size_t N = img.r.size(); // number of pixels
    DeviceImage bufA, bufB;

    CUDA_CHECK(cudaMalloc(&bufA.r, N * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&bufA.g, N * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&bufA.b, N * sizeof(float)));

    CUDA_CHECK(cudaMalloc(&bufB.r, N * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&bufB.g, N * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&bufB.b, N * sizeof(float)));

    // Copy from the underlying memory buffer.
    CUDA_CHECK(cudaMemcpy(bufA.r, img.r.data(), N * sizeof(float), cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(bufA.g, img.g.data(), N * sizeof(float), cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(bufA.b, img.b.data(), N * sizeof(float), cudaMemcpyHostToDevice));

    // The other buffer remains uninitialized.
    // One writes into it in the first transformation.

    // Use the pointers so that it is straighforward to swap the roles of the buffers.
    DeviceImage* in = &bufA;
    DeviceImage* out = &bufB;

    std::vector<float> h_r(N), h_g(N), h_b(N);
    cv::Mat frame_u8(img.rows, img.cols, CV_8UC3); // 8-bit depth

    // All data members are plain old data: safe to pass by value to a CUDA kernel.
    const KernelParams p{
        .time_scale = cfg.time_scale,                     // epsilon
        .inhibitor_speed = cfg.inhibitor_speed,           // delta
        .excitation_threshold = cfg.excitation_threshold, // q
        .stoichiometry = cfg.stoichiometry,               // f
        .diff_activator = cfg.diff_activator,             // D_1
        .diff_inhibitor = cfg.diff_inhibitor,             // D_2
        .diff_catalyst = cfg.diff_catalyst,               // D_3
        .time_step = cfg.time_step                        // dt
    };

    // Do not fail early if a directory does not exist.
    std::filesystem::path outdir{cfg.output};
    std::filesystem::path tmpdir{cfg.tmp};

    float total_gpu_ms{0.f};

    // CUDA events are reusable.
    cudaEvent_t start, stop;
    cudaEventCreate(&start);
    cudaEventCreate(&stop);

    for (int frame_idx = 0; frame_idx < cfg.num_frames; ++frame_idx) {

        cudaEventRecord(start);

        for (int iter = 0; iter < cfg.iters_per_frame; ++iter) {
            // KernelParams contains only algorithmic parameters.
            // The numbers of rows and columns are structural parameters.
            // The block dimensions are launch parameters.
            transform_image(*in, *out, img.rows, img.cols, cfg.block_x, cfg.block_y,
                            cfg.num_channels, p);
            std::swap(in, out);
        }

        cudaEventRecord(stop);
        cudaEventSynchronize(stop);

        float gpu_ms{0.f};
        cudaEventElapsedTime(&gpu_ms, start, stop);

        total_gpu_ms += gpu_ms;

        std::cout << "frame: " << frame_idx << " out of [0.." << cfg.num_frames
                  << ") | Elapsed GPU time: " << gpu_ms << "ms\n";

        CUDA_CHECK(cudaMemcpy(h_r.data(), out->r, N * sizeof(float), cudaMemcpyDeviceToHost));
        CUDA_CHECK(cudaMemcpy(h_g.data(), out->g, N * sizeof(float), cudaMemcpyDeviceToHost));
        CUDA_CHECK(cudaMemcpy(h_b.data(), out->b, N * sizeof(float), cudaMemcpyDeviceToHost));

        // The values are not necessary in [0, 1] after the transformations.
        // Less physical but the visual effects are better if a batch of iterations is normalized.
        normalize_minmax(h_r);
        normalize_minmax(h_g);
        normalize_minmax(h_b);

        // Clamp the values to stay within [0, 1].
        // If the values are normalized, this becomes a defensive guard.
        for (int i = 0; i < img.rows; ++i) {
            for (int j = 0; j < img.cols; ++j) {
                int idx = i * img.cols + j;

                unsigned char R =
                    static_cast<unsigned char>(std::clamp(h_r[idx], 0.0f, 1.0f) * 255.0f);
                unsigned char G =
                    static_cast<unsigned char>(std::clamp(h_g[idx], 0.0f, 1.0f) * 255.0f);
                unsigned char B =
                    static_cast<unsigned char>(std::clamp(h_b[idx], 0.0f, 1.0f) * 255.0f);

                frame_u8.at<cv::Vec3b>(i, j) = cv::Vec3b(B, G, R);
            }
        }

        {
            // Avoid bugs like "./outputframe_0001.png" or "./output//frame_0001.png".
            // Handle separators "/" and "\\" correctly if required.
            std::ostringstream oss;
            int n = num_digits(cfg.num_frames);
            oss << "frame_" << std::setw(n) << std::setfill('0') << frame_idx << ".png";
            std::filesystem::path filename = oss.str();

            std::cout << "Writing to: " << tmpdir / filename << '\n';
            cv::imwrite((tmpdir / filename), frame_u8);
        }
    }

    float mean_gpu_ms_per_frame{total_gpu_ms / cfg.num_frames};

    CUDA_CHECK(cudaFree(bufA.r));
    CUDA_CHECK(cudaFree(bufA.g));
    CUDA_CHECK(cudaFree(bufA.b));

    CUDA_CHECK(cudaFree(bufB.r));
    CUDA_CHECK(cudaFree(bufB.g));
    CUDA_CHECK(cudaFree(bufB.b));

    // Call after freeing all CUDA memory to remove the entire CUDA context.
    CUDA_CHECK(cudaDeviceReset());

    // ----------

    std::filesystem::remove_all(cfg.output);
    std::filesystem::rename(cfg.tmp, cfg.output);

    return mean_gpu_ms_per_frame;
}
