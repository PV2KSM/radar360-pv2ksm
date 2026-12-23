#!/usr/bin/env python3
"""Gera as imagens realistas do pacote visual (tools/real/src/*.png, 360x360).

Entradas (nao versionadas, baixe em --in DIR):
  spruit_sunrise_4k.hdr.jpg, blouberg_sunrise_2_1k.hdr, venice_sunset_1k.hdr   Poly Haven, CC0
  lunar_surface.jpg   NASA SVS CGI Moon Kit (LROC), dominio publico
  dial.png, vila.png  renderizados pelos scripts dial.py e vila.py (Blender / bpy)
"""
import math, sys
from pathlib import Path
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage as nd
sys.path.insert(0, str(Path(__file__).parent))
from hdr import load, persp, tone

IN = Path(sys.argv[sys.argv.index('--in') + 1])
OUT = Path(__file__).parent / 'src'; OUT.mkdir(exist_ok=True)
FONTS = Path(__file__).parent.parent / 'fonts'
N = 720                                   # trabalha em 2x
R = np.random.default_rng(4)
X, Y = np.meshgrid(np.arange(N, dtype='f'), np.arange(N, dtype='f'))
yy = np.linspace(0, 1, N, dtype='f')[:, None, None]
blur = lambda a, s: cv2.GaussianBlur(a.astype('f'), (0, 0), s)
sm = lambda a, b, z: (lambda q: q * q * (3 - 2 * q))(np.clip((z - a) / (b - a), 0, 1))
gray = lambda a: a.mean(2, keepdims=True)


def save(name, a):
    a = np.clip(a, 0, 1).astype('f')
    a = cv2.resize(a, (360, 360), interpolation=cv2.INTER_AREA)
    cv2.imwrite(str(OUT / f'{name}.png'), np.round(a * 255).astype('u1'))


S = load(str(IN / 'spruit_sunrise_4k.hdr.jpg')); B = load(str(IN / 'blouberg_sunrise_2_1k.hdr')); V = load(str(IN / 'venice_sunset_1k.hdr'))
q = np.percentile(V, 99.7); V = V * np.minimum(1, q / np.maximum(V.max(2, keepdims=True), 1e-6))


def shot(im, yaw, pitch, fov, k, sat=1.15, warm=(0.80, 0.93, 1.0)):
    c = persp(np.minimum(im, 40), yaw, pitch, fov, N); kk = k / np.median(c); o = tone(c, kk, sat)
    if im is S:                            # JPG de 8 bits: devolve calor ao branco estourado do sol
        t = float(tone(np.full((1, 1, 3), 1.0), kk, 1).max()); w = np.clip(o / t, 0, 1).min(2, keepdims=True) ** 6
        w = blur(w, 14)[..., None] if w.ndim == 3 else w
        o = o * (1 - w) + np.array(warm) * w * (0.74 + 0.26 * t)
    return np.clip(o, 0, 1)


# ---- ceu estrelado por codigo (com faixa de Via Lactea) ----
def fbm(sx, sy, octv, seed):
    r = np.random.default_rng(seed); a = np.zeros((N, N), 'f'); amp = 1; tot = 0
    for o in range(octv):
        g = r.random((max(2, int(sy * 2 ** o) + 2), max(2, int(sx * 2 ** o) + 2))).astype('f')
        a += amp * cv2.resize(g, (N, N), interpolation=cv2.INTER_CUBIC); tot += amp; amp *= .55
    return a / tot


