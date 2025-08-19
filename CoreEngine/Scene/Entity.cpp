#include "Entity.h"
#include "Scene.h"

namespace Kanae {

Entity::Entity(uint64_t id, const std::string& name, Scene* scene)
    : m_id(id), m_name(name), m_scene(scene) {
    // Every entity gets a transform component automatically
    m_transform = addComponent<Transform>();
}

Entity::~Entity() {
    // Cleanup all components
    for (auto& pair : m_components) {
        pair.second->cleanup();
    }
}

void Entity::setName(const std::string& name) {
    if (m_scene && m_name != name) {
        updateEntityName(m_name, name);
    }
    m_name = name;
}

Transform& Entity::getTransform() {
    return *m_transform;
}

const Transform& Entity::getTransform() const {
    return *m_transform;
}

void Entity::setActive(bool active) {
    m_active = active;
}

void Entity::update(float deltaTime) {
    if (!m_active) return;
    
    for (auto& pair : m_components) {
        pair.second->update(deltaTime);
    }
}

void Entity::updateEntityName(const std::string& oldName, const std::string& newName) {
    // This will be handled by Scene when it's implemented
    // For now, just update the internal name
    m_name = newName;
}

} // namespace Kanae