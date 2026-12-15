#pragma once
// ============================================================================
// EPMO TUNE PRO — Motor v2 (reconstruido desde cero, 14 dic 2026)
// ----------------------------------------------------------------------------
// Diagnóstico del motor v1 (por qué no daba el feeling de autotune):
//  1. El detector miraba una ventana de 2048 muestras (42 ms) y la corrección
//     se aplicaba al audio de AHORA: la afinación llegaba ~21 ms tarde respecto
//     a la muestra que se estaba corrigiendo. Al cantar notas en movimiento,
//     corregía la nota anterior.
//  2. El pitch shifter era granular de 2 taps con ventana de solo 2 ciclos,
//     sin marcas de tono ni coherencia de fase: peine/fase, metal, formantes
//     destruidos, nivel inestable.
//  3. Al perder detección (consonantes, respiración) la corrección saltaba a
//     cero de golpe: warble. Y una puerta de ruido recortaba la voz suave.
//  4. La latencia "2-3 ms" era solo el retardo del tap en régimen; no contaba
//     la ventana de detección. Era una cifra incompleta.
//
// Motor v2 — física aplicada (investigación en FISICA-EPMO-TUNE.md):
//  - Detección YIN (de Cheveigné & Kawahara 2002): función de diferencia +
//    CMNDF + primer valle bajo umbral + interpolación parabólica. Ventana
//    según registro (graves = ventana larga), diezmada x2 con FIR.
//  - Audio retrasado una latencia FIJA y honesta para alinear la corrección
//    con la muestra analizada (Recording 12 ms, Mix HQ 24 ms a 48 kHz).
//  - TD-PSOLA (Moulines & Charpentier): marcas por periodo alineadas al pico
//    glotal, granos Hann de ~1.5 periodos re-espaciados a P/ratio. El grano
//    conserva la forma del tracto vocal => formantes preservados, solape
//    coherente en fase => el "empaste" profesional. Normalización OLA =>
//    nivel en dB constante sin bombeo.
//  - Trayectoria de corrección en cents con constante de tiempo exponencial
//    (Retune Speed en ms reales): 0-5 ms efecto duro, 10-20 musical,
//    40-80 transparente (rangos públicos de la industria).
//  - Flex Tune (zona muerta suave), Humanize (retune más lento en notas
//    largas), Natural Vibrato (corrección sobre el centro lento del vibrato
//    5-6 Hz para preservarlo, o instantánea para aplanarlo).
//  - Sin voz (consonantes): pasa el seco retrasado, crossfade suave, la
//    corrección se mantiene y decae despacio. Silencio exacto en cero.
//  - Empaste: difusión corta por allpass + cruce estéreo sutil, controlable,
//    medido, sin ruido añadido (allpass de cero = cero).
//  - Modern vs Classic (corrección 14 dic noche: Classic solo hacía
//    retune*0.7 y apagaba Flex/Humanize sin avisar; no se sentía):
//    Modern = transparente/musical (Flex, Humanize, vibrato natural,
//    formante neutro salvo ajuste, empaste suave del usuario).
//    Classic = autotune clásico marcado: retune comprimido a 0-12 ms
//    (escalón característico), cuantización dura sobre la desviación
//    instantánea (sin Flex/Humanize/vibrato: la interfaz los atenúa y lo
//    dice), histéresis de nota mínima, formante que sigue parcialmente
//    a la corrección (el toque clásico) y suelo de empaste propio.
//    El cambio Modern<->Classic se mezcla en ~25 ms (classicMix): sin
//    chasquidos ni saltos de nivel al cambiar en vivo.
// Sin JUCE: comprobable offline de forma independiente.
// ============================================================================
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <vector>

