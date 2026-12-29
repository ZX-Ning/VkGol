add_rules("mode.debug", "mode.release")
set_policy("build.warning", true)
set_warnings("all", "extra")

includes("learn_vulkan/src/core")
includes("learn_vulkan/src/presentation")
add_requires("glm")

includes("third_party/")

target("learn_vulkan", function()
    set_kind("binary")
    set_languages("c17", "c++23")
    set_rundir(os.projectdir())
    add_files("src/*.cpp", "src/renderer/*.cpp")
    add_packages("glm")
    add_deps("vkpresentation", "imgui_vulkan_sdl3", "stb")

    add_defines("GLM_FORCE_DEPTH_ZERO_TO_ONE", "GLM_ENABLE_EXPERIMENTAL")
end)

target("blinker", function()
    set_default(false)
    set_kind("binary")
    set_languages("c++23")
    set_rundir(os.projectdir())
    add_files("tests/Blinker.cpp", "src/renderer/GOLPass.cpp")
    add_deps("vkcore")
end)
