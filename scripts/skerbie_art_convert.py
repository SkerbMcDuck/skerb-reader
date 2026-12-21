import re,sys
from PIL import Image
src=open(sys.argv[1]).read()
arrays=dict(re.findall(r'inline constexpr uint8_t (\w+)Data\[\] = \{([^}]*)\}',src))
dims={n:(int(w),int(h)) for n,w,h in re.findall(r'Icon (\w+) = \{\w+,(\d+),(\d+)\}',src)}
use=sys.argv[3].split(',')
out=['#pragma once','// Skerbie Art 01 (ChatGPT, collab acdb22b, handoffs/2026-12-21/Skerbie-Art01.zip), repacked by',
     '// scripts/skerbie_art_convert.py from row-major MSB-left into the legacy panel layout drawIcon expects.',
     '// Generated: do not edit by hand.','#include "components/icons/SkerbAssets.h"','','namespace skerbie_art {']
for name in use:
    invert=name.endswith('Pre')
    base=name[:-3] if invert else name
    w,h=dims[base]
    vals=[int(v,16) for v in re.findall(r'0x[0-9a-fA-F]+',arrays[base])]
    stride=(w+7)//8
    assert len(vals)==stride*h,(name,len(vals),stride*h)
    im=Image.new('1',(w,h),1)
    for y in range(h):
        for x in range(w):
            ink=not (vals[y*stride+x//8] & (0x80>>(x%8)))
            if invert: ink=not ink
            if ink: im.putpixel((x,y),0)

    ls=(h+7)//8
    data=[]
    for row in range(w):
        col=w-1-row
        b=[0xff]*ls
        for dy in range(h):
            if im.getpixel((col,dy))==0: b[dy//8]&=~(0x80>>(dy%8))&0xff
        data+=b
    out.append(f'inline constexpr uint8_t {name}Data[] = {{')
    for i in range(0,len(data),16): out.append('    '+', '.join(f'0x{v:02x}' for v in data[i:i+16])+',')
    out.append('};')
    out.append(f'inline constexpr skerb_style::Icon {name} = {{{name}Data, {w}, {h}}};')
out.append('}  // namespace skerbie_art')
open(sys.argv[2],'w').write('\n'.join(out)+'\n')
