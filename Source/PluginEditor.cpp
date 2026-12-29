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
    const float r = size * 0.5f - (isHero ? 5.0f : 3.0f);
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    // 1. Sombra profunda bajo la perilla para que sobresalga fuerte en 3D
    const int layers = isHero ? 5 : 4;
    for (int i = layers; i >= 1; --i)
    {
        const float sp = (float) i * (isHero ? 2.8f : 1.7f);
        const float dy = (float) i * (isHero ? 2.4f : 1.5f);
        g.setColour (juce::Colours::black.withAlpha (isHero ? 0.28f : 0.30f));
        g.fillEllipse (cx - r - sp * 0.38f, cy - r + dy,
                       (r + sp * 0.38f) * 2.0f, (r + sp * 0.38f) * 2.0f);
    }

    // 2. Base circular de baquelita negra estriada (CERO plateado)
    juce::ColourGradient rimGrad (juce::Colour (0xff3c3e44), cx - r * 0.3f, cy - r * 0.9f,
                                  juce::Colour (0xff070709), cx + r * 0.4f, cy + r * 0.9f, false);
    g.setGradientFill (rimGrad);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    const float innerR = r * 0.89f;
    juce::ColourGradient baseGrad (juce::Colour (0xff27292e), cx - innerR * 0.35f, cy - innerR * 0.55f,
                                   juce::Colour (0xff08090b), cx + innerR * 0.45f, cy + innerR * 0.70f, true);
    g.setGradientFill (baseGrad);
    g.fillEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

    // Ranuras finas en el borde de la base negra
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path ring;
        ring.addEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.reduceClipRegion (ring);
        const int ticks = isHero ? 36 : 24;
        for (int i = 0; i < ticks; ++i)
        {
            const float a = angle + (float) i / (float) ticks * juce::MathConstants<float>::twoPi;
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.drawLine (cx + std::sin (a) * innerR, cy - std::cos (a) * innerR,
                        cx + std::sin (a) * r,      cy - std::cos (a) * r, isHero ? 1.5f : 1.0f);
        }
    }

    // Brillo curvo de estudio fijo en la base negra brillante
    juce::ColourGradient baseSheen (juce::Colours::white.withAlpha (0.18f), cx - innerR * 0.30f, cy - innerR * 0.65f,
                                    juce::Colours::transparentWhite, cx + innerR * 0.25f, cy + innerR * 0.10f, true);
    g.setGradientFill (baseSheen);
    g.fillEllipse (cx - innerR * 0.90f, cy - innerR * 0.90f, innerR * 1.35f, innerR * 1.15f);

    // 3. Barra / lomo central 3D negro estilo CLA-76 (gira con el ángulo, cero tapa plateada!)
    const auto rot = juce::AffineTransform::rotation (angle).translated (cx, cy);
    const float barHalfBot = innerR * 0.27f;
    const float barHalfTop = innerR * 0.15f;
    const float barBotY    = innerR * 0.88f;
    const float barTopY    = -r * 0.96f;

    juce::Path barPath;
    barPath.startNewSubPath (-barHalfTop, barTopY);
    barPath.lineTo ( barHalfTop, barTopY);
    barPath.lineTo ( barHalfBot, barBotY);
    barPath.lineTo (-barHalfBot, barBotY);
    barPath.closeSubPath();

    // Sombra proyectada por la barra alta sobre la base circular
    g.setColour (juce::Colours::black.withAlpha (0.78f));
    g.fillPath (barPath, juce::AffineTransform::rotation (angle).translated (cx + (isHero ? 4.5f : 2.5f), cy + (isHero ? 6.0f : 3.2f)));

    // Cuerpo esculpido de la barra negra (con bisel lateral para efecto 3D real)
    juce::ColourGradient barGrad (juce::Colour (0xff3e4047), -barHalfBot, 0.0f,
                                  juce::Colour (0xff0b0c0e),  barHalfBot, 0.0f, false);
    g.setGradientFill (barGrad);
    g.fillPath (barPath, rot);

    // Cresta brillante superior biselada (exacta al reflejo del CLA-76)
    juce::Path ridgePath;
    ridgePath.startNewSubPath (-barHalfTop * 0.52f, barTopY + 3.0f);
    ridgePath.lineTo ( barHalfTop * 0.52f, barTopY + 3.0f);
    ridgePath.lineTo ( barHalfBot * 0.42f, barBotY - 5.0f);
    ridgePath.lineTo (-barHalfBot * 0.42f, barBotY - 5.0f);
    ridgePath.closeSubPath();

    juce::ColourGradient ridgeGrad (juce::Colour (0xff4c4f57), 0.0f, barTopY,
                                    juce::Colour (0xff121316), 0.0f, barBotY, false);
    g.setGradientFill (ridgeGrad);
    g.fillPath (ridgePath, rot);

    // Arista de luz fina en el borde izquierdo de la barra
    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.strokePath (barPath, juce::PathStrokeType (isHero ? 1.2f : 0.8f), rot);

    // 4. Punta indicadora blanca afilada en el extremo superior de la barra (estilo CLA-76)
    const float pw = isHero ? 3.2f : 2.2f;
    const float ph = isHero ? r * 0.36f : r * 0.44f;
    juce::Path ptr;
    ptr.addRoundedRectangle (-pw * 0.5f, barTopY + 1.5f, pw, ph, 1.0f);
    g.setColour (juce::Colour (0xfff6f6f8));
    g.fillPath (ptr, rot);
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
    styleKnob (mixKnob,     "small", 100.0);
    styleKnob (attackKnob,  "small", 4.0);
    styleKnob (releaseKnob, "small", 5.0);

    bassKnob.setRange (0.0, 100.0, 1.0);
    bassKnob.setValue ((double) ((int) processor.apvts.getRawParameterValue ("bassRelief")->load() * 33),
                       juce::dontSendNotification);
    bassKnob.onValueChange = [this]
    {
        const double v = bassKnob.getValue();
        const int idx = (v < 15.0) ? 0 : (v < 45.0 ? 1 : (v < 78.0 ? 2 : 3));
        if (idx != currentBassIdx)
        {
            currentBassIdx = idx;
            if (auto* param = processor.apvts.getParameter ("bassRelief"))
                param->setValueNotifyingHost (param->convertTo0to1 ((float) idx));
        }
    };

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
    const float gr = bypassed ? 0.0f : processor.gainRedDb.load();
    displayedGrDb = gr;

    const float norm = juce::jlimit (0.0f, 1.0f, gr / 20.0f);
    const float targetDeg = -42.0f + norm * 84.0f;
    currentNeedleDeg += (targetDeg - currentNeedleDeg) * ((targetDeg > currentNeedleDeg) ? 0.30f : 0.14f);
    repaint();
}

