#include "CameraComponent.h"
#include "../Entity.h"
#include <glm/gtx/transform.hpp>

namespace Kanae {

void CameraComponent::initialize() {
    updateProjection();
    updateView();
}

void CameraComponent::update(float deltaTime) {
    updateView();
}

void CameraComponent::render() {
    // Camera doesn't render itself, but provides view/projection matrices
}

bool CameraComponent::isInFrustum(const glm::vec3& point) const {
    // Basic frustum culling implementation
    for (int i = 0; i < 6; i++) {
        if (glm::dot(glm::vec3(m_frustumPlanes[i]), point) + m_frustumPlanes[i].w < 0) {
            return false;
        }
    }
    return true;
}

bool CameraComponent::isInFrustum(const glm::vec3& center, float radius) const {
    // Sphere frustum culling
    for (int i = 0; i < 6; i++) {
        if (glm::dot(glm::vec3(m_frustumPlanes[i]), center) + m_frustumPlanes[i].w < -radius) {
            return false;
        }
    }
    return true;
}

bool CameraComponent::isInFrustum(const glm::vec3& min, const glm::vec3& max) const {
    // AABB frustum culling
    for (int i = 0; i < 6; i++) {
        glm::vec3 planeNormal = glm::vec3(m_frustumPlanes[i]);
        
        // Get the positive vertex (furthest along plane normal)
        glm::vec3 positiveVertex = min;
        if (planeNormal.x >= 0) positiveVertex.x = max.x;
        if (planeNormal.y >= 0) positiveVertex.y = max.y;
        if (planeNormal.z >= 0) positiveVertex.z = max.z;
        
        // If positive vertex is behind plane, AABB is outside frustum
        if (glm::dot(planeNormal, positiveVertex) + m_frustumPlanes[i].w < 0) {
            return false;
        }
    }
    return true;
}

glm::vec3 CameraComponent::screenToWorldPoint(const glm::vec2& screenPos, float depth) const {
    // Convert screen coordinates to world coordinates
    glm::vec4 viewport = glm::vec4(0, 0, 1920, 1080); // TODO: Get actual viewport size
    glm::mat4 viewProj = getViewProjectionMatrix();
    
    glm::vec3 worldPos = glm::unProject(
        glm::vec3(screenPos.x, screenPos.y, depth),
        viewMatrix,
        projectionMatrix,
        viewport
    );
    
    return worldPos;
}

glm::vec3 CameraComponent::screenToWorldDirection(const glm::vec2& screenPos) const {
    glm::vec3 nearPoint = screenToWorldPoint(screenPos, 0.0f);
    glm::vec3 farPoint = screenToWorldPoint(screenPos, 1.0f);
    return glm::normalize(farPoint - nearPoint);
}

void CameraComponent::updateProjection() {
    if (m_projectionType == ProjectionType::Perspective) {
        projectionMatrix = glm::perspective(glm::radians(fieldOfView), aspectRatio, nearPlane, farPlane);
    } else {
        float halfSize = m_orthographicSize * 0.5f;
        projectionMatrix = glm::ortho(
            -halfSize * aspectRatio, halfSize * aspectRatio,
            -halfSize, halfSize,
            nearPlane, farPlane
        );
    }
    
    updateFrustumPlanes();
}

void CameraComponent::updateView() {
    if (getEntity()) {
        const auto& transform = getEntity()->getTransform();
        const auto& position = transform.getPosition();
        const auto& forward = transform.getForward();
        const auto& up = transform.getUp();
        
        viewMatrix = glm::lookAt(position, position + forward, up);
        updateFrustumPlanes();
    }
}

void CameraComponent::updateFrustumPlanes() {
    glm::mat4 viewProj = projectionMatrix * viewMatrix;
    
    // Extract frustum planes from view-projection matrix
    // Left plane
    m_frustumPlanes[0] = glm::vec4(
        viewProj[0][3] + viewProj[0][0],
        viewProj[1][3] + viewProj[1][0],
        viewProj[2][3] + viewProj[2][0],
        viewProj[3][3] + viewProj[3][0]
    );
    
    // Right plane
    m_frustumPlanes[1] = glm::vec4(
        viewProj[0][3] - viewProj[0][0],
        viewProj[1][3] - viewProj[1][0],
        viewProj[2][3] - viewProj[2][0],
        viewProj[3][3] - viewProj[3][0]
    );
    
    // Bottom plane
    m_frustumPlanes[2] = glm::vec4(
        viewProj[0][3] + viewProj[0][1],
        viewProj[1][3] + viewProj[1][1],
        viewProj[2][3] + viewProj[2][1],
        viewProj[3][3] + viewProj[3][1]
    );
    
    // Top plane
    m_frustumPlanes[3] = glm::vec4(
        viewProj[0][3] - viewProj[0][1],
        viewProj[1][3] - viewProj[1][1],
        viewProj[2][3] - viewProj[2][1],
        viewProj[3][3] - viewProj[3][1]
    );
    
    // Near plane
    m_frustumPlanes[4] = glm::vec4(
        viewProj[0][3] + viewProj[0][2],
        viewProj[1][3] + viewProj[1][2],
        viewProj[2][3] + viewProj[2][2],
        viewProj[3][3] + viewProj[3][2]
    );
    
    // Far plane
    m_frustumPlanes[5] = glm::vec4(
        viewProj[0][3] - viewProj[0][2],
        viewProj[1][3] - viewProj[1][2],
        viewProj[2][3] - viewProj[2][2],
        viewProj[3][3] - viewProj[3][2]
    );
    
    // Normalize planes
    for (int i = 0; i < 6; i++) {
        float length = glm::length(glm::vec3(m_frustumPlanes[i]));
        m_frustumPlanes[i] /= length;
    }
}

} // namespace Kanae