cmake_minimum_required(VERSION 3.22)

# Moraju biti postavljeni prije project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimalna verzija macOS-a (Catalina)")
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Universal binary: Intel + Apple Silicon")

project(Ritmarijum VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(RITMARIJUM_BUILD_PLUGIN "Izgradi plugin (preuzima JUCE)" ON)
option(RITMARIJUM_BUILD_TESTS "Izgradi testove ritmičke jezgre" ON)

# --- Ritmička jezgra (bez JUCE-a) -------------------------------------------
add_library(ritmarijum_core STATIC
    src/core/Rhythm.cpp
    src/core/Sequencer.cpp)
target_include_directories(ritmarijum_core PUBLIC src)

if(RITMARIJUM_BUILD_TESTS)
    enable_testing()
    add_executable(core_tests tests/CoreTests.cpp)
    target_link_libraries(core_tests PRIVATE ritmarijum_core)
    add_test(NAME core_tests COMMAND core_tests)
endif()

# --- Plugin (VST3 + CLAP) -----------------------------------------------------
if(RITMARIJUM_BUILD_PLUGIN)
    include(FetchContent)

    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)

    # TODO: nakon prvog uspješnog builda zamijeniti "main" točnim commitom.
    FetchContent_Declare(clap-juce-extensions
        GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
        GIT_TAG main
        GIT_SUBMODULES_RECURSE TRUE)
    FetchContent_MakeAvailable(clap-juce-extensions)

    juce_add_plugin(Ritmarijum
        PRODUCT_NAME "Ritmarijum"
        COMPANY_NAME "Ritmarijum"
        BUNDLE_ID "com.ritmarijum.ritmarijum"
        PLUGIN_MANUFACTURER_CODE Rtmj
        PLUGIN_CODE Rtm1
        FORMATS VST3
        IS_SYNTH FALSE
        IS_MIDI_EFFECT TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD TRUE)

    target_sources(Ritmarijum PRIVATE src/plugin/PluginProcessor.cpp)

    target_compile_definitions(Ritmarijum PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(Ritmarijum
        PRIVATE
            ritmarijum_core
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

    clap_juce_extensions_plugin(TARGET Ritmarijum
        CLAP_ID "com.ritmarijum.ritmarijum"
        CLAP_FEATURES note-effect utility)
endif()
