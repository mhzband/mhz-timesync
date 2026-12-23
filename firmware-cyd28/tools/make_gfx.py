# Renders the fixed screen strings (English and Thai) and fonts to 4-bit alpha bitmaps (src/gfx.h).
from PIL import Image, ImageDraw, ImageFont, features
import os
assert features.check('raqm'), 'Thai shaping needs Pillow with raqm'
TH='/usr/share/fonts/opentype/tlwg/Loma-Bold.otf'
MONO='/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf'
BOLD='/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf'
out=['#pragma once','#include <stdint.h>','struct Bmp{uint16_t w,h;const uint8_t *a;};']
def emit(name,im):
    px=list(im.tobytes()); data=[]
    for y in range(im.height):
        row=px[y*im.width:(y+1)*im.width]+[0]
        data+=[(row[x]>>4)<<4 | (row[x+1]>>4) for x in range(0,im.width,2)]
    out.append(f'static const uint8_t {name}_d[]={{{",".join(map(str,data))}}};')
    out.append(f'static const Bmp {name}={{{im.width},{im.height},{name}_d}};')
def line(s,size,h):
    # Thai runs use the Thai font, everything else the Latin bold font.
    parts=[]; cur=''; th=False
    for c in s:
        t='\u0e00'<=c<='\u0e7f' or (c==' ' and th)
        if cur and t!=th: parts.append((cur,th)); cur=''
        cur+=c; th=t
    parts.append((cur,th))
    fonts=[ImageFont.truetype(TH if t else BOLD,size) for _,t in parts]
    widths=[int(f.getlength(p))+1 for (p,_),f in zip(parts,fonts)]
    im=Image.new('L',(sum(widths),h),0); d=ImageDraw.Draw(im); x=0
    for (p,_),f,w in zip(parts,fonts,widths):
        d.text((x,int(h*0.74)),p,font=f,fill=255,anchor='ls'); x+=w
    return im
STR=[ # name, english, thai, size, height
 ('ready','READY','พร้อมใช้งาน',26,32),('search','SEARCHING','กำลังหาดาวเทียม',24,32),('pps','WAITING PPS','รอจังหวะ PPS',24,32),
 ('check','ALMOST READY','ใกล้พร้อมแล้ว',24,32),('wifi','WI-FI ERROR','Wi-Fi ไม่ทำงาน',24,32),
 ('hready','Sync your PC now','ตั้งเวลาคอมได้เลย',14,20),('hsearch','Point antenna at the sky','วางเสาให้เห็นท้องฟ้า',14,20),
 ('hpps','Satellites found, wait','พบดาวเทียมแล้ว รอสักครู่',14,20),('hcheck','Checking stability','กำลังตรวจความนิ่ง',14,20),('hwifi','Press reset','กดรีเซ็ตแล้วลองใหม่',14,20),
 ('local','Thailand ','เวลาไทย ',17,24),('ft8','FT8 period','คาบ FT8',12,17),('even','1st / even','คาบแรก / คู่',18,24),('odd','2nd / odd','คาบสอง / คี่',18,24),
 ('grid','Grid locator','กริดโลเคเตอร์',12,17),('sats','Satellites','ดาวเทียม',12,17)]
for name,en,th,size,h in STR:
    emit('en_'+name,line(en,size,h)); emit('th_'+name,line(th,size,h))
def glyphs(prefix,chars,font,size,h,w=None):
    f=ImageFont.truetype(font,size); names=[]
    for i,c in enumerate(chars):
        cw=w or max(1,round(f.getlength(c)))
        im=Image.new('L',(cw,h),0)
        ImageDraw.Draw(im).text((cw/2,int(h*0.8)),c,font=f,fill=255,anchor='ms')
        emit(f'{prefix}{i}',im); names.append(f'&{prefix}{i}')
    out.append(f'static const Bmp *const {prefix}_g[]={{{",".join(names)}}};')
ascii_=''.join(chr(c) for c in range(32,127))
glyphs('big','0123456789:-',MONO,43,42,27)
glyphs('asc',ascii_,BOLD,13,17)
glyphs('mid',ascii_,BOLD,22,27)
emit('logo',(lambda i:i.crop((0,6,i.width,30)))(line('MHZ',28,36)))
open(os.path.join(os.path.dirname(__file__),'..','src','gfx.h'),'w').write('\n'.join(out)+'\n')
