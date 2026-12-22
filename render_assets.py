#!/usr/bin/env python3
"""Mateo Clipper Pro – renderer elementów sprzętowych panelu (dźwignie, gałki, przycisk).

Każdy element jest liczony jako mapa wysokości / geometria 3D z oświetleniem
(światło z lewej góry, odbicia środowiska dla chromu, anizotropia szczotkowanego metalu).
Wynik: PNG z kanałem alfa w Resources/images. Uruchomienie: python3 render_assets.py <katalog_wyjściowy>
Wymaga: numpy, Pillow.
"""
import sys, os, math
import numpy as np
from PIL import Image

SS = 3  # nadpróbkowanie

def norm(v):
    n = np.sqrt((v ** 2).sum(axis=-1, keepdims=True))
    return v / np.maximum(n, 1e-9)

LIGHT = norm(np.array([-0.45, -0.75, 0.85]))  # y w dół → światło z góry-lewej
VIEW = np.array([0.0, 0.0, 1.0])

def grid(w, h, scale, cx, cy):
    """Współrzędne (x, y) w jednostkach obiektu dla obrazu w×h px (z nadpróbkowaniem)."""
    W, H = w * SS, h * SS
    ys, xs = np.mgrid[0:H, 0:W].astype(np.float64)
    x = ((xs + 0.5) / SS - cx) / scale
    y = ((ys + 0.5) / SS - cy) / scale
    return x, y

def normals_from_height(h, px):
    gy, gx = np.gradient(h, px)
    n = np.stack([-gx, -gy, np.ones_like(h)], axis=-1)
    return norm(n)

def reflect_env_chrome(n):
    """Studio: jasny softbox u góry, ciemny horyzont, delikatna podłoga."""
    r = 2.0 * n[..., 2:3] * n - VIEW
    ry, rx = r[..., 1], r[..., 0]
    e = 0.06
    e = e + 1.05 * np.exp(-((ry + 0.62) / 0.22) ** 2) * (0.75 + 0.25 * np.exp(-((rx + 0.25) / 0.6) ** 2))
    e = e + 0.45 * np.exp(-((ry + 0.15) / 0.12) ** 2) * np.exp(-((rx - 0.55) / 0.35) ** 2)
    e = e + 0.32 * np.exp(-((ry - 0.55) / 0.30) ** 2)
    e = e + 0.18 * np.exp(-((rx + 0.75) / 0.2) ** 2)
    return e

def phong(n, spec_pow, spec_k, diff_k, amb):
    d = np.clip((n * LIGHT).sum(-1), 0, 1)
    hv = norm(LIGHT + VIEW)
    s = np.clip((n * hv).sum(-1), 0, 1) ** spec_pow
    return amb + diff_k * d + spec_k * s

def finish(rgb, alpha, w, h):
    """rgb (H,W,3) 0..1 liniowo-ish, alpha (H,W) 0..1 → obraz w×h z premultiplikacją przy uśrednianiu."""
    rgb = np.clip(rgb, 0, 1)
    a = np.clip(alpha, 0, 1)
    pre = rgb * a[..., None]
    H, W = a.shape
    pre = pre.reshape(h, SS, w, SS, 3).mean(axis=(1, 3))
    a = a.reshape(h, SS, w, SS).mean(axis=(1, 3))
    out = np.where(a[..., None] > 1e-6, pre / np.maximum(a[..., None], 1e-6), 0)
    img = np.concatenate([out, a[..., None]], axis=-1)
    return Image.fromarray((img * 255 + 0.5).astype(np.uint8), 'RGBA')

def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)