namespace epmo2 {

inline double clampd(double v, double lo, double hi) { return std::min(hi, std::max(lo, v)); }
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Params {
    float tracking = 50;      // 0..100
    int   inputType = 1;      // 0 Soprano 1 Alto/Tenor 2 Low Male 3 Instrument 4 Bass
    int   key = 0;            // 0..11 (C..B)
    int   scale = 1;          // ver tabla de escalas
    bool  classic = false;
    bool  harmonyOn = false;
    float formant = 100;      // 0..200, 100 neutro
    float transpose = 0;      // semitonos -12..12
    float detune = 440;       // referencia A4 432..444
    float mix = 100;          // %
    float retuneSpeed = 20;   // ms 0..400
    float flexTune = 0;       // 0..100
    float naturalVibrato = 0; // -100..100
    float humanize = 30;      // 0..100
    float amount = 100;       // %
    float throat = 0;         // -100..100
    float harmonyInterval = 4;// semitonos
    float harmonyMix = 35;    // %
    bool  doublerOn = false;
    float doublerAmount = 35; // %
    float empaste = 25;       // 0..100 difusión/glue sutil
    std::array<int,12> noteState{}; // 0 activa 1 bypass(exenta) 2 remove
};

inline bool scaleContains(int relPc, int scaleIdx) {
    static const int scales[][12] = {
        {1,1,1,1,1,1,1,1,1,1,1,1}, // 0 Chromatic
        {1,0,1,0,1,1,0,1,0,1,0,1}, // 1 Major
        {1,0,1,1,0,1,0,1,1,0,1,0}, // 2 Minor (natural)
        {1,0,1,1,0,1,0,1,1,0,0,1}, // 3 Harmonic Minor
        {1,0,1,1,0,1,0,1,0,1,0,1}, // 4 Jazz Melodic Minor
        {1,0,1,1,0,1,0,1,0,1,1,0}, // 5 Dorian
        {1,1,0,1,0,1,0,1,1,0,1,0}, // 6 Phrygian
        {1,0,1,0,1,0,1,1,0,1,0,1}, // 7 Lydian
        {1,0,1,0,1,1,0,1,0,1,1,0}, // 8 Mixolydian
        {1,1,0,1,0,1,1,0,1,0,1,0}, // 9 Locrian
        {1,0,1,0,1,0,0,1,0,1,0,0}, // 10 Pentatonic Major
        {1,0,0,1,0,1,0,1,0,0,1,0}, // 11 Pentatonic Minor
        {1,0,0,1,0,1,1,1,0,0,1,0}, // 12 Blues
        {1,0,1,0,1,0,1,0,1,0,1,0}, // 13 Whole Tone
        {1,0,1,1,0,1,1,0,1,1,0,1}, // 14 Diminished
        {1,1,1,1,1,1,1,1,1,1,1,1}, // 15 Custom (manda el teclado)
        {1,1,0,0,1,1,0,1,1,0,0,1}};// 16 Arabic (doble armonica 1 b2 3 4 5 b6 7)
    int s = (int)clampd(scaleIdx, 0, 16);
    return scales[s][((relPc % 12) + 12) % 12] != 0;
}

struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0,x1=0,x2=0,y1=0,y2=0;
    void reset(){x1=x2=y1=y2=0;}
    void lowpass(double sr,double f,double q){
        f=clampd(f,20,sr*0.45); double w=2*M_PI*f/sr,cw=std::cos(w),sw=std::sin(w),al=sw/(2*q);
        double nb0=(1-cw)/2,nb1=1-cw,nb2=(1-cw)/2,na0=1+al,na1=-2*cw,na2=1-al;
        b0=nb0/na0;b1=nb1/na0;b2=nb2/na0;a1=na1/na0;a2=na2/na0;
    }
    void highpass(double sr,double f,double q){
        f=clampd(f,20,sr*0.45); double w=2*M_PI*f/sr,cw=std::cos(w),sw=std::sin(w),al=sw/(2*q);
        double nb0=(1+cw)/2,nb1=-(1+cw),nb2=(1+cw)/2,na0=1+al,na1=-2*cw,na2=1-al;
        b0=nb0/na0;b1=nb1/na0;b2=nb2/na0;a1=na1/na0;a2=na2/na0;
    }
    void lowshelf(double sr,double f,double q,double gainDb){
        f=clampd(f,20,sr*0.45); double A=std::pow(10.0,gainDb/40.0);
        double w=2*M_PI*f/sr,cw=std::cos(w),sw=std::sin(w),al=sw/(2*q);
        double s=2*std::sqrt(A)*al;
        double nb0=A*((A+1)-(A-1)*cw+s),nb1=2*A*((A-1)-(A+1)*cw),nb2=A*((A+1)-(A-1)*cw-s);
        double na0=(A+1)+(A-1)*cw+s,na1=-2*((A-1)+(A+1)*cw),na2=(A+1)+(A-1)*cw-s;
        b0=nb0/na0;b1=nb1/na0;b2=nb2/na0;a1=na1/na0;a2=na2/na0;
    }
    float process(float x){
        double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;
        x2=x1;x1=x;y2=y1;y1=y;return (float)y;
    }
};

