#include "CameraController.h"
#include "CameraComponent.h"
#include "../Entity.h"
#include "../../Input/Input.h"
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <algorithm>
#include <iostream>

namespace Kanae {

void CameraController::initialize() {
    // Try to get camera component from the same entity
    if (getEntity() && !m_targetCamera) {
        m_targetCamera = getEntity()->getComponent<CameraComponent>();
    }
    
    // Initialize yaw based on current transform rotation
    if (getEntity()) {
        const auto& rotation = getEntity()->getTransform().getRotation();
        m_yaw = rotation.y;
        m_pitch = rotation.x;
    }
}

void CameraController::update(float deltaTime) {
    if (!m_targetCamera || !getEntity()) {
        return;
    }
    
    updateMovement(deltaTime);
    updateMouseLook(deltaTime);
}

void CameraController::render() {
    // Camera controller doesn't render anything
}

void CameraController::updateMovement(float deltaTime) {
    // Don't process movement if ImGui wants keyboard input
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureKeyboard) {
        return;
    }
    
    auto& transform = getEntity()->getTransform();
    glm::vec3 position = transform.getPosition();
    
    // Get camera directions
    const glm::vec3 forward = transform.getForward();
    const glm::vec3 right = transform.getRight();
    const glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f); // World up
    
    float speed = m_movementSpeed * deltaTime;
    
    // WASD movement
    if (Input::isKeyPressed(GLFW_KEY_W)) {
        position += forward * speed;
    }
    if (Input::isKeyPressed(GLFW_KEY_S)) {
        position -= forward * speed;
    }
    if (Input::isKeyPressed(GLFW_KEY_A)) {
        position -= right * speed;
    }
    if (Input::isKeyPressed(GLFW_KEY_D)) {
        position += right * speed;
    }
    
    // Q/E for up/down movement
    if (Input::isKeyPressed(GLFW_KEY_Q)) {
        position -= up * speed;
    }
    if (Input::isKeyPressed(GLFW_KEY_E)) {
        position += up * speed;
    }
    
    transform.setPosition(position);
}

void CameraController::updateMouseLook(float deltaTime) {
    // Don't process mouse look if ImGui wants mouse input
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) {
        // If ImGui wants the mouse and we were in mouse look mode, release it
        if (m_mouseEnabled) {
            m_mouseEnabled = false;
            Input::setCursorMode(GLFW_CURSOR_NORMAL);
            std::cout << "Mouse look disabled (ImGui)" << std::endl;
        }
        return;
    }
    
    // Check if right mouse button is pressed
    bool rightMousePressed = Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT);
    
    // Check if ESC is pressed to release mouse
    if (Input::isKeyJustPressed(GLFW_KEY_ESCAPE) && m_mouseEnabled) {
        m_mouseEnabled = false;
        Input::setCursorMode(GLFW_CURSOR_NORMAL);
        std::cout << "Mouse look disabled (ESC)" << std::endl;
        return; // Early return to prevent re-enabling
    }
    
    if (rightMousePressed && !m_mouseEnabled) {
        // Enable mouse look
        m_mouseEnabled = true;
        m_firstMouse = true;
        Input::setCursorMode(GLFW_CURSOR_DISABLED);
        std::cout << "Mouse look enabled" << std::endl;
    } else if (!rightMousePressed && m_mouseEnabled) {
        // Disable mouse look
        m_mouseEnabled = false;
        Input::setCursorMode(GLFW_CURSOR_NORMAL);
        std::cout << "Mouse look disabled" << std::endl;
    }
    
    if (!m_mouseEnabled) {
        return;
    }
    
    glm::vec2 mouseDelta = Input::getMouseDelta();
    
    if (m_firstMouse) {
        m_firstMouse = false;
        return; // Skip first frame to avoid sudden camera jump
    }
    
    // Apply mouse sensitivity
    mouseDelta *= m_mouseSensitivity;
    
    // Update yaw and pitch
    m_yaw += mouseDelta.x;
    m_pitch -= mouseDelta.y; // Inverted Y axis
    
    // Constrain pitch to avoid camera flipping
    m_pitch = std::clamp(m_pitch, -89.0f, 89.0f);
    
    // Convert to rotation vector and update transform
    glm::vec3 rotation(m_pitch, m_yaw, 0.0f);
    getEntity()->getTransform().setRotation(rotation);
}

} // namespace Kanae