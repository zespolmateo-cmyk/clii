cmake_minimum_required (VERSION 3.22)

project (MateoClipperPro VERSION 1.0.0 LANGUAGES C CXX)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)
set (CMAKE_POSITION_INDEPENDENT_CODE ON)
# Statyczny runtime MSVC – wtyczka nie wymaga instalowania pakietu VC++ Redistributable.
set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set (CMAKE_BUILD_TYPE Release)
endif()

option (MATEO_BUILD_PLUGIN "Buduj wtyczkę VST3 i narzędzia JUCE" ON)
set (JUCE_DIR "" CACHE PATH "Lokalny katalog JUCE 8.0.9 (puste = pobierz z GitHub)")

enable_testing()

# ---------------------------------------------------------------------------------------------
# Silnik DSP (C++17, bez JUCE) – używany przez wtyczkę i testy
add_library (mateo_dsp STATIC
    Source/dsp/Engine.cpp
    Source/dsp/Oversampling.cpp
    Source/dsp/FirDesign.cpp)
target_include_directories (mateo_dsp PUBLIC Source/dsp)
if (MSVC)
    target_compile_options (mateo_dsp PRIVATE /utf-8 /W4 /fp:precise /O2)
else()
    target_compile_options (mateo_dsp PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

# Testy DSP
add_executable (MateoClipperProTestyDSP
    tests/test_main.cpp
    tests/test_modules.cpp
    tests/test_engine.cpp)
target_link_libraries (MateoClipperProTestyDSP PRIVATE mateo_dsp)
if (MSVC)
    target_compile_options (MateoClipperProTestyDSP PRIVATE /utf-8 /bigobj)
endif()
add_test (NAME testy_dsp
          COMMAND MateoClipperProTestyDSP --report ${CMAKE_BINARY_DIR}/test_results_dsp.md)

# ---------------------------------------------------------------------------------------------
if (MATEO_BUILD_PLUGIN)
    if (JUCE_DIR)
        add_subdirectory (${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
    else()
        include (FetchContent)
        FetchContent_Declare (JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 8.0.9
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable (JUCE)
    endif()

    juce_add_binary_data (MateoClipperProData SOURCES
        Resources/fonts/Barlow-Regular.ttf
        Resources/fonts/Barlow-Medium.ttf
        Resources/fonts/Barlow-SemiBold.ttf
        Resources/fonts/BarlowCondensed-Medium.ttf
        Resources/fonts/BarlowCondensed-SemiBold.ttf
        Resources/fonts/BarlowCondensed-Bold.ttf
        Resources/images/hw/toggle_up.png
        Resources/images/hw/toggle_down.png
        Resources/images/hw/knob_skirt.png
        Resources/images/hw/knob_cap_black.png
        Resources/images/hw/knob_cap_gold.png
        Resources/images/hw/knob_shadow.png
        Resources/images/hw/dome_metal.png
        Resources/images/hw/dome_dark.png)

    # Identyfikator wtyczki (PLUGIN_CODE) – unikalny w rodzinie Mateo: „Mclp”.
    juce_add_plugin (MateoClipperPro
        PRODUCT_NAME "Mateo Clipper Pro"
        COMPANY_NAME "Mateo Audio"
        BUNDLE_ID com.mateoaudio.clipperpro
        COMPANY_WEBSITE ""
        PLUGIN_MANUFACTURER_CODE Mteo
        PLUGIN_CODE Mclp
        FORMATS VST3
        VST3_CATEGORIES Fx Dynamics Distortion
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VERSION ${PROJECT_VERSION})

    set (MATEO_PLUGIN_SOURCES
        Source/plugin/PluginProcessor.cpp
        Source/plugin/PluginEditor.cpp
    Source/plugin/PresetManager.cpp
        Source/plugin/gui/Theme.cpp
        Source/plugin/gui/Logo.cpp
        Source/plugin/gui/Controls.cpp
        Source/plugin/gui/Displays.cpp)
    set (MATEO_DEFINITIONS
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1)

    target_sources (MateoClipperPro PRIVATE ${MATEO_PLUGIN_SOURCES})
    target_compile_definitions (MateoClipperPro PUBLIC ${MATEO_DEFINITIONS})
    target_link_libraries (MateoClipperPro
        PRIVATE
            MateoClipperProData
            mateo_dsp
            juce::juce_audio_utils
            juce::juce_audio_processors
            juce::juce_gui_basics
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
    if (MSVC)
        target_compile_options (MateoClipperPro PRIVATE /utf-8)
    endif()

    # Narzędzia: testy procesora wtyczki + zrzuty ekranu prawdziwego edytora
    juce_add_console_app (MateoClipperProNarzedzia PRODUCT_NAME "MateoClipperProNarzedzia")
    target_sources (MateoClipperProNarzedzia PRIVATE ${MATEO_PLUGIN_SOURCES} tools/PluginTools.cpp)
    target_compile_definitions (MateoClipperProNarzedzia PRIVATE ${MATEO_DEFINITIONS}
        JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries (MateoClipperProNarzedzia
        PRIVATE
            MateoClipperProData
            mateo_dsp
            juce::juce_audio_utils
            juce::juce_audio_processors
            juce::juce_gui_basics
            juce::juce_recommended_config_flags)
    if (MSVC)
        target_compile_options (MateoClipperProNarzedzia PRIVATE /utf-8 /bigobj)
    endif()

    add_test (NAME testy_wtyczki
              COMMAND MateoClipperProNarzedzia --testy ${CMAKE_BINARY_DIR}/test_results_plugin.md)
endif()
