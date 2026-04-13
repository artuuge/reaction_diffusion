#include "config.h"
#include <iostream>
#include <string>
#include <string_view>

std::ostream& operator<<(std::ostream& out, const Config& cfg) {
    out << "Config(";
    out << "input=" << cfg.input << ", ";
    out << "output=" << cfg.output << ", ";
    out << "tmp=" << cfg.tmp << ", ";
    out << "block_x=" << cfg.block_x << ", ";
    out << "block_y=" << cfg.block_y << ", ";
    out << "num_channels=" << cfg.num_channels << ", ";
    out << "time_scale=" << cfg.time_scale << ", ";
    out << "inhibitor_speed=" << cfg.inhibitor_speed << ", ";
    out << "excitation_threshold=" << cfg.excitation_threshold << ", ";
    out << "stoichiometry=" << cfg.stoichiometry << ", ";
    out << "diff_activator=" << cfg.diff_activator << ", ";
    out << "diff_inhibitor=" << cfg.diff_inhibitor << ", ";
    out << "diff_catalyst=" << cfg.diff_catalyst << ", ";
    out << "time_step=" << cfg.time_step << ", ";
    out << "num_frames=" << cfg.num_frames << ", ";
    out << "iters_per_frame=" << cfg.iters_per_frame;
    out << ")";
    return out;
}

Config parse_args(int argc, char* argv[]) {
    Config cfg{};
    int i = 1;
    while (i < argc) {
        std::string_view key = argv[i++];
        if (key == "--input") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --input");
            }

            cfg.input = std::string(argv[i++]);
            continue;
        }
        if (key == "--output") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --output");
            }

            cfg.output = std::string(argv[i++]);
            continue;
        }
        if (key == "--tmp") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --tmp");
            }

            cfg.tmp = std::string(argv[i++]);
            continue;
        }

        if (key == "--block_x") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --block_x");
            }

            int v = std::stoi(argv[i++]);
            if (v <= 0) {
                throw std::runtime_error("--block_x must be a positive integer");
            }

            cfg.block_x = v;
            continue;
        }
        if (key == "--block_y") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --block_y");
            }

            int v = std::stoi(argv[i++]);
            if (v <= 0) {
                throw std::runtime_error("--block_y must be a positive integer");
            }

            cfg.block_y = v;
            continue;
        }
        if (key == "--num_channels") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --num_channels");
            }

            int v = std::stoi(argv[i++]);
            if (v <= 0) {
                throw std::runtime_error("--num_channels must be a positive integer");
            }

            cfg.num_channels = v;
            continue;
        }
        if (key == "--num_frames") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --num_frames");
            }

            int v = std::stoi(argv[i++]);
            if (v <= 0) {
                throw std::runtime_error("--num_frames must be a positive integer");
            }

            cfg.num_frames = v;
            continue;
        }

        if (key == "--time_scale") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --time_scale");
            }

            float v = std::stof(argv[i++]);
            if (v <= 0.f) {
                throw std::runtime_error("--time_scale must be a positive float");
            }

            cfg.time_scale = v;
            continue;
        }

        if (key == "--inhibitor_speed") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --inhibitor_speed");
            }

            float v = std::stof(argv[i++]);
            if (v <= 0.f) {
                throw std::runtime_error("--inhibitor_speed must be a positive float");
            }

            cfg.inhibitor_speed = v;
            continue;
        }

        if (key == "--excitation_threshold") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --excitation_threshold");
            }

            float v = std::stof(argv[i++]);
            if (v <= 0.f) {
                throw std::runtime_error("--excitation_threshold must be a positive float");
            }

            cfg.excitation_threshold = v;
            continue;
        }

        if (key == "--stoichiometry") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --stoichiometry");
            }

            float v = std::stof(argv[i++]);
            if (v <= 0.f) {
                throw std::runtime_error("--stoichiometry must be a positive float");
            }

            cfg.stoichiometry = v;
            continue;
        }

        if (key == "--diff_activator") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --diff_activator");
            }

            float v = std::stof(argv[i++]);
            if (v <= 0.f) {
                throw std::runtime_error("--diff_activator must be a positive float");
            }

            cfg.diff_activator = v;
            continue;
        }
        if (key == "--diff_inhibitor") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --diff_inhibitor");
            }

            float v = std::stof(argv[i++]);
            if (v <= 0.f) {
                throw std::runtime_error("--diff_inhibitor must be a positive float");
            }

            cfg.diff_inhibitor = v;
            continue;
        }
        if (key == "--diff_catalyst") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --diff_catalyst");
            }

            float v = std::stof(argv[i++]);
            if (v <= 0.f) {
                throw std::runtime_error("--diff_catalyst must be a positive float");
            }

            cfg.diff_catalyst = v;
            continue;
        }

        if (key == "--time_step") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --time_step");
            }

            float v = std::stof(argv[i++]);
            if (v <= 0.f) {
                throw std::runtime_error("--time_step must be a positive float");
            }

            cfg.time_step = v;
            continue;
        }
        if (key == "--iters_per_frame") {
            if (i >= argc) {
                throw std::runtime_error("Missing value for --iters_per_frame");
            }

            float v = std::stoi(argv[i++]);
            if (v <= 0) {
                throw std::runtime_error("--iters_per_frame must be a positive integer");
            }

            cfg.iters_per_frame = v;
            continue;
        }
    }
    return cfg;
}
