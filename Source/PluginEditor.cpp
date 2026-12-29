#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour kExactRed   { 0xffff0000 }; // Rojo exacto para el logo ADID
    const juce::Colour kStripeRed  { 0xffc81e24 }; // Rojo sangre de las franjas inferiores
    const juce::Colour kMeterRed   { 0xffe02424 }; // Zona roja del medidor (70-100)
    const juce::Colour kOffWhite   { 0xffe6e6e8 }; // Tipografia blanca serigrafiada
    const juce::Colour kDimWhite   { 0xff9a9da3 };
    const int kTopBarH = 34;
}

// ============================================================================
// LookAndFeel: Perillas negras piano-gloss con reflejo curvo superior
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
    const float r = size * 0.5f - (isHero ? 6.0f : 3.0f);

    // Sombra suave proyectada hacia abajo
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.fillEllipse (cx - r - 2.0f, cy - r + (isHero ? 8.0f : 4.0f), (r + 2.0f) * 2.0f, (r + 2.0f) * 2.0f);

    // Base oscura + borde metálico sutil
    g.setColour (juce::Colour (0xff070708));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    juce::ColourGradient rimGrad (
        juce::Colour (0xff52555c), cx - r * 0.4f, cy - r * 0.9f,
        juce::Colour (0xff0a0a0c), cx + r * 0.5f, cy + r * 0.9f, false);
    g.setGradientFill (rimGrad);
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, isHero ? 2.4f : 1.5f);

    // Cuerpo principal piano-black esférico
    const float innerR = r * 0.87f;
    juce::ColourGradient bodyGrad (
        juce::Colour (0xff2c2d31), cx - innerR * 0.3f, cy - innerR * 0.6f,
        juce::Colour (0xff060607), cx + innerR * 0.4f, cy + innerR * 0.7f, true);
    g.setGradientFill (bodyGrad);
    g.fillEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

    // Reflejo cristalino curvo (exactamente como las perillas de BB Tubes)
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clipCircle;
        clipCircle.addEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
        g.reduceClipRegion (clipCircle);

        juce::Path spec;
        spec.addEllipse (cx - innerR * 0.92f, cy - innerR * 1.10f, innerR * 1.65f, innerR * 1.05f);
        juce::ColourGradient specGrad (
            juce::Colours::white.withAlpha (isHero ? 0.34f : 0.28f), cx - innerR * 0.2f, cy - innerR * 0.85f,
            juce::Colours::white.withAlpha (0.02f), cx, cy - innerR * 0.08f, false);
        g.setGradientFill (specGrad);
        g.fillPath (spec);

        // Micro-brillo superior izquierdo
        juce::ColourGradient hotSpot (
            juce::Colours::white.withAlpha (isHero ? 0.42f : 0.32f), cx - innerR * 0.38f, cy - innerR * 0.56f,
            juce::Colours::transparentWhite, cx + innerR * 0.10f, cy - innerR * 0.18f, true);
        g.setGradientFill (hotSpot);
        g.fillEllipse (cx - innerR * 0.70f, cy - innerR * 0.82f, innerR * 0.82f, innerR * 0.52f);
    }

    // Línea indicadora blanca afilada (sin aro de color)
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float lineW = isHero ? 3.2f : 2.1f;
    const float lineLen = innerR * (isHero ? 0.78f : 0.76f);
    juce::Path needle;
    needle.addRoundedRectangle (-lineW * 0.5f, -innerR + 2.0f, lineW, lineLen, 1.0f);
    g.setColour (juce::Colour (0xfff2f2f4));
    g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

