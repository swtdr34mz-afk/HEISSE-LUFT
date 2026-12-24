/* a score as sound, without the plugin: render NOTESDIR(raw) score.txt out.f32 [rate]; a line: time type a b (1 on key vel, 0 off key, 2 set knob value (7: ROOM), 3 pressure x) */
#include "../dsp/room.h"
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <string>
static double cpu() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1e3 + t.tv_nsec * 1e-6; }
int main(int c, char **v)
{
    std::vector<std::vector<int16_t>> d(hl::NNOTES); hl::Data dt[hl::NNOTES]; for (int i = 0; i < hl::NNOTES; i++) { FILE *f = fopen((std::string(v[1]) + "/" + hl::NOTES[i].name + ".raw").c_str(), "rb"); fseek(f, 0, SEEK_END); d[i].resize(ftell(f) / 2); rewind(f); if (fread(d[i].data(), 2, d[i].size(), f) == 0) return 2; fclose(f); dt[i] = { d[i].data(), (int)d[i].size() / 3 }; }
    const float sr = c > 4 ? (float)atof(v[4]) : 48000; hl::Player p; hl::Stage s; p.prepare(sr, dt); s.prepare(sr); struct E { double t; int k; float a, b; }; std::vector<E> e; double t, a, b; int k; FILE *f = fopen(v[2], "r"); while (fscanf(f, "%lf %d %lf %lf", &t, &k, &a, &b) == 4) e.push_back({ t, k, (float)a, (float)b }); fclose(f);
    const double end = e.back().t + 9; size_t i = 0; std::vector<int> held; std::vector<float> vel(128); FILE *g = fopen(v[3], "wb"); double worst = 0, sum = 0; float m[64]; const long n = (long)(end * sr);
    for (long q = 0; q < n; q += 64) { const double t0 = cpu();
        while (i < e.size() && e[i].t * sr <= q) { auto &x = e[i++]; if (x.k == 1) { held.push_back((int)x.a); vel[(int)x.a] = x.b; p.noteOn((int)x.a, x.b, 1); } else if (x.k == 0) { held.erase(std::remove(held.begin(), held.end(), (int)x.a), held.end()); if (held.empty()) p.noteOff(); } else if (x.k == 3) p.push = x.a; else if (x.a > 6.5f) s.room = x.b; else (&p.s.bottom)[(int)x.a] = x.b; }
        p.render(m, 64); for (int j = 0; j < 64; j++) { float l, r; s.run(m[j], p.sounding(), l, r); float o[3] = { l, r, m[j] }; fwrite(o, 4, 3, g); } const double ms = cpu() - t0; worst = std::max(worst, ms); sum += ms; }
    fclose(g); printf("cpu %.2f %%, worst block of 64: %.2f ms (has %.2f)\n", sum / (end * 10), worst, 64000 / sr); return 0;
}