class TuneEngine {
public:
    void prepare(double sampleRate, bool hq) {
        sr = sampleRate; hqMode = hq;
        // Latencia fija honesta: Recording 12 ms, HQ 24 ms (a cualquier sr).
        delaySamples = (int)std::round(sr * (hq ? 0.024 : 0.012));
        hop = std::max(64, (int)std::round(sr / 375.0)); // ~2.67 ms a 48k
        detectN = hq ? 2048 : 1024;                        // ventana a sr completo
        if (sr > 60000) { detectN *= 2; }
        ring.assign(kRing, 0.0f); ringR.assign(kRing, 0.0f); ringLP.assign(kRing, 0.0f);
        ola.assign(kOla, 0.0f); olaR.assign(kOla, 0.0f); olaNorm.assign(kOla, 0.0f);
        hola.assign(kOla, 0.0f); holaR.assign(kOla, 0.0f); holaNorm.assign(kOla, 0.0f);
        count = 0; hopCounter = 0; classicMix = 0; classicInit = false;
        marks.clear(); nextSynth = -1; nextSynthH = -1;
        voiced = false; voicedMix = 0; currentCents = 0; targetCents = 0;
        periodSmooth = sr / 220.0; lastMidi = -1; slowMidi = -1; targetNote = -1;
        noteDur = 0; unvoicedTime = 1; detHz = 0; detMidi = -1; devCents = 0; corrCents = 0;
        inPeak = 0; levelGain = 1; rmsIn = 0; rmsWet = 0;
        hpDetect.reset(); lpDetect.reset(); lpMark.reset();
        hpDetect.highpass(sr, 55, 0.707);
        lpDetect.lowpass(sr, 1500, 0.707);
        lpMark.lowpass(sr, 800, 0.707);
        for (auto& f : throatF) f.reset();
        decimPhase = 0; decimHist.assign(64, 0.0f); decimPos = 0;
        buildDecimFir();
        decimBuf.assign(8192, 0.0f); decimCount = 0;
        for (auto& a : allpass) a.reset();
        pcHist.fill(0); hzSum = 0; hzCount = 0;
        medianBuf[0]=medianBuf[1]=medianBuf[2]=-1;
    }
    int latencySamples() const { return delaySamples; }
    double detectedHz() const { return detHz; }
    int detectedMidi() const { return detMidi; }
    double deviationCents() const { return devCents; }
    double correctionCents() const { return corrCents; }
    int targetMidi() const { return targetNote; }
    float inputPeak() const { return inPeak; }
    bool isVoiced() const { return voiced; }
    const std::array<double,12>& pitchClassHistogram() const { return pcHist; }
    double meanHz() const { return hzCount > 10 ? hzSum / (double)hzCount : 0; }