// ============================================================================
// Faceplate principal fiel a la captura de Waves Magma BB Tubes
// ============================================================================
AN76FaceplateComponent::AN76FaceplateComponent (AN76BBFETAudioProcessor& p, MagmaLookAndFeel& l)
    : processor (p), laf (l)
{
    setLookAndFeel (&laf);

    generateWrinkleTexture (AN76BBFETAudioProcessorEditor::kBaseWidth,
                            AN76BBFETAudioProcessorEditor::kBaseHeight - kTopBarH);

    // Cargar logo ADID exacto y tintarlo en rojo exacto (#FF0000) conservando alfa
    auto rawLogo = juce::ImageCache::getFromMemory (BinaryData::adidlogo_png, BinaryData::adidlogo_pngSize);
    if (rawLogo.isValid())
    {
        redLogoImage = juce::Image (juce::Image::ARGB, rawLogo.getWidth(), rawLogo.getHeight(), true);
        juce::Image::BitmapData srcData (rawLogo, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData dstData (redLogoImage, juce::Image::BitmapData::writeOnly);

        for (int y = 0; y < rawLogo.getHeight(); ++y)
            for (int x = 0; x < rawLogo.getWidth(); ++x)
            {
                const auto a = srcData.getPixelColour (x, y).getAlpha();
                if (a > 12)
                    dstData.setPixelColour (x, y, kExactRed.withAlpha (a));
            }
    }

    // Hero Knobs (exactamente en la posición de BEAUTY y BEAST)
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

    // Hitboxes invisibles para los interruptores cromados dibujados en paint()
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

    // Centro inferior (OUT) y columna derecha (LOW/HIGH/MIX)
    styleKnob (outKnob,  "small", 0.0);
    outKnob.setRange (-18.0, 18.0, 0.25);
    outKnob.setValue (0.0, juce::dontSendNotification);
    outKnob.onValueChange = [this]
    {
        // Mapea -18..+18 dB a sens/makeup o output
        const float mapped = juce::jlimit (0.0f, 10.0f, (float) ((outKnob.getValue() + 18.0) / 3.6));
        if (auto* param = processor.apvts.getParameter ("output"))
            param->setValueNotifyingHost (param->convertTo0to1 (mapped));
    };

    styleKnob (lowKnob,  "small", 0.0);
    styleKnob (highKnob, "small", 0.0);
    styleKnob (mixKnob,  "small", 100.0);

    // Top bar compacta (controles extra del 1176 sin ensuciar el faceplate)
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

    styleKnob (attackKnob,  "tiny", 4.0);
    styleKnob (releaseKnob, "tiny", 5.0);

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
        const float outV = processor.apvts.getRawParameterValue ("output")->load();
        outKnob.setValue (outV * 3.6 - 18.0, juce::dontSendNotification);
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

    // Attachments principales
    inputAtt   = std::make_unique<SliderAttachment> (processor.apvts, "input", inputKnob);
    outputAtt  = std::make_unique<SliderAttachment> (processor.apvts, "output", beastKnob);
    sensAtt    = std::make_unique<SliderAttachment> (processor.apvts, "sens", sensKnob);
    attackAtt  = std::make_unique<SliderAttachment> (processor.apvts, "attack", attackKnob);
    releaseAtt = std::make_unique<SliderAttachment> (processor.apvts, "release", releaseKnob);
    lowAtt     = std::make_unique<SliderAttachment> (processor.apvts, "low", lowKnob);
    highAtt    = std::make_unique<SliderAttachment> (processor.apvts, "high", highKnob);
    mixAtt     = std::make_unique<SliderAttachment> (processor.apvts, "mix", mixKnob);
    xfmrAtt    = std::make_unique<ButtonAttachment> (processor.apvts, "xfmr", xfmrHit);
    bypassAtt  = std::make_unique<ButtonAttachment> (processor.apvts, "bypass", bypassBtn);

    updateRadioVisuals();
}

AN76FaceplateComponent::~AN76FaceplateComponent()
{
    setLookAndFeel (nullptr);
}

void AN76FaceplateComponent::generateWrinkleTexture (int w, int h)
{
    wrinkleTex = juce::Image (juce::Image::RGB, w, h, true);
    juce::Image::BitmapData bd (wrinkleTex, juce::Image::BitmapData::writeOnly);
    juce::Random rng (761176);

    for (int y = 0; y < h; ++y)
    {
        // Sutil iluminación cenital sobre la placa negra rugosa
        const float vLight = 1.0f - (float) y / (float) h;
        const int base = 18 + (int) (vLight * 18.0f);
        for (int x = 0; x < w; ++x)
        {
            const int grain = rng.nextInt (19) - 9;
            const int ridge = ((x * 13 + y * 29) % 17 == 0) ? 4 : 0;
            const int v = juce::jlimit (6, 56, base + grain + ridge);
            bd.setPixelColour (x, y, juce::Colour::fromRGB ((juce::uint8) v,
                                                             (juce::uint8) v,
                                                             (juce::uint8) (v + 1)));
        }
    }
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
            on ? (isAll ? kStripeRed : juce::Colour (0xffd4d4d8)) : juce::Colour (0xff1a1b1e));
        ratioBtns[i].setColour (juce::TextButton::textColourOffId,
            on ? (isAll ? juce::Colours::white : juce::Colours::black) : kDimWhite);
    }

    const bool toneIsPre = ((int) processor.apvts.getRawParameterValue ("tonePos")->load() == 0);
    tonePosBtn.setButtonText (toneIsPre ? "TONE: PRE" : "TONE: POST");
    tonePosBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1b1e));
    tonePosBtn.setColour (juce::TextButton::textColourOffId, toneIsPre ? kOffWhite : kDimWhite);

    const bool bypassed = processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    bypassBtn.setButtonText (bypassed ? "BYPASS" : "ACTIVE");
    bypassBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1f5132));
    bypassBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff4ade80));
    bypassBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3a1d1f));
    bypassBtn.setColour (juce::TextButton::textColourOnId, juce::Colour (0xfffca5a5));
}

