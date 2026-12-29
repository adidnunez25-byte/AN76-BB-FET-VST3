#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    // Paleta exacta estilo Waves BB Tubes + Logo rojo exacto
    const juce::Colour kExactRed   { 0xffff0000 }; // Rojo exacto para el logo ADID
    const juce::Colour kAmber      { 0xfff59e0b };
    const juce::Colour kAmberLight { 0xfffcd34d };
    const juce::Colour kHotRed     { 0xffef4444 };
    const juce::Colour kHotRedLit  { 0xfffca5a5 };
    const juce::Colour kCyanBlue   { 0xff38bdf8 };
    const juce::Colour kGreen      { 0xff22c55e };
    const juce::Colour kText       { 0xffeceef2 };
    const juce::Colour kMuted      { 0xff8d95a5 };
}

// ============================================================================
// Custom LookAndFeel (Perillas estilo hardware BB Tubes / 1176)
// ============================================================================
AN76LookAndFeel::AN76LookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff171a21));
    setColour (juce::ComboBox::textColourId, kText);
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff343a47));
    setColour (juce::ComboBox::arrowColourId, kAmber);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff171a21));
    setColour (juce::PopupMenu::textColourId, kText);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kAmber);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
}

void AN76LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float startAngle, float endAngle,
                                        juce::Slider& slider)
{
    const float radius = juce::jmin (width, height) * 0.5f - 6.0f;
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const bool isMacro = (slider.getComponentID() == "macroAmber" || slider.getComponentID() == "macroRed");
    const bool isAmber = (slider.getComponentID() == "macroAmber");
    const juce::Colour accent = isAmber ? kAmber : (slider.getComponentID() == "macroRed" ? kHotRed : juce::Colour (0xffe2e8f0));

    // Marcas radiales luminosas alrededor de las perillas grandes
    if (isMacro)
    {
        constexpr int numTicks = 21;
        const float innerTick = radius + 2.0f;
        const float outerTick = radius + 9.0f;
        for (int i = 0; i < numTicks; ++i)
        {
            const float norm = (float) i / (float) (numTicks - 1);
            const float ang = startAngle + norm * (endAngle - startAngle);
            const bool lit = (norm <= sliderPos + 0.01f);

            const float sx = cx + std::sin (ang) * innerTick;
            const float sy = cy - std::cos (ang) * innerTick;
            const float ex = cx + std::sin (ang) * outerTick;
            const float ey = cy - std::cos (ang) * outerTick;

            g.setColour (lit ? accent : juce::Colour (0xff4b5261));
            g.drawLine (sx, sy, ex, ey, lit ? 2.4f : 1.5f);
        }
    }

    const float bodyR = isMacro ? radius - 4.0f : radius;

    // Sombra proyectada
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (cx - bodyR, cy - bodyR + (isMacro ? 5.0f : 3.0f), bodyR * 2.0f, bodyR * 2.0f);

    // Anillo exterior metálico
    juce::ColourGradient outerGrad (
        juce::Colour (0xff434a59), cx - bodyR * 0.5f, cy - bodyR * 0.7f,
        juce::Colour (0xff101216), cx + bodyR * 0.6f, cy + bodyR * 0.8f, true);
    g.setGradientFill (outerGrad);
    g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    if (isMacro)
    {
        g.setColour (accent.withAlpha (0.55f));
        g.drawEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 2.0f);
    }
    else
    {
        g.setColour (juce::Colour (0xff2e3440));
        g.drawEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.4f);
    }

    // Tapa interior de la perilla
    const float capR = bodyR * 0.76f;
    juce::ColourGradient capGrad (
        juce::Colour (0xff2e333f), cx - capR * 0.3f, cy - capR * 0.4f,
        juce::Colour (0xff121419), cx + capR * 0.5f, cy + capR * 0.7f, true);
    g.setGradientFill (capGrad);
    g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    // Indicador / aguja de la perilla
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    juce::Path pointer;
    const float pw = isMacro ? 4.4f : 2.8f;
    const float ph = capR * 0.62f;
    pointer.addRoundedRectangle (-pw * 0.5f, -capR + 4.0f, pw, ph, 2.0f);

    g.setColour (accent);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

