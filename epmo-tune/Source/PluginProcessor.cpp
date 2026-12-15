#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
using namespace juce;

static std::unique_ptr<AudioParameterFloat> fp(const String& id, const char* name,
    float lo, float hi, float def, const String& suffix = "") {
    // Nombre visible con tildes: const char* en JUCE es ASCII, va UTF-8.
    return std::make_unique<AudioParameterFloat>(ParameterID{id,1},
        String::fromUTF8(name),
        NormalisableRange<float>(lo, hi), def, AudioParameterFloatAttributes().withLabel(suffix));
}
static std::unique_ptr<AudioParameterBool> bp(const String& id, const char* name, bool def = false) {
    return std::make_unique<AudioParameterBool>(ParameterID{id,1},
        String::fromUTF8(name), def);
}
static std::unique_ptr<AudioParameterChoice> cp(const String& id, const char* name,
    std::initializer_list<const char*> choices, int def) {
    StringArray utf8;
    for (auto* c : choices) utf8.add(String::fromUTF8(c));
    return std::make_unique<AudioParameterChoice>(ParameterID{id,1},
        String::fromUTF8(name), utf8, def);
}

AudioProcessorValueTreeState::ParameterLayout EPMOTuneProcessor::createLayout() {
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto add = [&](auto&& x) { ps.push_back(std::move(x)); };
    // Barra superior
    add(fp("tracking", "Tracking", 0, 100, 50));
    add(cp("inputType", "Input Type", {"Soprano","Alto / Tenor","Low Male","Instrument","Bass Instrument"}, 1));
    add(cp("key", "Key", {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}, 0));
    add(cp("scale", "Scale", {"Chromatic","Major","Minor","Harmonic Minor","Jazz Melodic Minor",
        "Dorian","Phrygian","Lydian","Mixolydian","Locrian","Pentatonic Major",
        "Pentatonic Minor","Blues","Whole Tone","Diminished","Custom","Arabic"}, 1));
    add(cp("mode", "Mode", {"Auto Mode","Graph Mode"}, 0));
    add(cp("character", "Character", {"Modern","Classic"}, 0));
    add(bp("harmonyOn", "Harmony Player"));
    add(fp("formant", "Formant", 0, 200, 100));       // 100 = neutro
    add(fp("transpose", "Transpose", -12, 12, 0, "st"));
    add(fp("detune", "Detune", 432, 444, 440, "Hz")); // referencia A4
    add(fp("mix", "Mix", 0, 100, 100, "%"));
    // Centro — valores por defecto musicales (feeling al insertar):
    // Retune 20 ms = noticeable pero musical; Humanize 30 suaviza notas largas.
    add(fp("retuneSpeed", "Retune Speed", 0, 400, 20, "ms"));
    add(fp("flexTune", "Flex Tune", 0, 100, 25)); // defecto investigacion: 25
    add(fp("naturalVibrato", "Natural Vibrato", -100, 100, 0));
    add(fp("humanize", "Humanize", 0, 100, 30));
    // Teclado
    add(bp("bypass", "Bypass"));
    add(cp("keyboardEdit", "Keyboard Edit", {"Bypass","Remove"}, 1));
    add(bp("latch", "Latch", true));
    // Advanced
    add(fp("amount", "Amount", 0, 100, 100, "%"));
    add(fp("throat", "Throat", -100, 100, 0));
    add(fp("harmonyInterval", "Harmony Interval", -24, 24, 4, "st"));
    add(fp("harmonyMix", "Harmony Mix", 0, 100, 35, "%"));
    add(bp("doublerOn", "Doubler"));
    add(fp("doublerAmount", "Doubler Amount", 0, 100, 35, "%"));
    add(fp("empaste", "Empaste", 0, 100, 25, "%"));   // glue/difusión sutil v2
    // Empaste avanzado + coros + armonías diatónicas + apoyos (14 dic noche)
    add(fp("empasteDiffusion", "Empaste Diffusion", 0, 100, 50, "%"));
    add(fp("empasteWidth", "Empaste Width", 0, 100, 50, "%"));
    add(fp("empasteTail", "Empaste Tail", 0, 100, 0, "%"));
    add(cp("empastePreset", "Empaste Preset", {"Manual","Natural","Reguetón",
        "Trap","Pop","Salsa","Balada","Coro Abierto"}, 0));
    add(cp("choirMode", "Choir Mode", {"Off","Duo","Trio","Coro"}, 0));
    add(fp("choirMix", "Choir Mix", 0, 100, 35, "%"));
    add(fp("choirDetune", "Choir Detune", 0, 50, 9, "cents"));
    add(fp("choirDelay", "Choir Delay", 0, 40, 14, "ms"));
    add(fp("choirWidth", "Choir Width", 0, 100, 70, "%"));
    add(fp("choirFormant", "Choir Formant", 0, 100, 35, "%"));
    add(fp("choirTune", "Choir Tune", 0, 100, 100, "%"));
    add(cp("harmonyVoicing", "Harmony Voicing", {"Intervalo libre","Tercera",
        "Quinta","Octava","Tercera+Quinta","Acorde","Abierta 4 voces"}, 0));
    add(fp("harmonyNaturalize", "Harmony Naturalize", 0, 100, 35, "%"));
    add(cp("supportMode", "Support Mode", {"Doble","Apoyo","Ad-Lib respuesta"}, 0));
    add(fp("supportDelay", "Support Delay", 0, 120, 0, "ms"));
    add(fp("supportDetune", "Support Detune", -25, 25, 7, "cents"));
    add(fp("supportPan", "Support Pan", -100, 100, 0));
    // Macro simple + Natural en dos comportamientos (lección UAD)
    add(fp("tuneMacro", "Afinación Macro", 0, 100, 50, "%"));
    add(fp("naturalEmotion", "Emoción", 0, 50, 0, "cents"));
    add(fp("naturalSlide", "Deslizamiento", 0, 100, 0, "%"));
    add(cp("detectorMode", "Detector", {"Híbrido IA+YIN","YIN clásico","IA EPMO"}, 0));
    // Franja de funciones (divulgación progresiva, oculta por defecto):
    // selector ligero de ejecución + guardián silencio/respiración.
    add(cp("executionMode", "Ejecución", {"Voz","Instrumento","Oído"}, 0));
    add(fp("breathGuard", "Guardián Respiración", 0, 100, 70, "%"));
    add(fp("silenceGuard", "Guardián Silencio", 0, 100, 50, "%"));
    // Afinador de instrumentos: perfil básico (InstrumentTuner.h).
    add(cp("instrumentProfile", "Instrumento",
           {kInstrumentNames[0], kInstrumentNames[1], kInstrumentNames[2],
            kInstrumentNames[3], kInstrumentNames[4], kInstrumentNames[5],
            kInstrumentNames[6], kInstrumentNames[7]}, 0));
    add(cp("genreProfile", "Perfil Género", {"Manual","Lírica","Clásica coro",
        "Diva belt","Pop ligero","R&B melismático","Gospel","Balada","Salsa sonero",
        "Reguetón","Trap duro","Rap hablado","Rock indie","Jazz"}, 0));
    add(cp("latencyMode", "Latency Mode", {"Recording (low)","Mix HQ"}, 0));
    add(cp("preset", "Preset", {"Transparent","Reguetón Natural","Reguetón Efecto","Trap Marcado",
        "Pop Transparente","R&B Suave","Salsa Afinada","Balada Íntima","Efecto Total"}, 0));
    return {ps.begin(), ps.end()};
}

