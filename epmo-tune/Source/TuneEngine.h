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
    float empaste = 25;       // 0..100 difusión/glue sutil (maestro)
    // Empaste avanzado (14 dic noche, orden de Jorge): difusión, ancho
    // estéreo y cola controlables por separado. Defectos = sonido v2
    // exacto (difusión 50 -> coeficientes allpass 0.35/0.30 de la v2,
    // ancho 50 -> cruce 0.22*empaste, cola 0 = sin cola añadida).
    float empasteDiffusion = 50; // 0..100 densidad de difusión allpass
    float empasteWidth = 50;     // 0..100 cruce estéreo (0=mono pegado)
    float empasteTail = 0;       // 0..100 cola de difusión con realimentación
    // Coros dentro del autotune: dúo/trío/coro generados desde la voz
    // principal (PSOLA por voz, desafinación/retardo/formante/paneo).
    int   choirMode = 0;      // 0 Off 1 Duo(1 voz) 2 Trio(2) 3 Coro(6)
    float choirMix = 35;      // % nivel del coro frente a la principal
    float choirDetune = 9;    // cents de dispersión entre voces 0..50
    float choirDelay = 14;    // ms de dispersión temporal 0..40
    float choirWidth = 70;    // % apertura estéreo del coro 0..100
    float choirFormant = 35;  // 0..100 variación de formante por voz
    float choirTune = 100;    // % cuánto sigue el coro la corrección
    // Armonías que siguen Key/Scale (voicings diatónicos) + naturalize.
    int   harmonyVoicing = 0; // 0 Libre 1 Tercera 2 Quinta 3 Octava
                              // 4 Tercera+Quinta 5 Acorde 6 Abierta(4v)
    float harmonyNaturalize = 35; // 0..100 micro-variación por voz
    // Apoyos vocales (antes Doubler): doble / apoyo / ad-lib respuesta.
    int   supportMode = 0;    // 0 Doble 1 Apoyo 2 Ad-Lib respuesta
    float supportDelay = 0;   // ms extra 0..120 (el modo suma el suyo)
    float supportDetune = 7;  // cents -25..25
    float supportPan = 0;     // -100..100
    // Natural en dos comportamientos (lección Topline, nombres EPMO):
    float naturalEmotion = 0; // cents 0..50 zona muerta expresiva central
    float naturalSlide = 0;   // % 0..100 protección de slides/scoops
    int   detectorMode = 0;   // 0 Hibrido (YIN+IA) 1 YIN 2 IA
    // Selector ligero de tipo de ejecución (orden de Jorge 14 dic noche):
    // dentro del propio sistema, sin convertir el autotune en DAW.
    int   executionMode = 0;  // 0 Voz 1 Instrumento 2 Oído
    float breathGuard = 70;   // 0..100 respiración/consonantes sin afinar
    float silenceGuard = 50;  // 0..100 guardián de silencio (fondo limpio)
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