// ============================================================================
// Faceplate principal (diseño escalable 100% - 200%)
// ============================================================================
AN76FaceplateComponent::AN76FaceplateComponent (AN76BBFETAudioProcessor& p, AN76LookAndFeel& l)
    : processor (p), laf (l)
{
    setLookAndFeel (&laf);

    // Cargar logo ADID y tintarlo exactamente en rojo (#FF0000) conservando su alfa original
    auto rawLogo = juce::ImageCache::getFromMemory (BinaryData::adidlogo_png, BinaryData::adidlogo_pngSize);
    if (rawLogo.isValid())
    {
        redLogoImage = juce::Image (juce::Image::ARGB, rawLogo.getWidth(), rawLogo.getHeight(), true);
        juce::Image::BitmapData srcData (rawLogo, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData dstData (redLogoImage, juce::Image::BitmapData::writeOnly);

        for (int y = 0; y < rawLogo.getHeight(); ++y)
        {
            for (int x = 0; x < rawLogo.getWidth(); ++x)
            {
                const auto srcPx = srcData.getPixelColour (x, y);
                const auto alpha = srcPx.getAlpha();
                if (alpha > 12)
                {
                    dstData.setPixelColour (x, y, kExactRed.withAlpha (alpha));
                }
            }
        }
    }

    // Perillas Macro centrales (Input = Ámbar / Output = Rojo)
    inputKnob.setComponentID ("macroAmber");
    inputKnob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    inputKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    inputKnob.setDoubleClickReturnValue (true, 5.0);
    addAndMakeVisible (inputKnob);

    outputKnob.setComponentID ("macroRed");
    outputKnob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    outputKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    outputKnob.setDoubleClickReturnValue (true, 5.0);
    addAndMakeVisible (outputKnob);

    // Perillas pequeñas
    styleSmallKnob (sensKnob, "sens");
    styleSmallKnob (attackKnob, "attack");
    styleSmallKnob (releaseKnob, "release");
    styleSmallKnob (lowKnob, "low");
    styleSmallKnob (highKnob, "high");
    styleSmallKnob (mixKnob, "mix");

    // Attachments de perillas
    inputAtt   = std::make_unique<SliderAttachment> (processor.apvts, "input", inputKnob);
    outputAtt  = std::make_unique<SliderAttachment> (processor.apvts, "output", outputKnob);
    sensAtt    = std::make_unique<SliderAttachment> (processor.apvts, "sens", sensKnob);
    attackAtt  = std::make_unique<SliderAttachment> (processor.apvts, "attack", attackKnob);
    releaseAtt = std::make_unique<SliderAttachment> (processor.apvts, "release", releaseKnob);
    lowAtt     = std::make_unique<SliderAttachment> (processor.apvts, "low", lowKnob);
    highAtt    = std::make_unique<SliderAttachment> (processor.apvts, "high", highKnob);
    mixAtt     = std::make_unique<SliderAttachment> (processor.apvts, "mix", mixKnob);

    // Botones Ratio 1176
    static constexpr const char* kRatioLabels[] = { "4:1", "8:1", "12:1", "20:1", "ALL" };
    for (int i = 0; i < 5; ++i)
    {
        ratioBtns[i].setButtonText (kRatioLabels[i]);
        styleChoiceButton (ratioBtns[i], i == 4);
        ratioBtns[i].onClick = [this, i]
        {
            if (auto* param = processor.apvts.getParameter ("ratio"))
                param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
            updateRadioVisuals();
        };
        addAndMakeVisible (ratioBtns[i]);
    }

    // Revision A / D
    revABtn.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter ("rev"))
            param->setValueNotifyingHost (0.0f);
        updateRadioVisuals();
    };
    revDBtn.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter ("rev"))
            param->setValueNotifyingHost (1.0f);
        updateRadioVisuals();
    };
    addAndMakeVisible (revABtn);
    addAndMakeVisible (revDBtn);

    // Bass Relief (Sidechain HPF)
    static constexpr const char* kBrLabels[] = { "OFF", "80", "160", "250" };
    for (int i = 0; i < 4; ++i)
    {
        brBtns[i].setButtonText (kBrLabels[i]);
        brBtns[i].onClick = [this, i]
        {
            if (auto* param = processor.apvts.getParameter ("bassRelief"))
                param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
            updateRadioVisuals();
        };
        addAndMakeVisible (brBtns[i]);
    }

    // Tone Pre/Post
    tonePosBtn.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter ("tonePos"))
        {
            const bool isPre = (param->getValue() < 0.5f);
            param->setValueNotifyingHost (isPre ? 1.0f : 0.0f);
        }
        updateRadioVisuals();
    };
    addAndMakeVisible (tonePosBtn);

    // Transformer & Bypass
    xfmrBtn.setClickingTogglesState (true);
    xfmrBtn.onClick = [this] { updateRadioVisuals(); };
    addAndMakeVisible (xfmrBtn);
    xfmrAtt = std::make_unique<ButtonAttachment> (processor.apvts, "xfmr", xfmrBtn);

    bypassBtn.setClickingTogglesState (true);
    bypassBtn.onClick = [this] { updateRadioVisuals(); };
    addAndMakeVisible (bypassBtn);
    bypassAtt = std::make_unique<ButtonAttachment> (processor.apvts, "bypass", bypassBtn);

    // VU Mode buttons
    auto setupVuBtn = [this](juce::TextButton& b, int mode)
    {
        b.onClick = [this, mode] { vuMode = mode; updateRadioVisuals(); repaint(); };
        addAndMakeVisible (b);
    };
    setupVuBtn (vuInBtn, 0);
    setupVuBtn (vuGrBtn, 1);
    setupVuBtn (vuOutBtn, 2);

    // Selector de presets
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
        updateRadioVisuals();
        repaint();
    };
    addAndMakeVisible (presetBox);

    // Menu de porcentaje de tamano (100% a 200%)
    scaleBox.addItem ("100%", 100);
    scaleBox.addItem ("125%", 125);
    scaleBox.addItem ("150%", 150);
    scaleBox.addItem ("175%", 175);
    scaleBox.addItem ("200%", 200);
    scaleBox.setSelectedId (100, juce::dontSendNotification);
    scaleBox.setTooltip ("Tamano de la interfaz (100% a 200%)");
    scaleBox.onChange = [this]
    {
        const float newScale = (float) scaleBox.getSelectedId() / 100.0f;
        if (onScaleChanged) onScaleChanged (newScale);
    };
    addAndMakeVisible (scaleBox);

    updateRadioVisuals();
}

