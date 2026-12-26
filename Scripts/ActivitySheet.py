"""Review held objects from eight actual engine turntable views."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
root=Path(__file__).resolve().parents[1]
folder=root/'Saved'/'ArtBake'
font=ImageFont.truetype(str(root/'Content'/'Fonts'/'LXGWWenKai-Medium.ttf'),18)
sheet=Image.new('RGB',(8*192,8*219),(255,244,216))
draw=ImageDraw.Draw(sheet)
names=['工作','购物','散步','休养','工班','学习','退休','店主']
for kind in range(8):
    for angle in range(8):
        im=Image.open(folder/f'Activity_{kind*8+angle:02d}.png').convert('RGBA').resize((192,192),Image.Resampling.LANCZOS)
        x=angle*192;y=kind*219
        sheet.paste(im,(x,y),im)
        draw.text((x+96,y+203),names[kind]+' '+str(angle*45)+'°',font=font,fill=(34,63,65),anchor='mm')
sheet.save(folder/'ActivityContactSheet.png')
print('Assembled sixty-four in-engine activity views. These posed model reviews do not alter game progress.')

