// Calibración del afinador con los instrumentos que suelen aparecer
// tocando en YouTube (14 dic 2026). Timbres sintéticos propios por
// familia —pulsada nylon/acero, arco, piano con inarmonicidad, lámina
// de kalimba, bajo— sin descargar audio con copyright. Mide cuerda/
// nota correcta, error en cents, octavas, latencia y silencio exacto.
#include "../Source/InstrumentTuner.h"
#include <chrono>
#include <iostream>
#include <random>

using namespace epmo2::instrumentos;

enum class Timbre { Nylon, Acero, Arco, Piano, Lamina, Bajo };

static Timbre timbreFor(const std::string& name) {
    if (name.rfind("Piano", 0) == 0) return Timbre::Piano;
    if (name.rfind("Kalimba", 0) == 0) return Timbre::Lamina;
    if (name.find("Viol") != std::string::npos || name == "Viola" ||
        name == "Contrabajo" || name.find("Flauta") != std::string::npos ||
        name.find("Flautín") != std::string::npos || name == "Oboe" ||
        name.find("Corno") != std::string::npos || name.find("Clarinete") != std::string::npos ||
        name == "Fagot" || name.find("Saxofón") != std::string::npos ||
        name.find("Trompeta") != std::string::npos || name.find("Trompa") != std::string::npos ||
        name == "Trombón" || name == "Bombardino" || name == "Tuba") return Timbre::Arco;
    if (name.rfind("Bajo", 0) == 0 || name.find("Guitarrón") != std::string::npos)
        return Timbre::Bajo;
    if (name.find("12") != std::string::npos || name.find("7 cuerdas") != std::string::npos ||
        name == "Mandolina" || name == "Banjo" || name == "Cavaquinho" ||
        name == "Charango") return Timbre::Acero;
    return Timbre::Nylon;
}

static std::vector<float> tone(double hz, double sr, double seconds, double cents,
                               Timbre tb, std::mt19937& rng, double noiseDb = -32) {
    double f = hz * std::pow(2.0, cents / 1200.0);
    int n = (int)(sr * seconds);
    std::vector<float> x((size_t)n, 0.0f);
    std::uniform_real_distribution<double> uni(-1, 1);
    double B = tb == Timbre::Piano ? 4e-4 : tb == Timbre::Bajo ? 8e-5 : 2e-5;
    double decay = tb == Timbre::Lamina ? 6.0 : tb == Timbre::Arco ? 0.15
                 : tb == Timbre::Piano ? 1.1 : 1.8;
    double attack = tb == Timbre::Arco ? 0.06 : 0.004;
    int harmonics = tb == Timbre::Lamina ? 5 : 10;
    for (int i = 0; i < n; ++i) {
        double t = i / sr, v = 0;
        double env = std::exp(-t * decay) * std::min(1.0, t / attack);
        // Ataque fuerte nace agudo (error común de tutoriales): +12 cents
        // que se asientan en 60 ms; el análisis lee tras el asentamiento.
        double bend = 1.0 + 0.007 * std::exp(-t / 0.06);
        for (int h = 1; h <= harmonics; ++h) {
            double fh = h * f * bend * std::sqrt(1 + B * h * h);
            if (fh > sr * 0.45) break;
            double amp = tb == Timbre::Lamina
                ? (h % 2 == 1 ? 1.0 / (h * h) : 0.12 / h)          // lámina: impares
                : tb == Timbre::Arco ? 1.0 / h
                : 1.0 / std::pow(h, tb == Timbre::Nylon ? 1.7 : 1.25);
            if (tb == Timbre::Bajo && h == 1) amp *= 0.55;          // fundamental débil
            v += amp * std::sin(2 * M_PI * fh * t + 0.3 * h);
        }
        double noise = uni(rng) * std::pow(10.0, noiseDb / 20.0);
        x[(size_t)i] = (float)(0.45 * env * v + noise * env);
    }
    return x;
}

