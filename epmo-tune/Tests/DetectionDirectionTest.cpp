// EPMO TUNE PRO — banco sintético propio de detección de tono/nota/
// dirección (15 dic 2026). Sin JUCE, determinista (semillas fijas).
// Compilar y correr:
//   g++ -O2 -std=c++17 -I Source -o /tmp/detection-test \
//       Tests/DetectionDirectionTest.cpp && /tmp/detection-test
// Definiciones: error = |midi detectado - midi verdadero en t-12 ms|
// (la muestra de salida va retrasada la latencia declarada Recording),
// muestreado por bloque de 128 a 48 kHz tras 0,25 s de asentamiento,
// solo en bloques con voz detectada. Ver
// DETECCION-TONOS-NOTAS-DIRECCION.md para el banco held-out completo.
#include "TuneEngine.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
using namespace std; using namespace epmo2;

static double midiHz(double m) { return 440 * pow(2.0, (m - 69) / 12); }
struct Res {
    vector<double> err; int voiced = 0, oct = 0;
    double maxOut = 0, velMean = 0; int velN = 0;
    double noteSwitchMs = -1;
};
static Res run(function<double(double)> midiAt, double dur, int itype,
               int mode = 0, double fund = 0.42, double harm2 = 0.22,
               double noise = 0.02, unsigned seed = 7, int noteFrom = -1,
               int noteTo = -1, double stepAt = -1) {
    const double sr = 48000; TuneEngine e; e.prepare(sr, false);
    Params p; p.inputType = itype; p.detectorMode = mode; p.scale = 0;
    Res r; double phase = 0; const int B = 128;
    vector<float> L(B), R(B); float* io[2] = {L.data(), R.data()};
    int nb = (int)(dur * sr / B);
    for (int b = 0; b < nb; b++) {
        for (int i = 0; i < B; i++) {
            double t = (b * B + i) / sr; double m = midiAt(t);
            if (m > 0) {
                phase += 2 * M_PI * midiHz(m) / sr;
                seed = seed * 1664525 + 1013904223;
                double nz = ((seed >> 9) % 10000) / 10000.0 - 0.5;
                double v = fund * sin(phase) + harm2 * sin(2 * phase + 0.7)
                         + 0.13 * sin(3 * phase + 1.9) + 0.07 * sin(4 * phase)
                         + noise * nz;
                L[i] = R[i] = (float)v;
            } else L[i] = R[i] = 0;
        }
        e.process(io, 2, B, p);
        for (int i = 0; i < B; i++) r.maxOut = max(r.maxOut, (double)fabs(L[i]));
        double t = (b + 1) * B / sr, mt = midiAt(t - 0.012);
        if (noteTo > 0 && stepAt > 0 && t > stepAt && r.noteSwitchMs < 0
            && e.targetMidi() == noteTo)
            r.noteSwitchMs = (t - stepAt) * 1000.0;
        (void)noteFrom;
        if (mt > 0 && t > 0.25 && e.isVoiced() && e.detectedHz() > 0) {
            double md = 69 + 12 * log2(e.detectedHz() / 440.0);
            double er = fabs(md - mt) * 100;
            r.err.push_back(er); r.voiced++;
            if (fabs(er - 1200) < 100) r.oct++;
            r.velMean += e.pitchVelocityCentsSec(); r.velN++;
        }
    }
    if (r.velN) r.velMean /= r.velN;
    return r;
}
static double med(vector<double> e) {
    if (e.empty()) return 999;
    sort(e.begin(), e.end()); return e[e.size() / 2];
}
static double d50(const vector<double>& e) {
    if (e.empty()) return 0;
    int w = 0; for (double v : e) w += v <= 50;
    return 100.0 * w / e.size();
}

