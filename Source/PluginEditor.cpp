#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour kStripeRed { 0xffc81e24 };
    const juce::Colour kMeterRed  { 0xffe02424 };
    const juce::Colour kOffWhite  { 0xffececef };
    const juce::Colour kDimWhite  { 0xff9a9da3 };
    const int kTopBarH = 34;
}

// ============================================================================
// LookAndFeel: Perillas 3D piano-black esculpidas con pestaña sobresaliente
// ============================================================================
MagmaLookAndFeel::MagmaLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff121315));
    setColour (juce::ComboBox::textColourId, kOffWhite);
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3a3c42));
    setColour (juce::ComboBox::arrowColourId, kOffWhite);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff121315));
    setColour (juce::PopupMenu::textColourId, kOffWhite);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kStripeRed);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void MagmaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float startAngle, float endAngle,
                                         juce::Slider& slider)
{
    const float size = (float) juce::jmin (width, height);
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const bool isHero = (slider.getComponentID() == "hero");
    const float r = size * 0.5f - (isHero ? 2.0f : 1.5f);
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    // Sombra suave 3D realista bajo la perilla
    const int layers = isHero ? 4 : 3;
    for (int i = layers; i >= 1; --i)
    {
        const float spread = (float) i * (isHero ? 2.0f : 1.4f);
        const float yDrop  = (float) i * (isHero ? 2.2f : 1.5f);
        g.setColour (juce::Colours::black.withAlpha (isHero ? 0.24f : 0.24f));
        g.fillEllipse (cx - r * 0.86f - spread * 0.25f, cy - r * 0.86f + yDrop,
                       (r * 0.86f + spread * 0.25f) * 2.0f, (r * 0.86f + spread * 0.25f) * 2.0f);
    }

    // Perilla fotorrealista estilo Waves CLA-76 en acabado negro mate (rotación completa)
    if (knobImage.isValid())
    {
        const float drawSize = size * (isHero ? 1.06f : 1.04f);
        const float imgW = (float) knobImage.getWidth();
        const float imgH = (float) knobImage.getHeight();
        const float scaleX = drawSize / imgW;
        const float scaleY = drawSize / imgH;

        auto xf = juce::AffineTransform::translation (-imgW * 0.5f, -imgH * 0.5f)
                      .scaled (scaleX, scaleY)
                      .rotated (angle)
                      .translated (cx, cy);

        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageTransformed (knobImage, xf, false);
    }
    else
    {
        g.setColour (juce::Colour (0xff16171a));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        juce::Path needle;
        needle.addRoundedRectangle (-2.0f, -r * 0.90f, 4.0f, r * 0.55f, 1.0f);
        g.setColour (juce::Colour (0xfff6f6f8));
        g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx, cy));
    }
}
// ============================================================================
// Faceplate EXACTO de Magma BB Tubes — Solo parámetros de compresor CLA 1176
// ============================================================================
AN76FaceplateComponent::AN76FaceplateComponent (AN76BBFETAudioProcessor& p, MagmaLookAndFeel& l)
    : processor (p), laf (l)
{
    setLookAndFeel (&laf);

    wrinkleTex = juce::ImageCache::getFromMemory (BinaryData::faceplatewrinkle_jpg,
                                                  BinaryData::faceplatewrinkle_jpgSize);
    steelTex   = juce::ImageCache::getFromMemory (BinaryData::faceplatesteel_jpg,
                                                  BinaryData::faceplatesteel_jpgSize);
    silverTex  = juce::ImageCache::getFromMemory (BinaryData::faceplatesilver_jpg,
                                                  BinaryData::faceplatesilver_jpgSize);
    badgeImage = juce::ImageCache::getFromMemory (BinaryData::adidbadge_png,
                                                  BinaryData::adidbadge_pngSize);
    meterImage = juce::ImageCache::getFromMemory (BinaryData::vumeter_png,
                                                  BinaryData::vumeter_pngSize);
    toggleBaseImage = juce::ImageCache::getFromMemory (BinaryData::togglebase_png,
                                                       BinaryData::togglebase_pngSize);
    ratioOffImage = juce::ImageCache::getFromMemory (BinaryData::ratiobtnoff_png,
                                                     BinaryData::ratiobtnoff_pngSize);
    ratioOnImage  = juce::ImageCache::getFromMemory (BinaryData::ratiobtnon_png,
                                                     BinaryData::ratiobtnon_pngSize);
    laf.setKnobImage (juce::ImageCache::getFromMemory (BinaryData::knob3d_png,
                                                       BinaryData::knob3d_pngSize));

    styleKnob (inputKnob,   "hero",  5.0);
    styleKnob (outputKnob,  "hero",  5.0);
    styleKnob (bassKnob,    "small", 0.0);
    // MIX oculto de la interfaz (siempre 100% compresor puro)
    mixKnob.setVisible (false);
    styleKnob (attackKnob,  "small", 4.0);
    styleKnob (releaseKnob, "small", 5.0);

    // SC HPF oculto (reemplazado por banco vertical METER: GR / +8 / +4 / OFF)
    bassKnob.setVisible (false);

    // Banco vertical METER funcional (0=GR, 1=+8, 2=+4, 3=OFF — solo controla el vúmetro, sin mutear el audio)
    for (int i = 0; i < 4; ++i)
    {
        meterBtns[i].setAlpha (0.0f);
        meterBtns[i].onClick = [this, i]
        {
            meterMode = i;
            updateRadioVisuals();
            repaint();
        };
        addAndMakeVisible (meterBtns[i]);
    }

    xfmrHit.setAlpha (0.0f);
    xfmrHit.setClickingTogglesState (true);
    xfmrHit.onClick = [this] { repaint(); };
    addAndMakeVisible (xfmrHit);

    revHit.setAlpha (0.0f);
    revHit.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter ("rev"))
            param->setValueNotifyingHost (param->getValue() < 0.5f ? 1.0f : 0.0f);
        repaint();
    };
    addAndMakeVisible (revHit);

    // Banco vertical RATIO exacto al close-up (20, 12, 8, 4, ALL) en el faceplate
    static constexpr int kRatioParamMap[5] = { 3, 2, 1, 0, 4 };
    for (int i = 0; i < 5; ++i)
    {
        ratioBtns[i].setAlpha (0.0f);
        const int pIdx = kRatioParamMap[i];
        ratioBtns[i].onClick = [this, pIdx]
        {
            if (auto* param = processor.apvts.getParameter ("ratio"))
                param->setValueNotifyingHost (param->convertTo0to1 ((float) pIdx));
            repaint();
        };
        addAndMakeVisible (ratioBtns[i]);
    }

    presetBox.addItem ("Preset: Inicial", 1);
    presetBox.addItem ("Acordeon (Presencia)", 2);
    presetBox.addItem ("Voz Principal", 3);
    presetBox.addItem ("Tambora / Bombo", 4);
    presetBox.addItem ("Guira / Aire", 5);
    presetBox.addItem ("Mix Bus (Glue)", 6);
    presetBox.addItem ("All-Buttons Slam", 7);
    presetBox.setSelectedId (1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        processor.applyPreset (presetBox.getSelectedId() - 1);
        const int brIdx = (int) processor.apvts.getRawParameterValue ("bassRelief")->load();
        bassKnob.setValue (brIdx * 33.0, juce::dontSendNotification);
        updateRadioVisuals();
        repaint();
    };
    addAndMakeVisible (presetBox);

    skinBox.addItem ("Skin: Negro", 1);
    skinBox.addItem ("Skin: Acero", 2);
    skinBox.addItem ("Skin: Plata", 3);
    skinBox.setSelectedId (3, juce::dontSendNotification);
    skinBox.onChange = [this]
    {
        currentSkin = juce::jlimit (0, 2, skinBox.getSelectedId() - 1);
        repaint();
    };
    addAndMakeVisible (skinBox);

    scaleBox.addItem ("100%", 100);
    scaleBox.addItem ("125%", 125);
    scaleBox.addItem ("150%", 150);
    scaleBox.addItem ("175%", 175);
    scaleBox.addItem ("200%", 200);
    scaleBox.setSelectedId (100, juce::dontSendNotification);
    scaleBox.onChange = [this]
    {
        const float newScale = (float) scaleBox.getSelectedId() / 100.0f;
        if (onScaleChanged) onScaleChanged (newScale);
    };
    addAndMakeVisible (scaleBox);

    bypassBtn.setClickingTogglesState (true);
    bypassBtn.onClick = [this] { updateRadioVisuals(); repaint(); };
    addAndMakeVisible (bypassBtn);

    inputAtt   = std::make_unique<SliderAttachment> (processor.apvts, "input", inputKnob);
    outputAtt  = std::make_unique<SliderAttachment> (processor.apvts, "output", outputKnob);
    attackAtt  = std::make_unique<SliderAttachment> (processor.apvts, "attack", attackKnob);
    releaseAtt = std::make_unique<SliderAttachment> (processor.apvts, "release", releaseKnob);
    mixAtt     = std::make_unique<SliderAttachment> (processor.apvts, "mix", mixKnob);
    xfmrAtt    = std::make_unique<ButtonAttachment> (processor.apvts, "xfmr", xfmrHit);
    bypassAtt  = std::make_unique<ButtonAttachment> (processor.apvts, "bypass", bypassBtn);

    updateRadioVisuals();
}