AN76FaceplateComponent::~AN76FaceplateComponent()
{
    setLookAndFeel (nullptr);
}

void AN76FaceplateComponent::styleSmallKnob (juce::Slider& s, const juce::String&)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (s);
}

void AN76FaceplateComponent::styleChoiceButton (juce::TextButton& b, bool)
{
    b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff242933));
    b.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffcbd5e1));
}

void AN76FaceplateComponent::updateRadioVisuals()
{
    const int ratioIdx = (int) processor.apvts.getRawParameterValue ("ratio")->load();
    for (int i = 0; i < 5; ++i)
    {
        const bool active = (i == ratioIdx);
        const bool isAll = (i == 4);
        ratioBtns[i].setColour (juce::TextButton::buttonColourId,
            active ? (isAll ? kHotRed : kAmber) : juce::Colour (0xff242933));
        ratioBtns[i].setColour (juce::TextButton::textColourOffId,
            active ? (isAll ? juce::Colours::white : juce::Colours::black) : juce::Colour (0xffcfd5df));
        ratioBtns[i].repaint();
    }

    const int revIdx = (int) processor.apvts.getRawParameterValue ("rev")->load();
    revABtn.setColour (juce::TextButton::buttonColourId, revIdx == 0 ? kCyanBlue.withAlpha (0.28f) : juce::Colour (0xff14171d));
    revABtn.setColour (juce::TextButton::textColourOffId, revIdx == 0 ? juce::Colour (0xff7dd3fc) : kMuted);
    revDBtn.setColour (juce::TextButton::buttonColourId, revIdx == 1 ? juce::Colour (0xff2f3542) : juce::Colour (0xff14171d));
    revDBtn.setColour (juce::TextButton::textColourOffId, revIdx == 1 ? juce::Colours::white : kMuted);

    const int brIdx = (int) processor.apvts.getRawParameterValue ("bassRelief")->load();
    for (int i = 0; i < 4; ++i)
    {
        const bool active = (i == brIdx);
        brBtns[i].setColour (juce::TextButton::buttonColourId, active ? kAmber : juce::Colour (0xff181b22));
        brBtns[i].setColour (juce::TextButton::textColourOffId, active ? juce::Colours::black : kMuted);
    }

    const bool toneIsPre = ((int) processor.apvts.getRawParameterValue ("tonePos")->load() == 0);
    tonePosBtn.setButtonText (toneIsPre ? "PRE" : "POST");
    tonePosBtn.setColour (juce::TextButton::buttonColourId, toneIsPre ? kAmber.withAlpha (0.24f) : juce::Colour (0xff1b1f27));
    tonePosBtn.setColour (juce::TextButton::textColourOffId, toneIsPre ? kAmberLight : kMuted);

    const bool xfmrOn = processor.apvts.getRawParameterValue ("xfmr")->load() > 0.5f;
    xfmrBtn.setButtonText (xfmrOn ? "ON" : "OFF");
    xfmrBtn.setColour (juce::TextButton::buttonColourId, xfmrOn ? kAmber.withAlpha (0.24f) : juce::Colour (0xff1b1f27));
    xfmrBtn.setColour (juce::TextButton::textColourOffId, xfmrOn ? kAmberLight : kMuted);
    xfmrBtn.setColour (juce::TextButton::buttonOnColourId, kAmber.withAlpha (0.24f));
    xfmrBtn.setColour (juce::TextButton::textColourOnId, kAmberLight);

    const bool bypassed = processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    bypassBtn.setButtonText (bypassed ? "BYPASS" : "ACTIVE");
    bypassBtn.setColour (juce::TextButton::buttonColourId, kGreen.withAlpha (0.20f));
    bypassBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff4ade80));
    bypassBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff2c313b));
    bypassBtn.setColour (juce::TextButton::textColourOnId, kMuted);

    auto styleVu = [](juce::TextButton& b, bool on)
    {
        b.setColour (juce::TextButton::buttonColourId, on ? kAmber : juce::Colour (0xff1a1d24));
        b.setColour (juce::TextButton::textColourOffId, on ? juce::Colours::black : kMuted);
    };
    styleVu (vuInBtn, vuMode == 0);
    styleVu (vuGrBtn, vuMode == 1);
    styleVu (vuOutBtn, vuMode == 2);
}

