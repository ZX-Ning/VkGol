#include "Simulation.hpp"

#include <random>
#include <vector>

#include "../Consts.hpp"

namespace {
std::vector<uint8_t> randomBoard(vk::Extent2D extent) {
    static std::mt19937 generator(std::random_device{}());
    std::bernoulli_distribution alive(Consts::INITIAL_ALIVE_PROBABILITY);
    std::vector<uint8_t> cells(size_t(extent.width) * extent.height);
    for (auto& cell : cells) {
        cell = alive(generator);
    }
    return cells;
}
}  // namespace

Simulation::Simulation(
    const vkc::VulkanContext& context,
    SimulationState& controls,
    vk::Extent2D extent
)
    : Simulation(context, controls, extent, randomBoard(extent)) {}

Simulation::Simulation(
    const vkc::VulkanContext& context,
    SimulationState& controls,
    vk::Extent2D extent,
    std::span<const uint8_t> initial
)
    : context(context),
      controls(controls),
      golPass(std::make_unique<GOLPass>(context, extent, initial)),
      pool(context.createCommandPool()),
      slots{vkc::CommandSlot(context, pool), vkc::CommandSlot(context, pool)} {}

bool Simulation::due() const {
    if (controls.paused) {
        return controls.stepRequested;
    }
    if (controls.unlimited) {
        return true;
    }
    const auto interval = std::chrono::duration<double>(1.0 / controls.maxRate);
    return Clock::now() - lastSubmit >= interval;
}

bool Simulation::tick() {
    const bool stepped = due() && tryStep();
    stepRate.update(stepped);
    return stepped;
}

void Simulation::resetClock() {
    lastSubmit = Clock::now();
    stepRate.reset();
}

bool Simulation::tryStep() {
    if (!slots[slotIndex].trySubmit([&](auto& cmd) {
            golPass->recordCompute(cmd);
        })) {
        return false;
    }
    // Start a full interval on success, even after a long stall.
    lastSubmit = Clock::now();
    controls.stepRequested = false;
    golPass->submitted();
    ++submittedSteps;
    slotIndex = (slotIndex + 1) % slots.size();
    return true;
}

void Simulation::reset(vk::Extent2D extent) {
    // Both presentation and compute submissions can reference the old boards.
    context.device().waitIdle();
    golPass = std::make_unique<GOLPass>(context, extent, randomBoard(extent));
    slotIndex = 0;
    submittedSteps = 0;
    controls.stepRequested = false;
    resetClock();
}
