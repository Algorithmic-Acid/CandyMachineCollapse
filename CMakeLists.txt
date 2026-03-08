cmake_minimum_required(VERSION 3.22)
project(CandyMachineCollapse VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── JUCE ──────────────────────────────────────────────────────────────────────
# Option A: local clone (recommended – run: git clone https://github.com/juce-framework/JUCE.git)
add_subdirectory(JUCE)

# Option B: FetchContent (uncomment and remove Option A if preferred)
# include(FetchContent)
# FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 7.0.12)
# FetchContent_MakeAvailable(JUCE)

# ── Plugin target ─────────────────────────────────────────────────────────────
juce_add_plugin(CandyMachineCollapse
    PLUGIN_MANUFACTURER_CODE Vvnd
    PLUGIN_CODE CMC1
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "Candy Machine Collapse"
    PLUGIN_MANUFACTURER_NAME "VoidVendor"
    COMPANY_NAME "VoidVendor"
    BUNDLE_ID "com.voidvendor.candymachinecollapse"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES "Fx" "Pitch Shift"
)

target_sources(CandyMachineCollapse
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/PresetManager.cpp
)

target_include_directories(CandyMachineCollapse PRIVATE Source)

target_compile_definitions(CandyMachineCollapse
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(CandyMachineCollapse
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

juce_generate_juce_header(CandyMachineCollapse)