EPMOTuneProcessor::EPMOTuneProcessor()
 : AudioProcessor(BusesProperties().withInput("Input", AudioChannelSet::stereo(), true)
                                   .withOutput("Output", AudioChannelSet::stereo(), true)),
   apvts(*this, nullptr, "PARAMS", createLayout()) {
    for (auto& s : noteState) s.store(0);
    for (auto& c : curveCents) c.store(0.0f);
    // Preset/género/empaste aplican venga el cambio de donde venga
    // (interfaz, automatización, estado, A/B), no solo del combo.
    apvts.addParameterListener("preset", this);
    apvts.addParameterListener("genreProfile", this);
    apvts.addParameterListener("empastePreset", this);
}
EPMOTuneProcessor::~EPMOTuneProcessor() {
    apvts.removeParameterListener("preset", this);
    apvts.removeParameterListener("genreProfile", this);
    apvts.removeParameterListener("empastePreset", this);
    cancelPendingUpdate();
}

void EPMOTuneProcessor::setParamValue(const char* id, float v) {
    if (auto* par = apvts.getParameter(id))
        par->setValueNotifyingHost(par->convertTo0to1(v));
}
// Puede llegar del hilo de audio (automatización), de la interfaz o
// de replaceState. En el hilo de mensajes aplica al instante; desde
// audio o durante una restauración difiere con AsyncUpdater (en
// restauración, para aplicar tras replaceState y no a mitad).
void EPMOTuneProcessor::parameterChanged(const String& id, float newValue) {
    if (applyingPresetLike) return;   // sin bucles: aplicar no re-dispara
    int idx = (int)std::round(newValue);
    if (id == "preset") pendingPreset.store(idx);
    else if (id == "genreProfile") pendingGenre.store(idx);
    else if (id == "empastePreset") pendingEmpaste.store(idx);
    else return;
    auto* mm = MessageManager::getInstanceWithoutCreating();
    if (!restoringState && mm != nullptr && mm->isThisTheMessageThread())
        handleAsyncUpdate();
    else
        triggerAsyncUpdate();
}
void EPMOTuneProcessor::recallState(const ValueTree& state) {
    restoringState = true;
    apvts.replaceState(state);
    restoringState = false;
    if (pendingPreset.load() >= 0 || pendingGenre.load() >= 0
        || pendingEmpaste.load() >= 0)
        triggerAsyncUpdate();
}
void EPMOTuneProcessor::handleAsyncUpdate() {
    int preset = pendingPreset.exchange(-1);
    int genre = pendingGenre.exchange(-1);
    int empaste = pendingEmpaste.exchange(-1);
    applyingPresetLike = true;
    // Orden si llegan varios a la vez (estado/A/B): preset, luego
    // género (más específico) y empaste por género al final.
    if (preset >= 0) applyPresetValues(preset);
    if (genre >= 0) applyGenreProfileValues(genre);
    if (empaste >= 0) applyEmpastePresetValues(empaste);
    applyingPresetLike = false;
}
void EPMOTuneProcessor::applyPresetValues(int idx) {
    // retune ms, flex, humanize, vibrato, amount, character, empaste
    // (tabla que vivía en el editor; ahora es la única fuente)
    static const float presets[9][7] = {
        {20,25,30,0,100,0,25},{12,15,15,0,100,0,35},{3,0,0,0,100,1,40},
        {0,0,0,0,100,1,45},{18,25,30,10,95,0,20},{15,30,40,20,95,0,35},
        {20,20,30,10,95,0,25},{60,45,50,30,90,0,15},{0,0,0,0,100,1,50}};
    if (idx < 0 || idx > 8) return;
    setParamValue("retuneSpeed", presets[idx][0]);
    setParamValue("flexTune", presets[idx][1]);
    setParamValue("humanize", presets[idx][2]);
    setParamValue("naturalVibrato", presets[idx][3]);
    setParamValue("amount", presets[idx][4]);
    setParamValue("character", presets[idx][5]);
    setParamValue("empaste", presets[idx][6]);
    // Empaste avanzado por género del preset (difusión, ancho, cola)
    static const float empPresets[9][3] = {
        {35,40,15},{50,60,25},{55,65,30},{65,75,45},{45,55,25},
        {50,60,35},{50,60,35},{30,45,40},{70,80,50}};
    setParamValue("empasteDiffusion", empPresets[idx][0]);
    setParamValue("empasteWidth", empPresets[idx][1]);
    setParamValue("empasteTail", empPresets[idx][2]);
    setParamValue("empastePreset", 0); // Manual tras aplicar el género
}
void EPMOTuneProcessor::applyGenreProfileValues(int idx) {
    // Arquetipos EPMO por género (PERFILES-VOCALES-POR-GENERO.md):
    // retune, flex, humanize, amount, classic, empaste. Manual no toca.
    static const float prof[14][6] = {
        {0,0,0,0,0,0},{110,70,70,45,0,15},{80,50,60,55,0,25},
        {35,40,40,80,0,25},{20,30,30,90,0,25},{25,50,50,75,0,30},
        {45,50,50,65,0,35},{90,60,70,55,0,40},{30,40,35,80,0,30},
        {10,10,15,95,0,35},{3,0,5,100,1,40},{60,60,50,45,0,15},
        {40,50,50,55,0,20},{100,70,70,40,0,25}};
    if (idx <= 0 || idx > 13) return;
    setParamValue("retuneSpeed", prof[idx][0]);
    setParamValue("flexTune", prof[idx][1]);
    setParamValue("humanize", prof[idx][2]);
    setParamValue("amount", prof[idx][3]);
    setParamValue("character", prof[idx][4]);
    setParamValue("empaste", prof[idx][5]);
}
void EPMOTuneProcessor::applyEmpastePresetValues(int idx) {
    // empaste, difusión, ancho, cola por género (Manual no toca nada)
    static const float presets[8][4] = {
        {0,0,0,0},{20,35,40,15},{45,55,65,30},{55,65,75,45},
        {30,45,55,25},{35,50,60,35},{18,30,45,40},{50,60,90,55}};
    if (idx <= 0 || idx > 7) return;
    setParamValue("empaste", presets[idx][0]);
    setParamValue("empasteDiffusion", presets[idx][1]);
    setParamValue("empasteWidth", presets[idx][2]);
    setParamValue("empasteTail", presets[idx][3]);
}

