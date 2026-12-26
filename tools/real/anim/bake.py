#!/usr/bin/env python3
"""Gera em src/ as imagens dos relogios animados, a partir dos mesmos desenhos do esboco (gl.js, cenas.js, horas.js).
Precisa de playwright (Chromium). Uso: python3 bake.py [modulo_com_route]  (o modulo so serve para fontes sem internet)"""
import base64, functools, http.server, importlib, json, os, sys, threading
from playwright.sync_api import sync_playwright
D = os.path.dirname(os.path.abspath(__file__))
class Q(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a): pass
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), functools.partial(Q, directory=D)); threading.Thread(target=srv.serve_forever, daemon=True).start()
with sync_playwright() as p:
    b = p.chromium.launch(args=['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist']); g = b.new_page()
    if len(sys.argv) > 1: importlib.import_module(sys.argv[1]).route(g)
    g.on('pageerror', lambda e: print('erro', e)); g.on('console', lambda m: print(m.text) if m.type == 'error' else None)
    g.goto(f'http://127.0.0.1:{srv.server_port}/bake.html'); g.evaluate("""Promise.all(['100','200','250','400','600','700','720','800'].map(w=>document.fonts.load(w+' 60px "Inter Tight"')).concat(document.fonts.load('500 60px "Cormorant Garamond"')))"""); g.wait_for_timeout(500)
    for k in g.evaluate('Object.keys(BK)'):
        open(f'{D}/src/{k}.png', 'wb').write(base64.b64decode(g.evaluate(f'BK.{k}().toDataURL()')[22:])); print(k)
    print(json.dumps(g.evaluate('LT')))
