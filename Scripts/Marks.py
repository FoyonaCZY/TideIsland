"""Small interface marks derived from the icon sheet: Content/Island/Marks.png, 8 columns of 192 px.
0 empty star for light cards, 1 empty star for dark cards."""
from pathlib import Path
from PIL import Image
import numpy as np
ROOT=Path(__file__).resolve().parent.parent/'Content'/'Island'
def star():
    sheet=Image.open(ROOT/'Icons.png').convert('RGBA')
    return np.asarray(sheet.crop((0,192,192,384))).astype(float)/255
def flat(cell,base,relief):
    light=cell[...,:3]@np.array([.3,.59,.11]);inside=cell[...,3]>.5
    light=(light-light[inside].mean())*relief
    out=cell.copy();out[...,:3]=np.clip(np.array(base)/255+light[...,None],0,1)
    return out
cells=[flat(star(),(214,222,227),.16),flat(star(),(62,80,93),.12)]
page=np.zeros((192,1536,4))
for i,cell in enumerate(cells):page[:,i*192:i*192+192]=cell
Image.fromarray((page*255+.5).astype('uint8')).save(ROOT/'Marks.png')
print('Marks.png')
