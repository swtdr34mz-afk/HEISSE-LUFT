"""The saxophone, close (14 x 5.76 units): satin silver, polished gold. python3 sax.py OUT PERCENT SAMPLES [x y w h of a part, in 1400 x 576]"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
out, pct, spp = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); DOWN = float(os.environ.get('DOWN', 0));      # DOWN: 0 all keys up, 1 all pressed
s = C.reset(4); W, H = 14., 5.76
def satin(name, col, rough, an):
    """metal rubbed round the tube with fine wool"""
    m = mat(name, col, rough, 1, .05, 70, .05, stretch=(26, 1, 1), aniso=an); return m
silver = satin('silver', (.42, .415, .42), .30, .35); bright = mat('bright', (.62, .61, .61), .13, 1, .02, 40, .04); gold = mat('gold', (1., .66, .25), .10, 1, .004, 30, .03); goldw = mat('goldw', (.90, .57, .21), .17, 1, .04, 60, .06); nick = mat('nick', (.075, .072, .075), .11, 1, .0, 40, .03)
steel = mat('steel', (.05, .06, .08), .3, 1, rvar=0); pearl = mat('pearl', (.66, .64, .60), .16, 0, .10, 7, .05, coat=1)
def nacre():
    nt = pearl.node_tree; b = nt.nodes['Principled BSDF']; n = nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = 5; n.inputs['Detail'].default_value = 3; n.inputs['Distortion'].default_value = 2.2; tc = nt.nodes.new('ShaderNodeNewGeometry'); nt.links.new(tc.outputs['Position'], n.inputs['Vector']); c = nt.nodes.new('ShaderNodeValToRGB'); e = c.color_ramp.elements
    e[0].position = .30; e[0].color = (.50, .30, .30, 1); e[1].position = .72; e[1].color = (.62, .62, .56, 1)
    for p, q in ((.43, (.60, .58, .54, 1)), (.52, (.28, .42, .40, 1)), (.60, (.66, .56, .50, 1))): x = e.new(p); x.color = q
    nt.links.new(n.outputs['Fac'], c.inputs['Fac']); nt.links.new(c.outputs[0], b.inputs['Base Color'])
nacre()
pad = mat('pad', (.20, .085, .030), .70, 0, .5, 40, sheen=.2); cork = mat('cork', (.30, .17, .08), .9, 0, .7, 70); hole = mat('hole', (.004, .004, .005), .6); cut = mat('cut', (.10, .10, .105), .5, 1, rvar=0)
def path(P, n=220):
    """Catmull-Rom through (x, y, z, r)"""
    P = [Vector(p) for p in P]; o = []; P = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; m = len(P) - 3
    for i in range(n + 1):
        u = i / n * m; k = min(int(u), m - 1); t = u - k; a, b, c, d = P[k:k + 4]; o.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return o
def frame(Q, i):
    a, b = Q[max(0, i - 1)], Q[min(len(Q) - 1, i + 1)]; t = Vector((b[0] - a[0], b[1] - a[1], b[2] - a[2])).normalized(); u = Vector((0, 0, 1)); n = u.cross(t).normalized(); return Vector(Q[i][:3]), t, n, t.cross(n)
def sweep(Q, m, seg=96, name='tube'):
    bm = bmesh.new(); R = []
    for i in range(len(Q)):
        p, t, n, u = frame(Q, i); r = Q[i][3]; R.append([bm.verts.new(p + r * (math.cos(2 * math.pi * j / seg) * n + math.sin(2 * math.pi * j / seg) * u)) for j in range(seg)])
    for a, b in zip(R, R[1:]):
        for j in range(seg): bm.faces.new((a[j], a[(j + 1) % seg], b[(j + 1) % seg], b[j]))
    bm.normal_update(); me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); return link(me, name, m, smooth=True)
def wire(P, r, m, cyc=False, name='wire'):
    cu = bpy.data.curves.new(name, 'CURVE'); cu.dimensions = '3D'; cu.bevel_depth = r; cu.bevel_resolution = 6; cu.use_fill_caps = True; sp = cu.splines.new('BEZIER'); sp.bezier_points.add(len(P) - 1); sp.use_cyclic_u = cyc
    for b, p in zip(sp.bezier_points, P): b.co = p[:3]; b.handle_left_type = b.handle_right_type = 'AUTO'; b.radius = p[3] if len(p) > 3 else 1
    cu.materials.append(m); o = bpy.data.objects.new(name, cu); C.sc.collection.objects.link(o); return o
def seat(Q, i, a):
    """a place on the tube: a = 0 towards the top of the picture, 90 towards us"""
    p, t, n, u = frame(Q, i); 
    if n.y < 0: n = -n
    d = (math.cos(math.radians(a)) * n + math.sin(math.radians(a)) * Vector((0, 0, 1))).normalized(); return p, t, d, Q[i][3]
def put(me, pos, d, name='key'):
    o = link(me, name, None, pos); o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler(); return o

from mathutils import Matrix
def strap(P, m, up=None, seg=14, steps=26):
    """an arm of forged brass: (point, width, height) along a smooth way, rounded on top"""
    Q = path([(*p, w) for p, w, h in P], steps); Hh = path([(h, 0, 0, 0) for p, w, h in P], steps); bm = bmesh.new(); R = []
    for i in range(len(Q)):
        a, b = Q[max(0, i - 1)], Q[min(len(Q) - 1, i + 1)]; t = Vector((b[0] - a[0], b[1] - a[1], b[2] - a[2])).normalized(); u = (up or Vector((0, 0, 1))); n = u.cross(t).normalized(); u = t.cross(n); p = Vector(Q[i][:3]); w, h = Q[i][3], Hh[i][0]
        R.append([bm.verts.new(p + n * w * math.copysign(abs(math.cos(x)) ** .75, math.cos(x)) + u * h * math.copysign(abs(math.sin(x)) ** .85, math.sin(x))) for x in [2 * math.pi * j / seg for j in range(seg)]])
    for a, b in zip(R, R[1:]):
        for j in range(seg): bm.faces.new((a[j], a[(j + 1) % seg], b[(j + 1) % seg], b[j]))
    bm.faces.new(R[0][::-1]); bm.faces.new(R[-1]); bm.normal_update(); me = bpy.data.meshes.new('arm'); bm.to_mesh(me); bm.free(); o = link(me, 'arm', m, smooth=True); md = o.modifiers.new('s', 'SUBSURF'); md.levels = md.render_levels = 1; return o
# ---- the tube, wide and close, and the bell above it on the right
AX = -.42
body = path([(-8, AX + .10, 0, 1.16), (-4, AX + .06, 0, 1.31), (0, AX, 0, 1.46), (4, AX - .06, 0, 1.61), (8, AX - .12, 0, 1.76)], 320); sweep(body, silver, 256)
bell = path([(9, 3.28, -.1, 1.68), (6, 3.28, -.1, 1.72), (4, 3.32, -.1, 1.82), (2.4, 3.42, -.06, 2.02), (1.2, 3.58, .02, 2.36), (.45, 3.74, .12, 2.80), (.12, 3.84, .20, 3.20)], 260); sweep(bell, silver, 256)
ix = lambda Q, x: min(range(len(Q)), key=lambda i: abs(Q[i][0] - x))
def at(x, a, h=0, Q=None):
    p, t, d, R = seat(Q or body, ix(Q or body, x), a); return p + d * (R + h), d, R
def post(x, a, h, r=.085, m=nick, Q=None, spring=0):
    """a turned foot, a waist and a ball that holds the rod"""
    b, d, R = at(x, a, -.02, Q); put(lathe([(r * 1.9, 0), (r * 1.95, .02), (r * 1.7, .045), (r * 1.15, .06), (r * .80, .11), (r * .68, h * .45), (r * .72, h - r * 1.25), (r * 1.02, h - r * 1.0), (r * 1.22, h - r * .5), (r * 1.28, h), (r * 1.20, h + r * .5), (r * .92, h + r * .95), (r * .45, h + r * 1.22), (.002, h + r * 1.28)], m, 56), b, d, 'post')
    if spring: q = b + d * (h * .72); wire([(*q,), (*(q + Vector((spring * .5, .0, .02))),), (*(q + Vector((spring, -.03, .05))),)], .008, steel)
def rail(x0, x1, a, h, r, stops, m=gold, gaps=(), Q=None, pm=nick):
    """a rod on posts, made of tubes with fine gaps between them; a screw in each end"""
    f = lambda x: at(x, a, h, Q)[0]; e = [x0] + sorted(gaps) + [x1]
    for u, v in zip(e, e[1:]):
        g = .012; p, q = f(u + g), f(v - g); L = (q - p).length; put(lathe([(r * .86, 0), (r, .012), (r, L - .012), (r * .86, L)], m, 48), p, (q - p).normalized(), 'rod')
    for k, x in enumerate(stops): post(x, a, h, r * .98, pm, Q, .75 if k % 2 == 0 else -.75)
    return f
def collar(f, x, r, w=.05, m=gold): p, q = f(x - w), f(x + w); put(lathe([(r * 1.0, 0), (r * 1.22, .010), (r * 1.26, w), (r * 1.22, 2 * w - .010), (r * 1.0, 2 * w)], m, 48), p, (q - p).normalized(), 'collar')
def cup(x, a, r, f=None, rx=None, lift=.10, Q=None, m=gold, side=-1, hr=.10):
    """tone hole, pad, cup, and its arm from the rod: over the rim to the middle"""
    b, d, R = at(x, a, 0, Q); lift = .05 + .20 * (1 - DOWN); h0 = R - math.sqrt(R * R - (r * .84) ** 2); base = b - d * h0; top = b + d * (.10 + lift)
    put(lathe([(r * .86, -.05), (r * .86, h0 + .085), (r * .84, h0 + .10), (r * .80, h0 + .10), (r * .79, h0 + .06), (r * .79, -.02)], silver, 128), base, d, 'chim'); put(lathe([(r * .79, h0 + .0), (.002, h0)], hole, 48), base, d, 'h')
    put(lathe([(r * .90, -.050), (r * .95, -.030), (r * .95, .01), (.002, .01)], pad, 128), top, d, 'pad')
    put(lathe([(r * .955, -.012), (r * .985, -.012), (r * 1.0, .004), (r * 1.0, .085), (r * .985, .108), (r * .95, .122), (r * .80, .136), (r * .50, .150), (r * .24, .156), (.002, .158)], m, 200), top, d, 'cup'); c = top + d * .155
    put(lathe([(r * .23, -.01), (r * .23, .012), (r * .19, .030), (.002, .034)], m, 72), c, d, 'boss')
    if f:
        p = f(rx if rx is not None else x); collar(f, rx if rx is not None else x, hr, .085, m); v = (c - p); w = p - c; w = (w - d * w.dot(d)).normalized(); rim = c + w * r * .96
        strap([(p + d * .05, .085, .075), (p + (rim - p) * .5 + d * .13, .078, .062), (rim + d * .050, .076, .050), (c + w * r * .48 + d * .040, .092, .040), (c + w * r * .10 + d * .030, .120, .034), (c - w * r * .16 + d * .015, .085, .022)], m, d)
    return c, d
def touch(x, a, h, r, f, rx, m=gold):
    """what the finger rests on: mother of pearl in a gold bowl"""
    b, d, R = at(x, a, h); d = (d + Vector((0, -.15, .55))).normalized(); b = b - d * .10 * DOWN - Vector((0, .035, 0)) * DOWN; put(lathe([(r * .30, -.16), (r * .62, -.13), (r * .98, -.05), (r * 1.13, .01), (r * 1.15, .045), (r * 1.10, .066), (r * 1.02, .060), (r * 1.0, .035)], m, 96), b, d, 'bowl'); put(lathe([(r * 1.0, .02), (r * .985, .052), (r * .85, .066), (r * .5, .080), (.002, .086)], pearl, 96), b, d, 'pearl')
    p = f(rx); collar(f, rx, .078, .07, m); w = p - b; w = (w - d * w.dot(d)).normalized(); q = b + w * r * .95 - d * .06; strap([(p, .066, .06), (p * .5 + q * .5 + d * .06, .060, .05), (q, .085, .045)], m, d)
# ---- the works
q = at(.12, 90, 0, bell); p_, t_, n_, u_ = frame(bell, len(bell) - 1); wire([(*(p_ + bell[-1][3] * (math.cos(a) * n_ + math.sin(a) * u_)),) for a in [2 * math.pi * i / 60 for i in range(60)]], .06, gold, True)
random.seed(6)
ST = [(-6.15, .56), (-4.72, .59), (-3.22, .62), (-1.62, .66), (.62, .72), (2.38, .77), (4.24, .82), (6.22, .87)]
low = rail(-7.4, -.62, 128, .44, .105, (-6.92, -5.44, -3.98, -2.44, -.72), gaps=(-6.92, -5.44, -3.98, -2.44)); low2 = rail(-.28, 7.4, 128, .46, .112, (-.18, 1.50, 3.30, 5.22), gaps=(1.5, 3.3, 5.22))
for i, (x, r) in enumerate(ST): cup(x, 86, r, low if i < 4 else low2, x + (.10 if i % 2 else -.08), hr=.105 if i < 4 else .112)
up = rail(-7.4, -1.1, 33, .30, .074, (-6.6, -5.42, -3.95, -2.42, -1.2), gaps=(-5.42, -3.95, -2.42)); up2 = rail(-.5, 7.4, 33, .32, .078, (-.4, 1.48, 3.32, 5.25), gaps=(1.48, 3.32, 5.25))
for x, f in ((-5.42, up), (-3.97, up), (-2.42, up), (1.50, up2), (3.31, up2), (5.23, up2)): touch(x + .0, 56, .40, .26, f, x + .36)
# the long rods of the side keys run beside each other
for k, (a, h, r, x0, x1, st) in enumerate(((150, .30, .070, -7.4, 3.1, (-5.9, -3.0, -.1, 2.95)), (159, .52, .064, -7.4, 4.9, (-6.4, -3.6, -.9, 1.9, 4.75)), (169, .74, .064, -7.4, 6.6, (-5.2, -2.1, .9, 3.8, 6.45)))): g = rail(x0, x1, a, h, r, st); [collar(g, x, r, .05) for x in (st[0] + .5, st[1] - .6)]
# the bell's own keys, in their guard
bf = rail(2.3, 7.4, 143, .30, .085, (2.6, 5.35), gaps=(5.35,), Q=bell)
def guard(x, a, r, Q):
    b, d, R = at(x, a, 0, Q); t = Vector((1, 0, 0)); s_ = d.cross(t).normalized(); h = .60; k = r * 1.20; G = lambda q, z: b + d * z + k * (math.cos(q) * t + math.sin(q) * s_)
    wire([(*G(math.radians(38 + 28.4 * j), h),) for j in range(11)], .046, gold)
    for q in (38, 180, 322): q = math.radians(q); z = -(R - math.sqrt(max(.01, R * R - (k * 1.12 * math.sin(q)) ** 2))); f = b + d * (z + .02) + 1.14 * k * (math.cos(q) * t + math.sin(q) * s_); wire([(*G(q, h),), (*(G(q, h * .55) * .5 + (f + d * h * .5) * .5),), (*f,)], .042, gold); put(lathe([(.13, -.02), (.13, .025), (.09, .045), (.06, .05)], gold, 48), f, d, 'foot')
for x in (4.18, 6.75): cup(x, 112, .78, bf, x - .1, Q=bell, hr=.085); guard(x, 112, .78, bell)
# engraving on the bell, cut by hand: leaves and tendrils
def on(x, a): b, d, R = at(x, a, .0015, bell); return b
def scroll(x, a, k, turn, L, w=1., n=30):
    P = []; h = turn; q = [x, a]
    for j in range(n): h += k * (.075 + .013 * j); q[0] += .050 * L * math.cos(h); q[1] += 1.45 * L * math.sin(h); P.append((*on(q[0], q[1]), w * (.25 + 1.0 * math.sin(math.pi * (j + .5) / n))))
    wire(P, .0085, cut)
for x, a, k, h, L in ((2.72, 118, 1, 2.6, 1.2), (2.72, 118, -1, 3.6, 1.1), (2.45, 126, 1, 1.4, 1.), (2.35, 112, -1, 4.6, 1.), (2.15, 122, -1, 2.9, 1.1), (2.1, 116, 1, 3.4, 1.), (2.9, 112, 1, .6, .8), (2.9, 124, -1, -.6, .8), (1.85, 124, 1, 2.2, .8), (1.85, 114, -1, 4.0, .8), (2.55, 108, 1, 2.0, .7), (2.6, 130, -1, 4.2, .7)): scroll(x - .55, a + 6, k, h, L)
# the palm keys: three leaves of gold that rise off the tube
for x in (-6.35, -4.75, -3.15):
    a, d, R = at(x, 12, .02); y0 = a.y; q_ = lambda k: Vector((0, -.17, -.12)) * DOWN * k; strap([(Vector((x - .30, y0 - .30, .95)), .055, .05), (Vector((x, y0 + .06, .80)), .075, .055), (Vector((x + .42, y0 + .42, .72)) + q_(0.35), .085, .055), (Vector((x + .92, y0 + .72, .74)) + q_(0.8), .20, .060), (Vector((x + 1.30, y0 + .82, .72)) + q_(1.0), .235, .055), (Vector((x + 1.52, y0 + .83, .66)) + q_(1.1), .17, .040), (Vector((x + 1.64, y0 + .82, .60)) + q_(1.15), .05, .015)], gold, Vector((0, -.25, 1)).normalized()); post(x, 16, .30, .075)
# little screws and the rib that carries the posts
for a in (128,): 
    for x0, x1 in ((-7.6, -.55), (-.35, 7.6)):
        P = [at(x0 + (x1 - x0) * k / 14, a, .004)[0] for k in range(15)]; strap([(p, .20, .018) for p in P], silver, at(0, a)[1], 10, 60)
# ---- a dark studio: two long soft boxes, a strip below, nothing else
world((.010, .010, .011), 1.0); KEY = (1, .965, .92); COOL = (.86, .93, 1)
area((-2, 7.5, 7), (0, 0, 0), 15, 1.7, 1150, KEY); area((-4.5, 1.7, 13), (-1.5, 0, 0), 8, .8, 330, KEY); area((4.8, 2.6, 13), (4, .6, 0), 5.5, .7, 250, KEY); area((0, -8, 5), (0, -1, 0), 16, 1.0, 460, COOL); area((-11, -1, 5), (-4, 0, 0), 1.4, 6, 330, COOL); area((11, -3, 7), (4, -.4, 0), 1.4, 5, 300, (1, .88, .72)); area((0, -1.6, 15), (0, -.6, 0), 15, .5, 95, KEY); area((-1, 1, 18), (0, 0, 0), 20, 9, 125, (1, .93, .84))
c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = W; o = bpy.data.objects.new('c', c); C.sc.collection.objects.link(o); C.sc.camera = o; o.location = (0, 0, 24); r = C.sc.render; r.resolution_x = 1400; r.resolution_y = 576; r.resolution_percentage = pct; C.sc.view_settings.exposure = .25; C.sc.cycles.max_bounces = 8
if len(sys.argv) > 4: x, y, w, h = map(float, sys.argv[4:8]); r.use_border = r.use_crop_to_border = True; r.border_min_x = x / 1400; r.border_max_x = (x + w) / 1400; r.border_min_y = 1 - (y + h) / 576; r.border_max_y = 1 - y / 576
go(out + '/sax.png', spp)
