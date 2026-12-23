"""HEISSE LUFT - the player, offline proof. Real notes (VCSL tenor saxophone, CC0), moved by one breath:
one pitch curve and one breath curve per phrase; every recording enters in step with the wave that already sounds."""
import glob, re, subprocess, os, sys, numpy as np
from scipy.signal import fftconvolve, butter, sosfilt, sosfiltfilt
from scipy.io import wavfile
SR = 48000
REF = os.environ.get('SAX_REF', '/home/claude/ref/tenor')
NN = {n: i for i, n in enumerate(['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'])}
OCT = np.array([60, 110, 180, 300, 480, 750, 1200, 1900, 3000, 5000, 8000.])
hz = lambda k: 440 * 2 ** ((k - 69) / 12)
def smo(u): u = np.clip(u, 0, 1); return u * u * (3 - 2 * u)
def rms(x, n): return np.sqrt(np.maximum(np.convolve(x * x, np.ones(n) / n, 'same'), 0))
def bands(x):
    X = abs(np.fft.rfft(x * np.hanning(len(x)), 1 << 17)) ** 2; F = np.fft.rfftfreq(1 << 17, 1 / SR)
    return np.array([10 * np.log10(X[(F > c / 1.35) & (F < c * 1.35)].sum() + 1e-9) for c in OCT])
def eq(y, g):
    n = len(y); Y = np.fft.rfft(y, n + 9600); F = np.fft.rfftfreq(n + 9600, 1 / SR)
    return np.fft.irfft(Y * 10 ** (np.interp(np.log(np.maximum(F, 1)), np.log(OCT), g) / 20), n + 9600)[:n]
def library():
    L = []
    for p in sorted(glob.glob(REF + '/Non-Vibrato/*.wav')):
        m = re.search(r'Main_([A-G]#?)(\d)_vl(\d)', p); k = NN[m[1]] + 12 * (int(m[2]) + 2)
        x = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'quiet', '-i', p, '-f', 'f32le', '-ac', '1', '-ar', '48000', '-'], capture_output=True).stdout, 'f4').astype(float)
        x = sosfiltfilt(butter(2, hz(k) * .6, 'high', fs=SR, output='sos'), x)
        g = rms(x, 480); t = np.percentile(g, 85); on = max(0, int(np.argmax(g > .12 * t)) - 240); x = x[on:]; g = g[on:]
        end = np.where(g > .45 * t)[0].max() / SR; q = x[int(.25 * SR):int(min(end, 2.2) * SR)]; x = x / q.std()
        b = bands(q / q.std()); b -= 10 * np.log10((10 ** (b / 10)).sum()); rise = np.argmax(g > .8 * t) / SR
        L.append(dict(k=k, lay=int(m[3]) - 2, x=x, end=end, b=b, rise=rise, name=os.path.basename(p)))
    return L
def shade(L, k, dyn):
    """colour at this key and strength, evened out over the neighbours; under .4 it turns into subtone"""
    m = [np.average([s['b'] for s in L if s['lay'] == l], axis=0, weights=[np.exp(-((s['k'] - k) / 2.6) ** 2) for s in L if s['lay'] == l]) for l in (0, 1)]
    o = m[0] + (m[1] - m[0]) * np.clip((dyn - .4) / .5, 0, 1.15)
    return o - max(0, .4 - dyn) / .4 * 5.5 * np.maximum(0, np.log2(OCT / (hz(k) * 1.6)))
