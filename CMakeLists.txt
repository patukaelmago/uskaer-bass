cmake_minimum_required(VERSION 3.22)
project(UskaerBass VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: usa una copia local si existe (carpeta JUCE/), si no la descarga.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(UskaerBass
    COMPANY_NAME "Uskaer"
    PLUGIN_MANUFACTURER_CODE Uskr
    PLUGIN_CODE UsBs
    FORMATS VST3 Standalone
    PRODUCT_NAME "Uskaer Bass"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    VST3_AUTO_MANIFEST FALSE)

target_sources(UskaerBass PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(UskaerBass PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(UskaerBass
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Prueba offline opcional (no se usa para el plugin): cmake -DUSKAER_TEST=ON
option(USKAER_TEST "Compilar la prueba de render offline" OFF)
if(USKAER_TEST)
    add_executable(render_test test/render_test.cpp)
    target_include_directories(render_test PRIVATE $<TARGET_PROPERTY:UskaerBass,INCLUDE_DIRECTORIES>)
    target_compile_definitions(render_test PRIVATE $<TARGET_PROPERTY:UskaerBass,COMPILE_DEFINITIONS>)
    target_link_libraries(render_test PRIVATE UskaerBass)
endif()
