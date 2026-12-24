from sax import *
L = library()
for k, v in ((50, .27), (57, .5), (67, .95)):
    q = [dict(t=.3, d=2., k=k, v=v)]; a = play(q, L, 3, 1, .5); b = play(q, L, 3, 1, 0.); s = slice(int(.8 * SR), int(2.1 * SR)); print(k, v, 'air under tone %.0f dB' % (20 * np.log10((a - b)[s].std() / b[s].std())))
