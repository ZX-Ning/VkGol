#include "RenderApp.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <glm/glm.hpp>
#include <random>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

#include "../AppState.hpp"
#include "../Consts.hpp"
#include "../ImguiApp.hpp"
#include "GOLPass.hpp"
#include "Quad.hpp"
#include "core/RenderPipeline.hpp"
#include "core/Transfer.hpp"

namespace {

constexpr float QUAD_EXTENT_RATIO = 0.95f;

std::mt19937& randomGenerator() {
    static std::random_device rd;
    static std::mt19937 generator(rd());
    return generator;
}

vk::Viewport makeViewport(vk::Extent2D extent) {
    return {0.0f,
            static_cast<float>(extent.height),
            static_cast<float>(extent.width),
            -static_cast<float>(extent.height),
            0.0f,
            1.0f};
}

glm::mat4 makeSquareTransform(vk::Extent2D extent) {
    const float width = static_cast<float>(extent.width);
    const float height = static_cast<float>(extent.height);
    const float side = QUAD_EXTENT_RATIO * std::min(width, height);

    glm::mat4 transform{1.0f};
    transform[0][0] = side / width;
    transform[1][1] = side / height;
    return transform;
}

}  // namespace

RenderApp::RenderApp(AppState& state,
                     const vkc::VulkanContext& context,
                     vkc::Presenter& presenter,
                     ImguiApp& imgui)
    : state(state),
      context(context),
      presenter(presenter),
      imgui(imgui),
      quadVertexBuffer(context.createBuffer(
          {getVectorSize(fullScreenQuadVertices),
           vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst})) {
    vkc::uploadBufferSync(context, quadVertexBuffer, asRawBytes(fullScreenQuadVertices));
    const vk::DescriptorSetLayoutBinding textureBinding{
        .binding = 0,
        .descriptorType = vk::DescriptorType::eCombinedImageSampler,
        .descriptorCount = 1,
        .stageFlags = vk::ShaderStageFlagBits::eFragment};
    textureSetLayout = context.device().createDescriptorSetLayout(
        vk::DescriptorSetLayoutCreateInfo{}.setBindings(textureBinding));

    const vk::PushConstantRange transformRange{
        .stageFlags = vk::ShaderStageFlagBits::eVertex, .offset = 0, .size = sizeof(glm::mat4)};
    pipelineLayout =
        context.device().createPipelineLayout(vk::PipelineLayoutCreateInfo{}
                                                  .setSetLayouts({*textureSetLayout})
                                                  .setPushConstantRanges(transformRange));

    auto sets = context.device().allocateDescriptorSets({
        .descriptorPool = *context.descriptorPool(),
        .descriptorSetCount = 1,
        .pSetLayouts = &*textureSetLayout,
    });
    textureSet = std::move(sets[0]);

    setColorFormat(presenter.colorFormat());
    resetGOL(state.golSize);
}

void RenderApp::setColorFormat(vk::Format format) {
    if (colorFormat == format) {
        return;
    }
    const auto code = vkc::decodeSpirv(readFile(Consts::SHADER_SPV_PATH));
    const auto binding = SimpleVertex::bindingDescription();
    const auto attributes = SimpleVertex::attributeDescriptions();
    const vkc::ColorTargetDesc target{format};
    renderPipeline = vkc::createGraphicsPipeline(context.device(),
                                                 {.layout = *pipelineLayout,
                                                  .vertex = {code, "vertMain", {}},
                                                  .fragment = {code, "fragMain", {}},
                                                  .vertexBindings = {&binding, 1},
                                                  .vertexAttributes = attributes,
                                                  .colorTargets = {&target, 1}});
    colorFormat = format;
}

void RenderApp::resetGOL(uint32_t golSize) {
    std::bernoulli_distribution aliveDistribution(0.1);
    std::vector<uint8_t> initialData(static_cast<size_t>(golSize) * golSize);
    for (uint8_t& cell : initialData) {
        cell = aliveDistribution(randomGenerator()) ? 1 : 0;
    }
    golPass = std::make_unique<GOLPass>(context, golSize, initialData);
    const auto& golTexture = golPass->getTexture();
    const vk::DescriptorImageInfo imageInfo{
        .sampler = *golTexture.sampler(),
        .imageView = *golTexture.view(),
        .imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal};
    context.device().updateDescriptorSets(
        {vk::WriteDescriptorSet{.dstSet = *textureSet,
                                .dstBinding = 0,
                                .dstArrayElement = 0,
                                .descriptorCount = 1,
                                .descriptorType = vk::DescriptorType::eCombinedImageSampler,
                                .pImageInfo = &imageInfo}},
        {});
}

void RenderApp::record(const vkc::PresentFrame& frame, ImDrawData* ui) {
    auto& cmd = frame.cmd;
    const auto extent = frame.extent;
    const vk::RenderingAttachmentInfo colorAttachment{
        .imageView = frame.colorView,
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue = {.color = {state.clearColor.srgbToLinear()}}};
    cmd.beginRendering(vk::RenderingInfo{.renderArea = {.offset = {0, 0}, .extent = extent},
                                         .layerCount = 1,
                                         .colorAttachmentCount = 1,
                                         .pColorAttachments = &colorAttachment});

    cmd.setViewport(0, makeViewport(extent));
    cmd.setScissor(0, vk::Rect2D{{0, 0}, extent});
    cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, *renderPipeline);
    cmd.bindVertexBuffers(0, quadVertexBuffer.handle(), {0});
    cmd.bindDescriptorSets(
        vk::PipelineBindPoint::eGraphics, *pipelineLayout, 0, {*textureSet}, {});

    const glm::mat4 transform = makeSquareTransform(extent);
    cmd.pushConstants(*pipelineLayout,
                      vk::ShaderStageFlagBits::eVertex,
                      0,
                      vk::ArrayProxy<const glm::mat4>{1, &transform});
    cmd.draw(static_cast<uint32_t>(fullScreenQuadVertices.size()), 1, 0, 0);

    imgui.renderVk(ui, cmd);
    cmd.endRendering();
}

void RenderApp::drawFrame() {
    auto* ui = imgui.drawImgui(state);
    if (state.resetGOLRequested) {
        context.device().waitIdle();
        resetGOL(state.golSize);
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
