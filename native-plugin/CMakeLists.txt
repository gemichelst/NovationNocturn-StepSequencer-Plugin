cmake_minimum_required(VERSION 3.22)

project(NovationNocturnAutocrap VERSION 1.5.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(NOCTURN_ENABLE_LIBUSB "Enable optional direct USB interrupt driver via libusb-1.0" ON)
option(NOCTURN_BUILD_UNIVERSAL "Build macOS arm64 + x86_64 universal binary" ON)

if(APPLE AND NOCTURN_BUILD_UNIVERSAL)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()

include(FetchContent)

# Fetch JUCE 8 automatically if not already provided via -DJUCE_DIR=...
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/juce")
else()
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Optional libusb-1.0 for direct Novation Nocturn (0x1235:0x000A) USB Interrupt I/O
set(NOCTURN_HAS_LIBUSB 0)
if(NOCTURN_ENABLE_LIBUSB)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(LIBUSB QUIET libusb-1.0)
    endif()
    if(LIBUSB_FOUND)
        set(NOCTURN_HAS_LIBUSB 1)
        message(STATUS "Nocturn direct USB driver ENABLED (libusb-1.0 found: ${LIBUSB_VERSION})")
    else()
        message(STATUS "libusb-1.0 not found — building with MIDI/OSC/Host drivers (direct USB optional)")
    endif()
endif()

# Plugin formats: AU (macOS only), VST3, Standalone
set(NOCTURN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND NOCTURN_FORMATS AU)
endif()

juce_add_plugin(NovationNocturnAutocrap
    COMPANY_NAME                "Novation Nocturn Tools"
    COMPANY_WEBSITE             "https://github.com/gemichelst/Novation-Nocturn-Tools"
    BUNDLE_ID                   "com.doerd.novationnocturn.plugin"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     TRUE
    PLUGIN_MANUFACTURER_CODE    NvNa
    PLUGIN_CODE                 Nctn
    FORMATS                     ${NOCTURN_FORMATS}
    PRODUCT_NAME                "Novation Nocturn Autocrap"
    DESCRIPTION                 "16/32/64-step polymetric drum machine, MIDI/OSC mapping debugger, and LaunchDaemon generator for Novation Nocturn (autocrap)."
    VST3_CATEGORIES             "Instrument" "Drum" "Synth"
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
)

juce_generate_juce_header(NovationNocturnAutocrap)

target_sources(NovationNocturnAutocrap PRIVATE
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp

    Source/Drivers/NocturnProtocol.h
    Source/Drivers/NocturnMappingEngine.h
    Source/Drivers/NocturnMappingEngine.cpp
    Source/Drivers/NocturnDriverBridge.h
    Source/Drivers/NocturnDriverBridge.cpp

    Source/Sequencer/SequencerTypes.h
    Source/Sequencer/PatternPresets.h
    Source/Sequencer/SequencerEngine.h
    Source/Sequencer/SequencerEngine.cpp

    Source/DSP/DrumEngine.h
    Source/DSP/DrumEngine.cpp

    Source/UI/Theme.h
    Source/UI/NocturnLookAndFeel.h
    Source/UI/NocturnLookAndFeel.cpp
    Source/UI/RotaryEncoderComponent.h
    Source/UI/RotaryEncoderComponent.cpp
    Source/UI/StepSequencerComponent.h
    Source/UI/StepSequencerComponent.cpp
    Source/UI/NocturnHardwareComponent.h
    Source/UI/NocturnHardwareComponent.cpp
    Source/UI/SignalMonitorComponent.h
    Source/UI/SignalMonitorComponent.cpp
    Source/UI/ConfigEditorComponent.h
    Source/UI/ConfigEditorComponent.cpp
    Source/UI/LaunchDaemonComponent.h
    Source/UI/LaunchDaemonComponent.cpp
)

target_include_directories(NovationNocturnAutocrap PRIVATE Source)

target_compile_definitions(NovationNocturnAutocrap PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    NOCTURN_APP_VERSION="1.5.0"
    NOCTURN_HAS_LIBUSB=${NOCTURN_HAS_LIBUSB}
)

target_link_libraries(NovationNocturnAutocrap
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_osc
        juce::juce_gui_extra
        juce::juce_core
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(LIBUSB_FOUND)
    target_include_directories(NovationNocturnAutocrap PRIVATE ${LIBUSB_INCLUDE_DIRS})
    target_link_libraries(NovationNocturnAutocrap PRIVATE ${LIBUSB_LIBRARIES})
    target_link_directories(NovationNocturnAutocrap PRIVATE ${LIBUSB_LIBRARY_DIRS})
endif()