void AN76FaceplateComponent::updateMeters()
{
    const bool bypassed = processor.apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    const float gr = bypassed ? 0.0f : processor.gainRedDb.load();
    displayedGrDb = gr;

    float targetDeg = 22.0f;
    if (bypassed)
    {
        targetDeg = -48.0f;
    }
    else if (vuMode == 1) // GR
    {
        const float clamped = juce::jlimit (0.0f, 20.0f, gr);
        targetDeg = 22.0f - (clamped / 20.0f) * 68.0f;
    }
    else if (vuMode == 0) // IN
    {
        const float db = processor.inputLevelDb.load();
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 42.0f) / 42.0f);
        targetDeg = -48.0f + norm * 92.0f;
    }
    else // OUT
    {
        const float db = processor.outputLevelDb.load();
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 42.0f) / 42.0f);
        targetDeg = -48.0f + norm * 92.0f;
    }

    const float speed = (targetDeg < currentNeedleDeg) ? 0.30f : 0.14f;
    currentNeedleDeg += (targetDeg - currentNeedleDeg) * speed;

    repaint();
}

void AN76FaceplateComponent::drawScrew (juce::Graphics& g, float cx, float cy) const
{
    const float r = 6.0f;
    juce::ColourGradient grad (juce::Colour (0xff788090), cx - 2.0f, cy - 2.0f,
                               juce::Colour (0xff1c1f26), cx + 3.0f, cy + 3.0f, true);
    g.setGradientFill (grad);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (juce::Colour (0xff111318));
    g.drawLine (cx - 3.5f, cy - 2.0f, cx + 3.5f, cy + 2.0f, 1.6f);
}

