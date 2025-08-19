#include "Material.h"
#include <glm/gtc/constants.hpp>

namespace Kanae {

Material::Material() {
    // Initialize default material properties
    m_albedo = glm::vec3(1.0f);
    m_metallic = 0.0f;
    m_roughness = 0.5f;
    m_ao = 1.0f;
    m_emissive = glm::vec3(0.0f);
    m_emissiveIntensity = 0.0f;
    m_normalStrength = 1.0f;
    m_alphaCutoff = 0.5f;
    m_alphaMode = AlphaMode::Opaque;
}

Material::~Material() {
    // Cleanup resources
}

void Material::bind() {
    // Legacy binding method - kept for compatibility
}

void Material::unbind() {
    // Legacy unbinding method - kept for compatibility
}

void Material::setTexture(const std::string& name, std::shared_ptr<Texture> texture) {
    m_textures[name] = texture;
}

Texture* Material::getTexture(const std::string& name) const {
    auto it = m_textures.find(name);
    return (it != m_textures.end()) ? it->second.get() : nullptr;
}

void Material::setFloat(const std::string& name, float value) {
    m_floatValues[name] = value;
}

void Material::setVector2(const std::string& name, const glm::vec2& value) {
    m_vector2Values[name] = value;
}

void Material::setVector3(const std::string& name, const glm::vec3& value) {
    m_vector3Values[name] = value;
}

void Material::setVector4(const std::string& name, const glm::vec4& value) {
    m_vector4Values[name] = value;
}

void Material::setMatrix4(const std::string& name, const glm::mat4& value) {
    m_matrix4Values[name] = value;
}

float Material::getFloat(const std::string& name) const {
    auto it = m_floatValues.find(name);
    return (it != m_floatValues.end()) ? it->second : 0.0f;
}

glm::vec2 Material::getVector2(const std::string& name) const {
    auto it = m_vector2Values.find(name);
    return (it != m_vector2Values.end()) ? it->second : glm::vec2(0.0f);
}

glm::vec3 Material::getVector3(const std::string& name) const {
    auto it = m_vector3Values.find(name);
    return (it != m_vector3Values.end()) ? it->second : glm::vec3(0.0f);
}

glm::vec4 Material::getVector4(const std::string& name) const {
    auto it = m_vector4Values.find(name);
    return (it != m_vector4Values.end()) ? it->second : glm::vec4(0.0f);
}

glm::mat4 Material::getMatrix4(const std::string& name) const {
    auto it = m_matrix4Values.find(name);
    return (it != m_matrix4Values.end()) ? it->second : glm::mat4(1.0f);
}

void Material::setAlbedo(const glm::vec3& albedo) {
    m_albedo = albedo;
}

void Material::setMetallic(float metallic) {
    m_metallic = glm::clamp(metallic, 0.0f, 1.0f);
}

void Material::setRoughness(float roughness) {
    m_roughness = glm::clamp(roughness, 0.0f, 1.0f);
}

void Material::setAO(float ao) {
    m_ao = glm::clamp(ao, 0.0f, 1.0f);
}

void Material::setEmissive(const glm::vec3& emissive) {
    m_emissive = emissive;
}

void Material::setEmissiveIntensity(float intensity) {
    m_emissiveIntensity = intensity;
}

void Material::setNormalStrength(float strength) {
    m_normalStrength = strength;
}

void Material::setAlphaCutoff(float cutoff) {
    m_alphaCutoff = glm::clamp(cutoff, 0.0f, 1.0f);
}

void Material::setAlphaMode(AlphaMode mode) {
    m_alphaMode = mode;
}

bool Material::isTransparent() const {
    return m_alphaMode == AlphaMode::Blend;
}

bool Material::usesAlphaCutoff() const {
    return m_alphaMode == AlphaMode::Mask;
}

void Material::bindVulkan(VkCommandBuffer commandBuffer) {
    // Bind material resources to the command buffer
    // This would involve binding descriptor sets for textures and uniforms
    // Implementation depends on the specific Vulkan rendering pipeline
    
    // Placeholder for material binding logic
    // In a real implementation, this would:
    // 1. Update material uniform buffer with current properties
    // 2. Bind texture descriptor sets
    // 3. Set appropriate pipeline state for alpha mode
}

void Material::updateUniformBuffer() {
    // Update the material uniform buffer with current properties
    // This would be called before rendering objects using this material
    
    m_uniformData.albedo = glm::vec4(m_albedo, 1.0f);
    m_uniformData.metallicRoughnessAO = glm::vec3(m_metallic, m_roughness, m_ao);
    m_uniformData.emissive = glm::vec4(m_emissive * m_emissiveIntensity, m_normalStrength);
    m_uniformData.alphaCutoff = m_alphaCutoff;
    
    // Convert alpha mode to float for shader
    m_uniformData.alphaMode = static_cast<float>(m_alphaMode);
}

} // namespace Kanae