    void process(float* const* io, int nCh, int n, const Params& p) {
        inPeak = 0;
        if (!classicInit) { classicMix = p.classic ? 1.0 : 0.0; classicInit = true; }
        // Throat (solo si se mueve; a 0 es transparente exacto)
        // Classic (como el original): Formant/Throat/Transpose/Flex no
        // aplican; la interfaz los atenúa. Se mezclan con classicMix
        // para que el cambio en vivo no chasquee.
        bool throatOn = std::abs(p.throat) > 0.01f && classicMix < 0.99;
        if (throatOn) for (auto& f : throatF)
            f.lowshelf(sr, 320, 0.7, p.throat / 100.0 * 5.0 * (1.0 - classicMix));
        double mix = clampd(p.mix / 100.0, 0, 1);
        bool harmOn = p.harmonyOn || p.doublerOn;
        double harmGain = (p.doublerOn ? p.doublerAmount : p.harmonyMix) / 100.0 * 0.75;
        // Classic trae su propio suelo de empaste (la cola del autotune
        // clásico); el knob Empaste sigue mandando por encima.
        double empUser = clampd(p.empaste / 100.0, 0, 1);

        for (int i = 0; i < n; ++i) {
            float inL = io[0][i];
            float inR = nCh > 1 ? io[1][i] : inL;
            float mono = 0.5f * (inL + inR);
            inPeak = std::max(inPeak, std::abs(mono));
            // Modern<->Classic en vivo: mezcla suave ~25 ms, sin chasquido
            double cTarget = p.classic ? 1.0 : 0.0;
            double cCoeff = 1.0 - std::exp(-1.0 / (0.025 * sr));
            classicMix += (cTarget - classicMix) * cCoeff;
            double emp = clampd(empUser + classicMix * 0.30 * (1.0 - empUser), 0, 1);
            int64_t idx = count;
            ring[(size_t)(idx & (kRing - 1))] = inL;
            ringR[(size_t)(idx & (kRing - 1))] = inR;
            ringLP[(size_t)(idx & (kRing - 1))] = lpMark.process(mono);
            // Camino de detección: HP+LP y diezmado x2
            float det = lpDetect.process(hpDetect.process(mono));
            pushDecimator(det);
            ++count;

            if (++hopCounter >= hop) { hopCounter = 0; analyse(p); }

            int64_t outIdx = idx - delaySamples;
            float dryL = 0, dryR = 0, wetL = 0, wetR = 0;
            if (outIdx >= 0) {
                dryL = ring[(size_t)(outIdx & (kRing - 1))];
                dryR = ringR[(size_t)(outIdx & (kRing - 1))];
                // Suavizado de la corrección por muestra (constante de tiempo
                // exponencial = Retune Speed musical, no rampa lineal seca)
                double retuneMs = effectiveRetuneMs(p);
                double coeff = retuneMs <= 0.05 ? 1.0
                    : 1.0 - std::exp(-1.0 / (retuneMs * 0.001 * sr));
                currentCents += (targetCents - currentCents) * coeff;
                corrCents = currentCents;
                // Crossfade voz/no-voz (consonantes = seco, sin buzz ni cortes)
                double vTarget = voiced ? 1.0 : 0.0;
                double vCoeff = 1.0 - std::exp(-1.0 / (0.006 * sr)); // 6 ms
                voicedMix += (vTarget - voicedMix) * vCoeff;

                renderSynthesis(outIdx, p, false);
                if (harmOn) renderSynthesis(outIdx, p, true);
                size_t oi = (size_t)(outIdx & (kOla - 1));
                double norm = olaNorm[oi];
                float psolaL = norm > 0.02 ? (float)(ola[oi] / std::max(norm, 0.30)) : dryL;
                float psolaR = norm > 0.02 ? (float)(olaR[oi] / std::max(norm, 0.30)) : dryR;
                ola[oi] = 0; olaR[oi] = 0; olaNorm[oi] = 0;
                wetL = (float)(dryL * (1 - voicedMix) + psolaL * voicedMix);
                wetR = (float)(dryR * (1 - voicedMix) + psolaR * voicedMix);
                // Equilibrio de nivel en dB: iguala RMS lento wet vs dry
                // (clamp ±3 dB, TC ~120 ms: sin bombeo al cambiar de nota).
                // Se mide ANTES de armonía/dobles para no aplastarlos.
                double a = 1.0 - std::exp(-1.0 / (0.05 * sr));
                rmsIn += (0.5 * (dryL * dryL + dryR * dryR) - rmsIn) * a;
                rmsWet += (0.5 * (wetL * wetL + wetR * wetR) - rmsWet) * a;
                if (voiced && rmsIn > 1e-6 && rmsWet > 1e-6) {
                    double want = clampd(std::sqrt(rmsIn / rmsWet), 0.71, 1.41);
                    double g = 1.0 - std::exp(-1.0 / (0.12 * sr));
                    levelGain += (want - levelGain) * g;
                }
                wetL = (float)(wetL * levelGain);
                wetR = (float)(wetR * levelGain);
                if (harmOn) {
                    double hn = holaNorm[oi];
                    if (hn > 0.02) {
                        wetL += (float)(harmGain * voicedMix * hola[oi] / std::max(hn, 0.30));
                        wetR += (float)(harmGain * voicedMix * holaR[oi] / std::max(hn, 0.30));
                    }
                    hola[oi] = 0; holaR[oi] = 0; holaNorm[oi] = 0;
                }
                if (throatOn) { wetL = throatF[0].process(wetL); wetR = throatF[1].process(wetR); }
                // Empaste: difusión allpass corta + cruce estéreo sutil.
                // Es el "delay/reverb" que percibe el oído: cola de fase de
                // pocos ms que pega la voz sin ensuciar. Cero in = cero out.
                if (emp > 0.001) {
                    float dL = allpass[0].process(allpass[1].process(wetL));
                    float dR = allpass[2].process(allpass[3].process(wetR));
                    double g = emp * 0.22;
                    wetL = (float)(wetL + g * dR);
                    wetR = (float)(wetR + g * dL);
                }
            }
            float outL = (float)((1 - mix) * dryL + mix * wetL);
            float outR = (float)((1 - mix) * dryR + mix * wetR);
            // Techo suave solo sobre 0.95: no toca el nivel normal
            outL = softCeil(outL); outR = softCeil(outR);
            io[0][i] = outL;
            if (nCh > 1) io[1][i] = outR;
        }
    }

private:
    static constexpr int kRing = 32768, kOla = 8192;
    double sr = 48000; bool hqMode = false;
    int delaySamples = 576, hop = 128, detectN = 1024, hopCounter = 0;
    int64_t count = 0;
    std::vector<float> ring, ringR, ringLP, ola, olaR, olaNorm, hola, holaR, holaNorm;
    Biquad hpDetect, lpDetect, lpMark;
    std::array<Biquad,2> throatF;
    // Diezmador x2 FIR
    std::array<float,33> decimFir{}; std::vector<float> decimHist; int decimPos = 0, decimPhase = 0;
    std::vector<float> decimBuf; int64_t decimCount = 0;
    // Estado de detección / trayectoria
    bool voiced = false; double voicedMix = 0;
    double classicMix = 0; bool classicInit = false; // 0 Modern, 1 Classic
    double detHz = 0, devCents = 0, corrCents = 0;
    int detMidi = -1, targetNote = -1;
    double lastMidi = -1, slowMidi = -1, periodSmooth = 218, periodInst = 218;
    double currentCents = 0, targetCents = 0, noteDur = 0, unvoicedTime = 1;
    double medianBuf[3] = {-1,-1,-1};
    float inPeak = 0; double rmsIn = 0, rmsWet = 0, levelGain = 1;
    std::array<double,12> pcHist{}; double hzSum = 0; long hzCount = 0;
    std::deque<double> marks;
    double nextSynth = -1, nextSynthH = -1;
    struct Allpass {
        std::vector<float> buf; size_t pos = 0; float coeff = 0.35f;
        void init(int delay, float c) { buf.assign(std::max(1,delay), 0.0f); pos = 0; coeff = c; }
        void reset() { std::fill(buf.begin(), buf.end(), 0.0f); pos = 0; }
        float process(float x) {
            if (buf.empty()) return x;
            float d = buf[pos];
            float y = -coeff * x + d;
            buf[pos] = x + coeff * y;
            pos = (pos + 1) % buf.size();
            return y;
        }
    };
    std::array<Allpass,4> allpass;

