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
    {1, vk::DescriptorType::eStorageBuffer, compute | vk::ShaderStageFlagBits::eFragment}
};

vkc::Buffer makeBoard(const vkc::VulkanContext& ctx, vk::Extent2D extent) {
    return ctx.createBuffer(
        {size_t(extent.width) * extent.height,
         Usage::eStorageBuffer | Usage::eTransferSrc | Usage::eTransferDst}
    );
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
    // Both presenter slots share the boards. Finish earlier reads before reuse.
    constexpr auto rw = Access::eShaderRead | Access::eShaderWrite;
    barrier(
        cmd,
        {.srcStageMask = Stage::eComputeShader | Stage::eFragmentShader |
                         Stage::eTransfer,
         .srcAccessMask = rw | Access::eTransferRead | Access::eTransferWrite,
         .dstStageMask = Stage::eComputeShader,
         .dstAccessMask = rw}
    );
    cmd.bindPipeline(vk::PipelineBindPoint::eCompute, *pipeline);
    cmd.bindDescriptorSets(
        vk::PipelineBindPoint::eCompute,
        *pipelineLayout,
        0,
        {boardSet()},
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
         .dstStageMask = Stage::eFragmentShader,
         .dstAccessMask = Access::eShaderRead}
    );
}
