// Hitze – Stereo-Sättiger nach dem Vorbild des Elektron Analog Heat.
// Klangberechnung ohne JUCE-Abhängigkeit, 1:1 aus der Browser-Version portiert.
// Alles Nichtlineare läuft überabgetastet (2×/4×/8×) mit Halbband-FIR-Filtern.
// Im Audio-Thread wird kein Speicher angefordert.
#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include "HeatTables.h"

namespace hitze {

static constexpr double kPi = 3.14159265358979323846;

// ---------- Halbband-Polyphase 1 → 2 und 2 → 1 ----------
template <int K>
struct HalfbandUp {
    const double* t = nullptr;
    std::array<double, (size_t) (4 * K)> b {};
    int i = 0;
    void reset() { b.fill(0.0); i = 0; }
    inline void push(double x, double* out) {
        constexpr int n2 = 2 * K;
        i = (i == 0) ? n2 - 1 : i - 1;
        b[(size_t) i] = x; b[(size_t) (i + n2)] = x;
        double s = 0.0;
        for (int m = 0; m < K; ++m) s += t[(size_t) m] * (b[(size_t) (i + K + m)] + b[(size_t) (i + K - 1 - m)]);
        out[0] = 2.0 * s; out[1] = b[(size_t) (i + K - 1)];
    }
};
template <int K>
struct HalfbandDown {
    const double* t = nullptr;
    std::array<double, (size_t) (4 * K)> e {}, od {};
    int i = 0;
    void reset() { e.fill(0.0); od.fill(0.0); i = 0; }
    inline double push(double z0, double z1) {
        constexpr int n2 = 2 * K;
        i = (i == 0) ? n2 - 1 : i - 1;
        e[(size_t) i] = z0; e[(size_t) (i + n2)] = z0; od[(size_t) i] = z1; od[(size_t) (i + n2)] = z1;
        double s = 0.5 * od[(size_t) (i + K)];
        for (int m = 0; m < K; ++m) s += t[(size_t) m] * (e[(size_t) (i + K + m)] + e[(size_t) (i + K - 1 - m)]);
        return s;
    }
};

struct Biquad { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
struct BiquadState { double z1 = 0, z2 = 0; };

enum Circuit { CleanBoost, Tape, Tube, MidDrive, Crunch, Distortion, Fuzz, HighGain, NumCircuits };
enum FilterType { FilterOff, Lowpass4, Lowpass2, Bandpass, Highpass2, Highpass4, Notch, Peak, NumFilterTypes };

// Verstärkungsbereich je Schaltung in dB (Drive 0 → 1)
static constexpr double kGainRange[8][2] = { { 0, 18 }, { -6, 30 }, { -3, 30 }, { 0, 42 }, { 0, 40 }, { -8, 46 }, { 6, 48 }, { -18, 42 } };

inline double compDb(int c, double d) {
    const double* t = kCompDb[c];
    const double x = d * 10.0;
    const int i = std::min(9, (int) std::floor(x));
    return t[i] + (t[i + 1] - t[i]) * (x - i);
}

struct Params {
    int circ = 1;              // Schaltung
    double drive = 0.35;       // 0..1
    int ftype = 0;             // Filtertyp
    double cut = 0.7, res = 0.2, fpan = 0;
    double bass = 0, bassF = 0.35, treb = 0, trebF = 0.55;
    double eAtk = 0.01, eRel = 0.25, eCut = 0, eDrv = 0;
    double lRate = 0.5; int lShape = 0; double lCut = 0;
    double mix = 1, vol = 0; bool comp = true; double analog = 0.5;
    bool operator==(const Params&) const = default;
};

class HeatDSP {
public:
    Params p;

    void prepare(double sampleRate, int oversampling) {
        sr = sampleRate;
        seed = 777.0;
        envX = 0; lph = 0; lsh = 0;
        setOversampling(oversampling);
    }

