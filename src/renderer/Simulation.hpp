#pragma once

#include <array>
#include <chrono>
#include <memory>

#include "../RateCounter.hpp"
#include "../SimulationState.hpp"
#include "GOLPass.hpp"
#include "core/Command.hpp"

class Simulation {
public:
    Simulation(
        const vkc::VulkanContext& context,
        SimulationState& controls,
        vk::Extent2D extent
    );
    Simulation(
        const vkc::VulkanContext& context,
        SimulationState& controls,
        vk::Extent2D extent,
        std::span<const uint8_t> initial
    );

    bool tick();
    double stepsPerSecond() const {
        return stepRate.perSecond();
    }
    void resetClock();
    void reset(vk::Extent2D extent);
    uint64_t generation() const {
        return submittedSteps;
    }
    const GOLPass& pass() const {
        return *golPass;
    }

private:
    using Clock = std::chrono::steady_clock;

    bool due() const;
    bool tryStep();

    const vkc::VulkanContext& context;
    SimulationState& controls;
    std::unique_ptr<GOLPass> golPass;
    vkc::CommandPool pool;
    std::array<vkc::CommandSlot, 2> slots;
    size_t slotIndex = 0;
    uint64_t submittedSteps = 0;
    Clock::time_point lastSubmit = Clock::now();
    RateCounter stepRate;
};
