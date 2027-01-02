"""Draw the car of the Overview layout into src/car_art.h. Needs rsvg-convert and Pillow; only after changing the drawing.

  python tools/car_art.py

Two sizes (screens 1280 and 800 wide). Every point is an index into 256 colours with their opacity, and there are four
sets of colours: the car, with a cold (blue) engine, with a hot (red) one, and with the particle filter at work; and the
same four for the red colours of the app. The wheels are not in it: the app draws them underneath.
"""
import io
from pathlib import Path
import subprocess
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
X,Y,W,H=138,4,184,366 # the part of the 460 x 374 drawing that is kept
CAR='''<svg xmlns="http://www.w3.org/2000/svg" viewBox="%d %d %d %d" width="%d" height="%d">
<path d="M230 8 C268 8 292 18 300 44 C305 62 306 92 305 122 L306 246 C307 284 305 318 298 340 C290 360 262 367 230 367 C198 367 170 360 162 340 C155 318 153 284 154 246 L155 122 C154 92 155 62 160 44 C168 18 192 8 230 8 Z" fill="#0e2233" stroke="#5fc8f5" stroke-width="2.5"/>
<path d="M176 126 C206 112 254 112 284 126 L274 166 C246 158 214 158 186 166 Z" fill="#071119" stroke="#2a5470" stroke-width="2"/>
<path d="M190 268 C214 274 246 274 270 268 L280 312 C250 322 210 322 180 312 Z" fill="#071119" stroke="#2a5470" stroke-width="2"/>
<path d="M186 172 L190 262 M274 172 L270 262 M196 28 C202 60 202 86 196 108 M264 28 C258 60 258 86 264 108" fill="none" stroke="#2a5470" stroke-width="2"/>
%s
<path d="M170 132 L180 172 L183 262 L174 304 M290 132 L280 172 L277 262 L286 304" fill="none" stroke="#2a5470" stroke-width="2"/>
<path d="M156 128 L140 136 L143 146 L155 144 Z M304 128 L320 136 L317 146 L305 144 Z" fill="#0e2233" stroke="#5fc8f5" stroke-width="2"/>
<path d="M170 36 L190 22 M290 36 L270 22" stroke="#eafaff" stroke-width="4" stroke-linecap="round"/>
<path d="M168 346 L192 357 M292 346 L268 357" stroke="#ff2a2a" stroke-width="4" stroke-linecap="round"/>
</svg>'''
BONNET='<path d="M168 50 C176 30 200 20 230 20 C260 20 284 30 292 50 L295 116 C260 100 200 100 165 116 Z" fill="%s" fill-opacity="%s"/>'
# The filter under the floor and the exhaust to the tail; its end is where the app lets the dots run out.
FILTER='''<path d="M230 100 L230 186 M230 250 L230 318 C230 340 206 336 206 364" fill="none" stroke="#ffc04d" stroke-width="5" stroke-linecap="round"/>
<path d="M215 186 L245 186 L253 198 L253 238 L245 250 L215 250 L207 238 L207 198 Z" fill="#5c4620" stroke="#ffc04d" stroke-width="3" stroke-linejoin="round"/>'''
# The same drawing in the red colours of the app, with the same points: only the colours differ.
IN_RED=(('#5fc8f5','#ff5a48'),('#0e2233','#140807'),('#071119','#050304'),('#2a5470','#6b2a20'),('#eafaff','#fff4f0'))
KINDS=(('warm',''),('cold',BONNET%('#3da5ff','0.35')),('hot',BONNET%('#ff2a2a','0.45')),('clean',FILTER))

def draw(w,h,extra,red=False):
    svg=CAR%(X,Y,W,H,w,h,extra)
    for a,b in IN_RED if red else ():svg=svg.replace(a,b)
    png=subprocess.run(['rsvg-convert'],input=svg.encode(),stdout=subprocess.PIPE,check=True).stdout
    return Image.open(io.BytesIO(png)).convert('RGBA')

def coarse(p):
    """Few enough different colours, without touching the plain areas."""
    if p[3]<8:return (0,0,0,0)
    if p[3]>247:p=(*p[:3],255)
    return p

def quantize(pairs): # one entry for each point: its colour in every set
    count={}
    for p in pairs:count[p]=count.get(p,0)+1
    kept=sorted(count,key=lambda p:-count[p])
    near={}
    # the commonest ones, then whatever is far from all of them
    palette=[]
    limit=10
    while True:
        palette=[]
        for p in kept:
            if all(sum(abs(a-b) for x,y in zip(p,q) for a,b in zip(x,y))>limit for q in palette):palette.append(p)
            if len(palette)>256:break
        if len(palette)<=256:break
        limit+=6
    for p in kept:near[p]=min(range(len(palette)),key=lambda i:sum((a-b)**2 for x,y in zip(p,palette[i]) for a,b in zip(x,y)))
    return palette,[near[p] for p in pairs]

def rle(data):
    out=[];i=0
    while i<len(data):
        n=1
        while i+n<len(data) and n<255 and data[i+n]==data[i]:n+=1
        out+=[n,data[i]];i+=n
    return out

def array(kind,name,values,per=24):
    rows=[','.join(str(v) for v in values[i:i+per]) for i in range(0,len(values),per)]
    return 'static const %s %s[]={\n %s};\n'%(kind,name,',\n '.join(rows))

def table(name,rows):
    return 'static const uint32_t %s[%d][%d]={ /* %s */\n %s};\n'%(name,len(rows),len(rows[0]),', '.join(k for k,_ in KINDS)+', the same in red',
      ',\n '.join('{'+',\n  '.join(','.join(r[i:i+10]) for i in range(0,len(r),10))+'}' for r in rows))

def main():
    text='/* The car of the Overview layout, drawn by tools/car_art.py. Runs of (how many, colour); colours are 0xAARRGGBB. */\n'
    for name,w,h in (('large',W,H),('small',122,243)):
        sets=[[coarse(p) for p in draw(w,h,extra).getdata()] for _,extra in KINDS]
        points=list(zip(*sets));palette,index=quantize(points);runs=rle(index)
        red=[[coarse(p) for p in draw(w,h,extra,True).getdata()] for _,extra in KINDS];first={}
        for i,p in enumerate(points):first.setdefault(p,i)
        text+='#define CAR_%s_W %d\n#define CAR_%s_H %d\n'%(name.upper(),w,name.upper(),h)
        text+='#define CAR_%s_COLORS %d\n'%(name.upper(),len(palette))
        rows=[]
        for k in range(len(KINDS)):
            rows.append(['0x%08x'%(p[k][3]<<24|p[k][0]<<16|p[k][1]<<8|p[k][2]) for p in palette])
        for k in range(len(KINDS)):
            rows.append(['0x%08x'%(c[3]<<24|c[0]<<16|c[1]<<8|c[2]) for c in (red[k][first[p]] for p in palette)])
        text+=table('car_%s_color'%name,rows)
        text+=array('unsigned char','car_%s'%name,runs,32)
        print(name,len(palette),'colours',len(runs),'bytes')
    (ROOT/'src/car_art.h').write_text(text,newline='\n')

if __name__=='__main__':main()
