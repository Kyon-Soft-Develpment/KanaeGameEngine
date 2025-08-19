#include <vulkan/vulkan.h>
#include <iostream>

int main() {
    std::cout << "Testing Vulkan..." << std::endl;
    
    // Create application info
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Vulkan Test";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "No Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_0;

    // Create instance info
    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = 0;
    createInfo.enabledLayerCount = 0;

    // Create instance
    VkInstance instance;
    VkResult result = vkCreateInstance(&createInfo, nullptr, &instance);
    
    if (result == VK_SUCCESS) {
        std::cout << "Vulkan instance created successfully!" << std::endl;
        
        // Enumerate physical devices
        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
        std::cout << "Found " << deviceCount << " physical device(s)" << std::endl;
        
        vkDestroyInstance(instance, nullptr);
        std::cout << "Test completed successfully!" << std::endl;
        return 0;
    } else {
        std::cout << "Failed to create Vulkan instance. Result: " << result << std::endl;
        return 1;
    }
} 