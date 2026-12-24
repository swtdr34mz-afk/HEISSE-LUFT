"""The plugin's pictures from the rendered ones. python3 assets.py DIR(sax0 sax0.5 sax1 panel lit .png) -> ../../res/gui"""
import sys, os, numpy as np
from PIL import Image, ImageDraw
D = sys.argv[1]; R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../res/gui/'); P = Image.open(D + '/panel.png').convert('RGB'); q = P.size[0] / 1500; box = [int(round(v * q)) for v in (50, 44, 1450, 620)]; w, h = box[2] - box[0], box[3] - box[1]; frame = P.crop(box)
Y, X = np.mgrid[0:h, 0:w] / q; v = (1 - .60 * np.exp(-Y / 10) - .30 * np.exp(-X / 8) - .22 * np.exp(-(1400 - X) / 8)) * (1 - .32 * np.clip(np.hypot((X - 720) / 900, (Y - 270) / 420) - .5, 0, 1)); m = Image.new('L', (w * 2, h * 2), 0); ImageDraw.Draw(m).rounded_rectangle((0, 0, w * 2 - 1, h * 2 - 1), int(24 * q), fill=255); m = m.resize((w, h), Image.LANCZOS)
for i, n in enumerate(('0', '0.5', '1')):
    a = np.asarray(Image.open(D + '/sax%s.png' % n).convert('RGB').resize((w, h), Image.LANCZOS)).astype('f4') * v[..., None]; o = frame.copy(); o.paste(Image.fromarray(np.clip(a, 0, 255).astype('u1')), (0, 0), m); o.save(R + 'sax%d.jpg' % i, quality=91, subsampling=0)
P.save(R + 'panel.jpg', quality=91, subsampling=0); L = Image.open(D + '/lit.png').convert('RGB'); L.save(R + 'lit.jpg', quality=94, subsampling=0); print(P.size, (w, h), L.size)