def play(N, L, secs, seed=1, air=.5, scoopy=1., log=None):
    """N: dicts t,d,k,v and optional tie (bound to the one before), scoop (semitones), growl 0..1, fall (semitones), vib 0..1"""
    rng = np.random.default_rng(seed); y = np.zeros(int(secs * SR)); used = []; P = []
    for q in N: (P[-1].append(q) if q.get('tie') and P else P.append([q]))
    walk = lambda t, step: np.interp(t, np.arange(0, t[-1] + 2 * step, step), rng.normal(size=len(np.arange(0, t[-1] + 2 * step, step))))
    for ph in P:
        lead = .05; a0 = ph[0]['t'] - lead; L_ = ph[-1]['t'] + ph[-1]['d'] - a0; tail = .30; n = int((L_ + tail) * SR); t = np.arange(n) / SR
        K = np.full(n, float(ph[0]['k'])); V = np.full(n, float(ph[0]['v'])); D = np.ones(n); G = np.zeros(n); vb = np.zeros(n)
        for u, q in zip(ph, ph[1:]):
            at = q['t'] - a0; leap = q['k'] - u['k']; w = (.016 + .0012 * abs(leap)) * (.8 + .5 * rng.random()); K += leap * smo((t - at + w / 2) / w); V += (q['v'] - u['v']) * smo((t - at + .05) / .13)
            D *= 1 - (.14 + .022 * min(9, abs(leap))) * (.7 + .6 * rng.random()) * np.exp(-((t - at) / (.013 + .004 * rng.random())) ** 2)
        phs = 2 * np.pi * np.cumsum(4.75 * (1 + .05 * walk(t, .3))) / SR
        for i, q in enumerate(ph):
            a = q['t'] - a0; b = a + q['d']; sc = q.get('scoop', 0) * scoopy
            if sc: K -= sc * np.exp(-np.clip(t - a, 0, 9) / (.055 + .02 * rng.random())) * smo((t - a + .03) / .03) * (t < b)
            # the jaw: comes late, grows, mostly below the note
            vb += q.get('vib', 1) * smo((t - a - .42) / .9) * smo((b - t) / .06) * (q['d'] > .8)
            V += .10 * np.sin(np.pi * np.clip((t - a) / max(q['d'], .1), 0, 1)) * (q['d'] > .8)
            if q.get('growl'): G += q['growl'] * smo((t - a - .10) / .25) * smo((b - t) / .12)
        s_ = np.sin(phs) + .15 * np.sin(2 * phs + .6); dep = vb * (1 + .22 * walk(t, .25)); K += dep * (.17 * s_ - .06) + .022 * walk(t, .19) + .010 * walk(t, .045)
        fall = ph[-1].get('fall', .5); K -= fall * smo((t - L_ + .04) / .28)
        V = np.clip(V + .035 * walk(t, .33) + dep * .055 * s_, .02, 1.1)
        dark = np.zeros(n); bright = np.zeros(n)
        for i, q in enumerate(ph):
            a = q['t'] - a0; b = a + q['d']; last = i == len(ph) - 1; lp = .026 * (.8 + .5 * rng.random()); s0 = a - lp if i else a - .012; s1 = min(n / SR, b + (lp * 1.4 if not last else tail)); i0, i1 = int(s0 * SR), int(s1 * SR)
            s = min(L, key=lambda s: abs(s['k'] - q['k']) * 3 + (0 if s['lay'] == (q['v'] > .62) else 2.4) + (s['name'] in used[-2:]) * 2.5); used.append(s['name'])
            cum = np.cumsum(2 ** ((K[i0:i1] - s['k']) / 12)); ref = s['b']; lo = np.clip((shade(L, q['k'], .12) - ref) * .9, -30, 7); hi = np.clip((shade(L, q['k'], .95) - ref) * .9, -24, 7)
            skip = 0
            if i:
                per = SR / hz(s['k']); m = int(lp * 2 * SR); was = (dark + bright)[i0:i0 + m]; best = -9; base = (max(.16, s['rise'] + .06) + .07 * rng.random()) * SR
                for c in np.arange(0, per, per / 64):
                    z = np.interp(base + c + cum[:m], np.arange(len(s['x'])), s['x']); z = (z * was).sum() / np.sqrt((z * z).sum() * (was * was).sum() + 1e-12)
                    if z > best: best, skip = z, base + c
                if log is not None: log.append(best)
            lim = min(s['end'] * SR, len(s['x']) - 2); pos = skip + cum; A, B = .35 * lim, .9 * lim; ov = pos > B
            if ov.any(): r = (pos - B) % (2 * (B - A)); pos = np.where(ov, np.where(r < B - A, B - r, A + r - (B - A)), pos)
            out = []
            for e in (lo, hi): xs = eq(s['x'], e); xs = xs / xs[int(.25 * SR):int(min(s['end'], 2.2) * SR)].std(); out.append(np.interp(pos, np.arange(len(xs)), xs))
            tt = np.arange(i1 - i0) / SR + s0
            u = smo((tt - (a - lp)) / (2 * lp)) if i else smo((tt - a + .012) / (.05 - .035 * min(1, q['v'])))
            if i: dark[i0:i1] *= 1 - u; bright[i0:i1] *= 1 - u
            dark[i0:i1] += out[0] * u; bright[i0:i1] += out[1] * u
        br = np.clip((V - .12) / .83, 0, 1.05); tone = dark * (1 - br) + bright * br
        # growl: the throat sings against the reed
        if G.max() > 0:
            f = hz(K) * .5 * 1.06; gp = 2 * np.pi * np.cumsum(f * (1 + .03 * walk(t, .02))) / SR; m = .5 + .5 * np.sin(gp + .5 * np.sin(gp)); tone = tone * (1 - .50 * G * m * (1 + .2 * walk(t, .015))); tone = tone * (1 - .5 * G) + .5 * G * 1.25 * np.tanh(1.5 * tone) 
        env = np.where(t > L_, np.exp(-(t - L_) / (.045 + .05 * (1 - ph[-1]['v']))), 1.); amp = 10 ** (-15 * (1 - V) / 20)
        # the air: before the tone, in the tone (chopped by the reed), after it. No hiss on top
        ns = rng.normal(size=n); w1 = sosfilt(butter(1, [420, 1500], 'band', fs=SR, output='sos'), ns); w2 = sosfilt(butter(2, [1500, 3300], 'band', fs=SR, output='sos'), ns); w = w1 / w1.std() * .6 + w2 / w2.std() * .42
        lung = smo(t / .05) * np.where(t > L_ + .05, np.exp(-(t - L_ - .05) / .07), 1); wave = np.sin(2 * np.pi * np.cumsum(hz(K)) / SR); aa = (.010 + .026 * np.clip(.75 - V, 0, 1)) * (1 + .22 * walk(t, .09)) * (1 + .45 * wave) * (1 + 1.3 * np.exp(-((t - lead) / .05) ** 2))
        z = tone * amp * env * D + 2 * air * aa * lung * w
        z[-480:] *= np.linspace(1, 0, 480); p = int(a0 * SR); p0 = max(0, -p); z = z[p0:len(y) - p]; y[p + p0:p + p0 + len(z)] += z
    return y
