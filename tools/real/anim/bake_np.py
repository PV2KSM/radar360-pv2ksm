#!/usr/bin/env python3
"""Terra (texturas da NASA + nuvens desenhadas) e buraco negro (caminho da luz calculado) para os relogios animados.
Uso: python3 bake_np.py pasta_com_earth-blue-marble.jpg_e_earth-night.jpg"""
import sys, os, numpy as np
from PIL import Image
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'src'); I = sys.argv[1]
rng = np.random.default_rng(5)
# ---------- Terra 640x320 ----------
W, H = 640, 320
day = np.asarray(Image.open(I + '/earth-blue-marble.jpg').convert('RGB').resize((W, H), Image.LANCZOS)) / 255.
nt = np.asarray(Image.open(I + '/earth-night.jpg').convert('RGB').resize((W, H), Image.BOX)) / 255.
lon = (np.arange(W) + .5) / W * 2 * np.pi - np.pi; lat = np.pi / 2 - (np.arange(H) + .5) / H * np.pi
lo, la = np.meshgrid(lon, lat); P = np.stack([np.cos(la) * np.sin(lo), np.sin(la), np.cos(la) * np.cos(lo)], -1)
T = rng.random((64, 64, 64))
def n3(p):
    i = np.floor(p).astype(int); f = p - i; f = f * f * (3 - 2 * f); o = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1): o = o + T[(i[..., 0] + a) & 63, (i[..., 1] + b) & 63, (i[..., 2] + c) & 63] * np.abs(1 - a - f[..., 0]) * np.abs(1 - b - f[..., 1]) * np.abs(1 - c - f[..., 2])
    return o
def fb(p, n=6): return sum(n3(p * 2.03 ** k + 17.3 * k) * .5 ** (k + 1) for k in range(n))
q = P * np.array([2.2, 4.0, 2.2]) + 9; w = fb(q * 1.6)[..., None]
cl = fb(q + w * np.array([1.6, .5, 1.6])) + .09 * np.sin(la * 6); cl = np.clip((cl - .53) / .26, 0, 1); cl = cl * cl * (3 - 2 * cl)
d = np.clip(day ** 1.25 * 1.25, 0, 1); d = d * (1 - .85 * cl[..., None]) + np.array([.94, .96, .99]) * .85 * cl[..., None]
Image.fromarray((np.clip(d, 0, 1) * 255).astype('u1')).save(D + '/earth_day.png')
ct = np.clip(nt[..., 0] - .065, 0, 1); ci = np.clip((ct * 3.4) ** 1.15 * 1.5, 0, 1) * (1 - .5 * cl)
Image.fromarray((ci * 255).astype('u1')).save(D + '/earth_night.png')
# ---------- buraco negro ----------
SS = 3; N = 360
def tr(sub):
    ys, xs = np.mgrid[0:N, 0:N]; px = (xs + sub[0] - 180) / 180.; py = (180 - (ys + sub[1])) / 180.
    m = ((xs - 179.5) ** 2 + (ys - 179.5) ** 2) < 183 ** 2; px, py = px[m], py[m]
    inc = .165; ro = np.array([0, np.sin(inc), np.cos(inc)]) * 24.; fw = -ro / np.linalg.norm(ro); ri = np.array([1., 0, 0]); up = np.cross(ri, fw)
    sx, sy = px * .315, py * .315; sx, sy = .995 * sx + .10 * sy, -.10 * sx + .995 * sy
    v = fw + sx[:, None] * ri + sy[:, None] * up; v /= np.linalg.norm(v, axis=1)[:, None]; x = ro + v * 13.
    h = (np.cross(x, v) ** 2).sum(1); live = np.ones(len(x), bool); cap = np.zeros(len(x), bool); hits = [[], []]; cnt = np.zeros(len(x), int); HR = np.zeros((len(x), 3)); HA = np.zeros((len(x), 3))
    for _ in range(260):
        r2 = (x * x).sum(1); r = np.sqrt(r2); c = live & (r < 1.02); cap |= c; live &= ~c; live &= ~((r > 16) & ((x * v).sum(1) > 0))
        if not live.any(): break
        dt = np.clip(r * .055, .02, .4) * live; o = x.copy(); v = v + (-1.5 * h / (r2 * r2 * r) * dt)[:, None] * x; x = x + v * dt[:, None]
        cr = live & (o[:, 1] * x[:, 1] < 0) & (cnt < 3); k = o + (x - o) * (o[:, 1] / (o[:, 1] - x[:, 1] + 1e-12))[:, None]; R = np.hypot(k[:, 0], k[:, 2]); ok = cr & (R > 2.55) & (R < 6.3)
        ix = np.where(cr)[0]; HR[ix, cnt[ix]] = np.where(ok[ix], R[ix], 0); HA[ix, cnt[ix]] = np.arctan2(k[ix, 2], k[ix, 0]); cnt[ix] += 1
    q = v / np.linalg.norm(v, axis=1)[:, None]
    return m, HR, HA, cap, q
