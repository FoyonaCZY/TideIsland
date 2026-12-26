"""Interface masks for Tide Island, plus the small vector helpers behind the title logo in Cover.py.

    python Scripts/Stationery.py     writes Content/Island/Masks.png

Interface icons, stock items and shop products are drawn by Scripts/Icons.py.
"""
import io
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw,ImageFont,ImageFilter
root=Path(__file__).resolve().parents[1]
out=root/'Content'/'Island'
out.mkdir(parents=True,exist_ok=True)
light='#fff9e9';lemon='#ffe079'
def svg(s,w=144,h=144,v='0 0 100 100'):
    import resvg_py # only the logo needs it
    data=resvg_py.svg_to_bytes(svg_string=f'<svg xmlns="http://www.w3.org/2000/svg" width="{w*2}" height="{h*2}" viewBox="{v}">{s}</svg>',skip_system_fonts=True)
    return Image.open(io.BytesIO(data)).convert('RGBA').resize((w,h),Image.Resampling.LANCZOS)
def path(d,c='none',edge='none',w=0):return f'<path fill="{c}" stroke="{edge}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round" d="{d}"/>'
def line(d,c,w=4):return path(d,'none',c,w)
def circle(x,y,r,c,edge='none',w=0):return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" stroke="{edge}" stroke-width="{w}"/>'
def sparkle(x,y,sc,c):return f'<g transform="translate({x} {y}) scale({sc})">'+path('M0 -10Q0 0 8 0Q0 0 0 10Q0 0 -8 0Q0 0 0 -10',c,c,1.5)+'</g>'
def masks():
    """White shapes the interface tints: 4 x 3 cells of 256 px.

    0 rounded rectangle, 1 its soft shadow, 2 circle, 3 soft circle,
    4 fade from the left, 5 fade from the bottom, 6 fade from the top, 7 round glow,
    8 free, 9 long fade from the left, 10 round fade, 11 even fade from the top."""
    sheet=Image.new('RGBA',(1024,768),(255,255,255,0))
    def put(idx,alpha):
        cell=Image.new('RGBA',(256,256),'white');cell.putalpha(alpha);sheet.paste(cell,(idx%4*256,idx//4*256))
    def shape(idx,radius,shadow=0,inset=5):
        im=Image.new('L',(768,768))
        ImageDraw.Draw(im).rounded_rectangle((inset*3,inset*3,768-inset*3-1,768-inset*3-1),radius=radius*3,fill=255)
        if shadow:im=im.filter(ImageFilter.GaussianBlur(shadow*3))
        put(idx,im.resize((256,256),Image.Resampling.LANCZOS))
    shape(0,51);shape(1,40,12,32);shape(2,122);shape(3,93,12,35)
    yy,xx=np.mgrid[0:256,0:256]/255.;far=(xx-.5)**2+(yy-.5)**2
    for idx,alpha in {4:np.maximum(0,1-xx)**2,5:yy**1.7,6:(1-yy)**1.7,7:np.clip(1-far*4,0,1)**2,9:np.clip(1-xx**2,0,1),10:np.clip(1-np.sqrt(far*4),0,1),11:np.maximum(0,1-yy)}.items():
        put(idx,Image.fromarray(np.rint(255*alpha).astype('uint8')))
    sheet.save(out/'Masks.png')
if __name__=='__main__':masks()
