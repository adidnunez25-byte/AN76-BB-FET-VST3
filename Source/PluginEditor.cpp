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
// LookAndFeel: Perillas 3D piano-black fotorrealistas con relieve pronunciado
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

    // Sombra profunda en capas para que la perilla sobresalga en 3D sobre la placa rugosa
    const int layers = isHero ? 5 : 3;
    for (int i = layers; i >= 1; --i)
    {
        const float spread = (float) i * (isHero ? 3.8f : 1.9f);
        const float yDrop  = (float) i * (isHero ? 2.8f : 1.2f);
        g.setColour (juce::Colours::black.withAlpha (isHero ? 0.28f : 0.30f));
        g.fillEllipse (cx - r - spread * 0.45f, cy - r + yDrop,
                       (r + spread * 0.45f) * 2.0f, (r + spread * 0.45f) * 2.0f);
    }

    // Perilla 3D piano-black real (reflejo de estudio fijo mientras gira la aguja blanca)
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

    // Línea indicadora blanca afilada con sombra física grabada
    const float innerR = r * 0.80f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float lineW = isHero ? 3.5f : (isTiny ? 1.6f : 2.2f);
    const float lineLen = innerR * (isHero ? 0.82f : 0.78f);

    juce::Path needle;
    needle.addRoundedRectangle (-lineW * 0.5f, -innerR + 2.0f, lineW, lineLen, 1.0f);

    g.setColour (juce::Colours::black.withAlpha (0.82f));
    g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx + 1.2f, cy + 1.6f));

    g.setColour (juce::Colour (0xfff6f6f8));
    g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

// ============================================================================
// Faceplate fotorrealista ADID 1176 (Estética exacta de hardware real)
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

    // Perillas HERO grandes (INPUT y OUTPUT reales de un compresor 1176)
    styleKnob (inputKnob, "hero", 5.0);
    styleKnob (beastKnob, "hero", 5.0);

    // Columna izquierda
    styleKnob (sensKnob, "small", 0.0);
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

    // Hitboxes invisibles para los switches cromados fotorrealistas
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

    // Centro inferior (MIX paralelo Dry/Wet)
    styleKnob (outKnob, "small", 100.0);
    outKnob.setRange (0.0, 100.0, 1.0);

    // Columna derecha (TIMING: ATTACK + RELEASE, abajo: TONE High Shelf)
    styleKnob (attackKnob,  "small", 4.0);
    styleKnob (releaseKnob, "small", 5.0);
    styleKnob (highKnob,    "small", 0.0);

    // Barra superior delgada (RATIO 1176 + LOW + PRE/POST + PRESETS + SIZE + BYPASS)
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

    styleKnob (lowKnob, "tiny", 0.0);

    tonePosBtn.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter ("tonePos"))
            param->setValueNotifyingHost (param->getValue() < 0.5f ? 1.0f : 0.0f);
        updateRadioVisuals();
    };
    addAndMakeVisible (tonePosBtn);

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

    // Attachments APVTS reales
    inputAtt   = std::make_unique<SliderAttachment> (processor.apvts, "input", inputKnob);
    outputAtt  = std::make_unique<SliderAttachment> (processor.apvts, "output", beastKnob);
    sensAtt    = std::make_unique<SliderAttachment> (processor.apvts, "sens", sensKnob);
    attackAtt  = std::make_unique<SliderAttachment> (processor.apvts, "attack", attackKnob);
    releaseAtt = std::make_unique<SliderAttachment> (processor.apvts, "release", releaseKnob);
    lowAtt     = std::make_unique<SliderAttachment> (processor.apvts, "low", lowKnob);
    highAtt    = std::make_unique<SliderAttachment> (processor.apvts, "high", highKnob);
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

    const bool toneIsPre = ((int) processor.apvts.getRawParameterValue ("tonePos")->load() == 0);
    tonePosBtn.setButtonText (toneIsPre ? "TONE: PRE" : "TONE: POST");
    tonePosBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff191a1d));
    tonePosBtn.setColour (juce::TextButton::textColourOffId, toneIsPre ? kOffWhite : kDimWhite);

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

    // 0 dB -> izquierda (-42 deg), 20 dB GR -> derecha (+42 deg)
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

        if (showNumbers && (i % 2 == 0))
        {
            g.setColour (kOffWhite);
            g.drawEllipse (px - 2.0f, py - 2.0f, 4.0f, 4.0f, 1.2f);
            const float nr = r + 15.0f;
            const float nx = c.x + std::sin (a) * nr;
            const float ny = c.y - std::cos (a) * nr;
            g.setFont (juce::FontOptions (12.0f, juce::Font::plain));
            g.drawText (juce::String (i / 2), (int) nx - 12, (int) ny - 8, 24, 16, juce::Justification::centred);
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
    // Sombra bajo la tuerca hexagonal cromada
    g.setColour (juce::Colours::black.withAlpha (0.70f));
    g.fillEllipse (cx - 17.0f, cy - 14.0f, 34.0f, 34.0f);

    // Base SPDT cromada real fotorrealista
    if (toggleBaseImage.isValid())
    {
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (toggleBaseImage,
                     juce::Rectangle<float> (cx - 16.0f, cy - 16.0f, 32.0f, 32.0f),
                     juce::RectanglePlacement::centred);
    }

    // Palanca cromada 3D metálica con sombra y brillo especular
    const float dx = vertical ? 0.0f : (isOn ? 14.0f : -14.0f);
    const float dy = vertical ? (isOn ? -14.0f : 14.0f) : 0.0f;

    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawLine (cx + 1.0f, cy + 3.0f, cx + dx + 1.5f, cy + dy + 3.5f, 7.0f);

    juce::ColourGradient shaft (juce::Colour (0xfff6f6fa), cx - 1.5f, cy - 2.0f,
                                juce::Colour (0xff4c4f56), cx + dx + 2.0f, cy + dy + 2.0f, false);
    g.setGradientFill (shaft);
    g.drawLine (cx, cy, cx + dx, cy + dy, 5.6f);

    juce::ColourGradient tip (juce::Colour (0xffffffff), cx + dx - 2.0f, cy + dy - 2.5f,
                              juce::Colour (0xff7a7d85), cx + dx + 2.0f, cy + dy + 2.5f, true);
    g.setGradientFill (tip);
    g.fillEllipse (cx + dx - 4.4f, cy + dy - 4.4f, 8.8f, 8.8f);
}