int main() {
    int fails = 0;
    auto check = [&](const char* name, bool ok) {
        cout << (ok ? "  OK    " : "  FALLO ") << name << "\n";
        if (!ok) ++fails;
    };
    auto show = [&](const char* name, const Res& r) {
        printf("%-30s med=%7.2f d50=%6.2f oct=%d/%zu vel=%7.1f c/s\n",
               name, med(r.err), d50(r.err), r.oct, r.err.size(), r.velMean);
    };

    // Registro grave estable (Low Male) y medio
    for (double m : {41.0, 43.0, 45.0, 47.0, 50.0, 53.0}) {
        Res r = run([m](double) { return m; }, 1.2, 2);
        show(("grave midi " + std::to_string((int)m)).c_str(), r);
        check("grave estable d50=100 sin octavas",
              d50(r.err) == 100.0 && r.oct == 0 && med(r.err) < 2.0);
    }
    for (double m : {57.0, 60.0, 64.0, 69.0}) {
        Res r = run([m](double) { return m; }, 1.2, 1);
        show(("medio midi " + std::to_string((int)m)).c_str(), r);
        check("medio estable d50=100 sin octavas",
              d50(r.err) == 100.0 && r.oct == 0 && med(r.err) < 2.0);
    }
    // Fundamental débil (trampa de octava)
    Res rw = run([](double) { return 45.0; }, 1.2, 2, 0, 0.06, 0.40);
    show("grave fundamental debil m45", rw);
    // Antes: d50=0, octavas 357/357. Ahora la IA corrige la octava;
    // queda jitter cuando su confianza cae bajo el umbral.
    check("fundamental debil grave sin octava", rw.oct == 0 && d50(rw.err) > 85.0
          && med(rw.err) < 2.0);
    rw = run([](double) { return 57.0; }, 1.2, 1, 0, 0.06, 0.40);
    show("medio fundamental debil m57", rw);
    check("fundamental debil medio sin octava", rw.oct == 0 && d50(rw.err) == 100.0);

    // Pasos de nota: error y tiempo de cambio de nota destino
    Res rs = run([](double t) { return t < 0.6 ? 60.0 : 65.0; }, 1.4, 1,
                 0, 0.42, 0.22, 0.02, 7, 60, 65, 0.6);
    show("paso 60->65", rs);
    printf("  nota destino 65 a los %.1f ms del paso\n", rs.noteSwitchMs);
    check("paso arriba: nota destino < 60 ms",
          rs.noteSwitchMs > 0 && rs.noteSwitchMs < 60 && d50(rs.err) > 98.0);
    rs = run([](double t) { return t < 0.6 ? 65.0 : 60.0; }, 1.4, 1,
             0, 0.42, 0.22, 0.02, 7, 65, 60, 0.6);
    show("paso 65->60", rs);
    printf("  nota destino 60 a los %.1f ms del paso\n", rs.noteSwitchMs);
    check("paso abajo: nota destino < 60 ms",
          rs.noteSwitchMs > 0 && rs.noteSwitchMs < 60 && d50(rs.err) > 98.0);
    rs = run([](double t) { return t < 0.6 ? 45.0 : 50.0; }, 1.4, 2,
             0, 0.42, 0.22, 0.02, 7, 45, 50, 0.6);
    show("paso grave 45->50", rs);
    check("paso grave d50>98", d50(rs.err) > 98.0 && rs.oct == 0);

    // Glides (dirección): la predicción de trayectoria debe seguirlos
    Res rg = run([](double t) { return 57 + min(6.0, max(0.0, (t - 0.3) * 6)); }, 1.8, 1);
    show("glide +600c/s 57->63", rg);
    check("glide arriba med<2c y velocidad>0", med(rg.err) < 2.0 && rg.velMean > 50);
    rg = run([](double t) { return 63 - min(6.0, max(0.0, (t - 0.3) * 6)); }, 1.8, 1);
    show("glide -600c/s 63->57", rg);
    check("glide abajo med<2c y velocidad<0", med(rg.err) < 2.0 && rg.velMean < -50);
    rg = run([](double t) { return 45 + min(3.0, max(0.0, (t - 0.3) * 3)); }, 1.8, 2);
    show("glide +300c/s grave 45->48", rg);
    check("glide grave med<2c", med(rg.err) < 2.0 && rg.oct == 0);

    // Vibrato
    Res rv = run([](double t) { return 64 + 0.5 * sin(2 * M_PI * 5.5 * t); }, 1.6, 1);
    show("vibrato m64", rv);
    check("vibrato med<3c", med(rv.err) < 3.0 && d50(rv.err) == 100.0);
    rv = run([](double t) { return 47 + 0.5 * sin(2 * M_PI * 5.5 * t); }, 1.6, 2);
    show("vibrato grave m47", rv);
    check("vibrato grave med<4c", med(rv.err) < 4.0 && d50(rv.err) == 100.0);

    // Silencio exacto y latencia declarada intacta
    Res r0 = run([](double) { return -1.0; }, 1.0, 1);
    printf("silencio maxOut=%.6f voiced=%d\n", r0.maxOut, r0.voiced);
    check("silencio exacto cero", r0.maxOut == 0.0 && r0.voiced == 0);
    TuneEngine e; e.prepare(48000, false);
    check("latencia Recording 12 ms", e.latencySamples() == 576);
    e.prepare(48000, true);
    check("latencia HQ 24 ms", e.latencySamples() == 1152);

    // Ruido de respiración: no se afina en ningún modo
    for (int mode : {0, 1, 2}) {
        TuneEngine eng; eng.prepare(48000, false);
        Params p; p.detectorMode = mode; p.scale = 0;
        unsigned seed = 42; int voiced = 0, blocks = 0;
        vector<float> L(128), R(128); float* io[2] = {L.data(), R.data()};
        for (int b = 0; b < 375; b++) {
            for (int i = 0; i < 128; i++) {
                seed = seed * 1664525 + 1013904223;
                double nz = ((seed >> 9) % 10000) / 10000.0 - 0.5;
                L[i] = R[i] = (float)(0.35 * nz);
            }
            eng.process(io, 2, 128, p); blocks++;
            voiced += eng.isVoiced() ? 1 : 0;
        }
        printf("ruido modo=%d voiced=%d/%d\n", mode, voiced, blocks);
        check("ruido sin afinar", voiced == 0);
    }

    cout << (fails ? "TEST FAIL\n" : "TEST OK\n");
    return fails ? 1 : 0;
}
