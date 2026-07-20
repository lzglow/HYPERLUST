cmake_minimum_required(VERSION 3.22)

project(HYPERLUST VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    # Dev builds: arm64 only (Homebrew rubberband is arm64-only).
    # For release universal builds, build rubberband from source as a universal lib
    # and override with -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64".
    if(NOT DEFINED CMAKE_OSX_ARCHITECTURES OR CMAKE_OSX_ARCHITECTURES STREQUAL "")
        set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "" FORCE)
    endif()
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
endif()

# ---------------------------------------------------------------------------
# Dependency: JUCE 8 via CPM (pinned tag, per spec).
# ---------------------------------------------------------------------------
set(CPM_DOWNLOAD_VERSION 0.40.2)
set(CPM_DOWNLOAD_LOCATION "${CMAKE_BINARY_DIR}/cmake/CPM_${CPM_DOWNLOAD_VERSION}.cmake")
if(NOT EXISTS ${CPM_DOWNLOAD_LOCATION})
    file(DOWNLOAD
        https://github.com/cpm-cmake/CPM.cmake/releases/download/v${CPM_DOWNLOAD_VERSION}/CPM.cmake
        ${CPM_DOWNLOAD_LOCATION})
endif()
include(${CPM_DOWNLOAD_LOCATION})

CPMAddPackage(
    NAME JUCE
    GITHUB_REPOSITORY juce-framework/JUCE
    GIT_TAG 8.0.4
    OPTIONS
        "JUCE_BUILD_EXTRAS OFF"
        "JUCE_BUILD_EXAMPLES OFF"
)

# ---------------------------------------------------------------------------
# Plugin target.
# Codes mirror HYPERLUST.jucer: Manufacturer 'Hype' / Plugin 'Hlst'.
# ---------------------------------------------------------------------------
juce_add_plugin(HYPERLUST
    COMPANY_NAME              "HYPERLUST"
    COMPANY_WEBSITE           "https://hyperlust.dev"
    COMPANY_EMAIL             "help@hyperlust.dev"
    BUNDLE_ID                 "com.hyperlust.plugin"
    PLUGIN_MANUFACTURER_CODE  Hype
    PLUGIN_CODE               Hlst
    FORMATS                   VST3 AU Standalone AAX
    PRODUCT_NAME              "HYPERLUST"
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    VST3_CATEGORIES           "Fx" "Distortion" "Tools"
    AU_MAIN_TYPE              "kAudioUnitType_Effect"
)

# ---------------------------------------------------------------------------
# Factory Presets — embedded as static arrays in Source/FactoryPresetData.h
# (header-only, works in both cmake and Projucer/Xcode builds).
# ---------------------------------------------------------------------------

target_sources(HYPERLUST PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/SpectrumAnalyzer.cpp
    Source/DualKnob.cpp
    Source/SnapKnob.cpp
    Source/FuzzCore.cpp
    Source/VisualEngine.cpp
    Source/ToneStack.cpp
    Source/BiquadShelves.cpp
    Source/MicroDelay.cpp
    Source/MSEncoder.cpp
    Source/SafetyLimiter.cpp
    Source/NoiseGate.cpp
    Source/SpectralGranularGate.cpp
    Source/PresetManager.cpp
)

# ---------------------------------------------------------------------------
# Rubber Band (Homebrew) - used by OctaveShifter for pitch shifting.
# Honors HOMEBREW_PREFIX env var; falls back to /opt/homebrew (Apple Silicon).
# ---------------------------------------------------------------------------
if(DEFINED ENV{HOMEBREW_PREFIX})
    set(HOMEBREW_PREFIX $ENV{HOMEBREW_PREFIX})
else()
    set(HOMEBREW_PREFIX "/opt/homebrew")
endif()

find_path(RUBBERBAND_INCLUDE_DIR rubberband/RubberBandStretcher.h
    HINTS "${HOMEBREW_PREFIX}/include" REQUIRED)
find_library(RUBBERBAND_LIBRARY rubberband
    HINTS "${HOMEBREW_PREFIX}/lib" REQUIRED)

target_include_directories(HYPERLUST PRIVATE
    Source
    ${RUBBERBAND_INCLUDE_DIR}
)

target_compile_definitions(HYPERLUST PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_DISABLE_JUCE_VERSION_PRINTING=1
    $<$<CONFIG:Debug>:JUCE_ENABLE_REPAINT_DEBUGGING=1>
)

target_link_libraries(HYPERLUST PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_dsp
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
    ${RUBBERBAND_LIBRARY}
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

juce_generate_juce_header(HYPERLUST)
