#include "EditorUI.h"
#include "../Scene/Scene.h"
#include "../Scene/Entity.h"
#include "../Scene/Components/Transform.h"
#include "../Scene/Components/MeshComponent.h"
#include "../Scene/Components/CameraComponent.h"
#include "../Scene/Components/CameraController.h"
#include "../Scene/Components/LightComponent.h"
#include "../Graphics/PrimitiveMeshGenerator.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>

namespace Kanae {

EditorUI::EditorUI() {
    // Initialize editor state
    m_selectedEntity = nullptr;
    m_showSceneHierarchy = true;
    m_showProperties = true;
    m_showViewport = true;
    m_showMenuBar = true;
}

EditorUI::~EditorUI() {
    // Cleanup
}

void EditorUI::Initialize(std::shared_ptr<VulkanContext> vulkanContext) {
    if (!vulkanContext) {
        throw std::runtime_error("VulkanContext cannot be null");
    }
    
    m_vulkanContext = vulkanContext;
    
    // Validate Vulkan context is properly initialized
    if (vulkanContext->getDevice() == VK_NULL_HANDLE ||
        vulkanContext->getInstance() == VK_NULL_HANDLE ||
        vulkanContext->getPhysicalDevice() == VK_NULL_HANDLE ||
        vulkanContext->getRenderPass() == VK_NULL_HANDLE ||
        vulkanContext->getDescriptorPool() == VK_NULL_HANDLE) {
        throw std::runtime_error("VulkanContext is not properly initialized");
    }
    
    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    
    // Setup ImGui style
    ImGui::StyleColorsDark();
    
    // Initialize ImGui backends
    if (!ImGui_ImplGlfw_InitForVulkan(vulkanContext->getWindow(), true)) {
        throw std::runtime_error("Failed to initialize ImGui GLFW backend");
    }
    
    ImGui_ImplVulkan_InitInfo init_info = {};
    init_info.Instance = vulkanContext->getInstance();
    init_info.PhysicalDevice = vulkanContext->getPhysicalDevice();
    init_info.Device = vulkanContext->getDevice();
    init_info.QueueFamily = vulkanContext->getGraphicsQueueFamily();
    init_info.Queue = vulkanContext->getGraphicsQueue();
    init_info.PipelineCache = VK_NULL_HANDLE;
    init_info.DescriptorPool = vulkanContext->getDescriptorPool();
    init_info.Allocator = nullptr;
    init_info.MinImageCount = 2;
    init_info.ImageCount = vulkanContext->getSwapchainImageCount();
    init_info.CheckVkResultFn = nullptr;
    
    if (!ImGui_ImplVulkan_Init(&init_info, vulkanContext->getRenderPass())) {
        throw std::runtime_error("Failed to initialize ImGui Vulkan backend");
    }
    
    // Upload ImGui fonts
    VkCommandBuffer command_buffer = vulkanContext->beginSingleTimeCommands();
    if (command_buffer == VK_NULL_HANDLE) {
        throw std::runtime_error("Failed to create command buffer for font upload");
    }
    
    ImGui_ImplVulkan_CreateFontsTexture(command_buffer);
    vulkanContext->endSingleTimeCommands(command_buffer);
    ImGui_ImplVulkan_DestroyFontUploadObjects();
}

void EditorUI::Render(Scene& scene) {
    // Start the Dear ImGui frame
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    
    if (m_showMenuBar) {
        renderMenuBar(scene);
    }
    
    if (m_showSceneHierarchy) {
        renderSceneHierarchy(scene);
    }
    
    if (m_showProperties) {
        renderPropertiesPanel();
    }
    
    if (m_showViewport) {
        renderViewport(scene);
    }
    
    if (m_showSettings) {
        renderSettingsWindow(scene);
    }
    
    // Additional editor windows
    renderEntityCreationDialog();
    
    // Render ImGui
    ImGui::Render();
    ImDrawData* draw_data = ImGui::GetDrawData();
    const bool is_minimized = (draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f);
    if (!is_minimized && m_vulkanContext) {
        VkCommandBuffer commandBuffer = m_vulkanContext->getCurrentCommandBuffer();
        if (commandBuffer != VK_NULL_HANDLE) {
            ImGui_ImplVulkan_RenderDrawData(draw_data, commandBuffer);
        }
    }
    
    // Note: Multi-viewport features not available in this ImGui version
}

void EditorUI::Cleanup() {
    // Cleanup ImGui
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void EditorUI::renderMenuBar(Scene& scene) {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("New Scene")) {
                newScene(scene);
            }
            if (ImGui::MenuItem("Open Scene")) {
                openScene(scene);
            }
            if (ImGui::MenuItem("Save Scene")) {
                saveScene(scene);
            }
            if (ImGui::MenuItem("Save Scene As...")) {
                saveSceneAs(scene);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit")) {
                // Handle exit
            }
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Edit")) {
            if (ImGui::MenuItem("Undo", "Ctrl+Z")) {
                // Handle undo
            }
            if (ImGui::MenuItem("Redo", "Ctrl+Y")) {
                // Handle redo
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Delete Entity", "Delete")) {
                deleteSelectedEntity(scene);
            }
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Create")) {
            if (ImGui::MenuItem("Empty Entity")) {
                createEntity(scene, "Empty Entity");
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Cube")) {
                createPrimitive(scene, PrimitiveType::Cube);
            }
            if (ImGui::MenuItem("Sphere")) {
                createPrimitive(scene, PrimitiveType::Sphere);
            }
            if (ImGui::MenuItem("Plane")) {
                createPrimitive(scene, PrimitiveType::Plane);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Directional Light")) {
                createLight(scene, LightType::Directional);
            }
            if (ImGui::MenuItem("Point Light")) {
                createLight(scene, LightType::Point);
            }
            if (ImGui::MenuItem("Spot Light")) {
                createLight(scene, LightType::Spot);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Camera")) {
                createCamera(scene);
            }
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Scene Hierarchy", nullptr, &m_showSceneHierarchy);
            ImGui::MenuItem("Properties", nullptr, &m_showProperties);
            ImGui::MenuItem("Viewport", nullptr, &m_showViewport);
            ImGui::Separator();
            ImGui::MenuItem("Settings", nullptr, &m_showSettings);
            ImGui::EndMenu();
        }
        
