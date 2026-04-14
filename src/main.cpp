#include "config.h"
#include "pipeline.h"
#include <iostream>

int real_main(int argc, char* argv[]) {

    const auto cfg = parse_args(argc, argv);
    
    // Canonical place to print the configuration.
    std::cout << cfg << '\n';

    float mean_gpu_ms_per_frame = run_pipeline(cfg);

    // Canonical place to print the metric produced by running the pipeline.
    std::cout << "Mean GPU time per frame: " << mean_gpu_ms_per_frame << "ms\n";
    
    return 0;
}

int main(int argc, char* argv[]) {
    
    try {
        // catch the outermost error
        return real_main(argc, argv);
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return 1;
    }
}
