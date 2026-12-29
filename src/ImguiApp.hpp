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
struct AppState;

namespace vk::raii {
class CommandBuffer;
}

struct ImguiApp {
    explicit ImguiApp(vkc::Window& window,
                      vkc::VulkanContext& context,
                      vk::Format format,
                      uint32_t count);
    void initForSdl(vkc::Window& windowApp);
    vk::Format colorFormat;
    void setColorFormat(vk::Format format);
    void initImguiForVk(vkc::Window& windowApp,
                        const vkc::VulkanContext& context,
                        vk::Format format,
                        uint32_t imageCount);
    ImDrawData* drawImgui(AppState& state);
    bool wantMouse();
    void renderVk(ImDrawData* drawData, vk::raii::CommandBuffer& cmd);
    ~ImguiApp();
    DISABLE_COPY(ImguiApp)
};

#endif  // IMGUI_HPP