def starfield(milky, seed=3, dens=1.0):
    r = np.random.default_rng(seed)
    d = (X * .82 - Y * .57 + 60 - N * .16) / N                      # distancia ate a faixa
    band = np.exp(-(d / .13) ** 2); core = np.exp(-(d / .05) ** 2)
    dust = sm(.46, .66, fbm(4, 4, 6, seed + 1)) * np.exp(-((d + .012) / .05) ** 2)
    neb = (band * .30 + core * .34) * (.45 + 1.1 * fbm(5, 5, 6, seed + 2)) * (1 - .82 * dust) * milky
    im = np.zeros((N, N, 3), 'f'); im += neb[..., None] * np.array([.52, .43, .46]) + (core * milky * .10)[..., None] * np.array([.30, .42, .62])
    p = (.0032 + .017 * band * milky * (1 - .7 * dust)) * dens
    for lim, amp, s in ((1.0, .55, 0), (.16, .95, .75), (.012, 2.6, 1.25)):
        m = (r.random((N, N)) < p * lim).astype('f') * (r.random((N, N)).astype('f') ** 1.6 * amp + amp * .12)
        if s: m = blur(m, s) * (2 * math.pi * s * s) * .62
        t = r.random((N, N, 1)).astype('f'); t = blur(t, 1.2)[..., None] if s else t
        im += m[..., None] * (np.array([1.0, .93, .84]) * t + np.array([.84, .92, 1.0]) * (1 - t))
    return im


# ---- fotos por tempo e hora ----
tree = shot(S, -60, 30, 72, .62, 1.2)
save('sky_clear_day', tree)
cl = shot(B, 92, 30, 74, .62, 1.0)
cov = gray(cl) - blur(gray(cl), 90)[..., None]; cov = sm(-.02, .12, cov)
save('sky_partly_day', tree * (1 - cov * .72 * sm(.80, .42, yy)) + np.array([.97, .95, .93]) * cov * .72 * sm(.80, .42, yy))
save('sky_cloudy_day', cl * np.array([.93, .92, .90]))
save('sky_dawn', shot(S, -20, 20, 72, .50, 1.35))
save('sky_dusk', shot(B, -118, 27, 74, .40, 1.55))
field = shot(S, 150, 22, 66, .62, .8); fog = np.array([.74, .73, .70]); f = .38 + .55 * np.exp(-((yy - .80) / .16) ** 2)
save('sky_fog', field * (1 - f) + fog * f)
save('ph_field', shot(S, 150, 24, 66, .62, 1.2)); save('ph_sea', shot(V, 24, 7, 58, .5, 1.35))

