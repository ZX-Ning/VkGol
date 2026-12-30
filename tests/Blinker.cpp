#include <chrono>
#include <print>
#include <thread>

#include "../src/renderer/Simulation.hpp"
#include "core/Transfer.hpp"

int main() {
    vkc::ContextDesc desc;
    desc.validation = true;
    desc.device.queueFlags = vk::QueueFlagBits::eGraphics | vk::QueueFlagBits::eCompute;
    desc.device.requiredCapabilities = {vkc::DeviceCapability::Synchronization,
                                        vkc::DeviceCapability::Int8Storage};
    vkc::VulkanContext ctx(desc);
    {
        using namespace std::chrono_literals;
        SimulationState state{.maxRate = 10};
        Simulation simulation(ctx, state, {8, 8});
        simulation.resetClock();
        if (simulation.tick()) {
            std::println(stderr, "Unexpected step after clock reset");
            return 1;
        }
        std::this_thread::sleep_for(250ms);
        if (!simulation.tick() || simulation.tick() || simulation.generation() != 1) {
            std::println(stderr, "Expected exactly one step after a stall");
            return 1;
        }
        std::this_thread::sleep_for(100ms);
        if (!simulation.tick() || simulation.generation() != 2) {
            std::println(stderr, "Expected a step after the next interval");
            return 1;
        }
    }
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
        SimulationState state;
        Simulation simulation(ctx, state, board, horizontal);
        state.unlimited = true;
        state.paused = true;
        if (simulation.tick() || simulation.generation() != 0) {
            return 1;
        }
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        for (unsigned generation : {0, 1, 2, 5, 13, 32}) {
            if (generation == 1) {
                state.stepRequested = true;
                simulation.resetClock();
            }
            while (simulation.generation() < generation) {
                const auto before = simulation.generation();
                const bool submitted = simulation.tick();
                if (simulation.generation() != before + submitted ||
                    std::chrono::steady_clock::now() > deadline) {
                    std::println(stderr, "Submission failed for {}x{}", width, height);
                    return 1;
                }
            }
            if (generation == 1) {
                if (state.stepRequested || simulation.tick()) {
                    return 1;
                }
                state.paused = false;
            }
            vkc::readBufferSync(ctx, simulation.pass().board(), actual);
            if (actual != (generation % 2 ? vertical : horizontal)) {
                std::println(stderr, "{}x{} generation {} mismatch", width, height, generation);
                return 1;
            }
        }
        state.paused = state.stepRequested = true;
        simulation.reset(board);
        if (simulation.generation() != 0 || !state.paused || state.stepRequested ||
            simulation.tick()) {
            return 1;
        }
        std::println("Blinker passed for {}x{}", width, height);
    }
}