int main() {
    const double sr = 48000;
    std::mt19937 rng(20261214);
    auto profiles = instrumentProfiles();
    auto wind = windSymphonicProfiles();
    profiles.insert(profiles.end(), wind.begin(), wind.end());
    bool ok = true;
    auto check = [&](const char* name, bool cond) {
        std::cout << (cond ? "  OK   " : "  FAIL ") << name << "\n"; ok = ok && cond;
    };
    std::cout << "Perfiles: " << profiles.size()
              << " | reglas de tutoriales: " << tuningTutorialRules().size() << "\n";

    long cases = 0, stringOk = 0, octaveErr = 0, detected = 0;
    double sumErr = 0, worst = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (auto& p : profiles) {
        Timbre tb = timbreFor(p.name);
        // Perfiles densos (piano/cromático/arpa/kalimba): muestreo por paso.
        int step = (int)p.strings.size() > 40 ? 6 : (int)p.strings.size() > 16 ? 2 : 1;
        long pCases = 0, pOk = 0, pOct = 0; double pWorst = 0, pSum = 0;
        for (size_t si = 0; si < p.strings.size(); si += (size_t)step) {
            for (double detune : {-45.0, -18.0, 0.0, 22.0, 45.0}) {
                auto x = tone(midiToHz(p.strings[si].midi), sr, 0.55, detune, tb, rng);
                int win = 2048;
                while (win < 3.0 * sr / p.minHz() && win < 16384) win <<= 1;
                int start = (int)x.size() / 3; // tras el asentamiento del ataque
                auto r = analyzeString(x.data() + start, win, sr, p, 440.0, (int)si);
                auto rAuto = analyzeString(x.data() + start, win, sr, p);
                ++cases; ++pCases;
                // Cuerda correcta: mismo midi objetivo (órdenes en unísono
                // son indistinguibles por física y cuentan como correctas).
                if (rAuto.valid && p.strings[(size_t)rAuto.stringIndex].midi == p.strings[si].midi)
                    ++stringOk, ++pOk;
                if (r.valid) {
                    ++detected;
                    double err = std::abs(r.cents - detune);
                    if (err > 600) ++octaveErr, ++pOct; // salto de octava aprox.
                    else { sumErr += err; pSum += err; worst = std::max(worst, err); pWorst = std::max(pWorst, err); }
                }
            }
        }
        std::cout << p.name << ": casos=" << pCases << " cuerda/nota=" << pOk
                  << " octavas=" << pOct << " error medio="
                  << (pCases ? pSum / pCases : 0) << " peor=" << pWorst << " cents\n";
    }
    auto t1 = std::chrono::steady_clock::now();
    double msPer = std::chrono::duration<double, std::milli>(t1 - t0).count() / cases;
    std::cout << "TOTAL casos=" << cases << " detectados=" << detected
              << " cuerda/nota correcta=" << stringOk
              << " (" << 100.0 * stringOk / cases << " %)"
              << " octavas=" << octaveErr
              << " error medio=" << sumErr / std::max(1L, detected - octaveErr)
              << " cents peor=" << worst << " | analisis " << msPer << " ms/caso\n";
    check("cuerda/nota correcta >= 97 %", stringOk >= 0.97 * cases);
    check("error medio < 5 cents", sumErr / std::max(1L, detected - octaveErr) < 5.0);
    check("octavas <= 1 %", octaveErr <= 0.01 * cases);

    // Silencio exacto en perfiles nuevos.
    {
        std::vector<float> silence(8192, 0.0f);
        bool any = false;
        for (auto& p : profiles) any = analyzeString(silence.data(), 8192, sr, p).valid || any;
        check("silencio exacto sin deteccion en todos los perfiles", !any);
    }
    // Latencia declarada por streaming en perfiles representativos.
    for (auto& p : profiles) {
        if (p.name != "Guitarra" && p.name != "Piano (referencia)" &&
            p.name != "Kalimba de 17 láminas" && p.name != "Bajo de 6 cuerdas" &&
            p.name != "Charango") continue;
        InstrumentTunerStream stream; stream.prepare(sr, p);
        size_t mid = p.strings.size() / 2;
        auto x = tone(midiToHz(p.strings[mid].midi), sr, 0.8, -15, timbreFor(p.name), rng);
        TunerResult out; bool fresh = false;
        for (size_t i = 0; i + 512 <= x.size(); i += 512)
            fresh = stream.push(x.data() + i, 512, p, 440.0, (int)mid, out) || fresh;
        std::cout << p.name << ": ventana=" << stream.windowSamples()
                  << " latencia deteccion=" << stream.detectionLatencyMs()
                  << " ms cents=" << out.cents << " (real -15)\n";
        check("streaming detecta", fresh && out.valid && std::abs(out.cents + 15) < 10);
    }
    // Solfeo, temperamento justo y temperatura (práctica orquestal).
    {
        check("tercera mayor justa -13,7 cents", std::abs(justIntonationOffsetCents(4) + 13.7) < 0.01);
        check("quinta justa +2 cents", std::abs(justIntonationOffsetCents(7) - 2.0) < 0.01);
        double tc = temperatureCents(5.0);
        std::cout << "Temperatura +5 C en viento: +" << tc << " cents\n";
        check("temperatura +5C ~ +14,6 cents", std::abs(tc - 14.6) < 0.5);
        check("solfeo 8 grados Do-Do'", solfegeDegrees().size() == 8 &&
              solfegeDegrees().back().second == 1200);
        check("reglas orquestales presentes", orchestralTuningRules().size() >= 10);
    }
    std::cout << (ok ? "TEST OK\n" : "TEST FAIL\n");
    return ok ? 0 : 1;
}
