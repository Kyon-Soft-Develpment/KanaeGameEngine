#pragma once

#include "Component.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace Kanae {

class CameraComponent;

class CameraController : public Component {
public:
    CameraController() = default;
    virtual ~CameraController() = default;

    void initialize() override;
    void update(float deltaTime) override;
    void render() override;

    void setMovementSpeed(float speed) { m_movementSpeed = speed; }
    void setMouseSensitivity(float sensitivity) { m_mouseSensitivity = sensitivity; }
    void setTargetCameraComponent(CameraComponent* camera) { m_targetCamera = camera; }

    float getMovementSpeed() const { return m_movementSpeed; }
    float getMouseSensitivity() const { return m_mouseSensitivity; }

    const char* getTypeName() const override { return "CameraController"; }

private:
    void updateMovement(float deltaTime);
    void updateMouseLook(float deltaTime);

    float m_movementSpeed = 5.0f;
    float m_mouseSensitivity = 0.1f;
    
    float m_yaw = -90.0f;
    float m_pitch = 0.0f;
    
    bool m_mouseEnabled = false;
    bool m_firstMouse = true;
    
    CameraComponent* m_targetCamera = nullptr;
};

} // namespace Kanae