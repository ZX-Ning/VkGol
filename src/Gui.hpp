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
class AppState;

namespace vk::raii {
class CommandBuffer;
}

struct Gui {
    explicit Gui(
        vkc::Window& window,
        vkc::VulkanContext& context,
        vk::Format format,
        uint32_t count,
        AppState& state
    );
    void initForSdl(vkc::Window& windowApp);
    vk::Format colorFormat;
    AppState& state;
    void setColorFormat(vk::Format format);
    void initImguiForVk(
        vkc::Window& windowApp,
        const vkc::VulkanContext& context,
        vk::Format format,
        uint32_t imageCount
    );
    ImDrawData* drawImgui();
    bool wantMouse();
    void renderVk(ImDrawData* drawData, vk::raii::CommandBuffer& cmd);
    ~Gui();
    DISABLE_COPY(Gui)
};

#endif  // IMGUI_HPP
