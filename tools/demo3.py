"""the plugin's engine against the offline player (demo2's notes)"""
import subprocess, sys; from sax import *
W = '/home/claude/work/e'; H = os.path.dirname(os.path.abspath(__file__))
if not os.path.exists(W + '/raw/n44_0.raw') or '-r' in sys.argv:
    os.makedirs(W + '/raw', exist_ok=True)
    for f in glob.glob(H + '/../res/notes/*.flac'): subprocess.run(['ffmpeg', '-y', '-v', 'fatal', '-i', f, '-f', 's16le', W + '/raw/' + os.path.basename(f)[:-5] + '.raw'])
subprocess.run(['g++', '-std=c++17', '-O3', '-march=x86-64-v2', '-ffast-math', '-fno-finite-math-only', '-Wall', H + '/render.cpp', '-o', W + '/render'], check=True)
def render(ev, out='o', rate=48000):
    open(W + '/s.txt', 'w').write(''.join('%f %d %f %f\n' % e for e in sorted(ev, key=lambda e: (e[0], e[1] == 0)))); print(subprocess.run([W + '/render', W + '/raw', W + '/s.txt', W + '/' + out + '.f32', str(rate)], capture_output=True, text=True).stdout.strip()); return np.fromfile(W + '/' + out + '.f32', 'f4').reshape(-1, 3).astype(float)
def score(N, over=.03):
    E = []
    for i, q in enumerate(N): tie = i + 1 < len(N) and N[i + 1].get('tie'); E += [(q['t'], 1, q['k'], q['v']), (q['t'] + q['d'] + (over if tie else 0), 0, q['k'], 0)]
    return E
if __name__ == '__main__':
    src = open(H + '/demo2.py').read(); a = src.index('L = library()'); b = src.index('T = t + 2.4'); exec(src[a:b]); T = t + 2.4
    B = render(score(N), 'after'); np.save(W + '/B.npy', B); dry = play(N, L, T, seed=3); st = club(dry); np.save(W + '/A.npy', np.c_[st, dry][:len(B)]); import pickle; pickle.dump(N, open(W + '/N.pkl', 'wb'))
