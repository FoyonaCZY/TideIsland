"""Build original in-engine plant turntables for visual review."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
DIR=ROOT/'Saved'/'ArtBake'
font=ImageFont.truetype(str(ROOT/'Content'/'Fonts'/'LXGWWenKai-Medium.ttf'),19)
labels=['阔叶树','海岸松','果树','白桦','开花小乔木','棕榈']
for season,name in enumerate(['Spring','Summer','Autumn','Winter']):
    sheet=Image.new('RGB',(8*192,6*220),(255,244,216))
    draw=ImageDraw.Draw(sheet)
    for kind in range(6):
        for angle in range(8):
            index=season*48+kind*8+angle
            image=Image.open(DIR/f'Plant_{index:02d}.png').convert('RGBA').resize((192,192),Image.Resampling.LANCZOS)
            x=angle*192;y=kind*220
            sheet.paste(image,(x,y),image)
            draw.text((x+96,y+202),labels[kind]+' '+str(angle*45)+'°',font=font,fill=(34,63,65),anchor='mm')
    sheet.save(DIR/f'PlantContactSheet_{name}.png')
print('Four seasonal turntable sheets assembled from 192 actual engine renders.')

