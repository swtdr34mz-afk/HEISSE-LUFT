import pickle; from demo3 import *
A = np.load(W + '/A.npy'); N = pickle.load(open(W + '/N.pkl', 'rb')); subprocess.run(['g++', '-std=c++17', '-O3', '-march=x86-64-v2', '-ffast-math', '-fno-finite-math-only', '-Wall', H + '/render.cpp', '-o', W + '/render'], check=True); B = render(score(N), 'after'); np.save(W + '/B.npy', B)
for nm, y in (('offline', A), ('engine ', B)):
    s = y[:, :2].mean(1); X = abs(np.fft.rfft(s)) ** 2; F = np.fft.rfftfreq(len(s), 1 / SR); print(nm, [round(float(10 * np.log10(X[(F > a) & (F < b)].sum() / X.sum())), 1) for a, b in ((30, 75), (75, 200), (200, 500), (500, 1000), (1000, 2000), (2000, 4000), (4000, 8000))])
if '-t' in sys.argv:      # tuning at three rates, and long notes that loop
    from scipy.signal import firwin
    for rate in (44100, 48000, 96000):
        E = [(0., 2, 6, 0.)]; ks = (44, 47, 51, 56, 60, 65, 70, 76, 83, 88); [E.extend([(.5 + 9 * i, 1, k, .6), (8.5 + 9 * i, 0, k, 0)]) for i, k in enumerate(ks)]; y = render(E, 't', rate); o = []
        for i, k in enumerate(ks):
            x = y[int((1.5 + 9 * i) * rate):int((8.3 + 9 * i) * rate), 2]; best = None
            for h in (1, 2, 3):
                f = hz(k) * h; z = fftconvolve(x * np.exp(-2j * np.pi * f * np.arange(len(x)) / rate), firwin(int(rate * .1) | 1, 20 / (rate / 2)), 'same')[rate // 20:-rate // 20]
                if best is None or abs(z).mean() > best[0]: best = (abs(z).mean(), 1200 * np.log2(1 + np.clip(np.gradient(np.unwrap(np.angle(z))) * rate / 2 / np.pi / f, -.2, .2)), 20 * np.log10(abs(z) + 1e-9).std())
            o.append('%d %.0fc sw%.0f lv%.1f' % (k, np.median(best[1]), best[1].std(), best[2]))
        print(rate, o, abs(y).max().round(2))