const std::vector<epmo2::instrumentos::InstrumentProfile>&
EPMOTuneProcessor::basicInstrumentProfiles() {
    static const std::vector<epmo2::instrumentos::InstrumentProfile> basics =
        [] {
            auto all = epmo2::instrumentos::instrumentProfiles();
            std::vector<epmo2::instrumentos::InstrumentProfile> out;
            for (auto* name : kInstrumentNames) {
                auto it = std::find_if(all.begin(), all.end(),
                    [&](const auto& pr) { return pr.name == name; });
                // Cromático como respaldo si un nombre cambiara arriba.
                out.push_back(it != all.end() ? *it : all.back());
            }
            return out;
        }();
    return basics;
}
epmo2::instrumentos::TunerResult EPMOTuneProcessor::analyzeInstrument() {
    using namespace epmo2::instrumentos;
    int idx = jlimit(0, 7, (int)p("instrumentProfile"));
    const auto& profile = basicInstrumentProfiles()[(size_t)idx];
    // Ventana como InstrumentTunerStream: >= 3 periodos de la cuerda
    // más grave, potencia de dos entre 2048 y 16384.
    double need = 3.0 * sr / profile.minHz();
    int window = 2048;
    while (window < need && window < kAnalysisRing) window <<= 1;
    TunerResult r;
    if (analysisFilled.load() < window) return r;   // aún sin audio
    std::vector<float> buf((size_t)window);
    int pos = analysisPos.load();
    for (int k = 0; k < window; ++k)
        buf[(size_t)k] = analysisRing[(size_t)((pos - window + k)
                                               & (kAnalysisRing - 1))];
    return analyzeString(buf.data(), window, sr, profile, p("detune"), -1);
}