        ImGui::EndMainMenuBar();
    }
}

void EditorUI::renderSceneHierarchy(Scene& scene) {
    ImGui::Begin("Scene Hierarchy", &m_showSceneHierarchy);
    
    // Scene name
    std::string sceneName = scene.getName();
    if (sceneName.empty()) {
        sceneName = "Untitled Scene";
    }
    ImGui::Text("Scene: %s", sceneName.c_str());
    ImGui::Separator();
    
    // Right-click context menu for creating entities
    if (ImGui::BeginPopupContextWindow()) {
        if (ImGui::MenuItem("Create Empty Entity")) {
            createEntity(scene, "Empty Entity");
        }
        if (ImGui::BeginMenu("Create Primitive")) {
            if (ImGui::MenuItem("Cube")) {
                createPrimitive(scene, PrimitiveType::Cube);
            }
            if (ImGui::MenuItem("Sphere")) {
                createPrimitive(scene, PrimitiveType::Sphere);
            }
            if (ImGui::MenuItem("Plane")) {
                createPrimitive(scene, PrimitiveType::Plane);
            }
            ImGui::EndMenu();
        }
        ImGui::EndPopup();
    }
    
    // Render entity tree
    for (const auto& entity : scene.getEntities()) {
        if (entity) {
            renderEntityNode(*entity);
        }
    }
    
    ImGui::End();
}

void EditorUI::renderEntityNode(Entity& entity) {
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;
    
    if (m_selectedEntity == &entity) {
        flags |= ImGuiTreeNodeFlags_Selected;
    }
    
    // For now, assume entities are leaf nodes (no hierarchy)
    flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    
    bool nodeOpen = ImGui::TreeNodeEx((void*)(intptr_t)entity.getId(), flags, "%s", entity.getName().c_str());
    
    if (ImGui::IsItemClicked()) {
        m_selectedEntity = &entity;
    }
    
    // Right-click context menu
    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Delete")) {
            // Mark for deletion (will be handled by the scene)
            m_entityToDelete = &entity;
        }
        if (ImGui::MenuItem("Duplicate")) {
            // TODO: Implement entity duplication
        }
        if (ImGui::MenuItem("Rename")) {
            // TODO: Implement entity renaming
        }
        ImGui::EndPopup();
    }
}