    static float softCeil(float x) {
        float a = std::abs(x);
        if (a <= 0.95f) return x;
        return (float)std::copysign(0.95 + 0.045 * std::tanh((a - 0.95) / 0.045), x);
    }
    void buildDecimFir() {
        // FIR paso bajo Hamming, corte 0.42*sr/2, 33 taps (diezmado x2)
        double fc = 0.21; // ciclos/muestra a sr completo
        double sum = 0;
        for (int i = 0; i < 33; ++i) {
            double m = i - 16;
            double sinc = m == 0 ? 2 * fc : std::sin(2 * M_PI * fc * m) / (M_PI * m);
            double win = 0.54 - 0.46 * std::cos(2 * M_PI * i / 32.0);
            decimFir[(size_t)i] = (float)(sinc * win); sum += decimFir[(size_t)i];
        }
        for (auto& c : decimFir) c = (float)(c / sum);
        allpass[0].init((int)std::round(sr * 0.0009), 0.35f);
        allpass[1].init((int)std::round(sr * 0.0017), 0.30f);
        allpass[2].init((int)std::round(sr * 0.0011), 0.35f);
        allpass[3].init((int)std::round(sr * 0.0021), 0.30f);
    }
    void pushDecimator(float x) {
        decimHist[(size_t)(decimPos & 63)] = x; ++decimPos;
        if ((decimPhase++ & 1) == 0) {
            double acc = 0;
            for (int i = 0; i < 33; ++i)
                acc += decimFir[(size_t)i] * decimHist[(size_t)((decimPos - 1 - i) & 63)];
            decimBuf[(size_t)(decimCount & 8191)] = (float)acc;
            ++decimCount;
        }
    }
    float readRing(const std::vector<float>& r, double pos) const {
        // Interpolación cúbica Catmull-Rom (marcas fraccionarias sin jitter)
        int64_t i = (int64_t)std::floor(pos);
        double f = pos - (double)i;
        auto at = [&](int64_t k) -> double {
            if (k < 0 || k >= count) return 0.0;
            return r[(size_t)(k & (kRing - 1))];
        };
        double p0 = at(i - 1), p1 = at(i), p2 = at(i + 1), p3 = at(i + 2);
        return (float)(p1 + 0.5 * f * (p2 - p0 + f * (2*p0 - 5*p1 + 4*p2 - p3
                        + f * (3*(p1 - p2) + p3 - p0))));
    }

    double effectiveRetuneMs(const Params& p) const {
        double ms = clampd(p.retuneSpeed, 0, 400);
        // Modern: Humanize (notas largas más despacio) + vibrato que aplana
        double modern = ms;
        double hum = clampd(p.humanize, 0, 100) / 100.0;
        double extra = clampd(noteDur - 0.15, 0, 1.0);
        modern *= (1.0 + hum * 1.5 * extra);
        double vib = clampd(p.naturalVibrato, -100, 100) / 100.0;
        if (vib < 0) modern *= (1.0 + vib * 0.85); // Natural Vibrato -100
        // Classic: el knob se comprime a 0-12 ms (sigue siendo monótono:
        // más knob = transición algo más suave, pero siempre con el
        // escalón clásico; 20 ms -> ~3.4 ms, 80 -> ~8.8, 400 -> ~12).
        double classic = 12.0 * (1.0 - std::exp(-ms / 60.0));
        return modern * (1.0 - classicMix) + classic * classicMix;
    }

