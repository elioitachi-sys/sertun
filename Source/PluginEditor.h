#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI.h"

class SertunEditor : public juce::AudioProcessorEditor
{
public:
    explicit SertunEditor (SertunProcessor&);
    ~SertunEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    static constexpr int headerHeight = 44;

    SertunProcessor& processor;
    SertunLookAndFeel laf;

    WaveView wave;
    Section oscA     { "Osc A",      2, Palette::teal };
    Section oscB     { "Osc B",      2, Palette::teal };
    Section voices   { "Voices",     3, Palette::green };
    Section filter   { "Filter",     2, Palette::orange };
    Section ampEnv   { "Amp Env",    4, Palette::violet };
    Section filtEnv  { "Filter Env", 4, Palette::orange };
    Section lfo      { "LFO",        2, Palette::violet };

    juce::MidiKeyboardComponent keyboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SertunEditor)
};
