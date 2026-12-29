#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class AN76LookAndFeel : public juce::LookAndFeel_V4
{
public:
    AN76LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
};

class AN76FaceplateComponent : public juce::Component
{
public:
    AN76FaceplateComponent (AN76BBFETAudioProcessor& p, AN76LookAndFeel& laf);
    ~AN76FaceplateComponent() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void updateMeters();

    juce::ComboBox scaleBox;
    std::function<void (float)> onScaleChanged;

private:
    void drawScrew (juce::Graphics& g, float cx, float cy) const;
    void drawVUMeter (juce::Graphics& g, juce::Rectangle<float> bounds) const;
    void drawMacroGlow (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour colour) const;
    void drawLogoExactRed (juce::Graphics& g, juce::Rectangle<float> bounds) const;

    void styleSmallKnob (juce::Slider& s, const juce::String& name);
    void styleChoiceButton (juce::TextButton& b, bool isAll = false);
    void updateRadioVisuals();

    AN76BBFETAudioProcessor& processor;
    AN76LookAndFeel& laf;

    juce::Image redLogoImage;

    // Macros centrales (estilo BB Tubes)
    juce::Slider inputKnob;
    juce::Slider outputKnob;

    // Controles secundarios
    juce::Slider sensKnob;
    juce::Slider attackKnob;
    juce::Slider releaseKnob;
    juce::Slider lowKnob;
    juce::Slider highKnob;
    juce::Slider mixKnob;

    // Ratios 1176
    juce::TextButton ratioBtns[5];

    // Revision FET (REV A / REV D)
    juce::TextButton revABtn { "REV A · Blue" };
    juce::TextButton revDBtn { "REV D · Black" };

    // Bass Relief (Sidechain HPF)
    juce::TextButton brBtns[4];

    // Tono Pre/Post, Transformador, Bypass
    juce::TextButton tonePosBtn { "POST" };
    juce::TextButton xfmrBtn    { "ON" };
    juce::TextButton bypassBtn  { "ACTIVE" };

    // Medidor VU modos
    juce::TextButton vuInBtn  { "IN" };
    juce::TextButton vuGrBtn  { "GR" };
    juce::TextButton vuOutBtn { "OUT" };
    int vuMode = 1; // 0 = IN, 1 = GR, 2 = OUT

    // Selector de presets
    juce::ComboBox presetBox;

    // Estado visual de la aguja VU
    float currentNeedleDeg = 22.0f;
    float displayedGrDb    = 0.0f;

    // Attachments
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> inputAtt, outputAtt, sensAtt, attackAtt, releaseAtt;
    std::unique_ptr<SliderAttachment> lowAtt, highAtt, mixAtt;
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

    static constexpr int kBaseWidth  = 960;
    static constexpr int kBaseHeight = 560;

private:
    void timerCallback() override;
    void applyScale (float scale);

    AN76LookAndFeel laf;
    AN76FaceplateComponent faceplate;
    float currentScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AN76BBFETAudioProcessorEditor)
};
