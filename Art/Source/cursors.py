"""Hardware mouse cursors -> Content/Cursors (python cursors.py). Plain PNG files, the engine reads them as they are."""
import os
from PIL import Image, ImageDraw, ImageFilter
OUT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))+'/Content/Cursors/'; os.makedirs(OUT, exist_ok=True)
Z, K = 48, 8   # final size, supersampling; the hot spot is the tip at (3, 3)
def cursor(name, left, right, rim, glow=None, extra=None):
    im = Image.new('RGBA', (Z*K, Z*K)); s = lambda P: [(x*K, y*K) for x, y in P]
    if glow: g = Image.new('RGBA', im.size); ImageDraw.Draw(g).polygon(s([(3, 3), (39, 11), (30, 30), (11, 39)]), fill=(*glow, 230)); im.alpha_composite(g.filter(ImageFilter.GaussianBlur(3*K)))
    d = ImageDraw.Draw(im); o = [(3, 3), (39, 11), (26, 18), (18, 26), (11, 39)]
    d.line(s(o+o[:2]), fill=(10, 10, 12, 255), width=5*K, joint='curve'); d.line(s([(20, 20), (36, 36)]), fill=(10, 10, 12, 255), width=9*K); d.line(s([(20, 20), (35, 35)]), fill=(96, 58, 34, 255), width=5*K); d.line(s([(27, 27), (30, 30)]), fill=(*rim, 255), width=7*K)
    d.polygon(s([(3, 3), (18, 26), (11, 39)]), fill=(*left, 255)); d.polygon(s([(3, 3), (39, 11), (26, 18), (18, 26)]), fill=(*right, 255)); d.line(s(o+o[:2]), fill=(*rim, 255), width=int(1.6*K), joint='curve')
    if extra: extra(d, s)
    im.resize((Z, Z), Image.LANCZOS).save(f'{OUT}{name}.png')
STEEL, LIGHT, COPPER = (120, 128, 142), (206, 212, 222), (196, 122, 66)
cursor('Normal', STEEL, LIGHT, COPPER)
cursor('Attack', (150, 34, 16), (255, 112, 58), (255, 196, 96), (255, 40, 10))
cursor('Ally', (20, 112, 98), (104, 232, 206), COPPER, (20, 200, 160))
def crack(d, s): d.line(s([(8, 24), (17, 17), (15, 11), (27, 7)]), fill=(12, 8, 18, 255), width=int(2.6*K), joint='curve')
cursor('Deny', (92, 48, 140), (194, 140, 246), COPPER, (130, 50, 220), crack)
def cross(d, s):
    for w, c in ((7, (10, 10, 12, 255)), (4, (214, 60, 40, 255))): d.line(s([(30, 30), (44, 44)]), fill=c, width=w*K); d.line(s([(44, 30), (30, 44)]), fill=c, width=w*K)
cursor('No', (62, 64, 70), (112, 114, 120), (84, 78, 74), None, cross)
print(sorted(os.listdir(OUT)))