    // Wechselt die Überabtastung ohne Speicheranforderung (setzt Zustände zurück)
    void setOversampling(int factor) {
        os = (factor >= 8) ? 8 : (factor >= 4) ? 4 : (factor >= 2) ? 2 : 1;
        stages = (os == 8) ? 3 : (os == 4) ? 2 : (os == 2) ? 1 : 0;
        fs = sr * os;
        for (int c = 0; c < 2; ++c) {
            auto& s = ch[c];
            s.upA.t = kHalfbandA; s.upB.t = kHalfbandB; s.upC.t = kHalfbandC;
            s.dnA.t = kHalfbandA; s.dnB.t = kHalfbandB; s.dnC.t = kHalfbandC;
            s.upA.reset(); s.upB.reset(); s.upC.reset(); s.dnA.reset(); s.dnB.reset(); s.dnC.reset();
            s.mg = rnd(); s.mf = rnd(); s.mb = rnd();
            s.drift = 0; s.lp.fill(0); s.dv = 0; s.df = 0;
            for (auto& q : s.bq) q = {};
            s.svf[0][0] = s.svf[0][1] = s.svf[1][0] = s.svf[1][1] = 0;
            s.sd = 0; s.dprev = 0; s.env = 0; s.dc = 0;
        }
        smValid = false;
    }
    int getOversampling() const { return os; }
    // Gesamtverzögerung durch die Überabtastfilter in Abtastwerten der Basisrate
    static int latencyFor(int factor) { return factor >= 8 ? 102 : factor >= 4 ? 100 : factor >= 2 ? 95 : 0; }

    // Verarbeitet einen Stereoblock an Ort und Stelle (L und R dürfen identisch sein, nicht aber für echtes Stereo)
    template <typename T>
    void process(T* L, T* R, int n) {
        const double an = p.analog;
        const double atk = std::exp(-1.0 / (sr * std::max(0.0005, p.eAtk)));
        const double rel = std::exp(-1.0 / (sr * std::max(0.01, p.eRel)));
        constexpr int BL = 16;
        for (int b0 = 0; b0 < n; b0 += BL) {
            const int bn = std::min(BL, n - b0);
            for (int i = 0; i < bn; ++i) {
                const double a = std::max(std::abs((double) L[b0 + i]), std::abs((double) R[b0 + i]));
                envX = a > envX ? atk * envX + (1 - atk) * a : rel * envX + (1 - rel) * a;
            }
            ctrl(bn);
            for (int c = 0; c < 2; ++c) {
                T* buf = c ? R : L;
                auto& st = ch[c];
                const auto& cc = cs[c];
                const int ft = p.ftype;
                const double fg = st.fg, fk = st.fk, ns = 1e-5 * an;
                const double mixW = cc.wet * cc.out, mixD = cc.dry * cc.outDry;
                const bool eqB = std::abs(sm.bass) > 0.01, eqT = std::abs(sm.treb) > 0.01;
                for (int i = 0; i < bn; ++i) {
                    double t0[8], t1[8];
                    int m = 1; t0[0] = (double) buf[b0 + i];
                    // hochtasten
                    for (int s = 0; s < stages; ++s) {
                        for (int j = 0; j < m; ++j) {
                            if (s == 0) st.upA.push(t0[j], t1 + 2 * j);
                            else if (s == 1) st.upB.push(t0[j], t1 + 2 * j);
                            else st.upC.push(t0[j], t1 + 2 * j);
                        }
                        m *= 2; for (int j = 0; j < m; ++j) t0[j] = t1[j];
                    }
                    for (int j = 0; j < m; ++j) {
                        const double xi = t0[j];
                        double w = 0;
                        if (cc.wet > 0.0005) {
                            w = circuit(st, ns > 0 ? xi + rnd() * ns : xi, p.circ, cc.g, an);
                            if (ft != FilterOff) {
                                if (ft == Lowpass4 || ft == Highpass4) {
                                    svf(st.svf[0], w, fg, fk * 1.2 + 0.2);
                                    svf(st.svf[1], ft == Lowpass4 ? fl : fh, fg, fk);
                                    w = ft == Lowpass4 ? fl : fh;
                                } else {
                                    svf(st.svf[0], w, fg, fk);
                                    w = ft == Lowpass2 ? fl : ft == Bandpass ? fb * fk : ft == Highpass2 ? fh : ft == Notch ? fl + fh : w + st.pk * fb * fk;
                                }
                            }
                            if (eqB) w = bq(st.bq[0], st.eq[0], w);
                            if (eqT) w = bq(st.bq[1], st.eq[1], w);
                            st.dc += (w - st.dc) * (2 * kPi * 3 / fs); w -= st.dc; // Gleichanteil entfernen
                        }
                        double y = w * mixW + xi * mixD;
                        const double a = std::abs(y);
                        if (a > 0.9) y = std::copysign(0.9 + 0.1 * std::tanh((a - 0.9) / 0.1), y); // Schutzbegrenzer
                        t0[j] = y;
                    }
                    // heruntertasten
                    for (int s = stages - 1; s >= 0; --s) {
                        m /= 2;
                        for (int j = 0; j < m; ++j) {
                            const double z0 = t0[2 * j], z1 = t0[2 * j + 1];
                            t0[j] = (s == 0) ? st.dnA.push(z0, z1) : (s == 1) ? st.dnB.push(z0, z1) : st.dnC.push(z0, z1);
                        }
                    }
                    buf[b0 + i] = (T) t0[0];
                }
            }
        }
    }

private:
    struct Chan {
        HalfbandUp<48> upA; HalfbandUp<6> upB; HalfbandUp<3> upC;
        HalfbandDown<48> dnA; HalfbandDown<6> dnB; HalfbandDown<3> dnC;
        double mg = 0, mf = 0, mb = 0, drift = 0;
        std::array<double, 24> lp {};
        double dv = 0, df = 0;
        BiquadState bq[4];
        Biquad eq[2];
        double svf[2][2] {};
        double sd = 0, dprev = 0, env = 0, dc = 0;
        double fg = 0, fk = 2, pk = 0;
    };
    struct Smooth { double gdb = 0, cut = 0, res = 0, mix = 0, vol = 0, comp = 0, bass = 0, treb = 0; };
    struct ChanCtrl { double g = 1, wet = 1, dry = 0, out = 1, outDry = 1; };