void EditorUI::renderPropertiesPanel() {
    ImGui::Begin("Properties", &m_showProperties);
    
    if (m_selectedEntity) {
        ImGui::Text("Entity: %s", m_selectedEntity->getName().c_str());
        ImGui::Text("ID: %llu", m_selectedEntity->getId());
        
        bool active = m_selectedEntity->isActive();
        if (ImGui::Checkbox("Active", &active)) {
            m_selectedEntity->setActive(active);
        }
        
        ImGui::Separator();
        
        // Render transform component (every entity has one)
        renderTransformComponent(m_selectedEntity->getTransform());
        
        // Render other components
        if (auto meshComp = m_selectedEntity->getComponent<MeshComponent>()) {
            renderMeshComponent(*meshComp);
        }
        
        if (auto cameraComp = m_selectedEntity->getComponent<CameraComponent>()) {
            renderCameraComponent(*cameraComp);
        }
        
        if (auto lightComp = m_selectedEntity->getComponent<LightComponent>()) {
            renderLightComponent(*lightComp);
        }
        
        ImGui::Separator();
        
        // Add component button
        if (ImGui::Button("Add Component")) {
            ImGui::OpenPopup("AddComponentPopup");
        }
        
        if (ImGui::BeginPopup("AddComponentPopup")) {
            if (!m_selectedEntity->hasComponent<MeshComponent>() && ImGui::MenuItem("Mesh Component")) {
                m_selectedEntity->addComponent<MeshComponent>();
            }
            if (!m_selectedEntity->hasComponent<CameraComponent>() && ImGui::MenuItem("Camera Component")) {
                m_selectedEntity->addComponent<CameraComponent>();
            }
            if (!m_selectedEntity->hasComponent<LightComponent>() && ImGui::MenuItem("Light Component")) {
                m_selectedEntity->addComponent<LightComponent>();
            }
            ImGui::EndPopup();
        }
        
    } else {
        ImGui::Text("No entity selected");
    }
    
    ImGui::End();
}

void EditorUI::renderViewport(Scene& scene) {
    ImGui::Begin("Viewport", &m_showViewport);
    
    // Get viewport size
    ImVec2 viewportSize = ImGui::GetContentRegionAvail();
    
    if (viewportSize.x > 0 && viewportSize.y > 0) {
        // Update viewport dimensions
        m_viewportWidth = (uint32_t)viewportSize.x;
        m_viewportHeight = (uint32_t)viewportSize.y;
        
        // TODO: Render 3D scene to a texture and display it here
        // For now, just show a placeholder
        ImGui::Text("3D Viewport (%dx%d)", m_viewportWidth, m_viewportHeight);
        ImGui::Text("Missing shader : KYON ARS");
        
        // Handle viewport input
        if (ImGui::IsWindowHovered()) {
            handleViewportInput();
        }
    }
    
    ImGui::End();
}

void EditorUI::renderTransformComponent(Transform& transform) {
    if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        // Position
        glm::vec3 position = transform.getPosition();
        if (ImGui::DragFloat3("Position", glm::value_ptr(position), 0.1f)) {
            transform.setPosition(position);
        }
        
 
        glm::vec3 rotation = glm::degrees(transform.getEulerAngles());
        if (ImGui::DragFloat3("Rotation", glm::value_ptr(rotation), 1.0f)) {
            transform.setRotation(glm::radians(rotation));
        }
        

        glm::vec3 scale = transform.getScale();
        if (ImGui::DragFloat3("Scale", glm::value_ptr(scale), 0.1f, 0.001f)) {
            transform.setScale(scale);
        }
    }
}

void EditorUI::renderMeshComponent(MeshComponent& meshComp) {
    if (ImGui::CollapsingHeader("Mesh Component")) {
        ImGui::Text("Mesh: %s", meshComp.getMesh() ? "Loaded" : "None");
        ImGui::Text("Material: %s", meshComp.getMaterial() ? "Assigned" : "None");
        
        bool castShadows = meshComp.castShadows();
        if (ImGui::Checkbox("Cast Shadows", &castShadows)) {
            meshComp.setCastShadows(castShadows);
        }
        
        bool receiveShadows = meshComp.receiveShadows();
        if (ImGui::Checkbox("Receive Shadows", &receiveShadows)) {
            meshComp.setReceiveShadows(receiveShadows);
        }
        
        if (ImGui::Button("Load Mesh")) {
            // TODO: Implement mesh loading dialog
        }
        
        if (ImGui::Button("Create Material")) {
            // TODO: Implement material creation
        }
    }
}

