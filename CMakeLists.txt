cmake_minimum_required(VERSION 3.22)

# macOS build settings. These must be set before project().
# Universal binary (Apple Silicon + Intel) so the same build runs on the M4 Mac mini
# and on older Intel Macs. Deployment target 11.0 = macOS Big Sur or newer.
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build for Apple Silicon and Intel")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

project(Ceo VERSION 0.14.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(CEO_BUILD_PLUGIN "Build the AU/VST3 plugin (needs JUCE)" ON)
option(CEO_BUILD_TESTS  "Build the engine self-tests" ON)
option(CEO_BUILD_CHECK  "Build CeoCheck, the host-less test of the plugin layer and the panel pictures (needs JUCE)" OFF)

if(CEO_BUILD_TESTS)
    enable_testing()
endif()

# 1) The audio engine: plain C++, no plugin framework, reusable for later plugins.
add_subdirectory(engine)

# 2) The plugin wrapper and controls (JUCE).
if(CEO_BUILD_PLUGIN OR CEO_BUILD_CHECK)
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.17-security
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
    if(CEO_BUILD_PLUGIN)
        add_subdirectory(plugin)
    endif()
    if(CEO_BUILD_CHECK)
        add_subdirectory(check)
    endif()
endif()
