#include "Renderer.hpp"

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <vulkan/vulkan_raii.hpp>

#include "../States.hpp"
#include "../Consts.hpp"
#include "../Gui.hpp"
#include "GOLPass.hpp"
#include "Quad.hpp"
#include "core/RenderPipeline.hpp"
#include "core/Transfer.hpp"

namespace {

using Stage = vk::PipelineStageFlagBits2;
using Access = vk::AccessFlagBits2;
constexpr vkc::DescriptorBinding displayBindings[] = {
    {0, vk::DescriptorType::eStorageBuffer, vk::ShaderStageFlagBits::eFragment}
};

void beforeDraw(vk::raii::CommandBuffer& cmd) {
    const vk::MemoryBarrier2 dependency{
        .srcStageMask = Stage::eComputeShader,
        .srcAccessMask = Access::eShaderWrite,
        .dstStageMask = Stage::eFragmentShader,
        .dstAccessMask = Access::eShaderRead,
    };
    cmd.pipelineBarrier2(vk::DependencyInfo{}.setMemoryBarriers(dependency));
}

void afterDraw(vk::raii::CommandBuffer& cmd) {
    // Finish fragment reads before a later dispatch reuses either buffer.
    const vk::MemoryBarrier2 dependency{
        .srcStageMask = Stage::eFragmentShader,
        .dstStageMask = Stage::eComputeShader,
    };
    cmd.pipelineBarrier2(vk::DependencyInfo{}.setMemoryBarriers(dependency));
}

struct DisplayParams {
    glm::mat4 transform;
    uint32_t width;
    uint32_t height;
};
static_assert(offsetof(DisplayParams, width) == 64 && sizeof(DisplayParams) == 72);
constexpr auto displayStages =
    vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment;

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
    Gui& imgui,
    const GOLPass& gol
)
    : state(state),
      context(context),
      presenter(presenter),
      imgui(imgui),
      displayLayout(context.device(), displayBindings),
      displaySets{
          displayLayout.allocate(*context.descriptorPool()),
          displayLayout.allocate(*context.descriptorPool())
      },
      quadVertexBuffer(context.createBuffer(
          {getVectorSize(fullScreenQuadVertices),
           vk::BufferUsageFlagBits::eVertexBuffer |
               vk::BufferUsageFlagBits::eTransferDst}
      )) {
    vkc::uploadBufferSync(
        context, quadVertexBuffer, asRawBytes(fullScreenQuadVertices)
    );
    bindBoards(gol);
    const auto boardLayout = displayLayout.handle();
    const vk::PushConstantRange displayRange{displayStages, 0, sizeof(DisplayParams)};
    pipelineLayout = context.device().createPipelineLayout(
        vk::PipelineLayoutCreateInfo{}
            .setSetLayouts(boardLayout)
            .setPushConstantRanges(displayRange)
    );
    setColorFormat(presenter.colorFormat());
}

void Renderer::bindBoards(const GOLPass& gol) {
    for (unsigned i = 0; i < 2; ++i) {
        const vkc::BufferBinding binding{0, gol.board(i)};
        displayLayout.updateBufferBindings(*displaySets[i], {&binding, 1});
    }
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

void Renderer::record(const vkc::PresentFrame& frame, ImDrawData* ui, const GOLPass& gol) {
    auto& cmd = frame.cmd;
    const auto extent = frame.extent;
    const vk::RenderingAttachmentInfo colorAttachment{
        .imageView = frame.colorView,
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue = {.color = {state.clearColor.srgbToLinear()}}
    };
    beforeDraw(cmd);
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
        vk::PipelineBindPoint::eGraphics, *pipelineLayout, 0, {*displaySets[gol.currentIndex()]}, {}
    );

    const auto board = gol.extent();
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
    afterDraw(cmd);
}

vkc::DrawResult Renderer::tryDraw(const GOLPass& gol) {
    const auto result = presenter.tryDraw([&](const vkc::PresentFrame& frame) {
        setColorFormat(frame.colorFormat);
        imgui.setColorFormat(frame.colorFormat);
        auto* ui = imgui.drawImgui(state, gol.extent(), frameRate.perSecond());
        record(frame, ui, gol);
    });
    frameRate.update(result == vkc::DrawResult::Submitted);
    return result;
}