void EditorUI::renderCameraComponent(CameraComponent& cameraComp) {
    if (ImGui::CollapsingHeader("Camera Component")) {
        // Projection type
        const char* projectionTypes[] = { "Perspective", "Orthographic" };
        int currentProjection = (int)cameraComp.getProjectionType();
        if (ImGui::Combo("Projection", &currentProjection, projectionTypes, 2)) {
            cameraComp.setProjectionType((ProjectionType)currentProjection);
        }
        
        if (cameraComp.getProjectionType() == ProjectionType::Perspective) {
            float fov = cameraComp.getFOV();
            if (ImGui::SliderFloat("Field of View", &fov, 1.0f, 179.0f)) {
                cameraComp.setFOV(fov);
            }
        } else {
            float size = cameraComp.getOrthographicSize();
            if (ImGui::DragFloat("Orthographic Size", &size, 0.1f, 0.1f)) {
                cameraComp.setOrthographicSize(size);
            }
        }
        
        float nearPlane = cameraComp.getNearPlane();
        if (ImGui::DragFloat("Near Plane", &nearPlane, 0.01f, 0.001f, 100.0f)) {
            cameraComp.setNearPlane(nearPlane);
        }
        
        float farPlane = cameraComp.getFarPlane();
        if (ImGui::DragFloat("Far Plane", &farPlane, 1.0f, nearPlane + 0.1f, 10000.0f)) {
            cameraComp.setFarPlane(farPlane);
        }
    }
}

void EditorUI::renderLightComponent(LightComponent& lightComp) {
    if (ImGui::CollapsingHeader("Light Component")) {
        // Light type
        const char* lightTypes[] = { "Directional", "Point", "Spot" };
        int currentType = (int)lightComp.getType();
        if (ImGui::Combo("Type", &currentType, lightTypes, 3)) {
            lightComp.setType((LightType)currentType);
        }
        
        // Color
        glm::vec3 color = lightComp.getColor();
        if (ImGui::ColorEdit3("Color", glm::value_ptr(color))) {
            lightComp.setColor(color);
        }
        
        // Intensity
        float intensity = lightComp.getIntensity();
        if (ImGui::DragFloat("Intensity", &intensity, 0.1f, 0.0f, 100.0f)) {
            lightComp.setIntensity(intensity);
        }
        
        // Type-specific properties
        if (lightComp.getType() == LightType::Point || lightComp.getType() == LightType::Spot) {
            float range = lightComp.getRange();
            if (ImGui::DragFloat("Range", &range, 0.1f, 0.1f, 1000.0f)) {
                lightComp.setRange(range);
            }
        }
        
        if (lightComp.getType() == LightType::Spot) {
            float spotAngle = lightComp.getSpotAngle();
            if (ImGui::SliderFloat("Spot Angle", &spotAngle, 1.0f, 179.0f)) {
                lightComp.setSpotAngle(spotAngle);
            }
            
            float softness = lightComp.getSpotSoftness();
            if (ImGui::SliderFloat("Softness", &softness, 0.0f, 1.0f)) {
                lightComp.setSpotSoftness(softness);
            }
        }
        
        // Shadow properties
        bool castShadows = lightComp.getCastShadows();
        if (ImGui::Checkbox("Cast Shadows", &castShadows)) {
            lightComp.setCastShadows(castShadows);
        }
        
        if (castShadows) {
            float shadowBias = lightComp.getShadowBias();
            if (ImGui::DragFloat("Shadow Bias", &shadowBias, 0.0001f, 0.0f, 0.1f, "%.4f")) {
                lightComp.setShadowBias(shadowBias);
            }
            
            uint32_t shadowRes = lightComp.getShadowResolution();
            int shadowResInt = (int)shadowRes;
            if (ImGui::SliderInt("Shadow Resolution", &shadowResInt, 256, 4096)) {
                lightComp.setShadowResolution((uint32_t)shadowResInt);
            }
        }
    }
}

void EditorUI::renderEntityCreationDialog() {
    // Handle entity deletion
    if (m_entityToDelete) {
        if (m_selectedEntity == m_entityToDelete) {
            m_selectedEntity = nullptr;
        }
        // Scene will handle the actual deletion
        m_entityToDelete = nullptr;
    }
}

void EditorUI::handleViewportInput() {
    // TODO: Implement camera controls, gizmos, etc.
    // This would handle mouse input for rotating the camera,
    // moving objects, etc.
}

// Scene operations
void EditorUI::newScene(Scene& scene) {
    // Clear the current scene
    scene.clearEntities();
    scene.setName("New Scene");
    m_selectedEntity = nullptr;
}

void EditorUI::openScene(Scene& scene) {
    // TODO: Implement file dialog for opening scenes
    // For now, just a placeholder
}

