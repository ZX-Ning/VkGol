#ifndef GOLPASS_HPP
#define GOLPASS_HPP

#include "core/BindingLayout.hpp"
#include "core/Texture.hpp"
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
        initialized = true;
    }
    const vkc::Buffer& board() const {
        return buffers[current];
    }
    const vkc::Texture& getTexture() const {
        return texture;
    }

private:
    vk::Extent2D boardExtent;
    unsigned current = 0;
    bool initialized = false;
    vkc::Buffer buffers[2];
    vkc::Texture texture;
    vkc::BindingLayout layout;
    vk::raii::DescriptorSet sets[2];
    vk::raii::PipelineLayout pipelineLayout{nullptr};
    vk::raii::Pipeline pipeline{nullptr};
};

#endif // GOLPASS_HPP
