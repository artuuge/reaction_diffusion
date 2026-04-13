#pragma once
#include <ostream>
#include <string>

struct Config {
    // Store the paths as owning std::string, not as std::string_view.
    std::string input{"./data/lena.png"}; // filepath
    std::string tmp{"./tmp"};             // directory
    std::string output{"./output"};       // directory
    int block_x{16};
    int block_y{16};
    int num_channels{3};

    float time_scale{0.05f};            // epsilon: [0.01, 0.1], stiffness.
    float inhibitor_speed{0.005f};      // delta: [0.0001, 0.001], usually << than time scale.
    float excitation_threshold{0.001f}; // q: efficiency factor, [0.0002, 0.002].
    float stoichiometry{1.0f};          // f: [1.0, 1.5], stability of spirals, most sensitive.

    float diff_activator{20.0f};
    float diff_inhibitor{5.0f};
    float diff_catalyst{0.1f};

    float time_step{0.0001f}; // dt
    int iters_per_frame{200};
    int num_frames{1'000};
};

std::ostream& operator<<(std::ostream& out, const Config& cfg);
Config parse_args(int argc, char* argv[]);
