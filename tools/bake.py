"""The notes for the plugin: every recording as dark tone, bright tone and ground (the fat bottom), three channels, with a loop that closes in step.
   SAX_REF=... python3 bake.py  -> ../res/notes/*.flac, ../dsp/notes.inc"""
from sax import *
import sys
L = library(); out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); rows = []; G = .155
for s in sorted(L, key=lambda s: (s['k'], s['lay'])):
    k = s['k']; X = []
    for d, cap in ((.12, -30), (.95, -24)): e = np.clip((shade(L, k, d) - s['b']) * .9, cap, 7); y = eq(s['x'], e); X.append(y / y[int(.25 * SR):int(min(s['end'], 2.2) * SR)].std())
    end = int(min(s['end'] * .93, 3.7) * SR); mix = .55 * X[0] + .45 * X[1]; g = ground(mix, np.full(len(mix), float(k)), 1.) if k <= 67 else np.zeros(len(mix)); X.append(g); X = np.stack(X)
    f = mix + g; per = SR / hz(k); W = 4096; best = (-9, 0); le = end - W // 2; ref = f[le - W // 2:le + W // 2]; e0 = np.sqrt((ref ** 2).sum())
    lo, hi = int(max(.35, s['rise'] + .15) * SR) + W, int(le - 1.1 * SR)
    if hi < lo + 400: hi = int(le - .5 * SR)
    c = fftconvolve(f[lo - W // 2:hi + W // 2], ref[::-1], 'valid'); n = np.sqrt(np.convolve(f[lo - W // 2:hi + W // 2] ** 2, np.ones(W), 'valid')); q = c / (n * e0 + 1e-9); i = int(np.argmax(q[:hi - lo])); ls = lo + i
    xf = 3072; u = np.linspace(0, 1, xf); u = u * u * (3 - 2 * u); Y = X[:, :le + 8].copy(); Y[:, le - xf:le] = X[:, le - xf:le] * (1 - u) + X[:, ls - xf:ls] * u; Y[:, le:le + 8] = X[:, ls:ls + 8]
    pk = abs(Y).max() * G; name = 'n%02d_%d' % (k, s['lay']); raw = (np.clip(Y.T * G, -.999, .999) * 32767).round().astype('<i2').tobytes()
    subprocess.run(['ffmpeg', '-y', '-v', 'fatal', '-f', 's16le', '-ar', '48000', '-ac', '3', '-i', '-', '-compression_level', '12', out + '/res/notes/' + name + '.flac'], input=raw, check=True)
    rows.append((k, s['lay'], ls, le, int(s['rise'] * SR), name)); print(name, 'loop %.2f..%.2f s, fits %.3f, peak %.2f' % (ls / SR, le / SR, q[i], pk))
open(out + '/dsp/notes.inc', 'w').write('/* made by tools/bake.py: key, strength, loop start, loop end, samples until it stands, name. All at 48 kHz, scaled by GAIN */\nstatic constexpr float GAIN = %gf;\nstruct Note { int key, lay, ls, le, rise; const char *name; };\nstatic const Note NOTES[] = {\n' % G + ''.join('{%d,%d,%d,%d,%d,"%s"},\n' % r for r in rows) + '};\nstatic constexpr int NNOTES = %d;\n' % len(rows))
