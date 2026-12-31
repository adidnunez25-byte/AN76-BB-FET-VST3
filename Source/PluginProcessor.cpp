#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    constexpr const char* kPresets[] = {
        "Inicial",
        "Acordeon (Presencia)",
        "Voz Principal",
        "Tambora / Bombo",
        "Guira / Aire",
        "Mix Bus (Glue)",
        "All-Buttons Slam"
    };
}

AN76BBFETAudioProcessor::AN76BBFETAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
#else
    :
#endif
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

AN76BBFETAudioProcessor::~AN76BBFETAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout AN76BBFETAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Macro izquierda (estilo BB Tubes Beauty): Input / Drive hacia el FET
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "input", "Input Drive",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 5.0f));

    // Macro derecha (estilo BB Tubes Beast): Output / Makeup + Grit FET
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "output", "Output / Grit",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 5.0f));

    // Sensitivity (-12 a +12 dB)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "sens", "Sensitivity",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    // Attack / Release estilo 1176 (1 = lento, 7 = ultra rapido)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "attack", "Attack",
        juce::NormalisableRange<float> (1.0f, 7.0f, 0.05f), 4.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "release", "Release",
        juce::NormalisableRange<float> (1.0f, 7.0f, 0.05f), 5.0f));

    // Ratios clasicos 1176 + ALL (All-Buttons-In)
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "ratio", "Ratio",
        juce::StringArray { "4:1", "8:1", "12:1", "20:1", "ALL" }, 0));

    // Revision FET: REV A (Blue Stripe) / REV D (Blackface)
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "rev", "Revision",
        juce::StringArray { "REV A", "REV D" }, 1));

    // Bass Relief (Sidechain HPF): OFF / 80 / 160 / 250 Hz
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "bassRelief", "Bass Relief",
        juce::StringArray { "OFF", "80 Hz", "160 Hz", "250 Hz" }, 0));

    // Tone Shelves (Low / High) + posicion Pre / Post
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "low", "Low Tone",
        juce::NormalisableRange<float> (-6.0f, 6.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "high", "High Tone",
        juce::NormalisableRange<float> (-6.0f, 6.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "tonePos", "Tone Position",
        juce::StringArray { "PRE", "POST" }, 1));

    // Transformador ON/OFF (opcional; por defecto OFF para máxima transparencia en voces e instrumentos)
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "xfmr", "Transformer", false));

    // Mix paralelo (0..100%)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "mix", "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f));

    // Bypass
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "bypass", "Bypass", false));

    return { params.begin(), params.end() };
}

void AN76BBFETAudioProcessor::applyPreset (int presetIndex)
{
    auto setParam = [this](const char* id, float val)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (val));
    };

    switch (presetIndex)
    {
        case 1: // Acordeon (Presencia)
            setParam ("input", 6.2f); setParam ("output", 5.2f); setParam ("sens", 1.5f);
            setParam ("attack", 3.2f); setParam ("release", 5.5f); setParam ("ratio", 0);
            setParam ("rev", 0); setParam ("bassRelief", 2); setParam ("low", 0.5f);
            setParam ("high", 1.5f); setParam ("tonePos", 1); setParam ("xfmr", 1); setParam ("mix", 85.0f);
            break;
        case 2: // Voz Principal
            setParam ("input", 6.8f); setParam ("output", 5.4f); setParam ("sens", 2.0f);
            setParam ("attack", 4.5f); setParam ("release", 5.8f); setParam ("ratio", 0);
            setParam ("rev", 1); setParam ("bassRelief", 1); setParam ("low", -0.5f);
            setParam ("high", 2.0f); setParam ("tonePos", 1); setParam ("xfmr", 1); setParam ("mix", 95.0f);
            break;
        case 3: // Tambora / Bombo
            setParam ("input", 7.4f); setParam ("output", 5.8f); setParam ("sens", 2.0f);
            setParam ("attack", 2.4f); setParam ("release", 6.2f); setParam ("ratio", 1);
            setParam ("rev", 1); setParam ("bassRelief", 1); setParam ("low", 2.0f);
            setParam ("high", 1.0f); setParam ("tonePos", 1); setParam ("xfmr", 1); setParam ("mix", 75.0f);
            break;
        case 4: // Guira / Aire
            setParam ("input", 5.8f); setParam ("output", 5.0f); setParam ("sens", 0.5f);
            setParam ("attack", 5.5f); setParam ("release", 6.5f); setParam ("ratio", 1);
            setParam ("rev", 0); setParam ("bassRelief", 3); setParam ("low", -1.5f);
            setParam ("high", 2.5f); setParam ("tonePos", 0); setParam ("xfmr", 1); setParam ("mix", 70.0f);
            break;
        case 5: // Mix Bus (Glue)
            setParam ("input", 4.2f); setParam ("output", 5.2f); setParam ("sens", 0.0f);
            setParam ("attack", 2.2f); setParam ("release", 4.8f); setParam ("ratio", 0);
            setParam ("rev", 1); setParam ("bassRelief", 2); setParam ("low", 0.5f);
            setParam ("high", 1.0f); setParam ("tonePos", 1); setParam ("xfmr", 1); setParam ("mix", 55.0f);
            break;
        case 6: // All-Buttons Slam
            setParam ("input", 8.6f); setParam ("output", 6.0f); setParam ("sens", 4.0f);
            setParam ("attack", 6.0f); setParam ("release", 6.6f); setParam ("ratio", 4);
            setParam ("rev", 0); setParam ("bassRelief", 2); setParam ("low", 1.5f);
            setParam ("high", 2.0f); setParam ("tonePos", 1); setParam ("xfmr", 1); setParam ("mix", 65.0f);
            break;
        default: // Inicial (neutro y transparente)
            setParam ("input", 5.0f); setParam ("output", 5.0f); setParam ("sens", 0.0f);
            setParam ("attack", 4.0f); setParam ("release", 5.0f); setParam ("ratio", 0);
            setParam ("rev", 1); setParam ("bassRelief", 0); setParam ("low", 0.0f);
            setParam ("high", 0.0f); setParam ("tonePos", 1); setParam ("xfmr", 0); setParam ("mix", 100.0f);
            break;
    }
}

