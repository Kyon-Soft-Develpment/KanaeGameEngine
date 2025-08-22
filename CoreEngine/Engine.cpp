#include "Engine.h"
#include "Graphics/VulkanContext.h"
#include "Scene/Scene.h"
#include "Scene/Components/CameraComponent.h"
#include "Scene/Components/CameraController.h"
#include "Scene/Components/LightComponent.h"
#include "Scene/Components/MeshComponent.h"
#include "Graphics/Material.h"
#include "Renderer/VulkanRenderer.h"
#include "UI/EditorUI.h"
#include "Resource/VulkanResourceManager.h"
#include "Input/Input.h"
#include <iostream>

namespace Kanae {

void Engine::initialize(const std::string& projectName) {
    vulkanContext = std::make_shared<VulkanContext>();
    vulkanContext->initialize(projectName);

    scene = std::make_shared<Scene>();
    renderer = std::make_shared<VulkanRenderer>();
    editorUI = std::make_shared<EditorUI>();
    resourceManager = std::make_shared<VulkanResourceManager>();

    renderer->Initialize(vulkanContext);
    editorUI->Initialize(vulkanContext);
    static_cast<VulkanResourceManager*>(resourceManager.get())->Initialize(vulkanContext);
    
    // Initialize input system
    Input::initialize(vulkanContext->getWindow());
}

void Engine::run() {
    while (!vulkanContext->shouldClose()) {
        vulkanContext->pollEvents();
        
        // Update input
        Input::update();
        
        // Update scene
        scene->update(0.016f); // ~60 FPS
        
        if (vulkanContext->beginFrame()) {
            vulkanContext->beginRenderPass();
            
            // Render scene content  
            renderer->Render(*scene);
            
            vulkanContext->endRenderPass();
            
            // Render UI on top
            editorUI->Render(*scene);
            
            vulkanContext->endFrame();
        }
    }
}

void Engine::cleanup() {
    resourceManager->Cleanup();
    editorUI->Cleanup();
    renderer->Cleanup();
    vulkanContext->cleanup();
}

void Engine::setVulkanContext(std::shared_ptr<VulkanContext> context) {
    vulkanContext = context;
}

void Engine::initializeComponents() {
    scene = std::make_shared<Scene>();
    renderer = std::make_shared<VulkanRenderer>();
    editorUI = std::make_shared<EditorUI>();
    resourceManager = std::make_shared<VulkanResourceManager>();

    renderer->Initialize(vulkanContext);
    editorUI->Initialize(vulkanContext);
    static_cast<VulkanResourceManager*>(resourceManager.get())->Initialize(vulkanContext);
    
    // Initialize input system if not already done
    if (!vulkanContext->getWindow()) {
        throw std::runtime_error("Window not available for input initialization");
    }
    Input::initialize(vulkanContext->getWindow());
    
    // Set up default scene content
    setupDefaultScene();
}

void Engine::setupDefaultScene() {
    // Create main camera
    auto cameraEntity = scene->createEntity("MainCamera");
    auto* camera = cameraEntity->addComponent<CameraComponent>();
    camera->setFOV(60.0f);
    camera->setNearPlane(0.1f);
    camera->setFarPlane(1000.0f);
    camera->setAspectRatio(1920.0f / 1080.0f);
    cameraEntity->getTransform().setPosition(glm::vec3(0.0f, 0.0f, -2.0f));
    cameraEntity->getTransform().setRotation(glm::vec3(0.0f, 0.0f, 0.0f));
    scene->setActiveCamera(camera);
    
    // Add camera controller for movement
    auto* cameraController = cameraEntity->addComponent<CameraController>();
    cameraController->setTargetCameraComponent(camera);
    cameraController->setMovementSpeed(1.5f);  // Slower default speed
    cameraController->setMouseSensitivity(0.05f);  // Lower sensitivity

    // Create directional light
    auto sunLight = scene->createEntity("Sun");
    auto* light = sunLight->addComponent<LightComponent>();
    light->setType(LightType::Directional);
    light->setColor(glm::vec3(1.0f, 0.95f, 0.8f));
    light->setIntensity(2.0f);
    sunLight->getTransform().setRotation(glm::vec3(45.0f, -45.0f, 0.0f));

    // Create a test cube
    auto cube = scene->createEntity("TestCube");
    auto* cubeMesh = cube->addComponent<MeshComponent>();
    cubeMesh->setMesh(resourceManager->createCubeMesh(1.0f));
    auto cubeMaterial = std::make_shared<Material>();
    cubeMaterial->setAlbedo(glm::vec3(0.2f, 1.0f, 0.2f));
    cubeMaterial->setMetallic(0.0f);
    cubeMaterial->setRoughness(0.8f);
    cubeMesh->setMaterial(cubeMaterial);
    cube->getTransform().setPosition(glm::vec3(0.0f, 0.0f, 0.0f));
    
    std::cout << "Default scene setup complete with camera and cube" << std::endl;
}

} // namespace Kanae 