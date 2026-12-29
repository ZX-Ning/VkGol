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

Press Esc to toggle the controls. Enter the grid width and height independently and click Reset to start a new random board. Precompiled shaders are included. To rebuild them with Slang, run `(cd shaders && sh compile.sh)`.

Run the two-generation GPU readback test without a window using `xmake build blinker && xmake run blinker`.

## AI Disclosure

For learning purposes, this codebase focuses on **manually written code**. AI has been a valuable aid throughout my learning process. Additionally, AI agent tools are used for tasks such as generating boilerplate code, performing simple refactoring and fixes, and helping me review my work. 