const juce::String AN76BBFETAudioProcessor::getName() const { return JucePlugin_Name; }
bool AN76BBFETAudioProcessor::acceptsMidi() const { return false; }
bool AN76BBFETAudioProcessor::producesMidi() const { return false; }
bool AN76BBFETAudioProcessor::isMidiEffect() const { return false; }
double AN76BBFETAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int AN76BBFETAudioProcessor::getNumPrograms() { return 7; }
int AN76BBFETAudioProcessor::getCurrentProgram() { return 0; }
void AN76BBFETAudioProcessor::setCurrentProgram (int index) { applyPreset (index); }
const juce::String AN76BBFETAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < 7) return kPresets[index];
    return {};
}
void AN76BBFETAudioProcessor::changeProgramName (int, const juce::String&) {}

void AN76BBFETAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    envDb   = 0.0f;
    rmsSq   = 0.0f;
    peakEnv = 0.0f;
    limEnv  = 1.0f;

    scFilterL.reset(); scFilterR.reset();
    lowShelfL.reset(); lowShelfR.reset();
    highShelfL.reset(); highShelfR.reset();
    xfmrLowL.reset(); xfmrLowR.reset();
    xfmrHighL.reset(); xfmrHighR.reset();

    lastScFreq = -1.0f;
    lastLowDb  = -999.0f;
    lastHighDb = -999.0f;
    lastRev    = -1;

    sensSmoothed.reset (currentSampleRate, 0.02);
    driveSmoothed.reset (currentSampleRate, 0.02);
    outputSmoothed.reset (currentSampleRate, 0.02);
    mixSmoothed.reset (currentSampleRate, 0.02);
    xfmrMixSmoothed.reset (currentSampleRate, 0.015);
    bypassMixSmoothed.reset (currentSampleRate, 0.015);

    const float initXfmr   = apvts.getRawParameterValue ("xfmr")->load() > 0.5f ? 1.0f : 0.0f;
    const float initBypass = apvts.getRawParameterValue ("bypass")->load() > 0.5f ? 0.0f : 1.0f;
    xfmrMixSmoothed.setCurrentAndTargetValue (initXfmr);
    bypassMixSmoothed.setCurrentAndTargetValue (initBypass);

    updateFilters();
}

void AN76BBFETAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AN76BBFETAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;
    return outSet == layouts.getMainInputChannelSet();
}
#endif

