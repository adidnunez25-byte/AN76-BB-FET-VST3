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
    void drawBlackMeter (juce::Graphics& g, juce::Rectangle<float> bounds) const;
    void drawBottomLedBar (juce::Graphics& g, juce::Rectangle<float> bounds) const;
    void drawBadge (juce::Graphics& g, juce::Rectangle<float> bounds) const;
    void drawDotScale (juce::Graphics& g, juce::Point<float> c, float r, bool showNumbers) const;

    void styleKnob (juce::Slider& s, const juce::String& id, double defVal);
    void updateRadioVisuals();

    AN76BBFETAudioProcessor& processor;
    MagmaLookAndFeel& laf;

    juce::Image wrinkleTex;
    juce::Image steelTex;
    juce::Image silverTex;
    int currentSkin = 2; // 0 = Negro, 1 = Acero, 2 = Plata (default!)
    juce::Image badgeImage;
    juce::Image meterImage;
    juce::Image toggleBaseImage;
    juce::Image ratioOffImage;
    juce::Image ratioOnImage;

    // ---- Main faceplate controls (exact Magma BB Tubes horizontal layout) ----
    juce::Slider bassKnob;     // Left: SC HPF (0..100)
    juce::TextButton xfmrHit;  // Left bottom: big chrome TRANSFORMER toggle

    juce::Slider inputKnob;    // Left Hero: INPUT (0..10)
    juce::Slider outputKnob;   // Right Hero: OUTPUT (0..10)
    juce::TextButton revHit;   // Vertical chrome toggle: REV A / REV D

    juce::Slider mixKnob;      // Bottom center between red stripes: MIX (Dry/Wet)

    juce::Slider attackKnob;   // Right TIMING bracket top: ATTACK
    juce::Slider releaseKnob;  // Right TIMING bracket bottom: RELEASE

    // ---- Slim top utility bar (only pure compressor controls) ----
    juce::TextButton ratioBtns[5];
    juce::TextButton meterBtns[4]; // GR / +8 / +4 / OFF (replaces SC HPF)
    int meterMode = 0;             // 0=GR, 1=+8, 2=+4, 3=OFF
    juce::ComboBox presetBox;
    juce::ComboBox skinBox;
    juce::TextButton bypassBtn { "ACTIVE" };

    float currentNeedleDeg = -42.0f;
    float displayedGrDb    = 0.0f;
    float ledLevelDb       = -60.0f;
    float ledPeakDb        = -60.0f;
    int   ledPeakHoldTicks = 0;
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

    static constexpr int kBaseWidth  = 1060;
    static constexpr int kBaseHeight = 414; // 34px slim top bar + 380px exact Magma faceplate

private:
    void timerCallback() override;
    void applyScale (float scale);

    MagmaLookAndFeel laf;
    AN76FaceplateComponent faceplate;
    float currentScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AN76BBFETAudioProcessorEditor)
};