void AN76FaceplateComponent::updateMeters()
{
    const bool bypassed = processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    const float gr = bypassed ? 0.0f : processor.gainRedDb.load();
    displayedGrDb = gr;

    // 0 -> -44 deg (izquierda), 100 -> +44 deg (derecha)
    const float norm = juce::jlimit (0.0f, 1.0f, gr / 18.0f);
    const float targetDeg = -44.0f + norm * 88.0f;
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
            g.setFont (juce::FontOptions (12.5f, juce::Font::plain));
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
    // Tuerca hexagonal cromada
    g.setColour (juce::Colour (0xff070708));
    g.fillEllipse (cx - 12.0f, cy - 12.0f, 24.0f, 24.0f);
    juce::ColourGradient nut (juce::Colour (0xffc4c6cc), cx - 6.0f, cy - 8.0f,
                              juce::Colour (0xff3c3e42), cx + 6.0f, cy + 8.0f, false);
    g.setGradientFill (nut);
    g.fillEllipse (cx - 9.5f, cy - 9.5f, 19.0f, 19.0f);
    g.setColour (juce::Colour (0xff1c1d20));
    g.fillEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);

    // Palanca cromada
    const float dx = vertical ? 0.0f : (isOn ? 11.0f : -11.0f);
    const float dy = vertical ? (isOn ? -11.0f : 11.0f) : 0.0f;

    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawLine (cx, cy + 2.0f, cx + dx, cy + dy + 2.0f, 6.0f);

    juce::ColourGradient shaft (juce::Colour (0xfff2f2f5), cx - 2.0f, cy - 2.0f,
                                juce::Colour (0xff5c5f66), cx + dx, cy + dy, false);
    g.setGradientFill (shaft);
    g.drawLine (cx, cy, cx + dx, cy + dy, 5.2f);
    g.setColour (juce::Colour (0xffe8e8ec));
    g.fillEllipse (cx + dx - 3.6f, cy + dy - 3.6f, 7.2f, 7.2f);
}

