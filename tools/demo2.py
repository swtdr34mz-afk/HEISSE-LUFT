"""before (the first version) and after, the same notes"""
import sys; sys.path.insert(0, '/tmp')
import importlib.util, sax, numpy as np
from sax import *
sp = importlib.util.spec_from_file_location('sax1', sys.argv[1] if len(sys.argv) > 1 else 'sax_round1.py'); one = importlib.util.module_from_spec(sp); sp.loader.exec_module(one)
L = library(); N = []; t = .5
for k, v in ((53, .5), (50, .5), (48, .52), (46, .52), (44, .5)): N.append(dict(t=t, d=1.25, k=k, v=v, scoop=.2)); t += 1.5
t += .35; marks = [t]
for i, k in enumerate((57, 55, 53, 52, 50, 48, 46, 45)): d = .30 if i < 7 else 1.5; N.append(dict(t=t, d=d, k=k, v=.60 - .012 * i, tie=i > 0)); t += d
t += .8; marks.append(t)
for ph, rest in (([(.34, 45, .42, .6), (.36, 50, .5), (2.0, 53, .58, .3)], .55), ([(.27, 57, .55, .5), (.27, 60, .62), (.7, 64, .74), (1.7, 65, .98, .8, .8), (.26, 62, .72), (.30, 57, .58), (.8, 55, .48)], .55), ([(.36, 53, .42, .4), (.40, 48, .40), (3.0, 46, .40)], .4)):
    for i, q in enumerate(ph): N.append(dict(t=t, d=q[0], k=q[1], v=q[2], tie=i > 0, scoop=q[3] if len(q) > 3 else 0, growl=q[4] if len(q) > 4 else 0)); t += q[0]
    t += rest
T = t + 2.4; log = []
A = one.club(one.play(N, L, T, seed=3)); dry = play(N, L, T, seed=3, log=log); B = club(dry)
sx = lambda y: bp(y.mean(1), 300, 2000).std()          # the same saxophone level, so louder is not mistaken for better
B *= sx(A) / sx(B); full = np.concatenate([A, np.zeros((int(.8 * SR), 2)), B]); out = save('/home/claude/work/HEISSE-LUFT-2', full)
print('after starts %.1f, marks' % (T + .8), np.round(marks, 1), 'T %.1f total %.1f' % (T, len(out) / SR)); print('in step', np.round(np.median(log), 2), np.round(min(log), 2))
F = lambda x: np.fft.rfftfreq(len(x), 1 / SR)
for n, y in (('before', out[:len(A)]), ('after', out[-len(B):])):
    m = y.mean(1); print(n, 'peak %.2f rms %.1f >5k %.0f dB' % (abs(y).max(), 20 * np.log10(m.std()), 10 * np.log10((abs(np.fft.rfft(m)) ** 2)[F(m) > 5000].sum() / (abs(np.fft.rfft(m)) ** 2).sum())), end=' | ')
    for q in N[:5]: x = m[int((q['t'] + .25) * SR):int((q['t'] + 1.15) * SR)]; X = abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2; f = F(x); print(q['k'], '%.1f dB, <75Hz %.0f, 75-200 %.0f' % (20 * np.log10(x.std()), *[10 * np.log10(X[(f > a) & (f < b)].sum() / X.sum()) for a, b in ((30, 75), (75, 200))]), end=' | ')
    print()
h = sosfilt(butter(4, 7000, 'high', fs=SR, output='sos'), dry); r = rms(h, 96) / (rms(h, 4800) + 3e-4); print('clicks', sorted({round(i / SR, 2) for i in np.where(r > 5)[0]})[:20], 'dc %.4f' % dry.mean(), 'finite', np.isfinite(out).all())
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
fig, ax = plt.subplots(2, 1, figsize=(22, 13))
for a, y in zip(ax, (A, B)): a.specgram(y.mean(1) + 1e-9, NFFT=4096, Fs=SR, noverlap=3400, cmap='magma', vmin=-130, vmax=-35); a.set_ylim(0, 3000)
plt.tight_layout(); plt.savefig('/home/claude/work/d2.png', dpi=50)
