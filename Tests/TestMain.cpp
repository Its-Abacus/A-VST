#include <juce_gui_basics/juce_gui_basics.h>

int main (int, char**)
{
    // PluginProcessorSmokeTest links code that pulls in juce_gui_basics/juce_events
    // (the plugin's own editor), which expect a running JUCE message manager for
    // their Timer/Singleton bookkeeping. This RAII helper initialises and tears
    // that down cleanly so it doesn't assert on exit.
    juce::ScopedJuceInitialiser_GUI libraryInitialiser;

    juce::UnitTestRunner runner;
    runner.runAllTests();

    for (int i = 0; i < runner.getNumResults(); ++i)
        if (runner.getResult (i)->failures > 0)
            return 1;

    return 0;
}
