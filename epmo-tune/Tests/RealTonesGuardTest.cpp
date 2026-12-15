// Medición con tonos reales libres + guardián (14 dic 2026, orden Jorge):
// instrumentos reales CC0/CC BY del manifiesto, respiración/consonantes
// sin afinar, guardián de silencio, transiciones sin chasquido y
// selector voz/instrumento/oído. Sin JUCE.
#include "../Source/InstrumentTuner.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
using namespace epmo2;

static std::vector<float> readRaw(const std::string& path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return {};
    size_t n = (size_t)f.tellg() / sizeof(float);
    std::vector<float> x(n); f.seekg(0);
    f.read((char*)x.data(), (std::streamsize)(n * sizeof(float)));
    return x;
}
static double median(std::vector<double> v) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

int main(int argc, char** argv) {
    const double sr = 48000;
    int fails = 0;
    auto check = [&](const char* name, bool ok) {
        std::cout << (ok ? "  OK   " : "  FALLO ") << name << "\n";
        if (!ok) ++fails;
    };

    // ---------- 1) Instrumentos reales libres (manifiesto) ----------
    if (argc > 1) {
        std::ifstream man(argv[1]);
        std::string line;
        struct Fam { int n=0, noteOk=0, oct=0, valid=0; std::vector<double> err; };
        std::map<std::string, Fam> fams;
        int tot=0, totOk=0, totOct=0, totValid=0;
        std::vector<double> allErr;
        auto prof = instrumentos::chromaticProfile("Cromático general", 21, 108, 0, "");
        while (std::getline(man, line)) {
            std::stringstream ss(line); std::string fam, path, midiS;
            std::getline(ss, fam, '\t'); std::getline(ss, path, '\t');
            std::getline(ss, midiS, '\t');
            int truth = std::stoi(midiS);
            auto x = readRaw(path);
            if (x.size() < 8192) continue;
            // Ventana según nota: >= 4 periodos, entre 4096 y 16384
            double hzT = 440.0 * std::pow(2.0, (truth - 69) / 12.0);
            int win = 4096;
            while (win < 4.0 * sr / hzT && win < 16384) win <<= 1;
            std::vector<double> midis;
            for (double t0 : {0.15, 0.35, 0.6, 0.9}) {
                size_t start = (size_t)(t0 * sr);
                if (start + win > x.size()) continue;
                auto r = instrumentos::analyzeString(x.data() + start, win, sr, prof);
                if (r.valid) midis.push_back(r.midi);
            }
            Fam& F = fams[fam]; ++F.n; ++tot;
            if (midis.empty()) continue;
            ++F.valid; ++totValid;
            double est = median(midis);
            double errC = std::abs(est - truth) * 100.0;
            F.err.push_back(errC); allErr.push_back(errC);
            if (errC <= 50) { ++F.noteOk; ++totOk; }
            if (std::abs(errC - 1200) < 100) { ++F.oct; ++totOct; }
        }
        std::cout << "== Instrumentos reales libres ==\n";
        for (auto& [name, F] : fams)
            std::cout << name << ": n=" << F.n << " validos=" << F.valid
                      << " notaOK=" << F.noteOk << " octavas=" << F.oct
                      << " errMedianaCents=" << median(F.err) << "\n";
        std::cout << "TOTAL: n=" << tot << " validos=" << totValid
                  << " notaOK=" << totOk << " (" << 100.0*totOk/std::max(tot,1)
                  << "%) octavas=" << totOct
                  << " errMedianaCents=" << median(allErr) << "\n";
        check("instrumentos reales: nota correcta >= 90%",
              tot > 0 && 100.0 * totOk / tot >= 90.0);
    }

    // ---------- 2) Guardián: silencio, siseo, respiración, consonantes --
    auto runEngine = [&](const std::vector<float>& in, Params p,
                         std::vector<float>* outStereo = nullptr) {
        TuneEngine e; e.prepare(sr, false);
        std::vector<float> L = in, R = in;
        float* io[2] = {L.data(), R.data()};
        for (size_t off = 0; off < in.size(); off += 512) {
            int n = (int)std::min<size_t>(512, in.size() - off);
            float* b[2] = {L.data() + off, R.data() + off};
            (void)io; e.process(b, 2, n, p);
        }
        if (outStereo) *outStereo = L;
        return e;
    };
    std::mt19937 rng(7); std::normal_distribution<double> gauss(0, 1);
    Params base; base.key = 9; base.scale = 1; // A mayor

    {   // Silencio exacto con todo encendido
        std::vector<float> in((size_t)sr, 0.0f), out;
        Params p = base; p.empaste = 100; p.empasteTail = 100;
        p.choirMode = 3; p.harmonyOn = true;
        runEngine(in, p, &out);
        double mx = 0; for (float v : out) mx = std::max(mx, (double)std::abs(v));
        std::cout << "Silencio exacto max=" << mx << "\n";
        check("silencio exacto cero", mx == 0.0);
    }
    {   // Siseo de fondo -60 dBFS: el guardián lo funde a cero exacto
        std::vector<float> in((size_t)(sr * 1.5)), out;
        for (auto& v : in) v = (float)(0.001 * gauss(rng));
        Params p = base;
        auto e = runEngine(in, p, &out);
        double mx = 0;
        for (size_t i = (size_t)(sr * 1.2); i < out.size(); ++i)
            mx = std::max(mx, (double)std::abs(out[i]));
        std::cout << "Siseo -60dB tras guardián max=" << mx
                  << " guardGain=" << e.silenceGuardGain() << "\n";
        check("guardián: siseo de fondo a cero exacto", mx == 0.0);
    }
    {   // Respiración: ruido agudo con envolvente, sin tono -> no afina,
        // pasa seco (fiel) y el detector lo marca respiración.
        std::vector<float> in((size_t)(sr * 1.2)), out;
        double lp = 0;
        for (size_t i = 0; i < in.size(); ++i) {
            double t = i / sr;
            double env = std::min(1.0, t / 0.15) * std::min(1.0, (1.2 - t) / 0.2);
            double w = gauss(rng);
            lp += 0.25 * (w - lp);
            in[i] = (float)(0.12 * env * (w - lp)); // ruido agudo tipo /s/
        }
        Params p = base; p.retuneSpeed = 0; // ni con retune duro debe afinar
        TuneEngine e; e.prepare(sr, false);
        std::vector<float> L = in, R = in; int breathHops = 0, hops = 0;
        for (size_t off = 0; off < in.size(); off += 512) {
            int n = (int)std::min<size_t>(512, in.size() - off);
            float* b[2] = {L.data() + off, R.data() + off};
            e.process(b, 2, n, p);
            if (off > sr * 0.3 && off < sr * 0.9) {
                ++hops; if (e.breathOrConsonant()) ++breathHops;
            }
        }
        // Fidelidad: correlación salida vs entrada retrasada (12 ms)
        int d = e.latencySamples();
        double num = 0, d1 = 0, d2 = 0;
        for (size_t i = (size_t)(sr * 0.4); i < (size_t)(sr * 0.9); ++i) {
            num += L[i] * in[i - d]; d1 += L[i] * L[i]; d2 += in[i - d] * in[i - d];
        }
        double corr = num / std::sqrt(std::max(d1 * d2, 1e-12));
        std::cout << "Respiración/consonante: marcada " << breathHops << "/" << hops
                  << " bloques, correlación con seco=" << corr << "\n";
        check("respiración detectada sin afinar (seco fiel)",
              hops > 0 && breathHops > hops / 2 && corr > 0.85);
    }
    {   // Transición entre notas sin chasquido (Retune 0 y 20)
        for (float rt : {0.0f, 20.0f}) {
            std::vector<float> in((size_t)(sr * 1.6)), out;
            double ph = 0;
            for (size_t i = 0; i < in.size(); ++i) {
                double t = i / sr;
                double midi = t < 0.8 ? 69.3 : 76.3; // A -> E, +30 cents
                double hz = 440.0 * std::pow(2.0, (midi - 69) / 12.0);
                ph += 2 * M_PI * hz / sr;
                double env = std::min(1.0, t / 0.01);
                in[i] = (float)(0.3 * env * (std::sin(ph) + 0.4 * std::sin(2*ph)
                                            + 0.2 * std::sin(3*ph)));
            }
            Params p = base; p.retuneSpeed = rt; p.empaste = 25;
            runEngine(in, p, &out);
            double mxD = 0;
            for (size_t i = (size_t)(sr * 0.7); i < out.size(); ++i)
                mxD = std::max(mxD, (double)std::abs(out[i] - out[i-1]));
            std::cout << "Transición nota Retune " << rt
                      << ": salto max muestra=" << mxD << "\n";
            check(rt == 0 ? "transición Retune 0 sin chasquido (<0.15)"
                          : "transición Retune 20 sin chasquido (<0.15)",
                  mxD < 0.15);
        }
    }
    {   // Cola tras corte: suena y decae, sin quedarse siseando
        std::vector<float> in((size_t)(sr * 2.0), 0.0f), out;
        double ph = 0;
        for (size_t i = 0; i < (size_t)(sr * 0.8); ++i) {
            ph += 2 * M_PI * 440.0 / sr;
            in[i] = (float)(0.3 * (std::sin(ph) + 0.4 * std::sin(2*ph)));
        }
        Params p = base; p.empaste = 100; p.empasteTail = 100;
        runEngine(in, p, &out);
        auto rms = [&](double a, double b) {
            double s = 0; int n = 0;
            for (size_t i = (size_t)(sr*a); i < (size_t)(sr*b); ++i) { s += out[i]*out[i]; ++n; }
            return std::sqrt(s / std::max(n, 1));
        };
        double tail = rms(0.85, 1.05), late = rms(1.7, 2.0);
        std::cout << "Cola tras corte rms=" << tail << " fondo tardío rms=" << late << "\n";
        check("cola suena y fondo queda limpio", tail > 1e-4 && late < 1e-5);
    }
    {   // Selector: Instrumento fiel exacto (seco retrasado), Oído guía
        std::vector<float> in((size_t)sr), outI, outE;
        double ph = 0;
        for (size_t i = 0; i < in.size(); ++i) {
            ph += 2 * M_PI * 466.16 / sr; // A#4 fuera de A mayor
            in[i] = (float)(0.3 * (std::sin(ph) + 0.4 * std::sin(2*ph)));
        }
        Params p = base; p.executionMode = 1;
        auto e = runEngine(in, p, &outI);
        int d = e.latencySamples(); double mxDiff = 0;
        for (size_t i = (size_t)(sr * 0.3); i < in.size(); ++i)
            mxDiff = std::max(mxDiff, (double)std::abs(outI[i] - in[i-d]));
        p.executionMode = 2; runEngine(in, p, &outE);
        double mxDiffE = 0;
        for (size_t i = (size_t)(sr * 0.3); i < in.size(); ++i)
            mxDiffE = std::max(mxDiffE, (double)std::abs(outE[i] - in[i-d]));
        std::cout << "Selector Instrumento difMax=" << mxDiff
                  << " Oído difMax=" << mxDiffE << "\n";
        check("selector Instrumento fiel / Oído guía suave",
              mxDiff < 1e-6 && mxDiffE > 1e-4);
    }
    std::cout << (fails ? "RESULTADO: FALLOS " : "RESULTADO: TODO OK ")
              << fails << "\n";
    return fails ? 1 : 0;
}