void AN76FaceplateComponent::drawDotScale (juce::Graphics& g, juce::Point<float> c, float r, bool showNumbers) const
{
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
                g.setColour (kOffWhite);
                g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
                g.drawText (juce::String (i / 2), (int) px - 14, (int) py - 8, 28, 16, juce::Justification::centred);
            }
            else
            {
                g.setColour (kOffWhite.withAlpha (0.88f));
                g.drawEllipse (px - 2.3f, py - 2.3f, 4.6f, 4.6f, 1.3f);
            }
        }
        else
        {
            g.setColour (kDimWhite);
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
    for (int i = 6; i >= 1; --i)
    {
        const float exp = (float) i * 4.5f;
        const float yOff = (float) i * 3.4f;
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.fillRoundedRectangle (bounds.expanded (exp * 0.45f, exp * 0.35f).translated (0.0f, yOff), 24.0f);
    }

    if (meterImage.isValid())
    {
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        // Recorta el borde 3D exterior para que la ventana de cristal domine el vumetro
        auto crop = meterImage.getBounds().reduced (28, 36).withTrimmedBottom (18);
        g.drawImage (meterImage, (int) bounds.getX(), (int) bounds.getY(), (int) bounds.getWidth(), (int) bounds.getHeight(), crop.getX(), crop.getY(), crop.getWidth(), crop.getHeight());
    }

    const juce::Rectangle<float> glass (
        bounds.getX() + bounds.getWidth()  * 0.080f,
        bounds.getY() + bounds.getHeight() * 0.085f,
        bounds.getWidth()  * 0.840f,
        bounds.getHeight() * 0.680f
    );

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (glass.toNearestInt());
        juce::ColourGradient warmRim (juce::Colour (0x24ffcf88), glass.getCentreX(), glass.getBottom() + 8.0f,
                                      juce::Colours::transparentBlack, glass.getCentreX(), glass.getY(), false);
        g.setGradientFill (warmRim);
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
    g.drawText ("GR  (dB)", (int) glass.getX(), (int) glass.getBottom() - 26, (int) glass.getWidth(), 18, juce::Justification::centred);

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

void AN76FaceplateComponent::drawBadge (juce::Graphics& g, juce::Rectangle<float> bounds) const
{
    if (badgeImage.isValid())
    {
        // Logo metálico cromado 3D solo, sin caja ni fondo rojo
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageWithin (badgeImage,
                           (int) bounds.getX(), (int) bounds.getY(),
                           (int) bounds.getWidth(), (int) bounds.getHeight(),
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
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

    // 2. Placa negra rugosa wrinkle-coat fotorrealista (exacta a Magma BB Tubes)
    juce::Rectangle<float> plate { 0.0f, (float) kTopBarH, (float) getWidth(), (float) (getHeight() - kTopBarH) };
    if (wrinkleTex.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (wrinkleTex, plate, juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        g.fillRect (plate);
    }

    juce::ColourGradient topSheen (juce::Colours::white.withAlpha (0.07f), plate.getCentreX(), plate.getY(),
                                   juce::Colours::transparentWhite, plate.getCentreX(), plate.getY() + 72.0f, false);
    g.setGradientFill (topSheen);
    g.fillRect (plate.withHeight (72.0f));

    g.setColour (juce::Colour (0xffd8d8dc).withAlpha (0.80f));
    g.drawRoundedRectangle (plate.reduced (4.0f), 14.0f, 2.2f);

    // 3. Placa roja metálica cromada con logo ADID blanco (posición exacta de MAGMA)
    drawBadge (g, { 62.0f, (float) kTopBarH + 10.0f, 108.0f, 70.0f });

    // 4. Título centrado CLA 1176 (posición exacta de BB TUBES)
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (20.5f, juce::Font::bold));
    g.drawText ("CLA  1176", 394, kTopBarH + 12, 256, 22, juce::Justification::centred);

    // 5. LED indicador
    const bool active = !(processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f);
    g.setColour (juce::Colour (0xff050506));
    g.fillEllipse (38.0f, (float) kTopBarH + 36.0f, 16.0f, 16.0f);
    g.setColour (active ? juce::Colour (0xffff1a1a) : juce::Colour (0xff3a1010));
    g.fillEllipse (41.5f, (float) kTopBarH + 39.5f, 9.0f, 9.0f);

    // 6. Escalas limpias con círculos huecos alrededor de INPUT y OUTPUT
    drawDotScale (g, inputKnob.getBounds().getCentre().toFloat(),   94.0f, true);
    drawDotScale (g, outputKnob.getBounds().getCentre().toFloat(),   94.0f, true);
    drawDotScale (g, bassKnob.getBounds().getCentre().toFloat(),    40.0f, false);
    drawDotScale (g, mixKnob.getBounds().getCentre().toFloat(),     36.0f, false);
    drawDotScale (g, attackKnob.getBounds().getCentre().toFloat(),  40.0f, false);
    drawDotScale (g, releaseKnob.getBounds().getCentre().toFloat(), 40.0f, false);

    // 7. Etiquetas de las dos perillas HERO
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText ("INPUT",  inputKnob.getX() - 10,  kTopBarH + 244, inputKnob.getWidth() + 20,  24, juce::Justification::centred);
    g.drawText ("OUTPUT", outputKnob.getX() - 10, kTopBarH + 244, outputKnob.getWidth() + 20, 24, juce::Justification::centred);

    // 8. Vúmetro central 3D grande y saliente (exacto al close-up)
    drawBlackMeter (g, { 394.0f, (float) kTopBarH + 48.0f, 256.0f, 192.0f });

    // 9. Banco vertical RATIO exacto al close-up CLA-76 (20, 12, 8, 4, ALL)
    const int ratioIdx = (int) processor.apvts.getRawParameterValue ("ratio")->load();
    static constexpr const char* kRatioLbls[5] = { "20", "12", "8", "4", "ALL" };
    static constexpr int kRatioParamMap[5]     = { 3, 2, 1, 0, 4 };
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText ("RATIO", 864, kTopBarH + 40, 62, 16, juce::Justification::centred);

    g.setColour (juce::Colour (0xff060608));
    g.fillRoundedRectangle (890.0f, (float) kTopBarH + 60.0f, 34.0f, 206.0f, 4.0f);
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
        }
        else
        {
            g.setColour (isActive ? juce::Colour (0xffe8e8ec) : juce::Colour (0xff26272b));
            g.fillRoundedRectangle (rb, 2.5f);
        }

        g.setColour (isActive ? juce::Colour (0xff3b82f6) : kOffWhite);
        g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
        g.drawText (kRatioLbls[i], 848, ratioBtns[i].getY(), 38, ratioBtns[i].getHeight(), juce::Justification::centredRight);
    }

    // 10. Columna izquierda: SC HPF + TRANSFORMER cromado grande
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("0",   28, kTopBarH + 174, 22, 14, juce::Justification::centredLeft);
    g.drawText ("100", 88, kTopBarH + 174, 30, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
    g.drawText ("SC HPF", 22, kTopBarH + 190, 100, 16, juce::Justification::centred);

    const bool xfmrOn = processor.apvts.getRawParameterValue ("xfmr")->load() > 0.5f;
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText ("Off", 10,  kTopBarH + 292, 32, 16, juce::Justification::centred);
    g.drawText ("On",  102, kTopBarH + 292, 32, 16, juce::Justification::centred);
    drawChromeToggle (g, 72.0f, (float) kTopBarH + 300.0f, xfmrOn, false);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("TRANSFORMER", 12, kTopBarH + 332, 120, 16, juce::Justification::centred);

    // 11. Doble franja metálica roja horizontal a ambos lados de MIX (exacta a Magma BB Tubes)
    const float stripeY = (float) kTopBarH + 291.0f;
    g.setColour (kStripeRed);
    g.fillRect (148.0f, stripeY - 3.0f, 326.0f, 4.5f);
    g.fillRect (572.0f, stripeY - 3.0f, 350.0f, 4.5f);
    g.setColour (juce::Colour (0xff8a8e96).withAlpha (0.55f));
    g.fillRect (148.0f, stripeY + 5.0f, 326.0f, 1.5f);
    g.fillRect (572.0f, stripeY + 5.0f, 350.0f, 1.5f);

    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("Dry", 472, kTopBarH + 324, 28, 14, juce::Justification::centredLeft);
    g.drawText ("Wet", 544, kTopBarH + 324, 28, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("MIX", 492, kTopBarH + 340, 60, 16, juce::Justification::centred);

    // 12. Bracket blanco redondeado TIMING (ATTACK + RELEASE grandes 3D)
    juce::Rectangle<float> timingBox { 940.0f, (float) kTopBarH + 44.0f, 102.0f, 266.0f };
    g.setColour (kOffWhite.withAlpha (0.82f));
    g.drawRoundedRectangle (timingBox, 12.0f, 1.5f);

    g.setColour (juce::Colour (0xff18191c));
    g.fillRect (timingBox.getCentreX() - 34.0f, timingBox.getY() - 8.0f, 68.0f, 16.0f);
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
    g.drawText ("TIMING", (int) timingBox.getX(), (int) timingBox.getY() - 16, (int) timingBox.getWidth(), 18, juce::Justification::centred);

    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText ("Slow", 948,  kTopBarH + 140, 32, 14, juce::Justification::centredLeft);
    g.drawText ("Fast", 1002, kTopBarH + 140, 32, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("ATTACK", 942, kTopBarH + 158, 98, 14, juce::Justification::centred);

    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText ("Slow", 948,  kTopBarH + 266, 32, 14, juce::Justification::centredLeft);
    g.drawText ("Fast", 1002, kTopBarH + 266, 32, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("RELEASE", 942, kTopBarH + 284, 98, 14, juce::Justification::centred);

    g.setColour (kOffWhite.withAlpha (0.85f));
    g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
    g.drawText ("By Adid Nunez.", 760, kTopBarH + 318, 162, 16, juce::Justification::centredRight);
}

void AN76FaceplateComponent::resized()
{
    // Slim top bar
    presetBox.setBounds (20,  6, 200, 22);
    scaleBox.setBounds  (886, 6, 72,  22);
    bypassBtn.setBounds (968, 6, 78,  22);

    // Left column: SC HPF + big chrome TRANSFORMER toggle
    bassKnob.setBounds (35, kTopBarH + 94, 74, 74);
    xfmrHit.setBounds  (34, kTopBarH + 272, 76, 56);

    // Exact Magma symmetrical hero knobs (INPUT | 3D VU | OUTPUT)
    inputKnob.setBounds  (164, kTopBarH + 74, 152, 152);
    outputKnob.setBounds (686, kTopBarH + 74, 152, 152);

    // Exact CLA-76 vertical RATIO push-button bank (20, 12, 8, 4, ALL)
    for (int i = 0; i < 5; ++i)
        ratioBtns[i].setBounds (892, kTopBarH + 62 + i * 40, 30, 38);

    // Bottom center MIX
    mixKnob.setBounds (489, kTopBarH + 258, 66, 66);

    // Right TIMING bracket (ATTACK + RELEASE)
    attackKnob.setBounds  (954, kTopBarH + 62, 74, 74);
    releaseKnob.setBounds (954, kTopBarH + 188, 74, 74);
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
