#pragma once

#include "Renderer.h"

namespace Kanae {

class VulkanRenderer : public Renderer {
public:
    VulkanRenderer() = default;
    virtual ~VulkanRenderer() = default;

    void Initialize(std::shared_ptr<VulkanContext> vulkanContext) override;
    void Render(const Scene& scene) override;
    void Cleanup() override;

private:
    void setupRenderPass();
    void setupGraphicsPipeline();
    void setupFramebuffers();
    void setupCommandBuffers();
    
    bool isInitialized = false;
};

} // namespace Kanae