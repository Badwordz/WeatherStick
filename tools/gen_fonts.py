# Adds the accented letters to the DejaVu fonts of M5GFX: the plain letters are copied unchanged, the accented ones are
# drawn from DejaVuSans.ttf at the same size. usage: gen_fonts.py <M5GFX/src/lgfx/Fonts/Custom> <DejaVuSans.ttf> <out.h>
import re,sys,freetype as ft
src,ttf,out=sys.argv[1:4]
EXTRA=[c for c in range(0xA0,0x180) if c not in(0xA0,0xAD)]
def load(n):
    s=open(f'{src}/DejaVu{n}.h').read(); s=re.sub(r'//[^\n]*','',s); s=re.sub(r'/\*.*?\*/','',s,flags=re.S)
    bm=[int(x,16) for x in re.findall(r'0x[0-9A-Fa-f]{1,2}\b',s[s.index('Bitmaps'):s.index('};')])]
    g=s[s.index('Glyphs'):]; gl=[tuple(map(int,m)) for m in re.findall(r'\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\s*\}',g[:g.index('};')])]
    adv=int(re.search(r'0x20,\s*0x7e,\s*(\d+)',s,re.I).group(1)); return bm,gl,adv
def glyph(face,c):
    face.load_char(chr(c),ft.FT_LOAD_RENDER|ft.FT_LOAD_TARGET_MONO); b=face.glyph.bitmap; bits=[]
    for y in range(b.rows):
        for x in range(b.width): bits.append(b.buffer[y*b.pitch+x//8]>>(7-x%8)&1)
    return b.width,b.rows,face.glyph.advance.x>>6,face.glyph.bitmap_left,1-face.glyph.bitmap_top,bits
def unpack(bm,g): return [bm[g[0]+i//8]>>(7-i%8)&1 for i in range(g[1]*g[2])]
o='// Made by tools/gen_fonts.py. DejaVu fonts, Bitstream Vera license: https://dejavu-fonts.github.io/License.html\n#pragma once\n'
for n in(9,12,18):
    bm,gl,adv=load(n); best=None
    for px in range(n-3,n+6):
        f=ft.Face(ttf); f.set_pixel_sizes(0,px); bad=0
        for i,c in enumerate(range(0x21,0x7f),1):
            w,h,a,l,t,b=glyph(f,c); q=gl[i]; bad+=(w,h)!=(q[1],q[2]) or b!=unpack(bm,q)
        if best is None or bad<best[0]: best=(bad,px,f)
    bad,px,f=best; print(n,'size',px,'different letters',bad,'glyphs',len(gl))
    f=ft.Face(ttf); f.set_pixel_sizes(0,px); d=sorted(q[4]-glyph(f,c)[4] for c,q in zip(range(0x41,0x5b),gl[0x21:0x3b])); dy=(sorted(gl[i][5]-glyph(f,c)[4] for i,c in enumerate(range(0x20,0x7f)) if c>0x40))[30]
    da=sorted(gl[i][3]-glyph(f,c)[2] for i,c in enumerate(range(0x20,0x7f)))[47]
    for c in EXTRA:
        w,h,a,l,t,b=glyph(f,c); off=len(bm); b+=[0]*(-len(b)%8)
        bm+=[int(''.join(map(str,b[i:i+8])),2) for i in range(0,len(b),8)]; gl.append((off,w,h,a+da,l,t+dy))
    rng=[(0x20,0x7e,0)]; idx=95; s=None
    for c in EXTRA:
        if s is None or c!=p+1:
            if s is not None: rng.append((s,p,bs))
            s,bs=c,idx
        p=c; idx+=1
    rng.append((s,p,bs))
    top=lambda G:-min(q[5] for q in G); print('  extra height',top(gl)-top(gl[:95]),'dy',dy,'da',da,'bytes',len(bm)+8*len(gl))
    o+=f'#define UI{n}_LIFT {top(gl)-top(gl[:95])}      // accented capitals are this much taller\n'
    o+=f'static const uint8_t ui{n}Bits[]={{{",".join(map(str,bm))}}};\nstatic const lgfx::GFXglyph ui{n}Glyphs[]={{{",".join("{%d,%d,%d,%d,%d,%d}"%q for q in gl)}}};\n'
    o+=f'static lgfx::EncodeRange ui{n}Ranges[]={{{",".join("{0x%X,0x%X,%d}"%r for r in rng)}}};\nstatic const lgfx::GFXfont ui{n}((uint8_t*)ui{n}Bits,(lgfx::GFXglyph*)ui{n}Glyphs,0x20,0x17F,{adv},{len(rng)},ui{n}Ranges);\n'
open(out,'w').write(o)
