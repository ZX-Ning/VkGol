#pragma once
#include "GOLPass.hpp"
#include "presentation/Presenter.hpp"

struct AppState;
struct ImguiApp;
struct ImDrawData;

class RenderApp {
public:
    RenderApp(AppState& state,
              const vkc::VulkanContext& context,
              vkc::Presenter& presenter,
              ImguiApp& imgui);
    void drawFrame();

private:
    void resetGOL(uint32_t size);
    void setColorFormat(vk::Format format);
    void record(const vkc::PresentFrame& frame, ImDrawData* ui);
    AppState& state;
    const vkc::VulkanContext& context;
    vkc::Presenter& presenter;
    ImguiApp& imgui;
    std::unique_ptr<GOLPass> golPass;
    vkc::Buffer quadVertexBuffer;
    vk::raii::DescriptorSetLayout textureSetLayout{nullptr};
    vk::raii::DescriptorSet textureSet{nullptr};
    vk::raii::PipelineLayout pipelineLayout{nullptr};
    vk::raii::Pipeline renderPipeline{nullptr};
    vk::Format colorFormat = vk::Format::eUndefined;
};
