#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <iostream>

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return 1;
    }
    
    std::cout << "GLFW initialized successfully" << std::endl;
    std::cout << "GLFW version: " << glfwGetVersionString() << std::endl;
    
    if (glfwVulkanSupported()) {
        std::cout << "GLFW has Vulkan support" << std::endl;
        
        uint32_t extensionCount = 0;
        const char** extensions = glfwGetRequiredInstanceExtensions(&extensionCount);
        if (extensions) {
            std::cout << "Required Vulkan extensions (" << extensionCount << "):" << std::endl;
            for (uint32_t i = 0; i < extensionCount; i++) {
                std::cout << "  " << extensions[i] << std::endl;
            }
        } else {
            std::cout << "Failed to get required Vulkan extensions" << std::endl;
        }
    } else {
        std::cout << "GLFW does not have Vulkan support" << std::endl;
    }
    
    glfwTerminate();
    return 0;
}
