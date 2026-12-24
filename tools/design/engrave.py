"""The surface of the deck: two fine cuts along the frame, and the years. python3 engrave.py OUT -> cut.png (depth), wear.png (roughness)
   1416 x 278 panel units from (42, 706), four pixels each"""
import sys, math, numpy as np, cv2
O = sys.argv[1]; S = 4; X0, Y0, W, H = 42, 706, 1416, 278; SS = 2; k = S * SS; rng = np.random.default_rng(5); im = np.zeros((H * k, W * k), 'u1')
def stroke(P, w0, w1, belly=0.):
    """one push of the graver: thin, swelling, thin"""
    P = np.asarray(P); n = len(P)
    for i in range(n - 1):
        t = i / max(1, n - 2); w = (w0 + (w1 - w0) * t + belly * math.sin(math.pi * t)) * (1 + .06 * rng.normal()); a, b = [tuple(int(round((q[j] - (X0, Y0)[j]) * k * 16)) for j in (0, 1)) for q in (P[i], P[i + 1])]; cv2.line(im, a, b, 255, max(1, int(round(w * k))), cv2.LINE_AA, 4)
# right half; the left is its mirror image, cut by the same hand but not the same cuts
def half():
    # the border: two cuts that follow the frame, and a scroll where they meet
    for i, w in ((11, .62), (14.2, .30)):
        R = 16; x0, x1, y0, y1 = 750, X0 + W - i, Y0 + i, Y0 + H - i; P = [(x0, y0), (x1 - R, y0)] + [(x1 - R + R * math.sin(q), y0 + R - R * math.cos(q)) for q in np.linspace(0, math.pi / 2, 14)] + [(x1 - R + R * math.cos(q), y1 - R + R * math.sin(q)) for q in np.linspace(0, math.pi / 2, 14)] + [(x0, y1)]; stroke(P, w, w)
half(); a = im.copy(); im[:] = 0; rng = np.random.default_rng(9); half(); im = np.maximum(a, im[:, ::-1][:, :])
im = cv2.resize(im, (W * S, H * S), interpolation=cv2.INTER_AREA); m = im > 110; d = cv2.distanceTransform(m.astype('u1'), cv2.DIST_L2, 5) / S; h = np.clip(d / 1.0, 0, 1) * 255; cv2.imwrite(O + '/cut.png', np.maximum(cv2.GaussianBlur(h, (0, 0), .7), 0).astype('u1')); cv2.imwrite(O + '/mask.png', im)
Y, X = np.mgrid[0:H * S, 0:W * S].astype('f4') / S
# years of use: fine scratches in every direction, a little rubbed bright where the hand rests, dust along the frame
w = np.zeros((H * S, W * S), 'f4')
for i in range(620): x, y = rng.uniform(0, W * S), rng.uniform(0, H * S); L = rng.exponential(90) + 14; q = rng.normal(0, .55) + (rng.random() < .25) * rng.uniform(-1.5, 1.5); cv2.line(w, (int(x), int(y)), (int(x + L * math.cos(q)), int(y + L * math.sin(q))), float(rng.uniform(.10, .55)), 1, cv2.LINE_AA)
g = cv2.resize(rng.normal(size=(12, 48)).astype('f4'), (W * S, H * S), interpolation=cv2.INTER_CUBIC); g2 = cv2.resize(rng.normal(size=(60, 260)).astype('f4'), (W * S, H * S), interpolation=cv2.INTER_CUBIC); w = .335 + .010 * g + .008 * g2 + .16 * w
e = np.minimum(np.minimum(X, W - X), np.minimum(Y, H - Y)); w += .16 * np.exp(-e / 6); dust = np.zeros_like(w)
for i in range(420): x, y = rng.uniform(0, W), rng.uniform(0, H); r = rng.uniform(.10, .34); (rng.random() < .25 + .75 * math.exp(-min(x, W - x, y, H - y) / 9)) and cv2.circle(dust, (int(x * S), int(y * S)), max(1, int(r * S)), float(rng.uniform(.3, 1)), -1, cv2.LINE_AA)
cv2.imwrite(O + '/wear.png', np.clip(w * 255, 0, 255).astype('u1')); cv2.imwrite(O + '/dust.png', np.clip(cv2.GaussianBlur(dust, (0, 0), .6) * 255, 0, 255).astype('u1'))
