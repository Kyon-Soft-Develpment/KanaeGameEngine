#include "VulkanMesh.h"
#include <cstring>
#include <algorithm>
#include <stdexcept>
#include <iostream>

namespace Kanae {

VulkanMesh::VulkanMesh(std::shared_ptr<VulkanContext> vulkanContext) 
    : m_vulkanContext(vulkanContext) {
}

VulkanMesh::~VulkanMesh() {
    Destroy();
}

void VulkanMesh::Create(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices) {
    // Convert simple vertices to full Vertex structure
    std::vector<Vertex> fullVertices;
    fullVertices.reserve(vertices.size());
    
    for (const auto& pos : vertices) {
        Vertex vertex{};
        vertex.position = pos;
        vertex.normal = glm::vec3(0.0f, 1.0f, 0.0f); // Default normal
        vertex.texCoord = glm::vec2(0.0f);
        vertex.tangent = glm::vec3(1.0f, 0.0f, 0.0f);
        vertex.bitangent = glm::vec3(0.0f, 0.0f, 1.0f);
        fullVertices.push_back(vertex);
    }
    
    CreateFromVertices(fullVertices, indices);
}

void VulkanMesh::CreateFromVertices(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices) {
    if (vertices.empty()) {
        throw std::runtime_error("Cannot create mesh with empty vertices");
    }
    
    m_vertices = vertices;
    m_indices = indices;
    vertexCount = vertices.size();
    indexCount = indices.size();
    
    updateBoundingBox(vertices);
    createVertexBuffer(vertices);
    
    if (!indices.empty()) {
        createIndexBuffer(indices);
    }
}

void VulkanMesh::createVertexBuffer(const std::vector<Vertex>& vertices) {
    VkDeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();
    
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, 
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                stagingBuffer, stagingBufferMemory);
    
    void* data;
    vkMapMemory(m_vulkanContext->getDevice(), stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, vertices.data(), (size_t)bufferSize);
    vkUnmapMemory(m_vulkanContext->getDevice(), stagingBufferMemory);
    
    createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, vertexBuffer, vertexBufferMemory);
    
    copyBuffer(stagingBuffer, vertexBuffer, bufferSize);
    
    vkDestroyBuffer(m_vulkanContext->getDevice(), stagingBuffer, nullptr);
    vkFreeMemory(m_vulkanContext->getDevice(), stagingBufferMemory, nullptr);
}

void VulkanMesh::createIndexBuffer(const std::vector<uint32_t>& indices) {
    VkDeviceSize bufferSize = sizeof(indices[0]) * indices.size();
    
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                stagingBuffer, stagingBufferMemory);
    
    void* data;
    vkMapMemory(m_vulkanContext->getDevice(), stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, indices.data(), (size_t)bufferSize);
    vkUnmapMemory(m_vulkanContext->getDevice(), stagingBufferMemory);
    
    createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, indexBuffer, indexBufferMemory);
    
    copyBuffer(stagingBuffer, indexBuffer, bufferSize);
    
    vkDestroyBuffer(m_vulkanContext->getDevice(), stagingBuffer, nullptr);
    vkFreeMemory(m_vulkanContext->getDevice(), stagingBufferMemory, nullptr);
}

void VulkanMesh::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties,
                             VkBuffer& buffer, VkDeviceMemory& bufferMemory) {
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    
    if (vkCreateBuffer(m_vulkanContext->getDevice(), &bufferInfo, nullptr, &buffer) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create buffer");
    }
    
    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(m_vulkanContext->getDevice(), buffer, &memRequirements);
    
    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);
    
    if (vkAllocateMemory(m_vulkanContext->getDevice(), &allocInfo, nullptr, &bufferMemory) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate buffer memory");
    }
    
    vkBindBufferMemory(m_vulkanContext->getDevice(), buffer, bufferMemory, 0);
}

void VulkanMesh::copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size) {
    VkCommandBuffer commandBuffer = m_vulkanContext->beginSingleTimeCommands();
    
    VkBufferCopy copyRegion{};
    copyRegion.size = size;
    vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);
    
    m_vulkanContext->endSingleTimeCommands(commandBuffer);
}

uint32_t VulkanMesh::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(m_vulkanContext->getPhysicalDevice(), &memProperties);
    
    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    
    throw std::runtime_error("Failed to find suitable memory type");
}

void VulkanMesh::updateBoundingBox(const std::vector<Vertex>& vertices) {
    if (vertices.empty()) return;
    
    m_boundingBoxMin = vertices[0].position;
    m_boundingBoxMax = vertices[0].position;
    
    for (const auto& vertex : vertices) {
        m_boundingBoxMin = glm::min(m_boundingBoxMin, vertex.position);
        m_boundingBoxMax = glm::max(m_boundingBoxMax, vertex.position);
    }
}

void VulkanMesh::Bind(VkCommandBuffer commandBuffer) {
    if (vertexBuffer != VK_NULL_HANDLE) {
        VkBuffer vertexBuffers[] = {vertexBuffer};
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);
        std::cout << "Bound vertex buffer with " << vertexCount << " vertices" << std::endl;
    } else {
        std::cout << "WARNING: vertexBuffer is VK_NULL_HANDLE!" << std::endl;
    }
    
    if (indexBuffer != VK_NULL_HANDLE) {
        vkCmdBindIndexBuffer(commandBuffer, indexBuffer, 0, VK_INDEX_TYPE_UINT32);
        std::cout << "Bound index buffer with " << indexCount << " indices" << std::endl;
    } else {
        std::cout << "WARNING: indexBuffer is VK_NULL_HANDLE!" << std::endl;
    }
}

void VulkanMesh::Draw(VkCommandBuffer commandBuffer) {
    if (indexCount > 0) {
        std::cout << "Drawing indexed: " << indexCount << " indices" << std::endl;
        vkCmdDrawIndexed(commandBuffer, static_cast<uint32_t>(indexCount), 1, 0, 0, 0);
    } else if (vertexCount > 0) {
        std::cout << "Drawing vertices: " << vertexCount << " vertices" << std::endl;
        vkCmdDraw(commandBuffer, static_cast<uint32_t>(vertexCount), 1, 0, 0);
    } else {
        std::cout << "WARNING: No vertices or indices to draw!" << std::endl;
    }
}

void VulkanMesh::Destroy() {
    if (m_vulkanContext && m_vulkanContext->getDevice() != VK_NULL_HANDLE) {
        if (indexBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(m_vulkanContext->getDevice(), indexBuffer, nullptr);
            indexBuffer = VK_NULL_HANDLE;
        }
        if (indexBufferMemory != VK_NULL_HANDLE) {
            vkFreeMemory(m_vulkanContext->getDevice(), indexBufferMemory, nullptr);
            indexBufferMemory = VK_NULL_HANDLE;
        }
        if (vertexBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(m_vulkanContext->getDevice(), vertexBuffer, nullptr);
            vertexBuffer = VK_NULL_HANDLE;
        }
        if (vertexBufferMemory != VK_NULL_HANDLE) {
            vkFreeMemory(m_vulkanContext->getDevice(), vertexBufferMemory, nullptr);
            vertexBufferMemory = VK_NULL_HANDLE;
        }
    }
    
    vertexCount = 0;
    indexCount = 0;
}

} // namespace Kanae