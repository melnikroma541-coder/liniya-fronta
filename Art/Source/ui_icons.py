"""Icons with painted backgrounds and minimap markers -> Art/Icons (python ui_icons.py, after icons.py)"""
import glob, os, math
from PIL import Image, ImageDraw, ImageFilter, ImageEnhance, ImageChops
D = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/Icons/'; BG = {'Captain': ((58, 128, 122), (6, 18, 22)), 'Hunter': ((112, 128, 52), (12, 20, 8)), 'Gromnitsa': ((60, 104, 158), (6, 12, 28)), 'Lovchiy': ((150, 92, 44), (24, 14, 8)), 'Lekar': ((112, 70, 104), (18, 10, 18)), 'Rubaka': ((66, 74, 150), (10, 10, 26)), 'Top': ((92, 112, 50), (12, 18, 8)), 'Valun': ((122, 108, 78), (18, 15, 10)), 'Nochnitsa': ((88, 76, 118), (12, 10, 20)), 'Travnitsa': ((120, 150, 66), (16, 24, 8)), 'Item': ((170, 112, 44), (26, 14, 7)), 'Wave': ((72, 98, 140), (8, 12, 24)), 'Work': ((112, 92, 66), (18, 14, 10)), 'Boss': ((150, 52, 18), (22, 6, 3)), 'Trophy': ((170, 84, 24), (30, 10, 4))}
def radial(a, b, n=256, c=(.58, .34), r=.78): im = Image.new('RGB', (n, n)); im.putdata([tuple(int(p+(q-p)*min(1, math.hypot(x/n-c[0], y/n-c[1])/r)**.8) for p, q in zip(a, b)) for y in range(n) for x in range(n)]); return im
vig = Image.eval(radial((255,)*3, (0,)*3, c=(.5, .5), r=.95).convert('L'), lambda v: min(255, int(v*1.7)))
for f in sorted(glob.glob(D+'raw_*.png')):
    n = os.path.basename(f)[4:-4]
    if n[-1].isdigit() and n.split('_')[0] not in ('Item', 'Wave', 'Work'): continue   # skills are painted, see cut_icons.py
    a, b = BG[n.split('_')[0]]; im = Image.open(f).convert('RGBA'); g = radial(a, b).convert('RGBA'); g = Image.blend(g, Image.effect_noise((256, 256), 40).convert('RGBA'), .05); al = im.split()[3]
    glow = Image.new('RGBA', (256, 256), (*[min(255, int(x*1.5)) for x in a], 0)); glow.putalpha(al.filter(ImageFilter.GaussianBlur(9)).point(lambda v: int(v*.55))); g.alpha_composite(glow); sh = Image.new('RGBA', (256, 256), (0, 0, 0, 0)); sh.paste((0, 0, 0, 190), (7, 10), al); g.alpha_composite(sh.filter(ImageFilter.GaussianBlur(5))); g.alpha_composite(im)
    o = ImageEnhance.Contrast(g.convert('RGB')).enhance(1.12); o = Image.composite(o, Image.eval(o, lambda v: v//4), vig); o.resize((192, 192), 3).save(D+f'I_{n}.png')
TEAM = {'B': ((60, 214, 190), (10, 62, 58)), 'R': ((240, 70, 44), (74, 14, 8))}; Z = 256
def out(im, n, s=64): im.resize((s, s), 3).save(D+f'I_M_{n}.png')
for t, (c, d) in TEAM.items():
    for h in ('Captain', 'Hunter', 'Gromnitsa', 'Lovchiy', 'Lekar', 'Rubaka', 'Top', 'Valun', 'Nochnitsa', 'Travnitsa'):
        im = Image.new('RGBA', (Z, Z)); q = ImageDraw.Draw(im); q.ellipse((4, 4, 252, 252), fill=(8, 10, 12, 255)); q.ellipse((12, 12, 244, 244), fill=(*c, 255)); m = Image.new('L', (Z, Z)); ImageDraw.Draw(m).ellipse((34, 34, 222, 222), fill=255); p = Image.open(D+f'I_{h}.png').convert('RGBA').resize((Z, Z), 3); im.paste(p, (0, 0), m); out(im, f'{h}_{t}', 96)
    im = Image.new('RGBA', (Z, Z)); q = ImageDraw.Draw(im); P = [(60, 236), (76, 112), (52, 84), (52, 32), (88, 32), (88, 58), (112, 58), (112, 32), (144, 32), (144, 58), (168, 58), (168, 32), (204, 32), (204, 84), (180, 112), (196, 236)]
    q.polygon(P, fill=(*c, 255)); q.line(P+[P[0]], fill=(8, 10, 12, 255), width=16, joint='curve'); q.rectangle((112, 168, 144, 226), fill=(*d, 255)); out(im, f'Tower_{t}')
    im = Image.new('RGBA', (Z, Z)); q = ImageDraw.Draw(im); q.polygon([(128, 6), (250, 128), (128, 250), (6, 128)], fill=(8, 10, 12, 255)); q.polygon([(128, 30), (226, 128), (128, 226), (30, 128)], fill=(*c, 255)); q.polygon([(128, 70), (186, 128), (128, 186), (70, 128)], fill=(*d, 255)); q.ellipse((104, 104, 152, 152), fill=(255, 240, 200, 255)); out(im, f'Throne_{t}')
    im = Image.new('RGBA', (Z, Z)); q = ImageDraw.Draw(im); q.ellipse((40, 40, 216, 216), fill=(8, 10, 12, 255)); q.ellipse((66, 66, 190, 190), fill=(*c, 255)); out(im, f'Dot_{t}', 32)
for n, c in (('Camp', (232, 186, 70)), ('BossMark', (255, 96, 24))):
    im = Image.new('RGBA', (Z, Z)); q = ImageDraw.Draw(im); q.polygon([(128, 10), (246, 226), (10, 226)], fill=(8, 10, 12, 255)); q.polygon([(128, 52), (210, 204), (46, 204)], fill=(*c, 255)); out(im, n)
im = Image.new('RGBA', (Z, Z)); ImageDraw.Draw(im).ellipse((14, 14, 242, 242), outline=(255, 255, 255, 255), width=18); out(im, 'Ping')
# glass over the slots: inner shadow, top light; and a gradient for the bars
im = Image.new('RGBA', (Z, Z)); px = im.load()
for y in range(Z):
    for x in range(Z):
        e = min(x, y, Z-1-x, Z-1-y); s = max(0, 1-e/30)**2*190; g = max(0, 1-y/120)*34*(e > 5); px[x, y] = (0, 0, 0, int(s)) if s > g else (255, 255, 255, int(g))
im.resize((128, 128), 3).save(D+'I_Glass.png'); im = Image.new('RGB', (8, 64)); [im.putpixel((x, y), (int(255*(.62+.38*math.sin(min(1, y/26)*1.57))*(1-.55*max(0, (y-24)/40))),)*3) for x in range(8) for y in range(64)]; im.save(D+'I_Bar.png')
print(len(glob.glob(D+'I_*.png')))
