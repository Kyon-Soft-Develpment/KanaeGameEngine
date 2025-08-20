#pragma once

#include "ResourceManager.h"
#include "../Graphics/VulkanMesh.h"
#include "../Graphics/PrimitiveMeshGenerator.h"
#include "../Graphics/VulkanContext.h"

namespace Kanae {

class VulkanResourceManager : public ResourceManager {
public:
    VulkanResourceManager() = default;
    virtual ~VulkanResourceManager() = default;

    void Initialize() override;
    void Initialize(std::shared_ptr<VulkanContext> vulkanContext);
    void Cleanup() override;

    std::shared_ptr<Shader> LoadShader(const std::string& name, const std::string& vertexPath, const std::string& fragmentPath) override;
    std::shared_ptr<Texture> LoadTexture(const std::string& name, const std::string& path) override;
    std::shared_ptr<Mesh> LoadMesh(const std::string& name, const std::string& path) override;

    std::shared_ptr<Shader> GetShader(const std::string& name) override;
    std::shared_ptr<Texture> GetTexture(const std::string& name) override;
    std::shared_ptr<Mesh> GetMesh(const std::string& name) override;

    // Primitive mesh creation functions
    std::shared_ptr<Mesh> createPlaneMesh(float width, float height) override;
    std::shared_ptr<Mesh> createCubeMesh(float size) override;
    std::shared_ptr<Mesh> createSphereMesh(float radius, uint32_t segments, uint32_t rings) override;
    std::shared_ptr<Mesh> createCylinderMesh(float radius, float height, uint32_t segments) override;
    std::shared_ptr<Mesh> createConeMesh(float radius, float height, uint32_t segments) override;

private:
    std::shared_ptr<VulkanContext> m_vulkanContext;
    bool isInitialized = false;
};

} // namespace Kanae