bool EPMOTuneProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return (in == AudioChannelSet::mono() || in == AudioChannelSet::stereo()) && in == out;
}

void EPMOTuneProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    sr = sampleRate;
    dryRingL.assign(kDryRing, 0.0f);
    dryRingR.assign(kDryRing, 0.0f);
    dryPos = 0;
    dryDelayed.setSize(2, std::max(8192, samplesPerBlock));
    if ((int)analysisRing.size() != kAnalysisRing)
        analysisRing.assign((size_t)kAnalysisRing, 0.0f);
    std::fill(analysisRing.begin(), analysisRing.end(), 0.0f);
    analysisPos.store(0);
    analysisFilled.store(0);
    bool hq = p("latencyMode") > 0.5f;
    // La memoria local aprendida sobrevive a re-preparar (cambio de
    // Latency Mode / sample rate): engine.prepare la reinicia y sin
    // esto cambiar de modo la borraba en silencio (auditoria 15 dic).
    // Solo la borra Olvidar / Olvidar perfil, como promete la interfaz.
    auto hist = engine.pitchClassHistogram();
    double hzSum = engine.learnedHzSum();
    long hzCount = engine.learnedCount();
    engine.prepare(sr, hq);
    if (hzCount > 0) engine.restoreLearn(hist, hzSum, hzCount);
    // Latencia honesta y fija: Recording 12 ms, Mix HQ 24 ms.
    // (El v1 reportaba 2-3 ms sin contar la ventana de detección.)
    setLatencySamples(engine.latencySamples());
}

