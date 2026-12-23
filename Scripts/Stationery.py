"""Offline illustration toolkit for Tide Island. All illustrations in this file are original vectors."""
import math,random,io
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw,ImageFont,ImageFilter,ImageOps
import resvg_py
root=Path(__file__).resolve().parents[1]
out=root/'Content'/'Island'
out.mkdir(parents=True,exist_ok=True)
def svg(s,w=144,h=144,v='0 0 100 100'):
    data=resvg_py.svg_to_bytes(svg_string=f'<svg xmlns="http://www.w3.org/2000/svg" width="{w*2}" height="{h*2}" viewBox="{v}">{s}</svg>',skip_system_fonts=True)
    return Image.open(io.BytesIO(data)).convert('RGBA').resize((w,h),Image.Resampling.LANCZOS)
def path(d,c='none',edge='none',w=0):return f'<path fill="{c}" stroke="{edge}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round" d="{d}"/>'
def line(d,c,w=4):return path(d,'none',c,w)
def circle(x,y,r,c,edge='none',w=0):return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" stroke="{edge}" stroke-width="{w}"/>'
def r(x,y,w,h,d,c):return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{d}" fill="{c}"/>'
def g(s,x=0,y=0,d=0,sc=1,a=1):return f'<g transform="translate({x} {y}) rotate({d} 50 50) translate(50 50) scale({sc}) translate(-50 -50)" opacity="{a}">{s}</g>'
def opacity(s,n):return f'<g opacity="{n}">{s}</g>'
navy='#243e49';night='#153940';ink='#254b4e';jade='#157b71';mint='#65ba8d';moss='#679844';celery='#aec75a';rust='#aa4a35';red='#df6140';peach='#ff9164';paper='#fff2d4';light='#fff9e9';gold='#efa935';lemon='#ffe079';tan='#d69a5b';wood='#875135';sky='#77c1ce';sea='#278e9b';purp='#655483';lilac='#a99cbb'
def glass():
    return r(38,39,26,25,4,navy)+r(41,41,20,19,2,sky)+line('M51 40v21 M40 50h22',paper,3)
def leaf():
    return path('M21 77Q-1 29 81 8Q99 67 42 78Z',mint)+path('M21 77Q47 73 83 10Q89 85 21 77',jade)+line('M12 88Q27 69 65 32M35 61l17 -1M45 51l-1 -12',night,4)
def star(x,y,rad,c):
    v=[]
    for i in range(10):
        a=i*math.pi/5-math.pi/2
        t=rad if i%2==0 else rad*.5
        v.append(f'{x+t*math.cos(a):.2f},{y+t*math.sin(a):.2f}')
    return path('M'+' '.join(v)+'Z',c)
def sparkle(x,y,sc,c):return f'<g transform="translate({x} {y}) scale({sc})">'+path('M0 -10Q0 0 8 0Q0 0 0 10Q0 0 -8 0Q0 0 0 -10',c,c,1.5)+'</g>'
def coin():return circle(48,53,36,'#a86028')+circle(49,46,36,gold)+circle(49,46,30,lemon)+circle(49,46,25,'#e49a2b')+circle(49,49,24,'#ffbd39')+star(49,47,18,'#fff4af')+line('M22 35Q26 25 40 19',light,5)+sparkle(82,19,.94,light)
def cloud():return path('M24 80C0 79 7 50 26 52C28 20 72 20 74 51C101 48 98 82 75 80Z','#6495ac')+path('M24 73C0 72 8 43 26 45C28 15 72 15 74 44C101 41 98 75 75 73Z','#fff9e9')+path('M20 72Q67 75 85 55Q91 78 67 74L21 74Z','#d7eee9')
def sun():
    rays=''.join(g(line('M50 7v9','#ffe891',6),d=i*45) for i in range(8))
    return rays+circle(50,53,26,'#e28f2b')+circle(50,49,26,'#ffce45')+circle(46,44,20,'#ffda5f')+line('M33 45Q35 35 45 32',light,4)
