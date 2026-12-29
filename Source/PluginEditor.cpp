#include "PluginEditor.h"

SertunEditor::SertunEditor (SertunProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      wave (p.getBank(), p.apvts),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&laf);

    auto& apvts = p.apvts;
    const auto banks = sertun::WavetableBank::bankNames();

    oscA.add (std::make_unique<Selector> (apvts, "osc1_table", "Wavetable", banks));
    oscA.add (std::make_unique<Knob> (apvts, "osc1_pos",   "Position"));
    oscA.add (std::make_unique<Knob> (apvts, "osc1_level", "Level"));
    oscA.add (std::make_unique<Knob> (apvts, "osc1_oct",   "Octave"));

    oscB.add (std::make_unique<Selector> (apvts, "osc2_table", "Wavetable", banks));
    oscB.add (std::make_unique<Knob> (apvts, "osc2_pos",   "Position"));
    oscB.add (std::make_unique<Knob> (apvts, "osc2_level", "Level"));
    oscB.add (std::make_unique<Knob> (apvts, "osc2_oct",   "Octave"));

    voices.add (std::make_unique<Knob> (apvts, "unison", "Unison"));
    voices.add (std::make_unique<Knob> (apvts, "detune", "Detune"));
    voices.add (std::make_unique<Knob> (apvts, "gain",   "Master"));

    filter.add (std::make_unique<Selector> (apvts, "filter_type", "Type",
                                            juce::StringArray { "LP", "BP", "HP", "Notch" }));
    filter.add (std::make_unique<Knob> (apvts, "cutoff",     "Cutoff"));
    filter.add (std::make_unique<Knob> (apvts, "reso",       "Resonance"));
    filter.add (std::make_unique<Knob> (apvts, "filter_env", "Env Amt"));

    ampEnv.add (std::make_unique<Knob> (apvts, "amp_a", "A"));
    ampEnv.add (std::make_unique<Knob> (apvts, "amp_d", "D"));
    ampEnv.add (std::make_unique<Knob> (apvts, "amp_s", "S"));
    ampEnv.add (std::make_unique<Knob> (apvts, "amp_r", "R"));

    filtEnv.add (std::make_unique<Knob> (apvts, "filt_a", "A"));
    filtEnv.add (std::make_unique<Knob> (apvts, "filt_d", "D"));
    filtEnv.add (std::make_unique<Knob> (apvts, "filt_s", "S"));
    filtEnv.add (std::make_unique<Knob> (apvts, "filt_r", "R"));

    lfo.add (std::make_unique<Selector> (apvts, "lfo_shape", "Shape",
                                         juce::StringArray { "Sine", "Tri", "Saw", "Square" }));
    lfo.add (std::make_unique<Knob> (apvts, "lfo_rate",   "Rate"));
    lfo.add (std::make_unique<Knob> (apvts, "lfo_pos",    "> Pos"));
    lfo.add (std::make_unique<Knob> (apvts, "lfo_cutoff", "> Cutoff"));

    for (auto* s : { &oscA, &oscB, &voices, &filter, &ampEnv, &filtEnv, &lfo })
        addAndMakeVisible (*s);

    addAndMakeVisible (wave);
    addAndMakeVisible (keyboard);

    keyboard.setAvailableRange (36, 96);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, Palette::teal);

    setSize (980, 680);
}

SertunEditor::~SertunEditor()
{
    setLookAndFeel (nullptr);
}

void SertunEditor::paint (juce::Graphics& g)
{
    g.fillAll (Palette::bg);

    auto header = getLocalBounds().removeFromTop (headerHeight);

    g.setColour (Palette::teal);
    g.setFont (juce::Font (22.0f, juce::Font::bold));
    g.drawText ("sertun", header.reduced (16, 0).removeFromLeft (110), juce::Justification::centredLeft);

    g.setColour (Palette::dim);
    g.setFont (juce::Font (12.0f));
    g.drawText ("wavetable synth  //  FL Studio VST3", header.reduced (130, 0), juce::Justification::centredLeft);

    g.setColour (Palette::edge);
    g.fillRect (header.removeFromBottom (1));
}

void SertunEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (headerHeight).reduced (10);

    keyboard.setBounds (area.removeFromBottom (80));
    area.removeFromBottom (10);

    auto left  = area.removeFromLeft (300);
    auto right = area.removeFromRight (300);
    area.removeFromLeft (10);
    area.removeFromRight (10);
    auto mid = area;

    const int half = (left.getHeight() - 10) / 2;
    oscA.setBounds (left.removeFromTop (half));
    left.removeFromTop (10);
    oscB.setBounds (left);

    ampEnv.setBounds (right.removeFromTop (160));
    right.removeFromTop (10);
    filtEnv.setBounds (right.removeFromTop (160));
    right.removeFromTop (10);
    lfo.setBounds (right);

    wave.setBounds (mid.removeFromTop (190));
    mid.removeFromTop (10);
    filter.setBounds (mid.removeFromTop (200));
    mid.removeFromTop (10);
    voices.setBounds (mid);
}
