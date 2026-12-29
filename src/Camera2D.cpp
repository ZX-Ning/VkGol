#include "Camera2D.hpp"

#include <algorithm>
#include <cmath>

namespace {
constexpr float FIT_RATIO = 0.95f;
constexpr float ZOOM_STEP = 1.15f;
}  // namespace

void Camera2D::reset() {
    center = glm::vec2{0.0f};
    factor = 1.0f;
}

void Camera2D::setZoom(float value) {
    factor = std::clamp(value, MIN_ZOOM, MAX_ZOOM);
}

void Camera2D::zoom(float wheelDelta) {
    setZoom(factor * std::pow(ZOOM_STEP, wheelDelta));
}

float Camera2D::pixelsPerCell(glm::vec2 viewport, glm::vec2 board) const {
    const glm::vec2 fit = viewport / board;
    return FIT_RATIO * std::min(fit.x, fit.y) * factor;
}

glm::vec2 Camera2D::screenToWorld(
    glm::vec2 pixel, glm::uvec2 viewportSize, glm::uvec2 boardSize
) const {
    const glm::vec2 viewport{viewportSize};
    const glm::vec2 offset = pixel - viewport * 0.5f;
    return center + glm::vec2{offset.x, -offset.y} /
                        pixelsPerCell(viewport, glm::vec2{boardSize});
}

void Camera2D::zoomAt(
    float wheelDelta,
    glm::vec2 pixel,
    glm::uvec2 viewportSize,
    glm::uvec2 boardSize
) {
    const auto anchor = screenToWorld(pixel, viewportSize, boardSize);
    zoom(wheelDelta);
    center += anchor - screenToWorld(pixel, viewportSize, boardSize);
}

glm::mat4 Camera2D::transform(glm::uvec2 viewportSize, glm::uvec2 boardSize) const {
    const glm::vec2 viewport{viewportSize};
    const glm::vec2 board{boardSize};
    const glm::vec2 scale = pixelsPerCell(viewport, board) / viewport;
    glm::mat4 result{1.0f};
    result[0][0] = board.x * scale.x;
    result[1][1] = board.y * scale.y;
    result[3][0] = -2.0f * center.x * scale.x;
    result[3][1] = -2.0f * center.y * scale.y;
    return result;
}
