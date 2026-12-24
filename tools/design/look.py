"""The whole look as one picture. python3 look.py DIR(sax.png, look.png) OUT.png"""
import sys, os, numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
D, OUT = sys.argv[1:3]; here = os.path.dirname(os.path.abspath(__file__)); P = Image.open(D + '/look.png').convert('RGB'); q = P.size[0] / 1500; b = [int(round(v * q)) for v in (50, 44, 1450, 620)]
w = Image.open(D + '/sax.png').convert('RGB').resize((b[2] - b[0], b[3] - b[1]), Image.LANCZOS); g = np.asarray(w).astype('f4'); h_, w_ = g.shape[:2]; Y, X = np.mgrid[0:h_, 0:w_] / q
g *= (1 - .60 * np.exp(-Y / 10) - .30 * np.exp(-X / 8) - .22 * np.exp(-(1400 - X) / 8))[..., None]; g *= (1 - .32 * np.clip(np.hypot((X - 720) / 900, (Y - 270) / 420) - .5, 0, 1))[..., None]      # it lies deep in the case
m = Image.new('L', (w_ * 2, h_ * 2), 0); ImageDraw.Draw(m).rounded_rectangle((0, 0, w_ * 2 - 1, h_ * 2 - 1), int(12 * q * 2), fill=255); P.paste(Image.fromarray(np.clip(g, 0, 255).astype('u1')), b[:2], m.resize((w_, h_), Image.LANCZOS))
F = lambda n, s: ImageFont.truetype(here + '/fonts/' + n + '.ttf', int(s * q)); A = (255, 178, 92, 255); lay = Image.new('RGBA', P.size, (0, 0, 0, 0)); d = ImageDraw.Draw(lay)
d.text((1284 * q, 666 * q), 'INIT', font=F('Barlow-SemiBold', 19), fill=A, anchor='mm'); d.rounded_rectangle([1378 * q, 655 * q, 1424 * q, 677 * q], 4 * q, outline=A, width=max(1, int(1.2 * q))); d.text((1401 * q, 666 * q), 'SAVE', font=F('Barlow-SemiBold', 12.5), fill=A, anchor='mm')
for s, x in ((-1, 1126), (1, 1444)): d.polygon([((x + s * 5) * q, 666 * q), ((x - s * 4) * q, 660 * q), ((x - s * 4) * q, 672 * q)], fill=A)
for x in (334, 370): d.ellipse([(x - 12) * q, 654 * q, (x + 12) * q, 678 * q], outline=A, width=max(1, int(1.5 * q)))
d.text((334 * q, 666 * q), '?', font=F('Barlow-Bold', 16), fill=A, anchor='mm'); c = lambda x, y: ((370 + x) * q, (666 + y) * q); d.rounded_rectangle([*c(-6, -4.5), *c(3, 4.5)], 2 * q, fill=A); d.arc([*c(.6, -3.2), *c(6.6, 2.6)], -95, 95, fill=A, width=max(1, int(1.6 * q)))
P = Image.alpha_composite(P.convert('RGBA'), lay.filter(ImageFilter.GaussianBlur(5 * q))); P = Image.alpha_composite(P, lay)
t = Image.open(here + '/../../res/swtdr34mz-tag.png').convert('RGBA'); th = int(24 * q); t = t.resize((int(t.size[0] * th / t.size[1]), th), Image.LANCZOS); P.alpha_composite(t, (int(58 * q), int(654 * q))); P.convert('RGB').save(OUT)
