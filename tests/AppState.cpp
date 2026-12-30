#include "../src/AppState.hpp"

#include <print>

int main() {
    AppState state(8192);
    state.requestStep();
    if (state.simulation.stepRequested) {
        return 1;
    }
    state.pause();
    state.requestStep();
    if (!state.simulation.paused || !state.simulation.stepRequested) {
        return 1;
    }
    state.resume();
    if (state.simulation.paused || state.simulation.stepRequested) {
        return 1;
    }

    auto& board = state.board;
    const auto initialSize = board.size;
    for (glm::ivec2 size : {glm::ivec2{0, 1}, {-1, 64}, {128, 65}}) {
        board.requestedSize = size;
        state.requestReset();
        if (board.resetRequested || board.size != initialSize) {
            return 1;
        }
    }
    auto& camera = state.display.camera;
    camera.setZoom(2.f);
    state.updateStats({42, 60, 120});
    board.requestedSize = board.size;
    state.requestReset();
    if (!board.resetRequested || state.stats().generation != 42) {
        return 1;
    }
    state.finishReset();
    if (board.resetRequested || camera.zoomFactor() != 2.f ||
        state.stats().generation || state.stats().stepsPerSecond ||
        state.stats().framesPerSecond) {
        return 1;
    }

    board.requestedSize = {128, 64};
    state.requestReset();
    if (!board.resetRequested || board.size != initialSize) {
        return 1;
    }
    state.finishReset();
    if (board.size != glm::ivec2{128, 64} || camera.zoomFactor() != 1.f) {
        return 1;
    }
    std::println("App state passed");
}
