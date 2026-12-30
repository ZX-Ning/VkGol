Personal learning project: implementing Conway's Game of Life on GPU using Vulkan. (WIP). 

Branched from my Vulkan learning codebase [ZX-Ning/learn_vulkan](https://github.com/ZX-Ning/learn_vulkan).

<img width="1243" height="1268" alt="image" src="https://github.com/user-attachments/assets/ebf5e704-d1bc-4069-b35c-efd1056d47f4" />


## Build and run

Use xmake, a C++23 compiler and a Vulkan 1.3 device with 8-bit storage and shader Int8 support. Install the Khronos validation layer for debug builds and the blinker test.

```sh
git submodule update --init --recursive
xmake f -m debug --toolchain=clang
xmake build learn_vulkan
xmake run learn_vulkan
```

Simulation and presentation share one Vulkan queue. Each loop polls for a drawable frame and independently tries to submit a generation. Two compute slots bound the number of pending steps. The display reads the most recently submitted board directly from the two alternating storage buffers.

**Max gen/s** caps the simulation at 60 generations per second by default. Each successful step starts a new interval, so delays never trigger catch-up steps. **Unlimited** removes the rate limit. **Pause** keeps the camera and display active, and **Step** advances one generation while paused. Generation and both rates count successful queue submissions. Minimizing suspends the simulation.

Scroll outside the controls to zoom around the pointer. Drag **Center X** and **Center Y** to place a board location at the center of the window. Coordinates are in cells from the board center, with positive X to the right and positive Y up. **Zoom** changes magnification around that center. Ctrl-click a value to type it directly.

**Reset View** fits the board without restarting the simulation. Resizing the window or resetting the same grid preserves the view. Changing the grid dimensions and clicking **Reset** fits the new board to the window.

Press Esc to toggle the controls. Enter the grid width and height independently and click Reset to start a new random board. Precompiled shaders are included. To rebuild them with Slang, run `(cd shaders && sh compile.sh)`.

Run the camera transform and zoom tests with `xmake build camera_test && xmake run camera_test`.

Run the application state tests with `xmake build state_test && xmake run state_test`.

Run the rate counter tests with `xmake build clock_test && xmake run clock_test`.

Run the scheduling and multi-generation GPU readback tests without a window using `xmake build blinker && xmake run blinker`.

## AI Disclosure

For learning purposes, this codebase focuses on **manually written code**. AI has been a valuable aid throughout my learning process. Additionally, AI agent tools are used for tasks such as generating boilerplate code, performing simple refactoring and fixes, and helping me review my work. 