void AN76FaceplateComponent::drawBlackMeter (juce::Graphics& g, juce::Rectangle<float> bounds) const
{
    // Marco exterior metálico oscuro tipo BB Tubes
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 5.0f), 14.0f);

    juce::ColourGradient housing (juce::Colour (0xff27292e), bounds.getCentreX(), bounds.getY(),
                                  juce::Colour (0xff0b0c0e), bounds.getCentreX(), bounds.getBottom(), false);
    g.setGradientFill (housing);
    g.fillRoundedRectangle (bounds, 12.0f);
    g.setColour (juce::Colour (0xff42454c));
    g.drawRoundedRectangle (bounds, 12.0f, 1.8f);

    // Cristal negro curvo con bisel cromado
    auto glass = bounds.reduced (14.0f, 12.0f).withTrimmedBottom (38.0f);
    g.setColour (juce::Colour (0xff040405));
    g.fillRoundedRectangle (glass, 22.0f);

    juce::ColourGradient bezel (juce::Colour (0xffd8d4c8), glass.getCentreX(), glass.getY(),
                                juce::Colour (0xff4c4842), glass.getCentreX(), glass.getBottom(), false);
    g.setGradientFill (bezel);
    g.drawRoundedRectangle (glass, 22.0f, 2.5f);

    // Reflejo de vidrio sutil en la parte superior
    juce::ColourGradient glint (juce::Colours::white.withAlpha (0.14f), glass.getCentreX(), glass.getY(),
                                juce::Colours::transparentWhite, glass.getCentreX(), glass.getY() + 36.0f, false);
    g.setGradientFill (glint);
    g.fillRoundedRectangle (glass.reduced (4.0f, 3.0f).withHeight (34.0f), 18.0f);

    // Escala blanca (0..60) + roja (70..100)
    const float pivotX = glass.getCentreX();
    const float pivotY = glass.getBottom() + 20.0f;
    const float arcR   = glass.getHeight() * 0.90f;

    juce::Path wArc, rArc;
    wArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, -0.78f, 0.19f, true);
    rArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, 0.19f, 0.78f, true);

    g.setColour (kOffWhite);
    g.strokePath (wArc, juce::PathStrokeType (1.8f));
    g.setColour (kMeterRed);
    g.strokePath (rArc, juce::PathStrokeType (2.6f));

    // Escala numérica
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    for (int i = 0; i <= 10; ++i)
    {
        const float t = (float) i / 10.0f;
        const float a = -0.74f + t * 1.48f;
        const float tx = pivotX + std::sin (a) * (arcR + 13.0f);
        const float ty = pivotY - std::cos (a) * (arcR + 13.0f);
        g.setColour (i >= 7 ? kMeterRed : kOffWhite);
        g.drawText (juce::String (i * 10), (int) tx - 14, (int) ty - 7, 28, 14, juce::Justification::centred);
    }

    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (11.0f, juce::Font::plain));
    g.drawText ("COMPRESSION", (int) glass.getX(), (int) glass.getBottom() - 36, (int) glass.getWidth(), 18, juce::Justification::centred);

    // Aguja fina roja/blanca
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (glass.reduced (2.0f).toNearestInt());
        const float rad = juce::degreesToRadians (currentNeedleDeg);
        const float len = arcR + 14.0f;
        g.setColour (kMeterRed);
        g.drawLine (pivotX, pivotY, pivotX + std::sin (rad) * len, pivotY - std::cos (rad) * len, 2.0f);
    }

    // Tornillo central inferior + alas metálicas horizontales (exacto a BB Tubes)
    const float scY = bounds.getBottom() - 23.0f;
    g.setColour (juce::Colour (0xff3c3f46));
    for (int i = -1; i <= 1; ++i)
    {
        g.drawLine (bounds.getX() + 18.0f, scY + i * 5.0f, bounds.getCentreX() - 20.0f, scY + i * 5.0f, 1.4f);
        g.drawLine (bounds.getCentreX() + 20.0f, scY + i * 5.0f, bounds.getRight() - 18.0f, scY + i * 5.0f, 1.4f);
    }
    g.setColour (juce::Colour (0xff121316));
    g.fillEllipse (bounds.getCentreX() - 13.0f, scY - 13.0f, 26.0f, 26.0f);
    juce::ColourGradient sg (juce::Colour (0xff787b82), bounds.getCentreX() - 5.0f, scY - 6.0f,
                             juce::Colour (0xff1e2024), bounds.getCentreX() + 6.0f, scY + 6.0f, true);
    g.setGradientFill (sg);
    g.fillEllipse (bounds.getCentreX() - 10.0f, scY - 10.0f, 20.0f, 20.0f);
    g.setColour (juce::Colour (0xff0a0a0c));
    g.drawLine (bounds.getCentreX() - 6.0f, scY - 5.0f, bounds.getCentreX() + 6.0f, scY + 5.0f, 2.4f);
}

