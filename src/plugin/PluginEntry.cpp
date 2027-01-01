#include "plugin/PluginProcessor.h"

/** Entry point called by the JUCE plugin wrappers. */
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ks::PluginProcessor();
}