    // ---- YIN sobre la señal diezmada (sr/2) ----
    bool yin(double minHz, double maxHz, double threshold, double& hzOut, double& cmndOut, double& rmsOut) {
        double sr2 = sr / 2.0;
        int N = detectN / 2;                       // muestras diezmadas
        int maxLag = (int)std::min<double>(sr2 / minHz, N - 64);
        int minLag = std::max(8, (int)(sr2 / maxHz));
        if (maxLag <= minLag + 2 || decimCount < N) return false;
        int W = N - maxLag;                        // ventana de comparación
        // Copia la ventana que termina ahora (centro ≈ muestra de salida)
        // x[j] j=0..N-1 ; diferencia d(tau)=sum_{j<W}(x[j]-x[j+tau])^2
        static thread_local std::vector<float> x;
        x.assign((size_t)N, 0.0f);
        int64_t start = decimCount - N;
        double energy = 0;
        for (int j = 0; j < N; ++j) {
            float v = decimBuf[(size_t)((start + j) & 8191)];
            x[(size_t)j] = v; energy += (double)v * v;
        }
        rmsOut = std::sqrt(energy / N);
        static thread_local std::vector<double> d, cmnd;
        d.assign((size_t)maxLag + 2, 0.0); cmnd.assign((size_t)maxLag + 2, 1.0);
        for (int tau = 1; tau <= maxLag; ++tau) {
            double acc = 0;
            const float* a = x.data(); const float* b = x.data() + tau;
            for (int j = 0; j < W; ++j) { double df = a[j] - b[j]; acc += df * df; }
            d[(size_t)tau] = acc;
        }
        double running = 0;
        for (int tau = 1; tau <= maxLag; ++tau) {
            running += d[(size_t)tau];
            cmnd[(size_t)tau] = running > 0 ? d[(size_t)tau] * tau / running : 1.0;
        }
        // Primer valle bajo umbral (anti-error de octava de YIN)
        int tauEst = -1;
        for (int tau = minLag; tau <= maxLag; ++tau) {
            if (cmnd[(size_t)tau] < threshold) {
                while (tau + 1 <= maxLag && cmnd[(size_t)tau + 1] < cmnd[(size_t)tau]) ++tau;
                tauEst = tau; break;
            }
        }
        if (tauEst < 0) { // sin valle claro: mínimo global como candidato débil
            double best = 1e30;
            for (int tau = minLag; tau <= maxLag; ++tau)
                if (cmnd[(size_t)tau] < best) { best = cmnd[(size_t)tau]; tauEst = tau; }
        }
        if (tauEst <= minLag || tauEst >= maxLag) return false;
        cmndOut = cmnd[(size_t)tauEst];
        // Interpolación parabólica sub-muestra (precisión de cents)
        double a = cmnd[(size_t)tauEst - 1], b = cmnd[(size_t)tauEst], c = cmnd[(size_t)tauEst + 1];
        double denom = a - 2 * b + c;
        double shift = std::abs(denom) > 1e-12 ? clampd(0.5 * (a - c) / denom, -1, 1) : 0;
        hzOut = sr2 / (tauEst + shift);
        return true;
    }

