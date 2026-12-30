Personal learning project: implementing Conway's Game of Life on GPU using Vulkan.

Branched from my Vulkan learning codebase [ZX-Ning/learn_vulkan](https://github.com/ZX-Ning/learn_vulkan).

![Screenshot](screenshots/001.png)

## Features and controls

VkGol simulates rectangular boards on the GPU at a rate independent of the display frame rate. Press **Esc** to show or hide the controls.

- Set **Width** and **Height**, then click **Reset** to generate a random board.
- Adjust **Max gen/s** (default 60) or enable **Unlimited**. Click **Pause**, then **Step** to advance one generation at a time.
- Scroll over the board to zoom around the pointer. Adjust **Center X** and **Center Y** to pan. **Reset View** fits the board without restarting the simulation.

## Build and run

Use xmake, a C++23 compiler and a Vulkan 1.3 device with 8-bit storage and shader Int8 support. Install the Khronos validation layer for debug builds.

```sh
git submodule update --init --recursive
xmake f
xmake build
xmake run -w .
```

Simulation and presentation share one Vulkan queue. Each loop polls for a drawable frame and independently tries to submit a generation. Two compute slots bound the number of pending steps. The display reads the most recently submitted board directly from the two alternating storage buffers.

## AI Disclosure

For learning purposes, this codebase focuses on **manually written code**. AI has been a valuable aid throughout my learning process. Additionally, AI agent tools are used for tasks such as generating boilerplate code, performing refactoring and fixes, writing documents, and helping me review and test my work.