    double sr = 48000, fs = 192000;
    int os = 4, stages = 2;
    double seed = 777.0;
    double envX = 0, lph = 0, lsh = 0;
    Chan ch[2];
    ChanCtrl cs[2];
    Smooth sm; bool smValid = false; int smCirc = -1;
    Biquad bump;
    double fl = 0, fb = 0, fh = 0;

    // gleiche Zufallsfolge wie die Browser-Version
    inline double rnd() { seed = std::fmod(seed * 16807.0, 2147483647.0); return seed / 2147483647.0 * 2 - 1; }

    // TPT-Tiefpass 1. Ordnung mit schneller tan-Näherung
    inline double op(Chan& st, int i, double x, double fc) {
        const double w = kPi * std::min(fc, fs * 0.2) / fs, w2 = w * w;
        const double g = w * (1 + w2 * (0.3333333 + w2 * (0.1333333 + w2 * 0.0539683))), a = g / (1 + g);
        const double v = (x - st.lp[(size_t) i]) * a, y = v + st.lp[(size_t) i];
        st.lp[(size_t) i] = y + v; return y;
    }
    inline double hp(Chan& st, int i, double x, double fc) { return x - op(st, i, x, fc); }

    // Antiparallele Dioden hinter R, über C: Trapezregel + Newton
    inline double diode(Chan& st, double vin, double R, double C, double Is, double n1, double n2) {
        const double T = 1 / fs, a = 1 / (R * C), b = Is / C, V1 = 0.02585 * n1, V2 = 0.02585 * n2;
        const double v0 = st.dv, f0 = st.df;
        double v = v0;
        for (int it = 0; it < 6; ++it) {
            const double e1 = std::exp(std::min(v / V1, 50.0)), e2 = std::exp(std::min(-v / V2, 50.0));
            const double fv = a * (vin - v) - b * (e1 - e2), g = v - v0 - 0.5 * T * (fv + f0);
            const double dg = 1 + 0.5 * T * (a + b * (e1 / V1 + e2 / V2));
            double dv = g / dg; dv = std::clamp(dv, -0.2, 0.2);
            v -= dv; if (dv < 1e-9 && dv > -1e-9) break;
        }
        st.dv = v;
        st.df = a * (vin - v) - b * (std::exp(std::min(v / V1, 50.0)) - std::exp(std::min(-v / V2, 50.0)));
        return v;
    }
    static inline double triodeF(double x) { return x >= 0 ? std::tanh(x) : 1.6 * std::tanh(x / 1.6); }
    static inline double triode(double u, double b) { return triodeF(u + b) - triodeF(b); }

