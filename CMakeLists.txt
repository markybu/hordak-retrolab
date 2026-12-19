cmake_minimum_required(VERSION 3.22)

project(HordakRetroLab VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# JUCE location. Point this at an existing checkout of JUCE 9.0.5, or leave the
# default and CMake fetches that exact tag during configuration.
set(HORDAK_JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/JUCE" CACHE PATH
    "Path to a JUCE 9.0.5 checkout")

if(EXISTS "${HORDAK_JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${HORDAK_JUCE_DIR}" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.5
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

#==============================================================================
# Sources shared by the plugin and the unit tests, so both compile the same code.
set(HORDAK_DSP_SOURCES
    Source/DSP/ModuleBase.cpp
    Source/DSP/ModulationEngine.cpp
    Source/DSP/NoiseEngine.cpp
    Source/DSP/TapePreamp.cpp
    Source/DSP/TapeMechanics.cpp
    Source/DSP/TapeWear.cpp
    Source/DSP/WowFlutter.cpp
    Source/DSP/TapeStop.cpp
    Source/DSP/StereoWidth.cpp
    Source/DSP/AnalogDrift.cpp
    Source/DSP/Saturation.cpp
    Source/DSP/DigitalDegradation.cpp
    Source/DSP/Codec.cpp
    Source/DSP/MagneticLoss.cpp
    Source/DSP/TapeFilter.cpp
    Source/DSP/SpaceReverb.cpp
    Source/DSP/TapeDelay.cpp
    Source/DSP/TapeCompressor.cpp
    Source/DSP/StageLevels.cpp
    Source/DSP/StereoCorrelation.cpp
    Source/DSP/MasterSection.cpp
    Source/DSP/OutputProtection.cpp
    Source/DSP/VinylEngine.cpp
    Source/DSP/SignalChain.cpp)

set(HORDAK_PARAMETER_SOURCES
    Source/Parameters/ParameterCache.cpp
    Source/Parameters/ParameterLayout.cpp
    Source/Parameters/PluginState.cpp
    Source/Parameters/PresetFile.cpp
    Source/Parameters/MidiLearn.cpp
    Source/Parameters/SnapshotController.cpp
    Source/Presets/FactoryPresets.cpp)

# Interface code that does not need the processor: the layout tables, the value text, the look and feel, the faceplates,
# the controls and the pages, and the factory preset browser (which takes the parameters, not the processor). Compiled into the tests as
# well, so the tests build the real controls. PresetBrowser, TopBar and FooterBar talk to the processor, so they are listed
# with the plugin only.
set(HORDAK_UI_SHARED_SOURCES
    Source/UI/ControlFormat.cpp
    Source/UI/ControlLayout.cpp
    Source/UI/HordakLookAndFeel.cpp
    Source/UI/CustomKnob.cpp
    Source/UI/HardwareSwitch.cpp
    Source/UI/ModuleCard.cpp
    Source/UI/PanelBase.cpp
    Source/UI/RackFaceplate.cpp
    Source/UI/ControlPages.cpp
    Source/UI/FactoryPresetBrowser.cpp
    Source/UI/GlobalBar.cpp
    Source/UI/MachinePanel.cpp
    Source/UI/MeterComponent.cpp
    Source/UI/CorrelationMeter.cpp
    Source/UI/VuMeter.cpp
    Source/UI/ValveLamp.cpp)

# JUCE 9.0.5 (juce_LookAndFeel_V2.cpp) trips GCC 13's -Wdangling-reference. The code is JUCE's,
# not ours, so the warning is switched off for GCC only. Clang has no such warning.
set(HORDAK_JUCE_GCC_FLAGS "$<$<COMPILE_LANG_AND_ID:CXX,GNU>:-Wno-dangling-reference>")

#==============================================================================
# The Hordak Records logo, shown in the top bar. It is compiled into the plugin exactly as it is in the file, so no image
# file has to sit beside the plugin. JUCE makes it available as BinaryData::hordak_records_logo_png. The 256 px file is the
# same logo scaled down; the Standalone window uses it as its icon (see PluginEditor.cpp).
juce_add_binary_data(HordakLogo
    SOURCES Resources/hordak_records_logo.png
            Resources/hordak_records_icon_256.png)

#==============================================================================
# VST3 and Standalone plugin. ICON_BIG (1024 px) and ICON_SMALL (256 px) are the same logo scaled for the icon files that
# JUCE builds on Windows and macOS. Linux gets no icon file from JUCE, which is why the Standalone window also sets its icon
# at run time.
# The company name is what a DAW shows as the vendor. The bundle identifier is pinned to the value it had when the company
# was "Hordak": JUCE would build it from the company name, and a name with a space is not a valid identifier.
juce_add_plugin(HordakRetroLab
    COMPANY_NAME                "Hordak Records"
    BUNDLE_ID                   "com.Hordak.HordakRetroLab"
    PLUGIN_MANUFACTURER_CODE    Hdrk
    PLUGIN_CODE                 Hrlb
    PRODUCT_NAME                "HORDAK RETROLAB"
    ICON_BIG                    "${CMAKE_CURRENT_SOURCE_DIR}/Resources/hordak_records_icon_1024.png"
    ICON_SMALL                  "${CMAKE_CURRENT_SOURCE_DIR}/Resources/hordak_records_icon_256.png"
    FORMATS                     VST3 Standalone
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    NEEDS_WEB_BROWSER           FALSE
    NEEDS_CURL                  FALSE)

juce_generate_juce_header(HordakRetroLab)

target_compile_options(HordakRetroLab PRIVATE ${HORDAK_JUCE_GCC_FLAGS})

target_sources(HordakRetroLab
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/UI/PresetBrowser.cpp
        Source/UI/TopBar.cpp
        Source/UI/FooterBar.cpp
        ${HORDAK_DSP_SOURCES}
        ${HORDAK_PARAMETER_SOURCES}
        ${HORDAK_UI_SHARED_SOURCES})

# The same include root as the tests: files in Source/UI reach the processor as "PluginProcessor.h" and the rest as "DSP/...".
target_include_directories(HordakRetroLab PRIVATE Source)

target_compile_definitions(HordakRetroLab
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_REPORT_APP_USAGE=0)

target_link_libraries(HordakRetroLab
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_gui_extra
        HordakLogo
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

#==============================================================================
# Unit tests: a console app with no window. Built with the plugin. Run
# build/<compiler>/HordakTests_artefacts/Release/HordakTests; exit code 0 means every test passed.
enable_testing()

juce_add_console_app(HordakTests
    PRODUCT_NAME "HordakTests")

juce_generate_juce_header(HordakTests)

target_sources(HordakTests
    PRIVATE
        Tests/DSPTests.cpp
        Tests/NoiseTests.cpp
        Tests/SaturationTests.cpp
        Tests/DigitalTests.cpp
        Tests/TapeTests.cpp
        Tests/PlaybackTests.cpp
        Tests/TapeStopTests.cpp
        Tests/MagneticLossTests.cpp
        Tests/TapeFilterTests.cpp
        Tests/SpaceReverbTests.cpp
        Tests/TapeDelayTests.cpp
        Tests/CompressorTests.cpp
        Tests/MeterTests.cpp
        Tests/MasterTests.cpp
        Tests/GlobalControlsTests.cpp
        Tests/VinylTests.cpp
        Tests/UiTests.cpp
        Tests/ParameterTests.cpp
        Tests/PresetTests.cpp
        Tests/PresetFileTests.cpp
        Tests/MidiLearnTests.cpp
        Tests/SnapshotControllerTests.cpp
        ${HORDAK_DSP_SOURCES}
        ${HORDAK_PARAMETER_SOURCES}
        ${HORDAK_UI_SHARED_SOURCES})

target_include_directories(HordakTests PRIVATE Source)

target_compile_definitions(HordakTests
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_REPORT_APP_USAGE=0)

target_link_libraries(HordakTests
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_processors
        juce::juce_core
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

target_compile_options(HordakTests PRIVATE ${HORDAK_JUCE_GCC_FLAGS})

add_test(NAME HordakTests COMMAND HordakTests)
