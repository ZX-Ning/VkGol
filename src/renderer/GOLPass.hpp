#ifndef GOLPASS_HPP
#define GOLPASS_HPP

#include "core/BindingLayout.hpp"
#include "core/Texture.hpp"
#include "core/VulkanContext.hpp"

class GOLPass {
public:
    GOLPass(
        const vkc::VulkanContext& ctx,
        uint32_t size,
        std::span<const uint8_t> initial
    );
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
    uint32_t size;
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
