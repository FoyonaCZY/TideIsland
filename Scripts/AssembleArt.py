"""Assemble supersampled in-engine model renders into the shipped UI atlases."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import math,re,json
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'Saved'/'ArtBake'
OUT=ROOT/'Content'/'Island'
FONT=ROOT/'Content'/'Fonts'/'LXGWWenKai-Medium.ttf'
OUT.mkdir(parents=True,exist_ok=True)
report=[]
def load_image(name):
    path=SOURCE/name
    im=Image.open(path).convert('RGBA')
    box=im.getchannel('A').getbbox()
    if not box:raise RuntimeError('Empty engine render '+str(path))
    alpha=im.getchannel('A')
    coverage=sum(1 for a in alpha.get_flattened_data() if a)/ (im.width*im.height)
    if coverage<.005 or coverage>.95:raise RuntimeError('Invalid coverage '+str(path)+' '+str(coverage))
    report.append(dict(file=name,coverage=round(coverage,4),bounds=box))
    return im,box
def shadow(im,offset=(0,3),opacity=.22):
    a=im.getchannel('A').filter(ImageFilter.GaussianBlur(2.3))
    base=Image.new('RGBA',im.size)
    tint=Image.new('RGBA',im.size,(30,58,57,0))
    tint.putalpha(a.point(lambda v:round(v*opacity)))
    base.alpha_composite(tint,offset);base.alpha_composite(im)
    return base
buildings=Image.new('RGBA',(7*256,6*256))
tiles=[]
for i in range(42):
    im,box=load_image(f'Building_{i:02d}.png')
    crop=im.crop(box)
    ratio=min(231/crop.width,224/crop.height)
    crop=crop.resize((round(crop.width*ratio),round(crop.height*ratio)),Image.Resampling.LANCZOS)
    tile=Image.new('RGBA',(256,256))
    tile.alpha_composite(crop,((256-crop.width)//2,240-crop.height))
    tile=shadow(tile)
    buildings.alpha_composite(tile,((i%7)*256,(i//7)*256))
    tiles.append(tile)
buildings.save(OUT/'Buildings.png',optimize=True)
portraits=Image.new('RGBA',(8*192,18*192))
for i in range(144):
    im,_=load_image(f'Portrait_{i:02d}.png')
    im=im.resize((192,192),Image.Resampling.LANCZOS)
    portraits.alpha_composite(im,((i%8)*192,(i//8)*192))
portraits.save(OUT/'Portraits.png',optimize=True)
wardrobe=Image.new('RGBA',(8*256,12*256))
for i in range(96):
    im,_=load_image(f'Wardrobe_{i:02d}.png')
    im=im.resize((256,256),Image.Resampling.LANCZOS)
    wardrobe.alpha_composite(im,((i%8)*256,(i//8)*256))
wardrobe.save(OUT/'Wardrobe.png',optimize=True)
source=(ROOT/'Source'/'TideIsland'/'IslandData.cpp').read_text(encoding='utf-8-sig')
section=source.split('const Blueprint Plans[CountKinds]={',1)[1].split('};',1)[0]
labels=re.findall(r'\{TEXT\("([^"]+)"\)',section)
sheet=Image.new('RGB',(7*256,6*291),(255,244,216))
draw=ImageDraw.Draw(sheet);font=ImageFont.truetype(str(FONT),24)
for i,tile in enumerate(tiles):
    x=(i%7)*256;y=(i//7)*291
    sheet.paste(tile,(x,y),tile)
    draw.text((x+128,y+265),f'{i:02d}  '+labels[i],font=font,anchor='mm',fill=(34,63,65))
sheet.save(SOURCE/'BuildingContactSheet.png')
(SOURCE/'AtlasAudit.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(f'Assembled {len(tiles)} buildings and 144 canonical resident portraits. All engine renders have valid alpha and visible content.')
