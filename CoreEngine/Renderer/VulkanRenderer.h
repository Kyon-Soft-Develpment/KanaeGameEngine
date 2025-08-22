#pragma once

#include "Renderer.h"
#include "../Graphics/Mesh.h"
#include <glm/glm.hpp>
#include <array>

namespace Kanae {

struct UniformBufferObject {
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 proj;
};

class VulkanRenderer : public Renderer {
public:
    VulkanRenderer() = default;
    virtual ~VulkanRenderer() = default;

    void Initialize(std::shared_ptr<VulkanContext> vulkanContext) override;
    void Render(const Scene& scene) override;
    void Cleanup() override;

private:
    void setupRenderPass();
    void setupGraphicsPipeline();
    void setupFramebuffers();
    void setupCommandBuffers();
    void setupDescriptorSets();
    void setupUniformBuffers();
    
    void createShaderModule(const std::vector<char>& code, VkShaderModule& shaderModule);
    std::vector<char> readFile(const std::string& filename);
    
    void updateUniformBuffer(uint32_t currentImage, const glm::mat4& model, const glm::mat4& view, const glm::mat4& proj);
    void renderMeshComponent(VkCommandBuffer commandBuffer, MeshComponent* meshComp, Transform* transform, const glm::mat4& view, const glm::mat4& proj);
    
    bool isInitialized = false;
    
    // Graphics pipeline
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    VkPipeline graphicsPipeline = VK_NULL_HANDLE;
    
    // Shaders
    VkShaderModule vertShaderModule = VK_NULL_HANDLE;
    VkShaderModule fragShaderModule = VK_NULL_HANDLE;
    
    // Uniform buffers
    std::vector<VkBuffer> uniformBuffers;
    std::vector<VkDeviceMemory> uniformBuffersMemory;
    std::vector<void*> uniformBuffersMapped;
    
    // Descriptor sets
    VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> descriptorSets;
    
    static const int MAX_FRAMES_IN_FLIGHT = 2;
};

} // namespace Kanae