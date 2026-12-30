#include <SDL3/SDL_events.h>
#include <SDL3/SDL_timer.h>
#include <backends/imgui_impl_sdl3.h>

#include <print>

#include "Consts.hpp"
#include "Gui.hpp"
#include "AppState.hpp"
#include "presentation/Presenter.hpp"
#include "presentation/VulkanSetup.hpp"
#include "presentation/Window.hpp"
#include "renderer/Renderer.hpp"
#include "renderer/Simulation.hpp"

int main() {
    try {
        vkc::Window window(Consts::WIDTH, Consts::HEIGHT, Consts::TITLE);
        auto desc = vkc::rendererContextDesc(window);
        desc.device.requiredCapabilities.push_back(
            vkc::DeviceCapability::Int8Storage
        );
        vkc::VulkanContext context(desc);
        vkc::Presenter presenter(
            context, *window.getWindowPtr(), Consts::FRAMES_IN_FLIGHT
        );
        AppState state(context.capabilities().properties.limits.maxStorageBufferRange);
        const auto boardExtent = [](glm::ivec2 size) {
            return vk::Extent2D{uint32_t(size.x), uint32_t(size.y)};
        };
        Simulation simulation(context, state.simulation, boardExtent(state.board.size));
        Gui imgui(
            window, context, presenter.colorFormat(), presenter.frameCount(), state
        );
        Renderer renderer(state.display, context, presenter, imgui, simulation.pass());
        simulation.resetClock();
        renderer.resetFrameRate();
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
                    state.minimized = true;
                    SDL_Delay(Consts::MINIMIZED_DELAY_MS);
                    continue;
                }
                if (state.minimized) {
                    simulation.resetClock();
                    renderer.resetFrameRate();
                    state.minimized = false;
                }

                state.updateStats({
                    simulation.generation(), simulation.stepsPerSecond(),
                    renderer.framesPerSecond()
                });
                const auto result = renderer.tryDraw(simulation.pass());
                if (state.board.resetRequested) {
                    simulation.reset(boardExtent(state.board.requestedSize));
                    renderer.bindBoards(simulation.pass());
                    renderer.resetFrameRate();
                    state.finishReset();
                    continue;
                }

                const bool drawn = result == vkc::DrawResult::Submitted;
                const bool stepped = simulation.tick();
                if (!drawn && !stepped) {
                    SDL_Delay(Consts::IDLE_DELAY_MS);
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
