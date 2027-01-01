cmake_minimum_required(VERSION 3.24)

# Must be set before project() on macOS.
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "Target architectures")

project(KikSnare VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(APPLE)
    enable_language(OBJCXX)
endif()

option(KS_BUILD_TESTS "Build the test runner" ON)
option(KS_WARNINGS_AS_ERRORS "Treat warnings in KIK SNARE sources as errors" OFF)
option(KS_LTO "Link-time optimisation: slower to build, used for delivered builds" OFF)
option(KS_SANITIZE "Build with address and undefined behaviour sanitizers" OFF)

if(KS_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# --- JUCE, pinned to an exact commit (tag 9.0.7) ------------------------------
include(FetchContent)
set(KS_JUCE_COMMIT ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a)
FetchContent_Declare(juce
    URL https://github.com/juce-framework/JUCE/archive/${KS_JUCE_COMMIT}.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_MakeAvailable(juce)

# --- Studio images -------------------------------------------------------------
# One target per folder: the avatar and the kit both have a crash.png.
function(ks_add_images target folder)
    file(GLOB files CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/studio/${folder})
    juce_add_binary_data(${target} HEADER_NAME ${target}.h NAMESPACE ${target} SOURCES ${files})
    set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
endfunction()
ks_add_images(StudioAvatarData avatar/*.png)
ks_add_images(StudioKitData kit/*.png)
ks_add_images(StudioRoomData rooms/*.png)
ks_add_images(StudioSceneData scene.json)

# --- Sources shared by the plugin and the tests -------------------------------
# An INTERFACE library: each final target compiles the sources itself, as JUCE
# modules require.
add_library(ks_shared INTERFACE)
target_sources(ks_shared INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Instrument.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/DrumEngine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/PlaceholderKit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/export/MidiExport.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/library/SampleFile.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sequencer/Pattern.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sequencer/StepClock.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/PluginProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/SampleSlots.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/ChannelControls.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/GroovePanel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/MixPanel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/InstrumentCard.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/SettingsPanel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/pixel/PixelArt.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/pixel/PixelControls.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/PluginEditor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/studio/SceneManifest.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/studio/StudioAnimator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/studio/StudioAssets.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/studio/StudioView.cpp)
target_include_directories(ks_shared INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(ks_shared INTERFACE
    KS_VERSION_STRING="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ks_shared INTERFACE
    StudioAvatarData StudioKitData StudioRoomData StudioSceneData
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
if(KS_WARNINGS_AS_ERRORS)
    # Our own files only: JUCE is not warning-free on every compiler.
    file(GLOB_RECURSE KS_OWN_SOURCES CONFIGURE_DEPENDS src/*.cpp tests/*.cpp)
    set_source_files_properties(${KS_OWN_SOURCES} PROPERTIES COMPILE_OPTIONS -Werror)
endif()

# --- Plugin -------------------------------------------------------------------
# PLUGIN_MANUFACTURER_CODE, PLUGIN_CODE and BUNDLE_ID identify the plugin inside
# saved Ableton projects: NEVER change them (docs/decisions/0003).
set(KS_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND KS_FORMATS AU)
endif()

juce_add_plugin(KikSnare
    COMPANY_NAME "KIK"
    BUNDLE_ID com.kikesa.kiksnare
    PLUGIN_MANUFACTURER_CODE Kike
    PLUGIN_CODE Ksnr
    FORMATS ${KS_FORMATS}
    PRODUCT_NAME "KIK SNARE"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Drum Sampler
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(KikSnare PRIVATE src/plugin/PluginEntry.cpp)
target_link_libraries(KikSnare PRIVATE ks_shared)
if(KS_LTO)
    target_link_libraries(KikSnare PUBLIC juce::juce_recommended_lto_flags)
endif()

# --- Tests --------------------------------------------------------------------
if(KS_BUILD_TESTS)
    enable_testing()
    juce_add_console_app(KikSnareTests PRODUCT_NAME "KikSnareTests")
    target_sources(KikSnareTests PRIVATE
        tests/TestMain.cpp
        tests/AllocationGuard.cpp
        tests/EngineTests.cpp
        tests/PluginTests.cpp
        tests/SequencerTests.cpp
        tests/SampleTests.cpp
        tests/StudioTests.cpp
        tests/InterfaceTests.cpp)
    target_include_directories(KikSnareTests PRIVATE tests)
    target_compile_definitions(KikSnareTests PRIVATE
        JUCE_UNIT_TESTS=0
        KS_SANITIZE=$<BOOL:${KS_SANITIZE}>)
    target_link_libraries(KikSnareTests PRIVATE ks_shared)
    add_test(NAME KikSnareTests COMMAND KikSnareTests)
endif()
