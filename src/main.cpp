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
    
    try {
        // catch the outermost error
        return real_main(argc, argv);
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return 1;
    }
}