void AN76BBFETAudioProcessor::updateFilters()
{
    const int brChoice = (int) apvts.getRawParameterValue ("bassRelief")->load();
    static constexpr float brFreqs[] = { 0.0f, 80.0f, 160.0f, 250.0f };
    const float scFreq = brFreqs[juce::jlimit (0, 3, brChoice)];

    if (std::abs (scFreq - lastScFreq) > 0.1f)
    {
        lastScFreq = scFreq;
        const float safeFreq = scFreq > 0.0f ? scFreq : 20.0f;
        auto coeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, safeFreq, 0.707f);
        scFilterL.coefficients = coeffs;
        scFilterR.coefficients = coeffs;
    }

    const float lowDb  = apvts.getRawParameterValue ("low")->load();
    const float highDb = apvts.getRawParameterValue ("high")->load();

    if (std::abs (lowDb - lastLowDb) > 0.01f)
    {
        lastLowDb = lowDb;
        auto coeffs = juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            currentSampleRate, 140.0f, 0.707f, juce::Decibels::decibelsToGain (lowDb));
        lowShelfL.coefficients = coeffs;
        lowShelfR.coefficients = coeffs;
    }

    if (std::abs (highDb - lastHighDb) > 0.01f)
    {
        lastHighDb = highDb;
        auto coeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            currentSampleRate, 4200.0f, 0.707f, juce::Decibels::decibelsToGain (highDb));
        highShelfL.coefficients = coeffs;
        highShelfR.coefficients = coeffs;
    }

    const int revChoice = (int) apvts.getRawParameterValue ("rev")->load();
    if (revChoice != lastRev)
    {
        lastRev = revChoice;
        const bool isRevA = (revChoice == 0);
        // Transformador de estudio ultra-sutil: no altera ni colorea voces ni instrumentos
        auto lowC = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            currentSampleRate, 110.0f, 0.65f, juce::Decibels::decibelsToGain (isRevA ? 0.5f : 0.35f));
        auto highC = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            currentSampleRate, 8000.0f, 0.707f, juce::Decibels::decibelsToGain (isRevA ? 0.45f : 0.30f));
        xfmrLowL.coefficients = lowC;
        xfmrLowR.coefficients = lowC;
        xfmrHighL.coefficients = highC;
        xfmrHighR.coefficients = highC;
    }
}

inline float AN76BBFETAudioProcessor::softEvenSaturate (float x, float amount) noexcept
{
    if (amount <= 0.001f) return x;
    // Calidez analogica muy sutil sin distorsionar ni empastar voces
    const float drive = 1.0f + amount * 0.35f;
    const float asym  = std::tanh (x * drive + amount * 0.04f * x * x);
    return asym / std::tanh (drive);
}

inline float AN76BBFETAudioProcessor::softOddSaturate (float x, float amount) noexcept
{
    if (amount <= 0.001f) return x;
    // Mordida harmonica controlada y limpia (nunca fuzz)
    const float drive = 1.0f + amount * 0.45f;
    return std::tanh (x * drive) / std::tanh (drive);
}