AN76FaceplateComponent::~AN76FaceplateComponent()
{
    setLookAndFeel (nullptr);
}

void AN76FaceplateComponent::styleKnob (juce::Slider& s, const juce::String& id, double defVal)
{
    s.setComponentID (id);
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setDoubleClickReturnValue (true, defVal);
    addAndMakeVisible (s);
}

void AN76FaceplateComponent::updateRadioVisuals()
{
    const int ratioIdx = (int) processor.apvts.getRawParameterValue ("ratio")->load();
    for (int i = 0; i < 5; ++i)
    {
        const bool on = (i == ratioIdx);
        const bool isAll = (i == 4);
        ratioBtns[i].setColour (juce::TextButton::buttonColourId,
            on ? (isAll ? kStripeRed : juce::Colour (0xff3b82f6)) : juce::Colour (0xff191a1d));
        ratioBtns[i].setColour (juce::TextButton::textColourOffId,
            on ? juce::Colours::white : kDimWhite);
    }

    const bool bypassed = processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    bypassBtn.setButtonText (bypassed ? "BYPASS" : "ACTIVE");
    bypassBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c4d2e));
    bypassBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff4ade80));
    bypassBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3a1d1f));
    bypassBtn.setColour (juce::TextButton::textColourOnId, juce::Colour (0xfffca5a5));
}

