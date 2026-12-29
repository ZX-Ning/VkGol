#include "GOLPass.hpp"

#include "../utils.hpp"
#include "core/RenderPipeline.hpp"
#include "core/Transfer.hpp"

namespace {
using Stage = vk::PipelineStageFlagBits2;
using Access = vk::AccessFlagBits2;
using Usage = vk::BufferUsageFlagBits;
constexpr auto compute = vk::ShaderStageFlagBits::eCompute;
constexpr vkc::DescriptorBinding bindings[] = {
    {0, vk::DescriptorType::eStorageBuffer, compute},
    {1, vk::DescriptorType::eStorageBuffer, compute}
};
constexpr vk::ImageSubresourceRange range{
    vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1
};

vkc::Buffer makeBoard(const vkc::VulkanContext& ctx, vk::Extent2D extent) {
    return ctx.createBuffer(
        {size_t(extent.width) * extent.height,
         Usage::eStorageBuffer | Usage::eTransferSrc | Usage::eTransferDst}
    );
}

vkc::Texture makeTexture(const vkc::VulkanContext& ctx, vk::Extent2D extent) {
    vkc::GpuImage image(
        ctx.allocator(),
        {.format = vk::Format::eR8Unorm,
         .extent = {extent.width, extent.height, 1},
         .usage = vk::ImageUsageFlagBits::eTransferDst |
                  vk::ImageUsageFlagBits::eSampled}
    );
    auto view = vkc::createImageView(
        ctx.device(),
        image,
        {.viewType = vk::ImageViewType::e2D, .subresourceRange = range}
    );
    auto sampler = ctx.device().createSampler(
        {.magFilter = vk::Filter::eNearest, .minFilter = vk::Filter::eNearest}
    );
    return {std::move(image), std::move(view), std::move(sampler)};
}

void barrier(vk::raii::CommandBuffer& cmd, vk::MemoryBarrier2 dependency) {
    cmd.pipelineBarrier2(vk::DependencyInfo{}.setMemoryBarriers(dependency));
}
}  // namespace

GOLPass::GOLPass(
    const vkc::VulkanContext& ctx,
    vk::Extent2D extent,
    std::span<const uint8_t> initial
)
    : boardExtent(extent),
      buffers{makeBoard(ctx, extent), makeBoard(ctx, extent)},
      texture(makeTexture(ctx, extent)),
      layout(ctx.device(), bindings),
      sets{
          layout.allocate(*ctx.descriptorPool()),
          layout.allocate(*ctx.descriptorPool())
      } {
    if (initial.size() != buffers[0].size()) {
        throw std::invalid_argument("Invalid board size");
    }
    vkc::uploadBufferSync(ctx, buffers[0], initial);
    for (unsigned i = 0; i < 2; ++i) {
        const vkc::BufferBinding pair[] = {
            {0, buffers[i]}, {1, buffers[i ^ 1]}
        };
        layout.updateBufferBindings(*sets[i], pair);
    }
    const vk::PushConstantRange shape{compute, 0, 2 * sizeof(uint32_t)};
    const auto handle = layout.handle();
    pipelineLayout = ctx.device().createPipelineLayout(
        vk::PipelineLayoutCreateInfo{}
            .setSetLayouts(handle)
            .setPushConstantRanges(shape)
    );
    auto code = vkc::decodeSpirv(readFile("shaders/gol.spv"));
    pipeline = vkc::createComputePipeline(
        ctx.device(), {*pipelineLayout, {code, "main", {}}}
    );
}

void GOLPass::record(vk::raii::CommandBuffer& cmd) const {
    // Both boards and the sampled image are shared across presenter slots.
    constexpr auto rw = Access::eShaderRead | Access::eShaderWrite;
    barrier(
        cmd,
        {.srcStageMask = Stage::eComputeShader | Stage::eTransfer,
         .srcAccessMask = rw | Access::eTransferRead | Access::eTransferWrite,
         .dstStageMask = Stage::eComputeShader,
         .dstAccessMask = rw}
    );
    cmd.bindPipeline(vk::PipelineBindPoint::eCompute, *pipeline);
    cmd.bindDescriptorSets(
        vk::PipelineBindPoint::eCompute,
        *pipelineLayout,
        0,
        {*sets[current]},
        {}
    );
    const auto [width, height] = boardExtent;
    const uint32_t shape[] = {width, height};
    cmd.pushConstants<uint32_t>(*pipelineLayout, compute, 0, shape);
    cmd.dispatch((width + 15) / 16, (height + 15) / 16, 1);
    barrier(
        cmd,
        {.srcStageMask = Stage::eComputeShader,
         .srcAccessMask = Access::eShaderWrite,
         .dstStageMask = Stage::eTransfer,
         .dstAccessMask = Access::eTransferRead}
    );
    const vkc::ImageAccess sampled{
        vk::ImageLayout::eShaderReadOnlyOptimal,
        Stage::eFragmentShader,
        Access::eShaderSampledRead
    };
    const vkc::ImageAccess dst{
        vk::ImageLayout::eTransferDstOptimal,
        Stage::eTransfer,
        Access::eTransferWrite
    };
    vkc::imageBarrier(
        cmd,
        texture.image(),
        range,
        initialized ? sampled : vkc::ImageAccess{},
        dst
    );
    const vk::BufferImageCopy copy{
        .imageSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1},
        .imageExtent = {width, height, 1}
    };
    cmd.copyBufferToImage(
        buffers[current ^ 1].handle(),
        texture.image().handle(),
        dst.layout,
        copy
    );
    vkc::imageBarrier(cmd, texture.image(), range, dst, sampled);
}
