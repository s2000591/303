cmake_minimum_required(VERSION 3.22)
# macOS: Intel + Apple Silicon samaan pakettiin (ei vaikuta Windowsiin). Asetettava ennen project()-riviä.
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
project(Happo VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static MSVC runtime: no Visual C++ redistributable needed on the user's machine
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(HP_BUILD_TESTS "Build offline render test" OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Happo
    COMPANY_NAME "Attic Workshop"
    PRODUCT_NAME "Vinegar"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE S2k5
    PLUGIN_CODE Vng1
    BUNDLE_ID com.atticworkshop.vinegar
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth
    FORMATS VST3 AU Standalone)  # AU rakentuu vain macOS:llä

# fontit (SIL OFL, samat kuin Pumissa): IBM Plex Mono ja VT323
juce_add_binary_data(HappoFonts SOURCES
    Resources/IBMPlexMono-Regular.ttf
    Resources/IBMPlexMono-Medium.ttf
    Resources/VT323-Regular.ttf)
set_target_properties(HappoFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(Happo PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/Theme.cpp)
target_include_directories(Happo PRIVATE lib/kirjasto/include)

target_compile_definitions(Happo PUBLIC
    KH_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Happo
    PRIVATE
        HappoFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        $<$<NOT:$<PLATFORM_ID:Darwin>>:juce::juce_recommended_lto_flags>
        juce::juce_recommended_warning_flags)

if(HP_BUILD_TESTS)
    juce_add_console_app(RenderTest PRODUCT_NAME "RenderTest")
    target_sources(RenderTest PRIVATE
        tests/RenderTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/ui/Theme.cpp)
    target_include_directories(RenderTest PRIVATE Source lib/kirjasto/include)
    target_compile_definitions(RenderTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 HP_NO_PLUGIN_ENTRY=1 KH_VERSION="${PROJECT_VERSION}")
    target_link_libraries(RenderTest PRIVATE
        HappoFonts juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()
