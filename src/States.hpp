#ifndef STATES_HPP
#define STATES_HPP

#include <glm/glm.hpp>
#include <unordered_map>

#include "Camera2D.hpp"
#include "utils.hpp"

struct Scene;

struct States {
    RGBAColor clearColor{0.13f, 0.13f, 0.13f, 1.f};
    uint64_t lastRenderTimestamp{0};

    struct InputState {
        std::unordered_map<int, int> keyState;
        glm::fvec2 mousePos;
        glm::fvec2 lastMousePos;
        int mouseState{0};
    } inputs;
    Camera2D camera;
    glm::ivec2 golSize{64, 64};
    bool resetGOLRequested{false};
    bool showImGui{true};
    bool quit{false};
};

#endif // STATES_HPP
