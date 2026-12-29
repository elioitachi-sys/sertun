#pragma once
#include <JuceHeader.h>
#include "SynthParams.h"
#include "WavetableBank.h"

namespace sertun
{
struct SynthSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

// Filtro state-variable TPT (Andrew Simper). Estable incluso con modulación rápida.
struct SVF
{
    float ic1 = 0.0f, ic2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, k = 1.0f;

    void setCoefficients (float cutoff, float kk, double sr) noexcept
    {
        const float g = (float) std::tan (juce::MathConstants<double>::pi * cutoff / sr);
        k  = kk;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void process (float in, float& lp, float& bp, float& hp) noexcept
    {
        const float v3 = in - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2;
        bp = v1;
        hp = in - k * v1 - v2;
    }

    void reset() noexcept { ic1 = ic2 = 0.0f; }
};

class SynthVoice : public juce::SynthesiserVoice
{
public:
    static constexpr int maxUnison = 7;

    SynthVoice (const SynthParams& p, const WavetableBank& b)
        : params (p), bank (b) {}

    bool canPlaySound (juce::SynthesiserSound* s) override
    {
        return dynamic_cast<SynthSound*> (s) != nullptr;
    }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        const double sr = getSampleRate();
        baseFreq = juce::MidiMessage::getMidiNoteInHertz (midiNote);
        vel = velocity;

        // Fases iniciales distintas por unísono para un sonido más grueso
        for (int u = 0; u < maxUnison; ++u)
        {
            phaseA[u] = std::fmod (u * 0.137, 1.0);
            phaseB[u] = std::fmod (u * 0.291, 1.0);
        }

        ampEnv.setSampleRate (sr);
        filtEnv.setSampleRate (sr);
        ampEnv.setParameters (params.ampEnv);
        filtEnv.setParameters (params.filtEnv);
        ampEnv.noteOn();
        filtEnv.noteOn();

        lfoPhase = 0.0;
        svfL.reset();
        svfR.reset();
    }

