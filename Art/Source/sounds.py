"""Builds every game sound from real recordings (Art/SoundSource) -> Art/Sounds: python sounds.py"""
import numpy as np, wave, os, glob
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT, SRC = ROOT+'/Sounds', ROOT+'/SoundSource'; SR = 44100; rng = np.random.default_rng(5); C = {}
def raw(n):
    if n not in C:
        w = wave.open(glob.glob(f'{SRC}/{n}*.wav')[0]); a = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, w.getnchannels()).mean(1)/32768; r = w.getframerate()
        if r != SR: a = np.interp(np.arange(int(len(a)*SR/r))*r/SR, np.arange(len(a)), a)
        i = np.argmax(np.abs(a) > .02*np.abs(a).max()); C[n] = a[max(0, i-40):]/np.abs(a).max()
    return C[n]
def band(x, lo=20, hi=20000, s=2):
    n = len(x); f = np.fft.rfftfreq(n, 1/SR)+1e-9; return np.fft.irfft(np.fft.rfft(x)/(1+(lo/f)**(2*s))/(1+(f/hi)**(2*s)), n)
def L(n, sp=1, t0=0, d=None, g=1, lo=None, hi=None, k=0, a=.0008):
    """a piece of a recording: speed, start, length, gain, band, extra decay"""
    x = raw(n); x = x[int(t0*SR):]; m = int(len(x)/sp); x = np.interp(np.arange(m)*sp, np.arange(len(x)), x)
    if d: x = x[:int(d*SR)].copy()
    if lo or hi: x = band(x, lo or 20, hi or 20000)
    t = np.arange(len(x))/SR; x = x*np.minimum(1, t/a)*np.exp(-k*t); f = min(len(x)//3, int(.05*SR)); x[-f:] *= np.linspace(1, 0, f)**2; return x*g/max(1e-6, np.abs(x).max())
def mix(d, *p):
    o = np.zeros(int(SR*d))
    for q in p: at, x = q if isinstance(q, tuple) else (0, q); i = int(at*SR); n = min(len(x), len(o)-i); o[i:i+n] += x[:n]
    return o
def bell(x, peak, p=2): t = np.linspace(0, 1, len(x)); return x*np.where(t < peak, (t/peak)**p, ((1-t)/(1-peak))**p)
def room(x, wet=.2, d=.6, k=8, hi=5000):
    n = int(SR*d); ir = band(rng.standard_normal(n)*np.exp(-k*np.arange(n)/SR), 150, hi, 1); ir /= np.sqrt((ir**2).sum()); m = len(x)+n; z = 1 << (m-1).bit_length(); w = np.fft.irfft(np.fft.rfft(x, z)*np.fft.rfft(ir, z), z)[:m]; return np.pad(x, (0, n))+w*wet
def glue(x, k=1.6): x = x/np.abs(x).max(); return np.tanh(x*k)/np.tanh(k)
def save(n, x, peak=.9, k=1.5, loop=False):
    x = band(np.asarray(x), 28, 17000, 2); x = glue(x, k)*peak
    if not loop: f = min(len(x)//3, int(.06*SR)); x[-f:] *= np.linspace(1, 0, f)**2; x[:20] *= np.linspace(0, 1, 20)
    with wave.open(f'{OUT}/S_{n}.wav', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes())
def air(d, sp, lo, hi, pk=.45, g=1): x = np.tile(raw('Steam_Loop02'), 3); C['_s'] = x; return bell(L('_s', sp, rng.uniform(0, 1.5), d, 1, lo, hi), pk)*g
V = lambda i: f'_{i+1}' if i else ''   # Name, Name_2, Name_3
cat, pain = ['Footstep_Metal_Catwalk_Land01', 'Footstep_Metal_Catwalk_Land03', 'Footstep_Metal_Catwalk_Land05'], ['HoffmanEfforts_PainMedium_01', 'HoffmanEfforts_PainMedium_02', 'HoffmanEfforts_PainMedium_03']
rock, smash, tower, drum, crash = 'Footstep_Rock_Land01', 'Smash_CarImpactBridge', 'Smash_MetalTowerFall_Spark', 'drop_kick_01', 'Bloom_crash'
mort = ['MortarFirePlayer01', 'MortarFirePlayer02', 'MortarFirePlayer03']
for i in range(3):
    s = (1, .93, 1.07)[i]
    save('Swing'+V(i), mix(.34, air(.34, .8*s, 180, 2600, .5), air(.26, 1.3*s, 900, 6000, .55, .35)), .55)
    save('HitFlesh'+V(i), room(mix(.45, L(rock, .72*s, 0, .3, 1, None, 3500), L(drum, .95*s, .05, .22, .8, None, 900, 9), L(cat[i], .55*s, 0, .2, .35, 200, 2600, 16)), .10, .25), .95)
    save('HitMetal'+V(i), room(mix(.7, L(smash, 1.25*s, 0, .55, 1, 90, None, 6), L(cat[i], .85*s, 0, .4, .8), L(drum, 1*s, .05, .2, .6, None, 700, 8)), .16, .5), .95)
    save('HitBlade'+V(i), room(mix(.4, L(cat[i], 1.45*s, 0, .35, 1, 350), L(tower, 1.5*s, .1, .3, .5, 900, None, 9), L(rock, 1.1*s, 0, .18, .5)), .10, .3), .8)
    save('Bow'+V(i), mix(.42, L('UprightBass_54', 1.9*s, 0, .22, 1, 90, 3500, 16), L('UprightBass_60', 2.6*s, 0, .12, .6, 300, 6000, 26), L(rock, 1.6*s, 0, .08, .4), (.02, air(.3, 1.2*s, 1200, 7000, .12, .5))), .75)
    save('ArrowHit'+V(i), mix(.28, L(rock, 1.35*s, 0, .2, 1), L('UprightBass_60', 3.1*s, 0, .1, .35, 500, 5000, 35), L(cat[i], 1.9*s, 0, .12, .3, 900, None, 22)), .85)
    save('Step'+V(i), mix(.2, L(rock, .9*s, 0, .18, 1, 60, 2600), L(cat[i], .8*s, 0, .12, .16, 1500, 7000, 20)), .4)
    save('CreepDeath'+V(i), mix(.75, L(pain[i], 1.32*s, 0, .42, 1, 200, 5000), (.26, L(rock, .75, 0, .3, .8, None, 2200)), (.28, L(cat[i], 1.1, 0, .3, .3, 400, None, 10))), .6)
    save('Hurt'+V(i), L(pain[i], .92*s, 0, None, 1, 110, 7000), .7)
save('SwingHeavy', mix(.6, air(.55, .5, 90, 1400, .5), air(.4, .9, 700, 4200, .6, .4), L(pain[1], .86, 0, .5, .45, 120, 5000)), .8)
save('MagicShot', mix(.6, L('SFX_Missle_Ignite_01', 1.5, .1, .55, 1, 120, None, 5), L('SFX_Flame_01', 1.4, .1, .4, .5, 80, 4000, 6)), .6)
save('MagicHit', room(mix(.5, L('GrenadeLauncher_Fire_INT_JScottV3_01', 1.35, .04, .4, 1, 60, 6000, 6), L('SFX_Flame_01', 1.2, .15, .4, .6, 200, 6000, 6)), .15), .7)
save('TowerShot', room(mix(1.4, L('GrenadeLauncher_Fire_INT_JScottV2_01', .8, .04, .8, 1), L(mort[1], 1.1, 0, 1.1, .7, None, None, 2.5), (.04, L('SFX_Missle_Ignite_01', 1.1, .2, .9, .5, 200, None, 3))), .22, .9, 6), .95)
save('TowerFall', room(mix(4.2, L(smash, .55, 0, None, 1), L('boom', 1, 0, 3.5, .9), L(mort[0], .7, 0, None, .9), (.35, L(tower, .6, 0, None, .8)), (.7, L(smash, .7, .1, None, .7)), (1.25, L(rock, .5, 0, None, .8)), (1.5, L(tower, .5, 0, None, .5, None, 3000)), *[(rng.uniform(.5, 2.8), L(rock, rng.uniform(.5, 1.2), 0, None, rng.uniform(.2, .6))) for _ in range(18)]), .3, 1.6, 4), .98, 2)
save('Bash', room(mix(1.3, L(smash, .85, 0, 1.1, 1, None, None, 2.5), L(cat[0], .6, 0, .6, .8), L(drum, .8, .05, .4, .9, None, 500), L(pain[2], .84, 0, .5, .3, 120, 5000)), .22, .8), .98, 1.9)
save('Stun', room(mix(1.0, L(cat[1], .7, 0, .6, 1), L('Vibes_75', .5, 0, .9, .25, None, None, 4), L(drum, .9, .05, .3, .7, None, 500)), .3, .8), .7)
save('Slam', room(mix(2.8, L(mort[0], .85, 0, 2.4, 1, None, None, 1.4), L('boom', 1.15, .02, 2.2, 1), L(smash, .6, 0, 1.6, .7, None, 4000, 2), L(drum, .7, .05, .5, .9, None, 400), *[(rng.uniform(.15, 1.3), L(rock, rng.uniform(.6, 1.4), 0, None, rng.uniform(.15, .45))) for _ in range(14)]), .25, 1.3, 5), .99, 2.1)
save('WarCry', room(mix(2.0, L(pain[0], .60, 0, None, 1, 80, 6000), (.02, L(pain[1], .54, 0, None, .8, 80, 5000)), (.05, L(pain[2], .66, 0, None, .6, 120, 6000)), L('horns_long_36_C2', 1, .1, 1.4, .5, None, None, 1.2), L(drum, .7, .05, .5, .7, None, 400)), .4, 1.4, 4), .95, 2)
save('Whirl', mix(.5, air(.48, .55, 100, 1700, .45), air(.4, 1, 800, 4500, .5, .4), L(cat[2], .9, 0, .25, .18, 500, None, 12)), .85)
save('PowerShot', room(mix(1.2, L('UprightBass_30', 1.7, 0, .5, 1, 50, 4000, 7), L('UprightBass_60', 2.2, 0, .16, .7, 300, 7000, 20), L('GrenadeLauncher_Fire_INT_JScottV5_01', 1.1, .05, .5, .8, None, 3000, 5), (.03, L('SFX_Missle_Ignite_01', 1.7, .1, .9, .6, 700, None, 4))), .2, .8), .95, 1.8)
save('Rain', mix(1.3, *[(q, L(rock, rng.uniform(1.1, 1.8), 0, .18, rng.uniform(.4, 1))) for q in rng.uniform(.05, 1.05, 18)], *[(q, air(.22, 1.5, 1500, 8000, .7, .35)) for q in rng.uniform(0, .9, 12)]), .8)
save('Roll', mix(.75, air(.6, .7, 120, 2200, .4, .7), *[(q, L(rock, sp, 0, None, .9, None, 2400)) for q, sp in ((.05, .8), (.27, .65), (.47, .85))], (.3, L(cat[1], .9, 0, .25, .15, 800, None, 12))), .75)
save('Death', room(mix(1.9, L(pain[1], .74, 0, None, 1, 90, 6000), (.62, L(rock, .55, 0, None, 1)), (.63, L(smash, .9, 0, .9, .55, None, None, 4)), (.8, L(cat[0], .7, 0, None, .5))), .3, 1), .95)
save('Horn', room(mix(4.4, L('horns_long_36_C2', 1, .05, 1.5, 1), L('horns_long_48_C3', 1, .05, 1.5, .7), (1.45, L('horns_long_42_Gb2', 1.0595, .05, 2.6, 1)), (1.45, L('horns_long_54_Gb3', 1.0595, .05, 2.6, .7)), L(drum, .6, .05, None, .5, None, 400), (1.45, L(drum, .6, .05, None, .7, None, 400))), .45, 2, 3), .85)
def chord(names, d, g=1, k=.4): return mix(d, *[L(n, s, .1, d, g/len(names)**.5, None, None, k, .03) for n, s in names])
st = lambda n: 'legatostrings_'+n
save('Victory', room(mix(6.2, chord((('horns_long_48_C3', 1), ('horns_long_54_Gb3', 1.0595), (st('60_c3'), 1), (st('66_gb3'), 1.0595)), 1.1), (1.0, chord((('horns_long_57_A3', .7937*1.0), ('horns_long_60_C4', 1), (st('57_a2'), .7937), (st('63_eb3'), 1)), 1.1)), (2.0, chord((('horns_long_48_C3', 1), ('horns_long_54_Gb3', 1.0595), ('horns_long_60_C4', 1.2599), (st('48_c2'), 1), (st('60_c3'), 1.2599), (st('72_c4'), 1)), 3.6, 1.4)), *[(q, L(drum, .6, .05, None, .8, None, 500)) for q in (0, 1, 1.75, 2)], (2, L(crash, 1, 0, 3.5, .4))), .4, 2, 3), .95)
save('Defeat', room(mix(6.0, chord(((st('48_c2'), 1), (st('51_eb2'), 1), (st('54_gb2'), 1.0595)), 2.2, 1.2), (1.9, chord(((st('48_c2'), .8909), (st('54_gb2'), .8909), (st('60_c3'), .8909)), 1.9)), (3.5, chord(((st('36_c1'), 1), ('horns_long_36_C2', 1), (st('51_eb2'), 1), (st('54_gb2'), 1)), 2.4, 1.3)), (0, L('boom', 1, 0, None, .6)), (3.5, L('boom', .8, 0, None, .8))), .4, 2, 3), .9)
save('LevelUp', room(mix(2.0, chord(((st('60_c3'), 1), (st('66_gb3'), 1.0595), (st('72_c4'), 1), ('horns_long_48_C3', 1)), 1.6, 1, 1.5), L(drum, .8, .05, None, .7, None, 600), L('Vibes_75', 1, 0, 1.2, .3, None, None, 3)), .35, 1.2), .75)
save('Coin', mix(.4, L(cat[2], 3.4, 0, .16, .7, 2200, None, 18), (.05, L(cat[0], 3.9, 0, .16, .8, 2600, None, 20)), (.09, L('Vibes_78', 2.8, 0, .3, .35, None, None, 12))), .5)
save('Deny', mix(.5, L(cat[1], 1.8, 0, .2, .8, 500, None, 12), (.05, L(rock, .8, 0, .25, .7))), .5)
save('Buy', mix(.6, L(cat[0], 2.4, 0, .25, .8, 900, None, 12), (.07, L(cat[2], 3.0, 0, .25, .9, 1500, None, 12)), L('Object_PickUp', 1, 0, .5, .4)), .6)
save('Error', mix(.4, L(rock, .6, 0, .22, 1, None, 900), (.11, L(rock, .5, 0, .25, .9, None, 800))), .5); save('Click', mix(.16, L(cat[1], 2.6, 0, .1, .6, 1200, None, 30), L(rock, 1.8, 0, .1, .8)), .4)
save('Alarm', room(mix(1.8, L('horns_long_45_A2', 1, .05, .55, 1), (.6, L('horns_long_45_A2', 1.0595, .05, .9, 1))), .35, 1.2), .6)
n = 24*SR; t = np.arange(n)/SR; w = np.fft.irfft(np.fft.rfft(rng.standard_normal(n))*(lambda f: 1/(1+(110/f)**3)/(1+(f/520)**3))(np.fft.rfftfreq(n, 1/SR)+1e-6), n); w = w/np.abs(w).max()*(.65+.35*np.sin(2*np.pi*t*3/24)*np.sin(2*np.pi*t*2/24)); lv = np.fft.irfft(np.fft.rfft(rng.standard_normal(n))*(lambda f: 1/(1+(2500/f)**3)/(1+(f/7000)**3))(np.fft.rfftfreq(n, 1/SR)+1e-6), n); lv = lv/np.abs(lv).max()*(.5+.5*np.sin(2*np.pi*t*5/24))**2; save('Ambient', w+.22*lv, .3, 1, True)
