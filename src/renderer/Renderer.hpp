#ifndef RENDERER_HPP
#define RENDERER_HPP

#include "GOLPass.hpp"
#include "presentation/Presenter.hpp"

struct States;
struct Gui;
struct ImDrawData;

class Renderer {
public:
    Renderer(
        States& state,
        const vkc::VulkanContext& context,
        vkc::Presenter& presenter,
        Gui& imgui
    );
    void drawFrame();

private:
    void resetGOL(uint32_t size);
    void setColorFormat(vk::Format format);
    void record(const vkc::PresentFrame& frame, ImDrawData* ui);
    States& state;
    const vkc::VulkanContext& context;
    vkc::Presenter& presenter;
    Gui& imgui;
    std::unique_ptr<GOLPass> golPass;
    vkc::Buffer quadVertexBuffer;
    vk::raii::DescriptorSetLayout textureSetLayout{nullptr};
    vk::raii::DescriptorSet textureSet{nullptr};
    vk::raii::PipelineLayout pipelineLayout{nullptr};
    vk::raii::Pipeline renderPipeline{nullptr};
    vk::Format colorFormat = vk::Format::eUndefined;
};

#endif // RENDERER_HPP
