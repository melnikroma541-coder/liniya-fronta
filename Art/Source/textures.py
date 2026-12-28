"""Seamless ground and detail textures -> Art/Textures/Tile (python textures.py). *_C colour with height in alpha, *_N normal (DirectX, for Unreal)"""
import numpy as np, os
from PIL import Image
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'Textures', 'Tile'); os.makedirs(OUT, exist_ok=True)
R = np.random.default_rng(9); N = 1024
fx, fy = np.meshgrid(np.fft.fftfreq(N)*N, np.fft.fftfreq(N)*N); F = np.hypot(fx, fy); F[0, 0] = 1
def nz(lo, hi, p=1.0, ax=1, ay=1):
    f = np.hypot(fx*ax, fy*ay); f[0, 0] = 1e9; x = np.fft.ifft2(np.fft.fft2(R.standard_normal((N, N)))*f**-p*(f > lo)*(f < hi)).real; x -= x.mean(); return x/x.std()
def n01(x): a, b = np.percentile(x, (1, 99)); return np.clip((x-a)/(b-a), 0, 1)
def sm(a, b, x): t = np.clip((x-a)/(b-a), 0, 1); return t*t*(3-2*t)
def blur(x, s): return np.fft.ifft2(np.fft.fft2(x)*np.exp(-2*(np.pi*F*s/N)**2)).real
def cells(k, jit=.9, warp=0):
    """tileable Worley: nearest and second distance, cell id"""
    g = (np.stack(np.meshgrid(np.arange(k), np.arange(k)), -1)+.5+R.uniform(-.5, .5, (k, k, 2))*jit)/k; y, x = np.mgrid[0:N, 0:N]/N; x = (x+nz(3, 60, 1.3)*warp/k) % 1; y = (y+nz(3, 60, 1.3)*warp/k) % 1; ci, cj = (x*k).astype(int), (y*k).astype(int)
    d1 = np.full((N, N), 9.); d2 = d1.copy(); cid = np.zeros((N, N), int)
    for a in range(-2, 3):
        for b in range(-2, 3):
            ii, jj = ci+a, cj+b; p = g[jj % k, ii % k]; dx = p[..., 0]+np.floor(ii/k)-x; dy = p[..., 1]+np.floor(jj/k)-y; d = np.hypot(dx, dy)*k; c = d < d1
            d2 = np.where(c, d1, np.minimum(d2, d)); cid = np.where(c, (jj % k)*k+ii % k, cid); d1 = np.minimum(d1, d)
    return d1, d2, cid
def normal(h, s):
    dx = (np.roll(h, -1, 1)-np.roll(h, 1, 1))*s; dy = (np.roll(h, -1, 0)-np.roll(h, 1, 0))*s; n = np.stack((-dx, -dy, np.ones_like(h)), -1); n /= np.linalg.norm(n, axis=-1, keepdims=True); return n*.5+.5
def grad(t, *stops):
    c = np.array([[int(s[i:i+2], 16)/255 for i in (0, 2, 4)] for s in stops]); t = np.clip(t, 0, 1)*(len(c)-1); i = np.minimum(t.astype(int), len(c)-2); f = (t-i)[..., None]; return c[i]*(1-f)+c[i+1]*f
def save(n, col, h, s, ao=.5):
    cav = np.clip((h-blur(h, 6))*3, -1, 1)
    if col is not None:
        col = np.clip(col*(1+ao*cav[..., None]), 0, 1); Image.fromarray((np.dstack((col, n01(h)))*255).astype('uint8'), 'RGBA').save(f'{OUT}/{n}_C.png')
    Image.fromarray((normal(h, s)*255).astype('uint8')).save(f'{OUT}/{n}_N.png')
def pebbles(k, keep, rmin, rmax):
    d1, d2, cid = cells(k, .9, .05); d1 = d1*(1+.32*nz(k*1.2, k*5, .8)*.5)+.12*(d1/np.maximum(d2, 1e-3)); r = R.uniform(rmin, rmax, k*k)*(R.random(k*k) < keep); rr = r[cid]; t = np.where(rr > 0, 1-(d1/np.maximum(rr, 1e-3))**2, -1); return np.sqrt(np.clip(t, 0, 1))*rr, cid, t > 0
# packed dirt with stones
base = n01(nz(1, 400, 1.35)); fine = n01(nz(30, 512, .6)); h = base*.55+fine*.16; c = grad(base*.75+fine*.25, '3b2c1f', '5a4531', '7a6149', '927a5e')
for k, keep, a, b, hh in ((64, .4, .15, .42, .16), (30, .2, .16, .4, .4), (12, .12, .16, .34, .8)):
    p, cid, m = pebbles(k, keep, a, b); tone = R.uniform(.55, 1.2, k*k)[cid][..., None]; pc = grad(R.random(k*k)[cid]*.7+fine*.3, '4a4036', '6d6152', '877a68')*tone*(.7+.5*fine[..., None]); c = np.where(m[..., None], pc, c); h = np.where(m, h*.5+p*hh+.12, h)
