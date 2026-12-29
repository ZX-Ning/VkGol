#include <SDL3/SDL_events.h>
#include <SDL3/SDL_timer.h>
#include <backends/imgui_impl_sdl3.h>

#include <print>

#include "Consts.hpp"
#include "Gui.hpp"
#include "States.hpp"
#include "presentation/Presenter.hpp"
#include "presentation/VulkanSetup.hpp"
#include "presentation/Window.hpp"
#include "renderer/Renderer.hpp"

int main() {
    try {
        States state;
        vkc::Window window(Consts::WIDTH, Consts::HEIGHT, Consts::TITLE);
        auto desc = vkc::rendererContextDesc(window);
        desc.device.requiredCapabilities.push_back(
            vkc::DeviceCapability::Int8Storage
        );
        vkc::VulkanContext context(desc);
        vkc::Presenter presenter(context, *window.getWindowPtr(), 2);
        Gui imgui(
            window, context, presenter.colorFormat(), presenter.frameCount()
        );
        Renderer renderer(state, context, presenter, imgui);
        try {
            while (!state.quit) {
                SDL_Event event;
                while (SDL_PollEvent(&event)) {
                    ImGui_ImplSDL3_ProcessEvent(&event);
                    if (event.type == SDL_EVENT_QUIT ||
                        event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                        state.quit = true;
                    }
                    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat &&
                        event.key.key == SDLK_ESCAPE) {
                        state.showImGui = !state.showImGui;
                    }
                }
                if (state.quit) {
                    break;
                }
                if (SDL_GetWindowFlags(window.getWindowPtr()) &
                    SDL_WINDOW_MINIMIZED) {
                    SDL_Delay(16);
                    continue;
                }
                renderer.drawFrame();
            }
        }
        catch (...) {
            context.device().waitIdle();
            throw;
        }
        context.device().waitIdle();
    }
    catch (const std::exception& error) {
        std::println(stderr, "Error: {}", error.what());
        return 1;
    }
}
