"""Assemble supersampled in-engine model renders into the shipped UI atlases."""
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFilter
import json
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'Saved'/'ArtBake'
OUT=ROOT/'Content'/'Island'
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
KINDS=108 # as Tide::CountKinds
ROWS=-(-KINDS//7)
def fitted(name,reach=None):
    """One building on a transparent tile. Levels of the same kind share a scale, so level 3 really is the tall one."""
    im,box=load_image(name)
    return im.crop(box)
levels=[]
for level in range(3):
    sheet=Image.new('RGBA',(7*256,ROWS*256));levels.append(sheet)
tiles=[]
for kind in range(KINDS):
    crops=[fitted(f'Building_{level*KINDS+kind:02d}.png') for level in range(3)]
    for level,crop in enumerate(crops):
        ratio=min(236/crop.width,232/crop.height)
        crop=crop.resize((round(crop.width*ratio),round(crop.height*ratio)),Image.Resampling.LANCZOS)
        tile=Image.new('RGBA',(256,256))
        tile.alpha_composite(crop,((256-crop.width)//2,min(246-crop.height,round((256-crop.height)*.62))))
        levels[level].alpha_composite(tile,((kind%7)*256,(kind//7)*256))
        if level==0:tiles.append(tile)
for level,sheet in enumerate(levels):sheet.save(OUT/('Buildings.png' if level==0 else f'Buildings{level+1}.png'),optimize=True)
portraits=Image.new('RGBA',(8*192,18*192))
# Shoulders end in a round edge, so a face sits well on the round discs of the interface. Hats and hair may stick out at the top.
round_off=Image.new('L',(768,768),255);ImageDraw.Draw(round_off).rectangle((0,384,768,768),fill=0);ImageDraw.Draw(round_off).ellipse((4,4,764,764),fill=255);round_off=round_off.resize((192,192),Image.Resampling.LANCZOS)
for i in range(144):
    im,_=load_image(f'Portrait_{i:02d}.png')
    im=im.resize((192,192),Image.Resampling.LANCZOS)
    im.putalpha(ImageChops.multiply(im.getchannel('A'),round_off))
    portraits.alpha_composite(im,((i%8)*192,(i//8)*192))
portraits.save(OUT/'Portraits.png',optimize=True)
wardrobe=Image.new('RGBA',(8*256,12*256))
for i in range(96):
    im,_=load_image(f'Wardrobe_{i:02d}.png')
    im=im.resize((256,256),Image.Resampling.LANCZOS)
    wardrobe.alpha_composite(im,((i%8)*256,(i//8)*256))
wardrobe.save(OUT/'Wardrobe.png',optimize=True)
contact=Image.new('RGB',(7*256,ROWS*256),(236,241,244))
for i,tile in enumerate(tiles):contact.paste(tile,((i%7)*256,(i//7)*256),tile)
contact.save(SOURCE/'BuildingContactSheet.png')
(SOURCE/'AtlasAudit.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
if (SOURCE/'Community_00.png').exists():
    community=Image.new('RGBA',(6*256,4*256))
    for i in range(24):
        im,box=load_image(f'Community_{i:02d}.png')
        crop=im.crop(box)
        factor=min(230/crop.width,222/crop.height)
        crop=crop.resize((round(crop.width*factor),round(crop.height*factor)),Image.Resampling.LANCZOS)
        tile=Image.new('RGBA',(256,256))
        tile.alpha_composite(crop,((256-crop.width)//2,239-crop.height))
        community.alpha_composite(shadow(tile),((i%6)*256,(i//6)*256))
    community.save(OUT/'Community.png',optimize=True)
print(f'Assembled {len(tiles)} buildings, 144 resident portraits, 96 outfits and available community renders.')
