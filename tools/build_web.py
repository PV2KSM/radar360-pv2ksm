#!/usr/bin/env python3
"""Compacta as paginas web (gzip) e gera firmware/radar360/WebPage.h e WebArt.h.
- web/index.html   -> painel completo (/)
- web/login.html   -> entrada (/login)
- web/control.html -> controle remoto rapido (/control), instalavel na tela de inicio
- web/art/*        -> imagens e letras do painel, em /a/nome.resumo.ext (o navegador guarda para sempre);
                      nas paginas, {{nome.ext}} vira esse endereco
- icone (PNG 192 e 512) e manifesto do /control, desenhados aqui
"""
import gzip
import hashlib
import io
import json
import math
import pathlib
import re

from PIL import Image, ImageDraw

root = pathlib.Path(__file__).resolve().parent.parent


ART = {p.name: p.read_bytes() for p in sorted((root / "web" / "art").iterdir())}
MIME = {".webp": "image/webp", ".woff2": "font/woff2"}


def art_path(name):
    stem, ext = name.rsplit(".", 1)
    return f"/a/{stem}.{hashlib.sha256(ART[name]).hexdigest()[:8]}.{ext}"


def page(fn):
    """Pagina pronta: enderecos das imagens no lugar dos {{nomes}}."""
    return re.sub(r"\{\{([\w.-]+)\}\}", lambda m: art_path(m[1]), (root / "web" / fn).read_text())


def icon(size):
    """Icone do app: radar redondo com varredura, nas cores do painel."""
    s = size * 4
    im = Image.new("RGB", (s, s), (16, 18, 20))
    d = ImageDraw.Draw(im)
    c = s / 2
    acc = (242, 166, 106)
    # varredura (setor com rastro)
    for i in range(60):
        a0 = -150 + i * 1.0
        col = tuple(int(g + (v - g) * (i / 60) ** 2 * 0.55) for v, g in zip(acc, (16, 18, 20)))
        d.pieslice([c - s * 0.36, c - s * 0.36, c + s * 0.36, c + s * 0.36], a0, a0 + 1.2, fill=col)
    for r, w in ((0.36, 0.012), (0.24, 0.008), (0.12, 0.008)):
        d.ellipse([c - s * r, c - s * r, c + s * r, c + s * r], outline=(74, 58, 46) if r < 0.3 else acc, width=max(2, int(s * w)))
    d.line([c, c, c, c - s * 0.36], fill=acc, width=int(s * 0.012))
    # dois "avioes"
    for ang, dist in ((-40, 0.27), (35, 0.18)):
        x = c + math.cos(math.radians(ang - 90)) * s * dist
        y = c + math.sin(math.radians(ang - 90)) * s * dist
        r = s * 0.022
        d.ellipse([x - r, y - r, x + r, y + r], fill=(255, 244, 232))
    im = im.resize((size, size), Image.LANCZOS)
    b = io.BytesIO()
    im.save(b, "PNG", optimize=True)
    return b.getvalue()


def arr(name, data):
    out = [f"static const size_t {name}_LEN = {len(data)};", f"static const uint8_t {name}[] PROGMEM = {{"]
    for i in range(0, len(data), 24):
        out.append(",".join(f"0x{b:02x}" for b in data[i:i + 24]) + ",")
    out.append("};")
    return out


if __name__ == "__main__":
    manifest = {
        "name": "Radar 360 · Controle", "short_name": "Radar 360", "start_url": "/control", "scope": "/",
        "display": "standalone", "background_color": "#101214", "theme_color": "#101214",
        "icons": [{"src": "/icon.png", "sizes": "192x192", "type": "image/png"},
                  {"src": "/icon512.png", "sizes": "512x512", "type": "image/png", "purpose": "any maskable"}],
    }

    lines = ["// Gerado por tools/build_web.py a partir de web/*.html - nao edite", "#pragma once", "#include <stdint.h>"]
    for name, fn in (("WEB_INDEX_GZ", "index.html"), ("WEB_LOGIN_GZ", "login.html"), ("WEB_CONTROL_GZ", "control.html")):
        html = page(fn).encode()
        gz = gzip.compress(html, compresslevel=9, mtime=0)
        lines += arr(name, gz)
        print(f"{fn} {len(html)} bytes -> gzip {len(gz)} bytes")
    lines += arr("WEB_MANIFEST", json.dumps(manifest, ensure_ascii=False).encode())
    for name, sz in (("WEB_ICON192", 192), ("WEB_ICON512", 512)):
        png = icon(sz)
        lines += arr(name, png)
        print(f"icone {sz}: {len(png)} bytes")
    (root / "firmware" / "radar360" / "WebPage.h").write_text("\n".join(lines) + "\n")

    lines = ["// Gerado por tools/build_web.py a partir de web/art - nao edite", "#pragma once", "#include <stdint.h>"]
    for i, (name, data) in enumerate(ART.items()):
        lines += arr(f"ART_{i}", data)
        print(f"{name}: {len(data)} bytes")
    lines += ["struct WebArtFile { const char *path, *type; const uint8_t *data; size_t len; };", "static const WebArtFile WEB_ART[] = {"]
    lines += [f'  {{"{art_path(n)}", "{MIME[pathlib.Path(n).suffix]}", ART_{i}, ART_{i}_LEN}},' for i, n in enumerate(ART)]
    lines += ["};"]
    (root / "firmware" / "radar360" / "WebArt.h").write_text("\n".join(lines) + "\n")
