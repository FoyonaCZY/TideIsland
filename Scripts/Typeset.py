"""Generate high-resolution, tightly measured glyph sheets from LXGW WenKai Medium.

The image and metrics are authored here, so the build reads the same glyphs
with or without an installed font. Source text is collected deterministically.
"""
from pathlib import Path
import re, math, io
from PIL import Image,ImageFont,ImageDraw,ImageFilter,ImageChops
from fontTools.ttLib import TTFont
root=Path(__file__).resolve().parents[1]
src=root/'Source'/'TideIsland'
out=root/'Content'/'Island'
out.mkdir(exist_ok=True, parents=True)
fontfile=root/'Content'/'Fonts'/'LXGWWenKai-Medium.ttf'
def build():
    repertoire=set(range(33,127))
    repertoire.update(map(ord,"…“”‘’《》〈〉「」〔〕（）！？，。％：—· 、～……／→←↑↓×÷－＋※°￥¥•☆★〈〉○●✓◇◆♥♡▲▼◀▶＋−–&：丨｜ⅠⅡⅢ½①②③④⑤⑥⑦⑧⑨⑩"))
    for p in [*src.glob('*.cpp'),*src.glob('*.h'),*out.glob('*.csv')]:
        text=p.read_text(encoding='utf-8-sig')
        repertoire.update(ord(k) for k in text if 127<ord(k)<0xffff and not k.isspace())
    repertoire.discard(32)
    cmap=TTFont(fontfile,lazy=True).getBestCmap()
    missing=sorted(chr(n) for n in repertoire if n not in cmap)
    dim=2048
    grid=56
    font=ImageFont.truetype(str(fontfile),grid,layout_engine=ImageFont.Layout.BASIC)
    pages=[];lines=[]
    curx=cury=maxh=0
    def page():
        pages.append(Image.new('L',(dim,dim),0))
    page()
    for n in sorted(repertoire):
        c=chr(n)
        if n not in cmap:continue
        extra=.70 if n<128 else .80
        im=Image.new('L',(128,128),0)
        pen=ImageDraw.Draw(im)
        pen.text((32,64),c,font=font,fill=255,anchor='lm',stroke_width=extra,stroke_fill=255)
        rect=im.getbbox()
        if not rect:continue
        left,top,right,bot=rect
        # Align Latin text to a common cap height and CJK to a common optical center.
        dx=round(left-32)
        dy=round(top-64)
        advance=round(font.getlength(c))
        w,h=right-left,bot-top
        if curx+w+6>=dim:
            cury+=maxh+6;curx=maxh=0
        if cury+h+6>=dim:
            page();cury=curx=maxh=0
        pages[-1].paste(im.crop(rect),(curx+3,cury+3))
        lines.append(f'{n} {len(pages)-1} {curx+3} {cury+3} {w} {h} {dx} {dy} {advance}')
        curx+=w+6;maxh=max(maxh,h)
    for k,a in enumerate(pages):
        # White in the transparent fringe prevents dark outlines on light backgrounds.
        layer=Image.new('RGBA',a.size,'white');layer.putalpha(a)
        layer.save(out/f'Text{k}.png')
    (out/'Text.map').write_text('\n'.join(lines)+'\n',encoding='ascii')
    print(f'{len(lines)} glyphs / {len(pages)} sheets. Missing: {"".join(missing)}')
if __name__=='__main__':build()

