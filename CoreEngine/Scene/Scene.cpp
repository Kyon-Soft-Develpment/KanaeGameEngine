#include "Scene.h"
#include "Entity.h"
#include "Components/LightComponent.h"
#include "Components/ReflectionProbeComponent.h"
#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>

namespace Kanae {

Scene::~Scene() {
    // Clean up entities
    entities.clear();
    m_entityMap.clear();
    m_entityNameMap.clear();
}

std::shared_ptr<Entity> Scene::createEntity(const std::string& name) {
    uint64_t id = Entity::generateId();
    auto entity = std::make_shared<Entity>(id, name, this);
    
    entities.push_back(entity);
    m_entityMap[id] = entity.get();
    m_entityNameMap[name] = entity.get();
    
    return entity;
}

void Scene::deleteEntity(Entity* entity) {
    if (!entity) return;
    
    // Remove from maps
    m_entityMap.erase(entity->getId());
    m_entityNameMap.erase(entity->getName());
    
    // Remove from entities vector
    auto it = std::find_if(entities.begin(), entities.end(),
        [entity](const std::shared_ptr<Entity>& shared_entity) {
            return shared_entity.get() == entity;
        });
    
    if (it != entities.end()) {
        entities.erase(it);
    }
}

Entity* Scene::getEntityByName(const std::string& name) {
    auto it = m_entityNameMap.find(name);
    return (it != m_entityNameMap.end()) ? it->second : nullptr;
}

Entity* Scene::getEntityById(uint64_t id) {
    auto it = m_entityMap.find(id);
    return (it != m_entityMap.end()) ? it->second : nullptr;
}

void Scene::update(float deltaTime) {
    // Update all active entities
    for (auto& entity : entities) {
        if (entity && entity->isActive()) {
            entity->update(deltaTime);
        }
    }
    
    // Update lighting if dirty
    if (m_lightingDirty) {
        updateLighting();
        m_lightingDirty = false;
    }
    
    // Update reflections if dirty  
    if (m_reflectionsDirty) {
        updateReflectionProbes();
        m_reflectionsDirty = false;
    }
}

void Scene::render() {
    // Rendering will be handled by the renderer
    // This is just a placeholder for scene-specific rendering logic
}

bool Scene::save(const std::string& path) {
    try {
        nlohmann::json sceneJson;
        sceneJson["name"] = m_name;
        sceneJson["entities"] = nlohmann::json::array();
        
        // Serialize entities (basic implementation)
        for (const auto& entity : entities) {
            if (entity) {
                nlohmann::json entityJson;
                entityJson["id"] = entity->getId();
                entityJson["name"] = entity->getName();
                entityJson["active"] = entity->isActive();
                
                // Serialize transform
                const auto& transform = entity->getTransform();
                entityJson["transform"]["position"] = {
                    transform.getPosition().x,
                    transform.getPosition().y, 
                    transform.getPosition().z
                };
                auto euler = transform.getEulerAngles();
                entityJson["transform"]["rotation"] = {euler.x, euler.y, euler.z};
                entityJson["transform"]["scale"] = {
                    transform.getScale().x,
                    transform.getScale().y,
                    transform.getScale().z
                };
                
                sceneJson["entities"].push_back(entityJson);
            }
        }
        
        std::ofstream file(path);
        file << sceneJson.dump(4);
        return true;
        
    } catch (const std::exception& e) {
        // Handle error
        return false;
    }
}

bool Scene::load(const std::string& path) {
    try {
        std::ifstream file(path);
        if (!file.is_open()) return false;
        
        nlohmann::json sceneJson;
        file >> sceneJson;
        
        // Clear current scene
        entities.clear();
        m_entityMap.clear();
        m_entityNameMap.clear();
        
        // Load scene data
        if (sceneJson.contains("name")) {
            m_name = sceneJson["name"];
        }
        
        // Load entities
        if (sceneJson.contains("entities")) {
            for (const auto& entityJson : sceneJson["entities"]) {
                std::string name = entityJson["name"];
                auto entity = createEntity(name);
                
                if (entityJson.contains("active")) {
                    entity->setActive(entityJson["active"]);
                }
                
                // Load transform
                if (entityJson.contains("transform")) {
                    auto& transform = entity->getTransform();
                    
                    if (entityJson["transform"].contains("position")) {
                        auto pos = entityJson["transform"]["position"];
                        transform.setPosition(glm::vec3(pos[0], pos[1], pos[2]));
                    }
                    
                    if (entityJson["transform"].contains("rotation")) {
                        auto rot = entityJson["transform"]["rotation"];
                        transform.setRotation(glm::vec3(rot[0], rot[1], rot[2]));
                    }
                    
                    if (entityJson["transform"].contains("scale")) {
                        auto scale = entityJson["transform"]["scale"];
                        transform.setScale(glm::vec3(scale[0], scale[1], scale[2]));
                    }
                }
            }
        }
        
        return true;
        
    } catch (const std::exception& e) {
        return false;
    }
}

void Scene::updateLighting() {
    // Placeholder for lighting system
    // Will be implemented when lighting system is added
}

void Scene::updateReflectionProbes() {
    // Placeholder for reflection probe system  
    // Will be implemented when reflection system is added
}

void Scene::bakeGlobalIllumination() {
    // Placeholder for GI baking
    // Will be implemented when lighting system is added
}

std::vector<LightComponent*> Scene::getLights() const {
    std::vector<LightComponent*> lights;
    for (const auto& entity : entities) {
        if (entity && entity->isActive()) {
            auto lightComp = entity->getComponent<LightComponent>();
            if (lightComp) {
                lights.push_back(lightComp);
            }
        }
    }
    return lights;
}

std::vector<ReflectionProbeComponent*> Scene::getReflectionProbes() const {
    std::vector<ReflectionProbeComponent*> probes;
    // TODO: Implement when ReflectionProbeComponent is available
    return probes;
}

CameraComponent* Scene::getActiveCamera() const {
    return m_activeCamera;
}

void Scene::setActiveCamera(CameraComponent* camera) {
    m_activeCamera = camera;
}

void Scene::updateEntityName(Entity* entity, const std::string& oldName, const std::string& newName) {
    // Remove old name mapping
    auto oldIt = m_entityNameMap.find(oldName);
    if (oldIt != m_entityNameMap.end() && oldIt->second == entity) {
        m_entityNameMap.erase(oldIt);
    }
    
    // Add new name mapping
    m_entityNameMap[newName] = entity;
}

} // namespace Kanae 