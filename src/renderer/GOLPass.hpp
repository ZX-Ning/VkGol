#ifndef GOLPASS_HPP
#define GOLPASS_HPP

#include "core/BindingLayout.hpp"
#include "core/Buffer.hpp"
#include "core/VulkanContext.hpp"

class GOLPass {
public:
    GOLPass(
        const vkc::VulkanContext& ctx,
        vk::Extent2D extent,
        std::span<const uint8_t> initial
    );
    vk::Extent2D extent() const {
        return boardExtent;
    }
    void record(vk::raii::CommandBuffer& cmd) const;
    void submitted() {
        current ^= 1;
    }
    const vkc::Buffer& board() const {
        return buffers[current];
    }
    vk::DescriptorSetLayout boardLayout() const {
        return layout.handle();
    }
    // Binding 0 reads the input, binding 1 holds this dispatch's output.
    vk::DescriptorSet boardSet() const {
        return *sets[current];
    }

private:
    vk::Extent2D boardExtent;
    unsigned current = 0;
    vkc::Buffer buffers[2];
    vkc::BindingLayout layout;
    vk::raii::DescriptorSet sets[2];
    vk::raii::PipelineLayout pipelineLayout{nullptr};
    vk::raii::Pipeline pipeline{nullptr};
};

#endif // GOLPASS_HPP
