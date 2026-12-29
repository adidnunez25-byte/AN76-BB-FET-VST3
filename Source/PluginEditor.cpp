#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour kStripeRed   { 0xffc81e24 };
    const juce::Colour kMeterRed    { 0xffe02424 };
    const juce::Colour kBlueyAccent { 0xff2b7fff };
    const juce::Colour kOffWhite    { 0xffececef };
    const juce::Colour kDimWhite    { 0xff9a9da3 };
    const int kBottomBarH = 44;
}

// ============================================================================
// LookAndFeel: Perillas 3D piano-black esculpidas con alto relieve real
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
    const bool isTiny = (slider.getComponentID() == "tiny");
    const float r = size * 0.5f - (isHero ? 3.0f : (isTiny ? 1.0f : 2.0f));

    // Sombra 3D profunda en capas
    const int layers = isHero ? 6 : (isTiny ? 2 : 4);
    for (int i = layers; i >= 1; --i)
    {
        const float spread = (float) i * (isHero ? 3.8f : 2.0f);
        const float yDrop  = (float) i * (isHero ? 3.0f : 1.5f);
        g.setColour (juce::Colours::black.withAlpha (isHero ? 0.28f : 0.30f));
        g.fillEllipse (cx - r - spread * 0.42f, cy - r + yDrop,
                       (r + spread * 0.42f) * 2.0f, (r + spread * 0.42f) * 2.0f);
    }

    if (knobImage.isValid())
    {
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (knobImage,
                     juce::Rectangle<float> (cx - r, cy - r, r * 2.0f, r * 2.0f),
                     juce::RectanglePlacement::centred);
    }
    else
    {
        g.setColour (juce::Colour (0xff101114));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    }

    // Pestaña 3D + línea blanca afilada sobresaliendo del borde (exacta a la referencia)
    const float innerR = r * 0.80f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float lineW = isHero ? 3.5f : (isTiny ? 1.6f : 2.5f);
    const float lineLen = innerR * (isHero ? 0.90f : 0.82f);

    if (isHero)
    {
        juce::Path tab;
        tab.addRoundedRectangle (-5.5f, -r - 5.0f, 11.0f, 15.0f, 3.0f);
        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.fillPath (tab, juce::AffineTransform::rotation (angle).translated (cx + 1.0f, cy + 2.0f));
        g.setColour (juce::Colour (0xff232428));
        g.fillPath (tab, juce::AffineTransform::rotation (angle).translated (cx, cy));
        g.setColour (juce::Colour (0xff787b82).withAlpha (0.65f));
        g.strokePath (tab, juce::PathStrokeType (1.0f), juce::AffineTransform::rotation (angle).translated (cx, cy));
    }

    juce::Path needle;
    needle.addRoundedRectangle (-lineW * 0.5f, (isHero ? -r - 2.0f : -innerR + 2.0f), lineW, lineLen, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx + 1.2f, cy + 1.6f));
    g.setColour (juce::Colour (0xfff6f6f8));
    g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

