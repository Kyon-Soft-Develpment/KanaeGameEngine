#include "Engine.h"
#include "Graphics/VulkanContext.h"
#include "Scene/Scene.h"
#include "Renderer/VulkanRenderer.h"
#include "UI/EditorUI.h"
#include "Resource/VulkanResourceManager.h"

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
}

void Engine::run() {
    while (!vulkanContext->shouldClose()) {
        vulkanContext->pollEvents();
        
        if (vulkanContext->beginFrame()) {
            vulkanContext->beginRenderPass();
            
            // Render scene content
            // renderer->Render(*scene); // Let EditorUI handle rendering for now
            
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
}

} // namespace Kanae 