void AN76FaceplateComponent::drawLogoExactRed (juce::Graphics& g, juce::Rectangle<float> bounds) const
{
    if (redLogoImage.isValid())
    {
        g.setOpacity (1.0f);
        g.drawImageWithin (redLogoImage,
                           (int) bounds.getX(), (int) bounds.getY(),
                           (int) bounds.getWidth(), (int) bounds.getHeight(),
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    }
}

void AN76FaceplateComponent::paint (juce::Graphics& g)
{
    // 1. Barra superior delgada tipo utilidad (fuera de la placa vintage)
    g.setColour (juce::Colour (0xff0d0e10));
    g.fillRect (0, 0, getWidth(), kTopBarH);
    g.setColour (juce::Colour (0xff2c2e33));
    g.drawHorizontalLine (kTopBarH - 1, 0.0f, (float) getWidth());

    g.setColour (kDimWhite);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("RATIO", 12, 0, 42, kTopBarH, juce::Justification::centredLeft);
    g.drawText ("ATK", 268, 0, 26, kTopBarH, juce::Justification::centredRight);
    g.drawText ("REL", 336, 0, 26, kTopBarH, juce::Justification::centredRight);
    g.drawText ("SIZE", scaleBox.getX() - 32, 0, 28, kTopBarH, juce::Justification::centredRight);

    // 2. Placa negra rugosa wrinkle-coat (exacta a la captura de BB Tubes)
    juce::Rectangle<float> plate { 0.0f, (float) kTopBarH, (float) getWidth(), (float) (getHeight() - kTopBarH) };
    if (wrinkleTex.isValid())
        g.drawImageAt (wrinkleTex, 0, kTopBarH);
    else
        g.fillRect (plate);

    // Marco metálico blanco/plateado redondeado exterior
    g.setColour (juce::Colour (0xffd8d8dc).withAlpha (0.75f));
    g.drawRoundedRectangle (plate.reduced (4.0f), 14.0f, 2.2f);

    // 3. Logo ADID en rojo exacto (#FF0000) en la posición exacta del escudo MAGMA
    drawLogoExactRed (g, { 114.0f, (float) kTopBarH + 14.0f, 84.0f, 62.0f });

    // 4. Título centrado superior (donde dice "BB TUBES")
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (15.5f, juce::Font::plain));
    g.drawText ("AN-76  FET", 410, kTopBarH + 18, 240, 22, juce::Justification::centred);

    // 5. LED indicador superior izquierdo
    const bool active = !(processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f);
    g.setColour (juce::Colour (0xff050506));
    g.fillEllipse (58.0f, (float) kTopBarH + 22.0f, 16.0f, 16.0f);
    g.setColour (active ? kExactRed : juce::Colour (0xff3a1010));
    g.fillEllipse (61.5f, (float) kTopBarH + 25.5f, 9.0f, 9.0f);

    // 6. Escalas de puntos blancas alrededor de las dos perillas HERO
    drawDotScale (g, inputKnob.getBounds().getCentre().toFloat(), 84.0f, true);
    drawDotScale (g, beastKnob.getBounds().getCentre().toFloat(), 84.0f, true);

    // Escalas de puntos pequeñas
    drawDotScale (g, sensKnob.getBounds().getCentre().toFloat(), 32.0f, false);
    drawDotScale (g, bassKnob.getBounds().getCentre().toFloat(), 32.0f, false);
    drawDotScale (g, outKnob.getBounds().getCentre().toFloat(),  36.0f, false);
    drawDotScale (g, lowKnob.getBounds().getCentre().toFloat(),  32.0f, false);
    drawDotScale (g, highKnob.getBounds().getCentre().toFloat(), 32.0f, false);
    drawDotScale (g, mixKnob.getBounds().getCentre().toFloat(),  32.0f, false);

    // 7. Etiquetas de las dos perillas Hero
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (21.0f, juce::Font::plain));
    g.drawText ("BEAUTY", inputKnob.getX() - 10, kTopBarH + 236, inputKnob.getWidth() + 20, 26, juce::Justification::centred);
    g.drawText ("BEAST",  beastKnob.getX() - 10, kTopBarH + 236, beastKnob.getWidth() + 20, 26, juce::Justification::centred);

    // 8. Medidor central negro estilo BB Tubes
    drawBlackMeter (g, { 406.0f, (float) kTopBarH + 62.0f, 248.0f, 178.0f });

    // 9. Interruptor cromado Type A / Type B (entre medidor y Beast)
    const bool isRevA = ((int) processor.apvts.getRawParameterValue ("rev")->load() == 0);
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
    g.drawText ("Type A", 854, kTopBarH + 108, 60, 16, juce::Justification::centred);
    g.drawText ("Type B", 854, kTopBarH + 178, 60, 16, juce::Justification::centred);
    drawChromeToggle (g, 884.0f, (float) kTopBarH + 150.0f, isRevA, true);

    // 10. Etiquetas columna izquierda
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("-12", 28, kTopBarH + 92, 26, 14, juce::Justification::centredLeft);
    g.drawText ("12",  80, kTopBarH + 92, 26, 14, juce::Justification::centredRight);
    g.drawText ("SENSITIVITY", 16, kTopBarH + 108, 100, 14, juce::Justification::centred);

    g.drawText ("0",   28, kTopBarH + 188, 22, 14, juce::Justification::centredLeft);
    g.drawText ("100", 80, kTopBarH + 188, 28, 14, juce::Justification::centredRight);
    g.drawText ("BASS RELIEF", 16, kTopBarH + 206, 100, 14, juce::Justification::centred);

    // Interruptor cromado TRANSFORMER
    const bool xfmrOn = processor.apvts.getRawParameterValue ("xfmr")->load() > 0.5f;
    g.drawText ("Off", 18, kTopBarH + 294, 28, 16, juce::Justification::centred);
    g.drawText ("On",  86, kTopBarH + 294, 28, 16, juce::Justification::centred);
    drawChromeToggle (g, 66.0f, (float) kTopBarH + 302.0f, xfmrOn, false);
    g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
    g.drawText ("TRANSFORMER", 14, kTopBarH + 324, 104, 16, juce::Justification::centred);

    // 11. Franjas rojas horizontales icónicas a ambos lados de OUT
    const float stripeY = (float) kTopBarH + 302.0f;
    g.setColour (kStripeRed);
    g.fillRect (130.0f, stripeY - 3.0f, 344.0f, 4.5f);
    g.fillRect (586.0f, stripeY - 3.0f, 340.0f, 4.5f);
    g.setColour (juce::Colour (0xff7c8088).withAlpha (0.5f));
    g.fillRect (130.0f, stripeY + 5.0f, 344.0f, 1.5f);
    g.fillRect (586.0f, stripeY + 5.0f, 340.0f, 1.5f);

    // Etiqueta OUT
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("-18", 482, kTopBarH + 326, 28, 14, juce::Justification::centredLeft);
    g.drawText ("18",  552, kTopBarH + 326, 26, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (13.0f, juce::Font::plain));
    g.drawText ("OUT", 500, kTopBarH + 340, 60, 16, juce::Justification::centred);

    // 12. Bracket blanco redondeado TONE (columna derecha)
    juce::Rectangle<float> toneBox { 948.0f, (float) kTopBarH + 40.0f, 92.0f, 196.0f };
    g.setColour (kOffWhite.withAlpha (0.78f));
    g.drawRoundedRectangle (toneBox, 10.0f, 1.4f);

    // Tapar parte superior para la palabra TONE
    g.setColour (juce::Colour (0xff1c1d20));
    g.fillRect (toneBox.getCentreX() - 26.0f, toneBox.getY() - 8.0f, 52.0f, 16.0f);
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (13.5f, juce::Font::plain));
    g.drawText ("TONE", (int) toneBox.getX(), (int) toneBox.getY() - 16, (int) toneBox.getWidth(), 18, juce::Justification::centred);

    g.setFont (juce::FontOptions (10.5f, juce::Font::plain));
    g.drawText ("-6",  958, kTopBarH + 100, 22, 14, juce::Justification::centredLeft);
    g.drawText ("+6",  1008, kTopBarH + 100, 24, 14, juce::Justification::centredRight);
    g.drawText ("LOW", 950, kTopBarH + 118, 88, 14, juce::Justification::centred);

    g.drawText ("-6",   958, kTopBarH + 194, 22, 14, juce::Justification::centredLeft);
    g.drawText ("+6",   1008, kTopBarH + 194, 24, 14, juce::Justification::centredRight);
    g.drawText ("HIGH", 950, kTopBarH + 212, 88, 14, juce::Justification::centred);

    // MIX (Dry/Wet)
    g.drawText ("Dry", 952, kTopBarH + 324, 28, 14, juce::Justification::centredLeft);
    g.drawText ("Wet", 1008, kTopBarH + 324, 28, 14, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (12.0f, juce::Font::plain));
    g.drawText ("MIX", 950, kTopBarH + 340, 88, 16, juce::Justification::centred);

    // Firma discreta (en la misma esquina que "By Waves Audio LTD.")
    g.setColour (kOffWhite.withAlpha (0.85f));
    g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
    g.drawText ("By Adid Nunez.", 760, kTopBarH + 316, 166, 16, juce::Justification::centredRight);
}