# ----------------------------------------------------------------- dźwignia
def hexagon_dist(x, y, R):
    """Odległość do krawędzi sześciokąta (wierzchołki lewo/prawo), dodatnia wewnątrz."""
    apo = R * math.sqrt(3) / 2
    d = np.full_like(x, 1e9)
    for k in range(6):
        a = math.pi / 6 + k * math.pi / 3 + math.pi / 2 - math.pi / 2  # normalne krawędzi
        a = k * math.pi / 3 + math.pi / 6
        nx, ny = math.cos(a + math.pi / 2 - math.pi / 2), math.sin(a)
        nx = math.cos(a)
        d = np.minimum(d, apo - (x * nx + y * ny))
    return d

def render_toggle(state_up, out, pxu=96):
    # jednostka = promień nakrętki (do wierzchołka)
    w, h = int(2.5 * pxu), int(3.4 * pxu)
    cx, cy = w / 2, h / 2
    x, y = grid(w, h, pxu, cx, cy)
    px = 1.0 / (pxu * SS)
    rr = np.hypot(x, y)

    rgb = np.zeros(x.shape + (3,))
    alpha = np.zeros(x.shape)

    # cień nakrętki na panelu
    dh = hexagon_dist(x - 0.06, y - 0.16, 1.0)
    sh = smooth(-0.22, 0.12, dh) * 0.75
    rgb[:] = 0
    alpha = sh.copy()

    # --- nakrętka: płaski blat + fazowanie
    d = hexagon_dist(x, y, 1.0)
    inside = smooth(-px * 1.2, px * 1.2, d)
    cham = 0.21
    hgt = np.clip(d / cham, 0, 1)
    hgt = np.sin(hgt * math.pi / 2) * 0.10
    n = normals_from_height(hgt, px)
    base = 0.60 + 0.12 * (-y)  # satynowa stal, jaśniej u góry
    shade = phong(n, 14, 0.30, 0.62, 0.30) * base
    flat = d > cham
    # delikatna szczotka pozioma na blacie
    rng = np.random.default_rng(7)
    noise = rng.normal(0, 1, x.shape[0])
    noise = np.convolve(noise, np.ones(5) / 5, mode='same')
    shade = shade + flat * 0.018 * noise[:, None]
    # krawędź ciemniejsza
    edge = smooth(0.0, 0.03, d)
    shade = shade * (0.55 + 0.45 * edge)
    steel = np.stack([shade * 1.0, shade * 0.965, shade * 0.91], -1)
    # otworek (znacznik) u góry
    hole = np.hypot(x - 0.02, y + 0.74)
    hm = smooth(0.055, 0.035, hole)
    steel = steel * (1 - 0.85 * hm[..., None])
    rgb = rgb * (1 - inside[..., None]) + steel * inside[..., None]
    alpha = np.maximum(alpha * (1 - inside), inside)

    # --- pierścień (podkładka toroidalna, chrom)
    rmid, tube = 0.50, 0.125
    dr = rr - rmid
    ring_m = smooth(tube + px, tube - px, np.abs(dr))
    zt = np.sqrt(np.clip(1 - (dr / tube) ** 2, 0, 1))
    nr = np.stack([0.7 * dr / tube * (x / np.maximum(rr, 1e-6)), 0.7 * dr / tube * (y / np.maximum(rr, 1e-6)), zt + 0.3], -1)
    nr = norm(nr)
    e = reflect_env_chrome(nr) * 0.55 + 0.22 + 0.12 * phong(nr, 30, 1.0, 0.0, 0.0)
    ringc = np.stack([e, e * 0.97, e * 0.92], -1)
    # cień na blacie wokół pierścienia
    ao = smooth(tube + 0.07, tube, np.abs(dr)) * (1 - ring_m)
    rgb = rgb * (1 - 0.5 * ao[..., None])
    rgb = rgb * (1 - ring_m[..., None]) + ringc * ring_m[..., None]

    # --- otwór
    hole_m = smooth(rmid - tube + px, rmid - tube - px, rr)
    hc = 0.025 + 0.05 * smooth(0.36, 0.1, np.hypot(x + 0.05, y + 0.08))
    rgb = rgb * (1 - hole_m[..., None]) + np.stack([hc, hc, hc * 1.05], -1) * hole_m[..., None]

    # --- dźwignia: ścięty stożek od tulei do kulki
    sgn = -1.0 if state_up else 1.0
    L = 0.80 if not state_up else 0.64
    r0, r1 = 0.215, 0.175
    # cień dźwigni
    t = np.clip((y * sgn) / L, 0, 1)
    wdt = r0 + (r1 - r0) * t
    for layer in ('shadow', 'body'):
        ox, oy = (0.10, 0.20) if layer == 'shadow' else (0.0, 0.0)
        xx, yy = x - ox, y - oy
        t = (yy * sgn) / L
        tc = np.clip(t, 0, 1)
        wdt = r0 + (r1 - r0) * tc
        u = xx / wdt
        m = smooth(1 + px * 3, 1 - px * 3, np.abs(u)) * smooth(-0.02, 0.02, t) * smooth(1.02, 0.98, t)
        if layer == 'shadow':
            rgb = rgb * (1 - 0.45 * m[..., None])
            continue
        uz = np.sqrt(np.clip(1 - u ** 2, 0, 1))
        # oś dźwigni pochylona do widza: składowa normalnej wzdłuż osi
        nb = norm(np.stack([u, -sgn * 0.35 * uz, uz], -1))
        e = reflect_env_chrome(nb) * 0.85 + 0.25 * phong(nb, 80, 1.0, 0.0, 0.0)
        # tuleja u nasady ciemniejsza
        e = e * (0.55 + 0.45 * smooth(0.0, 0.25, t))
        bc = np.stack([e, e, e * 0.985], -1)
        rgb = rgb * (1 - m[..., None]) + bc * m[..., None]
        alpha = np.maximum(alpha, m)
    # kulka
    br = 0.29
    bx, by = 0.0, sgn * L
    for layer in ('shadow', 'body'):
        ox, oy = (0.09, 0.18) if layer == 'shadow' else (0.0, 0.0)
        db = np.hypot(x - bx - ox, y - by - oy)
        m = smooth(br + px * 1.5, br - px * 1.5, db)
        if layer == 'shadow':
            soft = smooth(br + 0.12, br - 0.05, db)
            rgb = rgb * (1 - 0.5 * soft[..., None])
            alpha = np.maximum(alpha, soft * 0.5)
            continue
        nx_, ny_ = (x - bx) / br, (y - by) / br
        nz_ = np.sqrt(np.clip(1 - nx_ ** 2 - ny_ ** 2, 0, 1))
        ns = norm(np.stack([nx_, ny_, nz_], -1))
        e = reflect_env_chrome(ns) * 0.85 + 0.6 * phong(ns, 120, 1.0, 0.0, 0.0)
        bc = np.stack([e, e, e * 0.985], -1)
        rgb = rgb * (1 - m[..., None]) + bc * m[..., None]
        alpha = np.maximum(alpha, m)

    finish(rgb, alpha, w, h).save(out)