    enum class BqType { Peak, Low, High };
    void bqSet(Biquad& q, BqType type, double fc, double gdb) const {
        const double A = std::pow(10.0, gdb / 40), w = 2 * kPi * std::min(fc, fs * 0.45) / fs, cw = std::cos(w), sw = std::sin(w);
        double b0, b1, b2, a0, a1, a2;
        if (type == BqType::Peak) { const double al = sw / (2 * 0.9); b0 = 1 + al * A; b1 = -2 * cw; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * cw; a2 = 1 - al / A; }
        else {
            const double al = sw / 2 * std::sqrt(2.0), s = 2 * std::sqrt(A) * al;
            if (type == BqType::Low) { b0 = A * ((A + 1) - (A - 1) * cw + s); b1 = 2 * A * ((A - 1) - (A + 1) * cw); b2 = A * ((A + 1) - (A - 1) * cw - s); a0 = (A + 1) + (A - 1) * cw + s; a1 = -2 * ((A - 1) + (A + 1) * cw); a2 = (A + 1) + (A - 1) * cw - s; }
            else { b0 = A * ((A + 1) + (A - 1) * cw + s); b1 = -2 * A * ((A - 1) + (A + 1) * cw); b2 = A * ((A + 1) + (A - 1) * cw - s); a0 = (A + 1) - (A - 1) * cw + s; a1 = 2 * ((A - 1) - (A + 1) * cw); a2 = (A + 1) - (A - 1) * cw - s; }
        }
        q.b0 = b0 / a0; q.b1 = b1 / a0; q.b2 = b2 / a0; q.a1 = a1 / a0; q.a2 = a2 / a0;
    }
    static inline double bq(BiquadState& s, const Biquad& q, double x) {
        const double y = q.b0 * x + s.z1; s.z1 = q.b1 * x - q.a1 * y + s.z2; s.z2 = q.b2 * x - q.a2 * y; return y;
    }
    // Zustandsvariablenfilter mit sanft begrenztem Integrator
    inline void svf(double* s, double x, double g, double k) {
        const double a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const double v3 = x - s[1], v1 = a1 * s[0] + a2 * v3, v2 = s[1] + a2 * s[0] + a3 * v3;
        double i1 = 2 * v1 - s[0]; i1 = i1 / std::sqrt(1 + 0.04 * i1 * i1); s[0] = i1; s[1] = 2 * v2 - s[1];
        fl = v2; fb = v1; fh = x - k * v1 - v2;
    }

