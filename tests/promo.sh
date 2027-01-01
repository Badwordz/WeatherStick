#!/usr/bin/env bash
# Renders the promo screens (made-up place and weather) to docs/img. Run render.sh first.
set -euo pipefail
cd "$(dirname "$0")"; T=$(mktemp -d); mkdir -p $T/shots
F="-w -std=gnu++17 -DLGFX_LINUX_FB -ffunction-sections -fdata-sections -I .lgfx/src"
g++ -I stubs $F -DHOST_RENDER -O1 -I ../WeatherStick promo.cpp ../WeatherStick/draw.cpp ../WeatherStick/logic.cpp ../WeatherStick/lang.cpp .obj/*.o -Wl,--gc-sections -lpthread -o $T/promo
H=$PWD; (cd $T && ./promo); T=$T python3 - <<'P'
import glob,os
from PIL import Image
D='../docs/img/'; os.makedirs(D,exist_ok=True)
for f in glob.glob(os.environ['T']+'/shots/*.raw'):
    Image.frombytes('RGB',(240,135),open(f,'rb').read()).resize((720,405),0).save(D+os.path.basename(f)[:-4]+'.png')
L=['now','details','rain','hours','week','burn-advice','storm','warnings','night']
S=Image.new('RGB',(3*480+2*12,3*270+2*12),(0,0,0))
for k,n in enumerate(L): S.paste(Image.open(D+n+'.png').resize((480,270),Image.LANCZOS),((k%3)*492,(k//3)*282))
S.save(D+'screens.png')
P
rm -rf $T
