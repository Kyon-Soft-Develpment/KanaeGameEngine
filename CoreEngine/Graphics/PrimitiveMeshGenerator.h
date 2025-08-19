#pragma once

#include "Mesh.h"
#include "VulkanMesh.h"
#include <memory>
#include <vector>
#include <glm/glm.hpp>

namespace Kanae {

class VulkanContext;

class PrimitiveMeshGenerator {
public:
    static std::shared_ptr<VulkanMesh> createCube(std::shared_ptr<VulkanContext> vulkanContext, float size = 1.0f);
    static std::shared_ptr<VulkanMesh> createSphere(std::shared_ptr<VulkanContext> vulkanContext, float radius = 1.0f, int subdivisions = 3);
    static std::shared_ptr<VulkanMesh> createPlane(std::shared_ptr<VulkanContext> vulkanContext, float width = 1.0f, float height = 1.0f);
    
private:
    static void calculateNormals(std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices);
    static void calculateTangents(std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices);
    static std::shared_ptr<VulkanMesh> createMeshFromData(std::shared_ptr<VulkanContext> vulkanContext,
                                                         std::vector<Vertex>& vertices,
                                                         const std::vector<uint32_t>& indices);
};

} // namespace Kanae