void AN76FaceplateComponent::updateMeters()
{
    const bool bypassed = processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    float norm = 0.0f;

    if (meterMode == 3 || bypassed)
    {
        displayedGrDb = 0.0f;
        norm = 0.0f;
    }
    else if (meterMode == 0) // GR
    {
        const float gr = processor.gainRedDb.load();
        displayedGrDb = gr;
        norm = juce::jlimit (0.0f, 1.0f, gr / 20.0f);
    }
    else // +8 o +4 (VU de salida)
    {
        const float outDb = processor.outputLevelDb.load();
        const float refOffset = (meterMode == 1) ? 8.0f : 4.0f;
        const float vuDb = outDb + refOffset;
        displayedGrDb = vuDb;
        norm = juce::jlimit (0.0f, 1.0f, (vuDb + 20.0f) / 26.0f);
    }

    const float targetDeg = -42.0f + norm * 84.0f;
    currentNeedleDeg += (targetDeg - currentNeedleDeg) * ((targetDeg > currentNeedleDeg) ? 0.30f : 0.14f);

    // Barra LED inferior de decibelios (salida en tiempo real + peak hold suave)
    const float rawOutDb = (meterMode == 3) ? -60.0f : processor.outputLevelDb.load();
    ledLevelDb += (rawOutDb - ledLevelDb) * ((rawOutDb > ledLevelDb) ? 0.45f : 0.16f);
    if (rawOutDb >= ledPeakDb)
    {
        ledPeakDb = rawOutDb;
        ledPeakHoldTicks = 22; // ~0.73 s a 30 Hz
    }
    else if (ledPeakHoldTicks > 0)
    {
        --ledPeakHoldTicks;
    }
    else
    {
        ledPeakDb -= 0.7f;
        if (ledPeakDb < ledLevelDb) ledPeakDb = ledLevelDb;
    }

    repaint();
}

void AN76FaceplateComponent::drawDotScale (juce::Graphics& g, juce::Point<float> c, float r, bool showNumbers) const
{
    const bool isLightSkin = (currentSkin == 2);
    const juce::Colour numCol = isLightSkin ? juce::Colour (0xff12141a) : kOffWhite;
    const juce::Colour dotCol = isLightSkin ? juce::Colour (0xff262932) : kDimWhite;
    const float start = juce::degreesToRadians (-135.0f);
    const float end   = juce::degreesToRadians (135.0f);
    const int dots = showNumbers ? 21 : 17;

    for (int i = 0; i < dots; ++i)
    {
        const float t = (float) i / (float) (dots - 1);
        const float a = start + t * (end - start);
        const float px = c.x + std::sin (a) * r;
        const float py = c.y - std::cos (a) * r;

        if (showNumbers)
        {
            if (i % 2 == 0)
            {
                g.setColour (numCol);
                g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
                g.drawText (juce::String (i / 2), (int) px - 14, (int) py - 8, 28, 16, juce::Justification::centred);
            }
            else
            {
                g.setColour (numCol.withAlpha (0.88f));
                g.drawEllipse (px - 2.3f, py - 2.3f, 4.6f, 4.6f, 1.3f);
            }
        }
        else
        {
            g.setColour (dotCol);
            g.fillEllipse (px - 1.2f, py - 1.2f, 2.4f, 2.4f);
        }
    }
}

void AN76FaceplateComponent::drawChromeToggle (juce::Graphics& g, float cx, float cy, bool isOn, bool vertical) const
{
    for (int i = 3; i >= 1; --i)
    {
        const float rad = 24.0f + i * 2.5f;
        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillEllipse (cx - rad, cy - rad + i * 2.0f, rad * 2.0f, rad * 2.0f);
    }

    if (toggleBaseImage.isValid())
    {
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (toggleBaseImage,
                     juce::Rectangle<float> (cx - 24.0f, cy - 24.0f, 48.0f, 48.0f),
                     juce::RectanglePlacement::centred);
    }

    const float dx = vertical ? 0.0f : (isOn ? 22.0f : -22.0f);
    const float dy = vertical ? (isOn ? -22.0f : 22.0f) : 0.0f;

    g.setColour (juce::Colours::black.withAlpha (0.70f));
    g.drawLine (cx + 1.5f, cy + 4.5f, cx + dx + 2.0f, cy + dy + 5.5f, 10.5f);

    juce::ColourGradient shaft (juce::Colour (0xffffffff), cx - 2.0f, cy - 2.5f,
                                juce::Colour (0xff484b52), cx + dx + 2.5f, cy + dy + 2.5f, false);
    g.setGradientFill (shaft);
    g.drawLine (cx, cy, cx + dx, cy + dy, 8.0f);

    juce::ColourGradient tip (juce::Colour (0xffffffff), cx + dx - 2.5f, cy + dy - 3.0f,
                              juce::Colour (0xff70747c), cx + dx + 2.5f, cy + dy + 3.0f, true);
    g.setGradientFill (tip);
    g.fillEllipse (cx + dx - 6.2f, cy + dy - 6.2f, 12.4f, 12.4f);
}

