#pragma once
#include <JuceHeader.h>

namespace sertun
{
// Snapshot de los parámetros, actualizado una vez por bloque de audio.
struct SynthParams
{
    int   tableA = 0, tableB = 0;
    float posA = 0.0f, posB = 0.0f;
    float levelA = 0.8f, levelB = 0.0f;
    int   octA = 0, octB = 0;

    int   unison = 1;
    float detune = 10.0f;       // cents entre unísonos
    float gain = 0.7f;

    int   filterType = 0;       // 0 LP, 1 BP, 2 HP, 3 Notch
    float cutoff = 12000.0f;
    float reso = 0.1f;
    float filterEnv = 0.0f;     // -1..1

    juce::ADSR::Parameters ampEnv;
    juce::ADSR::Parameters filtEnv;

    int   lfoShape = 0;         // 0 sine, 1 tri, 2 saw, 3 square
    float lfoRate = 1.0f;
    float lfoToPos = 0.0f;
    float lfoToCutoff = 0.0f;
};
}