// ============================================================================
// Faceplate CLA 1176 (Magma 3D hardware + banco RATIO/METER + BLUEY/BLACKY)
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
    laf.setKnobImage (juce::ImageCache::getFromMemory (BinaryData::knob3d_png,
                                                       BinaryData::knob3d_pngSize));

    // Perillas principales
    styleKnob (inputKnob,   "hero",  5.0);
    styleKnob (beastKnob,   "hero",  5.0);
    styleKnob (bassKnob,    "small", 0.0);
    styleKnob (attackKnob,  "small", 4.0);
    styleKnob (releaseKnob, "small", 5.0);
    styleKnob (mixKnob,     "tiny",  100.0);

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

    // Switch cromado grande TRANSFORMER
    xfmrHit.setAlpha (0.0f);
    xfmrHit.setClickingTogglesState (true);
    xfmrHit.onClick = [this] { repaint(); };
    addAndMakeVisible (xfmrHit);

    // Banco vertical de botones RATIO estilo CLA-76 (orden exacto: 20, 12, 8, 4, ALL)
    // Mapeo al parámetro APVTS: 0=4:1, 1=8:1, 2=12:1, 3=20:1, 4=ALL
    static constexpr int kRatioParamMap[5] = { 3, 2, 1, 0, 4 };
    for (int i = 0; i < 5; ++i)
    {
        ratioBtns[i].setAlpha (0.0f); // Los dibujamos en 3D realista dentro de paint()
        const int pIdx = kRatioParamMap[i];
        ratioBtns[i].onClick = [this, pIdx]
        {
            if (auto* param = processor.apvts.getParameter ("ratio"))
                param->setValueNotifyingHost (param->convertTo0to1 ((float) pIdx));
            repaint();
        };
        addAndMakeVisible (ratioBtns[i]);
    }

    // Banco vertical de botones METER estilo CLA-76 (GR, IN, OUT, COMP OFF)
    auto setupVuBtn = [this](juce::TextButton& b, int mode)
    {
        b.setAlpha (0.0f);
        b.onClick = [this, mode] { vuMode = mode; repaint(); };
        addAndMakeVisible (b);
    };
    setupVuBtn (vuGrBtn,  0);
    setupVuBtn (vuInBtn,  1);
    setupVuBtn (vuOutBtn, 2);

    bypassBtn.setAlpha (0.0f);
    bypassBtn.setClickingTogglesState (true);
    bypassBtn.onClick = [this] { repaint(); };
    addAndMakeVisible (bypassBtn);

    // Barra inferior CLA-76: REVISION BLUEY (azul) / BLACKY (negro)
    revBlueyBtn.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter ("rev"))
            param->setValueNotifyingHost (0.0f); // 0 = REV A / BLUEY
        updateRadioVisuals();
        repaint();
    };
    revBlackyBtn.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter ("rev"))
            param->setValueNotifyingHost (1.0f); // 1 = REV D / BLACKY
        updateRadioVisuals();
        repaint();
    };
    addAndMakeVisible (revBlueyBtn);
    addAndMakeVisible (revBlackyBtn);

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

    inputAtt   = std::make_unique<SliderAttachment> (processor.apvts, "input", inputKnob);
    outputAtt  = std::make_unique<SliderAttachment> (processor.apvts, "output", beastKnob);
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
    const bool isBluey = ((int) processor.apvts.getRawParameterValue ("rev")->load() == 0);

    revBlueyBtn.setColour (juce::TextButton::buttonColourId,
        isBluey ? juce::Colour (0xff2b7fff) : juce::Colour (0xff3a3832));
    revBlueyBtn.setColour (juce::TextButton::textColourOffId,
        isBluey ? juce::Colours::white : juce::Colour (0xffb8b4aa));

    revBlackyBtn.setColour (juce::TextButton::buttonColourId,
        ! isBluey ? juce::Colour (0xfff2ebd8) : juce::Colour (0xff3a3832));
    revBlackyBtn.setColour (juce::TextButton::textColourOffId,
        ! isBluey ? juce::Colour (0xff141416) : juce::Colour (0xffb8b4aa));
}

void AN76FaceplateComponent::updateMeters()
{
    const bool bypassed = processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    const float gr = bypassed ? 0.0f : processor.gainRedDb.load();
    displayedGrDb = gr;

    float targetDeg = -42.0f;
    if (bypassed)
    {
        targetDeg = -42.0f;
    }
    else if (vuMode == 0) // GR
    {
        const float norm = juce::jlimit (0.0f, 1.0f, gr / 20.0f);
        targetDeg = -42.0f + norm * 84.0f;
    }
    else if (vuMode == 1) // IN
    {
        const float db = processor.inputLevelDb.load();
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 42.0f) / 42.0f);
        targetDeg = -42.0f + norm * 84.0f;
    }
    else // OUT
    {
        const float db = processor.outputLevelDb.load();
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 42.0f) / 42.0f);
        targetDeg = -42.0f + norm * 84.0f;
    }

    currentNeedleDeg += (targetDeg - currentNeedleDeg) * ((targetDeg > currentNeedleDeg) ? 0.30f : 0.14f);
    repaint();
}

