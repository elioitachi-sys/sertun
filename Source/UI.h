#pragma once
#include <JuceHeader.h>
#include "WavetableBank.h"

// Paleta oscura con acentos teal, naranja, violeta y verde
namespace Palette
{
    inline const juce::Colour bg     (0xff121419u);
    inline const juce::Colour panel  (0xff1b1e26u);
    inline const juce::Colour field  (0xff0f1116u);
    inline const juce::Colour edge   (0xff2a2f3au);
    inline const juce::Colour text   (0xffdfe4ecu);
    inline const juce::Colour dim    (0xff7f8898u);
    inline const juce::Colour teal   (0xff3fe6c6u);
    inline const juce::Colour orange (0xffff9d45u);
    inline const juce::Colour violet (0xffa58bffu);
    inline const juce::Colour green  (0xff9be15du);
}

class SertunLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SertunLookAndFeel()
    {
        setColour (juce::ComboBox::backgroundColourId, Palette::field);
        setColour (juce::ComboBox::textColourId, Palette::text);
        setColour (juce::PopupMenu::backgroundColourId, Palette::panel);
        setColour (juce::PopupMenu::textColourId, Palette::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette::teal.withAlpha (0.25f));
        setColour (juce::PopupMenu::highlightedTextColourId, Palette::text);
        setColour (juce::Slider::textBoxTextColourId, Palette::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, Palette::field);
        setColour (juce::Slider::rotarySliderOutlineColourId, Palette::edge);
        setColour (juce::Slider::rotarySliderFillColourId, Palette::teal);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = startAngle + sliderPos * (endAngle - startAngle);

        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        const auto track  = slider.findColour (juce::Slider::rotarySliderOutlineColourId);
        const auto stroke = juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

        juce::Path bgArc;
        bgArc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour (track);
        g.strokePath (bgArc, stroke);

        juce::Path valArc;
        valArc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (accent);
        g.strokePath (valArc, stroke);

        const float bodyR = radius * 0.68f;
        g.setColour (Palette::field);
        g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        juce::Path needle;
        needle.addRoundedRectangle (-1.5f, -radius * 0.9f, 3.0f, radius * 0.5f, 1.5f);
        g.setColour (accent);
        g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    }
};

// Base de los controles que pueden recibir el color de acento de su sección
class Control : public juce::Component
{
public:
    virtual void setAccent (juce::Colour) = 0;
};

class Knob : public Control
{
public:
    Knob (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramID, const juce::String& text)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 58, 14);

        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, Palette::dim);

        addAndMakeVisible (label);
        addAndMakeVisible (slider);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramID, slider);
    }

    void setAccent (juce::Colour c) override
    {
        slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        label.setBounds (area.removeFromTop (14));
        slider.setBounds (area);
    }

private:
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class Selector : public Control
{
public:
    Selector (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramID,
              const juce::String& text, const juce::StringArray& choices)
    {
        combo.addItemList (choices, 1);

        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, Palette::dim);

        addAndMakeVisible (label);
        addAndMakeVisible (combo);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, paramID, combo);
    }

    void setAccent (juce::Colour c) override
    {
        combo.setColour (juce::ComboBox::outlineColourId, c.withAlpha (0.5f));
        combo.setColour (juce::ComboBox::arrowColourId, c);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        label.setBounds (area.removeFromTop (14));
        combo.setBounds (area.reduced (6, 0).withSizeKeepingCentre (area.getWidth() - 12, 24));
    }

private:
    juce::ComboBox combo;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

// Panel con título y cuadrícula de controles
class Section : public juce::Component
{
public:
    Section (juce::String t, int numCols, juce::Colour c)
        : title (std::move (t)), cols (numCols), accent (c) {}

    void add (std::unique_ptr<Control> control)
    {
        control->setAccent (accent);
        addAndMakeVisible (*control);
        items.push_back (std::move (control));
    }