# ----------------------------------------------------------------- gałka
LOBES = 8
CAP_R = 0.60

def skirt_radius(th):
    s = ((1 - np.cos(LOBES * th)) / 2) ** 3
    return 1.0 - 0.058 * s

def render_knob_skirt_frames(out, frames=32, pxr=96):
    w = h = int(2.12 * pxr)
    cx = cy = w / 2
    x, y = grid(w, h, pxr, cx, cy)
    px = 1.0 / (pxr * SS)
    rr = np.hypot(x, y)
    th0 = np.arctan2(y, x)
    strip = Image.new('RGBA', (w, h * frames))
    for f in range(frames):
        th = th0 - (2 * math.pi / LOBES) * f / frames
        rs = skirt_radius(th)
        dd = rs - rr  # odległość do brzegu (przybliżona)
        fil = 0.10
        prof = np.where(dd >= fil, 1.0, np.sqrt(np.clip(1 - ((fil - dd) / fil) ** 2, 0, 1)))
        cone = 1.0 - 0.22 * np.clip((rr - CAP_R) / (1 - CAP_R), 0, 1)
        hgt = 0.16 * prof * cone
        # rowek przy nasadce
        hgt = hgt - 0.02 * smooth(CAP_R + 0.05, CAP_R, rr)
        n = normals_from_height(hgt, px)
        # błyszczący czarny plastik / anodowane aluminium
        r = 2.0 * n[..., 2:3] * n - VIEW
        env = 0.30 * np.exp(-((r[..., 1] + 0.55) / 0.28) ** 2) + 0.10 * np.exp(-((r[..., 1] - 0.5) / 0.3) ** 2)
        c = 0.032 + 0.06 * np.clip((n * LIGHT).sum(-1), 0, 1) + env * 1.25 + 0.75 * phong(n, 38, 1.0, 0, 0)
        # połysk krawędzi płatków
        m = smooth(px * 1.5, -px * 1.5, -dd)
        rgb = np.stack([c, c * 1.0, c * 1.04], -1)
        img = finish(rgb, m, w, h)
        strip.paste(img, (0, f * h))
    strip.save(out)

