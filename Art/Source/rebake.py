"""Textures only (colour, relief, surface classes) for every rigged character, geometry and UVs untouched: ONLY=Captain,Hunter bash run.sh rebake.py"""
from anims import *
from export import bake, TEX
for n in (os.environ.get('ONLY') or ','.join(BUILD)).split(','):
    f = f'{TEX}/T_{n}_MK.png'; old = open(f, 'rb').read() if os.path.exists(f) else None
    reset(); scene_setup(64, 64); random.seed(7); bake(BUILD[n][0]()); print('BAKED', n, 'same layout' if old == open(f, 'rb').read() else 'LAYOUT CHANGED: export the FBX again')