void AN76FaceplateComponent::drawDotScale (juce::Graphics& g, juce::Point<float> c, float r, bool showNumbers, bool isBluey) const
{
    const float start = juce::degreesToRadians (-135.0f);
    const float end   = juce::degreesToRadians (135.0f);
    const int dots = showNumbers ? 21 : 17;
    const juce::Colour txtCol = isBluey ? juce::Colour (0xffdbeafe) : kOffWhite;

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
                g.setColour (txtCol);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.drawText (juce::String (i / 2), (int) px - 14, (int) py - 8, 28, 16, juce::Justification::centred);
            }
            else
            {
                g.setColour (txtCol.withAlpha (0.88f));
                g.drawEllipse (px - 2.2f, py - 2.2f, 4.4f, 4.4f, 1.2f);
            }
        }
        else
        {
            g.setColour (txtCol.withAlpha (0.72f));
            g.fillEllipse (px - 1.2f, py - 1.2f, 2.4f, 2.4f);
        }
    }
}

void AN76FaceplateComponent::drawPushButton (juce::Graphics& g, juce::Rectangle<int> b, bool active, bool isRed, bool isBluey) const
{
    const auto r = b.toFloat().reduced (1.5f);

    // Sombra encastrada
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.fillRoundedRectangle (r.expanded (2.0f), 3.0f);

    // Botón 3D estilo CLA-76 (blanco marfil presionado, rojo para COMP OFF, negro en reposo)
    juce::Colour topCol, botCol;
    if (isRed)
    {
        topCol = active ? juce::Colour (0xffff3b30) : juce::Colour (0xffb91c1c);
        botCol = active ? juce::Colour (0xff991b1b) : juce::Colour (0xff5c0b0b);
    }
    else if (active)
    {
        topCol = isBluey ? juce::Colour (0xffdbeafe) : juce::Colour (0xfff7f4ea);
        botCol = isBluey ? juce::Colour (0xff60a5fa) : juce::Colour (0xffb8b09c);
    }
    else
    {
        topCol = juce::Colour (0xff3a3c42);
        botCol = juce::Colour (0xff151619);
    }

    juce::ColourGradient grad (topCol, r.getCentreX(), r.getY(),
                               botCol, r.getCentreX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 2.5f);

    // Brillo superior / borde biselado
    g.setColour (active ? juce::Colours::white.withAlpha (0.70f) : juce::Colours::white.withAlpha (0.20f));
    g.drawRoundedRectangle (r, 2.5f, 1.0f);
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

void AN76FaceplateComponent::drawBlackMeter (juce::Graphics& g, juce::Rectangle<float> bounds, bool isBluey) const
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
        g.drawImage (meterImage, bounds, juce::RectanglePlacement::stretchToFit);
    }

    const juce::Rectangle<float> glass (
        bounds.getX() + bounds.getWidth()  * 0.125f,
        bounds.getY() + bounds.getHeight() * 0.155f,
        bounds.getWidth()  * 0.750f,
        bounds.getHeight() * 0.515f
    );

    // Resplandor interior sutil (azul en BLUEY, ámbar cálido en BLACKY)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (glass.toNearestInt());
        const juce::Colour glowCol = isBluey ? juce::Colour (0x2e3b82f6) : juce::Colour (0x24ffcf88);
        juce::ColourGradient warmRim (glowCol, glass.getCentreX(), glass.getBottom() + 8.0f,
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

    static constexpr const char* kGrMarks[] = { "0", "1", "2", "3", "5", "7", "10", "15", "20" };
    static constexpr const char* kVuMarks[] = { "-20", "-10", "-7", "-5", "-3", "-1", "0", "+1", "+3" };
    static constexpr float kAngles[] = { -0.70f, -0.52f, -0.35f, -0.18f, 0.0f, 0.18f, 0.28f, 0.49f, 0.70f };
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    for (int i = 0; i < 9; ++i)
    {
        const float a = kAngles[i];
        const bool isRed = (i >= 6);
        g.setColour (isRed ? kMeterRed : kOffWhite.withAlpha (0.92f));
        g.drawLine (pivotX + std::sin (a) * outerR, pivotY - std::cos (a) * outerR,
                    pivotX + std::sin (a) * tickR,  pivotY - std::cos (a) * tickR, 1.8f);

        const float tx = pivotX + std::sin (a) * (tickR + 11.0f);
        const float ty = pivotY - std::cos (a) * (tickR + 11.0f);
        const char* label = (vuMode == 0) ? kGrMarks[i] : kVuMarks[i];
        g.drawText (label, (int) tx - 14, (int) ty - 7, 28, 14, juce::Justification::centred);
    }

    const float decR = innerR - 20.0f;
    juce::Path decL, decRPath;
    decL.addCentredArc (pivotX, pivotY, decR, decR, 0.0f, -0.56f, -0.27f, true);
    decRPath.addCentredArc (pivotX, pivotY, decR, decR, 0.0f, 0.27f, 0.56f, true);
    g.setColour (kOffWhite.withAlpha (0.75f));
    g.strokePath (decL, juce::PathStrokeType (1.2f));
    g.strokePath (decRPath, juce::PathStrokeType (1.2f));
    g.fillEllipse (pivotX + std::sin (-0.56f) * decR - 2.0f, pivotY - std::cos (-0.56f) * decR - 2.0f, 4.0f, 4.0f);
    g.fillEllipse (pivotX + std::sin ( 0.56f) * decR - 2.0f, pivotY - std::cos ( 0.56f) * decR - 2.0f, 4.0f, 4.0f);

    const char* modeLbl = (vuMode == 0) ? "GR  (dB)" : (vuMode == 1 ? "INPUT  VU" : "OUTPUT  VU");
    g.setColour (kOffWhite.withAlpha (0.95f));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText (modeLbl, (int) glass.getX(), (int) glass.getBottom() - 32, (int) glass.getWidth(), 18, juce::Justification::centred);

    // Aguja bicolor vintage: base roja + punta blanca brillante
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
        g.setColour (juce::Colours::black.withAlpha (0.62f));
        g.fillRoundedRectangle (bounds.reduced (3.0f, 6.0f).translated (0.0f, 4.5f), 10.0f);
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
    const bool isBluey = ((int) processor.apvts.getRawParameterValue ("rev")->load() == 0);
    const bool bypassed = processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    const juce::Colour accentLine = isBluey ? kBlueyAccent : kStripeRed;

    // 1. Chasis principal wrinkle-coat negro (con tinte azul metálico al activar BLUEY!)
    juce::Rectangle<float> plate { 0.0f, 0.0f, (float) getWidth(), (float) (getHeight() - kBottomBarH) };
    if (wrinkleTex.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (wrinkleTex, plate, juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        g.fillRect (plate);
    }

    if (isBluey)
    {
        // Cambio real de BLACKY -> BLUEY (estilo Waves CLA-76 Blue Stripe)
        g.setColour (juce::Colour (0x5513386b));
        g.fillRect (plate);
        juce::ColourGradient blueStripe (juce::Colour (0x661d4ed8), plate.getX(), plate.getCentreY(),
                                         juce::Colours::transparentBlack, plate.getX() + 320.0f, plate.getCentreY(), false);
        g.setGradientFill (blueStripe);
        g.fillRect (plate);
    }

    juce::ColourGradient topSheen (juce::Colours::white.withAlpha (0.07f), plate.getCentreX(), 0.0f,
                                   juce::Colours::transparentWhite, plate.getCentreX(), 68.0f, false);
    g.setGradientFill (topSheen);
    g.fillRect (plate.withHeight (68.0f));

    g.setColour (isBluey ? juce::Colour (0xff93c5fd).withAlpha (0.72f) : juce::Colour (0xffd8d8dc).withAlpha (0.75f));
    g.drawRoundedRectangle (plate.reduced (3.0f), 10.0f, 2.0f);

    // 2. Placa roja metálica cromada con logo ADID blanco puro
    drawBadge (g, { 62.0f, 14.0f, 134.0f, 62.0f });

    // 3. LED de encendido
    g.setColour (juce::Colour (0xff050506));
    g.fillEllipse (28.0f, 36.0f, 16.0f, 16.0f);
    g.setColour (! bypassed ? (isBluey ? kBlueyAccent : juce::Colour (0xff22c55e)) : juce::Colour (0xff2a1515));
    g.fillEllipse (31.5f, 39.5f, 9.0f, 9.0f);

    // 4. Título CLA 1176 centrado sobre el vúmetro
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("CLA  1176", 650, 290, 240, 28, juce::Justification::centred);

    // 5. Escalas de puntos/círculos huecos alrededor de las perillas
    drawDotScale (g, inputKnob.getBounds().getCentre().toFloat(),   88.0f, true,  isBluey);
    drawDotScale (g, beastKnob.getBounds().getCentre().toFloat(),   88.0f, true,  isBluey);
    drawDotScale (g, bassKnob.getBounds().getCentre().toFloat(),    40.0f, false, isBluey);
    drawDotScale (g, attackKnob.getBounds().getCentre().toFloat(),  40.0f, false, isBluey);
    drawDotScale (g, releaseKnob.getBounds().getCentre().toFloat(), 40.0f, false, isBluey);

    // 6. Etiquetas principales
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawText ("INPUT",  inputKnob.getX(), 274, inputKnob.getWidth(), 22, juce::Justification::centred);
    g.drawText ("OUTPUT", beastKnob.getX(), 274, beastKnob.getWidth(), 22, juce::Justification::centred);

    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("ATTACK",  attackKnob.getX() - 10,  156, attackKnob.getWidth() + 20, 16, juce::Justification::centred);
    g.drawText ("RELEASE", releaseKnob.getX() - 10, 282, releaseKnob.getWidth() + 20, 16, juce::Justification::centred);

    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("SC HPF", bassKnob.getX() - 8, 198, bassKnob.getWidth() + 16, 16, juce::Justification::centred);

    // Switch cromado grande TRANSFORMER
    const bool xfmrOn = processor.apvts.getRawParameterValue ("xfmr")->load() > 0.5f;
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ("OFF", 10, 284, 30, 16, juce::Justification::centred);
    g.drawText ("ON",  96, 284, 28, 16, juce::Justification::centred);
    drawChromeToggle (g, 68.0f, 292.0f, xfmrOn, false);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ("TRANSFORMER", 10, 324, 116, 16, juce::Justification::centred);

    // 7. Línea acento horizontal (CAMBIA DE ROJO/NEGRO A AZUL EN MODO BLUEY!)
    const float lineY = 344.0f;
    g.setColour (accentLine);
    g.fillRect (140.0f, lineY, 818.0f, 3.5f);

    // 8. Banco vertical de botones RATIO estilo CLA-76 (20, 12, 8, 4, ALL)
    const int ratioIdx = (int) processor.apvts.getRawParameterValue ("ratio")->load();
    static constexpr const char* kRatioLbls[5] = { "20", "12", "8", "4", "ALL" };
    static constexpr int kRatioParamMap[5]     = { 3, 2, 1, 0, 4 };
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("RATIO", 538, 52, 62, 16, juce::Justification::centred);

    // Marco vertical encastrado
    g.setColour (juce::Colour (0xff070709));
    g.fillRoundedRectangle (566.0f, 70.0f, 32.0f, 206.0f, 4.0f);
    for (int i = 0; i < 5; ++i)
    {
        const bool active = (ratioIdx == kRatioParamMap[i]);
        drawPushButton (g, ratioBtns[i].getBounds(), active, false, isBluey);
        g.setColour (active ? juce::Colour (0xff3b82f6) : kOffWhite);
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        g.drawText (kRatioLbls[i], 528, ratioBtns[i].getY(), 36, ratioBtns[i].getHeight(), juce::Justification::centredRight);
    }

    // 9. Vúmetro central 3D grande y saliente
    drawBlackMeter (g, { 616.0f, 68.0f, 292.0f, 214.0f }, isBluey);

    // 10. Banco vertical de botones METER estilo CLA-76 (GR, IN, OUT, COMP OFF)
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("METER", 928, 52, 62, 16, juce::Justification::centred);

    g.setColour (juce::Colour (0xff070709));
    g.fillRoundedRectangle (930.0f, 70.0f, 32.0f, 198.0f, 4.0f);

    drawPushButton (g, vuGrBtn.getBounds(),  vuMode == 0 && ! bypassed, false, isBluey);
    drawPushButton (g, vuInBtn.getBounds(),  vuMode == 1 && ! bypassed, false, isBluey);
    drawPushButton (g, vuOutBtn.getBounds(), vuMode == 2 && ! bypassed, false, isBluey);
    drawPushButton (g, bypassBtn.getBounds(), bypassed, true, isBluey);

    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (vuMode == 0 && ! bypassed ? (isBluey ? juce::Colour (0xff60a5fa) : kOffWhite) : kDimWhite);
    g.drawText ("GR",  968, vuGrBtn.getY(),  58, vuGrBtn.getHeight(), juce::Justification::centredLeft);
    g.setColour (vuMode == 1 && ! bypassed ? (isBluey ? juce::Colour (0xff60a5fa) : kOffWhite) : kDimWhite);
    g.drawText ("IN",  968, vuInBtn.getY(),  58, vuInBtn.getHeight(), juce::Justification::centredLeft);
    g.setColour (vuMode == 2 && ! bypassed ? (isBluey ? juce::Colour (0xff60a5fa) : kOffWhite) : kDimWhite);
    g.drawText ("OUT", 968, vuOutBtn.getY(), 58, vuOutBtn.getHeight(), juce::Justification::centredLeft);
    g.setColour (bypassed ? juce::Colour (0xffff6b6b) : kDimWhite);
    g.drawText ("COMP\nOFF", 968, bypassBtn.getY() - 2, 58, bypassBtn.getHeight() + 4, juce::Justification::centredLeft);

    // 11. Barra inferior estilo CLA-76
    const int by = getHeight() - kBottomBarH;
    g.setColour (juce::Colour (0xff0e0f12));
    g.fillRect (0, by, getWidth(), kBottomBarH);
    g.setColour (accentLine);
    g.fillRect (0, by, getWidth(), 2);

    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("REVISION", 22, by, 70, kBottomBarH, juce::Justification::centredLeft);
    g.drawText ("MIX", 472, by, 36, kBottomBarH, juce::Justification::centredRight);
    g.drawText ("SIZE", scaleBox.getX() - 36, by, 32, kBottomBarH, juce::Justification::centredRight);

    g.setColour (kDimWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("By Adid Nunez.", 258, by, 140, kBottomBarH, juce::Justification::centredLeft);
}

void AN76FaceplateComponent::resized()
{
    // Columna izquierda
    bassKnob.setBounds (34, 118, 68, 68);
    xfmrHit.setBounds  (30, 264, 76, 56);

    // Dos perillas HERO grandes 3D (INPUT y OUTPUT)
    inputKnob.setBounds (130, 102, 162, 162);
    beastKnob.setBounds (312, 102, 162, 162);

    // ATTACK y RELEASE en columna central (exacto a CLA-76)
    attackKnob.setBounds  (486, 86,  52, 52);
    releaseKnob.setBounds (486, 214, 52, 52);

    // Banco vertical RATIO CLA-76 (20, 12, 8, 4, ALL)
    for (int i = 0; i < 5; ++i)
        ratioBtns[i].setBounds (568, 72 + i * 40, 28, 36);

    // Banco vertical METER CLA-76 (GR, IN, OUT, COMP OFF)
    vuGrBtn.setBounds   (932, 72,  28, 42);
    vuInBtn.setBounds   (932, 120, 28, 42);
    vuOutBtn.setBounds  (932, 168, 28, 42);
    bypassBtn.setBounds (932, 216, 28, 48);

    // Barra inferior CLA-76
    const int by = getHeight() - kBottomBarH;
    revBlueyBtn.setBounds  (96,  by + 10, 68, 24);
    revBlackyBtn.setBounds (166, by + 10, 74, 24);
    mixKnob.setBounds      (518, by + 6,  32, 32);
    presetBox.setBounds    (600, by + 10, 196, 24);
    scaleBox.setBounds     (996, by + 10, 80, 24);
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