save('Dirt', c, h, 5, .55)
# forest floor under the grass: soil, moss, litter
b2 = n01(nz(1, 300, 1.3)); f2 = n01(nz(25, 512, .5)); moss = sm(.42, .62, n01(nz(2, 200, 1.2))); c = grad(b2*.6+f2*.4, '241c12', '3a2e1d', '4e3f28'); mc = grad(f2, '1d2410', '30391a', '474f28'); c = c*(1-moss[..., None])+mc*moss[..., None]; h = b2*.4+f2*.22+moss*.12*f2
for k in (48, 30):
    d1, d2, cid = cells(k); an = R.uniform(0, np.pi, k*k)[cid]; y, x = np.mgrid[0:N, 0:N]; bl = sm(.0, .3, .33-d1)*(R.random(k*k) < .3)[cid]; lc = grad(R.random(k*k)[cid], '4a3517', '6d5123', '5a5a20'); c = c*(1-bl[..., None]*.8)+lc*bl[..., None]*.8; h += bl*.16
save('Soil', c, h, 5, .6)
# rock: strata, cracks, lichen
b3 = n01(nz(1, 512, 1.55)); st = n01(nz(1, 200, 1.2, .35, 1.6)); f3 = n01(nz(40, 512, .5)); d1, d2, _ = cells(5, .95, .22); w = n01(nz(2, 60, 1.2)); cr = (1-sm(.0, .035, (d2-d1)+(w-.35)*.10))*sm(.35, .7, n01(nz(1, 12, 1))); h = b3*.75+st*.35+f3*.08-cr*.3
c = grad(b3*.45+st*.4+f3*.15, '3f3e3d', '5f5c58', '7f7a73', '9b948a'); li = sm(.68, .82, n01(nz(4, 200, 1)))*.5; c = c*(1-li[..., None])+grad(f3, '6b6c4a', '8b8a62')*li[..., None]; c *= (1-.5*cr)[..., None]; save('Rock', c, h, 7, .6)
# paving: irregular worn slabs
rows, cols = 5, 4; y, x = np.mgrid[0:N, 0:N]/N; wob = nz(2, 14, 1.4)*.006; yy = (y+wob)*rows; r_ = np.floor(yy).astype(int) % rows; off = np.array([0, .45, .15, .6, .3])[r_]; xx = (x+np.roll(wob, 200, 0))*cols+off; q = np.floor(xx).astype(int) % cols; e = np.minimum(np.minimum(xx % 1, 1-xx % 1)*N/cols, np.minimum(yy % 1, 1-yy % 1)*N/rows)
edge = sm(3, 15, e+nz(8, 120, 1)*2.2); tid = r_*cols+q; ton = R.uniform(.78, 1.15, rows*cols)[tid]; b4 = n01(nz(2, 512, 1.3)); f4 = n01(nz(60, 512, .4)); h = edge*(.8+R.uniform(-.1, .1, rows*cols)[tid])+b4*.16*edge+f4*.05
c = grad(b4*.7+f4*.3, '57514a', '78716a', '938b80')*ton[..., None]; c = c*edge[..., None]+grad(f4, '1f1a13', '35301f', '3a4420')*(1-edge)[..., None]; save('Slab', c, h, 7, .5)
# detail normals for the characters and buildings
y, x = np.mgrid[0:N, 0:N]*2*np.pi/N; k = 64; wv = np.where((np.floor(x*k/(2*np.pi))+np.floor(y*k/(2*np.pi))) % 2 == 0, np.abs(np.sin(x*k/2)), np.abs(np.sin(y*k/2))); save('Cloth', None, wv*.55+nz(4, 300, .9)*.05, 2.2)
d1, d2, _ = cells(56); save('Leather', None, sm(0, .35, d2-d1)*.5+n01(nz(2, 200, 1.3))*.7, 3)
sc = np.zeros((N, N))
for _ in range(420):
    a = R.uniform(0, np.pi); L = R.uniform(30, 260); p = R.uniform(0, N, 2); t = np.linspace(0, 1, int(L*2)); i = ((p[0]+np.cos(a)*t*L) % N).astype(int); j = ((p[1]+np.sin(a)*t*L) % N).astype(int); sc[j, i] -= R.uniform(.15, .9)
d1, d2, _ = cells(14); save('Metal', None, blur(sc, .7)*1.1+np.sqrt(np.clip(d1, 0, 1))*.22+nz(20, 512, .6)*.02, 3)
save('Stone', None, n01(nz(2, 512, 1.15))*.9+n01(nz(60, 512, .3))*.16-(R.random((N, N)) < .002)*.5, 6)
# grey variation used for roughness and stains: R broad, G fine, B scratches
Image.fromarray((np.dstack((n01(nz(1, 60, 1.3)), n01(nz(10, 512, .8)), n01(-blur(sc, .8))))*255).astype('uint8')).save(f'{OUT}/Vary.png'); print(sorted(os.listdir(OUT)))
