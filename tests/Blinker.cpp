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
    constexpr int size = 64, center = 32 * size + 32;
    std::vector<uint8_t> horizontal(size * size), vertical(size * size), actual(size * size);
    for (int i = -1; i <= 1; ++i) {
        horizontal[center + i] = 1;
        vertical[center + i * size] = 1;
    }
    GOLPass pass(ctx, size, horizontal);
    for (int generation = 1; generation <= 2; ++generation) {
        ctx.submitAndWait([&](auto& cmd) { pass.record(cmd); });
        pass.submitted();
        vkc::readBufferSync(ctx, pass.board(), actual);
        if (actual != (generation == 1 ? vertical : horizontal)) {
            std::println(stderr, "Generation {} mismatch", generation);
            return 1;
        }
    }
    std::println("Blinker passed");
}
