#pragma once

#include "Consts.hpp"

struct SimulationState {
    int maxRate = Consts::DEFAULT_MAX_GEN_PER_SECOND;
    bool unlimited = false;
    bool paused = false;
    bool stepRequested = false;
};
