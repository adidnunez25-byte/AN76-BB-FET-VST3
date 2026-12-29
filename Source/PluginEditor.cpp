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
    const float r = size * 0.5f - (isHero ? 3.0f : 2.0f);

    // Sombra suave 3D realista bajo la perilla
    const int layers = isHero ? 4 : 3;
    for (int i = layers; i >= 1; --i)
    {
        const float spread = (float) i * (isHero ? 2.4f : 1.6f);
        const float yDrop  = (float) i * (isHero ? 2.2f : 1.4f);
        g.setColour (juce::Colours::black.withAlpha (isHero ? 0.24f : 0.26f));
        g.fillEllipse (cx - r - spread * 0.35f, cy - r + yDrop,
                       (r + spread * 0.35f) * 2.0f, (r + spread * 0.35f) * 2.0f);
    }

    // Perilla 3D 100% NEGRO MATE SIN BRILLO (cero reflejos espejo)
    juce::ColourGradient matteDome (juce::Colour (0xff26282e), cx - r * 0.34f, cy - r * 0.42f,
                                    juce::Colour (0xff0b0c0f), cx + r * 0.42f, cy + r * 0.50f, true);
    matteDome.addColour (0.58, juce::Colour (0xff17181c));
    g.setGradientFill (matteDome);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    // Aro exterior sutil en grafito mate para definir el volumen 3D sin brillo
    juce::ColourGradient matteRim (juce::Colour (0x554c5058), cx - r * 0.50f, cy - r * 0.70f,
                                   juce::Colour (0x28000000), cx + r * 0.50f, cy + r * 0.70f, false);
    g.setGradientFill (matteRim);
    g.drawEllipse (cx - r + 0.8f, cy - r + 0.8f, (r - 0.8f) * 2.0f, (r - 0.8f) * 2.0f, 1.3f);

    // Tapa interior escalonada 100% mate
    const float innerCapR = r * 0.72f;
    juce::ColourGradient innerCap (juce::Colour (0xff202227), cx - innerCapR * 0.30f, cy - innerCapR * 0.35f,
                                   juce::Colour (0xff0f1013), cx + innerCapR * 0.40f, cy + innerCapR * 0.45f, true);
    g.setGradientFill (innerCap);
    g.fillEllipse (cx - innerCapR, cy - innerCapR, innerCapR * 2.0f, innerCapR * 2.0f);
    g.setColour (juce::Colour (0x3c3f444e));
    g.drawEllipse (cx - innerCapR, cy - innerCapR, innerCapR * 2.0f, innerCapR * 2.0f, 1.0f);

    // Pestaña 3D + línea blanca afilada sobresaliendo ligeramente del borde
    const float innerR = r * 0.80f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float lineW = isHero ? 3.4f : 2.4f;
    const float lineLen = innerR * (isHero ? 0.88f : 0.82f);

    if (isHero)
    {
        juce::Path tab;
        tab.addRoundedRectangle (-5.0f, -r - 4.5f, 10.0f, 14.0f, 2.8f);
        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.fillPath (tab, juce::AffineTransform::rotation (angle).translated (cx + 1.0f, cy + 2.0f));
        g.setColour (juce::Colour (0xff202126));
        g.fillPath (tab, juce::AffineTransform::rotation (angle).translated (cx, cy));
        g.setColour (juce::Colour (0xff6a6e76).withAlpha (0.55f));
        g.strokePath (tab, juce::PathStrokeType (1.0f), juce::AffineTransform::rotation (angle).translated (cx, cy));
    }

    juce::Path needle;
    needle.addRoundedRectangle (-lineW * 0.5f, (isHero ? -r - 1.5f : -innerR + 2.0f), lineW, lineLen, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx + 1.2f, cy + 1.6f));
    g.setColour (juce::Colour (0xfff6f6f8));
    g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx, cy));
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
    const float corner = 22.0f;

    // 1. Hueco mecanizado 3D SUMERGIDO en la placa (sin sombra exterior saliente, SIN huecos laterales)
    juce::ColourGradient outerLip (juce::Colour (0xe6000000), bounds.getCentreX(), bounds.getY(),
                                   juce::Colour (0x88525660), bounds.getCentreX(), bounds.getBottom(), false);
    g.setGradientFill (outerLip);
    g.drawRoundedRectangle (bounds.expanded (1.5f), corner + 1.5f, 2.6f);

    // Carcasa 100% solida negro metalico anodizado (cierra los 2 huecos laterales/superiores)
    juce::Path outerClip;
    outerClip.addRoundedRectangle (bounds, corner);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (outerClip);

        juce::ColourGradient blackMetal (juce::Colour (0xff20232a), bounds.getX(), bounds.getY(),
                                         juce::Colour (0xff07080a), bounds.getRight(), bounds.getBottom(), false);
        blackMetal.addColour (0.28, juce::Colour (0xff292d36));
        blackMetal.addColour (0.58, juce::Colour (0xff101115));
        g.setGradientFill (blackMetal);
        g.fillRoundedRectangle (bounds, corner);

        // Sombras interiores suaves para mantener el efecto SUMERGIDO 3D limpio y continuo
        juce::ColourGradient topInset (juce::Colours::black.withAlpha (0.85f), bounds.getCentreX(), bounds.getY(),
                                       juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getY() + 24.0f, false);
        g.setGradientFill (topInset);
        g.fillRoundedRectangle (bounds, corner);

        juce::ColourGradient leftInset (juce::Colours::black.withAlpha (0.52f), bounds.getX(), bounds.getCentreY(),
                                        juce::Colours::transparentBlack, bounds.getX() + 14.0f, bounds.getCentreY(), false);
        g.setGradientFill (leftInset);
        g.fillRoundedRectangle (bounds, corner);

        juce::ColourGradient rightInset (juce::Colours::black.withAlpha (0.48f), bounds.getRight(), bounds.getCentreY(),
                                         juce::Colours::transparentBlack, bounds.getRight() - 14.0f, bounds.getCentreY(), false);
        g.setGradientFill (rightInset);
        g.fillRoundedRectangle (bounds, corner);

        g.setColour (juce::Colours::black.withAlpha (0.88f));
        g.drawRoundedRectangle (bounds.reduced (0.8f), corner - 0.8f, 2.6f);
    }

    // Ventana de cristal negro curvo amplia y sin huecos laterales
    const juce::Rectangle<float> glass (bounds.reduced (12.0f, 12.0f));
    const float glassCorner = 15.0f;
    juce::Path glassClip;
    glassClip.addRoundedRectangle (glass, glassCorner);

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (glassClip);

        juce::ColourGradient glassBg (juce::Colour (0xff050608), glass.getCentreX(), glass.getY(),
                                      juce::Colour (0xff0c0908), glass.getCentreX(), glass.getBottom(), false);
        g.setGradientFill (glassBg);
        g.fillRoundedRectangle (glass, glassCorner);

        juce::ColourGradient warmRim (juce::Colour (0x2cffcc80), glass.getCentreX(), glass.getBottom() + 12.0f,
                                      juce::Colours::transparentBlack, glass.getCentreX(), glass.getY() + glass.getHeight() * 0.25f, false);
        g.setGradientFill (warmRim);
        g.fillRoundedRectangle (glass, glassCorner);

        // Sombra extra interior superior para efecto hundido real
        juce::ColourGradient glassTopShade (juce::Colours::black.withAlpha (0.68f), glass.getCentreX(), glass.getY(),
                                            juce::Colours::transparentBlack, glass.getCentreX(), glass.getY() + 20.0f, false);
        g.setGradientFill (glassTopShade);
        g.fillRoundedRectangle (glass, glassCorner);

        // Reflejo diagonal sutil de cristal de estudio
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.07f), glass.getX() + glass.getWidth() * 0.20f, glass.getY(),
                                    juce::Colours::transparentWhite, glass.getX() + glass.getWidth() * 0.56f, glass.getY() + glass.getHeight() * 0.60f, false);
        g.setGradientFill (sheen);
        juce::Path sheenShape;
        sheenShape.startNewSubPath (glass.getX(), glass.getY());
        sheenShape.lineTo (glass.getX() + glass.getWidth() * 0.68f, glass.getY());
        sheenShape.quadraticTo (glass.getX() + glass.getWidth() * 0.36f, glass.getY() + glass.getHeight() * 0.42f,
                                glass.getX(), glass.getY() + glass.getHeight() * 0.56f);
        sheenShape.closeSubPath();
        g.fillPath (sheenShape);
    }

    g.setColour (juce::Colours::black.withAlpha (0.90f));
    g.drawRoundedRectangle (glass, glassCorner, 1.8f);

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
        // Logo metálico cromado 3D solo, con sombra 3D real proyectada sobre el acero rugoso
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

        // Sombra difusa profunda 3D
        g.setColour (juce::Colours::black.withAlpha (0.60f));
        g.drawImageWithin (badgeImage,
                           (int) bounds.getX() + 3, (int) bounds.getY() + 5,
                           (int) bounds.getWidth(), (int) bounds.getHeight(),
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize,
                           true);

        // Sombra cercana de relieve
        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.drawImageWithin (badgeImage,
                           (int) bounds.getX() + 1, (int) bounds.getY() + 2,
                           (int) bounds.getWidth(), (int) bounds.getHeight(),
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize,
                           true);

        g.setOpacity (1.0f);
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

    // 3. Logo metálico cromado 3D ADID (ligeramente más pequeño y con relieve 3D)
    drawBadge (g, { 70.0f, (float) kTopBarH + 16.0f, 88.0f, 58.0f });

    // 4. LED indicador
    const bool active = !(processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f);
    g.setColour (juce::Colour (0xff050506));
    g.fillEllipse (38.0f, (float) kTopBarH + 36.0f, 16.0f, 16.0f);
    g.setColour (active ? juce::Colour (0xffff1a1a) : juce::Colour (0xff3a1010));
    g.fillEllipse (41.5f, (float) kTopBarH + 39.5f, 9.0f, 9.0f);

    // 6. Escalas limpias con círculos huecos alrededor de INPUT y OUTPUT (-30%)
    drawDotScale (g, inputKnob.getBounds().getCentre().toFloat(),   70.0f, true);
    drawDotScale (g, outputKnob.getBounds().getCentre().toFloat(),   70.0f, true);
    drawDotScale (g, bassKnob.getBounds().getCentre().toFloat(),    40.0f, false);
    drawDotScale (g, mixKnob.getBounds().getCentre().toFloat(),     36.0f, false);
    drawDotScale (g, attackKnob.getBounds().getCentre().toFloat(),  40.0f, false);
    drawDotScale (g, releaseKnob.getBounds().getCentre().toFloat(), 40.0f, false);

    // 7. Etiquetas de las dos perillas HERO
    g.setColour (kOffWhite);
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText ("INPUT",  inputKnob.getBounds().getCentreX() - 75,  kTopBarH + 224, 150, 24, juce::Justification::centred);
    g.drawText ("OUTPUT", outputKnob.getBounds().getCentreX() - 75, kTopBarH + 224, 150, 24, juce::Justification::centred);

    // 8. Vúmetro central arqueado 3D sumergido negro metálico — llena todo el centro sin hueco
    drawBlackMeter (g, { 326.0f, (float) kTopBarH + 12.0f, 350.0f, 238.0f });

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
        // Botones de RATIO 100% NEGRO MATE SIN BRILLO
        if (isActive)
        {
            juce::ColourGradient activeMatte (juce::Colour (0xffd6d8de), rb.getCentreX(), rb.getY(),
                                              juce::Colour (0xffb2b6be), rb.getCentreX(), rb.getBottom(), false);
            g.setGradientFill (activeMatte);
            g.fillRoundedRectangle (rb, 2.5f);
            g.setColour (juce::Colour (0x88686c76));
            g.drawRoundedRectangle (rb, 2.5f, 1.0f);
        }
        else
        {
            juce::ColourGradient offMatte (juce::Colour (0xff1d1f24), rb.getCentreX(), rb.getY(),
                                           juce::Colour (0xff101114), rb.getCentreX(), rb.getBottom(), false);
            g.setGradientFill (offMatte);
            g.fillRoundedRectangle (rb, 2.5f);
            g.setColour (juce::Colour (0x662c2f36));
            g.drawRoundedRectangle (rb, 2.5f, 1.0f);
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
    g.setColour (kOffWhite);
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

    // 13. Firma discreta a la izquierda bajo la franja roja (balance simetrico)
    g.setColour (kOffWhite.withAlpha (0.78f));
    g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
    g.drawText ("By Adid Nunez.", 152, kTopBarH + 324, 180, 16, juce::Justification::centredLeft);

    // 14. Titulo CLA 1176 GRANDE en la parte inferior SIN agrandar el compresor (1060x414)
    const juce::Rectangle<int> titleRect (584, kTopBarH + 300, 336, 56);
    const juce::String titleText ("CLA  1176");
    juce::Font displayFont = juce::Font (juce::FontOptions ("Impact", 54.0f, juce::Font::bold)).withExtraKerningFactor (0.12f);
    if (! juce::Font::findAllTypefaceNames().contains ("Impact"))
        displayFont = juce::Font (juce::FontOptions ("Arial Black", 46.0f, juce::Font::bold)).withExtraKerningFactor (0.08f);
    g.setFont (displayFont);

    g.setColour (juce::Colours::black.withAlpha (0.88f));
    g.drawText (titleText, titleRect.translated (0, 3), juce::Justification::centredRight);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawText (titleText, titleRect.translated (2, 1), juce::Justification::centredRight);

    // Acabado blanco hueso / crema suave texturizado (estilo vintage CLA-76)
    juce::ColourGradient titleGrad (juce::Colour (0xfff4eee0), (float) titleRect.getCentreX(), (float) titleRect.getY() + 4.0f,
                                    juce::Colour (0xffc9bfaa), (float) titleRect.getCentreX(), (float) titleRect.getBottom() - 6.0f, false);
    titleGrad.addColour (0.48, juce::Colour (0xffebe3d0));
    titleGrad.addColour (0.56, juce::Colour (0xffddd3be));
    g.setGradientFill (titleGrad);
    g.drawText (titleText, titleRect, juce::Justification::centredRight);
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

    // Perillas principales INPUT y OUTPUT reducidas un 30% (98x98) centradas junto al vúmetro ampliado
    inputKnob.setBounds  (186, kTopBarH + 92, 98, 98);
    outputKnob.setBounds (718, kTopBarH + 92, 98, 98);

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
