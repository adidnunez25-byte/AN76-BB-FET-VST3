#pragma once

#include <JuceHeader.h>
#include <atomic>

class AN76BBFETAudioProcessor : public juce::AudioProcessor
{
public:
    AN76BBFETAudioProcessor();
    ~AN76BBFETAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void applyPreset (int presetIndex);

    juce::AudioProcessorValueTreeState apvts;

    // Medidores thread-safe para la aguja VU
    std::atomic<float> inputLevelDb  { -60.0f };
    std::atomic<float> outputLevelDb { -60.0f };
    std::atomic<float> gainRedDb     { 0.0f };

private:
    void updateFilters();

    static inline float softEvenSaturate (float x, float amount) noexcept;
    static inline float softOddSaturate  (float x, float amount) noexcept;

    double currentSampleRate = 44100.0;

    // Detector de envolvente estéreo enlazado (híbrido RMS + pico amortiguado, sin IMD)
    float envDb   = 0.0f;
    float rmsSq   = 0.0f;
    float peakEnv = 0.0f;

    // Limitador de seguridad transparente (elimina clipping digital duro)
    float limEnv  = 1.0f;

    // Filtros sidechain (Bass Relief HPF)
    juce::dsp::IIR::Filter<float> scFilterL, scFilterR;

    // EQ de tono (Low/High shelf - Pre o Post)
    juce::dsp::IIR::Filter<float> lowShelfL, lowShelfR;
    juce::dsp::IIR::Filter<float> highShelfL, highShelfR;

    // Transformador (coloración analógica muy sutil y opcional)
    juce::dsp::IIR::Filter<float> xfmrLowL, xfmrLowR;
    juce::dsp::IIR::Filter<float> xfmrHighL, xfmrHighR;

    // Cache de parámetros de filtro para no recalcular coeficientes innecesariamente
    float lastScFreq = -1.0f;
    float lastLowDb  = -999.0f;
    float lastHighDb = -999.0f;
    int   lastRev    = -1;

    // Suavizado de ganancias y conmutadores (cero clics / zipper noise)
    juce::SmoothedValue<float> sensSmoothed;
    juce::SmoothedValue<float> driveSmoothed;
    juce::SmoothedValue<float> outputSmoothed;
    juce::SmoothedValue<float> mixSmoothed;
    juce::SmoothedValue<float> xfmrMixSmoothed;
    juce::SmoothedValue<float> bypassMixSmoothed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AN76BBFETAudioProcessor)
};
