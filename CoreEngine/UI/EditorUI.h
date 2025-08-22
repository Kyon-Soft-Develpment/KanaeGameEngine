#pragma once

#include <memory>
#include <string>
#include <imgui.h>
#include "../Scene/Scene.h"
#include "../Graphics/VulkanContext.h"
#include "../Scene/Components/LightComponent.h"

namespace Kanae {

class Entity;
class Transform;
class MeshComponent;
class CameraComponent;
class CameraController;
class LightComponent;

enum class PrimitiveType {
    
    Cube,
    Sphere,
    Plane
};

class EditorUI {
public:
    EditorUI();
    virtual ~EditorUI();

    virtual void Initialize(std::shared_ptr<VulkanContext> vulkanContext);
    virtual void Render(Scene& scene);
    virtual void Cleanup();

private:
    // UI rendering methods
    void renderMenuBar(Scene& scene);
    void renderSceneHierarchy(Scene& scene);
    void renderEntityNode(Entity& entity);
    void renderPropertiesPanel();
    void renderViewport(Scene& scene);
    void renderSettingsWindow(Scene& scene);
    
    // Component rendering
    void renderTransformComponent(Transform& transform);
    void renderMeshComponent(MeshComponent& meshComp);
    void renderCameraComponent(CameraComponent& cameraComp);
    void renderCameraController(CameraController& cameraController);
    void renderLightComponent(LightComponent& lightComp);
    
    // Dialog rendering
    void renderEntityCreationDialog();
    
    // Input handling
    void handleViewportInput();
    
    // Scene operations
    void newScene(Scene& scene);
    void openScene(Scene& scene);
    void saveScene(Scene& scene);
    void saveSceneAs(Scene& scene);
    
    // Entity operations
    std::shared_ptr<Entity> createEntity(Scene& scene, const std::string& name);
    void deleteSelectedEntity(Scene& scene);
    std::shared_ptr<Entity> createPrimitive(Scene& scene, PrimitiveType type);
    std::shared_ptr<Entity> createLight(Scene& scene, LightType type);
    std::shared_ptr<Entity> createCamera(Scene& scene);

    // Editor state
    std::shared_ptr<VulkanContext> m_vulkanContext;
    Entity* m_selectedEntity = nullptr;
    Entity* m_entityToDelete = nullptr;
    
    // UI state
    bool m_showSceneHierarchy = true;
    bool m_showProperties = true;
    bool m_showViewport = true;
    bool m_showMenuBar = true;
    bool m_showSettings = false;
    
    // Viewport state
    uint32_t m_viewportWidth = 1280;
    uint32_t m_viewportHeight = 720;
};

} // namespace Kanae 