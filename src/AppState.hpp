#pragma once

#include <cstdint>
#include <glm/glm.hpp>

#include "Camera2D.hpp"
#include "Consts.hpp"
#include "SimulationState.hpp"
#include "utils.hpp"

struct DisplayState {
    Camera2D camera;
    RGBAColor clearColor{
        Consts::BACKGROUND_GRAY, Consts::BACKGROUND_GRAY, Consts::BACKGROUND_GRAY, 1.f
    };
};

struct BoardState {
    uint32_t maxCells;
    glm::ivec2 size{Consts::DEFAULT_BOARD_WIDTH, Consts::DEFAULT_BOARD_HEIGHT};
    glm::ivec2 requestedSize = size;
    bool resetRequested = false;

    bool valid() const {
        const int width = requestedSize.x;
        const int height = requestedSize.y;
        return width > 0 && height > 0 && uint32_t(width) <= Consts::MAX_BOARD_SIDE &&
               uint32_t(height) <= Consts::MAX_BOARD_SIDE &&
               uint64_t(width) * height <= maxCells;
    }
};

struct RuntimeStats {
    uint64_t generation = 0;
    double stepsPerSecond = 0;
    double framesPerSecond = 0;
};

class AppState {
public:
    explicit AppState(uint32_t maxCells) : board{maxCells} {}

    SimulationState simulation;
    DisplayState display;
    BoardState board;
    bool showImGui = true;
    bool quit = false;
    bool minimized = false;

    void pause() {
        simulation.paused = true;
    }

    void resume() {
        simulation.paused = false;
        simulation.stepRequested = false;
    }

    void requestStep() {
        if (simulation.paused) {
            simulation.stepRequested = true;
        }
    }

    void requestReset() {
        board.resetRequested = board.valid();
    }

    // Keep the current view and size until the new boards are bound.
    void finishReset() {
        if (board.size != board.requestedSize) {
            resetView();
        }
        board.size = board.requestedSize;
        board.resetRequested = false;
        snapshot = {};
    }

    void resetView() {
        display.camera.reset();
    }

    void updateStats(RuntimeStats stats) {
        snapshot = stats;
    }

    const RuntimeStats& stats() const {
        return snapshot;
    }

private:
    RuntimeStats snapshot;
};