smooth = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
def gain(R, a):
    e = smooth(2.55, 3., R) * (1 - smooth(3.6, 6.3, R)); g = np.maximum(1 - .62 * np.cos(a) / np.sqrt(np.maximum(R, 1)) * 1.35, .1) ** 2.6; t = (3. / np.maximum(R, 1)) ** .9; return e * (R > 0), t * g
m, R0, A0, cap0, q0 = tr((.5, .5)); G = np.zeros((m.sum(), 3)); B = np.zeros_like(G); capm = np.zeros(m.sum())
for sy in range(SS):
    for sx in range(SS):
        m2, R, A, cp, _ = tr(((sx + .5) / SS, (sy + .5) / SS)); capm += cp / SS ** 2
        for k in range(3): e, tg = gain(R[:, k], A[:, k]); G[:, k] += e / SS ** 2; B[:, k] = np.where(e > 0, np.maximum(B[:, k], tg), B[:, k])
idx = np.where(m.ravel())[0]; miss = (R0 == 0) & (G > 0)
# bordas suavizadas: usa o raio/angulo do vizinho quando o centro do pixel nao cruza o disco
R0 = np.where(miss, 2.7, R0)
# listas: 2 cruzamentos por pixel. u32 = angulo(10) | raio(6) | cor(6) | opacidade(10)
out = []
order = np.argsort(-(G * np.minimum(B, 3)), axis=1)[:, :2]; order = np.sort(order, axis=1)
for l in range(2):
    k = order[:, l]; r_ = np.arange(len(k)); g, b, R, A = G[r_, k], B[r_, k], R0[r_, k], A0[r_, k]; ok = g > .012
    ang = ((A[ok] / (2 * np.pi)) % 1 * 1024).astype(np.uint32) & 1023; rad = np.clip((R[ok] - 2.55) / (6.3 - 2.55) * 64, 0, 63).astype(np.uint32); tq = np.clip(np.sqrt(b[ok] / 4) * 63, 0, 63).astype(np.uint32); al = np.clip(g[ok] * 1023, 0, 1023).astype(np.uint32)
    out.append((idx[ok].astype(np.uint32), ang | rad << 10 | tq << 16 | al << 22))
# trechos por linha: y u16, x u16, n u16 + dados
blob = b''
for ix, dt in out:
    seg = b''; s = 0; ns = 0; br = np.where((np.diff(ix) != 1) | (ix[1:] % N == 0))[0] + 1
    for a, e in zip(np.r_[0, br], np.r_[br, len(ix)]): seg += np.array([ix[a] // N, ix[a] % N, e - a, 0], np.uint16).tobytes() + dt[a:e].astype('<u4').tobytes(); ns += 1
    blob += np.array([ns, len(seg)], np.uint32).tobytes() + seg
open(D + '/hole_map.bin', 'wb').write(blob); print('buraco', [len(o[0]) for o in out], len(blob))
# fundo: estrelas curvadas pela gravidade (parado)
bg = np.zeros((N * N, 3)); h2 = lambda x, y: (np.sin(x * 127.1 + y * 311.7) * 43758.5453) % 1
u, vv = np.arctan2(q0[:, 0], -q0[:, 2]) , q0[:, 1]; c = np.zeros((len(u), 3))
for dn, amp in ((46, 1.3), (90, .8)):
    gx, gy = np.floor(u * dn), np.floor(vv * dn); fx, fy = u * dn - gx - .5, vv * dn - gy - .5; ox, oy = h2(gx + 3.1, gy) - .5, h2(gx, gy + 7.7) - .5
    s = np.clip(1 - np.hypot(fx - ox * .7, fy - oy * .7) / .13, 0, 1) * (h2(gx, gy) > .86) * (.25 + h2(gx + 1.7, gy) ** 3) * amp; mix = h2(gx, gy + 9)[:, None]; c += s[:, None] * (np.array([1, .85, .7]) * (1 - mix) + np.array([.75, .86, 1.]) * mix)
c += np.array([.012, .012, .024]); c *= (1 - capm)[:, None]; bg[m.ravel()] = 1 - np.exp(-c * 1.25)
bg = bg.reshape(N, N, 3) + np.array([1., .5, .2]) * .05 * np.exp(-np.abs((180 - np.arange(N) - .5) / 180) * 6)[:, None, None]
Image.fromarray((np.clip(bg, 0, 1) * 255).astype('u1')).save(D + '/bg_hole.png')