def render_knob_cap(out, gold, pxr=96):
    """Nasadka (promień CAP_R kołnierza) – toczony koncentrycznie metal."""
    w = h = int(2.12 * pxr)
    cx = cy = w / 2
    x, y = grid(w, h, pxr, cx, cy)
    px = 1.0 / (pxr * SS)
    rr = np.hypot(x, y)
    th = np.arctan2(y, x)
    R = CAP_R
    m = smooth(R + px * 1.5, R - px * 1.5, rr)
    # fazka brzegu
    bev = smooth(R - 0.045, R, rr)
    lightaz = math.atan2(LIGHT[1], LIGHT[0])
    # anizotropia: jasne kliny wzdłuż azymutu światła (okres π)
    dphi = np.angle(np.exp(1j * 2 * (th - lightaz))) / 2
    wedge = np.exp(-(dphi / 0.42) ** 2)
    wedge2 = np.exp(-((np.angle(np.exp(1j * 2 * (th - lightaz - math.pi / 2))) / 2) / 0.5) ** 2)
    rng = np.random.default_rng(11 if gold else 5)
    nr = int(R * pxr * SS * 1.2) + 4
    rings = rng.normal(0, 1, nr)
    rings = np.convolve(rings, [0.25, 0.5, 0.25], mode='same')
    ri = np.clip((rr / R * (nr - 1)).astype(int), 0, nr - 1)
    grain = rings[ri]
    if gold:
        base = 0.58 + 0.42 * wedge + 0.05 * wedge2 - 0.10 * (y / R)
        base = base + 0.035 * grain
        col = np.stack([base * 1.0, base * 0.80, base * 0.50], -1)
        col = col + np.stack([0.06, 0.04, 0.01]) * 1.0
    else:
        base = 0.085 + 0.13 * wedge + 0.02 * wedge2 - 0.015 * (y / R)
        base = base + 0.012 * grain
        col = np.stack([base, base * 1.0, base * 1.05], -1)
    # fazka: jasna u góry-lewej, ciemna u dołu
    bl = np.clip(-(x * LIGHT[0] + y * LIGHT[1]) / np.maximum(rr, 1e-6), -1, 1)
    bevc = 0.5 + 0.5 * bl
    if gold:
        bcol = np.stack([0.25 + 0.65 * bevc, (0.25 + 0.65 * bevc) * 0.8, (0.25 + 0.65 * bevc) * 0.5], -1)
    else:
        bcol = np.stack([0.05 + 0.30 * bevc] * 3, -1)
    col = col * (1 - bev[..., None]) + bcol * bev[..., None]
    # ciemna linia styku
    ln = smooth(R - 0.012, R - 0.004, rr) * smooth(R + 0.004, R - 0.004, rr)
    col = col * (1 - 0.5 * ln[..., None])
    finish(col, m, w, h).save(out)