    void analyse(const Params& p) {
        double hopSec = hop / sr;
        static const double ranges[5][2] = {{220,1200},{110,880},{65,520},{80,2000},{30,400}};
        int it = (int)clampd(p.inputType, 0, 4);
        double tracking = clampd(p.tracking, 0, 100) / 100.0;
        double yinThresh = 0.10 + 0.15 * tracking;          // 0.10..0.25
        double rmsGate = 0.006 * (1.0 - tracking) + 0.0012; // sensibilidad
        double hz = 0, cmnd = 1, rms = 0;
        bool ok = yin(ranges[it][0], ranges[it][1], yinThresh, hz, cmnd, rms);
        // Histéresis de voicing: entra fácil, sale tarde (sin warble)
        bool nowVoiced = ok && rms > rmsGate && cmnd < (voiced ? 0.42 : 0.30);
        if (nowVoiced) {
            double midi = 69.0 + 12.0 * std::log2(hz / clampd(p.detune, 400, 480));
            // Guarda anti-octava contra el tono anterior
            if (lastMidi > 0) {
                double diff = midi - lastMidi;
                if (std::abs(diff - 12) < 0.5) midi -= 12;
                else if (std::abs(diff + 12) < 0.5) midi += 12;
                hz = clampd(p.detune,400,480) * std::pow(2.0, (midi - 69) / 12.0);
            }
            // Mediana de 3 hops: mata saltos de un hop sin frenar la nota
            medianBuf[0] = medianBuf[1]; medianBuf[1] = medianBuf[2]; medianBuf[2] = midi;
            double midiMed = midi;
            if (medianBuf[0] > 0) {
                double v[3] = {medianBuf[0], medianBuf[1], medianBuf[2]};
                std::sort(v, v + 3); midiMed = v[1];
                // Si el salto es real y sostenido, la mediana lo sigue en 2 hops;
                // si es un cambio de nota grande confirmado, no lo frenamos:
                if (std::abs(midi - lastMidi) > 2.0 && std::abs(medianBuf[1] - midi) < 1.0)
                    midiMed = midi;
            }
            midi = midiMed;
            hz = clampd(p.detune,400,480) * std::pow(2.0, (midi - 69) / 12.0);
            voiced = true; unvoicedTime = 0;
            detHz = hz; detMidi = (int)std::round(midi);
            devCents = (midi - std::round(midi)) * 100.0;
            lastMidi = midi;
            if (slowMidi < 0) slowMidi = midi;
            double aSlow = 1.0 - std::exp(-hopSec / 0.15); // centro del vibrato
            slowMidi += (midi - slowMidi) * aSlow;
            double period = sr / hz;
            double aPer = 1.0 - std::exp(-hopSec / 0.02);
            periodSmooth += (period - periodSmooth) * aPer;
            // Periodo instantáneo para el espaciado de síntesis PSOLA: si se
            // usa el periodo suavizado, el vibrato se invierte parcialmente
            // en la salida (medido: 50 cents pp con Retune 0). TC 4 ms.
            double aInst = 1.0 - std::exp(-hopSec / 0.004);
            periodInst += (period - periodInst) * aInst;
            int pc = ((detMidi % 12) + 12) % 12;
            pcHist[(size_t)pc] += 1.0; hzSum += hz; ++hzCount;

            // Nota destino: la más cercana EN LA ESCALA ACTUAL (Key/Scale se
            // leen en cada hop: cambiar mayor<->menor cambia el destino al
            // instante). Histéresis pequeña anti-flutter en el punto medio.
            // Si la nota destino ya no está en la escala (cambio Mayor->Menor
            // o Remove), se suelta la histéresis al instante.
            if (targetNote >= 0) {
                int tpc = ((targetNote % 12) + 12) % 12;
                if (p.noteState[(size_t)tpc] == 2 || !scaleContains(tpc - p.key, p.scale))
                    targetNote = -1;
            }
            double bestMidi = std::round(midi), bestDist = 1e9; bool exempt = false;
            for (int m = (int)std::floor(midi) - 4; m <= (int)std::ceil(midi) + 4; ++m) {
                int mpc = ((m % 12) + 12) % 12;
                if (p.noteState[(size_t)mpc] == 2) continue;              // Remove
                if (!scaleContains(mpc - p.key, p.scale)) continue;
                // Histéresis: Modern 50 cents anti-flutter; Classic 10
                // cents: el cambio de nota es el escalón seco clásico.
                double hyst = 0.05 * (1.0 - classicMix) + 0.01 * classicMix;
                double dist = std::abs(m - midi) - (m == targetNote ? hyst : 0.0);
                if (dist < bestDist - 1e-9) {
                    bestDist = dist; bestMidi = m;
                    exempt = p.noteState[(size_t)mpc] == 1;               // Bypass nota
                }
            }
            if ((int)bestMidi == targetNote) noteDur += hopSec;
            else { targetNote = (int)bestMidi; noteDur = 0; }
            // Desviación: instantánea vs centro lento (Natural Vibrato)
            double devInst = (midi - bestMidi) * 100.0;
            double devSlow = (slowMidi - bestMidi) * 100.0;
            // Modern: desviación expresiva (vibrato preservado + Flex).
            // Classic: desviación instantánea cruda, cuantización dura
            // (Flex/Humanize/Vibrato no aplican: interfaz los atenúa).
            double devModern = devInst;
            {
                double vib = clampd(p.naturalVibrato, -100, 100) / 100.0;
                if (vib > 0) devModern = devInst * (1 - vib) + devSlow * vib;
                double flex = clampd(p.flexTune, 0, 100) * 0.5;           // 0..50 cents
                if (flex > 0 && std::abs(devModern) < flex)
                    devModern *= std::abs(devModern) / flex;
            }
            double dev = devModern * (1.0 - classicMix) + devInst * classicMix;
            double cents = exempt ? 0.0 : -dev;
            cents *= clampd(p.amount, 0, 100) / 100.0;
            cents += p.transpose * 100.0 * (1.0 - classicMix); // Classic: sin Transpose
            targetCents = cents;
        } else {
            unvoicedTime += hopSec;
            if (unvoicedTime > 0.06) { // 60 ms de gracia: consonantes no cortan
                voiced = false; detMidi = -1; detHz = 0;
                // La corrección decae despacio a solo-transpose (sin salto a 0)
                double a = 1.0 - std::exp(-hopSec / 0.12);
                targetCents += (p.transpose * 100.0 * (1.0 - classicMix) - targetCents) * a;
                noteDur = 0;
            }
        }
        updateMarks();
    }

