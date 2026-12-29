#include "Gui.hpp"

#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_vulkan.h>

#include <vulkan/vulkan_raii.hpp>

#include "States.hpp"
#include "Consts.hpp"
#include "core/RenderPipeline.hpp"
#include "core/VulkanContext.hpp"
#include "presentation/Window.hpp"

void Gui::initImguiForVk(
    vkc::Window& windowApp,
    const vkc::VulkanContext& context,
    vk::Format format,
    uint32_t imageCount
) {
    ImGuiIO* imguiIo = &ImGui::GetIO();
    imguiIo->ConfigFlags |= ImGuiConfigFlags_IsSRGB;
    // imguiIo->IniFilename = NULL;

    // font
    ImFontConfig fontcfg;
    fontcfg.OversampleH = 2;
    fontcfg.OversampleV = 2;
    fontcfg.PixelSnapH = true;
    fontcfg.PixelSnapV = true;
    fontcfg.RasterizerDensity = 0.86f;
    imguiIo->Fonts->AddFontFromFileTTF(Consts::FONT, 16.f, &fontcfg);
    ImGuiStyle* style = &ImGui::GetStyle();

    // set style
    ImGui::StyleColorsDark();
    style->WindowRounding = 5.f;
    style->FrameRounding = 5.f;
    style->WindowPadding = {8, 5};
    style->FramePadding = {3, 2};
    auto [scaleType, scale] = windowApp.getScale();
    if (scaleType == vkc::Window::WINDOWS_OR_X11) {
        style->FontScaleDpi = scale;
        style->ScaleAllSizes(scale);
    }

    vk::PipelineRenderingCreateInfoKHR pipelineInfo{
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &format,
    };

    const auto vert =
        vkc::decodeSpirv(readFile(Consts::SHADER_IMGUI_VERT_PATH));
    const auto frag =
        vkc::decodeSpirv(readFile(Consts::SHADER_IMGUI_FRAG_PATH));
    const vk::ShaderModuleCreateInfo vertInfo{
        .codeSize = getVectorSize(vert), .pCode = vert.data()
    };
    const vk::ShaderModuleCreateInfo fragInfo{
        .codeSize = getVectorSize(frag), .pCode = frag.data()
    };

    ImGui_ImplVulkan_InitInfo initInfo{};
    initInfo.ApiVersion = VK_API_VERSION_1_3;
    initInfo.Instance = *context.instance();
    initInfo.PhysicalDevice = *context.physicalDevice();
    initInfo.Device = *context.device();
    initInfo.QueueFamily = context.queueFamilyIndex();
    initInfo.Queue = *context.queue();
    initInfo.DescriptorPoolSize = 0xff;
    initInfo.MinImageCount = imageCount;
    initInfo.ImageCount = imageCount;
    initInfo.PipelineInfoMain.PipelineRenderingCreateInfo = *pipelineInfo;
    initInfo.UseDynamicRendering = true;
    initInfo.CustomShaderVertCreateInfo = vertInfo;
    initInfo.CustomShaderFragCreateInfo = fragInfo;

    ImGui_ImplVulkan_LoadFunctions(
        VK_API_VERSION_1_3,
        [](const char* name, void* data) {
            auto instance = reinterpret_cast<const vk::raii::Instance*>(data);
            return instance->getDispatcher()->vkGetInstanceProcAddr(
                **instance, name
            );
        },
        (void*)(&context.instance())  // using c-style cast for const +
                                      // reinterpret cast
    );

    ImGui_ImplVulkan_Init(&initInfo);
}

ImDrawData* Gui::drawImgui(States& state) {
    ImGui_ImplSDL3_NewFrame();
    ImGui_ImplVulkan_NewFrame();
    ImGui::NewFrame();

    if (state.showImGui) {
        ImGui::Begin("Game of Life");
        ImGui::ColorEdit3("Background", state.clearColor.data());
        int newGolSize = state.golSize;
        if (ImGui::SliderInt(
                "GOL Size",
                &newGolSize,
                16,
                1 << 14,
                "%d",
                ImGuiSliderFlags_AlwaysClamp
            )) {
            if (newGolSize > state.golSize) {
                state.golSize = ((newGolSize + 15) / 16) * 16;
            }
            else if (newGolSize < state.golSize) {
                state.golSize = (newGolSize / 16) * 16;
            }
        }
        ImGui::Text("Grid: %d x %d", state.golSize, state.golSize);
        if (ImGui::Button("Reset")) {
            state.resetGOLRequested = true;
        }
        ImGui::End();
    }

    ImGui::Render();
    return ImGui::GetDrawData();
}

bool Gui::wantMouse() {
    return ImGui::GetIO().WantCaptureMouse;
}

void Gui::renderVk(ImDrawData* drawData, vk::raii::CommandBuffer& cmd) {
    ImGui_ImplVulkan_RenderDrawData(drawData, *cmd);
}

Gui::Gui(
    vkc::Window& window,
    vkc::VulkanContext& context,
    vk::Format format,
    uint32_t count
)
    : colorFormat(format) {
    initForSdl(window);
    initImguiForVk(window, context, format, count);
}

void Gui::initForSdl(vkc::Window& windowApp) {
    ImGui::CreateContext();
    if (!ImGui_ImplSDL3_InitForVulkan(windowApp.getWindowPtr())) {
        throw std::runtime_error("Failed to init IMGUI for SDL3");
    }
}

void Gui::setColorFormat(vk::Format format) {
    if (colorFormat == format) {
        return;
    }
    colorFormat = format;
    vk::PipelineRenderingCreateInfo rendering{
        .colorAttachmentCount = 1, .pColorAttachmentFormats = &colorFormat
    };
    ImGui_ImplVulkan_PipelineInfo info{};
    info.PipelineRenderingCreateInfo = *rendering;
    ImGui_ImplVulkan_CreateMainPipeline(&info);
}

Gui::~Gui() {
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}
