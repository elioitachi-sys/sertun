#pragma once
#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <vector>

namespace sertun
{
// Banco de wavetables generado al arrancar. Cada banco tiene 8 frames de
// 2048 muestras. Los frames se interpolan entre sí según la posición.
class WavetableBank
{
public:
    static constexpr int tableSize   = 2048;
    static constexpr int numFrames   = 8;
    static constexpr int numBanks    = 5;
    static constexpr int maxHarmonic = 64;

    WavetableBank() { build(); }

    static juce::StringArray bankNames()
    {
        return { "Morph", "Stack", "Hollow", "Vowel", "Metal" };
    }

    const float* getFrame (int bank, int frame) const noexcept
    {
        const auto b = (size_t) juce::jlimit (0, numBanks - 1, bank);
        const auto f = (size_t) juce::jlimit (0, numFrames - 1, frame);
        return banks[b].data() + f * (size_t) tableSize;
    }

private:
    using Harmonics = std::array<float, maxHarmonic + 1>; // índices 1..64

    std::array<std::vector<float>, numBanks> banks;

    void build()
    {
        for (int b = 0; b < numBanks; ++b)
        {
            banks[(size_t) b].assign ((size_t) tableSize * numFrames, 0.0f);

            for (int f = 0; f < numFrames; ++f)
                renderFrame (makeHarmonics (b, f),
                             banks[(size_t) b].data() + (size_t) f * tableSize);
        }
    }

    static Harmonics makeHarmonics (int bank, int frame)
    {
        Harmonics h {};
        const float t = (float) frame / (float) (numFrames - 1);

        switch (bank)
        {
            case 0: // Morph: sine -> saw -> square -> triangle
            {
                const float x = t * 3.0f;
                const int seg = juce::jmin (2, (int) x);
                const float f = x - (float) seg;
                const Harmonics a = shape (seg);
                const Harmonics b = shape (seg + 1);
                for (int i = 1; i <= maxHarmonic; ++i)
                    h[(size_t) i] = a[(size_t) i] + (b[(size_t) i] - a[(size_t) i]) * f;
                break;
            }
            case 1: // Stack: más armónicos a medida que avanza el frame
            {
                const int n = 4 + frame * 4;
                for (int i = 1; i <= n; ++i)
                    h[(size_t) i] = 1.0f / std::pow ((float) i, 0.6f + 0.05f * (float) frame);
                break;
            }
            case 2: // Hollow: armónicos impares con caída variable
            {
                const float e = 0.5f + 0.25f * (float) frame;
                for (int i = 1; i <= maxHarmonic; i += 2)
                    h[(size_t) i] = 1.0f / std::pow ((float) i, e);
                break;
            }
            case 3: // Vowel: picos de formante que se desplazan
            {
                const float centres[3] = { 3.0f + 0.6f * frame, 7.0f + 1.2f * frame, 13.0f + 2.0f * frame };
                const float widths[3]  = { 1.2f, 1.6f, 2.2f };
                const float gains[3]   = { 1.0f, 0.6f, 0.35f };
                for (int i = 1; i <= maxHarmonic; ++i)
                    for (int k = 0; k < 3; ++k)
                    {
                        const float d = ((float) i - centres[k]) / widths[k];
                        h[(size_t) i] += gains[k] * std::exp (-0.5f * d * d);
                    }
                break;
            }
            default: // Metal: parciales pseudoaleatorios deterministas
            {
                juce::Random rng ((juce::int64) (7919 + frame * 31 + bank));
                for (int i = 1; i <= maxHarmonic; ++i)
                    h[(size_t) i] = std::pow (rng.nextFloat(), 1.0f + 0.2f * (float) frame)
                                    / std::sqrt ((float) i);
                break;
            }
        }
        return h;
    }

    // Series de Fourier de formas clásicas: 0 sine, 1 saw, 2 square, 3 triangle.
    static Harmonics shape (int idx)
    {
        Harmonics h {};
        for (int i = 1; i <= maxHarmonic; ++i)
        {
            const float fi = (float) i;
            const bool odd = (i & 1) != 0;
            float v = 0.0f;
            switch (idx)
            {
                case 0:  v = (i == 1) ? 1.0f : 0.0f; break;
                case 1:  v = (odd ? 1.0f : -1.0f) / fi; break;
                case 2:  v = odd ? 1.0f / fi : 0.0f; break;
                default: v = odd ? (((i - 1) / 2) % 2 ? -1.0f : 1.0f) / (fi * fi) : 0.0f; break;
            }
            h[(size_t) i] = v;
        }
        return h;
    }

    static void renderFrame (const Harmonics& h, float* out)
    {
        for (int i = 0; i < tableSize; ++i)
        {
            const double x = juce::MathConstants<double>::twoPi * i / tableSize;
            double s = 0.0;
            for (int k = 1; k <= maxHarmonic; ++k)
                s += h[(size_t) k] * std::sin (k * x);
            out[i] = (float) s;
        }

        float peak = 0.0f;
        for (int i = 0; i < tableSize; ++i)
            peak = juce::jmax (peak, std::abs (out[i]));
        if (peak > 0.0f)
            for (int i = 0; i < tableSize; ++i)
                out[i] /= peak;
    }
};
}
