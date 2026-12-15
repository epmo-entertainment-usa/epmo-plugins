// Pruebas del módulo de afinación de instrumentos (offline, sin JUCE).
// Tonos sintéticos de cuerda: armónicos con caída exponencial,
// inarmonicidad leve y ruido, desafinados a propósito.
#include "../Source/InstrumentTuner.h"
#include <chrono>
#include <iostream>
#include <random>

using namespace epmo2::instrumentos;

static std::vector<float> stringTone(double hz, double sr, double seconds,
                                     double cents, std::mt19937& rng, double noiseDb = -35) {
    double f = hz * std::pow(2.0, cents / 1200.0);
    int n = (int)(sr * seconds);
    std::vector<float> x((size_t)n, 0.0f);
    std::uniform_real_distribution<double> uni(-1, 1);
    double B = 2e-5; // inarmonicidad típica de cuerda
    for (int i = 0; i < n; ++i) {
        double t = i / sr, v = 0;
        double env = std::exp(-t * 1.8) * std::min(1.0, t / 0.004);
        for (int h = 1; h <= 8; ++h) {
            double fh = h * f * std::sqrt(1 + B * h * h);
            if (fh > sr * 0.45) break;
            v += std::sin(2 * M_PI * fh * t + 0.3 * h) / std::pow(h, 1.4);
        }
        double noise = uni(rng) * std::pow(10.0, noiseDb / 20.0);
        x[(size_t)i] = (float)(0.5 * env * v + noise * env);
    }
    return x;
}

