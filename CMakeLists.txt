cmake_minimum_required(VERSION 3.22)

# macOS defaults (Universal Binary arm64 + x86_64, macOS 11.0+)
if(APPLE)
    if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET OR CMAKE_OSX_DEPLOYMENT_TARGET STREQUAL "")
        set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version")
    endif()
    if(NOT DEFINED CMAKE_OSX_ARCHITECTURES OR CMAKE_OSX_ARCHITECTURES STREQUAL "")
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS build architectures")
    endif()
endif()

set(PLUGIN_VERSION "1.0.0" CACHE STRING "Plugin version (major.minor.patch)")
project(CompLab VERSION ${PLUGIN_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    # Static MSVC runtime (/MT) so Windows VST3 bundles run without external VC++ redistributables
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# JUCE discovery: JUCE_DIR / COMPLAB_JUCE_DIR / ENV{JUCE_DIR} or FetchContent
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout")
set(COMPLAB_JUCE_DIR "" CACHE PATH "Path to existing local JUCE repository (optional)")
set(JUCE_GIT_TAG "9.0.7" CACHE STRING "JUCE git tag")
option(PLUGIN_COPY_AFTER_BUILD "Copy plugins after build" OFF)
option(COMPLAB_ENABLE_LTO "Enable Link-Time Optimization (higher memory and link time)" OFF)

if(NOT JUCE_DIR AND COMPLAB_JUCE_DIR AND EXISTS "${COMPLAB_JUCE_DIR}/CMakeLists.txt")
    set(JUCE_DIR "${COMPLAB_JUCE_DIR}")
elseif(NOT JUCE_DIR AND DEFINED ENV{JUCE_DIR} AND EXISTS "$ENV{JUCE_DIR}/CMakeLists.txt")
    set(JUCE_DIR "$ENV{JUCE_DIR}")
endif()

if(JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(STATUS "Using local JUCE at ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/juce" EXCLUDE_FROM_ALL)
    set(COMPLAB_JUCE_SOURCE_DIR "${JUCE_DIR}")
else()
    include(FetchContent)
    message(STATUS "Fetching JUCE ${JUCE_GIT_TAG}")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${JUCE_GIT_TAG}
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
    set(COMPLAB_JUCE_SOURCE_DIR "${juce_SOURCE_DIR}")
endif()

# Register shared CompLab JUCE module
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/complab_shared")

# Locate JUCE's bundled VST3 SDK headers for REAPER IReaperUIEmbedInterface support
set(COMPLAB_VST3_SDK_DIR "")
if(EXISTS "${COMPLAB_JUCE_SOURCE_DIR}/modules/juce_audio_processors_headless/format_types/VST3_SDK")
    set(COMPLAB_VST3_SDK_DIR "${COMPLAB_JUCE_SOURCE_DIR}/modules/juce_audio_processors_headless/format_types/VST3_SDK")
elseif(EXISTS "${COMPLAB_JUCE_SOURCE_DIR}/modules/juce_audio_processors/format_types/VST3_SDK")
    set(COMPLAB_VST3_SDK_DIR "${COMPLAB_JUCE_SOURCE_DIR}/modules/juce_audio_processors/format_types/VST3_SDK")
endif()

# Default plugin formats per platform (override with -DCOMPLAB_FORMATS="VST3;Standalone" etc.)
if(APPLE)
    set(COMPLAB_DEFAULT_FORMATS VST3 AU)
elseif(WIN32)
    set(COMPLAB_DEFAULT_FORMATS VST3)
else()
    set(COMPLAB_DEFAULT_FORMATS VST3 LV2)
endif()

set(COMPLAB_FORMATS "${COMPLAB_DEFAULT_FORMATS}" CACHE STRING "Plugin formats to build")

set(_extra_plugin_args "")
if(NOT DEFINED ENV{CI})
    if(APPLE AND DEFINED ENV{HOME})
        list(APPEND _extra_plugin_args VST3_COPY_DIR "$ENV{HOME}/Library/Audio/Plug-Ins/VST3/Haba the Jut")
    elseif(UNIX AND DEFINED ENV{HOME})
        list(APPEND _extra_plugin_args VST3_COPY_DIR "$ENV{HOME}/.vst3/Haba the Jut")
    elseif(WIN32 AND DEFINED ENV{CommonProgramFiles})
        file(TO_CMAKE_PATH "$ENV{CommonProgramFiles}" _win_common_files)
        list(APPEND _extra_plugin_args VST3_COPY_DIR "${_win_common_files}/VST3/Haba the Jut")
    endif()
endif()

function(complab_add_plugin TARGET_NAME PRODUCT_NAME FOLDER_NAME PLUGIN_CODE SLUG VST3_SUBCAT)
    juce_add_plugin(${TARGET_NAME}
        VERSION                     "${PROJECT_VERSION}"
        COMPANY_NAME                "Haba the Jut"
        COMPANY_WEBSITE             "https://hagenbarz.de"
        COMPANY_EMAIL               "mail@hagenbarz.de"
        COMPANY_COPYRIGHT           "Copyright (C) Haba the Jut"
        BUNDLE_ID                   "com.HabatheJut.${SLUG}"
        IS_SYNTH                    FALSE
        NEEDS_MIDI_INPUT            FALSE
        NEEDS_MIDI_OUTPUT           FALSE
        IS_MIDI_EFFECT              FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD     ${PLUGIN_COPY_AFTER_BUILD}
        PLUGIN_MANUFACTURER_CODE    HbTJ
        PLUGIN_CODE                 ${PLUGIN_CODE}
        FORMATS                     ${COMPLAB_FORMATS}
        PRODUCT_NAME                "${PRODUCT_NAME}"
        PLUGIN_NAME                 "${PRODUCT_NAME}"
        VST3_CATEGORIES             Fx ${VST3_SUBCAT}
        LV2URI                      "https://hagenbarz.de/plugins/${SLUG}"
        AU_MAIN_TYPE                kAudioUnitType_Effect
        NEEDS_WEB_BROWSER           FALSE
        NEEDS_CURL                  FALSE
        ${_extra_plugin_args}
    )

    juce_generate_juce_header(${TARGET_NAME})

    target_sources(${TARGET_NAME}
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/plugins/${FOLDER_NAME}/Source/PluginProcessor.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/plugins/${FOLDER_NAME}/Source/PluginEditor.cpp"
    )

    target_include_directories(${TARGET_NAME}
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/plugins/${FOLDER_NAME}/Source"
            "${CMAKE_CURRENT_SOURCE_DIR}"
            ${COMPLAB_VST3_SDK_DIR}
    )

    target_compile_definitions(${TARGET_NAME}
        PUBLIC
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
            JUCE_STRICT_REFCOUNTEDPOINTER=1
            $<$<BOOL:${WIN32}>:NOMINMAX>
    )

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        target_compile_options(${TARGET_NAME} PRIVATE
            $<$<CONFIG:Release>:-fno-math-errno -fno-trapping-math>
        )
    elseif(MSVC)
        target_compile_options(${TARGET_NAME} PRIVATE /utf-8 /bigobj)
    endif()

    target_link_libraries(${TARGET_NAME}
        PRIVATE
            complab_shared
            juce::juce_audio_utils
            juce::juce_audio_processors
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )

    if(COMPLAB_ENABLE_LTO)
        target_link_libraries(${TARGET_NAME} PUBLIC juce::juce_recommended_lto_flags)
    endif()
endfunction()

# Register all 15 CompLab plugins
complab_add_plugin(CompLabOpto     "CompLab Opto"     "CompLab Opto"     clOp CompLabOpto     Dynamics)
complab_add_plugin(CompLabFET      "CompLab FET"      "CompLab FET"      clFE CompLabFET      Dynamics)
complab_add_plugin(CompLab4000     "CompLab 4000"     "CompLab 4000"     cl4K CompLab4000     Dynamics)
complab_add_plugin(CompLab2500     "CompLab 2500"     "CompLab 2500"     cl25 CompLab2500     Dynamics)
complab_add_plugin(CompLab160      "CompLab 160"      "CompLab 160"      cl16 CompLab160      Dynamics)
complab_add_plugin(CompLab670      "CompLab 670"      "CompLab 670"      cl67 CompLab670      Dynamics)
complab_add_plugin(CompLab124      "CompLab 124"      "CompLab 124"      cl12 CompLab124      Dynamics)
complab_add_plugin(CompLabMu       "CompLab Mu"       "CompLab Mu"       clMU CompLabMu       Dynamics)
complab_add_plugin(CompLabUpDown   "CompLab UpDown"   "CompLab UpDown"   clUD CompLabUpDown   Dynamics)
complab_add_plugin(CompLab33609    "CompLab 33609"    "CompLab 33609"    cl33 CompLab33609    Dynamics)
complab_add_plugin(CompLabZener    "CompLab Zener"    "CompLab Zener"    clZN CompLabZener    Dynamics)
complab_add_plugin(CompLabPWM      "CompLab PWM"      "CompLab PWM"      clPW CompLabPWM      Dynamics)
complab_add_plugin(CompLabMB4      "CompLab MB 4"     "CompLab MB 4"     clMB CompLabMB4      Dynamics)
complab_add_plugin(CompLabSpectral "CompLab Spectral" "CompLab Spectral" clSP CompLabSpectral Dynamics)
complab_add_plugin(CompLabAnalyzer "CompLab Analyzer" "CompLab Analyzer" clAN CompLabAnalyzer Analyzer)
