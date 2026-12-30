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
#include "renderer/Simulation.hpp"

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
        const auto boardExtent = [&] {
            return vk::Extent2D{uint32_t(state.golSize.x), uint32_t(state.golSize.y)};
        };
        Simulation simulation(context, boardExtent());
        Gui imgui(
            window, context, presenter.colorFormat(), presenter.frameCount(),
            simulation
        );
        Renderer renderer(state, context, presenter, imgui, simulation.pass());
        simulation.resetClock();
        renderer.resetFrameRate();
        bool minimized = false;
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
                    minimized = true;
                    SDL_Delay(16);
                    continue;
                }
                if (minimized) {
                    simulation.resetClock();
                    renderer.resetFrameRate();
                    minimized = false;
                }

                const auto result = renderer.tryDraw(simulation.pass());
                if (state.resetGOLRequested) {
                    if (simulation.pass().extent() != boardExtent()) {
                        state.camera.reset();
                    }
                    simulation.reset(boardExtent());
                    renderer.bindBoards(simulation.pass());
                    renderer.resetFrameRate();
                    state.resetGOLRequested = false;
                    continue;
                }

                const bool drawn = result == vkc::DrawResult::Submitted;
                const bool stepped = simulation.tick();
                if (!drawn && !stepped) {
                    SDL_Delay(1);
                }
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
