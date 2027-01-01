/* SPDX-License-Identifier: MPL-2.0
 * HEISSE LUFT - the player. Real notes of a tenor saxophone (VCSL, CC0), moved by one breath: a phrase has one pitch curve and
 * one breath; a bound note enters its recording where the wave fits the one that still sounds. The breath mixes the dark and the
 * bright tone of every note, opens the mouth, drives the valve and brings the growl. Under the low keys lies a still ground. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
namespace hl
{
#include "notes.inc"
constexpr float PI = 3.14159265f, TAU = 6.2831853f; constexpr int CB = 32;
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float smo(float u) { u = clampf(u, 0, 1); return u * u * (3 - 2 * u); }
inline float mtof(float m) { return 440.f * std::exp2((m - 69.f) / 12.f); }
struct Rng { uint32_t s = 0x9e3779b9u; float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(int32_t)s * (1.f / 2147483648.f); } float uni() { return .5f + .5f * bi(); } float bell() { return (bi() + bi() + bi()); } };      /* bell: about normal, deviation 1 */
struct Data { const int16_t *d = nullptr; int n = 0; };      /* dark, bright, ground */
struct Biquad {
    float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void band(float lo, float hi, float sr) { hi = std::min(hi, sr * .45f); const float w0 = std::tan(PI * lo / sr), w1 = std::tan(PI * hi / sr), bw = w1 - w0, c = w0 * w1, a0 = 1 + bw + c; b0 = bw / a0; b1 = 0; b2 = -b0; a1 = 2 * (c - 1) / a0; a2 = (1 - bw + c) / a0; }
    void high(float f, float sr) { const float w = std::tan(PI * f / sr); b0 = 1 / (1 + w); b1 = -b0; b2 = 0; a1 = -(1 - w) / (1 + w); a2 = 0; }
    float run(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void clear() { z1 = z2 = 0; } };
/* a slow walk: every so often a new goal, reached in a straight line */
struct Walk { float a = 0, b = 0, t = 1, len = .2f; void init(float l, Rng &r) { len = l; a = r.bell(); b = r.bell(); t = r.uni(); } float step(float dt, Rng &r) { t += dt / len; if (t >= 1) { t -= 1; if (t > 1) t = 0; a = b; b = r.bell(); } return a + (b - a) * t; } };
struct Knobs { float bottom = .5f, mouth = .5f, air = .5f, growl = .35f, pump = .5f, scoop = .35f, vib = .5f; };

class Player
{
public:
    Knobs s; float bendAll = 0, bend[17]{}, press[17]{}, push = 0, expr = 1, breath = -1, sag = 0; bool mpe = true;      /* breath: from a breath controller, -1: none */
    float blown = -1; bool touchOnly = false;      /* BREATH (common/SwtdBreath.h): one chosen controller alone says how hard, 0..1 (-1: none has), or pressure on the key alone */
    float touched() const { return clampf(std::max(push, mpe && channel > 1 ? press[channel] : 0.f), 0, 1); }
    float how() const { return blown >= 0 ? blown : touchOnly ? .22f + .78f * touched() : v0; }
    const float *tuned = nullptr; float tn(int key) const { return tuned ? tuned[key & 127] : 0.f; }   /* the scale of the session (MTS-ESP): semitones for each key */ int like(int key) const { return (int)std::lround((float)key + tn(key)); }
    void prepare(float rate, const Data *notes) {
        sr = rate; data = notes; r.s = 0x51f15eedu; for (auto &x : reader) x = Reader(); on = gate = false; quiet = 1 << 30; tick = 0;
        m1.band(430, 800, sr); m2.band(820, 1650, sr); m3.band(1700, 3400, sr); m4.band(540, 960, sr); a1.band(420, 1500, sr); a2.band(1500, 3300, sr); k1.band(260, 1100, sr); i1.band(550, 2100, sr); hp.high(40, sr);
        for (auto *b : { &m1, &m2, &m3, &m4, &a1, &a2, &k1, &i1, &hp }) b->clear();
        n1 = loud(a1); n2 = loud(a2); nk = loud(k1); ni = loud(i1);
        const float L[] = { .3f, .25f, .19f, .045f, .33f, .16f, .09f, .06f, .08f, .015f }; for (int i = 0; i < 10; i++) w[i].init(L[i], r);
        V = Vs = 0; gain = env = 0; rmsA = rmsB = 0; flow = 0; inhale = 9; key = 60; K = goal = 60; last[0] = last[1] = -1; clickEnv = 0; tone0 = 0; phraseT = 0; dip = 0; bendNow = 0; O = 1; G = 0; phW = phG = phF = phV = 0; }
    void noteOn(int k, float vel, int ch, bool fresh_ = false) {
        const bool bound = !fresh_ && on && (gate || tOff < .035f); const int was = key; channel = ch; key = k; v0 = vel; tOff = 0;
        click(bound ? 1.f : .7f);
        if (!bound) {
            const float left = gain; juce_unused(left); for (auto &x : reader) if (x.on) { x.from = x.g; x.dying = true; x.u = 0; x.du = 1 / (.006f * sr); }
            phrases++; on = gate = true; t = 0; phraseT = 0; K = goal = from = (float)k + tn(k); kx = 1; O = .25f; env = 0; Reader &x = fresh(); start(x, pick(like(k)), 0); x.g = 1; x.u = 1; x.du = 0; dip = 0; hit = 1; scoop = 1.15f * s.scoop * (.55f + .9f * r.uni()); rise_ = curve = 0; if (sag > 0) { /* SAG: the breath has to build up first, every phrase in its own way */ rise_ = sag * (.045f + .125f * r.uni()) * (1.25f - .5f * vel); curve = .7f + .8f * r.uni(); }      /* (never the pitch: a slide is SCOOP's business alone) */ if (inhale < .34f) inhale = 9;
            Vs = V = target(); fallT = 0; return; }
        gate = true; t = 0; const float leap = (float)(k - was); from = K; goal = (float)k + tn(k); kx = 0; kw = (.016f + .0012f * std::fabs(leap)) * (.8f + .5f * r.uni()); dipTo = (.14f + .022f * std::min(9.f, std::fabs(leap))) * (.7f + .6f * r.uni()); dipT = 0; dipW = .013f + .004f * r.uni(); if (sag > 0) dipTo *= 1 + .4f * sag * r.bi(); hit = .3f; scoop *= .2f; O = std::min(O, .55f); fallT = 0;
        const float lp = .026f * (.8f + .5f * r.uni()); const int n = pick(like(k)); const double at = enter(n, 2 * lp); const float du = 1 / (2 * lp * sr);
        Reader &x = fresh(); for (auto &y : reader) if (y.on && &y != &x) { y.from = y.g; y.dying = true; y.u = 0; y.du = du; }
        start(x, n, at); x.g = 0; x.u = 0; x.du = du; x.dying = false; x.from = 0; }
    void noteOff() { if (gate) { gate = false; tOff = 0; } }
    bool sounding() const { return on || inhale < .34f || clickEnv > 1e-4f; }
    bool held() const { return gate; }
    int phrases = 0;      /* breaths taken so far */
    int fingers() const { return gate || (on && tOff < .12f) ? key : -1; }
    float blowing() const { return on ? clampf(V, 0, 1) * env : 0; }
    /* adds n samples, mono */
    void render(float *o, int n) { for (int i = 0; i < n; i++) { if (tick == 0) control(); if (!sounding()) { o[i] = 0; if (++tick >= CB) tick = 0; continue; } o[i] = one(); if (++tick >= CB) tick = 0; } }
private:
    struct Reader { bool on = false, dying = false; int n = 0; double pos = 0; float g = 0, from = 0, u = 1, du = 0; };
    static void juce_unused(float) {}
    Reader reader[4]; const Data *data = nullptr; Rng r; Walk w[10]; float sr = 48000; bool on = false, gate = false; int tick = 0, key = 60, channel = 1, last[2]{ -1, -1 }, quiet = 0;
    float v0 = .5f, t = 0, tOff = 0, phraseT = 0, K = 60, from = 60, goal = 60, kx = 1, kw = .02f, bendNow = 0, scoop = 0, hit = 0, dip = 0, dipTo = 0, dipT = 9, dipW = .013f, fallT = 0, O = 1, V = 0, Vs = 0, env = 0, gain = 0, G = 0, flow = 0;
    float rate = 1, rateTo = 1, Vn = 0, dV = 0, On = 1, dO = 0, An = 0, dA = 0, Gn = 0, dG = 0, drv = .3f, dd = 0, airN = 0, dAir = 0, fB = 1, dB = 0, incV = 0, incG = 0, incF = 0, incW = 0, phW = 0, phG = 0, phF = 0, phV = 0;
    float rmsA = 0, rmsB = 0, tone0 = 0, n1 = 1, n2 = 1, nk = 1, ni = 1, clickEnv = 0, inhale = 9; Biquad m1, m2, m3, m4, a1, a2, k1, i1, hp;

