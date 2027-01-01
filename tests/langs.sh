#!/usr/bin/env bash
# Checks every language: texts must fit on the screen. Writes shots/lang_*.png. Run render.sh first.
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p shots
F="-w -std=gnu++17 -DLGFX_LINUX_FB -ffunction-sections -fdata-sections -I .lgfx/src"
g++ -I stubs $F -DHOST_RENDER -O1 -I ../WeatherStick langs.cpp ../WeatherStick/draw.cpp ../WeatherStick/logic.cpp ../WeatherStick/lang.cpp .obj/*.o -Wl,--gc-sections -lpthread -o langs_bin
./langs_bin | sort -u; rm -f langs_bin
python3 - <<'P'
import glob,os
from PIL import Image
for l in ('en','nl','de','fr','zh'):
    f=sorted(glob.glob(f'shots/{l}_*.raw')); S=Image.new('RGB',(4*490,2*280),(30,30,30))
    for i,p in enumerate(f): S.paste(Image.frombytes('RGB',(240,135),open(p,'rb').read()).resize((480,270),0),((i%4)*490,(i//4)*280)); os.remove(p)
    S.save(f'shots/lang_{l}.png')
if os.path.exists('shots/tmp.raw'): os.remove('shots/tmp.raw')
P
