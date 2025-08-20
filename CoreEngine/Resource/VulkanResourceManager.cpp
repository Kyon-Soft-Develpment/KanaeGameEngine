#include "VulkanResourceManager.h"
#include <iostream>

namespace Kanae {

void VulkanResourceManager::Initialize() {
    std::cout << "VulkanResourceManager initialized (basic version)" << std::endl;
}

void VulkanResourceManager::Initialize(std::shared_ptr<VulkanContext> vulkanContext) {
    m_vulkanContext = vulkanContext;
    isInitialized = true;
    std::cout << "VulkanResourceManager initialized successfully with VulkanContext" << std::endl;
}

void VulkanResourceManager::Cleanup() {
    if (isInitialized) {
        shaders.clear();
        textures.clear();
        meshes.clear();
        m_vulkanContext.reset();
        isInitialized = false;
        std::cout << "VulkanResourceManager cleanup completed" << std::endl;
    }
}

std::shared_ptr<Shader> VulkanResourceManager::LoadShader(const std::string& name, const std::string& vertexPath, const std::string& fragmentPath) {
    // TODO: Implement shader loading
    std::cout << "Loading shader: " << name << " (vertex: " << vertexPath << ", fragment: " << fragmentPath << ")" << std::endl;
    return nullptr;
}

std::shared_ptr<Texture> VulkanResourceManager::LoadTexture(const std::string& name, const std::string& path) {
    // TODO: Implement texture loading
    std::cout << "Loading texture: " << name << " from " << path << std::endl;
    return nullptr;
}

std::shared_ptr<Mesh> VulkanResourceManager::LoadMesh(const std::string& name, const std::string& path) {
    // TODO: Implement mesh loading
    std::cout << "Loading mesh: " << name << " from " << path << std::endl;
    return nullptr;
}

std::shared_ptr<Shader> VulkanResourceManager::GetShader(const std::string& name) {
    auto it = shaders.find(name);
    return (it != shaders.end()) ? it->second : nullptr;
}

std::shared_ptr<Texture> VulkanResourceManager::GetTexture(const std::string& name) {
    auto it = textures.find(name);
    return (it != textures.end()) ? it->second : nullptr;
}

std::shared_ptr<Mesh> VulkanResourceManager::GetMesh(const std::string& name) {
    auto it = meshes.find(name);
    return (it != meshes.end()) ? it->second : nullptr;
}

std::shared_ptr<Mesh> VulkanResourceManager::createPlaneMesh(float width, float height) {
    if (!m_vulkanContext) {
        std::cerr << "VulkanContext not initialized" << std::endl;
        return nullptr;
    }
    
    std::string name = "plane_" + std::to_string(width) + "x" + std::to_string(height);
    
    // Check if already exists
    auto existing = GetMesh(name);
    if (existing) {
        return existing;
    }
    
    auto mesh = PrimitiveMeshGenerator::createPlane(m_vulkanContext, width, height);
    if (mesh) {
        meshes[name] = mesh;
    }
    return mesh;
}

std::shared_ptr<Mesh> VulkanResourceManager::createCubeMesh(float size) {
    if (!m_vulkanContext) {
        std::cerr << "VulkanContext not initialized" << std::endl;
        return nullptr;
    }
    
    std::string name = "cube_" + std::to_string(size);
    
    // Check if already exists
    auto existing = GetMesh(name);
    if (existing) {
        return existing;
    }
    
    auto mesh = PrimitiveMeshGenerator::createCube(m_vulkanContext, size);
    if (mesh) {
        meshes[name] = mesh;
    }
    return mesh;
}

std::shared_ptr<Mesh> VulkanResourceManager::createSphereMesh(float radius, uint32_t segments, uint32_t rings) {
    if (!m_vulkanContext) {
        std::cerr << "VulkanContext not initialized" << std::endl;
        return nullptr;
    }
    
    std::string name = "sphere_" + std::to_string(radius) + "_" + std::to_string(segments) + "_" + std::to_string(rings);
    
    // Check if already exists
    auto existing = GetMesh(name);
    if (existing) {
        return existing;
    }
    
    // PrimitiveMeshGenerator::createSphere takes subdivisions instead of segments/rings
    int subdivisions = static_cast<int>(segments / 8); // Approximate conversion
    auto mesh = PrimitiveMeshGenerator::createSphere(m_vulkanContext, radius, subdivisions);
    if (mesh) {
        meshes[name] = mesh;
    }
    return mesh;
}

std::shared_ptr<Mesh> VulkanResourceManager::createCylinderMesh(float radius, float height, uint32_t segments) {
    if (!m_vulkanContext) {
        std::cerr << "VulkanContext not initialized" << std::endl;
        return nullptr;
    }
    
    std::string name = "cylinder_" + std::to_string(radius) + "_" + std::to_string(height) + "_" + std::to_string(segments);
    
    // Check if already exists
    auto existing = GetMesh(name);
    if (existing) {
        return existing;
    }
    
    // TODO: Implement cylinder mesh generation
    // For now, return a cube as a placeholder
    std::cout << "Cylinder mesh generation not implemented, using cube as placeholder" << std::endl;
    auto mesh = PrimitiveMeshGenerator::createCube(m_vulkanContext, radius * 2.0f);
    if (mesh) {
        meshes[name] = mesh;
    }
    return mesh;
}

std::shared_ptr<Mesh> VulkanResourceManager::createConeMesh(float radius, float height, uint32_t segments) {
    if (!m_vulkanContext) {
        std::cerr << "VulkanContext not initialized" << std::endl;
        return nullptr;
    }
    
    std::string name = "cone_" + std::to_string(radius) + "_" + std::to_string(height) + "_" + std::to_string(segments);
    
    // Check if already exists
    auto existing = GetMesh(name);
    if (existing) {
        return existing;
    }
    
    // TODO: Implement cone mesh generation
    // For now, return a cube as a placeholder
    std::cout << "Cone mesh generation not implemented, using cube as placeholder" << std::endl;
    auto mesh = PrimitiveMeshGenerator::createCube(m_vulkanContext, radius * 2.0f);
    if (mesh) {
        meshes[name] = mesh;
    }
    return mesh;
}

} // namespace Kanae