#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class MagmaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MagmaLookAndFeel();
    void setKnobImage (const juce::Image& img) { knobImage = img; }
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
private:
    juce::Image knobImage;
};

class AN76FaceplateComponent : public juce::Component
{
public:
    AN76FaceplateComponent (AN76BBFETAudioProcessor& p, MagmaLookAndFeel& laf);
    ~AN76FaceplateComponent() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void updateMeters();

    juce::ComboBox scaleBox;
    std::function<void (float)> onScaleChanged;

private:
    void drawChromeToggle (juce::Graphics& g, float cx, float cy, bool isOn, bool vertical) const;
    void drawBlackMeter (juce::Graphics& g, juce::Rectangle<float> bounds, bool isBluey) const;
    void drawBadge (juce::Graphics& g, juce::Rectangle<float> bounds) const;
    void drawDotScale (juce::Graphics& g, juce::Point<float> c, float r, bool showNumbers, bool isBluey) const;
    void drawPushButton (juce::Graphics& g, juce::Rectangle<int> b, bool active, bool isRed, bool isBluey) const;

    void styleKnob (juce::Slider& s, const juce::String& id, double defVal);
    void updateRadioVisuals();

    AN76BBFETAudioProcessor& processor;
    MagmaLookAndFeel& laf;

    juce::Image wrinkleTex;
    juce::Image badgeImage;
    juce::Image meterImage;
    juce::Image toggleBaseImage;

    // ---- Main faceplate controls ----
    juce::Slider bassKnob;     // Left SC HPF (0..100)
    juce::TextButton xfmrHit;  // Left bottom big chrome toggle (48x48)

    juce::Slider inputKnob;    // Giant Left Hero (INPUT 0..10)
    juce::Slider beastKnob;    // Giant Right Hero (OUTPUT 0..10)

    // CLA-76 Vertical RATIO push-button bank (20, 12, 8, 4, ALL)
    juce::TextButton ratioBtns[5];

    // CLA-76 Vertical METER push-button bank (GR, IN, OUT, COMP OFF)
    juce::TextButton vuGrBtn;
    juce::TextButton vuInBtn;
    juce::TextButton vuOutBtn;
    juce::TextButton bypassBtn;
    int vuMode = 0; // 0 = GR, 1 = IN, 2 = OUT

    // Right TIMING bracket (big 3D ATTACK / RELEASE)
    juce::Slider attackKnob;
    juce::Slider releaseKnob;

    // Bottom bar (REVISION BLUEY / BLACKY, MIX, PRESETS, SIZE)
    juce::TextButton revBlueyBtn  { "BLUEY" };
    juce::TextButton revBlackyBtn { "BLACKY" };
    juce::Slider mixKnob;
    juce::ComboBox presetBox;

    // Meter ballistics
    float currentNeedleDeg = -42.0f;
    float displayedGrDb    = 0.0f;
    int currentBassIdx     = 0;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> inputAtt, outputAtt, attackAtt, releaseAtt, mixAtt;
    std::unique_ptr<ButtonAttachment> xfmrAtt, bypassAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AN76FaceplateComponent)
};

class AN76BBFETAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit AN76BBFETAudioProcessorEditor (AN76BBFETAudioProcessor&);
    ~AN76BBFETAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int kBaseWidth  = 1100;
    static constexpr int kBaseHeight = 420; // 376px faceplate + 44px CLA-76 bottom bar

private:
    void timerCallback() override;
    void applyScale (float scale);

    MagmaLookAndFeel laf;
    AN76FaceplateComponent faceplate;
    float currentScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AN76BBFETAudioProcessorEditor)
};
