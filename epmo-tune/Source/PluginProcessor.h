#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>
#include "InstrumentTuner.h"   // incluye TuneEngine.h + perfiles de instrumento

// EPMO TUNE PRO v2 — motor reconstruido desde cero (ver TuneEngine.h y
// FISICA-EPMO-TUNE.md): YIN + TD-PSOLA alineado en latencia, formantes
// preservados, trayectoria de corrección musical, empaste controlable.
// Integración final 15 dic 2026 (auditoría una compilación):
//  - InstrumentTuner integrado ligero: el procesador guarda un anillo de
//    análisis mono y la interfaz analiza con analyzeString() en el hilo
//    de mensajes (sin FFT ni asignaciones en el hilo de audio).
//  - Bypass global e Instrumento salen por una línea de retardo propia
//    de la latencia reportada (12/24 ms): seco exacto, sin guardián de
//    silencio ni techo suave del motor, alineado con la compensación
//    del host. El motor sigue analizando (medidor continuo).
//  - Preset / perfil de género / empaste por género aplican también al
//    cambiar el parámetro por automatización, estado o A/B: escucha
//    APVTS y aplica diferido en el hilo de mensajes (AsyncUpdater),
//    sin bucles (bandera de aplicación) y sin tocar el hilo de audio.
class EPMOTuneProcessor : public juce::AudioProcessor,
                          private juce::AudioProcessorValueTreeState::Listener,
                          private juce::AsyncUpdater {
public:
    EPMOTuneProcessor();
    ~EPMOTuneProcessor() override;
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
    // A/B del editor: restaurar estado reaplicando preset/género/
    // empaste guardados (aplicación diferida tras replaceState).
    void recallState(const juce::ValueTree& state);

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Estado en vivo para la interfaz
    std::atomic<float> detectedHz{0}, deviationCents{0}, correctionCents{0};
    std::atomic<int> detectedMidi{-1}, targetMidi{-1};
    std::atomic<float> inLevel{0};
    std::atomic<float> aiConfidence{0}, aiVoicing{0};
    // Guardián real para los puntos de la franja: ganancia del guardián
    // de silencio (1 = abierto, 0 = fondo cerrado) y respiración activa.
    std::atomic<float> silenceGuardGain{1.0f};
    std::atomic<bool> breathActive{false};
    // Teclado: 0=activa 1=bypass(exenta) 2=remove(fuera de la escala)
    std::array<std::atomic<int>,12> noteState;
    // Curva de afinación reciente (Graph, solo lectura en v1)
    static constexpr int kCurveSize = 512;
    std::array<std::atomic<float>,kCurveSize> curveCents;
    std::atomic<int> curvePos{0};

    void applyAutoKey();      // propone Key/Scale desde el histograma
    void forgetLearn() { engine.resetLearn(); learnedMeanHz.store(0); }
    std::atomic<float> learnedMeanHz{0};
    // Auto Key con confianza y top 3 (lección Key Finder): la interfaz
    // los muestra; con confianza baja no se cambia nada solo.
    std::array<std::atomic<int>,3> autoKeyTopKey{{-1,-1,-1}};
    std::array<std::atomic<int>,3> autoKeyTopScale{{-1,-1,-1}};
    std::array<std::atomic<float>,3> autoKeyTopConf{{0,0,0}};
    void learnInputType();    // propone Input Type desde el rango cantado
    int latencySamples() const { return getLatencySamples(); }
    static bool scaleContains(int relPc, int scaleIdx) {
        return epmo2::scaleContains(relPc, scaleIdx);
    }

    // --- Afinador de instrumentos (perfiles básicos de la franja) ---
    // Orden = parámetro instrumentProfile. Los perfiles completos viven
    // en InstrumentTuner.h; aquí solo se exponen los básicos pedidos.
    static constexpr const char* kInstrumentNames[8] = {
        "Guitarra", "Bajo eléctrico", "Arpa de pedales", "Tres cubano",
        "Cuatro puertorriqueño", "Ukelele", "Violín", "Cromático general"};
    static const std::vector<epmo2::instrumentos::InstrumentProfile>&
        basicInstrumentProfiles();
    // Análisis real sobre el audio reciente (hilo de mensajes/tests,
    // nunca hilo de audio: analyzeString hace FFT y asigna).
    epmo2::instrumentos::TunerResult analyzeInstrument();

private:
    void parameterChanged(const juce::String& id, float newValue) override;
    void handleAsyncUpdate() override;
    void applyPresetValues(int idx);
    void applyGenreProfileValues(int idx);
    void applyEmpastePresetValues(int idx);
    void setParamValue(const char* id, float v);
    // Pendientes de aplicar (índice o -1); la aplicación va diferida al
    // hilo de mensajes para que automatización/estado/A/B también
    // apliquen sin escribir parámetros desde el hilo de audio.
    std::atomic<int> pendingPreset{-1}, pendingGenre{-1}, pendingEmpaste{-1};
    bool applyingPresetLike = false;   // solo hilo de mensajes
    bool restoringState = false;       // difiere hasta acabar replaceState

    double sr = 48000;
    epmo2::TuneEngine engine;
    float p(const char* id) const { return apvts.getRawParameterValue(id)->load(); }

    // Línea de retardo del seco (Bypass/Instrumento exactos y alineados)
    static constexpr int kDryRing = 32768;
    std::vector<float> dryRingL, dryRingR;
    int dryPos = 0;
    juce::AudioBuffer<float> dryDelayed;
    // Anillo de análisis mono para el afinador de instrumentos.
    // En el montón, NO como array del objeto: 16 384 floats inline
    // hacían sizeof(EPMOTuneProcessor) = 71 960 B y la suite offline
    // crea ~20 procesadores en ámbitos de main(); MSVC no reutiliza
    // los slots de pila de objetos con destructor como GCC, el frame
    // de main() superaba la pila por defecto de Windows (1 MB) y
    // EPMOTuneProTest caía con SegFault en x64 y x86 (corrida
    // 49483104890) mientras Linux (8 MB) pasaba. Con el anillo en el
    // montón el procesador baja a ~6,5 KB.
    static constexpr int kAnalysisRing = 16384;
    std::vector<float> analysisRing =
        std::vector<float>((size_t)kAnalysisRing, 0.0f);
    std::atomic<int> analysisPos{0};
    std::atomic<long long> analysisFilled{0};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EPMOTuneProcessor)
};