    inline double circuit(Chan& st, double x, int c, double g, double an) {
        switch (c) {
            case CleanBoost: {
                const double y = x * g, a = std::abs(y);
                return a < 0.8 ? y : std::copysign(0.8 + 0.2 * std::tanh((a - 0.8) / 0.2), y);
            }
            case Tape: {
                const double lo = op(st, 0, x, 2400), xe = lo + (x - lo) * 2.2;
                const double d = xe * g, slope = d - st.dprev; st.dprev = d;
                st.sd += (std::tanh(slope * fs * 0.0004) - st.sd) * 0.05;
                st.env += (std::min(1.0, std::abs(d)) - st.env) * 0.002;
                const double td = std::tanh(d), y0 = td - 0.12 * st.sd * (1 - td * td) * st.env;
                const double ylo = op(st, 1, y0, 2400), y1 = ylo + (y0 - ylo) / 2.2;
                const double hf = op(st, 2, y1, 19000 - 9000 * std::min(1.0, st.env * 1.5));
                return bq(st.bq[3], bump, hf);
            }
            case Tube: {
                const double pre = x + 0.6 * hp(st, 0, x, 1800);
                const double u = pre * g;
                st.env += (std::abs(u) - st.env) * (30 / fs);
                const double b = 0.32 - 0.24 * std::min(1.0, st.env) + 0.03 * an * (st.mb + st.drift);
                return op(st, 1, triode(u, b), 16000) / (1 + 0.15 * g);
            }
            case MidDrive: {
                const double lo = op(st, 0, x, 720), hi = x - lo;
                const double v = diode(st, hi * g * 0.5, 4700, 51e-9 / 7.2, 2.52e-9, 1.75, 1.75 * (1 + 0.05 * an * st.mb));
                return op(st, 1, lo * 0.9 + v / 0.62, 5200 + 6000 * (1 - std::min(1.0, g / 60)));
            }
            case Crunch: {
                const double g1 = std::sqrt(g) * 1.2, g2 = std::sqrt(g);
                double u = hp(st, 0, x, 90) * g1;
                st.env += (std::abs(u) - st.env) * (20 / fs);
                u = triode(u, 0.25 - 0.15 * std::min(1.0, st.env) + 0.02 * an * st.mb);
                u = op(st, 1, hp(st, 2, u, 160), 6500) * g2;
                u = triode(u * 0.9, 0.12);
                return op(st, 3, u, 5200);
            }
            case Distortion: {
                const double bw = std::max(2500.0, 1.2e6 / g);
                double u = op(st, 0, hp(st, 1, x, 60) * g, bw);
                u = 4.5 * std::tanh(u / 4.5);
                const double v = diode(st, u, 1000, 3.3e-9 * 4, 2.52e-9, 1.9, 1.9 * (1 + 0.05 * an * st.mb));
                return op(st, 2, v / 0.6, 7500);
            }
            case Fuzz: {
                const double xi = hp(st, 0, x, 110);
                st.env += (std::abs(xi) - st.env) * (60 / fs);
                const double gate = std::min(1.0, st.env * 60), gt = gate * gate * (3 - 2 * gate);
                const double u = xi * g - 0.35 * (1 - gt);
                double y = u >= 0 ? 1 - std::exp(-u) : -0.5 * (1 - std::exp(u / 0.5));
                const double r = std::sqrt(y * y + 0.0025); y += 0.25 * (r - op(st, 1, r, 25));
                return op(st, 2, hp(st, 3, y, 30), 6800) * (0.4 + 0.6 * gt);
            }
            case HighGain: {
                const double k = std::cbrt(g);
                double u = hp(st, 0, x, 140) * k * 2;
                u = triode(u, 0.2 + 0.02 * an * st.mb);
                u = op(st, 1, hp(st, 2, u, 220), 9000) * k * 2;
                u = std::tanh(u);
                u = op(st, 3, u, 7500) * k * 2;
                const double v = diode(st, u, 2200, 10e-9, 2.52e-9, 1.75, 1.75 * (1 + 0.05 * an * st.mb)) / 0.62;
                const double y = op(st, 4, v, 6200);
                return y + 0.35 * hp(st, 5, y, 3500);
            }
            default: return x;
        }
    }

