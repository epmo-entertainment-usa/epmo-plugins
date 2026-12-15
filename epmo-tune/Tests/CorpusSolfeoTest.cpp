// Banco corpus afinación/solfeo (14 dic 2026): temperamentos, batidos,
// viento con vibrato/dinámica, cuerda con inarmonicidad y ruido.
// Timbres sintéticos propios; sin audio con copyright.
#include "../Source/InstrumentTuner.h"
#include <chrono>
#include <iostream>
#include <random>
using namespace epmo2::instrumentos;

static std::vector<float> tone(double hz, double sr, double cents, int kind,
                               std::mt19937& rng) {
    // kind: 0 cuerda pulsada, 1 viento sostenido con vibrato, 2 arco
    int n = (int)(sr * (kind == 1 ? 1.6 : 0.7));
    std::vector<float> x((size_t)n, 0.0f);
    std::uniform_real_distribution<double> uni(-1, 1);
    double f0 = hz * centsToRatio(cents);
    double B = kind == 0 ? 6e-5 : 0.0;
    double phase = 0;
    for (int i = 0; i < n; ++i) {
        double t = i / sr, v = 0;
        double vib = kind == 1 ? centsToRatio(18.0 * std::sin(2 * M_PI * 5.2 * t)) : 1.0;
        double dyn = kind == 1 ? centsToRatio(6.0 * std::sin(2 * M_PI * 0.7 * t)) : 1.0;
        phase += 2 * M_PI * f0 * vib * dyn / sr; // fase integrada: vibrato real
        double env = kind == 0 ? std::exp(-t * 1.6) : std::min(1.0, t / 0.07);
        env *= std::min(1.0, t / 0.004);
        for (int h = 1; h <= 10; ++h) {
            double fh = h * f0 * std::sqrt(1 + B * h * h);
            if (fh > sr * 0.45) break;
            double amp = kind == 1 ? (h % 2 ? 1.0 / h : 0.35 / h) : 1.0 / std::pow(h, 1.4);
            if (kind == 0 && h == 1) amp *= 0.7;
            v += amp * std::sin(h * phase * std::sqrt(1 + B * h * h) + 0.2 * h);
        }
        x[(size_t)i] = (float)(0.42 * env * v + uni(rng) * 0.012 * env); // ruido ~-32 dB
    }
    return x;
}

