"""the old ROOFTOP and NIGHT RAIN, for which the city was built behind ROOM's upper half: single notes, then a bound line; demo4.py OLD_REPO"""
import subprocess, sys; from sax import *
W = '/home/claude/work/e'; H = os.path.dirname(os.path.abspath(__file__))
OLD = (.36, .72, .30, .78, .66, .46, .56, .56); NEW = (.52, .50, .56, .14, .52, .60, .70, .90)
def notes(t):
    E = []
    for k, v, d in ((50, .5, 1.6), (57, .6, 1.8)): E += [(t, 1, k, v), (t + d, 0, k, 0)]; t += d + .5
    line = ((57, .5, .5), (60, .58, .5), (62, .66, 1.9), (60, .55, .35), (57, .5, .35), (53, .5, .9), (55, .52, .45), (50, .5, 2.6))
    for i, (k, v, d) in enumerate(line): E += [(t, 1, k, v), (t + d + (.03 if i < len(line) - 1 else 0), 0, k, 0)]; t += d
    return E
def render(root, knobs, out):
    subprocess.run(['g++', '-std=c++17', '-O3', '-march=x86-64-v2', '-ffast-math', '-fno-finite-math-only', '-Wall', H + '/render.cpp' if root == H + '/..' else root + '/tools/render.cpp', '-o', W + '/' + out], check=True)
    E = [(0, 2, i, k) for i, k in enumerate(knobs)] + notes(1.0); open(W + '/s4.txt', 'w').write(''.join('%f %d %f %f\n' % e for e in sorted(E, key=lambda e: (e[0], e[1] == 0))))
    print(out, subprocess.run([W + '/' + out, W + '/raw', W + '/s4.txt', W + '/' + out + '.f32'], capture_output=True, text=True).stdout.strip()); return np.fromfile(W + '/' + out + '.f32', 'f4').reshape(-1, 3).astype(float)
if __name__ == '__main__':
    A = render(sys.argv[1], OLD, 'old4'); B = render(H + '/..', NEW, 'new4'); np.save(W + '/old4.npy', A); np.save(W + '/new4.npy', B)
    r = lambda x: 20 * np.log10(np.sqrt((x ** 2).mean()) + 1e-12); s = 48000
    for n, x in (('old', A), ('new', B)):
        end = int((1 + 2.1 + 2.3 + 7.55) * s); p = slice(s, end); print(n, 'playing %.1f dB, dry %.1f, wet-dry %.1f, peak %.2f' % (r(x[p, :2]), r(x[p, 2]), r(x[p, :2] - x[p, 2:]), abs(x[:, :2]).max()), 'after the end:', ['%.0f' % r(x[end + int(d * s):end + int((d + .3) * s), :2]) for d in (.3, 1, 2, 3, 4, 5, 6, 7) if end + (d + .3) * s < len(x)])
        q = x[end + s:end + 3 * s, 0]; F = abs(np.fft.rfft(q * np.hanning(len(q)))) ** 2; f = np.fft.rfftfreq(len(q), 1 / s); print('  tail bands', ['%d-%d %.0f' % (a, b, 10 * np.log10(F[(f >= a) & (f < b)].sum() / F.sum() + 1e-12)) for a, b in ((60, 150), (150, 500), (500, 1500), (1500, 4000), (4000, 9000))])