void AN76FaceplateComponent::drawMacroGlow (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour colour) const
{
    juce::ColourGradient glow (colour.withAlpha (0.28f), centre.x, centre.y,
                               colour.withAlpha (0.0f), centre.x + radius, centre.y, true);
    g.setGradientFill (glow);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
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
    else
    {
        g.setColour (kExactRed);
        g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
        g.drawText ("ADID", bounds, juce::Justification::centredLeft);
    }
}

void AN76FaceplateComponent::drawVUMeter (juce::Graphics& g, juce::Rectangle<float> bounds) const
{
    // Carcasa oscura
    g.setColour (juce::Colour (0xff0b0c10));
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (juce::Colour (0xff313744));
    g.drawRoundedRectangle (bounds, 10.0f, 2.0f);

    // Cristal retroiluminado ámbar
    auto glass = bounds.reduced (9.0f, 9.0f).withTrimmedBottom (26.0f);
    juce::ColourGradient bg (juce::Colour (0xffffe9b5), glass.getCentreX(), glass.getY(),
                             juce::Colour (0xffd5963c), glass.getCentreX(), glass.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (glass, 6.0f);

    // Arco de escala
    const float pivotX = glass.getCentreX();
    const float pivotY = glass.getBottom() + 10.0f;
    const float arcR = glass.getHeight() * 0.88f;

    juce::Path blackArc, redArc;
    blackArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, -0.88f, 0.34f, true);
    redArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, 0.34f, 0.88f, true);

    g.setColour (juce::Colour (0xff1d1812));
    g.strokePath (blackArc, juce::PathStrokeType (2.2f));
    g.setColour (juce::Colour (0xffb91c1c));
    g.strokePath (redArc, juce::PathStrokeType (3.8f));

    // Etiquetas numéricas
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    static constexpr const char* kMarks[] = { "-20", "-10", "-7", "-5", "-3", "0", "+3" };
    static constexpr float kAngs[] = { -0.82f, -0.52f, -0.26f, -0.02f, 0.22f, 0.45f, 0.72f };
    for (int i = 0; i < 7; ++i)
    {
        const float tx = pivotX + std::sin (kAngs[i]) * (arcR - 14.0f);
        const float ty = pivotY - std::cos (kAngs[i]) * (arcR - 14.0f);
        g.setColour (i >= 5 ? juce::Colour (0xffa81d15) : juce::Colour (0xff1d1812));
        g.drawText (kMarks[i], (int) tx - 14, (int) ty - 7, 28, 14, juce::Justification::centred);
    }

    g.setColour (juce::Colour (0xff2b2116));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("VU", (int) glass.getX(), (int) glass.getCentreY() + 2, (int) glass.getWidth(), 20, juce::Justification::centred);

    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    const char* modeLbl = vuMode == 0 ? "INPUT LEVEL (RMS)" : (vuMode == 1 ? "GAIN REDUCTION (dB)" : "OUTPUT LEVEL (RMS)");
    g.drawText (modeLbl, (int) glass.getX(), (int) glass.getBottom() - 20, (int) glass.getWidth(), 14, juce::Justification::centred);

    // Aguja animada
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (glass.toNearestInt());
        const float rad = juce::degreesToRadians (currentNeedleDeg);
        const float len = arcR + 10.0f;
        const float tipX = pivotX + std::sin (rad) * len;
        const float tipY = pivotY - std::cos (rad) * len;
        g.setColour (juce::Colour (0xff1a1410));
        g.drawLine (pivotX, pivotY, tipX, tipY, 2.2f);
        g.fillEllipse (pivotX - 7.0f, pivotY - 7.0f, 14.0f, 14.0f);
    }

    // Lectura numerica GR
    g.setColour (juce::Colour (0xfffbbf24));
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    const juce::String grTxt = displayedGrDb > 0.05f ? ("-" + juce::String (displayedGrDb, 1) + " dB") : "0.0 dB";
    g.drawText (grTxt, (int) bounds.getRight() - 78, (int) bounds.getBottom() - 28, 68, 20, juce::Justification::centredRight);
}