    float loud(Biquad b) const { double e = 0; float x = 1; for (int i = 0; i < 20000; i++) { const float y = b.run(x); x = 0; e += y * y; } return (float)std::sqrt(e / 3) + 1e-9f; }      /* of even noise in -1 .. 1 */
    void click(float a) { clickEnv = .022f * a * (.6f + .6f * r.uni()); }
    Reader &fresh() { for (auto &x : reader) if (!x.on) return x; Reader *q = &reader[0]; for (auto &x : reader) if (x.g < q->g) q = &x; return *q; }
    void start(Reader &x, int n, double at) { x = Reader(); x.on = true; x.n = n; x.pos = at; }
    int pick(int k) { const int lay = how() + .9f * (s.pump - .5f) > .60f; float best = 1e9f; int n = 0; for (int i = 0; i < NNOTES; i++) { const float d = std::fabs((float)(NOTES[i].key - k)) * 3 + (NOTES[i].lay == lay ? 0.f : 2.4f) + (i == last[0] || i == last[1] ? 2.5f : 0.f) + .05f * r.uni(); if (d < best) { best = d; n = i; } } last[1] = last[0]; last[0] = n; return n; }
    static double wrap(const Note &a, double p) { while (p >= a.le) p -= a.le - a.ls; return p; }
    float mixAt(int n, double p, float br) const { const auto &a = NOTES[n]; p = wrap(a, p); const int i = (int)p; const float f = (float)(p - i); const int16_t *q = data[n].d + 3 * i; auto c = [&](int k) { return q[k] + f * (q[k + 3] - q[k]); }; return c(0) * (1 - br) + c(1) * br + c(2); }
    /* where to enter recording n so that its wave runs on with what sounds now: best of a few places and all phases (of the octave below) */
    double enter(int n, float secs) {
        if (data == nullptr) return 0;
        const Reader *old = nullptr; for (auto &x : reader) if (x.on && (!old || x.g > old->g)) old = &x; const auto &a = NOTES[n]; const float base = (float)std::max(.16f * 48000, a.rise + .06f * 48000) + .07f * 48000 * r.uni(); if (!old) return base;
        constexpr int M = 110; const int hop = std::max(1, (int)(secs * sr / M)); float was[M]; double adv[M]; double po = old->pos, q = 0; const float br = clampf((V - .12f) / .83f, 0, 1); const auto &ob = NOTES[old->n];
        for (int i = 0; i < M; i++) { was[i] = mixAt(old->n, po, br); adv[i] = q; const float k = from + (goal - from) * smo((float)(i * hop) / (sr * kw)) + bendNow; const double h = hop * 48000.0 / sr; po += h * std::exp2((k - ob.key) / 12.f); q += h * std::exp2((k - a.key) / 12.f); }
        const float per = 48000 / mtof((float)a.key) * (a.key < 64 ? 2.f : 1.f); const int steps = a.key < 64 ? 48 : 28; float best = -9; double at = base;
        for (int st = 0; st < 6; st++) for (int c = 0; c < steps; c++) { const double p0 = base + st * 6300 + per * c / steps; if (p0 + adv[M - 1] >= a.le) continue; float z = 0, e = 1; for (int i = 0; i < M; i += 1) { const float y = mixAt(n, p0 + adv[i], br); z += y * was[i]; e += y * y; } z /= std::sqrt(e); if (z > best) { best = z; at = p0; } }
        return at; }
    float target() const { if (blown >= 0 || touchOnly) return clampf(.03f + .9f * how() + .9f * (s.pump - .5f), .02f, 1.05f); float b = .03f + .84f * (breath >= 0 ? breath * 1.08f : v0) + .9f * (s.pump - .5f); const float q = std::max(push, mpe && channel > 1 ? press[channel] : 0.f); b = clampf(b, .02f, 1.05f); return (b + std::max(0.f, 1.06f - b) * q * .92f) * (.35f + .65f * expr); }
    void control() {
        const float dt = CB / sr; if (!sounding()) { quiet++; return; } quiet = 0; t += dt; phraseT += dt; if (!gate) tOff += dt; float x[10]; for (int i = 0; i < 10; i++) x[i] = w[i].step(dt, r);
        /* the jaw: comes late, grows, mostly below the note */
        const float amt = 2 * s.vib, held = gate ? smo((t - .42f) / .9f) : smo(1 - tOff / .06f); const float dep = amt * held * (1 + .22f * x[1]); phV += TAU * 4.75f * (1 + .05f * x[0]) * dt; if (phV > TAU) phV -= TAU; const float wv = std::sin(phV) + .15f * std::sin(2 * phV + .6f);
        /* the breath: the finger, a swell through long notes, a bite at the start */
        const float to = target(); Vs += (to - Vs) * (1 - std::exp(-dt / .022f)); const float swell = .20f * smo((t - .12f) / .9f) * std::exp(-std::max(0.f, t - 1.5f) / 2.2f) - .04f;
        hit *= std::exp(-dt / .045f); V = clampf(Vs + swell + .24f * hit * v0 + .035f * x[4] + dep * .055f * wv, .02f, 1.12f); if (rise_ > 0) V *= 1 - .42f * sag * (1 - smo(phraseT / (1.7f * rise_))); O += (1 - O) * (1 - std::exp(-dt / (phraseT < .3f ? .10f : .05f)));
        /* the pitch */
        goal = (float)key + tn(key); if (kx < 1) { kx = std::min(1.f, kx + dt / kw); K = from + (goal - from) * smo(kx); } else K = goal; scoop *= std::exp(-dt / .062f); const float b = bendAll + (mpe && channel > 1 ? bend[channel] : 0.f); bendNow += (b - bendNow) * (1 - std::exp(-dt / .008f));
        fallT = gate ? 0 : smo((tOff + .02f) / .28f) * .5f; const float k = K + bendNow - scoop + dep * (.17f * wv - .06f) + .022f * x[2] + .010f * x[3] - fallT;
        rateTo = std::exp2(k / 12.f); if (t <= dt * 1.5f && phraseT <= dt * 1.5f) rate = rateTo; dipT += dt; const float dd_ = (dipT - 1.2f * dipW) / dipW; dip = dipTo * std::exp(-dd_ * dd_);
        /* loudness */
        if (gate) { const float rise = std::max(.012f, .05f - .035f * std::min(1.f, Vs)); env = phraseT < rise * 1.2f ? std::max(env, smo((phraseT + .004f) / rise)) : std::min(1.f, env + dt / .02f); } else env *= std::exp(-dt / (.045f + .05f * (1 - std::min(1.f, Vs))));
        float amp = std::pow(10.f, -15 * (1 - V) / 20) * env * (1 - dip); if (rise_ > 0) { if (phraseT < rise_) amp *= 1 - std::min(1.f, .25f + sag) * (1 - std::pow(std::max(1e-4f, smo(phraseT / rise_)), curve)); if (phraseT > 2 * rise_) rise_ = 0; } const float th = 1.02f - .55f * s.growl; const float gTo = s.growl < .005f ? 0 : std::min(1.f, .25f + 1.5f * s.growl) * smo((V - th) / .16f); G += (gTo - G) * (1 - std::exp(-dt / .07f));
        flow += ((gate ? 1.f : 0.f) - flow) * (1 - std::exp(-dt / (gate ? .018f : .07f))); const float early = 1 + 1.3f * std::exp(-(phraseT / .05f) * (phraseT / .05f)); const float air = 2 * s.air * (.010f + .026f * clampf(.75f - V, 0, 1)) * (1 + .22f * x[6]) * early * flow;
        const float f = mtof(k); incW = TAU * f / sr; incG = TAU * f * .5f * (1.03f + .02f * x[7]) / sr; incF = TAU * (23 + 3 * x[8]) / sr; rough = 1 + .25f * x[9];
        const float op = clampf(O * (.35f + .75f * V) + .22f * dep * wv + .06f * x[5], 0, 1.1f); const float dr = (.25f + .95f * std::pow(clampf(V, 0, 1.1f), 1.5f) + .9f * G) + .05f;
        const float I = 1.f / CB; dV = (V - Vn) * I; dO = (op - On) * I; dA = (amp - An) * I; dG = (G - Gn) * I; dd = (dr - drv) * I; dAir = (air - airN) * I; const float bt = 2 * s.bottom; dB = (bt - fB) * I;
        lift = (1 + .75f * G + .25f * smo((V - .6f) / .4f)); dl = (lift - liftN) * I; dRate = (rateTo - rate) * I; mo = 2 * s.mouth;
        if (!gate && env < 2e-4f && flow < 2e-3f) { if (on && phraseT > 1.6f) inhale = 0; on = false; for (auto &y : reader) y.on = false; An = airN = 0; }
        else if (inhale < 9) { inhale += dt; if (on && gate) inhale = 9; }
        if (inhale < 9 && inhale > .34f && !on) inhale = 9;
        if (!on && inhale < .34f) inhale += dt; }
    float rise_ = 0, curve = 1, rough = 1, lift = 1, liftN = 1, dl = 0, dRate = 0, mo = 1;
    static float lncosh(float x) { x = std::fabs(x); return x + std::log1p(std::exp(-2 * x)) - .69314718f; }
    float one() {
        rate += dRate; Vn += dV; On += dO; An += dA; Gn += dG; drv += dd; airN += dAir; fB += dB; liftN += dl;
        float d = 0, h = 0, g = 0; const float srk = 48000 / sr;
        if (on && data) for (auto &x : reader) if (x.on) {
            const auto &a = NOTES[x.n]; const int i = (int)x.pos; const float f = (float)(x.pos - i); const int16_t *q = data[x.n].d + 3 * i;
            auto c = [&](int k) { const float y0 = q[k - (i > 0 ? 3 : 0)], y1 = q[k], y2 = q[k + 3], y3 = q[k + 6]; const float c1 = .5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - .5f * y3, c3 = .5f * (y3 - y0) + 1.5f * (y1 - y2); return ((c3 * f + c2) * f + c1) * f + y1; };
            const float gg = x.g / (32767 * GAIN); d += c(0) * gg; h += c(1) * gg; g += c(2) * gg; x.pos += rate * KEYRATE(a.key) * srk; if (x.pos >= a.le) x.pos -= a.le - a.ls;
            if (x.du > 0) { x.u = std::min(1.f, x.u + x.du); const float m = smo(x.u); x.g = x.dying ? x.from * (1 - m) : m; if (x.u >= 1) { if (x.dying) x.on = false; x.du = 0; } } }
        const float br = clampf((Vn - .12f) / .83f, 0, 1.05f), clean = d * (1 - br) + h * br;
        float y = clean + .42f * m4.run(clean) + mo * (.80f * (1 - On) * m1.run(clean) + 1.05f * On * m2.run(clean) - .35f * (1 - On) * m3.run(clean));
        const float kr = 12.f / sr; rmsA += (clean * clean - rmsA) * kr; rmsB += (y * y - rmsB) * kr; y *= std::sqrt((rmsA + 1e-4f) / (rmsB + 1e-4f));
        if (Gn > .002f) { phG += incG; if (phG > TAU) phG -= TAU; phF += incF; if (phF > TAU) phF -= TAU; const float m = .5f + .5f * std::sin(phG + .8f * std::sin(phG)); y *= (1 - Gn * (.62f * m * rough + .16f * (.5f + .5f * std::sin(phF)))) * (1 + .35f * Gn); }
        /* the valve: lopsided, so the octave comes first; its curve is taken as an area between two samples: nothing folds back */
        { constexpr float q = .16f, tq = .158648504f; const float a = drv * tone0 + q, b = drv * y + q, e = b - a, v = std::fabs(e) > 1e-3f ? (lncosh(b) - lncosh(a)) / e : std::tanh(.5f * (a + b)); tone0 = y; y = (v - tq) / (drv * (1 - tq * tq)); }
        y = hp.run(y) * liftN + g * fB;
        const float n = r.bi(); phW += incW; if (phW > TAU) phW -= TAU; const float air = airN * (1 + .45f * std::sin(phW)) * (.6f * a1.run(n) / n1 + .42f * a2.run(n) / n2);
        y = y * An + air;
        if (clickEnv > 1e-5f) { y += k1.run(r.bi()) / nk * clickEnv * .5f; clickEnv *= 1 - 253.f / sr; }
        if (inhale < .34f) { const float u = inhale / .34f, m = std::sin(PI * std::pow(u, 1.5f)); y += i1.run(r.bi()) / ni * .0065f * (2 * s.air) * m * m; }
        return y; }
    static float KEYRATE(int k) { static const struct T { float v[128]; T() { for (int i = 0; i < 128; i++) v[i] = std::exp2(-(float)i / 12.f); } } t; return t.v[k & 127]; }
};
}