    void paint (juce::Graphics& g) override
    {
        auto area = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (Palette::panel);
        g.fillRoundedRectangle (area, 10.0f);
        g.setColour (accent.withAlpha (0.35f));
        g.drawRoundedRectangle (area, 10.0f, 1.0f);

        g.setColour (accent);
        g.setFont (juce::Font (12.0f, juce::Font::bold));
        g.drawText (title.toUpperCase(),
                    getLocalBounds().reduced (12, 0).removeFromTop (20),
                    juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (8, 6).withTrimmedTop (18);
        const int n = (int) items.size();
        if (n == 0)
            return;

        const int rows = (n + cols - 1) / cols;
        const int cw = area.getWidth() / cols;
        const int rh = area.getHeight() / rows;

        for (int i = 0; i < n; ++i)
            items[(size_t) i]->setBounds (area.getX() + (i % cols) * cw,
                                          area.getY() + (i / cols) * rh,
                                          cw, rh);
    }

private:
    juce::String title;
    int cols;
    juce::Colour accent;
    std::vector<std::unique_ptr<Control>> items;
};

// Visor del frame activo de cada oscilador, se actualiza 30 veces por segundo
class WaveView : public juce::Component, private juce::Timer
{
public:
    WaveView (const sertun::WavetableBank& b, juce::AudioProcessorValueTreeState& a)
        : bank (b), apvts (a)
    {
        startTimerHz (30);
    }

    ~WaveView() override { stopTimer(); }

    void paint (juce::Graphics& g) override
    {
        auto area = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (Palette::panel);
        g.fillRoundedRectangle (area, 10.0f);
        g.setColour (Palette::edge);
        g.drawRoundedRectangle (area, 10.0f, 1.0f);

        g.setColour (Palette::dim);
        g.setFont (juce::Font (11.0f));
        g.drawText ("OSC A  /  OSC B",
                    area.reduced (12.0f, 6.0f).removeFromTop (16).toNearestInt(),
                    juce::Justification::centredLeft);

        auto inner = area.reduced (16.0f, 26.0f);
        g.setColour (Palette::edge);
        g.drawHorizontalLine ((int) inner.getCentreY(), inner.getX(), inner.getRight());

        drawTable (g, inner, "osc1_table", "osc1_pos", Palette::teal, 1.0f);

        if (apvts.getRawParameterValue ("osc2_level")->load() > 0.001f)
            drawTable (g, inner, "osc2_table", "osc2_pos", Palette::orange, 0.7f);
    }

private:
    const sertun::WavetableBank& bank;
    juce::AudioProcessorValueTreeState& apvts;

    void timerCallback() override { repaint(); }

    void drawTable (juce::Graphics& g, juce::Rectangle<float> r, const char* tableId,
                    const char* posId, juce::Colour c, float alpha)
    {
        using W = sertun::WavetableBank;
        const int table = juce::roundToInt (apvts.getRawParameterValue (tableId)->load());
        const float pos = apvts.getRawParameterValue (posId)->load();

        const float fpos = pos * (float) (W::numFrames - 1);
        const int f0 = juce::jlimit (0, W::numFrames - 1, (int) fpos);
        const int f1 = juce::jmin (f0 + 1, W::numFrames - 1);
        const float frac = fpos - (float) f0;

        const float* A = bank.getFrame (table, f0);
        const float* B = bank.getFrame (table, f1);

        const int steps = juce::jmax (2, (int) r.getWidth());
        juce::Path path;
        for (int i = 0; i <= steps; ++i)
        {
            const int idx = juce::jmin (W::tableSize - 1, (int) ((float) i / (float) steps * (float) W::tableSize));
            const float v = A[idx] + (B[idx] - A[idx]) * frac;
            const float x = r.getX() + r.getWidth() * (float) i / (float) steps;
            const float y = r.getCentreY() - v * r.getHeight() * 0.45f;

            if (i == 0)
                path.startNewSubPath (x, y);
            else
                path.lineTo (x, y);
        }

        g.setColour (c.withAlpha (alpha));
        g.strokePath (path, juce::PathStrokeType (1.8f));
    }
};
