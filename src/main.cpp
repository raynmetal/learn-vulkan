#include <iostream>
#include <cstdlib>

#include "vulkan_demo_app.hpp"

int main() {
    try {
        VulkanDemoApp app;
        app.run();
    } catch(const std::exception& e) {
        std::cerr  << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

