#include "config.h"
#include "pipeline.h"
#include <iostream>

int real_main(int argc, char* argv[]) {

    const auto cfg = parse_args(argc, argv);

    // the canonical place to print the configuration
    std::cout << cfg << '\n';

    return run_pipeline(cfg);
}

int main(int argc, char* argv[]) {
    // nvcc -I./src -I/usr/include/opencv4 \
    // src/main.cpp src/config.cpp src/image.cpp src/pipeline.cpp \
    // -L/usr/lib/x86_64-linux-gnu \
    // -lopencv_core -lopencv_imgcodecs -lopencv_imgproc

    try {
        // single step here, real_main() orchestrates the flow.
        // catch the outermost error
        return real_main(argc, argv);
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';

        // return 1; unwinds the stack and runs destructors
        // exit(1); skips all destructors
        return 1;
    }
}