void AN76FaceplateComponent::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Fondo metálico cepillado oscuro estilo BB Tubes
    juce::ColourGradient bgGrad (
        juce::Colour (0xff232730), bounds.getCentreX(), 0.0f,
        juce::Colour (0xff101116), bounds.getCentreX(), bounds.getBottom(), false);
    g.setGradientFill (bgGrad);
    g.fillRoundedRectangle (bounds, 14.0f);

    // Textura sutil de líneas cepilladas
    g.setColour (juce::Colours::white.withAlpha (0.014f));
    for (int y = 4; y < getHeight(); y += 3)
        g.drawHorizontalLine (y, 12.0f, (float) getWidth() - 12.0f);

    // Borde exterior biselado
    g.setColour (juce::Colour (0xff383e4b));
    g.drawRoundedRectangle (bounds.reduced (1.0f), 14.0f, 2.0f);

    // Tornillos en las 4 esquinas
    drawScrew (g, 18.0f, 18.0f);
    drawScrew (g, (float) getWidth() - 18.0f, 18.0f);
    drawScrew (g, 18.0f, (float) getHeight() - 18.0f);
    drawScrew (g, (float) getWidth() - 18.0f, (float) getHeight() - 18.0f);

    // Barra superior
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawHorizontalLine (68, 28.0f, (float) getWidth() - 28.0f);

    // Logo ADID en ROJO EXACTO (#FF0000)
    drawLogoExactRed (g, { 34.0f, 11.0f, 66.0f, 50.0f });

    // Titulo del modelo
    g.setColour (juce::Colour (0xffe2e8f0));
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawText ("AN-76 BB FET", 110, 18, 175, 22, juce::Justification::centredLeft);

    g.setColour (kMuted);
    g.setFont (juce::FontOptions (10.0f, juce::Font::plain));
    g.drawText ("1176 FET COMPRESSOR · DOUBLE STAGE", 110, 38, 230, 14, juce::Justification::centredLeft);

    // Halos luminosos detrás de las dos perillas macro
    drawMacroGlow (g, inputKnob.getBounds().getCentre().toFloat(), 118.0f, kAmber);
    drawMacroGlow (g, outputKnob.getBounds().getCentre().toFloat(), 118.0f, kHotRed);

    // Etiquetas superiores e inferiores de las perillas macro
    g.setColour (kMuted);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ("STAGE 1 · INPUT", inputKnob.getX(), 88, inputKnob.getWidth(), 16, juce::Justification::centred);
    g.drawText ("STAGE 2 · OUTPUT", outputKnob.getX(), 88, outputKnob.getWidth(), 16, juce::Justification::centred);

    g.setColour (kAmberLight);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("INPUT", inputKnob.getX(), 296, inputKnob.getWidth(), 26, juce::Justification::centred);
    g.setColour (kMuted);
    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText ("DRIVE / EVEN WARMTH", inputKnob.getX() - 10, 320, inputKnob.getWidth() + 20, 14, juce::Justification::centred);

    g.setColour (kHotRedLit);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("OUTPUT", outputKnob.getX(), 296, outputKnob.getWidth(), 26, juce::Justification::centred);
    g.setColour (kMuted);
    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText ("MAKEUP / FET GRIT", outputKnob.getX() - 10, 320, outputKnob.getWidth() + 20, 14, juce::Justification::centred);

    // Readouts digitales de las macros
    auto drawReadout = [&](juce::Rectangle<int> r, const juce::String& txt)
    {
        g.setColour (juce::Colour (0xff0c0e12));
        g.fillRoundedRectangle (r.toFloat(), 5.0f);
        g.setColour (juce::Colour (0xff2b313e));
        g.drawRoundedRectangle (r.toFloat(), 5.0f, 1.0f);
        g.setColour (kText);
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawText (txt, r, juce::Justification::centred);
    };
    drawReadout ({ inputKnob.getBounds().getCentreX() - 32, 340, 64, 22 },
                 juce::String (processor.apvts.getRawParameterValue ("input")->load(), 1));
    drawReadout ({ outputKnob.getBounds().getCentreX() - 32, 340, 64, 22 },
                 juce::String (processor.apvts.getRawParameterValue ("output")->load(), 1));

    // Medidor VU central
    drawVUMeter (g, { 334.0f, 94.0f, 292.0f, 168.0f });

    // Etiqueta RATIO
    g.setColour (kMuted);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("RATIO", 334, 276, 292, 14, juce::Justification::centred);

    // Panel inferior de controles secundarios
    juce::Rectangle<float> strip { 30.0f, 386.0f, (float) getWidth() - 60.0f, 118.0f };
    g.setColour (juce::Colour (0xff0d0f14).withAlpha (0.85f));
    g.fillRoundedRectangle (strip, 10.0f);
    g.setColour (juce::Colour (0xff2a303c));
    g.drawRoundedRectangle (strip, 10.0f, 1.2f);

    // Etiquetas y valores de controles inferiores
    auto drawSmallLabel = [&](juce::Component& comp, const juce::String& name, const juce::String& val)
    {
        auto b = comp.getBounds();
        g.setColour (juce::Colour (0xffcbd5e1));
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.drawText (name, b.getX() - 12, strip.getY() + 74, b.getWidth() + 24, 14, juce::Justification::centred);

        if (val.isNotEmpty())
        {
            g.setColour (kAmber);
            g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
            g.drawText (val, b.getX() - 16, strip.getY() + 90, b.getWidth() + 32, 14, juce::Justification::centred);
        }
    };

    const float sensV = processor.apvts.getRawParameterValue ("sens")->load();
    const float atkV  = processor.apvts.getRawParameterValue ("attack")->load();
    const float relV  = processor.apvts.getRawParameterValue ("release")->load();
    const float lowV  = processor.apvts.getRawParameterValue ("low")->load();
    const float highV = processor.apvts.getRawParameterValue ("high")->load();
    const float mixV  = processor.apvts.getRawParameterValue ("mix")->load();

    const int atkUs = juce::roundToInt ((0.0008f - ((atkV - 1.0f) / 6.0f) * 0.00078f) * 1.0e6f);
    const float relMs = 1100.0f * std::pow (0.05f / 1.1f, (relV - 1.0f) / 6.0f);
    const juce::String relTxt = relMs >= 1000.0f ? (juce::String (relMs / 1000.0f, 2) + " s") : (juce::String (juce::roundToInt (relMs)) + " ms");

    drawSmallLabel (sensKnob,    "SENS",    (sensV >= 0 ? "+" : "") + juce::String (sensV, 1) + " dB");
    drawSmallLabel (attackKnob,  "ATTACK",  juce::String (atkUs) + " us");
    drawSmallLabel (releaseKnob, "RELEASE", relTxt);
    drawSmallLabel (lowKnob,     "LOW",     (lowV >= 0 ? "+" : "") + juce::String (lowV, 1) + " dB");
    drawSmallLabel (highKnob,    "HIGH",    (highV >= 0 ? "+" : "") + juce::String (highV, 1) + " dB");
    drawSmallLabel (mixKnob,     "MIX",     juce::String (juce::roundToInt (mixV)) + "%");

    // Etiquetas de botones en la tira inferior
    g.setColour (juce::Colour (0xffcbd5e1));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("BASS RELIEF (SC HPF)", 338, (int) strip.getY() + 20, 178, 14, juce::Justification::centred);
    g.drawText ("TONE", tonePosBtn.getX(), (int) strip.getY() + 74, tonePosBtn.getWidth(), 14, juce::Justification::centred);
    g.drawText ("XFMR", xfmrBtn.getX(), (int) strip.getY() + 74, xfmrBtn.getWidth(), 14, juce::Justification::centred);

    // Flujo de señal inferior
    const bool toneIsPre = ((int) processor.apvts.getRawParameterValue ("tonePos")->load() == 0);
    const bool xfmrOn = processor.apvts.getRawParameterValue ("xfmr")->load() > 0.5f;
    juce::String sf = "SENS  ->  ";
    if (toneIsPre) sf += "TONE  ->  ";
    sf += "INPUT (EVEN)  ->  SC HPF  ->  FET (RATIO / ATK / REL)  ->  OUTPUT (ODD)";
    if (xfmrOn) sf += "  ->  XFMR";
    if (! toneIsPre) sf += "  ->  TONE";
    sf += "  ->  MIX";

    g.setColour (kMuted);
    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText (sf, 30, 520, getWidth() - 60, 18, juce::Justification::centred);

    // Etiqueta pequena para el selector de tamano
    g.setColour (kMuted);
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.drawText ("SIZE", scaleBox.getX() - 32, scaleBox.getY(), 30, scaleBox.getHeight(), juce::Justification::centredRight);
}