void AN76FaceplateComponent::drawBlackMeter (juce::Graphics& g, juce::Rectangle<float> bounds) const
{
    const float corner = 24.0f;

    // 1. Hueco mecanizado 3D SUMERGIDO en la placa (sin sombra exterior saliente)
    //    Bisel inferior/derecho claro donde pega la luz y sombra profunda arriba/izquierda
    juce::ColourGradient outerLip (juce::Colour (0xe6000000), bounds.getCentreX(), bounds.getY(),
                                   juce::Colour (0x88525660), bounds.getCentreX(), bounds.getBottom(), false);
    g.setGradientFill (outerLip);
    g.drawRoundedRectangle (bounds.expanded (1.5f), corner + 1.5f, 2.6f);

    // Recorta el encaje exterior de vu-meter.png y tiñe el bisel plateado a NEGRO MATE
    juce::Path outerClip;
    outerClip.addRoundedRectangle (bounds, corner);

    if (meterImage.isValid())
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (outerClip);

        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        auto crop = meterImage.getBounds().reduced (42, 46).withTrimmedBottom (28);
        g.drawImage (meterImage,
                     (int) bounds.getX(), (int) bounds.getY(),
                     (int) bounds.getWidth(), (int) bounds.getHeight(),
                     crop.getX(), crop.getY(), crop.getWidth(), crop.getHeight());

        // Acabado negro METALICO anodizado (conserva el relieve 3D con brillo sutil metalico)
        juce::ColourGradient blackMetal (juce::Colour (0x8c1b1e24), bounds.getX(), bounds.getY(),
                                         juce::Colour (0xc4060709), bounds.getRight(), bounds.getBottom(), false);
        blackMetal.addColour (0.30, juce::Colour (0x6e2a2f38));
        blackMetal.addColour (0.58, juce::Colour (0xa80c0d10));
        g.setGradientFill (blackMetal);
        g.fillRoundedRectangle (bounds, corner);

        // 2. Sombras interiores profundas para efecto SUMERGIDO hacia adentro del chasis
        juce::ColourGradient topInset (juce::Colours::black.withAlpha (0.88f), bounds.getCentreX(), bounds.getY(),
                                       juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getY() + 26.0f, false);
        g.setGradientFill (topInset);
        g.fillRoundedRectangle (bounds, corner);

        juce::ColourGradient leftInset (juce::Colours::black.withAlpha (0.62f), bounds.getX(), bounds.getCentreY(),
                                        juce::Colours::transparentBlack, bounds.getX() + 18.0f, bounds.getCentreY(), false);
        g.setGradientFill (leftInset);
        g.fillRoundedRectangle (bounds, corner);

        juce::ColourGradient rightInset (juce::Colours::black.withAlpha (0.55f), bounds.getRight(), bounds.getCentreY(),
                                         juce::Colours::transparentBlack, bounds.getRight() - 16.0f, bounds.getCentreY(), false);
        g.setGradientFill (rightInset);
        g.fillRoundedRectangle (bounds, corner);

        // Trazo oscuro interior hundido
        g.setColour (juce::Colours::black.withAlpha (0.90f));
        g.drawRoundedRectangle (bounds.reduced (0.8f), corner - 0.8f, 3.0f);
    }

    const juce::Rectangle<float> glass (
        bounds.getX() + bounds.getWidth()  * 0.060f,
        bounds.getY() + bounds.getHeight() * 0.065f,
        bounds.getWidth()  * 0.880f,
        bounds.getHeight() * 0.740f
    );

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (glass.toNearestInt());
        juce::ColourGradient warmRim (juce::Colour (0x24ffcf88), glass.getCentreX(), glass.getBottom() + 8.0f,
                                      juce::Colours::transparentBlack, glass.getCentreX(), glass.getY(), false);
        g.setGradientFill (warmRim);
        g.fillRoundedRectangle (glass, 14.0f);

        // Sombra extra interior sobre el borde superior del cristal para mayor profundidad
        juce::ColourGradient glassTopShade (juce::Colours::black.withAlpha (0.65f), glass.getCentreX(), glass.getY(),
                                            juce::Colours::transparentBlack, glass.getCentreX(), glass.getY() + 18.0f, false);
        g.setGradientFill (glassTopShade);
        g.fillRoundedRectangle (glass, 14.0f);
    }

    const float pivotX = glass.getCentreX();
    const float pivotY = glass.getBottom() + 42.0f;
    const float innerR = glass.getHeight() * 0.80f;
    const float outerR = innerR + 6.0f;
    const float tickR  = outerR + 10.0f;

    auto drawDoubleArc = [&](float aStart, float aEnd, juce::Colour col)
    {
        juce::Path bar;
        bar.addCentredArc (pivotX, pivotY, outerR, outerR, 0.0f, aStart, aEnd, true);
        bar.addCentredArc (pivotX, pivotY, innerR, innerR, 0.0f, aEnd, aStart, false);
        bar.closeSubPath();
        g.setColour (col);
        g.strokePath (bar, juce::PathStrokeType (1.5f));
    };

    drawDoubleArc (-0.70f, 0.18f, kOffWhite.withAlpha (0.94f));
    drawDoubleArc ( 0.22f, 0.70f, kMeterRed);

    static constexpr const char* kMarks[] = { "0", "1", "2", "3", "5", "7", "10", "15", "20" };
    static constexpr float kAngles[] = { -0.72f, -0.54f, -0.36f, -0.18f, 0.0f, 0.16f, 0.34f, 0.53f, 0.72f };
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    for (int i = 0; i < 9; ++i)
    {
        const float a = kAngles[i];
        const bool isRed = (i >= 6);
        g.setColour (isRed ? kMeterRed : kOffWhite.withAlpha (0.92f));
        g.drawLine (pivotX + std::sin (a) * outerR, pivotY - std::cos (a) * outerR,
                    pivotX + std::sin (a) * tickR,  pivotY - std::cos (a) * tickR, 1.8f);

        const float tx = pivotX + std::sin (a) * (tickR + 11.0f);
        const float ty = pivotY - std::cos (a) * (tickR + 11.0f);
        g.drawText (kMarks[i], (int) tx - 14, (int) ty - 7, 28, 14, juce::Justification::centred);
    }

    const float decR = innerR - 22.0f;
    juce::Path decL, decRPath;
    decL.addCentredArc (pivotX, pivotY, decR, decR, 0.0f, -0.60f, -0.38f, true);
    decRPath.addCentredArc (pivotX, pivotY, decR, decR, 0.0f, 0.38f, 0.60f, true);
    g.setColour (kOffWhite.withAlpha (0.75f));
    g.strokePath (decL, juce::PathStrokeType (1.2f));
    g.strokePath (decRPath, juce::PathStrokeType (1.2f));
    g.fillEllipse (pivotX + std::sin (-0.60f) * decR - 2.0f, pivotY - std::cos (-0.60f) * decR - 2.0f, 4.0f, 4.0f);
    g.fillEllipse (pivotX + std::sin ( 0.60f) * decR - 2.0f, pivotY - std::cos ( 0.60f) * decR - 2.0f, 4.0f, 4.0f);

    g.setColour (kOffWhite.withAlpha (0.95f));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    const juce::String meterLabel = (meterMode == 0) ? "GR  (dB)"
                                  : (meterMode == 1) ? "OUT (+8)"
                                  : (meterMode == 2) ? "OUT (+4)"
                                                     : "OFF";
    g.drawText (meterLabel, (int) glass.getX(), (int) glass.getBottom() - 26, (int) glass.getWidth(), 18, juce::Justification::centred);

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (glass.toNearestInt());
        const float rad = juce::degreesToRadians (currentNeedleDeg);
        const float lenTotal = tickR + 2.0f;
        const float splitLen = outerR - 4.0f;

        const float sx = pivotX + std::sin (rad) * 10.0f;
        const float sy = pivotY - std::cos (rad) * 10.0f;
        const float mx = pivotX + std::sin (rad) * splitLen;
        const float my = pivotY - std::cos (rad) * splitLen;
        const float tx = pivotX + std::sin (rad) * lenTotal;
        const float ty = pivotY - std::cos (rad) * lenTotal;

        g.setColour (juce::Colours::black.withAlpha (0.60f));
        g.drawLine (sx + 1.5f, sy + 1.5f, tx + 1.5f, ty + 1.5f, 2.8f);
        g.setColour (juce::Colour (0xffb91c1c));
        g.drawLine (sx, sy, mx, my, 2.2f);
        g.setColour (juce::Colour (0xffffffff));
        g.drawLine (mx, my, tx, ty, 2.6f);
    }
}

