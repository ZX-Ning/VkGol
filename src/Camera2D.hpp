#pragma once

#include <glm/glm.hpp>

class Camera2D {
public:
    static constexpr float MIN_ZOOM = 0.1f;
    static constexpr float MAX_ZOOM = 256.0f;

    void reset();
    void setZoom(float factor);
    float zoomFactor() const { return factor; }
    void zoom(float wheelDelta);

    // Board coordinates are in cells, centered at (0, 0), with +Y up.
    glm::vec2 center{0.0f};

    // Pixel positions start at the top left of the framebuffer.
    glm::vec2 screenToWorld(
        glm::vec2 pixel, glm::uvec2 viewportSize, glm::uvec2 boardSize
    ) const;
    void zoomAt(
        float wheelDelta,
        glm::vec2 pixel,
        glm::uvec2 viewportSize,
        glm::uvec2 boardSize
    );

    // Both sizes must be nonzero. The viewport is measured in framebuffer pixels.
    glm::mat4 transform(glm::uvec2 viewportSize, glm::uvec2 boardSize) const;

private:
    float pixelsPerCell(glm::vec2 viewport, glm::vec2 board) const;
    float factor = 1.0f;
};
