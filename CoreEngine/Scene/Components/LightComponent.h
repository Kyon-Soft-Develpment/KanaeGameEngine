#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Component.h"

namespace Kanae {

enum class LightType {
    Directional,
    Point,
    Spot
};

class LightComponent : public Component {
public:
    LightComponent() = default;
    virtual ~LightComponent() = default;

    void initialize() override;
    void update(float deltaTime) override;
    void render() override;
    void cleanup() override;

    // Light properties
    void setType(LightType type);
    void setColor(const glm::vec3& color);
    void setIntensity(float intensity);
    void setRange(float range);
    void setSpotAngle(float angle); // In degrees
    void setSpotSoftness(float softness);

    LightType getType() const { return m_lightType; }
    const glm::vec3& getColor() const { return m_color; }
    float getIntensity() const { return m_intensity; }
    float getRange() const { return m_range; }
    float getSpotAngle() const { return m_spotAngle; }
    float getSpotSoftness() const { return m_spotSoftness; }

    // Shadow properties
    void setCastShadows(bool castShadows);
    void setShadowBias(float bias);
    void setShadowResolution(uint32_t resolution);

    bool getCastShadows() const { return m_castShadows; }
    float getShadowBias() const { return m_shadowBias; }
    uint32_t getShadowResolution() const { return m_shadowResolution; }

    // World space properties
    glm::vec3 getDirection() const;
    glm::vec3 getPosition() const;
    const glm::mat4& getShadowMatrix() const { return m_shadowMatrix; }

    const char* getTypeName() const override { return "LightComponent"; }

private:
    void updateLightData();
    void updateShadowMatrix();

    // Light properties
    LightType m_lightType = LightType::Directional;
    glm::vec3 m_color = glm::vec3(1.0f);
    float m_intensity = 1.0f;
    float m_range = 10.0f;
    float m_spotAngle = 45.0f; // In degrees
    float m_spotSoftness = 0.1f;

    // Shadow properties
    bool m_castShadows = true;
    float m_shadowBias = 0.005f;
    uint32_t m_shadowResolution = 1024;

    // Cached world space data
    glm::vec3 m_worldPosition = glm::vec3(0.0f);
    glm::vec3 m_worldDirection = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::mat4 m_shadowMatrix = glm::mat4(1.0f);
};

} // namespace Kanae 