lum = tree.mean(2); sky = (blur(tree[..., 0] - tree[..., 2] * .55, 1.4) > .22)
lab, _ = nd.label(sky); sky = nd.binary_fill_holes(lab == lab[8, N // 2]).astype('f'); sky = blur(sky, 1.1)[..., None]
grad = np.array([.105, .055, .025]) + yy ** 2 * np.array([.20, .125, .085]); ground = (tree ** 1.5) * np.array([.16, .11, .08]) + .010
stars = starfield(.75)
save('sky_clear_night', (grad + stars * (1.05 - .75 * yy)) * sky + ground * (1 - sky))
nc = sm(.30, .75, gray(shot(B, -30, 32, 74, .6, 1))) * .62
save('sky_partly_night', ((grad + stars * (1 - yy * .7)) * (1 - nc) + np.array([.24, .19, .155]) * nc) * sky + ground * (1 - sky))
ng = gray(shot(B, 92, 30, 74, .55, 1)) ** 1.25
save('sky_cloudy_night', (np.array([.105, .070, .045]) + ng * np.array([.30, .235, .185])))


# ---- chuva no vidro ----
def glass(bg, seed, hi, lo, spec=.55):
    r = np.random.default_rng(seed); T = np.zeros((N, N), 'f'); U = T.copy(); W = T.copy(); Q = T.copy(); CXm = X.copy(); CYm = Y.copy(); k_ = N / 540
    wob = blur(r.standard_normal((N, N)), 6); wob /= wob.std()
    def drop(cx, cy, rad, e):
        a0, a1, b0, b1 = [int(np.clip(v, 0, N)) for v in (cx - rad * 1.4, cx + rad * 1.4 + 1, cy - rad * 2, cy + rad * 2 + 1)]
        if a1 <= a0 or b1 <= b0: return
        s = (slice(b0, b1), slice(a0, a1)); u = (X[s] - cx) / rad; v = (Y[s] - cy) / (rad * e)
        d = np.sqrt(u * u + v * v) * (1 + .07 * wob[s] * (rad > 4)); t = np.clip((1 - d) * rad * 1.3, 0, 1); m = (t > T[s] - .001) & (d < 1)
        for A, z in ((T, t), (U, u), (W, v), (Q, np.full_like(u, rad)), (CXm, np.full_like(u, cx)), (CYm, np.full_like(u, cy))): A[s] = np.where(m, z, A[s])
    for _ in range(5200): drop(*r.uniform(0, N, 2), r.uniform(.5, 1.5) * k_, 1)
    for _ in range(620): drop(*r.uniform(0, N, 2), (r.gamma(2.2, 1.2) + 1.2) * k_, r.uniform(1, 1.25))
    for _ in range(38): drop(*r.uniform(0, N, 2), r.uniform(6.5, 12) * k_, r.uniform(1.05, 1.4))
    D = np.sqrt(U * U + W * W); far = blur(bg, 5)
    ref = cv2.remap(far, np.clip(CXm - U * 150, 0, N - 1), np.clip(CYm - W * 150, 0, N - 1), cv2.INTER_LINEAR)   # imagem invertida na gota
    inv = sm(-.55, .85, W + .25 * D * D)[..., None]; col = np.array(lo) * (1 - inv) + np.array(hi) * inv
    col = col * .5 + ref * .62; col *= (1 - .45 * sm(.72, 1, D) * (W < .35))[..., None]
    sp = np.exp(-((U + .32) ** 2 + (W + .42) ** 2) / .012) * (Q > 5); t = T[..., None] * .9
    return blur(np.clip(blur(bg, 12) * (1 - t) + col * t + sp[..., None] * spec, 0, 1), .8)


rb = shot(B, 92, 30, 74, .34, .5) * np.array([1.0, .94, .87]) * (1.12 - .42 * yy)
save('sky_rain_day', glass(rb, 4, (.74, .72, .68), (.16, .16, .15)))
save('sky_storm', glass(rb * np.array([.52, .43, .40]), 9, (.42, .38, .36), (.07, .06, .06), .4))
ct = np.zeros((N, N, 3), 'f') + np.array([.10, .060, .040]) * (1.2 - .5 * yy)
r2 = np.random.default_rng(12)
for _ in range(64):                          # luzes da cidade fora de foco
    cx, cy, rr = r2.uniform(0, N), N * (.66 + r2.normal(0, .13)), r2.uniform(14, 40); c = np.array([(.22, .55, 1.0), (.30, .70, 1.0), (.25, .28, .95), (.95, .80, .62), (.55, .85, 1.0)][r2.choice(5, p=[.4, .25, .12, .11, .12])])
    dd = np.sqrt((X - cx) ** 2 + (Y - cy) ** 2); ct += (sm(rr + 1.5, rr - 1.5, dd) * (.62 + .38 * sm(rr * .6, rr, dd)))[..., None] * c * r2.uniform(.10, .36)
save('sky_rain_night', glass(ct, 7, (.24, .22, .20), (.03, .03, .03), .4))
save('bg_milky', starfield(1.0, 11, 1.1) + np.array([.055, .026, .014]))

# ---- grafite ----
rad = np.sqrt((X - N / 2) ** 2 + (Y - N * .33) ** 2) / (N * .72); g = np.interp(rad, [0, .6, 1], [1, .52, .24])[..., None] * np.array([.192, .168, .149])
save('bg_graphite', g)

# ---- lua (ortografica, norte para cima) 256x256 ----
m = cv2.imread(str(IN / 'lunar_surface.jpg')).astype('f')[..., 1] / 255; m = cv2.resize(m, (2400, 1200), interpolation=cv2.INTER_AREA)
M = 512; c = (np.arange(M) - M / 2 + .5) / (M / 2 - 1); u, v = np.meshgrid(c, -c); z = np.sqrt(np.clip(1 - u * u - v * v, 0, 1)); lo = np.arctan2(u, z); la = np.arcsin(np.clip(v, -1, 1))
mo = cv2.remap(m, ((lo / 2 / np.pi + .5) * 2400).astype('f'), ((.5 - la / np.pi) * 1200).astype('f'), cv2.INTER_CUBIC, borderMode=cv2.BORDER_WRAP)
mo = np.clip((mo - .20) / (np.percentile(mo, 99.5) - .20), 0, 1) ** 1.0
cv2.imwrite(str(OUT / 'moon_256.png'), np.round(cv2.resize(mo, (256, 256), interpolation=cv2.INTER_AREA) * 255).astype('u1'))

# ---- vila de Natal ----
v = cv2.imread(str(IN / 'vila.png'), cv2.IMREAD_UNCHANGED).astype('f') / 255; al = v[..., 3:] * np.clip((yy - .05) / .27, 0, 1) ** .8
base = np.array([.23, .10, .05]) + sm(0, .62, yy) * np.array([.24, .17, .10]) + starfield(.35, 21, .8) * (1 - sm(.1, .5, yy)) * .9
save('bg_xmas', base * (1 - al) + v[..., :3] * al)


# ---- mostradores com metal e impressao ----
SS = 4; P = 360 * SS
font = lambda px, w=500, f='InterVar.ttf': (lambda t: (t.set_variation_by_axes([14, w]) if 'Var' in f else None, t)[1])(ImageFont.truetype(str(FONTS / f), int(px * SS)))
pt = lambda r, a, x=180, y=180: ((x + math.sin(math.radians(a)) * r) * SS, (y - math.cos(math.radians(a)) * r) * SS)
def tick(d, r0, r1, a, w, col, x=180, y=180): d.line([pt(r0, a, x, y), pt(r1, a, x, y)], fill=col, width=max(1, round(w * SS)))
def done(im, name): im.resize((360, 360), Image.LANCZOS).convert('RGB').save(OUT / f'{name}.png')

I = (232, 238, 246)
im = Image.open(IN / 'dial.png').convert('RGB').resize((P, P), Image.LANCZOS); d = ImageDraw.Draw(im)
for i in range(60): tick(d, 163, 171 if i % 5 == 0 else 169, i * 6, 1.8 if i % 5 == 0 else .9, I)
for cx, cy in ((180 - .42 * 180, 180), (180, 180 + .42 * 180)):
    for i in range(21): tick(d, 37, 43 if i % 5 == 0 else 40.5, -135 + i * 13.5, 1.4 if i % 5 == 0 else .8, I, cx, cy)
d.text(pt(74, 0), 'Radar 360', font=font(14.5), fill=I, anchor='mm')
done(im, 'dial_chrono')


def disc_grad(S_, stops, fx=.5, fy=.35, reach=.72):
    y, x = np.mgrid[0:S_, 0:S_].astype('f') / S_; q = np.sqrt((x - fx) ** 2 + (y - fy) ** 2) / reach
    return np.dstack([np.interp(q, [s[0] for s in stops], [s[1][k] for s in stops]) for k in range(3)])


graph = Image.fromarray(cv2.cvtColor(cv2.imread(str(OUT / 'bg_graphite.png')), cv2.COLOR_BGR2RGB)).resize((P, P), Image.BICUBIC)
im = graph.copy()
for x in (97, 263):
    y, r = 162, 78; b = round(2 * r * SS); yg, xg = np.mgrid[0:b, 0:b].astype('f') / b; t = (xg + yg) / 2
    rim = np.dstack([np.interp(t, [.1, .38, .5, .62, .9], c) for c in ((205, 96, 44, 70, 150), (211, 101, 49, 76, 156), (217, 107, 54, 82, 163))])
    def put(a, rr):
        k = Image.new('L', (P, P), 0); ImageDraw.Draw(k).ellipse([(x - rr) * SS, (y - rr) * SS, (x + rr) * SS, (y + rr) * SS], fill=255)
        l = Image.new('RGB', (P, P)); l.paste(Image.fromarray(a.clip(0, 255).astype('u1')), (round((x - r) * SS), round((y - r) * SS))); im.paste(l, (0, 0), k)
    put(rim, r); put(rim[::-1, ::-1] * .42, r - 2.6); put(disc_grad(b, [(0, (42, 48, 54)), (1, (8, 10, 12))]), r - 4.4); d = ImageDraw.Draw(im)
    d.arc([(x - r + 7) * SS, (y - r + 7) * SS, (x + r - 7) * SS, (y + r - 7) * SS], 81 - 90, 135 - 90, fill=(208, 54, 36), width=4 * SS)
    for i in range(51): tick(d, r - 7, r - (16 if i % 5 == 0 else 11), -135 + i * 5.4, 1.8 if i % 5 == 0 else .9, (255, 150, 130) if i >= 40 else (238, 242, 245), x, y)
    for i in range(6): d.text(pt(r - 27, -135 + i * 54, x, y), str(i * 20), font=font(12.5, 550), fill=(230, 235, 239), anchor='mm')
done(im, 'dial_pc')

im = graph.copy(); px, py, a0, a1 = 180, 214, -52, 52; A = lambda f: a0 + (a1 - a0) * f
def sector(r0, r1, e): return [pt(r1, a0 - e + i * (a1 - a0 + 2 * e) / 80, px, py) for i in range(81)] + [pt(r0, a1 + e - i * (a1 - a0 + 2 * e) / 80, px, py) for i in range(81)]
k = Image.new('L', (P, P), 0); ImageDraw.Draw(k).polygon(sector(70, 160, 7), fill=255)
halo = np.asarray(k.resize((720, 720))).astype('f') / 255; halo = cv2.resize(blur(halo, 26), (P, P))[..., None]
im = Image.fromarray(np.clip(np.asarray(im).astype('f') + halo * np.array([78, 55, 26]), 0, 255).astype('u1'))
lamp = disc_grad(P, [(0, (255, 244, 214)), (.62, (244, 217, 158)), (1, (190, 142, 72))], .5, .36, .43); yn = np.linspace(0, 1, P)[:, None, None]; lamp = lamp * (1.06 - .14 * sm(.13, .5, yn))
im.paste(Image.fromarray(lamp.clip(0, 255).astype('u1')), (0, 0), k); d = ImageDraw.Draw(im); K, RD = (28, 20, 8), (176, 36, 24)
box = lambda r: [(px - r) * SS, (py - r) * SS, (px + r) * SS, (py + r) * SS]
TOT = 5 / 6                                  # vermelho nos ultimos 30 s de um tempo limite de 180 s
d.arc(box(129), A(0) - 90, A(TOT) - 90, fill=K, width=round(1.7 * SS)); d.arc(box(129), A(TOT) - 90, A(1) - 90, fill=RD, width=round(4.2 * SS))
for i in range(19):
    big = i % 3 == 0; col = RD if i >= 15 else K
    tick(d, 128, 141 if big else 135, A(i / 18), 1.8 if big else 1.0, col, px, py)
    if big: d.text(pt(149.5, A(i / 18), px, py), str(i * 10), font=font(12.5, 600), fill=col, anchor='mm')
d.text((px * SS, (py - 92) * SS), 's', font=font(14, 600), fill=K, anchor='mm')
d.line(sector(70, 160, 7) + sector(70, 160, 7)[:2], fill=(6, 8, 10), width=round(2.4 * SS), joint='curve')
done(im, 'dial_time')
print('ok')
