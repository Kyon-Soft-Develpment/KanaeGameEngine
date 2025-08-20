#include "CubeMap.h"
#include "VulkanContext.h"
#include <iostream>
#include <array>

namespace Kanae {

CubeMap::CubeMap(uint32_t resolution) 
    : m_resolution(resolution) {
}

CubeMap::~CubeMap() {
    destroy();
}

bool CubeMap::create(VulkanContext* context) {
    if (m_isCreated) {
        return true;
    }

    m_context = context;
    
    try {
        createImageResources();
        createSampler();
        createDescriptorSet();
        m_isCreated = true;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to create CubeMap: " << e.what() << std::endl;
        destroy();
        return false;
    }
}

void CubeMap::destroy() {
    if (!m_context || !m_isCreated) {
        return;
    }

    VkDevice device = m_context->getDevice();

    if (m_sampler != VK_NULL_HANDLE) {
        vkDestroySampler(device, m_sampler, nullptr);
        m_sampler = VK_NULL_HANDLE;
    }

    if (m_imageView != VK_NULL_HANDLE) {
        vkDestroyImageView(device, m_imageView, nullptr);
        m_imageView = VK_NULL_HANDLE;
    }

    if (m_image != VK_NULL_HANDLE) {
        vkDestroyImage(device, m_image, nullptr);
        m_image = VK_NULL_HANDLE;
    }

    if (m_imageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(device, m_imageMemory, nullptr);
        m_imageMemory = VK_NULL_HANDLE;
    }

    m_isCreated = false;
}

void CubeMap::bind(uint32_t slot) const {
    // Implementation for binding the cubemap for rendering
    // This would typically involve setting up descriptor sets and pipeline state
}

void CubeMap::unbind() const {
    // Implementation for unbinding the cubemap
}

void CubeMap::generateFromHDR(const std::string& hdrPath) {
    // Implementation for loading HDR texture and converting to cubemap
    std::cout << "Loading HDR from: " << hdrPath << std::endl;
}

void CubeMap::generateFromEquirectangular(VkImage equirectangularImage) {
    // Implementation for converting equirectangular to cubemap
}

void CubeMap::captureEnvironment(const glm::vec3& position) {
    // Implementation for capturing environment from a specific position
    std::cout << "Capturing environment at position: " 
              << position.x << ", " << position.y << ", " << position.z << std::endl;
}

void CubeMap::setFilterMode(VkFilter filter) {
    m_filterMode = filter;
    // Recreate sampler if already created
    if (m_isCreated) {
        VkDevice device = m_context->getDevice();
        vkDestroySampler(device, m_sampler, nullptr);
        createSampler();
    }
}

void CubeMap::setWrapMode(VkSamplerAddressMode wrapMode) {
    m_wrapMode = wrapMode;
    // Recreate sampler if already created
    if (m_isCreated) {
        VkDevice device = m_context->getDevice();
        vkDestroySampler(device, m_sampler, nullptr);
        createSampler();
    }
}

std::shared_ptr<CubeMap> CubeMap::createSkybox(const std::string& hdrPath, uint32_t resolution) {
    auto cubeMap = std::make_shared<CubeMap>(resolution);
    cubeMap->generateFromHDR(hdrPath);
    return cubeMap;
}

std::shared_ptr<CubeMap> CubeMap::createIrradiance(std::shared_ptr<CubeMap> environmentMap, uint32_t resolution) {
    auto cubeMap = std::make_shared<CubeMap>(resolution);
    // Implementation for generating irradiance map from environment map
    return cubeMap;
}

std::shared_ptr<CubeMap> CubeMap::createPrefiltered(std::shared_ptr<CubeMap> environmentMap, uint32_t resolution) {
    auto cubeMap = std::make_shared<CubeMap>(resolution);
    // Implementation for generating prefiltered environment map
    return cubeMap;
}

void CubeMap::createImageResources() {
    VkDevice device = m_context->getDevice();

    // Create cube map image
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    imageInfo.extent.width = m_resolution;
    imageInfo.extent.height = m_resolution;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 6; // 6 faces for cube map
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    if (vkCreateImage(device, &imageInfo, nullptr, &m_image) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create cube map image");
    }

    // Allocate memory for the image
    VkMemoryRequirements memRequirements;
    vkGetImageMemoryRequirements(device, m_image, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = m_context->findMemoryType(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    if (vkAllocateMemory(device, &allocInfo, nullptr, &m_imageMemory) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate cube map image memory");
    }

    vkBindImageMemory(device, m_image, m_imageMemory, 0);

    // Create image view
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = m_image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_CUBE;
    viewInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 6;

    if (vkCreateImageView(device, &viewInfo, nullptr, &m_imageView) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create cube map image view");
    }
}

void CubeMap::createSampler() {
    VkDevice device = m_context->getDevice();

    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = m_filterMode;
    samplerInfo.minFilter = m_filterMode;
    samplerInfo.addressModeU = m_wrapMode;
    samplerInfo.addressModeV = m_wrapMode;
    samplerInfo.addressModeW = m_wrapMode;
    samplerInfo.anisotropyEnable = VK_TRUE;
    samplerInfo.maxAnisotropy = 16.0f;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    samplerInfo.mipLodBias = 0.0f;
    samplerInfo.minLod = 0.0f;
    samplerInfo.maxLod = 0.0f;

    if (vkCreateSampler(device, &samplerInfo, nullptr, &m_sampler) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create cube map sampler");
    }
}

void CubeMap::createDescriptorSet() {
    // Implementation for creating descriptor set would go here
    // This would typically involve creating a descriptor pool, layout, and set
    // For now, leaving as placeholder since it depends on the rendering pipeline setup
}

} // namespace Kanae