void EPMOTuneProcessor::applyAutoKey() {
    const auto& hist = engine.pitchClassHistogram();
    double total = 0; for (double h : hist) total += h;
    struct Cand { double score; int key, scale; };
    std::vector<Cand> cands;
    for (int key = 0; key < 12; ++key) for (int sc = 1; sc < 3; ++sc) {
        double s = 0;
        for (int pc = 0; pc < 12; ++pc)
            s += hist[(size_t)pc] * (scaleContains(pc - key, sc) ? 1.0 : -0.5);
        // Peso a tonica y quinta: desempata relativas (A menor vs C mayor
        // comparten notas; manda donde la voz descansa).
        if (total > 0)
            s += 0.5 * hist[(size_t)key] + 0.2 * hist[(size_t)((key + 7) % 12)];
        cands.push_back({total > 0 ? s / total : 0, key, sc});
    }
    std::sort(cands.begin(), cands.end(),
              [](const Cand& a, const Cand& b) { return a.score > b.score; });
    // Confianza: softmax sobre las puntuaciones normalizadas
    double denom = 0;
    for (auto& c : cands) denom += std::exp(c.score * 12.0);
    for (int i = 0; i < 3; ++i) {
        autoKeyTopKey[(size_t)i].store(cands[(size_t)i].key);
        autoKeyTopScale[(size_t)i].store(cands[(size_t)i].scale);
        autoKeyTopConf[(size_t)i].store(total < 20 ? 0.0f
            : (float)(100.0 * std::exp(cands[(size_t)i].score * 12.0) / denom));
    }
    // Sin escucha suficiente o confianza baja: no cambiar nada solo;
    // la interfaz muestra el top 3 para que Jorge decida.
    if (total < 20 || autoKeyTopConf[0].load() < 25.0f) return;
    auto set = [&](const char* id, float v) {
        if (auto* par = apvts.getParameter(id)) par->setValueNotifyingHost(par->convertTo0to1(v)); };
    set("key", (float)cands[0].key); set("scale", (float)cands[0].scale);
}
void EPMOTuneProcessor::learnInputType() {
    double avg = engine.meanHz();
    if (avg <= 0) return;
    int it = avg > 330 ? 0 : (avg > 165 ? 1 : 2);
    if (auto* par = apvts.getParameter("inputType"))
        par->setValueNotifyingHost(par->convertTo0to1((float)it));
}

