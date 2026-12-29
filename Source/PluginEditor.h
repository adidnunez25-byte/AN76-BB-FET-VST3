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
    void generateWrinkleTexture (int width, int height);
    void drawChromeToggle (juce::Graphics& g, float cx, float cy, bool isOn, bool vertical) const;
    void drawBlackMeter (juce::Graphics& g, juce::Rectangle<float> bounds) const;
    void drawLogoExactRed (juce::Graphics& g, juce::Rectangle<float> bounds) const;
    void drawDotScale (juce::Graphics& g, juce::Point<float> c, float r, bool showNumbers) const;

    void styleKnob (juce::Slider& s, const juce::String& id, double defVal);
    void updateRadioVisuals();

    AN76BBFETAudioProcessor& processor;
    MagmaLookAndFeel& laf;

    juce::Image wrinkleTex;
    juce::Image badgeImage;
    juce::Image meterImage;
    juce::Image toggleBaseImage;

    // ---- Main faceplate controls (exact BB Tubes positions) ----
    juce::Slider sensKnob;     // Left top (-12..12)
    juce::Slider bassKnob;     // Left mid (0..100 mapped to Bass Relief OFF/80/160/250)
    juce::TextButton xfmrHit;  // Left bottom chrome toggle

    juce::Slider inputKnob;    // Giant Left Hero (0..10) - INPUT
    juce::Slider beastKnob;    // Giant Right Hero (0..10) - OUTPUT/GRIT
    juce::TextButton typeHit;  // Chrome vertical toggle Type A / Type B

    juce::Slider outKnob;      // Bottom center (-18..18 mapped to output/makeup or sens)
    juce::Slider lowKnob;      // Right Tone top (LOW)
    juce::Slider highKnob;     // Right Tone mid (HIGH)
    juce::Slider mixKnob;      // Right bottom (Dry/Wet)

    // ---- Slim Waves-style top utility bar ----
    juce::TextButton ratioBtns[5];
    juce::Slider attackKnob;
    juce::Slider releaseKnob;
    juce::TextButton tonePosBtn { "POST" };
    juce::ComboBox presetBox;
    juce::TextButton bypassBtn { "ACTIVE" };

    // Meter ballistics
    float currentNeedleDeg = -44.0f;
    float displayedGrDb    = 0.0f;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> inputAtt, outputAtt, sensAtt, attackAtt, releaseAtt;
    std::unique_ptr<SliderAttachment> lowAtt, highAtt, mixAtt;
    std::unique_ptr<ButtonAttachment> xfmrAtt, bypassAtt;

    // Helper mapping for continuous visual Bass Relief knob -> discrete parameter
    int currentBassIdx = 0;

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
    static constexpr int kBaseHeight = 414; // 34px sleek top bar + 380px exact BB Tubes faceplate

private:
    void timerCallback() override;
    void applyScale (float scale);

    MagmaLookAndFeel laf;
    AN76FaceplateComponent faceplate;
    float currentScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AN76BBFETAudioProcessorEditor)
};
