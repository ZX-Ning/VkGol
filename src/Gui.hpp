// imgui
#ifndef IMGUI_HPP
#define IMGUI_HPP

#include <imgui.h>

#include <cstdint>
#include <vulkan/vulkan.hpp>

#include "utils.hpp"

namespace vkc {
struct Window;
class VulkanContext;
}  // namespace vkc
struct States;
class Simulation;

namespace vk::raii {
class CommandBuffer;
}

struct Gui {
    explicit Gui(
        vkc::Window& window,
        vkc::VulkanContext& context,
        vk::Format format,
        uint32_t count,
        Simulation& simulation
    );
    void initForSdl(vkc::Window& windowApp);
    uint32_t maxSide;
    uint32_t maxCells;
    vk::Format colorFormat;
    Simulation& simulation;
    void setColorFormat(vk::Format format);
    void initImguiForVk(
        vkc::Window& windowApp,
        const vkc::VulkanContext& context,
        vk::Format format,
        uint32_t imageCount
    );
    ImDrawData* drawImgui(States& state, vk::Extent2D board, double framesPerSecond);
    bool wantMouse();
    void renderVk(ImDrawData* drawData, vk::raii::CommandBuffer& cmd);
    ~Gui();
    DISABLE_COPY(Gui)
};

#endif  // IMGUI_HPP
