#pragma once

struct SimulationState {
    int maxRate = 60;
    bool unlimited = false;
    bool paused = false;
    bool stepRequested = false;
};
