cmake_minimum_required(VERSION 3.22)

# ---- macOS: Apple Silicon (M1-M4) native by default. -DLIBELLA_UNIVERSAL=ON adds Intel.
option(LIBELLA_UNIVERSAL "macOS: build a universal binary (arm64 + x86_64)" OFF)
if(APPLE)
    if(LIBELLA_UNIVERSAL)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    else()
        set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "" FORCE)
    endif()
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version" FORCE)
endif()

# ---- Windows: static C++ runtime, so the plugin/app need no Visual C++ redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(LIBELLA VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(LIBELLA_BUILD_PLUGIN "Build the plug-in (needs JUCE)" ON)
option(LIBELLA_BUILD_TESTS "Build the DSP tests (no JUCE needed)" ON)
option(LIBELLA_COPY_AFTER_BUILD "Copy the plug-ins into the system plug-in folders after building" ON)
set(LIBELLA_JUCE_TAG "8.0.14" CACHE STRING "JUCE git tag to download when JUCE_DIR is not given")

# =====================================================================================
if(LIBELLA_BUILD_PLUGIN)
    # JUCE: a local copy (-DJUCE_DIR=/path/to/JUCE) or downloaded automatically
    if(DEFINED JUCE_DIR)
        add_subdirectory(${JUCE_DIR} JUCE)
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG ${LIBELLA_JUCE_TAG}
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()

    if(APPLE)
        set(LIBELLA_FORMATS AU VST3 Standalone)
    elseif(WIN32)
        set(LIBELLA_FORMATS VST3 Standalone)
    else()
        set(LIBELLA_FORMATS VST3 LV2 Standalone)
    endif()

    juce_add_plugin(Libella
        PRODUCT_NAME "Libella"
        VERSION ${PROJECT_VERSION}
        COMPANY_NAME "fiftyONE3"
        BUNDLE_ID "com.fiftyone3.libella"
        PLUGIN_MANUFACTURER_CODE Fon3
        PLUGIN_CODE Lbl1
        FORMATS ${LIBELLA_FORMATS}
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD ${LIBELLA_COPY_AFTER_BUILD}
        AU_MAIN_TYPE kAudioUnitType_MusicDevice
        VST3_CATEGORIES Instrument Synth
        LV2URI "urn:fiftyone3:libella"
        ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/assets/fiftyone3_logo.png"
        MICROPHONE_PERMISSION_ENABLED FALSE)

    # embedded images (fiftyONE3 logo, transparent PNG)
    juce_add_binary_data(LibellaAssets SOURCES assets/fiftyone3_logo_160.png)

    target_sources(Libella PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/dsp/SynthEngine.cpp)

    target_include_directories(Libella PRIVATE Source)

    target_compile_definitions(Libella PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(Libella
        PRIVATE
            LibellaAssets
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()

# =====================================================================================
# DSP tests (framework independent). Run with: ctest --test-dir build -C Release
if(LIBELLA_BUILD_TESTS)
    enable_testing()
    set(LIBELLA_TEST_OUT "${CMAKE_BINARY_DIR}/test_out")
    file(MAKE_DIRECTORY "${LIBELLA_TEST_OUT}")

    foreach(t render presets_test fx_test setup_test)
        add_executable(libella_${t} tests/${t}.cpp Source/dsp/SynthEngine.cpp)
        target_include_directories(libella_${t} PRIVATE Source/dsp)
        if(MSVC)
            target_compile_options(libella_${t} PRIVATE /O2 /fp:fast)
        else()
            target_compile_options(libella_${t} PRIVATE -O2)
        endif()
        add_test(NAME ${t} COMMAND libella_${t} WORKING_DIRECTORY "${LIBELLA_TEST_OUT}")
    endforeach()
endif()
