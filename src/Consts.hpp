#pragma once

#include <cstdint>

namespace Consts {

// Window and presentation
inline constexpr uint32_t WIDTH = 1200;
inline constexpr uint32_t HEIGHT = 720;
inline constexpr char TITLE[] = "VKGOL | Game of Life on Vulkan";
inline constexpr float BACKGROUND_GRAY = 0.13f;
inline constexpr uint32_t FRAMES_IN_FLIGHT = 2;
inline constexpr uint32_t MINIMIZED_DELAY_MS = 16;
inline constexpr uint32_t IDLE_DELAY_MS = 1;

// Board and simulation
inline constexpr int DEFAULT_BOARD_WIDTH = 64;
inline constexpr int DEFAULT_BOARD_HEIGHT = 64;
inline constexpr uint32_t MAX_BOARD_SIDE = 1u << 14;
inline constexpr int DEFAULT_MAX_GEN_PER_SECOND = 60;
inline constexpr double INITIAL_ALIVE_PROBABILITY = 0.1;

// Camera
inline constexpr float FIT_RATIO = 0.95f;
inline constexpr float MIN_ZOOM = 0.1f;
inline constexpr float MAX_ZOOM = 256.0f;
inline constexpr float ZOOM_STEP = 1.15f;
inline constexpr float CENTER_DRAG_SPEED = 0.1f;

// Font
inline constexpr char FONT[] = "assets/fonts/IBMPlex/IBMPlexSans-Regular.ttf";
inline constexpr float FONT_SIZE = 16.f;
inline constexpr float FONT_RASTERIZER_DENSITY = 0.86f;

// Shaders
inline constexpr char SHADER_SPV_PATH[] = "shaders/shader.spv";
inline constexpr char SHADER_GOL_PATH[] = "shaders/gol.spv";
inline constexpr char SHADER_IMGUI_VERT_PATH[] = "shaders/imgui/vert.spv";
inline constexpr char SHADER_IMGUI_FRAG_PATH[] = "shaders/imgui/frag.spv";

}  // namespace Consts