def house(top=red,body=paper):
    return r(20,42,62,46,6,'#a17959')+r(20,39,62,43,4,body)+r(63,21,11,22,1,rust)+path('M16 51L49 20L86 50Z',body)+path('M10 48L47 12Q50 9 54 12L91 47L84 57L50 25L17 57Z',rust)+path('M8 45L48 9Q50 7 53 9L92 44L85 51L50 20L15 52Z',top)+r(31,55,17,29,2,wood)+r(56,53,17,16,2,sky)+line('M65 53v17M55 61h19',light,3)+circle(44,68,1.7,lemon)+circle(50,38,5,ink)+path('M18 83Q2 80 15 68Q21 54 28 78V84Z',moss)
def wheat():
    return line('M33 90Q52 56 65 27',wood,5)+''.join(g(path('M39 63Q25 61 30 40Q50 47 39 63',gold)+path('M39 63Q49 39 61 46Q57 64 39 63',lemon),5+i*7,14-i*16,24)for i in range(3))+path('M61 34Q58 17 77 9Q80 32 61 34',lemon)+path('M39 76Q18 86 15 49Q34 57 39 76',moss)
def fish():return path('M24 55Q53 6 86 37Q100 60 64 74Q38 80 24 63L5 80L7 39Z',navy)+path('M24 52Q53 3 86 34Q100 59 64 71Q38 77 24 60L5 75L7 36Z',sea)+path('M32 63Q69 60 88 41Q95 60 58 72Q44 74 32 63',paper)+path('M54 52L43 65L42 51ZM45 30L41 13L65 23M7 36L26 53L7 72Z',sky)+circle(74,38,6,light)+circle(75,38,3,navy)+line('M61 36Q54 50 65 58',navy,3)
def person(c=sea,h=wood):
    return path('M17 88V74Q18 55 49 56Q82 56 83 78V88Z',c)+path('M34 59L49 80L64 59Z',paper)+circle(49,39,25,'#f3b17b')+path('M25 48Q11 17 39 10Q71 4 76 28L73 46L64 27Q49 37 32 29Z',h)+circle(40,41,2.5,night)+circle(60,41,2.5,night)+line('M45 51Q50 55 55 51',rust,2.7)
def basket():
    return line('M22 49Q28 -4 51 25Q68 32 78 49',wood,7)+circle(37,44,17,red)+circle(62,41,16,lemon)+path('M50 29Q46 12 28 15Q31 31 50 29M67 31Q78 11 90 21Q85 39 67 31',moss)+path('M10 43L90 43L77 87L23 87Z',wood)+path('M10 43H90L76 82H24Z',tan)+r(6,43,88,10,4,'#f1bd70')+line('M22 63H78M30 54L35 82M50 54V81M70 54L65 82',wood,4)
def tower():
    return path('M35 30L21 87H79L65 30Z',paper)+path('M33 36L29 51L68 63L65 46ZM25 65L21 82L61 87Z',red)+r(25,30,50,7,2,navy)+r(33,13,34,20,2,navy)+r(38,17,24,12,1,lemon)+path('M25 14L50 3L75 14Z',rust)+r(44,72,12,15,3,navy)+path('M5 85Q17 78 29 85T53 85T76 85T94 85V92H5Z',sea)+line('M22 22L8 19M78 22L92 19',lemon)
