/* SPDX-License-Identifier: MPL-2.0
 * HEISSE LUFT - where he plays: a dark, empty room at night, a few near walls, one echo from across the street. And the guard. */
#pragma once
#include "player.h"
namespace hl
{
struct Fft {      /* 1024 points, complex */
    static constexpr int N = 1024; float c[N / 2], s[N / 2]; int rev[N];
    Fft() { for (int i = 0; i < N / 2; i++) { c[i] = std::cos(TAU * (float)i / N); s[i] = -std::sin(TAU * (float)i / N); } for (int i = 0; i < N; i++) { int v = 0; for (int b = 0; b < 10; b++) v |= ((i >> b) & 1) << (9 - b); rev[i] = v; } }
    void run(float *a, float *b) const { for (int i = 0; i < N; i++) if (rev[i] > i) { std::swap(a[i], a[rev[i]]); std::swap(b[i], b[rev[i]]); }
        for (int len = 2; len <= N; len <<= 1) { const int h = len / 2, st = N / len; for (int i = 0; i < N; i += len) for (int j = 0; j < h; j++) { const float wr = c[j * st], wi = s[j * st]; const int p = i + j, q = p + h; const float x = a[q] * wr - b[q] * wi, y = a[q] * wi + b[q] * wr; a[q] = a[p] - x; b[q] = b[p] - y; a[p] += x; b[p] += y; } } }
};
/* the room's answer, laid over the sound piece by piece (512); the wait for the first piece is hidden in the time before the first wall answers */
class Hall
{
public:
    void prepare(float sr) {
        const int n = (int)(3.0f * sr); parts = n / B + 1; for (int c = 0; c < 2; c++) { std::vector<float> ir((size_t)(parts * B), 0.f); const float T60 = 2.7f; const float bd[4][3] = { { 75, 140, .55f }, { 140, 500, 1.1f }, { 500, 1600, 1.f }, { 1600, 4000, .62f } }; Rng r; r.s = 77u + 991u * (uint32_t)c;
            for (auto &q : bd) { Biquad a, b; a.band(q[0], q[1], sr); b.band(q[0] * .9f, q[1] * 1.1f, sr); const float d = std::pow(10.f, -3 / (T60 * q[2] * sr)); float e = 1; for (size_t i = 0; i < ir.size(); i++) { ir[i] += b.run(a.run(r.bell())) * e; e *= d; } }
            double e = 0; for (size_t i = 0; i < ir.size(); i++) { ir[i] *= smo(((float)i / sr - .028f) / .05f) * smo((float)(ir.size() - i) / (.25f * sr)); e += ir[i] * ir[i]; } const float g = 1 / (float)std::sqrt(e);
            hr[c].assign((size_t)(parts * N), 0.f); hi[c] = hr[c]; for (int p = 0; p < parts; p++) { float *x = &hr[c][(size_t)(p * N)], *y = &hi[c][(size_t)(p * N)]; for (int i = 0; i < B; i++) { const size_t j = (size_t)(p * B + i + B); x[i] = j < ir.size() ? ir[j] * g / N : 0; } fft.run(x, y); } }
        xr.assign((size_t)(parts * N), 0.f); xi = xr; clear(); }
    void clear() { std::fill(xr.begin(), xr.end(), 0.f); std::fill(xi.begin(), xi.end(), 0.f); std::fill(in, in + N, 0.f); std::fill(outL, outL + B, 0.f); std::fill(outR, outR + B, 0.f); std::fill(sa, sa + N, 0.f); std::fill(sb, sb + N, 0.f); at = head = 0; done = 1; }
    void run(float x, float &l, float &r) { l = outL[at]; r = outR[at]; in[B + at] = x; if (++at == B) { at = 0; piece(); } else if (at % 32 == 0) part(parts * (at / 32) / 16); }
private:
    static constexpr int B = 512, N = 1024; Fft fft; int parts = 1, at = 0, head = 0, done = 1; std::vector<float> hr[2], hi[2], xr, xi; float in[N]{}, outL[B]{}, outR[B]{}, sa[N]{}, sb[N]{};      /* sa, sb: left + i right of the piece to come */
    void add(int p, int from) { const int q = ((from - p) % parts + parts) % parts; const float *u = &xr[(size_t)(q * N)], *v = &xi[(size_t)(q * N)], *lr = &hr[0][(size_t)(p * N)], *li = &hi[0][(size_t)(p * N)], *rr = &hr[1][(size_t)(p * N)], *ri = &hi[1][(size_t)(p * N)];
        for (int i = 0; i < N; i++) { const float cr = lr[i] - ri[i], ci = li[i] + rr[i]; sa[i] += u[i] * cr - v[i] * ci; sb[i] += u[i] * ci + v[i] * cr; } }
    void part(int to) { for (; done < to; done++) add(done, head); }      /* what is long past can be laid in little by little: no block has to carry it all */
    void piece() {
        part(parts); float *X = &xr[(size_t)(head * N)], *Y = &xi[(size_t)(head * N)]; std::memcpy(X, in, sizeof in); std::fill(Y, Y + N, 0.f); fft.run(X, Y); std::memmove(in, in + B, B * sizeof(float)); add(0, head);
        fft.run(sb, sa);      /* swapped: the way back */
        for (int i = 0; i < B; i++) { outL[i] = sa[B + i]; outR[i] = sb[B + i]; } std::fill(sa, sa + N, 0.f); std::fill(sb, sb + N, 0.f); done = 1; if (++head == parts) head = 0; }
};
class Stage
{
public:
    float room = .5f;
    void prepare(float s) { sr = s; hall.prepare(s); line.assign((size_t)(s * .42f) + 8, 0.f); e1.band(200, 1400, s); pole = 1 - std::exp(-TAU * 6000 / s); clear(); }
    void clear() { hall.clear(); std::fill(line.begin(), line.end(), 0.f); z1 = z2 = 0; e1.clear(); e2 = e1; p = 0; left = 0; now = room; }
    bool busy() const { return left > 0; }
    void run(float x, bool live, float &l, float &r) {
        if (live) left = (int)(3.6f * sr); else if (left > 0) left--; else { l = r = 0; return; }
        z1 += pole * (x - z1); z2 += pole * (z1 - z2); x = z2; now += (room - now) * .0005f; line[(size_t)p] = x; float hl_, hr_; hall.run(x, hl_, hr_); auto tap = [&](float ms) { int q = p - (int)(ms * .001f * sr); if (q < 0) q += (int)line.size(); return line[(size_t)q]; };
        const float wet = now < .5f ? now * 2 : 1 + (now - .5f) * 2.6f, near_ = std::min(1.f, .25f + now * 1.5f), g = .27f * 1.6f * wet;
        l = x + near_ * (.20f * tap(7.3f) - .15f * tap(13.1f) + .12f * tap(22.7f) + .09f * tap(37.9f)) + g * hl_ + .10f * wet * e1.run(tap(310)); r = x + near_ * (-.19f * tap(9.1f) + .16f * tap(15.7f) + .10f * tap(26.3f) - .08f * tap(41.3f)) + g * hr_ + .10f * wet * e2.run(tap(370)); if (++p == (int)line.size()) p = 0; }
private:
    float sr = 48000, z1 = 0, z2 = 0, pole = .5f, now = .5f; Hall hall; std::vector<float> line; Biquad e1, e2; int p = 0, left = 0;
};
/* follows the loudest peak of the last 40-80 ms, so it stands still under a steady wave (PUSTEKUCHEN) */
struct Guard {
    std::vector<float> d[2]; int at = 0, count = 0, win = 1920; float now = 1, before = 1, to = 1, g = 1, rel = .0001f, ceil = .7f, down = .035f;
    void prepare(float sr, float c) { d[0].assign((size_t)std::max(8.f, sr * .002f), 0.f); d[1] = d[0]; at = count = 0; win = (int)(sr * .04f); now = before = to = g = 1; rel = 1 - std::exp(-1 / (.30f * sr)); down = 1 - std::exp(-1700.f / sr); ceil = c; }
    void run(float &l, float &r) { const float pk = std::max(std::fabs(l), std::fabs(r)), need = pk > ceil ? ceil / pk : 1.f; now = std::min(now, need); if (++count >= win) { count = 0; before = now; now = need; } const float want = std::min(now, before); to = want < to ? want : to + (want - to) * rel; g += (to - g) * down;
        std::swap(l, d[0][(size_t)at]); std::swap(r, d[1][(size_t)at]); if (++at >= (int)d[0].size()) at = 0; l *= g; r *= g; }
};
}