void AN76FaceplateComponent::drawBlackMeter (juce::Graphics& g, juce::Rectangle<float> bounds) const
{
    // Sombra 3D profunda para que el vúmetro "salga para afuera" de la placa rugosa
    for (int i = 5; i >= 1; --i)
    {
        const float exp = (float) i * 4.0f;
        const float yOff = (float) i * 3.0f;
        g.setColour (juce::Colours::black.withAlpha (0.26f));
        g.fillRoundedRectangle (bounds.expanded (exp * 0.45f, exp * 0.35f).translated (0.0f, yOff), 22.0f);
    }

    // Marco metálico 3D real fotorrealista (vu-meter.png)
    if (meterImage.isValid())
    {
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (meterImage, bounds, juce::RectanglePlacement::stretchToFit);
    }

    // Ventana de cristal negro interna alineada al bisel cromado real de vu-meter.png
    const juce::Rectangle<float> glass (
        bounds.getX() + bounds.getWidth()  * 0.145f,
        bounds.getY() + bounds.getHeight() * 0.135f,
        bounds.getWidth()  * 0.710f,
        bounds.getHeight() * 0.445f
    );

    const float pivotX = glass.getCentreX();
    const float pivotY = glass.getBottom() + 26.0f;
    const float arcR   = glass.getHeight() * 0.86f;

    juce::Path wArc, rArc;
    wArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, -0.74f, 0.18f, true);
    rArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, 0.18f, 0.74f, true);

    g.setColour (kOffWhite.withAlpha (0.94f));
    g.strokePath (wArc, juce::PathStrokeType (1.8f));
    g.setColour (kMeterRed);
    g.strokePath (rArc, juce::PathStrokeType (2.6f));

    // Escala real de reducción de ganancia (GR dB)
    static constexpr const char* kMarks[] = { "0", "1", "2", "3", "5", "7", "10", "15", "20" };
    static constexpr float kAngles[] = { -0.70f, -0.52f, -0.35f, -0.18f, 0.0f, 0.18f, 0.36f, 0.54f, 0.70f };
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    for (int i = 0; i < 9; ++i)
    {
        const float tx = pivotX + std::sin (kAngles[i]) * (arcR + 13.0f);
        const float ty = pivotY - std::cos (kAngles[i]) * (arcR + 13.0f);
        g.setColour (i >= 6 ? kMeterRed : kOffWhite);
        g.drawText (kMarks[i], (int) tx - 14, (int) ty - 7, 28, 14, juce::Justification::centred);
    }

    g.setColour (kOffWhite.withAlpha (0.90f));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("GR  (dB)", (int) glass.getX(), (int) glass.getBottom() - 24, (int) glass.getWidth(), 16, juce::Justification::centred);

    // Aguja fina roja/blanca animada detrás del cristal
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (glass.toNearestInt());
        const float rad = juce::degreesToRadians (currentNeedleDeg);
        const float len = arcR + 16.0f;
        const float tx = pivotX + std::sin (rad) * len;
        const float ty = pivotY - std::cos (rad) * len;
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawLine (pivotX + 1.5f, pivotY + 1.5f, tx + 1.5f, ty + 1.5f, 2.2f);
        g.setColour (kMeterRed);
        g.drawLine (pivotX, pivotY, tx, ty, 2.0f);
    }
}

