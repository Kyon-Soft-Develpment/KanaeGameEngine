#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <typeindex>
#include <atomic>
#include "Components/Component.h"
#include "Components/Transform.h"

namespace Kanae {

class Scene;

class Entity {
public:
    Entity(uint64_t id, const std::string& name = "Entity", Scene* scene = nullptr);
    virtual ~Entity();

    // Component management
    template<typename T>
    T* addComponent() {
        static_assert(std::is_base_of<Component, T>::value, "T must inherit from Component");
        auto component = std::make_shared<T>();
        component->setEntity(this);
        m_components[std::type_index(typeid(T))] = component;
        component->initialize();
        return component.get();
    }

    template<typename T>
    T* getComponent() {
        static_assert(std::is_base_of<Component, T>::value, "T must inherit from Component");
        auto it = m_components.find(std::type_index(typeid(T)));
        if (it != m_components.end()) {
            return static_cast<T*>(it->second.get());
        }
        return nullptr;
    }

    template<typename T>
    bool hasComponent() {
        static_assert(std::is_base_of<Component, T>::value, "T must inherit from Component");
        return m_components.find(std::type_index(typeid(T))) != m_components.end();
    }

    template<typename T>
    void removeComponent() {
        static_assert(std::is_base_of<Component, T>::value, "T must inherit from Component");
        auto it = m_components.find(std::type_index(typeid(T)));
        if (it != m_components.end()) {
            it->second->cleanup();
            m_components.erase(it);
        }
    }

    // Entity properties
    uint64_t getId() const { return m_id; }
    const std::string& getName() const { return m_name; }
    void setName(const std::string& name);
    
    bool isActive() const { return m_active; }
    void setActive(bool active);

    Scene* getScene() const { return m_scene; }
    
    // Transform access (every entity has a transform)
    Transform& getTransform();
    const Transform& getTransform() const;

    // Update all components
    void update(float deltaTime);

    // Static ID generator
    static uint64_t generateId() {
        static std::atomic<uint64_t> idCounter{1};
        return idCounter++;
    }

private:
    uint64_t m_id;
    std::string m_name;
    Scene* m_scene;
    bool m_active = true;
    
    std::unordered_map<std::type_index, std::shared_ptr<Component>> m_components;
    Transform* m_transform = nullptr; // Cached pointer for quick access
    
    void updateEntityName(const std::string& oldName, const std::string& newName);
    friend class Scene;
};

} // namespace Kanae 