void AN76FaceplateComponent::resized()
{
    // Barra superior
    revABtn.setBounds (350, 22, 92, 26);
    revDBtn.setBounds (444, 22, 96, 26);

    presetBox.setBounds (560, 22, 166, 26);
    scaleBox.setBounds (766, 22, 74, 26);
    bypassBtn.setBounds (850, 22, 78, 26);

    // Perillas macro centrales
    inputKnob.setBounds (86, 112, 174, 174);
    outputKnob.setBounds (700, 112, 174, 174);

    // Botones modo VU dentro del housing central
    vuInBtn.setBounds  (344, 236, 36, 20);
    vuGrBtn.setBounds  (384, 236, 36, 20);
    vuOutBtn.setBounds (424, 236, 36, 20);

    // Botones Ratio 1176
    const int ratioX = 334;
    const int ratioW = 54;
    const int ratioGap = 5;
    for (int i = 0; i < 5; ++i)
        ratioBtns[i].setBounds (ratioX + i * (ratioW + ratioGap), 296, ratioW, 38);

    // Controles inferiores
    const int knobY = 398;
    const int kSize = 56;
    sensKnob.setBounds    (56, knobY, kSize, kSize);
    attackKnob.setBounds  (148, knobY, kSize, kSize);
    releaseKnob.setBounds (236, knobY, kSize, kSize);

    // Bass Relief buttons
    for (int i = 0; i < 4; ++i)
        brBtns[i].setBounds (340 + i * 44, 424, 42, 28);

    lowKnob.setBounds  (540, knobY, kSize, kSize);
    highKnob.setBounds (618, knobY, kSize, kSize);
    tonePosBtn.setBounds (698, 424, 58, 28);
    xfmrBtn.setBounds    (772, 424, 56, 28);
    mixKnob.setBounds    (848, knobY, kSize, kSize);
}

// ============================================================================
// Editor contenedor con escalado exacto 100% - 200%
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
    g.fillAll (juce::Colour (0xff0b0c10));
}

void AN76BBFETAudioProcessorEditor::resized()
{
    faceplate.setBounds (0, 0, kBaseWidth, kBaseHeight);
}

void AN76BBFETAudioProcessorEditor::timerCallback()
{
    faceplate.updateMeters();
}