void AN76FaceplateComponent::drawLogoExactRed (juce::Graphics& g, juce::Rectangle<float> bounds) const
{
    if (badgeImage.isValid())
    {
        // Sombra realista debajo de la plaquita metálica roja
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
    // 1. Barra superior ultra delgada (controles rápidos + zoom 100%-200%)
    g.setColour (juce::Colour (0xff0c0d0f));
    g.fillRect (0, 0, getWidth(), kTopBarH);
    g.setColour (juce::Colour (0xff2b2d32));
    g.drawHorizontalLine (kTopBarH - 1, 0.0f, (float) getWidth());

    g.setColour (kDimWhite);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("RATIO", 12, 0, 42, kTopBarH, juce::Justification::centredLeft);
    g.drawText ("LOW", 268, 0, 28, kTopBarH, juce::Justification::centredRight);
    g.drawText ("SIZE", scaleBox.getX() - 32, 0, 28, kTopBarH, juce::Justification::centredRight);

    // 2. Placa negra rugosa wrinkle-coat fotorrealista real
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

    // Viñeta sutil para dar profundidad física a la placa metálica
    juce::ColourGradient topSheen (juce::Colours::white.withAlpha (0.06f), plate.getCentreX(), plate.getY(),
                                   juce::Colours::transparentWhite, plate.getCentreX(), plate.getY() + 70.0f, false);
    g.setGradientFill (topSheen);
    g.fillRect (plate.withHeight (70.0f));

    // Marco exterior metálico plateado redondeado
    g.setColour (juce::Colour (0xffd8d8dc).withAlpha (0.78f));
    g.drawRoundedRectangle (plate.reduced (4.0f), 14.0f, 2.2f);

    // 3. Plaquita metálica roja hexagonal con el logo ADID blanco puro
    drawLogoExactRed (g, { 94.0f, (float) kTopBarH + 14.0f, 122.0f, 58.0f });

    // 4. Título del compresor centrado (cero BB Tubes)
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (15.5f, juce::Font::bold));
    g.drawText ("ADID  1176", 410, kTopBarH + 16, 240, 22, juce::Justification::centred);

    // 5. LED indicador superior izquierdo
    const bool active = !(processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f);
    g.setColour (juce::Colour (0xff050506));
    g.fillEllipse (58.0f, (float) kTopBarH + 22.0f, 16.0f, 16.0f);
    g.setColour (active ? juce::Colour (0xffff1a1a) : juce::Colour (0xff3a1010));
    g.fillEllipse (61.5f, (float) kTopBarH + 25.5f, 9.0f, 9.0f);

    // 6. Escalas blancas alrededor de las perillas HERO grandes (más grandes = más presencia)
    drawDotScale (g, inputKnob.getBounds().getCentre().toFloat(), 92.0f, true);
    drawDotScale (g, beastKnob.getBounds().getCentre().toFloat(), 92.0f, true);

    drawDotScale (g, sensKnob.getBounds().getCentre().toFloat(),    32.0f, false);
    drawDotScale (g, bassKnob.getBounds().getCentre().toFloat(),    32.0f, false);
    drawDotScale (g, outKnob.getBounds().getCentre().toFloat(),     36.0f, false);
    drawDotScale (g, attackKnob.getBounds().getCentre().toFloat(),  32.0f, false);
    drawDotScale (g, releaseKnob.getBounds().getCentre().toFloat(), 32.0f, false);
    drawDotScale (g, highKnob.getBounds().getCentre().toFloat(),    32.0f, false);

    // 7. Etiquetas reales de COMPRESOR bajo las dos perillas HERO
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText ("INPUT",  inputKnob.getX() - 10, kTopBarH + 246, inputKnob.getWidth() + 20, 26, juce::Justification::centred);
    g.drawText ("OUTPUT", beastKnob.getX() - 10, kTopBarH + 246, beastKnob.getWidth() + 20, 26, juce::Justification::centred);

    // 8. Vúmetro central 3D fotorrealista que sobresale de la placa
    drawBlackMeter (g, { 400.0f, (float) kTopBarH + 54.0f, 260.0f, 188.0f });

    // 9. Switch cromado real vertical REV A / REV D
    const bool isRevA = ((int) processor.apvts.getRawParameterValue ("rev")->load() == 0);
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("REV A", 854, kTopBarH + 106, 62, 16, juce::Justification::centred);
    g.drawText ("REV D", 854, kTopBarH + 180, 62, 16, juce::Justification::centred);
    drawChromeToggle (g, 885.0f, (float) kTopBarH + 150.0f, isRevA, true);

    // 10. Columna izquierda
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("-12", 26, kTopBarH + 92, 26, 14, juce::Justification::centredLeft);
    g.drawText ("12",  80, kTopBarH + 92, 26, 14, juce::Justification::centredRight);
    g.drawText ("SENSITIVITY", 16, kTopBarH + 108, 100, 14, juce::Justification::centred);

    g.drawText ("0",   28, kTopBarH + 188, 22, 14, juce::Justification::centredLeft);
    g.drawText ("100", 80, kTopBarH + 188, 28, 14, juce::Justification::centredRight);
    g.drawText ("SC HPF", 16, kTopBarH + 206, 100, 14, juce::Justification::centred);

    const bool xfmrOn = processor.apvts.getRawParameterValue ("xfmr")->load() > 0.5f;
    g.drawText ("Off", 12, kTopBarH + 294, 28, 16, juce::Justification::centred);
    g.drawText ("On",  92, kTopBarH + 294, 28, 16, juce::Justification::centred);
    drawChromeToggle (g, 66.0f, (float) kTopBarH + 302.0f, xfmrOn, false);
    g.setFont (juce::FontOptions (11.0f, juce::Font::plain));
    g.drawText ("TRANSFORMER", 12, kTopBarH + 328, 108, 16, juce::Justification::centred);

    // 11. Franjas metálicas rojas horizontales icónicas a ambos lados de MIX
    const float stripeY = (float) kTopBarH + 304.0f;
    g.setColour (kStripeRed);
    g.fillRect (132.0f, stripeY - 3.0f, 342.0f, 4.5f);
    g.fillRect (586.0f, stripeY - 3.0f, 340.0f, 4.5f);
    g.setColour (juce::Colour (0xff8a8e96).withAlpha (0.55f));
    g.fillRect (132.0f, stripeY + 5.0f, 342.0f, 1.5f);
    g.fillRect (586.0f, stripeY + 5.0f, 340.0f, 1.5f);

    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("Dry", 482, kTopBarH + 328, 28, 14, juce::Justification::centredLeft);
    g.drawText ("Wet", 550, kTopBarH + 328, 28, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("MIX", 500, kTopBarH + 342, 60, 16, juce::Justification::centred);

    // 12. Bracket blanco redondeado TIMING (ATTACK + RELEASE reales de compresor)
    juce::Rectangle<float> timingBox { 948.0f, (float) kTopBarH + 40.0f, 92.0f, 196.0f };
    g.setColour (kOffWhite.withAlpha (0.80f));
    g.drawRoundedRectangle (timingBox, 10.0f, 1.4f);

    g.setColour (juce::Colour (0xff18191c));
    g.fillRect (timingBox.getCentreX() - 32.0f, timingBox.getY() - 8.0f, 64.0f, 16.0f);
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("TIMING", (int) timingBox.getX(), (int) timingBox.getY() - 16, (int) timingBox.getWidth(), 18, juce::Justification::centred);

    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText ("Slow", 954, kTopBarH + 100, 30, 14, juce::Justification::centredLeft);
    g.drawText ("Fast", 1004, kTopBarH + 100, 30, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("ATTACK", 950, kTopBarH + 118, 88, 14, juce::Justification::centred);

    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText ("Slow", 954, kTopBarH + 194, 30, 14, juce::Justification::centredLeft);
    g.drawText ("Fast", 1004, kTopBarH + 194, 30, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("RELEASE", 950, kTopBarH + 212, 88, 14, juce::Justification::centred);

    // TONE (High Shelf) abajo a la derecha
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("-6", 956, kTopBarH + 326, 22, 14, juce::Justification::centredLeft);
    g.drawText ("+6", 1010, kTopBarH + 326, 22, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("TONE", 950, kTopBarH + 342, 88, 16, juce::Justification::centred);

    // Firma discreta
    g.setColour (kOffWhite.withAlpha (0.85f));
    g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
    g.drawText ("By Adid Nunez.", 760, kTopBarH + 318, 166, 16, juce::Justification::centredRight);
}

void AN76FaceplateComponent::resized()
{
    // Slim Top Bar
    for (int i = 0; i < 5; ++i)
        ratioBtns[i].setBounds (56 + i * 41, 6, 38, 22);

    lowKnob.setBounds     (300, 3, 28, 28);
    tonePosBtn.setBounds  (346, 6, 86, 22);
    presetBox.setBounds   (454, 6, 184, 22);
    scaleBox.setBounds    (886, 6, 72, 22);
    bypassBtn.setBounds   (968, 6, 78, 22);

    // Columna izquierda
    sensKnob.setBounds (38, kTopBarH + 40, 56, 56);
    bassKnob.setBounds (38, kTopBarH + 136, 56, 56);
    xfmrHit.setBounds  (32, kTopBarH + 280, 68, 44);

    // Perillas HERO 3D más grandes (168x168)
    inputKnob.setBounds (200, kTopBarH + 64, 168, 168);
    beastKnob.setBounds (676, kTopBarH + 64, 168, 168);

    // Switch cromado vertical REV A / REV D
    typeHit.setBounds (858, kTopBarH + 124, 54, 54);

    // MIX inferior central
    outKnob.setBounds (498, kTopBarH + 266, 64, 64);

    // Columna derecha (TIMING: ATTACK + RELEASE, TONE abajo)
    attackKnob.setBounds  (966, kTopBarH + 48, 56, 56);
    releaseKnob.setBounds (966, kTopBarH + 142, 56, 56);
    highKnob.setBounds    (966, kTopBarH + 268, 56, 56);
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

    setResizable (false, false);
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
}

void AN76BBFETAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0a0a0c));
}

void AN76BBFETAudioProcessorEditor::resized()
{
    faceplate.setBounds (0, 0, kBaseWidth, kBaseHeight);
}

void AN76BBFETAudioProcessorEditor::timerCallback()
{
    faceplate.updateMeters();
}
