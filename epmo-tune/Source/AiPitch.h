#pragma once
// EPMO TUNE PRO — inferencia nativa del motor IA propio de deteccion.
// MLP 128->256->97+voicing (v3.1), pesos embebidos (AiPitchModel.h), sin
// dependencias ni runtime externo: FFT radix-2 propia + matvec.
// Entrenado con datos sinteticos propios por genero + fine-tune vocadito CC BY 4.0 (ia/entrenar-1000h-v3.cpp, ia/finetune-v3-generos.py).
#include <algorithm>
#include <array>
#include <cmath>
#include "AiPitchModel.h"

namespace epmo2 {

struct AiPitchResult {
    double midi = -1;      // nota estimada (continua, con cents)
    double confidence = 0; // prob. del bin ganador 0..1
    double voicing = 0;    // prob. de voz 0..1
    bool valid = false;
};

// x: ventana de 1024 muestras a sr2 (= sr/2). Devuelve pitch+confianza.
inline AiPitchResult aiPitchInfer(const float* x, double sr2) {
    using namespace aimodel;
    AiPitchResult r;
    // FFT iterativa 1024 con ventana Hann
    static thread_local std::array<float, 1024> re, im;
    for (int i = 0; i < 1024; ++i) {
        int j = 0; for (int b = 0; b < 10; ++b) if (i & (1 << b)) j |= 1 << (9 - b);
        double w = 0.5 - 0.5 * std::cos(2 * M_PI * i / 1023.0);
        re[(size_t)j] = (float)(x[i] * w); im[(size_t)j] = 0;
    }
    for (int len = 2; len <= 1024; len <<= 1) {
        double ang = -2 * M_PI / len;
        for (int i = 0; i < 1024; i += len)
            for (int k = 0; k < len / 2; ++k) {
                double wr = std::cos(ang * k), wi = std::sin(ang * k);
                int a = i + k, b = i + k + len / 2;
                float tr = (float)(re[(size_t)b] * wr - im[(size_t)b] * wi);
                float ti = (float)(re[(size_t)b] * wi + im[(size_t)b] * wr);
                re[(size_t)b] = re[(size_t)a] - tr; im[(size_t)b] = im[(size_t)a] - ti;
                re[(size_t)a] += tr; im[(size_t)a] += ti;
            }
    }
    // Feature: 128 bins log 50..6000 Hz, log-mag interpolada, normalizada
    std::array<float, kIn> feat;
    double mean = 0;
    for (int i = 0; i < kIn; ++i) {
        double f = 50.0 * std::pow(6000.0 / 50.0, (double)i / (kIn - 1));
        double pos = f / sr2 * 1024.0;
        int i0 = std::min(511, std::max(0, (int)std::floor(pos)));
        double fr = pos - i0;
        auto lm = [&](int k) {
            double m = std::sqrt((double)re[(size_t)k] * re[(size_t)k]
                               + (double)im[(size_t)k] * im[(size_t)k]);
            return std::log(m + 1e-7);
        };
        feat[(size_t)i] = (float)(lm(i0) * (1 - fr) + lm(i0 + 1) * fr);
        mean += feat[(size_t)i];
    }
    mean /= kIn;
    double var = 0;
    for (auto& v : feat) var += (v - mean) * (v - mean);
    double sd = std::sqrt(var / kIn) + 1e-3;
    for (auto& v : feat) v = (float)clampd((v - mean) / sd, -3.5, 3.5);
    // MLP
    std::array<float, kHidden> h;
    for (int j = 0; j < kHidden; ++j) {
        double acc = kB1[j];
        for (int i = 0; i < kIn; ++i) acc += feat[(size_t)i] * kW1[i * kHidden + j];
        h[(size_t)j] = (float)std::tanh(acc);
    }
    std::array<double, kPitch> p;
    double mx = -1e30;
    for (int j = 0; j < kPitch; ++j) {
        double acc = kB2[j];
        for (int i = 0; i < kHidden; ++i) acc += h[(size_t)i] * kW2[i * kPitch + j];
        p[(size_t)j] = acc; mx = std::max(mx, acc);
    }
    double sum = 0;
    for (auto& v : p) { v = std::exp(v - mx); sum += v; }
    int pk = 0;
    for (int j = 0; j < kPitch; ++j) { p[(size_t)j] /= sum; if (p[(size_t)j] > p[(size_t)pk]) pk = j; }
    double wsum = 0, pos = 0;
    for (int j = std::max(0, pk - 2); j <= std::min(kPitch - 1, pk + 2); ++j) {
        wsum += p[(size_t)j]; pos += p[(size_t)j] * j;
    }
    double vl = kBv[0];
    for (int i = 0; i < kHidden; ++i) vl += h[(size_t)i] * kWv[i];
    r.midi = 36.0 + (pos / std::max(wsum, 1e-9)) / 2.0;
    r.confidence = p[(size_t)pk];
    r.voicing = 1.0 / (1.0 + std::exp(-vl));
    r.valid = true;
    return r;
}

} // namespace epmo2