def club(y, wet=.20, seed=5, t60=1.9):
    """a dark, empty room at night"""
    rng = np.random.default_rng(seed); n = int(2.6 * SR); t = np.arange(n) / SR; o = []
    y = eq(y, np.array([-3, 0, 1.5, 1, 0, 0, 0, 0, -1.5, -4, -9.]))
    for c in (0, 1):
        ir = np.zeros(n)
        for lo, hi, T in ((120, 500, 1.15), (500, 1600, 1.), (1600, 4000, .62)): ir += sosfilt(butter(2, [lo, hi], 'band', fs=SR, output='sos'), rng.normal(size=n)) * 10 ** (-3 * t / (t60 * T))
        ir *= smo((t - .018) / .03); ir /= np.sqrt((ir ** 2).sum()); er = np.zeros(4000)
        for ms, g in (((7.3, .20), (13.1, -.15), (22.7, .12), (37.9, .09)) if c == 0 else ((9.1, -.19), (15.7, .16), (26.3, .10), (41.3, -.08))): er[int(ms * 48)] = g
        o.append(y + fftconvolve(y, er)[:len(y)] + wet * 1.6 * fftconvolve(y, ir)[:len(y)])
    return np.stack(o, 1)
def save(path, y, peak=-3.):
    y = y / abs(y).max() * 10 ** (peak / 20); wavfile.write(path + '.wav', SR, (y * 32767).astype('i2')); subprocess.run(['ffmpeg', '-y', '-v', 'quiet', '-i', path + '.wav', '-b:a', '256k', path + '.mp3']); return y
