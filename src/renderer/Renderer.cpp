#include "Renderer.hpp"

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <random>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

#include "../States.hpp"
#include "../Consts.hpp"
#include "../Gui.hpp"
#include "GOLPass.hpp"
#include "Quad.hpp"
#include "core/RenderPipeline.hpp"
#include "core/Transfer.hpp"

namespace {

struct DisplayParams {
    glm::mat4 transform;
    uint32_t width;
    uint32_t height;
};
static_assert(offsetof(DisplayParams, width) == 64 && sizeof(DisplayParams) == 72);
constexpr auto displayStages =
    vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment;

std::mt19937& randomGenerator() {
    static std::random_device rd;
    static std::mt19937 generator(rd());
    return generator;
}

vk::Viewport makeViewport(vk::Extent2D extent) {
    return {
        0.0f,
        static_cast<float>(extent.height),
        static_cast<float>(extent.width),
        -static_cast<float>(extent.height),
        0.0f,
        1.0f
    };
}

}  // namespace

Renderer::Renderer(
    States& state,
    const vkc::VulkanContext& context,
    vkc::Presenter& presenter,
    Gui& imgui
)
    : state(state),
      context(context),
      presenter(presenter),
      imgui(imgui),
      quadVertexBuffer(context.createBuffer(
          {getVectorSize(fullScreenQuadVertices),
           vk::BufferUsageFlagBits::eVertexBuffer |
               vk::BufferUsageFlagBits::eTransferDst}
      )) {
    vkc::uploadBufferSync(
        context, quadVertexBuffer, asRawBytes(fullScreenQuadVertices)
    );
    resetGOL();
    const auto boardLayout = golPass->boardLayout();
    const vk::PushConstantRange displayRange{displayStages, 0, sizeof(DisplayParams)};
    pipelineLayout = context.device().createPipelineLayout(
        vk::PipelineLayoutCreateInfo{}
            .setSetLayouts(boardLayout)
            .setPushConstantRanges(displayRange)
    );
    setColorFormat(presenter.colorFormat());
}

void Renderer::setColorFormat(vk::Format format) {
    if (colorFormat == format) {
        return;
    }
    const auto code = vkc::decodeSpirv(readFile(Consts::SHADER_SPV_PATH));
    const auto binding = SimpleVertex::bindingDescription();
    const auto attributes = SimpleVertex::attributeDescriptions();
    const vkc::ColorTargetDesc target{format};
    renderPipeline = vkc::createGraphicsPipeline(
        context.device(),
        {
            .layout = *pipelineLayout,
            .vertex = {code, "vertMain", {}},
            .fragment = {code, "fragMain", {}},
            .vertexBindings = {&binding, 1},
            .vertexAttributes = attributes,
            .colorTargets = {&target, 1},
        }
    );
    colorFormat = format;
}

void Renderer::resetGOL() {
    const vk::Extent2D board{
        static_cast<uint32_t>(state.golSize.x),
        static_cast<uint32_t>(state.golSize.y)
    };
    std::bernoulli_distribution aliveDistribution(0.1);
    std::vector<uint8_t> initialData(size_t(board.width) * board.height);
    for (uint8_t& cell : initialData) {
        cell = aliveDistribution(randomGenerator()) ? 1 : 0;
    }
    if (golPass && golPass->extent() != board) {
        state.camera.reset();
    }
    golPass = std::make_unique<GOLPass>(context, board, initialData);
}

void Renderer::record(const vkc::PresentFrame& frame, ImDrawData* ui) {
    auto& cmd = frame.cmd;
    const auto extent = frame.extent;
    const vk::RenderingAttachmentInfo colorAttachment{
        .imageView = frame.colorView,
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue = {.color = {state.clearColor.srgbToLinear()}}
    };
    cmd.beginRendering(
        vk::RenderingInfo{
            .renderArea = {.offset = {0, 0}, .extent = extent},
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &colorAttachment
        }
    );

    cmd.setViewport(0, makeViewport(extent));
    cmd.setScissor(0, vk::Rect2D{{0, 0}, extent});
    cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, *renderPipeline);
    cmd.bindVertexBuffers(0, quadVertexBuffer.handle(), {0});
    cmd.bindDescriptorSets(
        vk::PipelineBindPoint::eGraphics, *pipelineLayout, 0, {golPass->boardSet()}, {}
    );

    const auto board = golPass->extent();
    // shader.slang is compiled with -matrix-layout-row-major.
    const glm::mat4 transform = glm::transpose(state.camera.transform(
        {extent.width, extent.height}, {board.width, board.height}
    ));
    const DisplayParams params{transform, board.width, board.height};
    cmd.pushConstants(
        *pipelineLayout, displayStages, 0,
        vk::ArrayProxy<const DisplayParams>{1, &params}
    );
    cmd.draw(static_cast<uint32_t>(fullScreenQuadVertices.size()), 1, 0, 0);

    imgui.renderVk(ui, cmd);
    cmd.endRendering();
}

void Renderer::drawFrame() {
    auto* ui = imgui.drawImgui(state, golPass->extent());
    if (state.resetGOLRequested) {
        context.device().waitIdle();
        resetGOL();
        state.resetGOLRequested = false;
    }
    bool recorded = false;
    presenter.draw([&](const vkc::PresentFrame& frame) {
        setColorFormat(frame.colorFormat);
        imgui.setColorFormat(frame.colorFormat);
        golPass->record(frame.cmd);
        record(frame, ui);
        recorded = true;
    });
    if (recorded) {
        golPass->submitted();
    }
}