void AN76BBFETAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0) return;

    updateFilters();

    const bool bypassed    = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    const float inputKnob  = apvts.getRawParameterValue ("input")->load();
    const float outputKnob = apvts.getRawParameterValue ("output")->load();
    const float sensDb     = apvts.getRawParameterValue ("sens")->load();
    const float atkKnob    = apvts.getRawParameterValue ("attack")->load();
    const float relKnob    = apvts.getRawParameterValue ("release")->load();
    const int ratioIdx     = (int) apvts.getRawParameterValue ("ratio")->load();
    const bool isRevA      = ((int) apvts.getRawParameterValue ("rev")->load() == 0);
    const bool useScHpf    = ((int) apvts.getRawParameterValue ("bassRelief")->load() > 0);
    const bool toneIsPre   = ((int) apvts.getRawParameterValue ("tonePos")->load() == 0);
    const bool useXfmr     = apvts.getRawParameterValue ("xfmr")->load() > 0.5f;
    const float mixNorm    = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("mix")->load() * 0.01f);
    const bool hasLowEq    = std::abs (lastLowDb) > 0.01f;
    const bool hasHighEq   = std::abs (lastHighDb) > 0.01f;
    const bool hasToneEq   = hasLowEq || hasHighEq;

    // Medir pico/RMS de entrada
    float inSumSq = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* ptr = buffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i) inSumSq += ptr[i] * ptr[i];
    }
    const float inRms = std::sqrt (inSumSq / (float) (numSamples * numChannels));
    inputLevelDb.store (inRms > 1.0e-5f ? juce::Decibels::gainToDecibels (inRms) : -60.0f);

    bypassMixSmoothed.setTargetValue (bypassed ? 0.0f : 1.0f);
    if (bypassed && ! bypassMixSmoothed.isSmoothing())
    {
        gainRedDb.store (0.0f);
        outputLevelDb.store (inputLevelDb.load());
        return;
    }

    // Parametros del nucleo de compresion de estudio (alta potencia CLA-76, cero ruido ni coloracion forzada)
    static constexpr float kRatios[] = { 4.0f, 8.0f, 12.0f, 20.0f, 28.0f };
    static constexpr float kThresh[] = { -19.0f, -21.0f, -23.0f, -25.0f, -28.0f };
    static constexpr float kKnees[]  = { 5.0f, 4.5f, 4.0f, 3.5f, 4.5f };

    const int ri = juce::jlimit (0, 4, ratioIdx);
    const bool isAllButtons = (ri == 4);
    const float ratio    = kRatios[ri];
    const float threshDb = kThresh[ri] - (isRevA ? 1.5f : 0.0f);
    const float kneeDb   = kKnees[ri];

    // Attack: 7 = 0.8 ms (controla transientes SIN generar zumbido/IMD), 1 = 25 ms (muy musical)
    const float atkNorm = (atkKnob - 1.0f) / 6.0f;
    const float atkSec  = 0.025f * std::pow (0.0008f / 0.025f, atkNorm);
    const float atkCoeff = std::exp (-1.0f / (float) (currentSampleRate * juce::jmax (0.0008f, atkSec)));

    // Release: 7 = 100 ms (agil y completamente libre de distorsion), 1 = 1.2 s (suave)
    const float relNorm = (relKnob - 1.0f) / 6.0f;
    const float relSec  = 1.2f * std::pow (0.10f / 1.2f, relNorm);
    const float relCoeff = std::exp (-1.0f / (float) (currentSampleRate * juce::jmax (0.08f, relSec)));

    // Gain-staging limpio y potente estilo CLA-76: INPUT empuja con fuerza (-5.7 a +32.3 dB); OUTPUT da gran potencia de volumen (-15.7 a +29.3 dB)
    sensSmoothed.setTargetValue (juce::Decibels::decibelsToGain (sensDb));
    driveSmoothed.setTargetValue (juce::Decibels::decibelsToGain ((inputKnob - 1.5f) * 3.8f));
    outputSmoothed.setTargetValue (juce::Decibels::decibelsToGain ((outputKnob - 3.5f) * 4.5f));
    mixSmoothed.setTargetValue (mixNorm);
    xfmrMixSmoothed.setTargetValue (useXfmr ? 1.0f : 0.0f);

    // Coeficientes del detector hibrido RMS (10 ms) + Peak amortiguado (22 ms) para potencia y cero IMD
    const float rmsCoeff      = std::exp (-1.0f / (float) (currentSampleRate * 0.010));
    const float peakRelCoeff  = std::exp (-1.0f / (float) (currentSampleRate * 0.022));

    // Limitador de seguridad transparente: umbral -0.5 dBFS, release suave de 80 ms
    const float limCeiling    = juce::Decibels::decibelsToGain (-0.5f);
    const float limRelCoeff   = std::exp (-1.0f / (float) (currentSampleRate * 0.080));

    float* chL = buffer.getWritePointer (0);
    float* chR = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    float maxGrDb = 0.0f;
    float outSumSq = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float sensGain  = sensSmoothed.getNextValue();
        const float scDrive   = driveSmoothed.getNextValue();
        const float outGain   = outputSmoothed.getNextValue();
        const float mixVal    = mixSmoothed.getNextValue();
        const float xfmrMix   = xfmrMixSmoothed.getNextValue();
        const float activeMix = bypassMixSmoothed.getNextValue();

        const float dryL = chL[i];
        const float dryR = chR != nullptr ? chR[i] : dryL;

        float wetL = dryL * sensGain;
        float wetR = dryR * sensGain;

        // Tono PRE (solo se aplica si el usuario movio Low o High, si no es bit-transparente)
        if (toneIsPre && hasToneEq)
        {
            if (hasLowEq)  { wetL = lowShelfL.processSample (wetL);  wetR = lowShelfR.processSample (wetR); }
            if (hasHighEq) { wetL = highShelfL.processSample (wetL); wetR = highShelfR.processSample (wetR); }
        }

        // Detector sidechain hibrido RMS + pico suave (elimina buzz/IMD en voces graves, acordeon y bajo)
        const float scInL = wetL * scDrive;
        const float scInR = wetR * scDrive;
        const float scL   = useScHpf ? scFilterL.processSample (scInL) : scInL;
        const float scR   = useScHpf ? scFilterR.processSample (scInR) : scInR;

        const float instPow  = 0.5f * (scL * scL + scR * scR);
        rmsSq = instPow + rmsCoeff * (rmsSq - instPow);
        if (rmsSq < 1.0e-12f) rmsSq = 0.0f;
        const float rmsLevel = std::sqrt (rmsSq);

        const float instPeak = juce::jmax (std::abs (scL), std::abs (scR));
        peakEnv = (instPeak > peakEnv) ? instPeak : (instPeak + peakRelCoeff * (peakEnv - instPeak));
        if (peakEnv < 1.0e-7f) peakEnv = 0.0f;

        // Mezcla balanceada: 55% RMS (natural) + 45% pico amortiguado (mas pegada y respuesta agresiva sin IMD)
        const float detLevel = 0.55f * rmsLevel + 0.45f * peakEnv;
        const float levelDb  = detLevel > 1.0e-6f ? juce::Decibels::gainToDecibels (detLevel) : -120.0f;

        // Curva de compresion soft-knee limpia y musical
        const float overDb = levelDb - threshDb;
        float targetGr = 0.0f;
        if (overDb > kneeDb * 0.5f)
        {
            targetGr = overDb * (1.0f - 1.0f / ratio);
        }
        else if (overDb > -kneeDb * 0.5f)
        {
            const float x = overDb + kneeDb * 0.5f;
            targetGr = (1.0f - 1.0f / ratio) * (x * x) / (2.0f * kneeDb);
        }

        if (isAllButtons)
            targetGr = juce::jmin (32.0f, targetGr * 1.25f);

        // Balistica Attack / Release suave (una sola etapa -> transientes naturales, cero bombeo artificial)
        const float coeff = (targetGr > envDb) ? atkCoeff : relCoeff;
        envDb = targetGr + coeff * (envDb - targetGr);
        if (envDb < 0.0f) envDb = 0.0f;

        const float grGain = juce::Decibels::decibelsToGain (-envDb);
        if (envDb > maxGrDb) maxGrDb = envDb;

        // Compresion 100% pura y transparente (sin auto-makeup dinamico que levante el piso de ruido)
        wetL *= grGain;
        wetR *= grGain;

        // Transformador opcional con crossfade suave (cero clics al encender/apagar)
        if (xfmrMix > 0.0005f)
        {
            const float xL = xfmrHighL.processSample (xfmrLowL.processSample (wetL));
            const float xR = xfmrHighR.processSample (xfmrLowR.processSample (wetR));
            wetL += (xL - wetL) * xfmrMix;
            wetR += (xR - wetR) * xfmrMix;
        }

        wetL *= outGain;
        wetR *= outGain;

        // Tono POST (solo si el usuario movio Low o High)
        if (! toneIsPre && hasToneEq)
        {
            if (hasLowEq)  { wetL = lowShelfL.processSample (wetL);  wetR = lowShelfR.processSample (wetR); }
            if (hasHighEq) { wetL = highShelfL.processSample (wetL); wetR = highShelfR.processSample (wetR); }
        }

        // Mezcla paralela limpia (si mix = 100%, 100% wet)
        float outL = dryL + (wetL - dryL) * mixVal;
        float outR = dryR + (wetR - dryR) * mixVal;

        // Crossfade de Bypass (cero clics al activar/desactivar)
        outL = dryL + (outL - dryL) * activeMix;
        outR = dryR + (outR - dryR) * activeMix;

        // Limitador de seguridad transparente por encima de -0.5 dBFS (reemplaza el hard clip digital)
        const float outPeak   = juce::jmax (std::abs (outL), std::abs (outR));
        const float targetLim = (outPeak > limCeiling) ? (limCeiling / outPeak) : 1.0f;
        limEnv = (targetLim < limEnv) ? targetLim : (targetLim + limRelCoeff * (limEnv - targetLim));

        const float finalL = juce::jlimit (-1.0f, 1.0f, outL * limEnv);
        const float finalR = juce::jlimit (-1.0f, 1.0f, outR * limEnv);

        chL[i] = finalL;
        outSumSq += finalL * finalL;
        if (chR != nullptr)
        {
            chR[i] = finalR;
            outSumSq += finalR * finalR;
        }
    }

    gainRedDb.store (maxGrDb);
    const float outRms = std::sqrt (outSumSq / (float) (numSamples * numChannels));
    outputLevelDb.store (outRms > 1.0e-5f ? juce::Decibels::gainToDecibels (outRms) : -60.0f);
}

bool AN76BBFETAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* AN76BBFETAudioProcessor::createEditor()
{
    return new AN76BBFETAudioProcessorEditor (*this);
}

void AN76BBFETAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AN76BBFETAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AN76BBFETAudioProcessor();
}