void EditorUI::saveScene(Scene& scene) {
    // TODO: Implement scene saving
    // scene.save("current_scene.json");
}

void EditorUI::saveSceneAs(Scene& scene) {
    // TODO: Implement file dialog for saving scenes
}

// Entity operations
std::shared_ptr<Entity> EditorUI::createEntity(Scene& scene, const std::string& name) {
    auto entity = scene.createEntity(name);
    m_selectedEntity = entity.get();
    return entity;
}

void EditorUI::deleteSelectedEntity(Scene& scene) {
    if (m_selectedEntity) {
        scene.deleteEntity(m_selectedEntity);
        m_selectedEntity = nullptr;
    }
}

std::shared_ptr<Entity> EditorUI::createPrimitive(Scene& scene, PrimitiveType type) {
    std::string name;
    std::shared_ptr<VulkanMesh> mesh;
    
    switch (type) {
        case PrimitiveType::Cube: 
            name = "Cube";
            mesh = PrimitiveMeshGenerator::createCube(m_vulkanContext);
            break;
        case PrimitiveType::Sphere: 
            name = "Sphere";
            mesh = PrimitiveMeshGenerator::createSphere(m_vulkanContext);
            break;
        case PrimitiveType::Plane: 
            name = "Plane";
            mesh = PrimitiveMeshGenerator::createPlane(m_vulkanContext);
            break;
    }
    
    auto entity = createEntity(scene, name);
    auto meshComp = entity->addComponent<MeshComponent>();
    meshComp->setMesh(mesh);
    
    return entity;
}

std::shared_ptr<Entity> EditorUI::createLight(Scene& scene, LightType type) {
    std::string name;
    switch (type) {
        case LightType::Directional: name = "Directional Light"; break;
        case LightType::Point: name = "Point Light"; break;
        case LightType::Spot: name = "Spot Light"; break;
    }
    
    auto entity = createEntity(scene, name);
    auto lightComp = entity->addComponent<LightComponent>();
    lightComp->setType(type);
    
    return entity;
}

std::shared_ptr<Entity> EditorUI::createCamera(Scene& scene) {
    auto entity = createEntity(scene, "Camera");
    auto cameraComp = entity->addComponent<CameraComponent>();
    
    return entity;
}

void EditorUI::renderSettingsWindow(Scene& scene) {
    ImGui::Begin("Settings", &m_showSettings);
    
    if (ImGui::CollapsingHeader("Camera Controls", ImGuiTreeNodeFlags_DefaultOpen)) {
        // Find the active camera and its controller
        auto activeCamera = scene.getActiveCamera();
        if (activeCamera && activeCamera->getEntity()) {
            auto cameraController = activeCamera->getEntity()->getComponent<CameraController>();
            if (cameraController) {
                renderCameraController(*cameraController);
            } else {
                ImGui::TextColored(ImVec4(1, 1, 0, 1), "No camera controller found");
                if (ImGui::Button("Add Camera Controller")) {
                    auto controller = activeCamera->getEntity()->addComponent<CameraController>();
                    controller->setTargetCameraComponent(activeCamera);
                }
            }
        } else {
            ImGui::TextColored(ImVec4(1, 0, 0, 1), "No active camera found");
        }
    }
    
    ImGui::End();
}

void EditorUI::renderCameraController(CameraController& cameraController) {
    ImGui::Text("Camera Movement Settings");
    
    float movementSpeed = cameraController.getMovementSpeed();
    if (ImGui::SliderFloat("Movement Speed", &movementSpeed, 0.1f, 20.0f, "%.1f")) {
        cameraController.setMovementSpeed(movementSpeed);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset##MovementSpeed")) {
        cameraController.setMovementSpeed(1.5f);
    }
    
    float mouseSensitivity = cameraController.getMouseSensitivity();
    if (ImGui::SliderFloat("Mouse Sensitivity", &mouseSensitivity, 0.01f, 1.0f, "%.3f")) {
        cameraController.setMouseSensitivity(mouseSensitivity);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset##MouseSensitivity")) {
        cameraController.setMouseSensitivity(0.05f);
    }
    
    ImGui::Separator();
    ImGui::Text("Controls:");
    ImGui::BulletText("WASD - Move camera");
    ImGui::BulletText("Q/E - Move up/down");
    ImGui::BulletText("Right mouse button - Enable mouse look");
    ImGui::BulletText("ESC - Release mouse cursor");
}

} // namespace Kanae