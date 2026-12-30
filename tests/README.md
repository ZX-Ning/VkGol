# Tests

Run these commands from the repository root after [configuring xmake](../README.md#build-and-run).

Run the camera transform and zoom tests with `xmake build camera_test && xmake run camera_test`.

Run the application state tests with `xmake build state_test && xmake run state_test`.

Run the rate counter tests with `xmake build clock_test && xmake run clock_test`.

Run the scheduling and multi-generation GPU readback tests without a window using `xmake build blinker && xmake run blinker`.

The headless `blinker` test requires a Vulkan device and the Khronos validation layer.