def render_knob_shadow(out, pxr=96):
    w = h = int(2.12 * pxr)
    cx = cy = w / 2
    x, y = grid(w, h, pxr, cx, cy)
    d = np.hypot(x - 0.05, y - 0.10)
    a = smooth(1.05, 0.80, d) * 0.85
    a = a + smooth(1.0, 0.90, np.hypot(x, y - 0.03)) * 0.4
    finish(np.zeros(x.shape + (3,)), np.clip(a, 0, 0.95), w, h).save(out)

def render_dome(out, pxr=96, dark=False):
    """Okrągły przycisk (RESET metalowy / OBEJŚCIE czarny)."""
    w = h = int(2.5 * pxr)
    cx = cy = w / 2
    x, y = grid(w, h, pxr, cx, cy)
    px = 1.0 / (pxr * SS)
    rr = np.hypot(x, y)
    rgb = np.zeros(x.shape + (3,))
    sh = smooth(1.18, 0.92, np.hypot(x - 0.05, y - 0.12)) * 0.8
    alpha = sh.copy()
    # oprawa (pierścień)
    bez = smooth(1.08 + px, 1.08 - px, rr)
    bz = 0.07 + 0.10 * np.clip(-(y) / 1.1, -1, 1) * 0.5
    rgb = rgb * (1 - bez[..., None]) + np.stack([bz, bz, bz * 1.05], -1) * bez[..., None]
    alpha = np.maximum(alpha, bez)
    # kopułka
    R = 0.92
    m = smooth(R + px * 1.5, R - px * 1.5, rr)
    nx_, ny_ = x / R, y / R
    nz_ = np.sqrt(np.clip(1 - nx_ ** 2 - ny_ ** 2, 0, 1))
    k = 0.55  # spłaszczenie kopuły
    ns = norm(np.stack([nx_ * k, ny_ * k, nz_ + (1 - k)], -1))
    if dark:
        r = 2.0 * ns[..., 2:3] * ns - VIEW
        env = 0.22 * np.exp(-((r[..., 1] + 0.55) / 0.3) ** 2) + 0.05 * np.exp(-((r[..., 1] - 0.5) / 0.3) ** 2)
        c = 0.11 + 0.08 * np.clip((ns * LIGHT).sum(-1), 0, 1) + env + 0.18 * phong(ns, 25, 1, 0, 0)
        col = np.stack([c, c, c * 1.04], -1)
    else:
        e = reflect_env_chrome(ns) * 0.8 + 0.5 * phong(ns, 90, 1, 0, 0) + 0.12
        col = np.stack([e, e, e * 0.985], -1)
    edge = smooth(R - 0.03, R, rr)
    col = col * (1 - 0.45 * edge[..., None])
    rgb = rgb * (1 - m[..., None]) + col * m[..., None]
    finish(rgb, alpha, w, h).save(out)

if __name__ == '__main__':
    outdir = sys.argv[1] if len(sys.argv) > 1 else '.'
    os.makedirs(outdir, exist_ok=True)
    render_toggle(True, os.path.join(outdir, 'toggle_up.png'))
    render_toggle(False, os.path.join(outdir, 'toggle_down.png'))
    render_knob_skirt_frames(os.path.join(outdir, 'knob_skirt.png'))
    render_knob_cap(os.path.join(outdir, 'knob_cap_black.png'), False)
    render_knob_cap(os.path.join(outdir, 'knob_cap_gold.png'), True)
    render_knob_shadow(os.path.join(outdir, 'knob_shadow.png'))
    render_dome(os.path.join(outdir, 'dome_metal.png'), dark=False)
    render_dome(os.path.join(outdir, 'dome_dark.png'), dark=True)
    print('ok')
