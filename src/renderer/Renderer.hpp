#ifndef RENDERER_HPP
#define RENDERER_HPP

#include "../RateCounter.hpp"
#include "core/BindingLayout.hpp"
#include "core/Buffer.hpp"
#include "presentation/Presenter.hpp"

class GOLPass;
struct DisplayState;
struct Gui;
struct ImDrawData;

class Renderer {
public:
    Renderer(
        const DisplayState& display,
        const vkc::VulkanContext& context,
        vkc::Presenter& presenter,
        Gui& imgui,
        const GOLPass& gol
    );
    // Update only after all draws using the previous boards have completed.
    void bindBoards(const GOLPass& gol);
    vkc::DrawResult tryDraw(const GOLPass& gol);
    double framesPerSecond() const {
        return frameRate.perSecond();
    }
    void resetFrameRate() {
        frameRate.reset();
    }

private:
    void setColorFormat(vk::Format format);
    void record(const vkc::PresentFrame& frame, ImDrawData* ui, const GOLPass& gol);
    const DisplayState& display;
    const vkc::VulkanContext& context;
    vkc::Presenter& presenter;
    Gui& imgui;
    RateCounter frameRate;
    vkc::BindingLayout displayLayout;
    vk::raii::DescriptorSet displaySets[2];
    vkc::Buffer quadVertexBuffer;
    vk::raii::PipelineLayout pipelineLayout{nullptr};
    vk::raii::Pipeline renderPipeline{nullptr};
    vk::Format colorFormat = vk::Format::eUndefined;
};

#endif // RENDERER_HPP