void AN76FaceplateComponent::drawBottomLedBar (juce::Graphics& g, juce::Rectangle<float> bounds) const
{
    // Carcasa hundida oscura para la barra LED de decibelios
    g.setColour (juce::Colour (0xff07080a));
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (juce::Colour (0xff2b2e35));
    g.drawRoundedRectangle (bounds, 5.0f, 1.0f);

    const int numSegs = 24;
    const float padX = 8.0f;
    const float segGap = 3.0f;
    const float availW = bounds.getWidth() - padX * 2.0f - segGap * (float) (numSegs - 1);
    const float segW = availW / (float) numSegs;
    const float segH = bounds.getHeight() - 10.0f;
    const float segY = bounds.getY() + 5.0f;

    const float minDb = -36.0f;
    const float maxDb = 0.0f;
    const float normLvl  = juce::jlimit (0.0f, 1.0f, (ledLevelDb - minDb) / (maxDb - minDb));
    const float normPeak = juce::jlimit (0.0f, 1.0f, (ledPeakDb  - minDb) / (maxDb - minDb));
    const int litCount = (ledLevelDb <= minDb + 0.5f) ? 0 : juce::roundToInt (normLvl * (float) numSegs);
    const int peakIdx  = (ledPeakDb  <= minDb + 0.5f) ? -1 : juce::jlimit (0, numSegs - 1, juce::roundToInt (normPeak * (float) (numSegs - 1)));

    for (int i = 0; i < numSegs; ++i)
    {
        const float sx = bounds.getX() + padX + (float) i * (segW + segGap);
        juce::Rectangle<float> seg (sx, segY, segW, segH);

        const juce::Colour onCol = (i >= 20) ? juce::Colour (0xffef4444)  // Rojo (-3 a 0 dB)
                                 : (i >= 14) ? juce::Colour (0xfff59e0b)  // Ambar (-12 a -3 dB)
                                             : juce::Colour (0xff22c55e); // Verde (-36 a -12 dB)

        const bool isLit = (i < litCount) || (i == peakIdx);
        if (isLit)
        {
            g.setColour (onCol.withAlpha (0.28f));
            g.fillRoundedRectangle (seg.expanded (1.5f, 1.8f), 2.5f);
            g.setColour (onCol);
            g.fillRoundedRectangle (seg, 1.5f);
            g.setColour (juce::Colours::white.withAlpha (0.30f));
            g.fillRect (seg.withHeight (seg.getHeight() * 0.30f));
        }
        else
        {
            g.setColour (onCol.withAlpha (0.14f));
            g.fillRoundedRectangle (seg, 1.5f);
        }
    }

    // Escala de decibelios debajo de la barra LED
    static constexpr const char* kDbLbls[] = { "-36", "-24", "-12", "-6", "-3", "0 dB" };
    static constexpr float kDbPos[]        = { 0.0f, 0.333f, 0.667f, 0.833f, 0.917f, 1.0f };
    g.setColour ((currentSkin == 2) ? juce::Colour (0xff12141a) : kOffWhite.withAlpha (0.72f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    for (int i = 0; i < 6; ++i)
    {
        const float lx = bounds.getX() + padX + kDbPos[i] * (bounds.getWidth() - padX * 2.0f);
        g.drawText (kDbLbls[i], (int) lx - 18, (int) bounds.getBottom() + 2, 36, 12, juce::Justification::centred);
    }
}

void AN76FaceplateComponent::drawBadge (juce::Graphics& g, juce::Rectangle<float> bounds) const
{
    if (badgeImage.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

        // Sombra 3D realista en capas (despegada del panel negro rugoso)
        auto target = juce::RectanglePlacement (juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize)
                          .appliedTo (badgeImage.getBounds().toFloat(), bounds);

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawImage (badgeImage, target.translated (2.0f, 3.5f), juce::RectanglePlacement::stretchToFit, true);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawImage (badgeImage, target.translated (3.5f, 5.5f), juce::RectanglePlacement::stretchToFit, true);

        // Bisel metálico superior sutil para efecto 3D real
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.drawImage (badgeImage, target.translated (-0.6f, -0.8f), juce::RectanglePlacement::stretchToFit, true);

        // Logo cromado 3D principal
        g.setOpacity (1.0f);
        g.drawImage (badgeImage, target, juce::RectanglePlacement::stretchToFit, false);
    }
}

void AN76FaceplateComponent::paint (juce::Graphics& g)
{
    // 1. Barra superior ultra delgada (REV A/D, Presets, SIZE 100%-200%, ACTIVE/BYPASS)
    g.setColour (juce::Colour (0xff0c0d0f));
    g.fillRect (0, 0, getWidth(), kTopBarH);
    g.setColour (juce::Colour (0xff2b2d32));
    g.drawHorizontalLine (kTopBarH - 1, 0.0f, (float) getWidth());

    g.setColour (kDimWhite);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("SIZE", scaleBox.getX() - 32, 0, 28, kTopBarH, juce::Justification::centredRight);

    // 2. Skin seleccionable: 0 = Negro rugoso, 1 = Acero cepillado, 2 = Plata rugosa metálica
    const bool isLightSkin = (currentSkin == 2);
    const juce::Colour labelCol    = isLightSkin ? juce::Colour (0xff12141a) : kOffWhite;
    const juce::Colour subLabelCol = isLightSkin ? juce::Colour (0xff2c303a) : kDimWhite;

    juce::Rectangle<float> plate { 0.0f, (float) kTopBarH, (float) getWidth(), (float) (getHeight() - kTopBarH) };
    const juce::Image& activeTex = (currentSkin == 1) ? steelTex
                                 : (currentSkin == 2) ? silverTex
                                                      : wrinkleTex;
    if (activeTex.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (activeTex, plate, juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        g.fillRect (plate);
    }

    juce::ColourGradient topSheen (juce::Colours::white.withAlpha (isLightSkin ? 0.14f : 0.07f), plate.getCentreX(), plate.getY(),
                                   juce::Colours::transparentWhite, plate.getCentreX(), plate.getY() + 72.0f, false);
    g.setGradientFill (topSheen);
    g.fillRect (plate.withHeight (72.0f));

    g.setColour (isLightSkin ? juce::Colour (0xff2a2d34).withAlpha (0.85f)
                             : juce::Colour (0xffd8d8dc).withAlpha (0.80f));
    g.drawRoundedRectangle (plate.reduced (4.0f), 14.0f, 2.2f);

    // 3. Logo metálico cromado 3D ADID (un poco más pequeño y con relieve 3D real)
    drawBadge (g, { 68.0f, (float) kTopBarH + 16.0f, 88.0f, 56.0f });

    // 4. LED indicador
    const bool active = !(processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f);
    g.setColour (juce::Colour (0xff050506));
    g.fillEllipse (38.0f, (float) kTopBarH + 36.0f, 16.0f, 16.0f);
    g.setColour (active ? juce::Colour (0xffff1a1a) : juce::Colour (0xff3a1010));
    g.fillEllipse (41.5f, (float) kTopBarH + 39.5f, 9.0f, 9.0f);

    // 6. Escalas limpias con círculos huecos alrededor de INPUT, OUTPUT, ATTACK y RELEASE ampliadas
    drawDotScale (g, inputKnob.getBounds().getCentre().toFloat(),   86.0f, true);
    drawDotScale (g, outputKnob.getBounds().getCentre().toFloat(),   86.0f, true);
    drawDotScale (g, attackKnob.getBounds().getCentre().toFloat(),  47.0f, false);
    drawDotScale (g, releaseKnob.getBounds().getCentre().toFloat(), 47.0f, false);

    // 7. Etiquetas de las dos perillas HERO
    g.setColour (labelCol);
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText ("INPUT",  inputKnob.getBounds().getCentreX() - 75,  kTopBarH + 236, 150, 24, juce::Justification::centred);
    g.drawText ("OUTPUT", outputKnob.getBounds().getCentreX() - 75, kTopBarH + 236, 150, 24, juce::Justification::centred);

    // 8. Vúmetro central arqueado 3D sumergido negro metálico — llena todo el centro sin hueco
    drawBlackMeter (g, { 326.0f, (float) kTopBarH + 12.0f, 350.0f, 238.0f });

    // 9. Banco vertical RATIO exacto al close-up CLA-76 (20, 12, 8, 4, ALL)
    const int ratioIdx = (int) processor.apvts.getRawParameterValue ("ratio")->load();
    static constexpr const char* kRatioLbls[5] = { "20", "12", "8", "4", "ALL" };
    static constexpr int kRatioParamMap[5]     = { 3, 2, 1, 0, 4 };
    g.setColour (labelCol);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText ("RATIO", 864, kTopBarH + 40, 62, 16, juce::Justification::centred);

    g.setColour (juce::Colour (0xff060608));
    g.fillRoundedRectangle (886.0f, (float) kTopBarH + 60.0f, 42.0f, 206.0f, 4.0f);
    for (int i = 0; i < 5; ++i)
    {
        const bool isActive = (ratioIdx == kRatioParamMap[i]);
        auto rb = ratioBtns[i].getBounds().toFloat().reduced (2.0f);
        const auto& btnImg = isActive ? ratioOnImage : ratioOffImage;
        if (btnImg.isValid())
        {
            g.setOpacity (1.0f);
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (btnImg, rb, juce::RectanglePlacement::stretchToFit);

            // Velo suave mate para que los botones de RATIO queden en acabado mate
            g.setColour (isActive ? juce::Colour (0x28101216) : juce::Colour (0x4a090a0d));
            g.fillRoundedRectangle (rb, 2.5f);
        }
        else
        {
            g.setColour (isActive ? juce::Colour (0xffe8e8ec) : juce::Colour (0xff26272b));
            g.fillRoundedRectangle (rb, 2.5f);
        }

        g.setColour (isActive ? juce::Colour (0xff2563eb) : labelCol);
        g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
        g.drawText (kRatioLbls[i], 848, ratioBtns[i].getY(), 38, ratioBtns[i].getHeight(), juce::Justification::centredRight);
    }

    // 10. Columna izquierda: Banco vertical METER funcional (GR / +8 / +4 / OFF) + TRANSFORMER
    static constexpr const char* kMeterLbls[4] = { "GR", "+8", "+4", "OFF" };
    g.setColour (labelCol);
    g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
    g.drawText ("METER", 22, kTopBarH + 74, 80, 16, juce::Justification::centred);

    g.setColour (juce::Colour (0xff060608));
    g.fillRoundedRectangle (28.0f, (float) kTopBarH + 94.0f, 42.0f, 166.0f, 4.0f);
    for (int i = 0; i < 4; ++i)
    {
        const bool isActive = (meterMode == i);
        auto mb = meterBtns[i].getBounds().toFloat().reduced (2.0f);
        const auto& btnImg = isActive ? ratioOnImage : ratioOffImage;
        if (btnImg.isValid())
        {
            g.setOpacity (1.0f);
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (btnImg, mb, juce::RectanglePlacement::stretchToFit);
            g.setColour (isActive ? juce::Colour (0x28101216) : juce::Colour (0x4a090a0d));
            g.fillRoundedRectangle (mb, 2.5f);
        }
        else
        {
            g.setColour (isActive ? juce::Colour (0xffe8e8ec) : juce::Colour (0xff26272b));
            g.fillRoundedRectangle (mb, 2.5f);
        }

        const bool isOff = (i == 3);
        g.setColour (isActive ? (isOff ? kMeterRed : juce::Colour (0xff2563eb)) : labelCol);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (kMeterLbls[i], 74, meterBtns[i].getY(), 46, meterBtns[i].getHeight(), juce::Justification::centredLeft);
    }

    const bool xfmrOn = processor.apvts.getRawParameterValue ("xfmr")->load() > 0.5f;
    g.setColour (labelCol);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText ("Off", 10,  kTopBarH + 292, 32, 16, juce::Justification::centred);
    g.drawText ("On",  102, kTopBarH + 292, 32, 16, juce::Justification::centred);
    drawChromeToggle (g, 72.0f, (float) kTopBarH + 300.0f, xfmrOn, false);
    g.setColour (labelCol);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("TRANSFORMER", 12, kTopBarH + 332, 120, 16, juce::Justification::centred);

    // 11. Doble franja metálica roja horizontal continua (sin boton MIX)
    const float stripeY = (float) kTopBarH + 291.0f;
    g.setColour (kStripeRed);
    g.fillRect (148.0f, stripeY - 3.0f, 774.0f, 4.5f);
    g.setColour (juce::Colour (0xff8a8e96).withAlpha (0.55f));
    g.fillRect (148.0f, stripeY + 5.0f, 774.0f, 1.5f);

    // 12. Bracket blanco/oscuro redondeado TIMING (ATTACK + RELEASE grandes 3D)
    juce::Rectangle<float> timingBox { 940.0f, (float) kTopBarH + 44.0f, 102.0f, 266.0f };
    g.setColour (labelCol.withAlpha (0.82f));
    g.drawRoundedRectangle (timingBox, 12.0f, 1.5f);

    g.setColour (isLightSkin ? juce::Colour (0xffb2b6bd) : juce::Colour (0xff18191c));
    g.fillRect (timingBox.getCentreX() - 34.0f, timingBox.getY() - 8.0f, 68.0f, 16.0f);
    g.setColour (labelCol);
    g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
    g.drawText ("TIMING", (int) timingBox.getX(), (int) timingBox.getY() - 16, (int) timingBox.getWidth(), 18, juce::Justification::centred);

    g.setColour (subLabelCol);
    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText ("Slow", 948,  kTopBarH + 140, 32, 14, juce::Justification::centredLeft);
    g.drawText ("Fast", 1002, kTopBarH + 140, 32, 14, juce::Justification::centredRight);
    g.setColour (labelCol);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("ATTACK", 942, kTopBarH + 158, 98, 14, juce::Justification::centred);

    g.setColour (subLabelCol);
    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText ("Slow", 948,  kTopBarH + 266, 32, 14, juce::Justification::centredLeft);
    g.drawText ("Fast", 1002, kTopBarH + 266, 32, 14, juce::Justification::centredRight);
    g.setColour (labelCol);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("RELEASE", 942, kTopBarH + 284, 98, 14, juce::Justification::centred);

    // 13. Firma discreta a la izquierda + Barra LED horizontal de decibelios (dB) en el centro inferior
    g.setColour (labelCol.withAlpha (0.85f));
    g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
    g.drawText ("By Adid Nunez.", 152, kTopBarH + 324, 130, 16, juce::Justification::centredLeft);

    drawBottomLedBar (g, { 294.0f, (float) kTopBarH + 314.0f, 332.0f, 26.0f });

    // 14. Titulo CLA 1176 GRANDE en acabado PLATEADO CROMADO 3D
    const juce::Rectangle<int> titleRect (584, kTopBarH + 300, 336, 56);
    const juce::String titleText ("CLA  1176");
    juce::Font displayFont = juce::Font (juce::FontOptions ("Impact", 54.0f, juce::Font::bold)).withExtraKerningFactor (0.12f);
    if (! juce::Font::findAllTypefaceNames().contains ("Impact"))
        displayFont = juce::Font (juce::FontOptions ("Arial Black", 46.0f, juce::Font::bold)).withExtraKerningFactor (0.08f);
    g.setFont (displayFont);

    g.setColour (juce::Colours::black.withAlpha (0.90f));
    g.drawText (titleText, titleRect.translated (0, 4), juce::Justification::centredRight);
    g.setColour (juce::Colours::black.withAlpha (0.60f));
    g.drawText (titleText, titleRect.translated (2, 2), juce::Justification::centredRight);

    g.setColour (juce::Colour (0xff2b2f36));
    g.drawText (titleText, titleRect.translated (-1, -1), juce::Justification::centredRight);

    juce::ColourGradient titleGrad (juce::Colour (0xffffffff), (float) titleRect.getCentreX(), (float) titleRect.getY() + 3.0f,
                                    juce::Colour (0xff5c626d), (float) titleRect.getCentreX(), (float) titleRect.getBottom() - 4.0f, false);
    titleGrad.addColour (0.20, juce::Colour (0xffe8ecf2));
    titleGrad.addColour (0.44, juce::Colour (0xff9aa1ad));
    titleGrad.addColour (0.50, juce::Colour (0xff363a42));
    titleGrad.addColour (0.55, juce::Colour (0xffdce1e8));
    titleGrad.addColour (0.76, juce::Colour (0xfff4f7fb));
    titleGrad.addColour (0.92, juce::Colour (0xff8a919e));
    g.setGradientFill (titleGrad);
    g.drawText (titleText, titleRect, juce::Justification::centredRight);

    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawText (titleText, titleRect.translated (0, -1), juce::Justification::centredRight);
}

void AN76FaceplateComponent::resized()
{
    // Slim top bar
    presetBox.setBounds (20,  6, 188, 22);
    skinBox.setBounds   (218, 6, 118, 22);
    scaleBox.setBounds  (886, 6, 72,  22);
    bypassBtn.setBounds (968, 6, 78,  22);

    // Left column: vertical METER bank (GR / +8 / +4 / OFF) + big chrome TRANSFORMER toggle
    bassKnob.setBounds (0, 0, 0, 0);
    for (int i = 0; i < 4; ++i)
        meterBtns[i].setBounds (30, kTopBarH + 96 + i * 40, 38, 38);
    xfmrHit.setBounds  (34, kTopBarH + 272, 76, 56);

    // Perillas principales INPUT y OUTPUT grandes (144x144, >2x area visual) estilo Waves CLA-76
    inputKnob.setBounds  (152, kTopBarH + 62, 144, 144);
    outputKnob.setBounds (696, kTopBarH + 62, 144, 144);

    // Exact CLA-76 vertical RATIO push-button bank (20, 12, 8, 4, ALL) más ancho y táctil
    for (int i = 0; i < 5; ++i)
        ratioBtns[i].setBounds (888, kTopBarH + 62 + i * 40, 38, 38);

    // Bottom center MIX oculto
    mixKnob.setBounds (0, 0, 0, 0);

    // Right TIMING bracket (ATTACK + RELEASE ampliados 88x88)
    attackKnob.setBounds  (947, kTopBarH + 54, 88, 88);
    releaseKnob.setBounds (947, kTopBarH + 180, 88, 88);
}

// ============================================================================
// Editor contenedor con redimensionado libre por mouse (100% - 200%)
// ============================================================================
AN76BBFETAudioProcessorEditor::AN76BBFETAudioProcessorEditor (AN76BBFETAudioProcessor& p)
    : AudioProcessorEditor (&p), faceplate (p, laf)
{
    faceplate.setSize (kBaseWidth, kBaseHeight);
    faceplate.onScaleChanged = [this](float newScale) { applyScale (newScale); };
    addAndMakeVisible (faceplate);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) kBaseWidth / (double) kBaseHeight);
    setResizeLimits (kBaseWidth, kBaseHeight, kBaseWidth * 2, kBaseHeight * 2);

    applyScale (1.0f);
    startTimerHz (30);
}

AN76BBFETAudioProcessorEditor::~AN76BBFETAudioProcessorEditor()
{
    stopTimer();
}

void AN76BBFETAudioProcessorEditor::applyScale (float scale)
{
    currentScale = juce::jlimit (1.0f, 2.0f, scale);
    faceplate.setTransform (juce::AffineTransform::scale (currentScale));
    setSize (juce::roundToInt (kBaseWidth * currentScale),
             juce::roundToInt (kBaseHeight * currentScale));
    faceplate.scaleBox.setText (juce::String (juce::roundToInt (currentScale * 100.0f)) + "%",
                                juce::dontSendNotification);
}

void AN76BBFETAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0a0a0c));
}

void AN76BBFETAudioProcessorEditor::resized()
{
    currentScale = juce::jlimit (1.0f, 2.0f, (float) getWidth() / (float) kBaseWidth);
    faceplate.setBounds (0, 0, kBaseWidth, kBaseHeight);
    faceplate.setTransform (juce::AffineTransform::scale (currentScale));
    faceplate.scaleBox.setText (juce::String (juce::roundToInt (currentScale * 100.0f)) + "%",
                                juce::dontSendNotification);
}

void AN76BBFETAudioProcessorEditor::timerCallback()
{
    faceplate.updateMeters();
}
