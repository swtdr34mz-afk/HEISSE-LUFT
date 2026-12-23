from sax import *
L = library(); N = []; t = .4
for k, v in ((50, .42), (57, .5), (62, .62), (65, .8), (46, .35)): N.append(dict(t=t, d=1.5, k=k, v=v, scoop=.5 if k == 62 else .15)); t += 1.95
t += .5; t1 = t
for i, k in enumerate((50, 52, 53, 55, 57, 58, 60, 62, 60, 57, 53, 50)): d = .30 if i < 11 else 1.2; N.append(dict(t=t, d=d, k=k, v=.48 + .022 * min(i, 7), tie=i > 0)); t += d
t += .9; t2 = t
for ph, rest in (([(.34, 57, .42, .9), (.36, 60, .48), (2.1, 62, .56, .35)], .55), ([(.28, 65, .6, .4), (.26, 64, .56), (.30, 62, .52), (.55, 60, .48), (1.9, 57, .40)], .6),
                 ([(.27, 53, .42, .5), (.27, 57, .5), (.45, 60, .58), (.75, 64, .7), (1.7, 67, .95, .8, .8), (.26, 65, .74), (.26, 64, .64), (.32, 62, .55), (.8, 60, .46)], .5), ([(.38, 53, .36, .4), (.40, 52, .33), (3.0, 50, .27)], .5)):
    for i, q in enumerate(ph): N.append(dict(t=t, d=q[0], k=q[1], v=q[2], tie=i > 0, scoop=q[3] if len(q) > 3 else 0, growl=q[4] if len(q) > 4 else 0)); t += q[0]
    t += rest
log = []; dry = play(N, L, t + 2.2, seed=3, log=log); out = save('/home/claude/work/HEISSE-LUFT-1', club(dry)); print('bound %.1f melody %.1f length %.1f' % (t1, t2, len(out) / SR)); print('in step', np.round(log, 2))
m = out.mean(1); S = abs(np.fft.rfft(m)) ** 2; F = np.fft.rfftfreq(len(m), 1 / SR); print('>5k %.0f dB >8k %.0f dB rms %.1f' % (*[10 * np.log10(S[F > f].sum() / S.sum()) for f in (5000, 8000)], 20 * np.log10(m.std())))
e = 20 * np.log10(rms(dry, 960) + 1e-6); e -= e.max()
for q in N: a, b = int(q['t'] * SR), int((q['t'] + q['d']) * SR); h = e[a + 6000:max(a + 6500, b - 3000)]; print(q['k'], 'v%.2f level %.1f move %.1f dip %.1f' % (q['v'], np.median(h), h.std(), np.median(e[a - 6000:a - 3000]) - e[a - 1500:a + 2500].min() if q.get('tie') else 0), end=' | ')
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
fig, ax = plt.subplots(2, 1, figsize=(22, 13))
for a, (u, v) in zip(ax, ((0, t2 - .3), (t2 - .3, t + 2))): a.specgram(dry[int(u * SR):int(v * SR)] + 1e-9, NFFT=2048, Fs=SR, noverlap=1700, cmap='magma', vmin=-130, vmax=-35); a.set_ylim(0, 5000)
plt.tight_layout(); plt.savefig('/home/claude/work/d1.png', dpi=50)
from scipy.signal import firwin
def cents(q, a, b):
    x = dry[int(a * SR):int(b * SR)]; f = hz(q['k']); n = np.arange(len(x)); w = firwin(2401, 45 / (SR / 2)); best = None
    for h in (1, 2, 3):
        z = fftconvolve(x * np.exp(-2j * np.pi * f * h * n / SR), w, 'same')[1200:-1200]
        if len(z) > 100 and (best is None or abs(z).mean() > best[0]): best = (abs(z).mean(), 1200 * np.log2(1 + np.clip(np.gradient(np.unwrap(np.angle(z))) * SR / 2 / np.pi / (f * h), -.2, .2)))
    return best[1]
print(); 
for q in N:
    if q['d'] > .7: c = cents(q, q['t'] + .3, q['t'] + q['d'] - .03); print(q['k'], 'mean %.0f c, swing %.0f..%.0f' % (np.median(c), np.percentile(c, 5), np.percentile(c, 95)), end=' | ')
# clicks: sudden jumps against the neighbourhood, in the top band only
h = sosfilt(butter(4, 7000, 'high', fs=SR, output='sos'), dry); r = rms(h, 96) / (rms(h, 4800) + 2e-4); k = np.where(r > 5)[0]; print('\nclicks at', sorted({round(i / SR, 2) for i in k})[:30])
