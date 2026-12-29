#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour kStripeRed  { 0xffc81e24 };
    const juce::Colour kMeterRed   { 0xffe02424 };
    const juce::Colour kOffWhite   { 0xffececef };
    const juce::Colour kDimWhite   { 0xff9a9da3 };
    const int kTopBarH = 34;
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
    const float r = size * 0.5f - (isHero ? 3.0f : 2.0f);

    // Sombra 3D profunda en múltiples capas para máximo relieve físico
    const int layers = isHero ? 6 : 4;
    for (int i = layers; i >= 1; --i)
    {
        const float spread = (float) i * (isHero ? 3.8f : 2.2f);
        const float yDrop  = (float) i * (isHero ? 3.0f : 1.7f);
        g.setColour (juce::Colours::black.withAlpha (isHero ? 0.28f : 0.30f));
        g.fillEllipse (cx - r - spread * 0.42f, cy - r + yDrop,
                       (r + spread * 0.42f) * 2.0f, (r + spread * 0.42f) * 2.0f);
    }

    // Perilla 3D piano-black esculpida (reflejo fijo mientras gira la línea blanca)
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

    // Línea indicadora blanca afilada + pestaña 3D sobresaliendo ligeramente del borde (exacta a la referencia)
    const float innerR = r * 0.80f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float lineW = isHero ? 3.6f : 2.6f;
    const float lineLen = innerR * (isHero ? 0.90f : 0.84f);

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
// Faceplate fotorrealista ADID 1176 (100% compresor puro, sin botones extra)
// ============================================================================
AN76FaceplateComponent::AN76FaceplateComponent (AN76BBFETAudioProcessor& p, MagmaLookAndFeel& l)
    : processor (p), laf (l)
{
    setLookAndFeel (&laf);

    // Cargar los 5 assets fotorrealistas reales embebidos en BinaryData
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

    // Perillas HERO grandes (INPUT y OUTPUT reales de compresor 1176)
    styleKnob (inputKnob, "hero", 5.0);
    styleKnob (beastKnob, "hero", 5.0);

    // Columna izquierda: SC HPF (Bass Relief) + Transformer grande
    styleKnob (bassKnob, "small", 0.0);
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

    // Hitboxes grandes invisibles para los interruptores cromados fotorrealistas
    xfmrHit.setAlpha (0.0f);
    xfmrHit.setClickingTogglesState (true);
    xfmrHit.onClick = [this] { repaint(); };
    addAndMakeVisible (xfmrHit);

    typeHit.setAlpha (0.0f);
    typeHit.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter ("rev"))
            param->setValueNotifyingHost (param->getValue() < 0.5f ? 1.0f : 0.0f);
        repaint();
    };
    addAndMakeVisible (typeHit);

    // Centro inferior: MIX paralelo (Dry / Wet)
    styleKnob (outKnob, "small", 100.0);
    outKnob.setRange (0.0, 100.0, 1.0);

    // Columna derecha: ATTACK y RELEASE grandes 3D (esenciales de un compresor)
    styleKnob (attackKnob,  "small", 4.0);
    styleKnob (releaseKnob, "small", 5.0);

    // Barra superior delgada: solo RATIO 1176 + PRESETS + SIZE (100%-200%) + BYPASS
    static constexpr const char* kRatios[] = { "4:1", "8:1", "12:1", "20:1", "ALL" };
    for (int i = 0; i < 5; ++i)
    {
        ratioBtns[i].setButtonText (kRatios[i]);
        ratioBtns[i].onClick = [this, i]
        {
            if (auto* param = processor.apvts.getParameter ("ratio"))
                param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
            updateRadioVisuals();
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

    // Attachments APVTS reales (solo controles puros de compresor)
    inputAtt   = std::make_unique<SliderAttachment> (processor.apvts, "input", inputKnob);
    outputAtt  = std::make_unique<SliderAttachment> (processor.apvts, "output", beastKnob);
    attackAtt  = std::make_unique<SliderAttachment> (processor.apvts, "attack", attackKnob);
    releaseAtt = std::make_unique<SliderAttachment> (processor.apvts, "release", releaseKnob);
    mixAtt     = std::make_unique<SliderAttachment> (processor.apvts, "mix", outKnob);
    xfmrAtt    = std::make_unique<ButtonAttachment> (processor.apvts, "xfmr", xfmrHit);
    bypassAtt  = std::make_unique<ButtonAttachment> (processor.apvts, "bypass", bypassBtn);

    updateRadioVisuals();
}

AN76FaceplateComponent::~AN76FaceplateComponent()
{
    setLookAndFeel (nullptr);
}

void AN76FaceplateComponent::generateWrinkleTexture (int, int) {}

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
            on ? (isAll ? kStripeRed : juce::Colour (0xffd8d8dc)) : juce::Colour (0xff191a1d));
        ratioBtns[i].setColour (juce::TextButton::textColourOffId,
            on ? (isAll ? juce::Colours::white : juce::Colours::black) : kDimWhite);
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
                // Números 0..10 limpios (sin punto encima)
                g.setColour (kOffWhite);
                g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
                g.drawText (juce::String (i / 2), (int) px - 14, (int) py - 8, 28, 16, juce::Justification::centred);
            }
            else
            {
                // Pequeños círculos huecos blancos entre cada número (exacto a la referencia)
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
    // Sombra 3D amplia bajo la base hexagonal cromada extra grande (48x48)
    for (int i = 3; i >= 1; --i)
    {
        const float rad = 24.0f + i * 2.5f;
        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillEllipse (cx - rad, cy - rad + i * 2.0f, rad * 2.0f, rad * 2.0f);
    }

    // Base SPDT cromada grande (48x48)
    if (toggleBaseImage.isValid())
    {
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (toggleBaseImage,
                     juce::Rectangle<float> (cx - 24.0f, cy - 24.0f, 48.0f, 48.0f),
                     juce::RectanglePlacement::centred);
    }

    // Palanca cromada 3D robusta y prominente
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
    // Sombra 3D profunda para que el vúmetro redondeado sobresalga claramente de la placa
    for (int i = 6; i >= 1; --i)
    {
        const float exp = (float) i * 4.5f;
        const float yOff = (float) i * 3.4f;
        g.setColour (juce::Colours::black.withAlpha (0.26f));
        g.fillRoundedRectangle (bounds.expanded (exp * 0.45f, exp * 0.35f).translated (0.0f, yOff), 24.0f);
    }

    // Carcasa 3D arqueada y redondeada real (vu-meter.png)
    if (meterImage.isValid())
    {
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (meterImage, bounds, juce::RectanglePlacement::stretchToFit);
    }

    // Ventana de cristal arqueada ampliada (~65% de la altura)
    const juce::Rectangle<float> glass (
        bounds.getX() + bounds.getWidth()  * 0.125f,
        bounds.getY() + bounds.getHeight() * 0.155f,
        bounds.getWidth()  * 0.750f,
        bounds.getHeight() * 0.515f
    );

    // Sutil resplandor cálido interno en el borde del cristal (exacto a la referencia)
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

    // Doble arco hueco: blanco (0–7 dB GR) y rojo (10–20 dB GR)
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

    // Marcas radiales y números de reducción de ganancia (GR dB)
    static constexpr const char* kMarks[] = { "0", "1", "2", "3", "5", "7", "10", "15", "20" };
    static constexpr float kAngles[] = { -0.70f, -0.52f, -0.35f, -0.18f, 0.0f, 0.18f, 0.28f, 0.49f, 0.70f };
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    for (int i = 0; i < 9; ++i)
    {
        const float a = kAngles[i];
        const float sx = pivotX + std::sin (a) * outerR;
        const float sy = pivotY - std::cos (a) * outerR;
        const float ex = pivotX + std::sin (a) * tickR;
        const float ey = pivotY - std::cos (a) * tickR;
        const bool isRed = (i >= 6);

        g.setColour (isRed ? kMeterRed : kOffWhite.withAlpha (0.92f));
        g.drawLine (sx, sy, ex, ey, 1.8f);

        const float tx = pivotX + std::sin (a) * (tickR + 11.0f);
        const float ty = pivotY - std::cos (a) * (tickR + 11.0f);
        g.drawText (kMarks[i], (int) tx - 14, (int) ty - 7, 28, 14, juce::Justification::centred);
    }

    // Arcos decorativos laterales con puntito final (exacto a la referencia)
    const float decR = innerR - 20.0f;
    juce::Path decL, decRPath;
    decL.addCentredArc (pivotX, pivotY, decR, decR, 0.0f, -0.56f, -0.27f, true);
    decRPath.addCentredArc (pivotX, pivotY, decR, decR, 0.0f, 0.27f, 0.56f, true);
    g.setColour (kOffWhite.withAlpha (0.75f));
    g.strokePath (decL, juce::PathStrokeType (1.2f));
    g.strokePath (decRPath, juce::PathStrokeType (1.2f));
    g.fillEllipse (pivotX + std::sin (-0.56f) * decR - 2.0f, pivotY - std::cos (-0.56f) * decR - 2.0f, 4.0f, 4.0f);
    g.fillEllipse (pivotX + std::sin ( 0.56f) * decR - 2.0f, pivotY - std::cos ( 0.56f) * decR - 2.0f, 4.0f, 4.0f);

    g.setColour (kOffWhite.withAlpha (0.95f));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("GR  (dB)", (int) glass.getX(), (int) glass.getBottom() - 32, (int) glass.getWidth(), 18, juce::Justification::centred);

    // Aguja bicolor vintage: base roja carmesí + punta blanca brillante (exacta a la referencia)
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

void AN76FaceplateComponent::drawLogoExactRed (juce::Graphics& g, juce::Rectangle<float> bounds) const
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
    // 1. Barra superior ultra delgada: solo RATIO 1176 + Presets + SIZE + BYPASS
    g.setColour (juce::Colour (0xff0c0d0f));
    g.fillRect (0, 0, getWidth(), kTopBarH);
    g.setColour (juce::Colour (0xff2b2d32));
    g.drawHorizontalLine (kTopBarH - 1, 0.0f, (float) getWidth());

    g.setColour (kDimWhite);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("RATIO", 14, 0, 42, kTopBarH, juce::Justification::centredLeft);
    g.drawText ("SIZE", scaleBox.getX() - 32, 0, 28, kTopBarH, juce::Justification::centredRight);

    // 2. Chasis de acero negro rugoso wrinkle-coat fotorrealista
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

    // Iluminación cenital sutil para dar profundidad física a la placa
    juce::ColourGradient topSheen (juce::Colours::white.withAlpha (0.07f), plate.getCentreX(), plate.getY(),
                                   juce::Colours::transparentWhite, plate.getCentreX(), plate.getY() + 72.0f, false);
    g.setGradientFill (topSheen);
    g.fillRect (plate.withHeight (72.0f));

    g.setColour (juce::Colour (0xffd8d8dc).withAlpha (0.80f));
    g.drawRoundedRectangle (plate.reduced (4.0f), 14.0f, 2.2f);

    // 3. Plaquita metálica titanio/cromo más grande (SIN rojo) con el logo ADID blanco puro
    drawLogoExactRed (g, { 62.0f, (float) kTopBarH + 12.0f, 146.0f, 68.0f });

    // 4. Título centrado del compresor
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("CLA  1176", 410, kTopBarH + 12, 240, 22, juce::Justification::centred);

    // 5. LED de encendido junto a la plaquita
    const bool active = !(processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f);
    g.setColour (juce::Colour (0xff050506));
    g.fillEllipse (34.0f, (float) kTopBarH + 34.0f, 16.0f, 16.0f);
    g.setColour (active ? juce::Colour (0xff22c55e) : juce::Colour (0xff1b2b20));
    g.fillEllipse (37.5f, (float) kTopBarH + 37.5f, 9.0f, 9.0f);

    // 6. Escalas blancas alrededor de cada perilla
    drawDotScale (g, inputKnob.getBounds().getCentre().toFloat(),   96.0f, true);
    drawDotScale (g, beastKnob.getBounds().getCentre().toFloat(),   96.0f, true);
    drawDotScale (g, bassKnob.getBounds().getCentre().toFloat(),    40.0f, false);
    drawDotScale (g, outKnob.getBounds().getCentre().toFloat(),     38.0f, false);
    drawDotScale (g, attackKnob.getBounds().getCentre().toFloat(),  40.0f, false);
    drawDotScale (g, releaseKnob.getBounds().getCentre().toFloat(), 40.0f, false);

    // 7. Etiquetas principales de compresor bajo las perillas HERO grandes
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText ("INPUT",  inputKnob.getX() - 10, kTopBarH + 248, inputKnob.getWidth() + 20, 26, juce::Justification::centred);
    g.drawText ("OUTPUT", beastKnob.getX() - 10, kTopBarH + 248, beastKnob.getWidth() + 20, 26, juce::Justification::centred);

    // 8. Vúmetro central 3D GRANDE, redondeado y saliente
    drawBlackMeter (g, { 387.0f, (float) kTopBarH + 40.0f, 286.0f, 212.0f });

    // 9. Switch cromado grande vertical REV A / REV D
    const bool isRevA = ((int) processor.apvts.getRawParameterValue ("rev")->load() == 0);
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText ("REV A", 854, kTopBarH + 98,  66, 16, juce::Justification::centred);
    g.drawText ("REV D", 854, kTopBarH + 188, 66, 16, juce::Justification::centred);
    drawChromeToggle (g, 887.0f, (float) kTopBarH + 150.0f, isRevA, true);

    // 10. Columna izquierda limpia: SC HPF + TRANSFORMER grande
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("0",   28, kTopBarH + 174, 22, 14, juce::Justification::centredLeft);
    g.drawText ("100", 88, kTopBarH + 174, 30, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("SC HPF", 22, kTopBarH + 190, 100, 16, juce::Justification::centred);

    const bool xfmrOn = processor.apvts.getRawParameterValue ("xfmr")->load() > 0.5f;
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("Off", 10, kTopBarH + 292, 32, 16, juce::Justification::centred);
    g.drawText ("On",  102, kTopBarH + 292, 32, 16, juce::Justification::centred);
    drawChromeToggle (g, 72.0f, (float) kTopBarH + 300.0f, xfmrOn, false);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText ("TRANSFORMER", 12, kTopBarH + 332, 120, 16, juce::Justification::centred);

    // 11. Franjas metálicas rojas horizontales a ambos lados de MIX
    const float stripeY = (float) kTopBarH + 304.0f;
    g.setColour (kStripeRed);
    g.fillRect (148.0f, stripeY - 3.0f, 326.0f, 4.5f);
    g.fillRect (586.0f, stripeY - 3.0f, 336.0f, 4.5f);
    g.setColour (juce::Colour (0xff8a8e96).withAlpha (0.55f));
    g.fillRect (148.0f, stripeY + 5.0f, 326.0f, 1.5f);
    g.fillRect (586.0f, stripeY + 5.0f, 336.0f, 1.5f);

    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("Dry", 480, kTopBarH + 330, 28, 14, juce::Justification::centredLeft);
    g.drawText ("Wet", 552, kTopBarH + 330, 28, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("MIX", 500, kTopBarH + 344, 60, 16, juce::Justification::centred);

    // 12. Bracket blanco redondeado TIMING con ATTACK y RELEASE GRANDES 3D
    juce::Rectangle<float> timingBox { 940.0f, (float) kTopBarH + 44.0f, 102.0f, 266.0f };
    g.setColour (kOffWhite.withAlpha (0.82f));
    g.drawRoundedRectangle (timingBox, 12.0f, 1.5f);

    g.setColour (juce::Colour (0xff18191c));
    g.fillRect (timingBox.getCentreX() - 34.0f, timingBox.getY() - 8.0f, 68.0f, 16.0f);
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("TIMING", (int) timingBox.getX(), (int) timingBox.getY() - 16, (int) timingBox.getWidth(), 18, juce::Justification::centred);

    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText ("Slow", 948, kTopBarH + 140, 32, 14, juce::Justification::centredLeft);
    g.drawText ("Fast", 1002, kTopBarH + 140, 32, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText ("ATTACK", 942, kTopBarH + 158, 98, 14, juce::Justification::centred);

    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText ("Slow", 948, kTopBarH + 266, 32, 14, juce::Justification::centredLeft);
    g.drawText ("Fast", 1002, kTopBarH + 266, 32, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText ("RELEASE", 942, kTopBarH + 284, 98, 14, juce::Justification::centred);

    // Firma discreta
    g.setColour (kOffWhite.withAlpha (0.85f));
    g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
    g.drawText ("By Adid Nunez.", 760, kTopBarH + 318, 162, 16, juce::Justification::centredRight);
}

void AN76FaceplateComponent::resized()
{
    // Slim Top Bar (solo controles esenciales de compresor)
    for (int i = 0; i < 5; ++i)
        ratioBtns[i].setBounds (58 + i * 44, 6, 40, 22);

    presetBox.setBounds (300, 6, 194, 22);
    scaleBox.setBounds  (886, 6, 72, 22);
    bypassBtn.setBounds (968, 6, 78, 22);

    // Columna izquierda (SC HPF más grande + TRANSFORMER switch grande)
    bassKnob.setBounds (36, kTopBarH + 96, 72, 72);
    xfmrHit.setBounds  (34, kTopBarH + 272, 76, 56);

    // Perillas HERO 3D GRANDES (174x174)
    inputKnob.setBounds (188, kTopBarH + 60, 174, 174);
    beastKnob.setBounds (672, kTopBarH + 60, 174, 174);

    // Switch cromado grande vertical REV A / REV D
    typeHit.setBounds (854, kTopBarH + 116, 66, 68);

    // MIX inferior central (68x68)
    outKnob.setBounds (496, kTopBarH + 266, 68, 68);

    // Columna derecha (ATTACK y RELEASE GRANDES 3D 72x72)
    attackKnob.setBounds  (955, kTopBarH + 64, 72, 72);
    releaseKnob.setBounds (955, kTopBarH + 190, 72, 72);
}

// ============================================================================
// Editor contenedor con escalado 100% - 200%
// ============================================================================
AN76BBFETAudioProcessorEditor::AN76BBFETAudioProcessorEditor (AN76BBFETAudioProcessor& p)
    : AudioProcessorEditor (&p), faceplate (p, laf)
{
    faceplate.setSize (kBaseWidth, kBaseHeight);
    faceplate.onScaleChanged = [this](float newScale) { applyScale (newScale); };
    addAndMakeVisible (faceplate);

    // Redimensionable libremente con el mouse (100% a 200%) manteniendo proporción exacta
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
