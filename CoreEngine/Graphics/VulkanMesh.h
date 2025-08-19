#pragma once

#include "Mesh.h"
#include "VulkanContext.h"
#include <memory>

namespace Kanae {

class VulkanMesh : public Mesh {
public:
    VulkanMesh(std::shared_ptr<VulkanContext> vulkanContext);
    ~VulkanMesh() override;

    void Create(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices) override;
    void CreateFromVertices(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices);
    void Bind(VkCommandBuffer commandBuffer) override;
    void Draw(VkCommandBuffer commandBuffer) override;
    void Destroy() override;

private:
    std::shared_ptr<VulkanContext> m_vulkanContext;
    
    void createVertexBuffer(const std::vector<Vertex>& vertices);
    void createIndexBuffer(const std::vector<uint32_t>& indices);
    void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties,
                     VkBuffer& buffer, VkDeviceMemory& bufferMemory);
    void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
    void updateBoundingBox(const std::vector<Vertex>& vertices);
};

} // namespace Kanae