def boat():return path('M47 6Q8 33 14 62L47 59Z',red)+line('M50 10V74',navy)+path('M57 19Q67 37 85 58L57 60Z',light)+path('M9 67L92 65L73 86H26Z',navy)+path('M13 68L85 66L79 73H19Z',tan)+line('M4 87Q19 80 32 87T60 87T89 87',sky,5)
def pouch():return path('M24 51Q10 81 38 88H69Q97 79 73 51L60 33L70 13L51 17L37 12L29 20L38 35Z',wood)+path('M22 47Q10 81 38 83H69Q97 74 73 47L60 29L70 9L51 13L37 8L29 16L38 31Z',gold)+line('M31 31H66M60 31L74 39L79 31',rust,5)+circle(50,60,17,lemon)+star(50,60,13,rust)
def tree():return r(45,55,11,36,2,wood)+circle(33,49,22,jade)+circle(66,51,22,jade)+circle(48,31,24,moss)+circle(32,39,20,moss)+circle(66,39,19,mint)+circle(46,27,18,celery)+circle(54,46,6,red)+circle(27,36,5,red)+circle(42,19,4,light)
def crate():return path('M13 30L48 13L88 27V75L51 91L13 75Z',wood)+path('M14 27L48 11L88 25L50 46Z','#efb773')+path('M14 28L50 45V87L14 72Z',tan)+line('M51 45L89 25L88 73L51 89L14 74V28L51 45V88M16 36L46 81M45 47L18 72M55 47L85 72M85 34L54 82',wood,5)+line('M30 22L65 37V51L74 46V33L40 17',paper,4)
def note():return g(r(16,15,64,78,6,wood)+r(16,10,66,76,5,rust)+r(24,8,60,72,4,light)+r(25,8,6,72,1,red)+line('M41 24h32M41 36h30M41 48h19',tan,4)+path('M60 7v21l8 -6 8 6V7Z',jade)+path('M50 78L54 61L83 31L93 42L64 73Z',gold)+path('M50 78L55 65L62 73Z',navy),d=-10)
def hammer():return g(r(42,24,16,70,6,wood)+r(43,29,11,60,4,tan)+path('M9 26Q21 9 43 9H84L88 38H62L60 28H35L10 35Z',navy)+path('M9 24Q21 7 43 7H84L88 31H62L60 24H35L10 32Z','#83a8ac')+r(40,12,21,18,2,lemon)+r(72,7,13,25,2,'#c4d4cf'),d=41)
def mapicon():return path('M7 20L34 10L65 21L93 10V79L65 92L35 80L7 92Z',wood)+path('M7 16L34 6L65 17L93 6V75L65 88L35 76L7 88Z',paper)+path('M34 6V76L65 88V17Z','#ebcd94')+path('M10 43Q34 25 52 57T89 29V71L65 80L35 70L10 81Z',sky)+path('M19 62L48 57L61 67L45 76Z',moss)+path('M58 54Q32 27 47 18C62 3 82 24 58 54Z',red)+circle(58,26,6,light)
def bag():return r(34,6,32,20,6,wood)+r(40,12,20,13,4,paper)+r(8,46,84,36,6,wood)+r(17,16,66,77,13,'#884d33')+r(19,13,62,73,14,tan)+r(30,54,40,26,5,'#bc673b')+r(17,15,66,30,12,red)+r(44,36,12,21,3,lemon)+line('M37 62H63',paper,3)
def heart():return path('M50 89Q-9 48 14 23Q31 6 50 30Q70 6 86 23Q108 48 50 89Z',rust)+path('M50 83Q-9 42 14 17Q31 0 50 24Q70 0 86 17Q108 42 50 83Z','#ec7059')+line('M21 35Q20 25 30 23','#ffcc94',5)
def sprout():return path('M11 83Q49 44 89 83Z',wood)+line('M50 73Q56 41 32 32M49 57L61 33',jade,6)+path('M49 51Q12 56 9 21Q41 18 49 51Z',moss)+path('M50 44Q49 8 91 9Q92 46 50 44Z',mint)+line('M58 36L77 20M40 45L20 32',celery,3)
def settings():return ''.join(g(r(38,6,24,28,5,ink),d=45*i) for i in range(8))+circle(50,50,34,ink)+circle(50,50,19,paper)+circle(50,50,12,jade)
def bread():return g(path('M11 63Q0 27 46 22Q87 18 92 51Q100 85 41 84Q14 87 11 63',rust)+path('M11 54Q0 18 46 13Q87 9 92 42Q100 76 41 75Q14 78 11 54','#f3ad49')+line('M20 28L35 46M39 18L55 37M63 17L76 31','#ffde92',7)+line('M18 60Q30 75 65 64',tan,5),d=-25)
def wrench():return g(path('M41 51Q13 34 35 7L45 31L59 30L67 8Q90 31 60 50L60 82Q47 101 40 81Z','#70959d',navy,4)+circle(50,78,6,paper),d=-35)
def mail():return g(r(9,24,82,58,5,tan)+r(9,19,82,58,5,paper)+line('M11 75L46 45L86 73',tan,3)+path('M11 21L50 56L89 21Z',light,tan,3)+circle(50,50,12,red)+star(50,50,7,lemon),d=-8)
def pot():return line('M14 51L6 41M86 51L94 41',wood,8)+path('M12 42H88L82 76Q77 91 23 84Z',rust)+r(13,43,74,34,10,red)+r(8,35,84,10,4,navy)+path('M15 35Q53 4 85 35Z',sky)+circle(50,19,7,navy)+line('M32 22Q19 18 31 7M67 22Q54 18 66 7',paper,5)+line('M23 55H70','#ffb56e',4)
def lantern():return path('M36 18Q49 3 64 18L62 36H38Z','none',navy,5)+r(22,23,56,11,4,navy)+r(25,34,50,42,9,lemon)+r(21,72,58,12,3,navy)+path('M50 70Q23 66 50 40Q77 66 50 70',red)+line('M29 36L23 73M71 36L77 73',ink,5)
def wheel():return line('M50 6V94M6 50H94M19 19L81 81M19 81L81 19',wood,8)+circle(50,50,31,'none',tan,9)+circle(50,50,15,wood)+circle(50,50,8,lemon)
def camera():return r(11,28,80,52,9,navy)+r(27,18,36,18,6,navy)+r(14,28,74,17,4,tan)+circle(51,54,20,light)+circle(51,54,15,sky)+circle(56,51,10,sea)+circle(76,36,5,red)
def folder():return path('M9 29Q9 18 17 18H41L53 28H88V83H9Z',wood)+r(16,29,67,40,3,paper)+path('M7 41H93L86 82H14Z',tan)+r(32,48,33,11,2,paper)
def tools():return g(wrench(),-5,0,0,.90)+g(hammer(),4,2,2,.96)
icons=[sun(),g(sun(),-15,-13,0,.72)+cloud(),g(cloud(),0,-15)+line('M27 70l-6 12M50 70l-6 12M73 70l-6 12',sky,6),sun()+line('M20 77Q40 66 50 75T80 76M21 88Q41 77 51 86T81 87',red,4),g(cloud(),0,-17)+path('M46 54H69L53 68H62L36 92L42 73H35Z',gold),coin(),heart(),g(person(gold),-16,3,0,.73)+g(person(sea),12,-1,0,.96),star(50,50,44,gold)+star(50,47,35,lemon),tools(),basket(),bag(),note(),mapicon(),pouch(),boat(),settings(),mail(),pot(),tree(),leaf(),wheat(),fish(),crate(),sprout(),tower(),house(),g(person(),0,0),camera(),wheel(),lantern(),hammer(),bread()]
def keep_ink(im,border=2):
    base=Image.new('RGBA',im.size)
    mask=im.getchannel('A')
    def layer(color,dx,dy,pad,alpha=1,blur=0):
        p=Image.new('RGBA',im.size,color)
        q=mask.filter(ImageFilter.MaxFilter(pad*2+1))
        if blur:q=q.filter(ImageFilter.GaussianBlur(blur))
        p.putalpha(q.point(lambda k:int(k*alpha)))
        base.alpha_composite(p,(dx,dy))
    layer('#113237',0,4,border+2,.24,2.3)
    layer('#85543c',0,1,border,.9)
    base.alpha_composite(im)
    return base
def atlas(elements,filename):
    sheet=Image.new('RGBA',(12*144,math.ceil(len(elements)/12)*144))
    for j,e in enumerate(elements):
        im=keep_ink(svg(g(e,sc=.90)))
        sheet.alpha_composite(im,(j%12*144,j//12*144))
    sheet.save(out/filename)
def sheet():
    atlas(icons,'Icons.png')
if __name__=='__main__':sheet()