void EPMOTuneProcessor::processBlock(AudioBuffer<float>& buffer, MidiBuffer&) {
    ScopedNoDenormals noDenormals;
    const int nCh = std::min(2, buffer.getNumChannels());
    const int n = buffer.getNumSamples();
    const bool bypass = p("bypass") > 0.5f;
    const bool instrument = (int)p("executionMode") == 1;
    // Seco retardado exactamente la latencia reportada (12/24 ms) y
    // anillo de análisis mono, desde la entrada intacta. Bypass e
    // Instrumento salen por aquí: sin corrección, sin guardián de
    // silencio y sin techo suave (esos viven en TuneEngine y su salida
    // se descarta en estos modos), alineados con la compensación del
    // host. El motor sigue procesando para medidor/aprendizaje.
    if ((int)dryRingL.size() != kDryRing) {   // prepare no llamado aún
        dryRingL.assign(kDryRing, 0.0f);
        dryRingR.assign(kDryRing, 0.0f);
    }
    if ((int)analysisRing.size() != kAnalysisRing)
        analysisRing.assign((size_t)kAnalysisRing, 0.0f);
    if (dryDelayed.getNumSamples() < n) dryDelayed.setSize(2, n);
    {
        const int delay = jlimit(0, kDryRing - 1, getLatencySamples());
        const float* inL = buffer.getReadPointer(0);
        const float* inR = nCh > 1 ? buffer.getReadPointer(1) : inL;
        float* dL = dryDelayed.getWritePointer(0);
        float* dR = dryDelayed.getWritePointer(1);
        int aPos = analysisPos.load();
        for (int i = 0; i < n; ++i) {
            dryRingL[(size_t)dryPos] = inL[i];
            dryRingR[(size_t)dryPos] = inR[i];
            int read = (dryPos - delay) & (kDryRing - 1);
            dL[i] = dryRingL[(size_t)read];
            dR[i] = dryRingR[(size_t)read];
            dryPos = (dryPos + 1) & (kDryRing - 1);
            analysisRing[(size_t)aPos] = 0.5f * (inL[i] + inR[i]);
            aPos = (aPos + 1) & (kAnalysisRing - 1);
        }
        analysisPos.store(aPos);
        analysisFilled.store(std::min<long long>(
            analysisFilled.load() + n, kAnalysisRing));
    }

    epmo2::Params par;
    par.tracking = p("tracking");
    par.inputType = (int)p("inputType");
    par.key = (int)p("key");
    par.scale = (int)p("scale");
    par.classic = p("character") > 0.5f;
    par.harmonyOn = p("harmonyOn") > 0.5f;
    par.formant = p("formant");
    par.transpose = p("transpose");
    par.detune = p("detune");
    par.mix = p("mix");
    par.retuneSpeed = p("retuneSpeed");
    par.flexTune = p("flexTune");
    par.naturalVibrato = p("naturalVibrato");
    par.humanize = p("humanize");
    par.amount = p("amount");
    par.throat = p("throat");
    par.harmonyInterval = p("harmonyInterval");
    par.harmonyMix = p("harmonyMix");
    par.doublerOn = p("doublerOn") > 0.5f;
    par.doublerAmount = p("doublerAmount");
    par.empaste = p("empaste");
    par.empasteDiffusion = p("empasteDiffusion");
    par.empasteWidth = p("empasteWidth");
    par.empasteTail = p("empasteTail");
    par.choirMode = (int)p("choirMode");
    par.choirMix = p("choirMix");
    par.choirDetune = p("choirDetune");
    par.choirDelay = p("choirDelay");
    par.choirWidth = p("choirWidth");
    par.choirFormant = p("choirFormant");
    par.choirTune = p("choirTune");
    par.harmonyVoicing = (int)p("harmonyVoicing");
    par.harmonyNaturalize = p("harmonyNaturalize");
    par.supportMode = (int)p("supportMode");
    par.supportDelay = p("supportDelay");
    par.supportDetune = p("supportDetune");
    par.supportPan = p("supportPan");
    par.naturalEmotion = p("naturalEmotion");
    par.naturalSlide = p("naturalSlide");
    par.detectorMode = (int)p("detectorMode");
    par.executionMode = (int)p("executionMode");
    par.breathGuard = p("breathGuard");
    // En Instrumento el guardián ni siquiera se arma dentro del motor
    // (la salida además se sustituye por el seco retardado exacto).
    par.silenceGuard = instrument ? 0.0f : p("silenceGuard");
    for (int i = 0; i < 12; ++i) par.noteState[(size_t)i] = noteState[(size_t)i].load();

    float* io[2] = {buffer.getWritePointer(0),
                    nCh > 1 ? buffer.getWritePointer(1) : buffer.getWritePointer(0)};
    engine.process(io, nCh, n, par);
    if (bypass || instrument) {
        // Seco exacto retardado la latencia reportada: ni guardián ni
        // techo ni corrección tocan el sonido en estos modos.
        buffer.copyFrom(0, 0, dryDelayed, 0, 0, n);
        if (buffer.getNumChannels() > 1)
            buffer.copyFrom(1, 0, dryDelayed, nCh > 1 ? 1 : 0, 0, n);
    } else if (buffer.getNumChannels() == 2 && nCh == 1) {
        buffer.copyFrom(1, 0, buffer, 0, 0, n);
    }
    silenceGuardGain.store((float)engine.silenceGuardGain());
    breathActive.store(engine.breathOrConsonant());

    detectedHz.store((float)engine.detectedHz());
    detectedMidi.store(engine.detectedMidi());
    targetMidi.store(engine.targetMidi());
    deviationCents.store((float)engine.deviationCents());
    correctionCents.store((float)engine.correctionCents());
    inLevel.store(engine.inputPeak());
    aiConfidence.store((float)engine.aiConfidence());
    aiVoicing.store((float)engine.aiVoicing());
    learnedMeanHz.store((float)engine.meanHz());
    int pos = curvePos.load();
    curveCents[(size_t)pos].store((float)engine.deviationCents());
    curvePos.store((pos + 1) % kCurveSize);
}