    void stopNote (float, bool allowTailOff) override
    {
        ampEnv.noteOff();
        filtEnv.noteOff();
        if (! allowTailOff || ! ampEnv.isActive())
            clearCurrentNote();
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
            return;

        const double sr = getSampleRate();
        ampEnv.setParameters (params.ampEnv);
        filtEnv.setParameters (params.filtEnv);

        const int nU = juce::jlimit (1, maxUnison, params.unison);
        const float unisonNorm = 1.0f / std::sqrt ((float) nU);

        // Detune y paneo por unísono (potencia constante)
        float ratio[maxUnison], gainL[maxUnison], gainR[maxUnison];
        for (int u = 0; u < nU; ++u)
        {
            const float off = (nU > 1) ? (2.0f * (float) u / (float) (nU - 1) - 1.0f) : 0.0f;
            ratio[u] = std::pow (2.0f, off * params.detune / 1200.0f);
            const float angle = (off + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            gainL[u] = std::cos (angle) * unisonNorm;
            gainR[u] = std::sin (angle) * unisonNorm;
        }

        const double incA = baseFreq * std::pow (2.0, params.octA) / sr;
        const double incB = baseFreq * std::pow (2.0, params.octB) / sr;
        const float levelA = params.levelA;
        const float levelB = params.levelB;
        const float cutoffMax = (float) sr * 0.45f;

        for (int n = 0; n < numSamples; ++n)
        {
            const float lfo  = nextLfo (sr);
            const float envA = ampEnv.getNextSample();
            const float envF = filtEnv.getNextSample();

            const float posA = juce::jlimit (0.0f, 1.0f, params.posA + lfo * params.lfoToPos);
            const float posB = juce::jlimit (0.0f, 1.0f, params.posB + lfo * params.lfoToPos);

            float sumL = 0.0f, sumR = 0.0f;
            for (int u = 0; u < nU; ++u)
            {
                const float a = levelA * readWave (params.tableA, posA, phaseA[u]);
                const float b = levelB * readWave (params.tableB, posB, phaseB[u]);

                phaseA[u] = wrap (phaseA[u] + incA * ratio[u]);
                phaseB[u] = wrap (phaseB[u] + incB * ratio[u]);

                const float m = a + b;
                sumL += m * gainL[u];
                sumR += m * gainR[u];
            }

            // Filtro con modulación de envolvente y LFO (en octavas)
            const float cutoff = juce::jlimit (20.0f, cutoffMax,
                                               params.cutoff * std::pow (2.0f,
                                                   envF * params.filterEnv * 4.0f
                                                   + lfo * params.lfoToCutoff * 2.0f));
            const float q = 0.707f + params.reso * 10.0f;
            svfL.setCoefficients (cutoff, 1.0f / q, sr);
            svfR.setCoefficients (cutoff, 1.0f / q, sr);

            float lpL, bpL, hpL, lpR, bpR, hpR;
            svfL.process (sumL, lpL, bpL, hpL);
            svfR.process (sumR, lpR, bpR, hpR);

            const float outL = pickOutput (lpL, bpL, hpL);
            const float outR = pickOutput (lpR, bpR, hpR);
            const float amp  = envA * vel * params.gain;

            if (out.getNumChannels() >= 2)
            {
                out.addSample (0, startSample + n, outL * amp);
                out.addSample (1, startSample + n, outR * amp);
            }
            else
            {
                out.addSample (0, startSample + n, 0.5f * (outL + outR) * amp);
            }
        }

        if (! ampEnv.isActive())
            clearCurrentNote();
    }

private:
    const SynthParams& params;
    const WavetableBank& bank;

    double baseFreq = 440.0;
    float vel = 0.0f;
    double phaseA[maxUnison] {};
    double phaseB[maxUnison] {};
    double lfoPhase = 0.0;

    juce::ADSR ampEnv, filtEnv;
    SVF svfL, svfR;

    static double wrap (double p) noexcept { return p >= 1.0 ? p - 1.0 : p; }

    // Interpolación lineal dentro del frame y entre frames consecutivos
    float readWave (int table, float pos, double phase) const noexcept
    {
        const float fpos = pos * (float) (WavetableBank::numFrames - 1);
        const int f0 = juce::jlimit (0, WavetableBank::numFrames - 1, (int) fpos);
        const int f1 = juce::jmin (f0 + 1, WavetableBank::numFrames - 1);
        const float frac = fpos - (float) f0;

        const float* A = bank.getFrame (table, f0);
        const float* B = bank.getFrame (table, f1);

        const float x = (float) phase * (float) WavetableBank::tableSize;
        const int i0 = (int) x & (WavetableBank::tableSize - 1);
        const int i1 = (i0 + 1) & (WavetableBank::tableSize - 1);
        const float t = x - std::floor (x);

        const float sa = A[i0] + (A[i1] - A[i0]) * t;
        const float sb = B[i0] + (B[i1] - B[i0]) * t;
        return sa + (sb - sa) * frac;
    }

    float nextLfo (double sr)
    {
        float v;
        switch (params.lfoShape)
        {
            case 1:  v = 4.0f * (float) std::abs (lfoPhase - 0.5) - 1.0f; break; // triángulo
            case 2:  v = 2.0f * (float) lfoPhase - 1.0f; break;                   // diente de sierra
            case 3:  v = lfoPhase < 0.5 ? 1.0f : -1.0f; break;                    // cuadrada
            default: v = (float) std::sin (juce::MathConstants<double>::twoPi * lfoPhase); break;
        }

        lfoPhase += params.lfoRate / sr;
        if (lfoPhase >= 1.0)
            lfoPhase -= 1.0;
        return v;
    }

    float pickOutput (float lp, float bp, float hp) const noexcept
    {
        switch (params.filterType)
        {
            case 1:  return bp;
            case 2:  return hp;
            case 3:  return lp + hp;
            default: return lp;
        }
    }
};
}