    void updateMarks() {
        double P = clampd(periodSmooth, sr / 2000.0, sr / 28.0);
        double limit = (double)count - P * 0.6 - 8;
        if (marks.empty()) {
            double start = std::max(0.0, (double)count - delaySamples - P);
            marks.push_back(refineMark(start, P));
        }
        while (marks.back() + P < limit) {
            double expected = marks.back() + P;
            marks.push_back(refineMark(expected, P));
        }
        // Limpia marcas viejas (conserva margen para granos en curso)
        double oldest = (double)count - delaySamples - 4 * P - 1024;
        while (marks.size() > 4 && marks.front() < oldest) marks.pop_front();
    }
    double refineMark(double expected, double P) {
        // Marca en el pico glotal: máximo de la señal LP cerca de lo esperado,
        // prefiriendo el pico local cercano (coherencia de fase entre granos)
        int64_t lo = (int64_t)std::max(0.0, expected - P * 0.30);
        int64_t hi = (int64_t)std::min<double>((double)count - 2, expected + P * 0.30);
        if (hi <= lo) return expected;
        float best = -1e30f; int64_t bestPos = (int64_t)expected;
        for (int64_t i = lo; i <= hi; ++i) {
            float v = ringLP[(size_t)(i & (kRing - 1))];
            if (v > best) { best = v; bestPos = i; }
        }
        // Pico local >=85% del máximo, el más cercano a lo esperado
        int64_t chosen = bestPos; double chosenDist = 1e30;
        for (int64_t i = lo + 1; i < hi; ++i) {
            float v = ringLP[(size_t)(i & (kRing - 1))];
            float vp = ringLP[(size_t)((i - 1) & (kRing - 1))];
            float vn = ringLP[(size_t)((i + 1) & (kRing - 1))];
            if (v >= vp && v >= vn && v > 0.85f * best) {
                double dist = std::abs((double)i - expected);
                if (dist < chosenDist) { chosenDist = dist; chosen = i; }
            }
        }
        return (double)chosen;
    }

    void renderSynthesis(int64_t outIdx, const Params& p, bool harmony) {
        double& nextSynthRef = harmony ? nextSynthH : nextSynth;
        std::vector<float>& oL = harmony ? hola : ola;
        std::vector<float>& oR = harmony ? holaR : olaR;
        std::vector<float>& oN = harmony ? holaNorm : olaNorm;
        double P = clampd(periodInst, sr / 2000.0, sr / 28.0);
        if (nextSynthRef < 0 || nextSynthRef < outIdx - 2 * P)
            nextSynthRef = (double)outIdx - P;
        double cents = currentCents + (harmony
            ? (p.doublerOn ? 7.0 : p.harmonyInterval * 100.0) : 0.0);
        double ratio = std::pow(2.0, cents / 1200.0);
        // Knob Formant solo en Modern; en Classic manda el seguimiento.
        double formantRate = std::pow(2.0, clampd((p.formant - 100.0) / 100.0, -1, 1)
                                            * 0.5 * (1.0 - classicMix));
        // Toque clásico: el formante sigue parcialmente a la corrección
        // (sube al corregir hacia arriba, baja hacia abajo), como el
        // autotune clásico. En Modern el formante es neutro salvo knob.
        if (!harmony && classicMix > 0.001)
            formantRate *= std::pow(clampd(ratio, 0.5, 2.0), 0.35 * classicMix);
        // Renderiza granos cuyo centro cae hasta outIdx + P (cobertura total
        // de la muestra que se finaliza) y cuya lectura ya está disponible.
        while (nextSynthRef <= outIdx + P) {
            double s = nextSynthRef;
            double spacing = P / clampd(ratio, 0.25, 4.0);
            nextSynthRef += std::max(8.0, spacing);
            if (marks.empty()) continue;
            // Marca de análisis más cercana al centro de síntesis
            double mark = marks.front(); double bestD = 1e30;
            for (double m : marks) {
                double dd = std::abs(m - s);
                if (dd < bestD) { bestD = dd; mark = m; }
                if (m > s + P) break;
            }
            double supportScale = clampd(1.0 / clampd(ratio, 0.25, 4.0), 1.0, 1.6);
            double halfBack = P * supportScale;
            double halfFwd = 0.5 * P * supportScale;
            double frac = s - std::floor(s);
            int k0 = (int)std::ceil(-halfBack), k1 = (int)std::floor(halfFwd);
            for (int k = k0; k <= k1; ++k) {
                int64_t oi64 = (int64_t)std::floor(s) + k;
                if (oi64 < outIdx || oi64 >= outIdx + kOla / 2) continue;
                double d = k - frac; // distancia al centro del grano
                // Hann asimétrica: llega a 0 en ambos bordes (si no, chasquido)
                double w = d < 0 ? 0.5 + 0.5 * std::cos(M_PI * d / halfBack)
                                 : 0.5 + 0.5 * std::cos(M_PI * d / halfFwd);
                if (w <= 0.0001) continue;
                double readPos = mark + d * formantRate;
                if (readPos < 0 || readPos > count - 3) continue;
                size_t oi = (size_t)(oi64 & (kOla - 1));
                oL[oi] += (float)(w * readRing(ring, readPos));
                oR[oi] += (float)(w * readRing(ringR, readPos));
                oN[oi] += (float)w;
            }
        }
    }
};

} // namespace epmo2