void AN76FaceplateComponent::resized()
{
    // Slim Top Bar
    for (int i = 0; i < 5; ++i)
        ratioBtns[i].setBounds (56 + i * 41, 6, 38, 22);

    attackKnob.setBounds  (296, 3, 28, 28);
    releaseKnob.setBounds (364, 3, 28, 28);
    tonePosBtn.setBounds  (412, 6, 86, 22);
    presetBox.setBounds   (520, 6, 180, 22);
    scaleBox.setBounds    (886, 6, 72, 22);
    bypassBtn.setBounds   (968, 6, 78, 22);

    // Columna izquierda
    sensKnob.setBounds (38, kTopBarH + 40, 56, 56);
    bassKnob.setBounds (38, kTopBarH + 136, 56, 56);
    xfmrHit.setBounds  (36, kTopBarH + 282, 60, 40);

    // Perillas Hero
    inputKnob.setBounds (214, kTopBarH + 74, 150, 150);
    beastKnob.setBounds (694, kTopBarH + 74, 150, 150);

    // Switch cromado Type A / Type B
    typeHit.setBounds (858, kTopBarH + 124, 52, 52);

    // OUT inferior central
    outKnob.setBounds (498, kTopBarH + 266, 64, 64);

    // Columna derecha (TONE + MIX)
    lowKnob.setBounds  (966, kTopBarH + 48, 56, 56);
    highKnob.setBounds (966, kTopBarH + 142, 56, 56);
    mixKnob.setBounds  (966, kTopBarH + 268, 56, 56);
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
