#include <print>

#include "../src/renderer/GOLPass.hpp"
#include "core/Transfer.hpp"

int main() {
    vkc::ContextDesc desc;
    desc.validation = true;
    desc.device.queueFlags = vk::QueueFlagBits::eGraphics | vk::QueueFlagBits::eCompute;
    desc.device.requiredCapabilities = {vkc::DeviceCapability::Synchronization,
                                        vkc::DeviceCapability::Int8Storage};
    vkc::VulkanContext ctx(desc);
    constexpr vk::Extent2D boards[] = {
        {64, 64}, {128, 64}, {64, 128}, {100, 75}, {17, 31}, {3, 3}
    };
    for (const auto board : boards) {
        const auto [width, height] = board;
        const size_t count = size_t(width) * height;
        std::vector<uint8_t> horizontal(count), vertical(count), actual(count);
        // Touch both edges of the last workgroup, including partial groups.
        const size_t center = (height - 2) * width + width - 2;
        horizontal[center - 1] = horizontal[center] = horizontal[center + 1] = 1;
        vertical[center - width] = vertical[center] = vertical[center + width] = 1;
        GOLPass pass(ctx, board, horizontal);
        for (int generation = 1; generation <= 2; ++generation) {
            ctx.submitAndWait([&](auto& cmd) { pass.record(cmd); });
            pass.submitted();
            vkc::readBufferSync(ctx, pass.board(), actual);
            if (actual != (generation == 1 ? vertical : horizontal)) {
                std::println(stderr, "{}x{} generation {} mismatch", width, height, generation);
                return 1;
            }
        }
        std::println("Blinker passed for {}x{}", width, height);
    }
}
