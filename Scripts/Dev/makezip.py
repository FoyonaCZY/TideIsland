"""Builds\\TideIsland-<version> and the zip next to it, from a finished shipping package. usage: makezip.py <package Windows folder> <Builds folder>"""
import sys,os,re,shutil,zipfile
from pathlib import Path
src,builds=Path(sys.argv[1]),Path(sys.argv[2])
ini=(src.parents[2]/'Config/DefaultGame.ini').read_text(encoding='utf-8-sig'); v=re.search(r'ProjectVersion=([\d.]+)',ini).group(1); short=v[:-2] if v.endswith('.0') and v.count('.')==2 else v
name=f'TideIsland-{short}'; out=builds/name; arc=builds/f'{name}-Win64.zip'
if out.exists(): sys.exit(f'{out} is there already')
shutil.copytree(src,out); n=0
with zipfile.ZipFile(arc,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for f in sorted(out.rglob('*')):
        if f.is_file(): z.write(f,Path(name)/f.relative_to(out)); n+=1
with zipfile.ZipFile(arc) as z: bad=z.testzip()
print(out,n,'files',round(sum(f.stat().st_size for f in out.rglob('*') if f.is_file())/2**20),'MB'); print(arc,round(arc.stat().st_size/2**20),'MB','damaged: '+bad if bad else 'checked')
