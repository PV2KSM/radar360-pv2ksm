"""Itens dos relogios animados para o pacote visual (chamado por tools/build_pack.py)."""
import io
from pathlib import Path
from PIL import Image
SRC = Path(__file__).parent / 'src'


def _j(im, q, sub=2):
    b = io.BytesIO(); im.save(b, 'JPEG', quality=q, subsampling=sub, optimize=True, progressive=False); return b.getvalue()


def entries():
    o = []
    for n, q in (('bg_city', 91), ('bg_aurora2', 91), ('bg_fire', 90), ('bg_nixie', 92), ('bg_hole', 90), ('gears_base', 92)):
        o.append((n, _j(Image.open(SRC / f'{n}.png').convert('RGB'), q, 0)))
    o.append(('earth_day', _j(Image.open(SRC / 'earth_day.png').convert('RGB'), 86)))
    o.append(('gears_sheet', _j(Image.open(SRC / 'gears_sheet.png').convert('RGB'), 88, 0)))
    # folhas em tons de cinza: o aparelho aplica a cor
    for n, q in (('earth_night', 80), ('fire_sheet', 82), ('flap_sheet', 88), ('num_fina', 88), ('num_forte', 88), ('num_contorno', 88), ('num_classica', 88), ('num_digital', 85)):
        o.append((n, _j(Image.open(SRC / f'{n}.png').convert('L'), q, 0)))
    im = Image.open(SRC / 'nixie_sheet.png').convert('RGB'); o.append(('nixie_sheet', _j(im, 88, 0)))
    m = Image.open(SRC / 'aurora_mask.png').convert('L').load()   # altura da serra em cada coluna
    o.append(('aurora_ridge', bytes(next((y for y in range(255) if m[x, y] < 128), 254) for x in range(360))))
    o.append(('hole_map', (SRC / 'hole_map.bin').read_bytes()))
    return o


if __name__ == '__main__':
    t = 0
    for n, b in entries(): print(f'{n:14s}{len(b):8d}'); t += len(b)
    print('total', t)
