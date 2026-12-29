#include "PluginProcessor.h"
#include "PluginEditor.h"

SertunProcessor::SertunProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createLayout())
{
    synth.addSound (new sertun::SynthSound());
    for (int i = 0; i < 16; ++i)
        synth.addVoice (new sertun::SynthVoice (params, bank));
}

void SertunProcessor::prepareToPlay (double sampleRate, int)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
    keyboardState.reset();
}

void SertunProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Notas del teclado virtual (standalone) mezcladas con el MIDI entrante
    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);

    updateParams();
    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());
}

juce::AudioProcessorValueTreeState::ParameterLayout SertunProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> list;

    auto addF = [&list] (const char* id, const char* name, float mn, float mx, float def, float skew = 1.0f)
    {
        list.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                               NormalisableRange<float> (mn, mx, 0.0f, skew),
                                                               def));
    };
    auto addI = [&list] (const char* id, const char* name, int mn, int mx, int def)
    {
        list.push_back (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, mn, mx, def));
    };
    auto addC = [&list] (const char* id, const char* name, StringArray choices, int def)
    {
        list.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, def));
    };

    const StringArray banks = sertun::WavetableBank::bankNames();

    // Oscilador A
    addC ("osc1_table", "Osc A Wavetable", banks, 0);
    addF ("osc1_pos",   "Osc A Position",  0.0f, 1.0f, 0.0f);
    addF ("osc1_level", "Osc A Level",     0.0f, 1.0f, 0.8f);
    addI ("osc1_oct",   "Osc A Octave",   -2, 2, 0);

    // Oscilador B
    addC ("osc2_table", "Osc B Wavetable", banks, 4);
    addF ("osc2_pos",   "Osc B Position",  0.0f, 1.0f, 0.5f);
    addF ("osc2_level", "Osc B Level",     0.0f, 1.0f, 0.0f);
    addI ("osc2_oct",   "Osc B Octave",   -2, 2, 0);

    // Voces
    addI ("unison", "Unison", 1, 7, 1);
    addF ("detune", "Unison Detune (cents)", 0.0f, 50.0f, 10.0f);
    addF ("gain",   "Master",                0.0f, 1.0f, 0.7f);

    // Filtro
    addC ("filter_type", "Filter Type", StringArray { "LP", "BP", "HP", "Notch" }, 0);
    addF ("cutoff",      "Cutoff",      20.0f, 20000.0f, 12000.0f, 0.3f);
    addF ("reso",        "Resonance",   0.0f, 1.0f, 0.1f);
    addF ("filter_env",  "Filter Env Amount", -1.0f, 1.0f, 0.0f);

    // Envolvente de amplitud
    addF ("amp_a", "Amp Attack",  0.001f, 5.0f, 0.01f, 0.4f);
    addF ("amp_d", "Amp Decay",   0.001f, 5.0f, 0.3f, 0.4f);
    addF ("amp_s", "Amp Sustain", 0.0f,   1.0f, 0.8f);
    addF ("amp_r", "Amp Release", 0.001f, 5.0f, 0.3f, 0.4f);

    // Envolvente de filtro
    addF ("filt_a", "Filter Attack",  0.001f, 5.0f, 0.01f, 0.4f);
    addF ("filt_d", "Filter Decay",   0.001f, 5.0f, 0.4f, 0.4f);
    addF ("filt_s", "Filter Sustain", 0.0f,   1.0f, 0.0f);
    addF ("filt_r", "Filter Release", 0.001f, 5.0f, 0.3f, 0.4f);

    // LFO
    addC ("lfo_shape",  "LFO Shape",       StringArray { "Sine", "Tri", "Saw", "Square" }, 0);
    addF ("lfo_rate",   "LFO Rate (Hz)",   0.05f, 20.0f, 1.0f, 0.4f);
    addF ("lfo_pos",    "LFO to Position", 0.0f, 1.0f, 0.0f);
    addF ("lfo_cutoff", "LFO to Cutoff",   0.0f, 1.0f, 0.0f);

    return { list.begin(), list.end() };
}

void SertunProcessor::updateParams()
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    params.tableA = juce::roundToInt (get ("osc1_table"));
    params.posA   = get ("osc1_pos");
    params.levelA = get ("osc1_level");
    params.octA   = juce::roundToInt (get ("osc1_oct"));

    params.tableB = juce::roundToInt (get ("osc2_table"));
    params.posB   = get ("osc2_pos");
    params.levelB = get ("osc2_level");
    params.octB   = juce::roundToInt (get ("osc2_oct"));

    params.unison = juce::roundToInt (get ("unison"));
    params.detune = get ("detune");
    params.gain   = get ("gain");

    params.filterType = juce::roundToInt (get ("filter_type"));
    params.cutoff     = get ("cutoff");
    params.reso       = get ("reso");
    params.filterEnv  = get ("filter_env");

    params.ampEnv.attack  = get ("amp_a");
    params.ampEnv.decay   = get ("amp_d");
    params.ampEnv.sustain = get ("amp_s");
    params.ampEnv.release = get ("amp_r");

    params.filtEnv.attack  = get ("filt_a");
    params.filtEnv.decay   = get ("filt_d");
    params.filtEnv.sustain = get ("filt_s");
    params.filtEnv.release = get ("filt_r");

    params.lfoShape    = juce::roundToInt (get ("lfo_shape"));
    params.lfoRate     = get ("lfo_rate");
    params.lfoToPos    = get ("lfo_pos");
    params.lfoToCutoff = get ("lfo_cutoff");
}

void SertunProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SertunProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SertunProcessor::createEditor()
{
    return new SertunEditor (*this);
}

// Punto de entrada que usa JUCE para los formatos VST3 y Standalone
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SertunProcessor();
}
