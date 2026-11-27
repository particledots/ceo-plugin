# CeoCheck: a console program that runs the plugin layer (controls, saved state, hosting, the panel) without a host,
# and writes pictures of the panel. It compiles the plugin's own source files, so what it checks is what Logic gets.
# Not part of the plugin; the build workflow runs it on every push.

juce_add_binary_data(CeoCheckFonts SOURCES
    ../plugin/Fonts/SpaceGrotesk-Regular.ttf
    ../plugin/Fonts/SpaceGrotesk-Medium.ttf
    ../plugin/Fonts/Marcellus-Regular.ttf
    ../plugin/Fonts/DidactGothic-Regular.ttf
)

juce_add_console_app(CeoCheck PRODUCT_NAME "CeoCheck")

target_sources(CeoCheck PRIVATE
    Check.cpp
    ../plugin/Source/Parameters.cpp
    ../plugin/Source/PluginProcessor.cpp
    ../plugin/Source/PluginEditor.cpp
    ../plugin/Source/CeoLookAndFeel.cpp
    ../plugin/Source/CeoControls.cpp
    ../plugin/Source/StreamDisplay.cpp
    ../plugin/Source/CeoArt.cpp
    ../plugin/Source/ReduceMotion.cpp
)

if(APPLE)
    set_source_files_properties(../plugin/Source/ReduceMotion.cpp PROPERTIES COMPILE_FLAGS "-x objective-c++")
endif()

target_include_directories(CeoCheck PRIVATE ../plugin/Source)

target_compile_definitions(CeoCheck PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_ALSA=0
    JUCE_JACK=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    CEO_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden"
    JucePlugin_Name="Lexr"
    JucePlugin_VersionString="${PROJECT_VERSION}"
)

target_link_libraries(CeoCheck
    PRIVATE
        ceo_engine
        CeoCheckFonts
        juce::juce_audio_processors
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
