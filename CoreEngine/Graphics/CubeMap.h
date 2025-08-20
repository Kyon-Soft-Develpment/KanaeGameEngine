#pragma once

#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <memory>
#include <string>

namespace Kanae {

class VulkanContext;

class CubeMap {
public:
    CubeMap(uint32_t resolution = 256);
    ~CubeMap();

    bool create(VulkanContext* context);
    void destroy();

    void bind(uint32_t slot = 0) const;
    void unbind() const;

    uint32_t getResolution() const { return m_resolution; }
    VkImage getImage() const { return m_image; }
    VkImageView getImageView() const { return m_imageView; }
    VkSampler getSampler() const { return m_sampler; }
    VkDescriptorSet getDescriptorSet() const { return m_descriptorSet; }

    void generateFromHDR(const std::string& hdrPath);
    void generateFromEquirectangular(VkImage equirectangularImage);
    void captureEnvironment(const glm::vec3& position);

    void setFilterMode(VkFilter filter);
    void setWrapMode(VkSamplerAddressMode wrapMode);

    static std::shared_ptr<CubeMap> createSkybox(const std::string& hdrPath, uint32_t resolution = 512);
    static std::shared_ptr<CubeMap> createIrradiance(std::shared_ptr<CubeMap> environmentMap, uint32_t resolution = 64);
    static std::shared_ptr<CubeMap> createPrefiltered(std::shared_ptr<CubeMap> environmentMap, uint32_t resolution = 256);

private:
    void createImageResources();
    void createSampler();
    void createDescriptorSet();

    VulkanContext* m_context = nullptr;
    uint32_t m_resolution;

    VkImage m_image = VK_NULL_HANDLE;
    VkDeviceMemory m_imageMemory = VK_NULL_HANDLE;
    VkImageView m_imageView = VK_NULL_HANDLE;
    VkSampler m_sampler = VK_NULL_HANDLE;
    VkDescriptorSet m_descriptorSet = VK_NULL_HANDLE;

    VkFilter m_filterMode = VK_FILTER_LINEAR;
    VkSamplerAddressMode m_wrapMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;

    bool m_isCreated = false;
};

} // namespace Kanae