#include "AiPitch.h"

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
        for (auto& v : voices) v.prepare();
        empDiffSmooth = 50; empWidthSmooth = 50; empTailSmooth = 0;
        tailLpL = tailLpR = 0;
        count = 0; hopCounter = 0; classicMix = 0; classicInit = false;
        marks.clear(); nextSynth = -1;
        voiced = false; voicedMix = 0; currentCents = 0; targetCents = 0;
        breathState = false; breathScore = 0;
        inRmsSmooth = 0; guardGain = 1; guardQuietTime = 0;
        periodSmooth = sr / 220.0; lastMidi = -1; slowMidi = -1; targetNote = -1;
        targetCenterAge = 1e9;
        prevMidiForVel = -1; midiVelSmooth = 0;
        noteDur = 0; unvoicedTime = 1; detHz = 0; detMidi = -1; devCents = 0; corrCents = 0;
        inPeak = 0; levelGain = 1; rmsIn = 0; rmsWet = 0;
        hpDetect.reset(); lpDetect.reset(); lpMark.reset();
        hpDetect.highpass(sr, 55, 0.707);
        lpDetect.lowpass(sr, 1500, 0.707);
        lpMark.lowpass(sr, 800, 0.707);
        for (auto& f : throatF) f.reset();
        decimPhase = 0; decimHist.assign(64, 0.0f); decimPos = 0;
        decimHistRaw.assign(64, 0.0f);
        buildDecimFir();
        decimBuf.assign(8192, 0.0f); decimBufRaw.assign(8192, 0.0f);
        decimCount = 0;
        for (auto& a : allpass) a.reset();
        for (auto& a : tailAllpass) a.reset();
        pcHist.fill(0); hzSum = 0; hzCount = 0;
        zHist.fill(-1); zHistPos = 0; pitchVelCentsSec = 0;
    }
    int latencySamples() const { return delaySamples; }
    double detectedHz() const { return detHz; }
    int detectedMidi() const { return detMidi; }
    double deviationCents() const { return devCents; }
    double correctionCents() const { return corrCents; }
    int targetMidi() const { return targetNote; }
    float inputPeak() const { return inPeak; }
    bool isVoiced() const { return voiced; }
    bool breathOrConsonant() const { return breathState; }
    double silenceGuardGain() const { return guardGain; }
    double inputRmsDb() const {
        return 10.0 * std::log10(std::max(inRmsSmooth, 1e-18));
    }
    // Dirección de la voz: velocidad estimada del tono (cents/s, + sube).
    double pitchVelocityCentsSec() const { return pitchVelCentsSec; }
    double yinMidi() const { return yinMidiEst; }
    double yinCmnd() const { return yinCmndEst; }
    double aiConfidence() const { return aiConf; }
    double aiVoicing() const { return aiVoice; }
    double aiMidi() const { return aiMidiEst; }
    bool aiRescued() const { return aiUsed; }
    const std::array<double,12>& pitchClassHistogram() const { return pcHist; }
    double meanHz() const { return hzCount > 10 ? hzSum / (double)hzCount : 0; }
    // Aprendizaje local (sin servidor): registro + histograma tonal del
    // cantante, persistente en el estado del plugin, borrable.
    long learnedCount() const { return hzCount; }
    double learnedHzSum() const { return hzSum; }
    void restoreLearn(const std::array<double,12>& hist, double sum, long n) {
        pcHist = hist; hzSum = sum; hzCount = n;
    }
    void resetLearn() { pcHist.fill(0); hzSum = 0; hzCount = 0; }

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
            // Camino de detección YIN: HP+LP y diezmado x2. La IA tiene
            // su propio diezmado desde el mono SIN filtrar: el modelo se
            // entrenó con el espectro completo (bins hasta 6 kHz) y el
            // LP de 1,5 kHz del camino YIN le borraba los armónicos que
            // distinguen fundamental, octava y registro grave.
            float det = lpDetect.process(hpDetect.process(mono));
            pushDecimator(det, decimHist, decimBuf);
            pushDecimator(mono, decimHistRaw, decimBufRaw);
            ++decimPos;
            if ((decimPhase++ & 1) == 0) ++decimCount;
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
                // Suavizado de transición entre notas: además de la
                // exponencial de Retune, límite de pendiente en cents/s
                // para que ni Retune 0 produzca un escalón de muestra
                // (chasquido). Classic conserva su escalón musical, pero
                // acotado: 100 cents en ~4 ms, no en una muestra.
                double delta = (targetCents - currentCents) * coeff;
                double maxDelta = (9000.0 + 16000.0 * classicMix) / sr;
                currentCents += clampd(delta, -maxDelta, maxDelta);
                corrCents = currentCents;
                // Crossfade voz/no-voz asimétrico: entra en 8 ms (sin
                // chasquido), sale en 3 ms si es respiración/consonante
                // (no afinar lo que no es tono), 6 ms en pausa normal.
                double vTarget = voiced ? 1.0 : 0.0;
                double vTc = voiced ? 0.008 : (breathState ? 0.003 : 0.006);
                double vCoeff = 1.0 - std::exp(-1.0 / (vTc * sr));
                voicedMix += (vTarget - voicedMix) * vCoeff;

                renderSynthesis(outIdx, p, false);
                // Voces generadas (armonías/coro/apoyo): se configuran
                // por muestra para seguir Key/Scale y la nota destino
                // en vivo; cada voz PSOLA con su ganancia suavizada.
                VoiceCfg cfg[kVoices];
                buildVoiceCfgs(p, cfg);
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
                {
                    float vL = 0, vR = 0;
                    renderVoices(outIdx, p, cfg, vL, vR);
                    wetL += vL; wetR += vR;
                }
                if (throatOn) { wetL = throatF[0].process(wetL); wetR = throatF[1].process(wetR); }
                // Empaste avanzado: difusión allpass (coherente en fase,
                // magnitud plana) + cruce estéreo + cola de difusión con
                // realimentación amortiguada. Es el "delay/reverb" que
                // percibe el oído: pega la voz sin ensuciar. Los tres
                // controles se suavizan (sin chasquidos al moverlos) y
                // cero entrada = cero salida exacto en todo el proceso.
                {
                    double aSm = 1.0 - std::exp(-1.0 / (0.02 * sr));
                    empDiffSmooth += (clampd(p.empasteDiffusion,0,100) - empDiffSmooth) * aSm;
                    empWidthSmooth += (clampd(p.empasteWidth,0,100) - empWidthSmooth) * aSm;
                    empTailSmooth += (clampd(p.empasteTail,0,100) - empTailSmooth) * aSm;
                    if (emp > 0.001) {
                        // Difusión 50 = coeficientes v2 (0.35/0.30) exactos
                        allpass[0].coeff = allpass[2].coeff =
                            (float)(0.10 + 0.005 * empDiffSmooth);
                        allpass[1].coeff = allpass[3].coeff =
                            (float)(0.05 + 0.005 * empDiffSmooth);
                        float dL = allpass[0].process(allpass[1].process(wetL));
                        float dR = allpass[2].process(allpass[3].process(wetR));
                        // Ancho 50 = cruce v2 (0.22*emp); 0 = pegado mono,
                        // 100 = apertura doble.
                        double g = emp * 0.22 * (empWidthSmooth / 50.0);
                        float outL2 = (float)(wetL + g * dR);
                        float outR2 = (float)(wetR + g * dL);
                        // Cola: red de difusión con realimentación y
                        // amortiguación paso bajo (decae en ~0.3 s, no se
                        // dispara: ganancia de lazo <= 0.86 < 1 y el
                        // paso bajo solo quita energía). Alimentada por
                        // la señal difundida cruzada: cola estéreo viva.
                        double tailAmt = empTailSmooth / 100.0;
                        if (tailAmt > 0.001) {
                            double fb = 0.86 * tailAmt;
                            double lpA = 1.0 - std::exp(-2 * M_PI * 4200.0 / sr);
                            float tInL = (float)(dR + fb * tailLpL);
                            float tInR = (float)(dL + fb * tailLpR);
                            float tL = tailAllpass[0].process(tailAllpass[1].process(tInL));
                            float tR = tailAllpass[2].process(tailAllpass[3].process(tInR));
                            tailLpL += lpA * (tL - tailLpL);
                            tailLpR += lpA * (tR - tailLpR);
                            double tg = emp * tailAmt * 0.38;
                            outL2 = (float)(outL2 + tg * tL);
                            outR2 = (float)(outR2 + tg * tR);
                        } else {
                            tailLpL *= 0.999; tailLpR *= 0.999;
                        }
                        wetL = outL2; wetR = outR2;
                    }
                }
            }
            float outL = (float)((1 - mix) * dryL + mix * wetL);
            float outR = (float)((1 - mix) * dryR + mix * wetR);
            // Selector de ejecución: Instrumento = fiel, sin corrección
            // (el afinador analiza; el sonido no se toca). Oído = guía
            // suave al 25 % para entrenar sin depender del autotune.
            if (p.executionMode == 1) { outL = dryL; outR = dryR; }
            else if (p.executionMode == 2) {
                outL = (float)(dryL * 0.75 + outL * 0.25);
                outR = (float)(dryR * 0.75 + outR * 0.25);
            }
            // Guardián de silencio: si la entrada lleva >250 ms bajo el
            // umbral y sin voz, el fondo se funde a cero EXACTO (sin
            // siseo ni cola eterna); al volver señal, abre en 5 ms.
            // Umbral: silenceGuard 50 = -58 dBFS, 100 = -38, 0 = off.
            // RMS verdadero (EMA de x^2), no valor absoluto medio.
            {
                double aR = 1.0 - std::exp(-1.0 / (0.01 * sr));
                inRmsSmooth += ((double)mono * mono - inRmsSmooth) * aR;
                double guard = clampd(p.silenceGuard, 0, 100);
                double threshDb = -78.0 + guard * 0.40;
                bool quiet = guard > 0 && !voiced
                    && inputRmsDb() < threshDb;
                guardQuietTime = quiet ? guardQuietTime + 1.0 / sr : 0.0;
                double gTarget = (quiet && guardQuietTime > 0.25) ? 0.0 : 1.0;
                double gTc = gTarget < guardGain ? 0.030 : 0.005;
                guardGain += (gTarget - guardGain)
                    * (1.0 - std::exp(-1.0 / (gTc * sr)));
                if (gTarget == 0.0 && guardGain < 1e-4) guardGain = 0.0;
                outL = (float)(outL * guardGain);
                outR = (float)(outR * guardGain);
            }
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
    std::vector<float> ring, ringR, ringLP, ola, olaR, olaNorm;
    Biquad hpDetect, lpDetect, lpMark;
    std::array<Biquad,2> throatF;
    // Diezmador x2 FIR
    std::array<float,33> decimFir{}; std::vector<float> decimHist, decimHistRaw;
    int decimPos = 0, decimPhase = 0;
    std::vector<float> decimBuf, decimBufRaw; int64_t decimCount = 0;
    // Estado de detección / trayectoria
    bool voiced = false; double voicedMix = 0;
    bool breathState = false; double breathScore = 0;
    double inRmsSmooth = 0, guardGain = 1, guardQuietTime = 0;
    double classicMix = 0; bool classicInit = false; // 0 Modern, 1 Classic
    double detHz = 0, devCents = 0, corrCents = 0;
    double aiConf = 0, aiVoice = 0, aiMidiEst = -1; bool aiUsed = false;
    double yinMidiEst = -1, yinCmndEst = 1;
    int detMidi = -1, targetNote = -1;
    double targetCenterAge = 1e9; // s desde que la destino se cantó centrada
    double lastMidi = -1, slowMidi = -1, periodSmooth = 218, periodInst = 218;
    double prevMidiForVel = -1, midiVelSmooth = 0;
    double currentCents = 0, targetCents = 0, noteDur = 0, unvoicedTime = 1;
    std::array<double,8> zHist{}; int zHistPos = 0;
    double pitchVelCentsSec = 0;
    float inPeak = 0; double rmsIn = 0, rmsWet = 0, levelGain = 1;
    std::array<double,12> pcHist{}; double hzSum = 0; long hzCount = 0;
    std::deque<double> marks;
    double nextSynth = -1;
    double empDiffSmooth = 50, empWidthSmooth = 50, empTailSmooth = 0;
    double tailLpL = 0, tailLpR = 0;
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
    std::array<Allpass,4> tailAllpass;
    // Voces generadas: 0-3 armonías, 4-9 coro, 10 apoyo. Cada una con
    // su OLA PSOLA, línea de retardo estéreo (dispersión temporal y
    // ad-lib respuesta hasta ~340 ms a 48 kHz) y ganancia suavizada
    // (encender/apagar voces no chasquea).
    static constexpr int kVoices = 11;
    struct Voice {
        std::vector<float> oL, oR, oN, dlyL, dlyR;
        double nextSynth = -1, gainSmooth = 0;
        int64_t dlyPos = 0;
        void prepare() {
            oL.assign(kOla, 0.0f); oR.assign(kOla, 0.0f); oN.assign(kOla, 0.0f);
            dlyL.assign(kRing, 0.0f); dlyR.assign(kRing, 0.0f);
            nextSynth = -1; gainSmooth = 0; dlyPos = 0;
        }
    };
    std::array<Voice, kVoices> voices;
    struct VoiceCfg {
        bool active = false;
        double cents = 0;        // desplazamiento total frente a la entrada
        double formantMul = 1;   // multiplicador de formante de la voz
        double gain = 0;         // nivel lineal (antes de voicedMix)
        double pan = 0;          // -1..1
        double delayMs = 0;      // retardo propio de la voz
    };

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
        // Cola del empaste: difusión más larga (3-9 ms) que la principal
        tailAllpass[0].init((int)std::round(sr * 0.0031), 0.50f);
        tailAllpass[1].init((int)std::round(sr * 0.0053), 0.45f);
        tailAllpass[2].init((int)std::round(sr * 0.0041), 0.50f);
        tailAllpass[3].init((int)std::round(sr * 0.0089), 0.45f);
    }
    // Escribe la muestra en el historial y, en fase par, la salida
    // diezmada. El avance de decimPos/decimPhase/decimCount lo hace
    // process() una sola vez para los dos caminos (YIN filtrado e IA
    // sin filtrar comparten reloj de diezmado).
    void pushDecimator(float x, std::vector<float>& hist, std::vector<float>& buf) {
        hist[(size_t)(decimPos & 63)] = x;
        if ((decimPhase & 1) == 0) {
            double acc = 0;
            for (int i = 0; i < 33; ++i)
                acc += decimFir[(size_t)i] * hist[(size_t)((decimPos - i) & 63)];
            buf[(size_t)(decimCount & 8191)] = (float)acc;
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
        yinCmndEst = cmnd;
        yinMidiEst = ok && hz > 0
            ? 69.0 + 12.0 * std::log2(hz / clampd(p.detune, 400, 480)) : -1;
        // ---- Motor IA propio (nativo, pesos embebidos) ----
        // Híbrido (medido en DETECCION-TONOS-NOTAS-DIRECCION.md): YIN
        // manda en precisión; la IA supervisa octava y voicing y solo
        // sustituye a YIN si YIN no da candidato. Sustituir a un YIN
        // válido pero "débil" empeoró el banco (la ventana IA va más
        // retrasada: centro ~23 ms frente a ~18 ms de YIN).
        aiUsed = false;
        if (p.detectorMode != 1 && decimCount >= 1024) {
            static thread_local std::array<float, 1024> win;
            int64_t st = decimCount - 1024;
            for (int j = 0; j < 1024; ++j)
                win[(size_t)j] = decimBufRaw[(size_t)((st + j) & 8191)];
            epmo2::AiPitchResult ai = epmo2::aiPitchInfer(win.data(), sr / 2.0);
            aiConf = ai.confidence; aiVoice = ai.voicing; aiMidiEst = ai.midi;
            double ref = clampd(p.detune, 400, 480);
            double aiHz = ref * std::pow(2.0, (ai.midi - 69) / 12.0);
            bool aiInRange = ai.valid
                         && aiHz >= ranges[it][0] * 0.9 && aiHz <= ranges[it][1] * 1.1;
            if (p.detectorMode == 2) {           // IA manda
                if (aiInRange && ai.voicing > 0.60 && ai.confidence > 0.35) {
                    hz = aiHz; cmnd = 0.10; ok = true; aiUsed = true;
                } else ok = false;
            } else if (!ok && aiInRange && ai.voicing > 0.60
                       && ai.confidence > 0.45) { // rescate sin candidato YIN
                hz = aiHz; cmnd = 0.15; ok = true; aiUsed = true;
            }
        } else { aiConf = 0; aiVoice = 0; }
        // Respiración/consonantes: ruido sin tono (cruces por cero altos
        // + energía aguda dominante) no se afina. Se mide sobre el seco
        // sin filtrar; una vocal tiene ZCR ~0,01-0,04 y poca energía de
        // diferencia, una /s/ o respiración ZCR >0,15 y diferencia alta.
        // Solo manda si además el tono es débil (CMND alto o IA sin voz):
        // una vocal brillante con tono claro nunca se marca respiración.
        {
            double zcr = 0, eX = 0, eD = 0; int m = 0;
            int64_t end = count, start = std::max<int64_t>(0, end - 1024);
            float prev = 0;
            for (int64_t k = start; k < end; ++k) {
                float x = ring[(size_t)(k & (kRing - 1))];
                if (m > 0) {
                    if ((x >= 0) != (prev >= 0)) zcr += 1.0;
                    double d = (double)x - prev; eD += d * d;
                }
                eX += (double)x * x; prev = x; ++m;
            }
            double zcrRate = m > 1 ? zcr / (m - 1) : 0;
            double hfRatio = eX > 1e-12 ? eD / eX : 0;
            double guardAmt = clampd(p.breathGuard, 0, 100) / 100.0;
            double zcrThresh = 0.28 - 0.16 * guardAmt;   // 70 -> 0,168
            double hfThresh = 1.10 - 0.70 * guardAmt;    // 70 -> 0,61
            bool toneWeak = !ok || cmnd > 0.25
                || (p.detectorMode != 1 && aiVoice < 0.50);
            breathScore = clampd((zcrRate / std::max(zcrThresh, 1e-6)
                                + hfRatio / std::max(hfThresh, 1e-6)) * 0.5, 0, 2);
            breathState = guardAmt > 0 && rms > rmsGate && toneWeak
                && zcrRate > zcrThresh && hfRatio > hfThresh;
        }
        // ---- Trayectoria: octava confirmada + dirección de la voz ----
        // Sin mediana causal de 3 hops: retrasaba todo ~1 hop y era la
        // mayor fuente de error medido. En su lugar:
        //  1) Guarda de octava SOLO si la IA confirma la nota corregida
        //     (la guarda ciega perpetuaba el error: octavas held-out
        //     3,35 % -> 0,17 %). En modo YIN puro no se voltea: sin IA
        //     no hay forma causal de distinguir error de salto real.
        //  2) Predicción de dirección: la ventana de detección termina
        //     ahora pero su centro va ~6 ms por detrás de la muestra de
        //     salida (latencia 12 ms); se extrapola la trayectoria
        //     z + 0,20*clamp(z - z[-3 hops]) hacia donde va la voz.
        //     En modo IA la ventana es más larga: 0,30 sobre 6 hops.
        double z = ok && hz > 0
            ? 69.0 + 12.0 * std::log2(hz / clampd(p.detune, 400, 480)) : -1;
        // Octava absoluta: si YIN e IA discrepan exactamente una octava
        // y la IA está segura, manda la IA (fundamental débil sostenido:
        // YIN se queda en la octava y la guarda por salto no lo ve).
        if (p.detectorMode == 0 && z > 0 && aiVoice > 0.50 && aiConf > 0.45
            && std::abs(std::abs(aiMidiEst - z) - 12.0) < 1.0) {
            z = aiMidiEst; aiUsed = true;
        }
        if (z > 0 && lastMidi > 0 && p.detectorMode != 1) {
            double diff = z - lastMidi, flipped = z;
            if (std::abs(diff - 12) < 0.5) flipped = z - 12;
            else if (std::abs(diff + 12) < 0.5) flipped = z + 12;
            if (flipped != z && aiVoice > 0.50
                && std::abs(aiMidiEst - flipped) < 1.0)
                z = flipped;
        }
        int extrapD = p.detectorMode == 2 ? 6 : 3;
        double extrapK = p.detectorMode == 2 ? 0.30 : 0.20;
        double zOld = zHist[(size_t)((zHistPos - extrapD) & 7)];
        double midi = z;
        if (z > 0 && zOld > 0) {
            double dv = clampd(z - zOld, -1.0, 1.0);
            midi = z + extrapK * dv;
            pitchVelCentsSec = dv * 100.0 / (extrapD * hopSec);
        } else pitchVelCentsSec = 0;
        zHist[(size_t)(zHistPos & 7)] = z; ++zHistPos;
        // La predicción de dirección ayuda a Modern a seguir la voz, pero
        // en Classic adelanta la fase del vibrato y deja residual medido
        // (51,8 cents pp frente a <35 exigido): Classic corrige sobre la
        // nota detectada sin extrapolar, conservando su escalón duro.
        double midiCorr = z > 0 ? z + (midi - z) * (1.0 - classicMix) : midi;
        // Voicing combinado (híbrido): YIN periódico Y (IA oye voz o
        // YIN es clarísimo). YIN puro: histéresis CMND clásica.
        bool nowVoiced;
        if (p.detectorMode == 2)
            // breathScore<1: sin YIN que confirme periodicidad, el ruido
            // de respiración no se afina aunque la IA dude (medido:
            // ruido blanco voiced 82/375 -> ver test de detección).
            nowVoiced = ok && rms > rmsGate && aiVoice > 0.60
                && aiConf > 0.35 && !breathState && breathScore < 1.0;
        else if (p.detectorMode == 0)
            nowVoiced = ok && rms > rmsGate && cmnd < 0.42
                && (aiVoice > 0.35 || cmnd < 0.15) && !breathState;
        else
            nowVoiced = ok && rms > rmsGate
                && cmnd < (voiced ? 0.42 : 0.30) && !breathState;
        if (nowVoiced) {
            hz = clampd(p.detune,400,480) * std::pow(2.0, (midi - 69) / 12.0);
            voiced = true; unvoicedTime = 0;
            detHz = hz; detMidi = (int)std::round(midi);
            devCents = (midi - std::round(midi)) * 100.0;
            lastMidi = midi;
            if (slowMidi < 0) slowMidi = midi;
            double aSlow = 1.0 - std::exp(-hopSec / 0.15); // centro del vibrato
            slowMidi += (midi - slowMidi) * aSlow;
            // Periodo PSOLA desde midiCorr, la misma estimación que
            // alimenta la corrección: el espaciado de granos P/ratio
            // solo cancela el vibrato si P y ratio se refieren al
            // mismo tono en el mismo instante. En Classic la
            // corrección usa z sin extrapolar; si el periodo usara el
            // midi extrapolado, la diferencia de fase entre ambas
            // trayectorias quedaba como vibrato residual. detHz sigue
            // siendo el midi extrapolado (dirección held-out intacta).
            double periodHz = clampd(p.detune,400,480)
                * std::pow(2.0, (midiCorr - 69) / 12.0);
            double period = sr / periodHz;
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
                if (p.noteState[(size_t)tpc] == 2 || !scaleContains(tpc - p.key, p.scale)) {
                    targetNote = -1; targetCenterAge = 1e9;
                }
            }
            // Selección con histéresis verdadera sobre la incumbente.
            // Causa raíz del residual Classic (47,8 cents pp con vibrato
            // ±50): el desempate anterior exigía ganar por >0,03
            // semitonos al «mejor hasta ahora», pero el bucle ascendente
            // evaluaba primero la nota inferior (G# en el valle del
            // vibrato sobre A), así que la incumbente A tenía que ganar
            // a G# por >3 cents para quedarse y el destino volteaba a
            // G# en cada valle (corrección +43 -> -6 cents unos ms).
            // Ahora la incumbente recibe el bonus y la retadora debe
            // ser claramente más cercana: el cambio ocurre 12 cents
            // (Classic) / 16 cents (Modern) pasado el punto medio
            // (vibrato de ±60 cents sobre la nota ya no voltea; un
            // paso real a la nota vecina sigue siendo inmediato
            // porque la retadora gana por ~100 cents).
            // El bonus solo vale si la incumbente se cantó centrada
            // (<35 cents) en los últimos 250 ms: una nota sostenida
            // exactamente en el punto medio (A# entre A y B) nunca se
            // centra, así que ahí manda el desempate estable a la
            // nota inferior (sesgo de 1,5 cents/semitono) y no queda
            // bloqueada la nota superior por un primer enganche.
            bool incumbentCentered = targetNote >= 0 && targetCenterAge < 0.25;
            double hystBonus = incumbentCentered
                ? 0.32 * (1.0 - classicMix) + 0.24 * classicMix : 0.0;
            double bestMidi = std::round(midiCorr), bestScore = 1e9; bool exempt = false;
            for (int m = (int)std::floor(midiCorr) - 4; m <= (int)std::ceil(midiCorr) + 4; ++m) {
                int mpc = ((m % 12) + 12) % 12;
                if (p.noteState[(size_t)mpc] == 2) continue;              // Remove
                if (!scaleContains(mpc - p.key, p.scale)) continue;
                double score = std::abs(m - midiCorr)
                    - (m == targetNote ? hystBonus : 0.0)
                    + (incumbentCentered ? 0.0 : 0.015 * (m - midiCorr));
                if (score < bestScore - 1e-9) {
                    bestScore = score; bestMidi = m;
                    exempt = p.noteState[(size_t)mpc] == 1;               // Bypass nota
                }
            }
            if ((int)bestMidi == targetNote) noteDur += hopSec;
            else { targetNote = (int)bestMidi; noteDur = 0; }
            if (std::abs(midiCorr - targetNote) <= 0.35) targetCenterAge = 0;
            else targetCenterAge += hopSec;
            // Desviación: instantánea vs centro lento (Natural Vibrato)
            double devInst = (midiCorr - bestMidi) * 100.0;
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
                // Emoción: zona muerta expresiva en cents directos
                // (dentro, casi no corrige; fuera, corrige al centro).
                double emo = clampd(p.naturalEmotion, 0, 50);
                if (emo > 0 && std::abs(devModern) < emo)
                    devModern *= std::abs(devModern) / emo;
                // Deslizamiento: si la voz se mueve rápido (slide/scoop
                // intencional), la corrección se aparta y deja pasar el
                // gesto; al asentarse la nota, afina el centro.
                double slide = clampd(p.naturalSlide, 0, 100) / 100.0;
                if (slide > 0 && prevMidiForVel > 0) {
                    double vel = std::abs(midi - prevMidiForVel) * 100.0
                               / std::max(hopSec, 1e-4); // cents/s
                    midiVelSmooth += (vel - midiVelSmooth)
                        * (1.0 - std::exp(-hopSec / 0.03));
                    double protect = slide
                        * clampd((midiVelSmooth - 150.0) / 600.0, 0, 1) * 0.85;
                    devModern *= (1.0 - protect);
                }
            }
            prevMidiForVel = midi;
            double dev = devModern * (1.0 - classicMix) + devInst * classicMix;
            double cents = exempt ? 0.0 : -dev;
            cents *= clampd(p.amount, 0, 100) / 100.0;
            cents += p.transpose * 100.0 * (1.0 - classicMix); // Classic: sin Transpose
            targetCents = cents;
        } else {
            unvoicedTime += hopSec;
            targetCenterAge += hopSec; // pausa larga: caduca la histéresis
            // 60 ms de gracia en pausa; 15 ms si es respiración/consonante
            // confirmada: soltar la corrección pronto, sin warble.
            if (unvoicedTime > (breathState ? 0.015 : 0.06)) {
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

    // Nota diatónica: sube/baja `steps` notas DE LA ESCALA desde la nota
    // destino (respetando Remove; Bypass no bloquea la armonía). Así la
    // tercera en A Mayor es C# y en A Menor es C, sin tocar nada.
    int diatonicNote(int fromMidi, int steps, const Params& p) const {
        if (steps == 0) return fromMidi;
        int dir = steps > 0 ? 1 : -1, left = std::abs(steps), m = fromMidi;
        for (int guard = 0; guard < 48 && left > 0; ++guard) {
            m += dir;
            int pc = ((m % 12) + 12) % 12;
            if (p.noteState[(size_t)pc] == 2) continue;
            if (scaleContains(pc - p.key, p.scale)) --left;
        }
        return m;
    }
    // Configura las 11 voces generadas para esta muestra.
    void buildVoiceCfgs(const Params& p, VoiceCfg* cfg) const {
        double t = (double)count / sr;
        // --- Armonías (voces 0-3) ---
        if (p.harmonyOn) {
            // Voicings en pasos diatónicos (99 = octava exacta +12)
            static const int voicings[7][4] = {
                {0,0,0,0},        // Libre: manda harmonyInterval
                {2,0,0,0},        // Tercera
                {4,0,0,0},        // Quinta
                {99,0,0,0},       // Octava
                {2,4,0,0},        // Tercera + Quinta
                {2,4,99,0},       // Acorde
                {-4,2,4,99}};     // Abierta: quinta abajo + 3a + 5a + 8va
            static const int vCount[7] = {1,1,1,1,2,3,4};
            int vIdx = (int)clampd(p.harmonyVoicing, 0, 6);
            int nv = vCount[vIdx];
            double nat = clampd(p.harmonyNaturalize, 0, 100) / 100.0;
            static const double natCents[4] = {-9, 7, -4, 11};
            static const double natDelay[4] = {0, 7, 13, 19};
            static const double natForm[4] = {-0.06, 0.05, -0.03, 0.08};
            static const double natPan[4] = {-0.35, 0.35, -0.15, 0.15};
            for (int i = 0; i < nv; ++i) {
                double cents;
                if (vIdx == 0) cents = currentCents + p.harmonyInterval * 100.0;
                else if (targetNote >= 0) {
                    int step = voicings[vIdx][i];
                    int hm = step == 99 ? targetNote + 12
                                        : diatonicNote(targetNote, step, p);
                    cents = currentCents + (hm - targetNote) * 100.0;
                } else cents = currentCents + voicings[vIdx][i] * 200.0;
                // Naturalize/humanize por voz: micro-desafinación fija +
                // deriva lenta distinta por voz (no suena a robot).
                cents += nat * natCents[i]
                       + nat * 4.0 * std::sin(2 * M_PI * (0.31 + 0.17 * i) * t + i * 1.7);
                cfg[i].active = true;
                cfg[i].cents = cents;
                cfg[i].formantMul = std::pow(2.0, nat * natForm[i]);
                cfg[i].gain = p.harmonyMix / 100.0 * 0.75 / std::sqrt((double)nv);
                cfg[i].pan = nv > 1 ? natPan[i] * (0.4 + 0.6 * nat) : 0.0;
                cfg[i].delayMs = nat * natDelay[i];
            }
        }
        // --- Coro dúo/trío/coro (voces 4-9) ---
        {
            static const int choirCount[4] = {0, 1, 2, 6};
            int nc = choirCount[(int)clampd(p.choirMode, 0, 3)];
            double det = clampd(p.choirDetune, 0, 50);
            double dly = clampd(p.choirDelay, 0, 40);
            double wid = clampd(p.choirWidth, 0, 100) / 100.0;
            double frm = clampd(p.choirFormant, 0, 100) / 100.0;
            double tuneFollow = clampd(p.choirTune, 0, 100) / 100.0;
            for (int i = 0; i < nc; ++i) {
                // Dispersión simétrica -1..1 entre voces (dúo: +1)
                double spread = nc == 1 ? 1.0
                    : -1.0 + 2.0 * i / (nc - 1);
                double drift = det * 0.18 *
                    std::sin(2 * M_PI * (0.23 + 0.11 * i) * t + i * 2.3);
                VoiceCfg& c = cfg[4 + i];
                c.active = true;
                c.cents = currentCents * tuneFollow + spread * det + drift;
                c.formantMul = std::pow(2.0, spread * frm * 0.22);
                c.gain = p.choirMix / 100.0 * 0.75 / std::sqrt((double)nc);
                c.pan = spread * wid * 0.85;
                c.delayMs = dly * (0.35 + 0.65 * std::abs(spread))
                          + (i % 3) * dly * 0.12;
            }
        }
        // --- Apoyo vocal (voz 10): doble / apoyo / ad-lib respuesta ---
        if (p.doublerOn) {
            static const double modeDelay[3] = {0, 18, 185};
            static const double modeCents[3] = {0, -16, 5};
            static const double modeGain[3] = {1.0, 0.9, 0.7};
            int m = (int)clampd(p.supportMode, 0, 2);
            VoiceCfg& c = cfg[10];
            c.active = true;
            c.cents = currentCents + clampd(p.supportDetune, -25, 25) + modeCents[m];
            c.formantMul = m == 2 ? std::pow(2.0, 0.07) : 1.0;
            c.gain = p.doublerAmount / 100.0 * 0.75 * modeGain[m];
            c.pan = clampd(p.supportPan, -100, 100) / 100.0;
            c.delayMs = clampd(p.supportDelay, 0, 120) + modeDelay[m];
        }
    }
    void renderVoices(int64_t outIdx, const Params& p, const VoiceCfg* cfg,
                      float& sumL, float& sumR) {
        double gCoeff = 1.0 - std::exp(-1.0 / (0.005 * sr)); // 5 ms
        for (int i = 0; i < kVoices; ++i) {
            Voice& v = voices[(size_t)i];
            double target = cfg[i].active ? cfg[i].gain : 0.0;
            v.gainSmooth += (target - v.gainSmooth) * gCoeff;
            if (!cfg[i].active && v.gainSmooth < 0.0005) {
                // Aun apagada, su línea de retardo avanza con ceros para
                // que un ad-lib no reaparezca al reactivar.
                v.dlyL[(size_t)(v.dlyPos & (kRing - 1))] = 0;
                v.dlyR[(size_t)(v.dlyPos & (kRing - 1))] = 0;
                ++v.dlyPos;
                continue;
            }
            renderGrains(outIdx, v.nextSynth, v.oL, v.oR, v.oN,
                         cfg[i].cents, cfg[i].formantMul, p, false);
            size_t oi = (size_t)(outIdx & (kOla - 1));
            double norm = v.oN[oi];
            float sL = 0, sR = 0;
            if (norm > 0.02) {
                double pan = clampd(cfg[i].pan, -1, 1);
                double gL = std::sqrt(1.0 - pan), gR = std::sqrt(1.0 + pan);
                sL = (float)(v.oL[oi] / std::max(norm, 0.30) * gL);
                sR = (float)(v.oR[oi] / std::max(norm, 0.30) * gR);
            }
            v.oL[oi] = 0; v.oR[oi] = 0; v.oN[oi] = 0;
            // voicedMix entra ANTES del retardo: el ad-lib respuesta
            // (185 ms) debe sonar aunque la voz principal ya calló.
            v.dlyL[(size_t)(v.dlyPos & (kRing - 1))] = (float)(sL * voicedMix);
            v.dlyR[(size_t)(v.dlyPos & (kRing - 1))] = (float)(sR * voicedMix);
            int64_t back = (int64_t)std::round(
                clampd(cfg[i].delayMs, 0, 320) * 0.001 * sr);
            int64_t readPos = v.dlyPos - back;
            float dL = readPos >= 0 ? v.dlyL[(size_t)(readPos & (kRing - 1))] : 0;
            float dR = readPos >= 0 ? v.dlyR[(size_t)(readPos & (kRing - 1))] : 0;
            ++v.dlyPos;
            double g = v.gainSmooth;
            sumL = (float)(sumL + g * dL);
            sumR = (float)(sumR + g * dR);
        }
    }
    void renderSynthesis(int64_t outIdx, const Params& p, bool) {
        renderGrains(outIdx, nextSynth, ola, olaR, olaNorm,
                     currentCents, 1.0, p, true);
    }
    void renderGrains(int64_t outIdx, double& nextSynthRef,
                      std::vector<float>& oL, std::vector<float>& oR,
                      std::vector<float>& oN, double cents,
                      double formantMul, const Params& p, bool isLead) {
        double P = clampd(periodInst, sr / 2000.0, sr / 28.0);
        if (nextSynthRef < 0 || nextSynthRef < outIdx - 2 * P)
            nextSynthRef = (double)outIdx - P;
        double ratio = std::pow(2.0, cents / 1200.0);
        // Knob Formant solo en Modern; en Classic manda el seguimiento.
        double formantRate = std::pow(2.0, clampd((p.formant - 100.0) / 100.0, -1, 1)
                                            * 0.5 * (1.0 - classicMix));
        // Toque clásico: el formante sigue parcialmente a la corrección
        // (sube al corregir hacia arriba, baja hacia abajo), como el
        // autotune clásico. En Modern el formante es neutro salvo knob.
        if (isLead && classicMix > 0.001)
            formantRate *= std::pow(clampd(ratio, 0.5, 2.0), 0.35 * classicMix);
        formantRate *= formantMul;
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
