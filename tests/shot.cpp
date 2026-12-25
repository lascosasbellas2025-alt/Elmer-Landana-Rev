#include <juce_audio_utils/juce_audio_utils.h>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
int main(){ juce::ScopedJuceInitialiser_GUI init; std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    std::unique_ptr<juce::AudioProcessorEditor> e(p->createEditor());
    juce::File f("/home/claude/shot.png"); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(e->createComponentSnapshot(e->getLocalBounds()),o); }