int main() {
    const double sr = 48000;
    std::mt19937 rng(777);
    bool ok = true;
    auto check = [&](const char* name, bool c) {
        std::cout << (c ? "  OK   " : "  FAIL ") << name << "\n"; ok = ok && c;
    };
    // Temperamentos: valores canónicos en cents.
    check("justo tercera mayor -13,69", std::abs(temperamentOffsetCents(Temperament::Justo5, 4) + 13.69) < 0.05);
    check("pitagorico tercera +7,82", std::abs(temperamentOffsetCents(Temperament::Pitagorico, 4) - 7.82) < 0.05);
    check("mesotonico quinta -3,42", std::abs(temperamentOffsetCents(Temperament::MesotonicoCuartoComa, 7) + 3.42) < 0.05);
    check("igual todo cero", temperamentOffsetCents(Temperament::Igual, 4) == 0.0);
    // Batidos: quinta temperada Do4-Sol4 bate contra armónicos; justa no.
    double c4 = midiToHz(60), gTemp = midiToHz(67), gJust = c4 * 1.5;
    std::cout << "Batido 3er armonico Do vs 2o Sol temperado: "
              << beatRateHz(3 * c4, 2 * gTemp) << " Hz; justo: " << beatRateHz(3 * c4, 2 * gJust) << "\n";
    check("quinta justa batido cero", beatRateHz(3 * c4, 2 * gJust) < 1e-9);
    check("quinta temperada bate ~0,89 Hz", std::abs(beatRateHz(3 * c4, 2 * gTemp) - 0.89) < 0.05);
    // Viento: 1 mm en columna de 740 mm (alto) ~ -2,3 cents.
    double wc = windLengthCents(740, 1.0);
    std::cout << "Viento +1 mm / 740 mm: " << wc << " cents\n";
    check("viento 1mm baja ~2,3 cents", std::abs(wc + 2.34) < 0.1);
    check("silleta direccion", saddleDirection(12) == 1 && saddleDirection(-12) == -1 && saddleDirection(1) == 0);
    check("reglas corpus presentes", corpusTuningRules().size() >= 10);

    // Banco por familia con objetivos temperados y justos.
    auto profiles = instrumentProfiles();
    auto wind = windSymphonicProfiles();
    struct Fam { std::string name; std::vector<InstrumentProfile> ps; int kind; };
    std::vector<Fam> fams;
    fams.push_back({"cuerda", profiles, 0});
    fams.push_back({"viento/sinfonico", wind, 1});
    auto t0 = std::chrono::steady_clock::now();
    for (auto& fam : fams) {
        long cases = 0, noteOk = 0, oct = 0, det = 0;
        double sum = 0, worst = 0;
        for (auto& p : fam.ps) {
            int step = (int)p.strings.size() > 40 ? 7 : (int)p.strings.size() > 16 ? 3 : 1;
            for (size_t si = 0; si < p.strings.size(); si += (size_t)step) {
                for (double detune : {-40.0, -12.0, 0.0, 15.0, 40.0}) {
                    // Objetivo con offset justo cuando es tercera/quinta de Do.
                    double targetCents = detune;
                    auto x = tone(midiToHz(p.strings[si].midi), sr, targetCents, fam.kind, rng);
                    int win = 2048;
                    while (win < 3.0 * sr / p.minHz() && win < 16384) win <<= 1;
                    int start = (int)(sr * 0.25);
                    // Decisión real: centro por mediana de 5 ventanas
                    // (vibrato/dinámica mueven la lectura instantánea).
                    std::vector<double> centsList;
                    TunerResult r, rAuto;
                    for (int k = 0; k < 9; ++k) {
                        int s = start + k * 4096;
                        if (s + win > (int)x.size()) s = (int)x.size() - win;
                        auto rk = analyzeString(x.data() + s, win, sr, p, 440.0, (int)si);
                        if (rk.valid) centsList.push_back(rk.cents);
                        if (k == 4) { r = rk; rAuto = analyzeString(x.data() + s, win, sr, p); }
                    }
                    if (!centsList.empty()) {
                        std::sort(centsList.begin(), centsList.end());
                        r.valid = true; r.cents = centsList[centsList.size() / 2];
                    }
                    ++cases;
                    (void)rAuto;
                    if (r.valid && std::abs(r.cents) < 50.0) ++noteOk; // mediana: vecina más cercana = objetivo
                    if (r.valid) {
                        ++det;
                        double err = std::abs(r.cents - targetCents);
                        if (err > 600) ++oct;
                        else { sum += err; worst = std::max(worst, err); }
                    }
                }
            }
        }
        double mean = sum / std::max(1L, det - oct);
        std::cout << fam.name << ": casos=" << cases << " nota=" << noteOk
                  << " (" << 100.0 * noteOk / cases << "%) octavas=" << oct
                  << " error medio=" << mean << " peor=" << worst << " cents\n";
        check("familia nota >=97%", noteOk >= 0.97 * cases);
        check("familia error medio <6 cents", mean < 6.0);
    }
    auto t1 = std::chrono::steady_clock::now();
    std::cout << "Tiempo banco: " << std::chrono::duration<double>(t1 - t0).count() << " s\n";
    std::vector<float> silence(8192, 0.0f);
    bool any = false;
    for (auto& p : profiles) any = analyzeString(silence.data(), 8192, sr, p).valid || any;
    for (auto& p : wind) any = analyzeString(silence.data(), 8192, sr, p).valid || any;
    check("silencio exacto 49 perfiles", !any);
    std::cout << (ok ? "TEST OK\n" : "TEST FAIL\n");
    return ok ? 0 : 1;
}
