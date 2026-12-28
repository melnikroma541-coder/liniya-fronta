"""One sound per ability: Art/SoundSource/skills/*.mp3 (ElevenLabs takes) -> Art/Sounds/S_<Hero>_<n>.wav: python skill_sounds.py [new takes folder]"""
import numpy as np, os, shutil, subprocess, sys, wave
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); SRC, OUT, SR = ROOT+'/SoundSource/skills', ROOT+'/Sounds', 44100
# name: (loudness of the loudest 0.1 s in dB, (take, start, length, gain, place) ...)
T = {
 'Captain_0': (-7, ('Captain_0.1', 0, 1)), 'Captain_1': (-6, ('Captain_1.2', .43, 2.4)), 'Captain_2': (-7.5, ('Captain_2.2', .5, 2)), 'Captain_3': (-9, ('Captain_3.1', .48, .4)),
 'Gromnitsa_0': (-9.5, ('Gromnitsa_0.1', .25, .7)), 'Gromnitsa_1': (-12, ('Gromnitsa_1.1', .04, .95)), 'Gromnitsa_1b': (-6, ('Gromnitsa_1b.1', .23, 3)), 'Gromnitsa_2': (-9.5, ('Gromnitsa_2.2', .2, 1.1)), 'Gromnitsa_3': (-8.5, ('Gromnitsa_3.1', 1, 5.5)), 'Zap': (-10, ('Gromnitsa_0.3', .05, .5)),
 'Hunter_0': (-7.5, ('Hunter_0.2', .54, .8)), 'Hunter_1': (-10.5, ('Hunter_1.1', 1.22, .9)), 'Hunter_2': (-12, ('Hunter_2.2', .68, .9)), 'Hunter_3': (-9.5, ('Hunter_3.1', .56, .4)),
 'Lovchiy_0': (-9.5, ('Lovchiy_0.1', .82, .8)), 'Lovchiy_1': (-11, ('Lovchiy_1.2', .54, .9)), 'Lovchiy_1b': (-8, ('Lovchiy_1b.3', .89, .5)), 'Lovchiy_2': (-9, ('Lovchiy_2.2', 1.8, 2.6)), 'Lovchiy_3': (-9, ('Lovchiy_3.1', .4, 4.2)),
 'Lekar_0': (-12, ('Lekar_0.2', .27, 1.6)), 'Lekar_1': (-8.5, ('Lekar_1.2', .19, 1.5)), 'Lekar_2': (-11, ('Lekar_2.4', 1.32, .35), ('Lekar_2.2', .5, 1.1, .35, .08)), 'Lekar_3': (-8.5, ('Lekar_3.3', .03, 3.6)),
 'Rubaka_0': (-9, ('Rubaka_0.3', .11, .6)), 'Rubaka_1': (-10.5, ('Rubaka_1.2', .4, .9)), 'Rubaka_2': (-9.5, ('Rubaka_2.4', .33, .9), ('Rubaka_2.4', .33, .8, .8, .26)), 'Rubaka_3': (-8.5, ('Rubaka_3.1', .47, 2.1), ('Rubaka_3.1', .47, 1.7, .8, .4)),
 'Top_0': (-9, ('Top_0.1', .36, 2)), 'Top_1': (-10.5, ('Top_1.2', 1, 1.8)), 'Top_2': (-12, ('Top_2.2', .42, 1.1)), 'Top_3': (-8, ('Top_3.1', .84, 4)),
 'Valun_0': (-8, ('Valun_0.2', .06, 1.4)), 'Valun_1': (-9, ('Valun_1.2', 2.3, 1.9)), 'Valun_2': (-8.5, ('Valun_2.2', .72, .6)), 'Valun_2b': (-8, ('Valun_2b.1', 1.1, 1.2), ('SwingHeavy', 0, .6, .5, .1)), 'Valun_3': (-6.5, ('Valun_3.2', 1.05, 2.6), ('Slam', 0, 2, .7, 0)),
 'Nochnitsa_0': (-7.5, ('Nochnitsa_0.1', 1.55, .8)), 'Nochnitsa_1': (-9, ('Nochnitsa_1.2', .7, 1)), 'Nochnitsa_2': (-11.5, ('Nochnitsa_2.2', .54, 3.6)), 'Nochnitsa_3': (-8.5, ('Nochnitsa_3.1', 4.8, 6)),
 'Travnitsa_0': (-9, ('Travnitsa_0.2', 1.32, 1.8)), 'Travnitsa_1': (-10, ('Travnitsa_1.1', 1.97, .8)), 'Travnitsa_2': (-12, ('Travnitsa_2.5', .2, 1.6), ('Travnitsa_2b.5', .05, 1.2, .35, .2)), 'Travnitsa_2b': (-12, ('Travnitsa_2b.4', .02, 1.3)), 'Travnitsa_3': (-9.5, ('Travnitsa_3.5', 0, 1.8), ('Travnitsa_3.1', 8.8, 5, .3, .3)),
 # the journey home, the fortress, items, a mark
 'Tele': (-11, ('Tele.1', .04, 1.9), ('Tele.2', .17, 1.9, .9, 1.1)), 'TeleDone': (-7, ('TeleDone.1', .09, 1.9)), 'Fort': (-8.5, ('Fort.2', .13, 4)), 'Blink': (-9, ('Blink.1', .1, .36)), 'Smoke': (-10, ('Smoke.1', .3, 1.2)), 'Amber': (-10, ('Amber.1', .24, 2.3)),
 'Drum': (-7.5, ('Drum.1', 0, 2.2)), 'Greed': (-10, ('Greed.1', .6, 1.8)), 'Sun': (-6.5, ('Sun.1', .22, 2.6)), 'Sands': (-10, ('Sands.1', 2.9, 2)), 'Revive': (-8, ('Revive.1', 1.22, 2.8)), 'Ping': (-12, ('Ping.1', 0, .9)),
}
def cut(take, at, d, g=1, place=0):
    f = f'{SRC}/{take}.mp3'
    if not os.path.exists(f):
        own = f'{OUT}/S_{take}.wav'
        if os.path.exists(own): f = own                                  # a layer from the game's own sounds
        else: os.makedirs(SRC, exist_ok=True); shutil.copy(f'{sys.argv[1]}/{take}.mp3', f)
    x = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', f, '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True, check=True).stdout, np.float32).astype(float)
    x = x[int(at*SR):int((at+d)*SR)]; n = min(int(.004*SR), len(x)); x[:n] *= np.linspace(0, 1, n); m = int(min(.5, d*.35)*SR); x[-m:] *= np.linspace(1, 0, m)**1.5
    return np.concatenate([np.zeros(int(place*SR)), x*g/np.abs(x).max()])
def loud(x): h = int(.1*SR); return 20*np.log10(np.sqrt(np.convolve(np.pad(x, h)**2, np.ones(h)/h, 'valid').max()))
def make(name, db, *layers):
    p = [cut(*q) for q in layers]; x = np.zeros(max(map(len, p)))
    for q in p: x[:len(q)] += q
    f = np.fft.rfftfreq(len(x), 1/SR); x = np.fft.irfft(np.fft.rfft(x)/(1+(35/(f+1e-9))**4), len(x)); g = 10**((db-loud(x))/20)
    for _ in range(12): y = np.tanh(x*g/.95)*.95; g *= 10**((db-loud(y))/20)                        # soft ceiling, so quiet and peaky takes still reach the level
    hot = np.mean(np.abs(x*g) > .95)
    with wave.open(f'{OUT}/S_{name}.wav', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((y*32767).astype('<i2').tobytes())
    print(f'{name:13} {len(y)/SR:4.2f}s {loud(y):6.1f} dB (asked {db}) peak {np.abs(y).max():.2f} squashed {hot*100:.1f}%')
    assert abs(loud(y)-db) < 1 and len(y) > .3*SR, name
if __name__ == '__main__':
    for n, (db, *layers) in T.items(): make(n, db, *layers)
