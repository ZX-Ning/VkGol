#include "Gui.hpp"

#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_vulkan.h>

#include <algorithm>
#include <vulkan/vulkan_raii.hpp>

#include "AppState.hpp"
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
    fontcfg.RasterizerDensity = Consts::FONT_RASTERIZER_DENSITY;
    imguiIo->Fonts->AddFontFromFileTTF(Consts::FONT, Consts::FONT_SIZE, &fontcfg);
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

ImDrawData* Gui::drawImgui() {
    ImGui_ImplSDL3_NewFrame();
    ImGui_ImplVulkan_NewFrame();
    ImGui::NewFrame();

    auto& camera = state.display.camera;
    const auto& io = ImGui::GetIO();
    if (io.MouseWheel != 0.0f && !wantMouse() && ImGui::IsMousePosValid()) {
        const glm::vec2 dpi{io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y};
        const glm::vec2 size{io.DisplaySize.x, io.DisplaySize.y};
        const glm::uvec2 viewport{glm::round(size * dpi)};
        if (viewport.x && viewport.y) {
            const glm::vec2 cursor{io.MousePos.x, io.MousePos.y};
            camera.zoomAt(
                io.MouseWheel, cursor * dpi, viewport, glm::uvec2(state.board.size)
            );
        }
    }

    if (state.showImGui) {
        ImGui::Begin("Game of Life");
        ImGui::ColorEdit3("Background", state.display.clearColor.data());
        auto& board = state.board;
        int& width = board.requestedSize.x;
        int& height = board.requestedSize.y;
        const auto maxSide = Consts::MAX_BOARD_SIDE;
        const auto maxCells = board.maxCells;
        const auto dimension = [&](const char* label, int& value, int other) {
            ImGui::PushID(label);
            const auto& style = ImGui::GetStyle();
            const float buttonWidth = ImGui::CalcTextSize("×2").x +
                                      2 * style.FramePadding.x;
            const float inputWidth = ImGui::CalcItemWidth() -
                                     2 * (buttonWidth + style.ItemInnerSpacing.x);
            ImGui::SetNextItemWidth(std::max(inputWidth, ImGui::GetFrameHeight()));
            ImGui::InputInt("##value", &value, 0, 0);
            ImGui::SameLine(0, style.ItemInnerSpacing.x);
            ImGui::BeginDisabled(value <= 1);
            if (ImGui::Button("÷2", {buttonWidth, 0})) {
                value /= 2;
            }
            ImGui::EndDisabled();
            ImGui::SameLine(0, style.ItemInnerSpacing.x);
            const bool canDouble = value > 0 && uint32_t(value) <= maxSide / 2 &&
                                   (other <= 0 || uint64_t(value) * 2 * other <= maxCells);
            ImGui::BeginDisabled(!canDouble);
            if (ImGui::Button("×2", {buttonWidth, 0})) {
                value *= 2;
            }
            ImGui::EndDisabled();
            ImGui::SameLine(0, style.ItemInnerSpacing.x);
            ImGui::TextUnformatted(label);
            ImGui::PopID();
        };
        dimension("Width", width, height);
        dimension("Height", height, width);
        const bool valid = board.valid();
        if (!valid) {
            ImGui::Text("Each side: 1 to %u, max cells: %u", maxSide, maxCells);
        }
        ImGui::BeginDisabled(!valid);
        if (ImGui::Button("Reset")) {
            state.requestReset();
        }
        ImGui::EndDisabled();

        ImGui::SeparatorText("Simulation");
        ImGui::Text("Generation: %llu", static_cast<unsigned long long>(state.stats().generation));
        ImGui::Text("Submitted: %.1f gen/s   %.1f FPS",
                    state.stats().stepsPerSecond, state.stats().framesPerSecond);
        auto& controls = state.simulation;
        ImGui::BeginDisabled(controls.unlimited);
        ImGui::InputInt("Max gen/s", &controls.maxRate);
        controls.maxRate = std::max(1, controls.maxRate);
        ImGui::EndDisabled();
        ImGui::Checkbox("Unlimited", &controls.unlimited);
        if (ImGui::Button(controls.paused ? "Resume" : "Pause")) {
            if (controls.paused) {
                state.resume();
            } else {
                state.pause();
            }
        }
        ImGui::SameLine();
        ImGui::BeginDisabled(!controls.paused || controls.stepRequested);
        if (ImGui::Button("Step")) {
            state.requestStep();
        }
        ImGui::EndDisabled();

        ImGui::SeparatorText("Camera");
        ImGui::TextDisabled("Cells from center (+X right, +Y up)");
        ImGui::DragFloat("Center X", &camera.center.x, Consts::CENTER_DRAG_SPEED);
        ImGui::DragFloat("Center Y", &camera.center.y, Consts::CENTER_DRAG_SPEED);
        float zoom = camera.zoomFactor();
        if (ImGui::SliderFloat(
                "Zoom", &zoom, Consts::MIN_ZOOM, Consts::MAX_ZOOM, "%.3fx",
                ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp |
                    ImGuiSliderFlags_NoRoundToFormat
            )) {
            camera.setZoom(zoom);
        }
        if (ImGui::Button("Reset View")) {
            state.resetView();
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
    uint32_t count,
    AppState& state
)
    : colorFormat(format), state(state) {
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
