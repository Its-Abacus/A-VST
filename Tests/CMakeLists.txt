juce_add_console_app(A-VSTTests
    PRODUCT_NAME "A-VSTTests")

target_sources(A-VSTTests PRIVATE
    TestMain.cpp
    WavetableGeneratorTests.cpp
    PluginProcessorSmokeTest.cpp
    PerformanceTest.cpp
    LFOTests.cpp
    ModulationMatrixTests.cpp
    ModulationIntegrationTest.cpp
    SynthFilterTests.cpp
    WavetableMorphAudibilityTest.cpp
    DistortionTests.cpp
    EffectsRackTests.cpp
    UserPresetTests.cpp
    CustomLfoShapeTests.cpp
    PresetsCategoryTests.cpp
    RandomizeTests.cpp)

target_include_directories(A-VSTTests PRIVATE ../Source)

target_compile_definitions(A-VSTTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1)

# Link against the plugin's own "shared code" static library (built by
# juce_add_plugin as the A-VST target) rather than recompiling
# PluginProcessor.cpp etc. here - that reuses the exact object code the real
# plugin ships, complete with the JucePlugin_* defines it needs, and avoids
# duplicate-symbol clashes with WavetableGenerator.cpp/PluginProcessor.cpp
# already compiled into that library.
target_link_libraries(A-VSTTests
    PRIVATE
        A-VST
        juce::juce_core
        juce::juce_audio_basics
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_gui_basics
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
