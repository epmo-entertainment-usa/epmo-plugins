#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
using namespace juce;

static std::unique_ptr<AudioParameterFloat> fp(const String& id, const String& name,
    float lo, float hi, float def, const String& suffix = "") {
    return std::make_unique<AudioParameterFloat>(ParameterID{id,1}, name,
        NormalisableRange<float>(lo, hi), def, AudioParameterFloatAttributes().withLabel(suffix));
}
static std::unique_ptr<AudioParameterBool> bp(const String& id, const String& name, bool def = false) {
    return std::make_unique<AudioParameterBool>(ParameterID{id,1}, name, def);
}
static std::unique_ptr<AudioParameterChoice> cp(const String& id, const String& name,
    StringArray choices, int def) {
    return std::make_unique<AudioParameterChoice>(ParameterID{id,1}, name, choices, def);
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
    add(cp("latencyMode", "Latency Mode", {"Recording (low)","Mix HQ"}, 0));
    add(cp("preset", "Preset", {"Transparent","Regueton Natural","Regueton Efecto","Trap Marcado",
        "Pop Transparente","R&B Suave","Salsa Afinada","Balada Intima","Efecto Total"}, 0));
    return {ps.begin(), ps.end()};
}

EPMOTuneProcessor::EPMOTuneProcessor()
 : AudioProcessor(BusesProperties().withInput("Input", AudioChannelSet::stereo(), true)
                                   .withOutput("Output", AudioChannelSet::stereo(), true)),
   apvts(*this, nullptr, "PARAMS", createLayout()) {
    for (auto& s : noteState) s.store(0);
    for (auto& c : curveCents) c.store(0.0f);
}

bool EPMOTuneProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return (in == AudioChannelSet::mono() || in == AudioChannelSet::stereo()) && in == out;
}

void EPMOTuneProcessor::prepareToPlay(double sampleRate, int) {
    sr = sampleRate;
    bool hq = p("latencyMode") > 0.5f;
    engine.prepare(sr, hq);
    // Latencia honesta y fija: Recording 12 ms, Mix HQ 24 ms.
    // (El v1 reportaba 2-3 ms sin contar la ventana de detección.)
    setLatencySamples(engine.latencySamples());
}

void EPMOTuneProcessor::applyAutoKey() {
    const auto& hist = engine.pitchClassHistogram();
    double bestScore = -1e30; int bestKey = 0, bestScale = 1;
    for (int key = 0; key < 12; ++key) for (int sc = 1; sc < 3; ++sc) {
        double s = 0;
        for (int pc = 0; pc < 12; ++pc)
            s += hist[(size_t)pc] * (scaleContains(pc - key, sc) ? 1.0 : -0.5);
        if (s > bestScore) { bestScore = s; bestKey = key; bestScale = sc; }
    }
    auto set = [&](const char* id, float v) {
        if (auto* par = apvts.getParameter(id)) par->setValueNotifyingHost(par->convertTo0to1(v)); };
    set("key", (float)bestKey); set("scale", (float)bestScale);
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
    if (p("bypass") > 0.5f) return; // bypass exacto, sin tocar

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
    for (int i = 0; i < 12; ++i) par.noteState[(size_t)i] = noteState[(size_t)i].load();

    float* io[2] = {buffer.getWritePointer(0),
                    nCh > 1 ? buffer.getWritePointer(1) : buffer.getWritePointer(0)};
    engine.process(io, nCh, n, par);
    if (buffer.getNumChannels() == 2 && nCh == 1)
        buffer.copyFrom(1, 0, buffer, 0, 0, n);

    detectedHz.store((float)engine.detectedHz());
    detectedMidi.store(engine.detectedMidi());
    targetMidi.store(engine.targetMidi());
    deviationCents.store((float)engine.deviationCents());
    correctionCents.store((float)engine.correctionCents());
    inLevel.store(engine.inputPeak());
    int pos = curvePos.load();
    curveCents[(size_t)pos].store((float)engine.deviationCents());
    curvePos.store((pos + 1) % kCurveSize);
}

void EPMOTuneProcessor::getStateInformation(MemoryBlock& dest) {
    auto state = apvts.copyState();
    for (int i = 0; i < 12; ++i)
        state.setProperty("noteState" + String(i), noteState[(size_t)i].load(), nullptr);
    std::unique_ptr<XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}
void EPMOTuneProcessor::setStateInformation(const void* data, int size) {
    std::unique_ptr<XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(apvts.state.getType())) {
        auto state = ValueTree::fromXml(*xml);
        for (int i = 0; i < 12; ++i)
            noteState[(size_t)i].store((int)state.getProperty("noteState" + String(i), 0));
        apvts.replaceState(state);
    }
}
AudioProcessorEditor* EPMOTuneProcessor::createEditor() { return new EPMOTuneEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EPMOTuneProcessor(); }
