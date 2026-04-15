#pragma once

struct DeviceImage {
    // initialize to nullptr to avoid undefined behaviour with accidental cudaFree or cudaMemcpy
    float* r{nullptr};
    float* g{nullptr};
    float* b{nullptr};
};

// Only algorithmic parameters, plain old data.
struct KernelParams {
    float time_scale{};           // epsilon
    float inhibitor_speed{};      // delta
    float excitation_threshold{}; // q
    float stoichiometry{};        // f
    float diff_activator{};       // diffusion rate of Bromous acid (HBrO_2) (activator)
    float diff_inhibitor{};       // diffusion rate of Bromide ions (Br^-) (inhibitor)
    float diff_catalyst{};        // diffusion rate of Metal catalyst (Ce^{4+}) (the recovery)
    float time_step{};            // dt
};

void transform_image(const DeviceImage& in, DeviceImage& out, int rows, int cols, int block_x,
                     int block_y, int num_channels, const KernelParams& p);
