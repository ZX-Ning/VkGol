#include <cmath>
#include <stdexcept>

#include "../src/Camera2D.hpp"
#include "../src/Consts.hpp"

namespace {
void checkView(
    const Camera2D& camera,
    glm::uvec2 viewport,
    glm::uvec2 board,
    float expectedZoom
) {
    const auto matrix = camera.transform(viewport, board);
    const float sx = matrix[0][0];
    const float sy = matrix[1][1];
    const float cellWidth = sx * viewport.x / board.x;
    const float cellHeight = sy * viewport.y / board.y;
    if (matrix * glm::vec4(0, 0, 0, 1) != glm::vec4(0, 0, 0, 1) ||
        std::abs(cellWidth / cellHeight - 1.0f) > 1e-5f ||
        std::abs(glm::max(sx, sy) / (Consts::FIT_RATIO * expectedZoom) - 1.0f) > 1e-5f) {
        throw std::runtime_error("Unexpected board center, aspect ratio or zoom");
    }
}

void checkAnchor(
    Camera2D& camera,
    glm::uvec2 viewport,
    glm::uvec2 board,
    glm::vec2 cursor,
    float delta
) {
    const auto point = camera.screenToWorld(cursor, viewport, board);
    camera.zoomAt(delta, cursor, viewport, board);
    const auto after = camera.screenToWorld(cursor, viewport, board);
    // Project the original point through the same quad and flipped Vulkan viewport.
    const auto quad = 2.0f * point / glm::vec2{board};
    const auto clip = camera.transform(viewport, board) * glm::vec4(quad, 0, 1);
    const auto pixel = glm::vec2{1 + clip.x, 1 - clip.y} * glm::vec2{viewport} * 0.5f;
    if (glm::distance(point, after) > 0.0001f ||
        glm::distance(pixel, cursor) > 0.01f) {
        throw std::runtime_error("Cursor anchor moved");
    }
}
}  // namespace

int main() {
    Camera2D camera;
    constexpr glm::uvec2 window{1200, 720};
    constexpr glm::uvec2 board{128, 64};
    checkView(camera, window, {64, 64}, 1.0f);
    checkView(camera, window, board, 1.0f);
    checkView(camera, window, {17, 31}, 1.0f);

    camera.zoom(0.5f);
    camera.zoom(0.5f);
    checkView(camera, window, board, Consts::ZOOM_STEP);
    checkView(camera, {480, 800}, board, Consts::ZOOM_STEP);
    camera.zoom(-1.0f);
    checkView(camera, window, board, 1.0f);

    camera.zoom(100.0f);
    checkView(camera, window, board, Consts::MAX_ZOOM);
    camera.zoom(-100.0f);
    checkView(camera, window, board, Consts::MIN_ZOOM);
    camera.center = {10.5f, -4.25f};
    camera.setZoom(2.5f);
    if (camera.screenToWorld({600, 360}, window, board) != camera.center ||
        camera.screenToWorld({700, 200}, window, board).y <= camera.center.y) {
        throw std::runtime_error("Incorrect view center or Y orientation");
    }
    checkAnchor(camera, window, board, {830, 210}, 1.5f);
    checkAnchor(camera, {2100, 1260}, board, {367.5f, 840}, -3);
    checkAnchor(camera, {480, 800}, {17, 31}, {120, 400}, 1);
    camera.setZoom(Consts::MAX_ZOOM);
    checkAnchor(camera, window, board, {300, 560}, 1);
    camera.reset();
    checkView(camera, window, board, 1.0f);
}