void EPMOTuneProcessor::getStateInformation(MemoryBlock& dest) {
    auto state = apvts.copyState();
    for (int i = 0; i < 12; ++i)
        state.setProperty("noteState" + String(i), noteState[(size_t)i].load(), nullptr);
    // Perfil aprendido local (registro/tonalidad), sin servidor
    for (int i = 0; i < 12; ++i)
        state.setProperty("learnHist" + String(i),
                          engine.pitchClassHistogram()[(size_t)i], nullptr);
    state.setProperty("learnHzSum", engine.learnedHzSum(), nullptr);
    state.setProperty("learnCount", (int)engine.learnedCount(), nullptr);
    std::unique_ptr<XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}
void EPMOTuneProcessor::setStateInformation(const void* data, int size) {
    std::unique_ptr<XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(apvts.state.getType())) {
        auto state = ValueTree::fromXml(*xml);
        for (int i = 0; i < 12; ++i)
            noteState[(size_t)i].store((int)state.getProperty("noteState" + String(i), 0));
        std::array<double,12> hist{};
        for (int i = 0; i < 12; ++i)
            hist[(size_t)i] = (double)state.getProperty("learnHist" + String(i), 0.0);
        engine.restoreLearn(hist, (double)state.getProperty("learnHzSum", 0.0),
                            (long)(int)state.getProperty("learnCount", 0));
        recallState(state);   // reaplica preset/género/empaste guardados
    }
}
AudioProcessorEditor* EPMOTuneProcessor::createEditor() { return new EPMOTuneEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EPMOTuneProcessor(); }
