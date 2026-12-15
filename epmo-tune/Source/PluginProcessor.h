#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "TuneEngine.h"

// EPMO TUNE PRO v2 — motor reconstruido desde cero (ver TuneEngine.h y
// FISICA-EPMO-TUNE.md): YIN + TD-PSOLA alineado en latencia, formantes
// preservados, trayectoria de corrección musical, empaste controlable.
class EPMOTuneProcessor : public juce::AudioProcessor {
public:
    EPMOTuneProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Transparent"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Estado en vivo para la interfaz
    std::atomic<float> detectedHz{0}, deviationCents{0}, correctionCents{0};
    std::atomic<int> detectedMidi{-1}, targetMidi{-1};
    std::atomic<float> inLevel{0};
    // Teclado: 0=activa 1=bypass(exenta) 2=remove(fuera de la escala)
    std::array<std::atomic<int>,12> noteState;
    // Curva de afinación reciente (Graph, solo lectura en v1)
    static constexpr int kCurveSize = 512;
    std::array<std::atomic<float>,kCurveSize> curveCents;
    std::atomic<int> curvePos{0};

    void applyAutoKey();      // propone Key/Scale desde el histograma
    void learnInputType();    // propone Input Type desde el rango cantado
    int latencySamples() const { return getLatencySamples(); }
    static bool scaleContains(int relPc, int scaleIdx) {
        return epmo2::scaleContains(relPc, scaleIdx);
    }

private:
    double sr = 48000;
    epmo2::TuneEngine engine;
    float p(const char* id) const { return apvts.getRawParameterValue(id)->load(); }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EPMOTuneProcessor)
};
