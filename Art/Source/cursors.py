"""Hardware mouse cursors -> Content/Cursors/<Set>/<32|48|64>/<State>.png (python cursors.py). Plain PNG files, the engine reads them as they are."""
import os, math
from PIL import Image, ImageDraw, ImageFilter
OUT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))+'/Content/Cursors/'
Z, K = 48, 8   # drawing size, supersampling; the hot spot is the tip at (3, 3), for the rune the middle
INK, WOOD = (10, 10, 12, 255), (96, 58, 34, 255)
STATES = dict(Normal=((120, 128, 142), (206, 212, 222), (196, 122, 66), None), Attack=((150, 34, 16), (255, 112, 58), (255, 196, 96), (255, 40, 10)), Ally=((20, 112, 98), (104, 232, 206), (196, 122, 66), (20, 200, 160)), Deny=((92, 48, 140), (194, 140, 246), (196, 122, 66), (130, 50, 220)), No=((62, 64, 70), (112, 114, 120), (84, 78, 74), None))
def pt(P): return [(x*K, y*K) for x, y in P]
def line(d, P, c, w): d.line(pt(P), fill=c if len(c) == 4 else (*c, 255), width=int(w*K), joint='curve')
def poly(d, P, c, rim=None, w=1.4): line(d, P+P[:2], INK, w+3.2); d.polygon(pt(P), fill=(*c, 255)); rim and line(d, P+P[:2], rim, w)
def arrow(d, a, b, r):
    o = [(3, 3), (39, 11), (26, 18), (18, 26), (11, 39)]; line(d, o+o[:2], INK, 5); line(d, [(20, 20), (36, 36)], INK, 9); line(d, [(20, 20), (35, 35)], WOOD, 5); line(d, [(27, 27), (30, 30)], r, 7)
    d.polygon(pt([(3, 3), (18, 26), (11, 39)]), fill=(*a, 255)); d.polygon(pt([(3, 3), (39, 11), (26, 18), (18, 26)]), fill=(*b, 255)); line(d, o+o[:2], r, 1.6)
def glove(d, a, b, r):
    # an armoured hand with the first finger stretched towards the tip
    poly(d, [(20, 25), (31, 14), (43, 24), (42, 36), (32, 43), (22, 38)], a, r); poly(d, [(3, 3), (10, 4), (28, 21), (21, 28), (5, 10)], b, r)
    for i in range(3): x = 30+i*4.2; y = 15.5+i*4.6; poly(d, [(x, y), (x+5.5, y-1), (x+8, y+5), (x+2, y+7)], b, r, 1)
    poly(d, [(17, 29), (23, 26), (27, 33), (22, 37)], b, r, 1); poly(d, [(33, 43), (42, 35), (46, 39), (37, 47)], r, None); line(d, [(12, 9), (9, 12)], r, 1.4); line(d, [(18, 15), (15, 18)], r, 1.4)
def sword(d, a, b, r):
    o = [(3, 3), (12, 6), (32, 26), (26, 32), (6, 12)]; line(d, o+o[:2], INK, 4.4); line(d, [(30, 30), (43, 43)], INK, 9); d.polygon(pt([(3, 3), (12, 6), (32, 26), (29, 29)]), fill=(*b, 255)); d.polygon(pt([(3, 3), (6, 12), (26, 32), (29, 29)]), fill=(*a, 255)); line(d, [(8, 8), (28, 28)], (255, 255, 255, 150), .8)
    line(d, [(22, 37), (37, 22)], INK, 8); line(d, [(22, 37), (37, 22)], r, 4.6); line(d, [(31, 31), (42, 42)], WOOD, 5); d.ellipse((*pt([(39, 39)])[0], *pt([(46.5, 46.5)])[0]), fill=(*r, 255), outline=INK, width=int(1.4*K))
def claw(d, a, b, r):
    P = [(3, 3)]+[(3+34*math.sin(t)*.98, 3+36*(1-math.cos(t))*.95+4*t) for t in [i*.16 for i in range(1, 9)]]+[(44, 40), (36, 44)]+[(30-26*i/7, 40-37*(i/7)**.6) for i in range(1, 7)]
    poly(d, P, a, None); d.polygon(pt(P[:9]+[(26, 24), (12, 10)]), fill=(*b, 255)); line(d, P+P[:2], r, 1.5); poly(d, [(30, 36), (40, 28), (46, 38), (38, 46)], r, None); line(d, [(34, 39), (41, 33)], INK, 1.4)
def rune(d, a, b, r):
    c = 24
    for R, col, w in ((19, INK, 6), (19, r, 2.4), (13, INK, 4), (13, b, 1.6)): d.ellipse((*pt([(c-R, c-R)])[0], *pt([(c+R, c+R)])[0]), outline=col if len(col) == 4 else (*col, 255), width=int(w*K))
    for i in range(4): t = math.pi/2*i; x, y = math.cos(t), math.sin(t); poly(d, [(c+x*22-y*3.4, c+y*22+x*3.4), (c+x*22+y*3.4, c+y*22-x*3.4), (c+x*8, c+y*8)], b, r, .9)
    d.ellipse((*pt([(c-2.4, c-2.4)])[0], *pt([(c+2.4, c+2.4)])[0]), fill=(255, 255, 255, 255), outline=INK, width=K)
def plain(d, a, b, r): o = [(3, 3), (3, 37), (12, 29), (18, 43), (25, 40), (19, 26.5), (32, 26)]; line(d, o+o[:2], INK, 6); d.polygon(pt(o), fill=(*b, 255)); line(d, o+o[:2], (255, 255, 255), 1.6)
BRIGHT = dict(Normal=(255, 214, 40), Attack=(255, 50, 30), Ally=(40, 240, 170), Deny=(190, 90, 255), No=(130, 130, 136))
sheet = Image.new('RGBA', (5*72, 6*72), (54, 74, 48, 255))
for row, (name, f) in enumerate(dict(Arrow=arrow, Glove=glove, Sword=sword, Claw=claw, Rune=rune, Plain=plain).items()):
    for col, (st, (a, b, r, glow)) in enumerate(STATES.items()):
        if name == 'Plain': a = b = BRIGHT[st]
        im = Image.new('RGBA', (Z*K, Z*K)); d = ImageDraw.Draw(im); f(d, a, b, r)
        if glow: g = Image.new('RGBA', im.size, (*glow, 0)); g.putalpha(im.getchannel('A').filter(ImageFilter.GaussianBlur(2.6*K)).point(lambda v: min(255, int(v*1.1)))); g.alpha_composite(im); im = g; d = ImageDraw.Draw(im)
        if st == 'Deny': line(d, [(8, 24), (17, 17), (15, 11), (27, 7)] if name != 'Rune' else [(8, 30), (20, 26), (26, 20), (40, 18)], (12, 8, 18, 255), 2.2)
        if st == 'No':
            for w, c in ((7, INK), (4, (214, 60, 40, 255))): line(d, [(31, 31), (44, 44)], c, w); line(d, [(44, 31), (31, 44)], c, w)
        for px in (32, 48, 64): o = f'{OUT}{name}/{px}/'; os.makedirs(o, exist_ok=True); q = im.resize((px, px), Image.LANCZOS); q.save(f'{o}{st}.png'); px == 64 and sheet.alpha_composite(q, (col*72+4, row*72+4))
sheet.save(os.path.dirname(OUT[:-1])+'/../Saved/cursors.png'); print('6 sets')
