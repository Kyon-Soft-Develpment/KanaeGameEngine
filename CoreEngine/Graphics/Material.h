#pragma once

#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <unordered_map>
#include "Shader.h"
#include "Texture.h"

namespace Kanae {

enum class AlphaMode {
    Opaque = 0,
    Mask = 1,
    Blend = 2
};

struct MaterialUniformData {
    glm::vec4 albedo;                    // RGB + unused
    glm::vec3 metallicRoughnessAO;       // Metallic, Roughness, AO
    glm::vec4 emissive;                  // RGB + Normal Strength
    float alphaCutoff;
    float alphaMode;
    float padding[2];                    // Align to 16 bytes
};

class Material {
public:
    Material();
    ~Material();

    void setShader(std::shared_ptr<Shader> shader) { m_shader = shader; }
    Shader* getShader() const { return m_shader.get(); }

    void bind();
    void unbind();

    // Textures
    void setTexture(const std::string& name, std::shared_ptr<Texture> texture);
    Texture* getTexture(const std::string& name) const;

    // Material properties
    void setFloat(const std::string& name, float value);
    void setVector2(const std::string& name, const glm::vec2& value);
    void setVector3(const std::string& name, const glm::vec3& value);
    void setVector4(const std::string& name, const glm::vec4& value);
    void setMatrix4(const std::string& name, const glm::mat4& value);

    float getFloat(const std::string& name) const;
    glm::vec2 getVector2(const std::string& name) const;
    glm::vec3 getVector3(const std::string& name) const;
    glm::vec4 getVector4(const std::string& name) const;
    glm::mat4 getMatrix4(const std::string& name) const;

    // PBR properties
    void setAlbedo(const glm::vec3& albedo);
    void setMetallic(float metallic);
    void setRoughness(float roughness);
    void setAO(float ao);
    void setEmissive(const glm::vec3& emissive);
    void setEmissiveIntensity(float intensity);
    void setNormalStrength(float strength);
    
    // Alpha properties
    void setAlphaCutoff(float cutoff);
    void setAlphaMode(AlphaMode mode);

    const glm::vec3& getAlbedo() const { return m_albedo; }
    float getMetallic() const { return m_metallic; }
    float getRoughness() const { return m_roughness; }
    float getAO() const { return m_ao; }
    const glm::vec3& getEmissive() const { return m_emissive; }
    float getEmissiveIntensity() const { return m_emissiveIntensity; }
    float getNormalStrength() const { return m_normalStrength; }
    float getAlphaCutoff() const { return m_alphaCutoff; }
    AlphaMode getAlphaMode() const { return m_alphaMode; }

    // Utility methods
    bool isTransparent() const;
    bool usesAlphaCutoff() const;

    // Vulkan binding
    void bindVulkan(VkCommandBuffer commandBuffer);
    void updateUniformBuffer();
    const MaterialUniformData& getUniformData() const { return m_uniformData; }

private:
    std::shared_ptr<Shader> m_shader;
    std::unordered_map<std::string, std::shared_ptr<Texture>> m_textures;
    
    // Material properties
    std::unordered_map<std::string, float> m_floatValues;
    std::unordered_map<std::string, glm::vec2> m_vector2Values;
    std::unordered_map<std::string, glm::vec3> m_vector3Values;
    std::unordered_map<std::string, glm::vec4> m_vector4Values;
    std::unordered_map<std::string, glm::mat4> m_matrix4Values;

    // PBR properties
    glm::vec3 m_albedo = glm::vec3(1.0f);
    float m_metallic = 0.0f;
    float m_roughness = 0.5f;
    float m_ao = 1.0f;
    glm::vec3 m_emissive = glm::vec3(0.0f);
    float m_emissiveIntensity = 0.0f;
    float m_normalStrength = 1.0f;
    
    // Alpha properties
    float m_alphaCutoff = 0.5f;
    AlphaMode m_alphaMode = AlphaMode::Opaque;

    // Uniform data for GPU
    MaterialUniformData m_uniformData;
};

} // namespace Kanae 