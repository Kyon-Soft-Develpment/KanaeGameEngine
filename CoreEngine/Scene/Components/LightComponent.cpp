#include "LightComponent.h"
#include "../Entity.h"

namespace Kanae {

void LightComponent::initialize() {
    // Initialize light component
    updateLightData();
}

void LightComponent::update(float deltaTime) {
    // Update light if transform changed
    if (getEntity() && getEntity()->getTransform().isDirty()) {
        updateLightData();
    }
}

void LightComponent::render() {
    // Lights don't render themselves but contribute to lighting calculations
}

void LightComponent::cleanup() {
    // Cleanup light resources
}

void LightComponent::setType(LightType type) {
    m_lightType = type;
    updateLightData();
}

void LightComponent::setColor(const glm::vec3& color) {
    m_color = color;
    updateLightData();
}

void LightComponent::setIntensity(float intensity) {
    m_intensity = intensity;
    updateLightData();
}

void LightComponent::setRange(float range) {
    m_range = range;
    updateLightData();
}

void LightComponent::setSpotAngle(float angle) {
    m_spotAngle = angle;
    updateLightData();
}

void LightComponent::setSpotSoftness(float softness) {
    m_spotSoftness = softness;
    updateLightData();
}

void LightComponent::setCastShadows(bool castShadows) {
    m_castShadows = castShadows;
}

void LightComponent::setShadowBias(float bias) {
    m_shadowBias = bias;
}

void LightComponent::setShadowResolution(uint32_t resolution) {
    m_shadowResolution = resolution;
}

glm::vec3 LightComponent::getDirection() const {
    if (getEntity()) {
        return getEntity()->getTransform().getForward();
    }
    return glm::vec3(0.0f, 0.0f, -1.0f);
}

glm::vec3 LightComponent::getPosition() const {
    if (getEntity()) {
        return getEntity()->getTransform().getPosition();
    }
    return glm::vec3(0.0f);
}

void LightComponent::updateLightData() {
    // Update internal light data structures
    // This would be used by the rendering system
    
    if (!getEntity()) return;
    
    const auto& transform = getEntity()->getTransform();
    
    // Store world position and direction for quick access
    m_worldPosition = transform.getPosition();
    m_worldDirection = transform.getForward();
    
    // Calculate light matrices for shadow mapping
    if (m_castShadows) {
        updateShadowMatrix();
    }
}

void LightComponent::updateShadowMatrix() {
    if (!getEntity()) return;
    
    const auto& transform = getEntity()->getTransform();
    glm::vec3 position = transform.getPosition();
    glm::vec3 direction = transform.getForward();
    glm::vec3 up = transform.getUp();
    
    switch (m_lightType) {
        case LightType::Directional: {
            // For directional lights, create an orthographic projection
            // covering the scene bounds
            glm::mat4 lightView = glm::lookAt(position, position + direction, up);
            glm::mat4 lightProjection = glm::ortho(-50.0f, 50.0f, -50.0f, 50.0f, 0.1f, 100.0f);
            m_shadowMatrix = lightProjection * lightView;
            break;
        }
        case LightType::Point: {
            // Point lights need 6 shadow maps (cube map)
            // For now, just create one perspective projection
            glm::mat4 lightView = glm::lookAt(position, position + direction, up);
            glm::mat4 lightProjection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, m_range);
            m_shadowMatrix = lightProjection * lightView;
            break;
        }
        case LightType::Spot: {
            glm::mat4 lightView = glm::lookAt(position, position + direction, up);
            glm::mat4 lightProjection = glm::perspective(glm::radians(m_spotAngle * 2.0f), 1.0f, 0.1f, m_range);
            m_shadowMatrix = lightProjection * lightView;
            break;
        }
    }
}

} // namespace Kanae