    // Steuerwerte einmal pro Block (16 Abtastwerte der Basisrate)
    void ctrl(int n) {
        const double an = p.analog;
        lph += p.lRate * n / sr; bool wrapped = false;
        if (lph >= 1) { lph -= std::floor(lph); wrapped = true; }
        const double ph = lph; double lfo;
        switch (p.lShape) {
            case 0: lfo = std::sin(2 * kPi * ph); break;
            case 1: lfo = 1 - 4 * std::abs(ph - 0.5); break;
            case 2: lfo = 1 - 2 * ph; break;
            case 3: lfo = ph < 0.5 ? 1 : -1; break;
            default: if (wrapped) lsh = rnd(); lfo = lsh;
        }
        const double e = std::clamp((20 * std::log10(envX + 1e-9) + 54) / 54, 0.0, 1.0);
        const double lo = kGainRange[p.circ][0], hi = kGainRange[p.circ][1];
        Smooth tgt;
        tgt.gdb = lo + (hi - lo) * p.drive + p.eDrv * e * 24;
        tgt.cut = p.cut + p.eCut * e * 0.6 + p.lCut * lfo * 0.3;
        tgt.res = p.res; tgt.mix = p.mix; tgt.vol = p.vol;
        tgt.comp = p.comp ? -compDb(p.circ, std::clamp((tgt.gdb - lo) / (hi - lo), 0.0, 1.0)) : 0;
        tgt.bass = p.bass; tgt.treb = p.treb;
        if (!smValid || smCirc != p.circ) { sm = tgt; smValid = true; smCirc = p.circ; }
        const double k = 1 - std::exp(-n / (sr * 0.03));
        sm.gdb += (tgt.gdb - sm.gdb) * k; sm.cut += (tgt.cut - sm.cut) * k; sm.res += (tgt.res - sm.res) * k;
        sm.mix += (tgt.mix - sm.mix) * k; sm.vol += (tgt.vol - sm.vol) * k; sm.comp += (tgt.comp - sm.comp) * k;
        sm.bass += (tgt.bass - sm.bass) * k; sm.treb += (tgt.treb - sm.treb) * k;
        bqSet(bump, BqType::Peak, 85, 2.2);
        for (int c = 0; c < 2; ++c) {
            auto& st = ch[c];
            st.drift += (rnd() * 0.02 - st.drift * 0.002) * an * 0.05;
            const double gdb = sm.gdb + an * 0.35 * st.mg;
            const double fpan = (c ? -1 : 1) * p.fpan * 0.5;
            const double fc = 20 * std::pow(1000.0, std::clamp(sm.cut, 0.0, 1.0)) * std::pow(2.0, fpan * 3) * (1 + 0.02 * an * st.mf);
            st.fg = std::tan(kPi * std::min(fc, fs * 0.45) / fs);
            st.fk = p.ftype == Peak ? 1.2 : 2 - 1.96 * sm.res;
            st.pk = std::pow(10.0, sm.res * 18 / 20) - 1;
            bqSet(st.eq[0], BqType::Low, 30 * std::pow(800.0 / 30, p.bassF), sm.bass);
            bqSet(st.eq[1], BqType::High, 1000 * std::pow(16.0, p.trebF), sm.treb);
            cs[c].g = std::pow(10.0, gdb / 20);
            cs[c].wet = sm.mix; cs[c].dry = 1 - sm.mix;
            cs[c].out = std::pow(10.0, (sm.vol + sm.comp * sm.mix) / 20);
            cs[c].outDry = std::pow(10.0, sm.vol / 20);
        }
    }
};

// Die 10 Werks-Presets (gleich wie in der Browser-Version); nicht genannte Werte = Grundeinstellung
struct Preset { const char* name; Params p; };
inline Params presetParams(int i) {
    Params q;
    switch (i) {
        case 0: q.circ = CleanBoost; q.drive = .35; q.treb = 2.5; break;
        case 1: q.circ = Tape; q.drive = .45; q.bass = 1.5; break;
        case 2: q.circ = Tube; q.drive = .5; q.treb = 2; break;
        case 3: q.circ = MidDrive; q.drive = .55; break;
        case 4: q.circ = Crunch; q.drive = .5; q.mix = .7; break;
        case 5: q.circ = Distortion; q.drive = .7; q.ftype = Lowpass2; q.cut = .72; q.res = .2; break;
        case 6: q.circ = Fuzz; q.drive = .6; q.ftype = Lowpass2; q.cut = .65; break;
        case 7: q.circ = HighGain; q.drive = .5; q.bass = -3; q.treb = 2; break;
        case 8: q.circ = Tube; q.drive = .4; q.ftype = Lowpass2; q.cut = .5; q.res = .5; q.eCut = .6; q.eRel = .2; break;
        case 9: q.circ = Crunch; q.drive = .45; q.ftype = Bandpass; q.cut = .55; q.res = .55; q.lRate = .25; q.lCut = .6; q.fpan = .4; break;
        default: break;
    }
    return q;
}
static constexpr const char* kPresetNames[10] = { "Sanfter Glanz", "Bandwaerme", "Roehrenglanz", "Mid-Drive-Kante", "Crunch-Bus", "Zerrbrett", "Fuzz-Gitter", "High-Gain-Wand", "Atmendes Filter", "Wandernder Bandpass" };

} // namespace hitze