int main() {
    const double sr = 48000;
    std::mt19937 rng(12345);
    auto profiles = instrumentProfiles();
    bool ok = true;
    auto check = [&](const char* name, bool cond) {
        std::cout << (cond ? "  OK   " : "  FAIL ") << name << "\n"; ok = ok && cond;
    };
    std::cout << "Perfiles insertados: " << profiles.size() << "\n";

    double worstCents = 0, sumCents = 0; int cases = 0, stringOk = 0, aiAgree = 0, aiCases = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (auto& p : profiles) {
        double pWorst = 0; int pCases = 0, pString = 0;
        // En arpas se prueba una de cada 4 cuerdas (rango completo).
        int step = (int)p.strings.size() > 20 ? 4 : 1;
        for (size_t si = 0; si < p.strings.size(); si += (size_t)step) {
            for (double detune : {-60.0, -25.0, 0.0, 18.0, 45.0}) {
                double targetHz = midiToHz(p.strings[si].midi);
                auto tone = stringTone(targetHz, sr, 0.45, detune, rng);
                int win = 4096;
                while (win < 3.0 * sr / p.minHz() && win < 16384) win <<= 1;
                int start = (int)tone.size() / 3;
                // Cuerda seleccionada: así se afina un arpa (cuerdas a
                // 100 cents; desafinada >50 hacia la vecina, la cuerda
                // automática es ambigua por física, no por el detector).
                auto r = analyzeString(tone.data() + start, win, sr, p, 440.0, (int)si);
                auto rAuto = analyzeString(tone.data() + start, win, sr, p);
                if (rAuto.valid && std::abs(detune) <= 45 &&
                    p.strings[(size_t)rAuto.stringIndex].midi == p.strings[si].midi)
                    ++stringOk, ++pString;
                if (std::abs(detune) <= 45) { ++cases; ++pCases; } // denominador cuerda auto
                if (!r.valid) { std::cout << "  sin deteccion: " << p.name << " " << p.strings[si].label << "\n"; continue; }
                double err = std::abs(r.cents - detune);
                worstCents = std::max(worstCents, err); pWorst = std::max(pWorst, err);
                sumCents += err;
                if (r.aiMidi > 0) { ++aiCases; if (r.aiAgrees) ++aiAgree; }
            }
        }
        std::cout << p.name << ": casos=" << pCases << " cuerda correcta=" << pString
                  << " peor error=" << pWorst << " cents\n";
    }
    auto t1 = std::chrono::steady_clock::now();
    double msPer = std::chrono::duration<double, std::milli>(t1 - t0).count() / cases;
    std::cout << "TOTAL casos=" << cases << " cuerda correcta=" << stringOk
              << " error medio=" << sumCents / cases << " cents peor=" << worstCents
              << " cents | IA vocal de acuerdo " << aiAgree << "/" << aiCases
              << " | analisis " << msPer << " ms/caso\n";
    check("cuerda correcta >= 98 %", stringOk >= 0.98 * cases);
    check("error medio < 5 cents", sumCents / cases < 5.0);
    check("peor error < 25 cents", worstCents < 25.0);

    // Silencio exacto: sin nota inventada.
    {
        std::vector<float> silence(8192, 0.0f);
        auto r = analyzeString(silence.data(), 8192, sr, profiles[0]);
        check("silencio exacto sin deteccion", !r.valid);
    }
    // Guía de tensión: baja -> tensar con % positivo; alta -> aflojar.
    {
        auto flat = stringTone(midiToHz(45), sr, 0.45, -50, rng);
        auto r = analyzeString(flat.data() + 4000, 8192, sr, profiles[0]);
        std::cout << "Guitarra 5a a -50c: cents=" << r.cents << " tension rel="
                  << r.tensionChangePct << " % | " << r.guidance << "\n";
        check("guia tensar con tension positiva", r.valid && r.tensionChangePct > 0);
        auto sharp = stringTone(midiToHz(45), sr, 0.45, 50, rng);
        auto r2 = analyzeString(sharp.data() + 4000, 8192, sr, profiles[0]);
        check("guia aflojar con tension negativa", r2.valid && r2.tensionChangePct < 0);
    }
    // Streaming + latencia declarada por instrumento.
    for (size_t pi : {0u, 1u, 3u}) {
        InstrumentTunerStream stream; stream.prepare(sr, profiles[pi]);
        auto tone = stringTone(midiToHz(profiles[pi].strings[0].midi), sr, 0.6, -20, rng);
        TunerResult out; bool fresh = false;
        for (size_t i = 0; i + 512 <= tone.size(); i += 512)
            fresh = stream.push(tone.data() + i, 512, profiles[pi], 440.0, -1, out) || fresh;
        std::cout << profiles[pi].name << ": ventana=" << stream.windowSamples()
                  << " latencia deteccion=" << stream.detectionLatencyMs()
                  << " ms cents=" << out.cents << "\n";
        check("streaming detecta", fresh && out.valid);
    }
    // Modo oído: referencia audible medible + entrenador adaptativo.
    {
        auto ref = renderReference(440.0, sr, 0.5);
        const auto& violin = profiles[8]; // cuerda La = 440
        auto r = analyzeString(ref.data() + 4000, 8192, sr, violin);
        check("referencia 440 medida < 3 cents", r.valid && std::abs(r.cents) < 3 && std::abs(r.hz - 440) < 2);
        EarTrainer ear; double before = ear.thresholdCents;
        for (int i = 0; i < 10; ++i) { auto e = ear.next((uint32_t)i); ear.answer(e.secondHigher); }
        std::cout << "Oido: umbral " << before << " -> " << ear.thresholdCents
                  << " cents, aciertos " << ear.score << "/" << ear.total << "\n";
        check("entrenador de oido adapta umbral", ear.thresholdCents < before && ear.score == 10);
    }
    // Decisiones de afinadores -> EPMO: polifónico, drop/capo, dulce, estrobo.
    {
        // Rasgueo de guitarra con desafinaciones conocidas por cuerda.
        const double det[6] = {-30, 10, 0, 25, -15, 5};
        std::vector<float> chord((size_t)(sr * 0.6), 0.0f);
        for (int s = 0; s < 6; ++s) {
            auto t = stringTone(midiToHz(profiles[0].strings[(size_t)s].midi), sr, 0.6, det[s], rng, -60);
            for (size_t i = 0; i < chord.size(); ++i) chord[i] += t[i] * 0.6f;
        }
        auto poly = polyCheck(chord.data() + 6000, 16384, sr, profiles[0]);
        double worst = 0; int present = 0;
        for (int s = 0; s < 6; ++s) {
            if (poly[(size_t)s].present) { ++present; worst = std::max(worst, std::abs(poly[(size_t)s].cents - det[s])); }
            std::cout << "  poli cuerda " << (6 - s) << ": " << poly[(size_t)s].cents
                      << " cents (real " << det[s] << ")\n";
        }
        check("polifonico detecta 6 cuerdas, error < 20 cents", present == 6 && worst < 20);
        auto drop = transposeProfile(profiles[0], -1);
        check("drop -1 semitono", drop.strings[0].midi == 39 && drop.strings[5].midi == 63);
        auto sweet = guitarSweetEPMO();
        auto toneB = stringTone(midiToHz(59), sr, 0.45, -2, rng);
        auto rs = analyzeString(toneB.data() + 4000, 8192, sr, sweet, 440.0, 4);
        check("dulce EPMO: Si a -2c lee afinada", rs.valid && std::abs(rs.cents) < 3);
        check("estrobo: deriva proporcional y quieto en 0",
              strobeDrift(0) == 0 && strobeDrift(5) == 1 && strobeDrift(-2.5) == -0.5 && inTuneFine(2));
    }
    std::cout << (ok ? "TEST OK\n" : "TEST FAIL\n");
    return ok ? 0 : 1;
}
