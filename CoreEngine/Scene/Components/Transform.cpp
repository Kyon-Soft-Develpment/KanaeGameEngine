#include "Transform.h"
#include <glm/gtx/euler_angles.hpp>

namespace Kanae {

void Transform::setPosition(const glm::vec3& position) {
    m_position = position;
    setDirty();
}

void Transform::translate(const glm::vec3& delta) {
    m_position += delta;
    setDirty();
}

void Transform::setRotation(const glm::quat& rotation) {
    m_rotation = rotation;
    setDirty();
}

void Transform::setRotation(const glm::vec3& eulerAngles) {
    m_rotation = glm::quat(eulerAngles);
    setDirty();
}

void Transform::rotate(const glm::quat& rotation) {
    m_rotation = m_rotation * rotation;
    setDirty();
}

void Transform::rotate(const glm::vec3& eulerAngles) {
    rotate(glm::quat(eulerAngles));
}

glm::vec3 Transform::getEulerAngles() const {
    return glm::eulerAngles(m_rotation);
}

void Transform::setScale(const glm::vec3& scale) {
    m_scale = scale;
    setDirty();
}

void Transform::scale(const glm::vec3& scale) {
    m_scale *= scale;
    setDirty();
}

glm::vec3 Transform::getForward() const {
    return glm::normalize(m_rotation * glm::vec3(0.0f, 0.0f, -1.0f));
}

glm::vec3 Transform::getRight() const {
    return glm::normalize(m_rotation * glm::vec3(1.0f, 0.0f, 0.0f));
}

glm::vec3 Transform::getUp() const {
    return glm::normalize(m_rotation * glm::vec3(0.0f, 1.0f, 0.0f));
}

const glm::mat4& Transform::getLocalMatrix() {
    if (m_isDirty) {
        updateMatrices();
    }
    return m_localMatrix;
}

const glm::mat4& Transform::getWorldMatrix() {
    if (m_isDirty) {
        updateMatrices();
    }
    return m_worldMatrix;
}

void Transform::setParent(Transform* parent) {
    m_parent = parent;
    setDirty();
}

void Transform::updateMatrices() {
    // Create transformation matrix: T * R * S
    glm::mat4 translation = glm::translate(glm::mat4(1.0f), m_position);
    glm::mat4 rotation = glm::mat4_cast(m_rotation);
    glm::mat4 scale = glm::scale(glm::mat4(1.0f), m_scale);
    
    m_localMatrix = translation * rotation * scale;
    
    // Calculate world matrix considering parent
    if (m_parent) {
        m_worldMatrix = m_parent->getWorldMatrix() * m_localMatrix;
    } else {
        m_worldMatrix = m_localMatrix;
    }
    
    m_isDirty = false;
}

} // namespace Kanae