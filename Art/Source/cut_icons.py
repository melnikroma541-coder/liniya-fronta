"""Painted sheets from Art/Icons/Sheets -> single icons (python cut_icons.py): I_<Hero>_0-3 skills, I_G_0-40 items, I_Tele, I_Fort, I_Cart, I_Rune_0-3"""
import glob, os
from PIL import Image
D = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/Icons/'; k = 0
for f in sorted(glob.glob(D+'Sheets/ic_*.png')):
    n = os.path.basename(f)[3:-4]; im = Image.open(f).convert('RGB'); g = 3 if n.startswith('Items') else 2; s = im.width/g; e = s*.018
    for i in range(g*g):
        x, y = i % g*s, i//g*s; MORE = ['G_4', *[f'G_{q}' for q in range(18, 41)], 'Tele', 'Fort', 'Cart']; name = {'ItemsA': f'G_{i}', 'ItemsB': f'G_{i+9}', **{f'Items{c}': MORE[k_*9+i] for k_, c in enumerate('CDE')}, 'Runes': f'Rune_{i}'}.get(n, f'{n}_{i}'); im.crop((round(x+e), round(y+e), round(x+s-e), round(y+s-e))).resize((192, 192), 3).save(f'{D}I_{name}.png'); k += 1
print(k, 'icons')
