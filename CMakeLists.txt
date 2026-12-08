cmake_minimum_required(VERSION 3.24)

project(Syrup
    VERSION 0.1.0
    LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Static libs get linked into shared plugin modules; they must be PIC on
# Linux (macOS/Windows toolchains tolerate non-PIC, Linux does not).
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(SYRUP_BUILD_TESTS "Build the framework-free DSP unit tests" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(GenerateEmbeddedAssets)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
add_subdirectory(libs/JUCE)

# ---------------------------------------------------------------------------
# DSP core - framework-free static library
# ---------------------------------------------------------------------------
file(GLOB_RECURSE SYRUP_DSP_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/dsp/*.cpp")
add_library(syrup_dsp STATIC ${SYRUP_DSP_SOURCES})
target_include_directories(syrup_dsp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/dsp")
target_compile_features(syrup_dsp PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(syrup_dsp PRIVATE /W4)
else()
    target_compile_options(syrup_dsp PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# UI frontend (TypeScript + Vite) and factory presets, embedded as generated
# C++ byte arrays.
# ---------------------------------------------------------------------------
set(SYRUP_UI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ui")
set(SYRUP_UI_DIST "${SYRUP_UI_DIR}/dist")

if(EXISTS "${SYRUP_UI_DIR}/package.json")
    find_program(SYRUP_NPM_EXECUTABLE npm)
    if(SYRUP_NPM_EXECUTABLE)
        if(NOT EXISTS "${SYRUP_UI_DIR}/node_modules")
            message(STATUS "Syrup: installing UI dependencies (npm ci)")
            execute_process(COMMAND "${SYRUP_NPM_EXECUTABLE}" ci --no-audit --no-fund
                WORKING_DIRECTORY "${SYRUP_UI_DIR}"
                RESULT_VARIABLE SYRUP_NPM_CI_RESULT)
            if(NOT SYRUP_NPM_CI_RESULT EQUAL 0)
                message(WARNING "Syrup: npm ci failed; UI will be empty")
                set(SYRUP_NPM_EXECUTABLE "")
            endif()
        endif()
        if(SYRUP_NPM_EXECUTABLE)
            message(STATUS "Syrup: building UI frontend (npm run build)")
            execute_process(COMMAND "${SYRUP_NPM_EXECUTABLE}" run build
                WORKING_DIRECTORY "${SYRUP_UI_DIR}"
                RESULT_VARIABLE SYRUP_UI_BUILD_RESULT)
            if(NOT SYRUP_UI_BUILD_RESULT EQUAL 0)
                message(WARNING "Syrup: UI build failed; UI will be empty")
                set(SYRUP_NPM_EXECUTABLE "")
            endif()
        endif()
    else()
        message(STATUS "Syrup: npm not found; UI will be empty")
    endif()
endif()

syrup_generate_embedded_assets(SYRUP_UI_ASSETS_CPP "${SYRUP_UI_DIST}" ui)
syrup_generate_embedded_assets(SYRUP_PRESET_ASSETS_CPP "${CMAKE_CURRENT_SOURCE_DIR}/resources/presets" presets presets)

# ---------------------------------------------------------------------------
# Plugin
# ---------------------------------------------------------------------------
juce_add_plugin(Syrup
    COMPANY_NAME "MochaFox"
    PLUGIN_MANUFACTURER_CODE Mcha
    PLUGIN_CODE Syrp
    FORMATS VST3
    PRODUCT_NAME "Syrup"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    VST3_CATEGORIES Synth)

target_sources(Syrup PRIVATE
    plugin/PluginProcessor.cpp
    plugin/PluginEditor.cpp
    plugin/EmbeddedAssets.cpp
    plugin/PresetManager.cpp
    ${SYRUP_UI_ASSETS_CPP}
    ${SYRUP_PRESET_ASSETS_CPP})

target_compile_features(Syrup PRIVATE cxx_std_20)

target_include_directories(Syrup PRIVATE plugin)

target_link_libraries(Syrup PRIVATE
    syrup_dsp
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra)

target_compile_definitions(Syrup PUBLIC
    JUCE_WEB_BROWSER=1
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(WIN32)
    # Use the Edge (Chromium) WebView2 engine on Windows; NEEDS_WEBVIEW2
    # links the static loader library this macro selects. The IE default
    # backend has no resource-provider support.
    target_compile_definitions(Syrup PRIVATE JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(SYRUP_BUILD_TESTS)
    add_subdirectory(libs/Catch2 EXCLUDE_FROM_ALL)
    file(GLOB_RECURSE SYRUP_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
    add_executable(syrup_tests ${SYRUP_TEST_SOURCES})
    target_link_libraries(syrup_tests PRIVATE
        syrup_dsp
        Catch2::Catch2WithMain)
    target_compile_features(syrup_tests PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(syrup_tests PRIVATE /W4)
    else()
        target_compile_options(syrup_tests PRIVATE -Wall -Wextra)
    endif()

    include(CTest)
    add_test(NAME syrup_dsp_tests COMMAND syrup_tests)
endif()