from Stationery import *
f=str(root/'Content'/'Fonts'/'LXGWWenKai-Medium.ttf')
def mask_layer(base,mask,color,offset=(0,0)):
    l=Image.new('RGBA',mask.size,color)
    l.putalpha(mask)
    base.alpha_composite(l,offset)
def cover():
    # Seaside sign, floating beside the harbor.
    W,H=1490,830
    base=Image.new('RGBA',(W,H));glyph=Image.new('L',(W,H))
    for i,ch in enumerate('潮汐岛'):
        font=ImageFont.truetype(f,[425,401,409][i])
        stamp=Image.new('L',(540,510))
        ImageDraw.Draw(stamp).text((270,247),ch,font=font,anchor='mm',stroke_width=4.3,stroke_fill=255,fill=255)
        stamp=stamp.rotate([6,-3,4][i],Image.Resampling.BICUBIC)
        glyph.paste(stamp,(i*423+50,[169,137,140][i]),stamp)
    marker=circle(1118,229,124,'#faad56')+circle(1118,229,108,'#ffbd60')
    marker+=line('M197 624Q375 557 621 615T975 608T1335 583','#fbf1d3',18)+line('M265 656Q390 603 596 644T951 651T1214 615','#7ed6c2',10)
    marker+=line('M81 615Q159 588 205 585M1282 611Q1340 585 1416 600','#ffb967',10)
    def gull(x,y,dim,angle,c):
        return f'<g transform="translate({x} {y}) scale({dim}) rotate({angle})">'+path('M-160 -10 Q-91 -37 1 17 Q67 -62 156 -62 Q44 -19 15 53 Q3 75 -7 55Q-45 12 -160 -10Z',c)+'</g>'
    marker+=gull(471,145,.89,4,light)+gull(712,94,.49,9,light)+gull(907,139,.28,4,lemon)
    for x,y,k in [(160,241,2.7),(1343,270,3.8),(1288,153,1.8),(193,157,1.6),(115,495,2.3),(735,191,1.4)]:
        marker+=sparkle(x,y,k,'#ffe99f')
    marker+=path('M76 547Q22 458 51 442Q92 447 76 547M119 528Q83 493 112 474Q143 474 119 528','#9adecd')
    marker+=path('M1399 513Q1395 445 1444 426Q1483 444 1399 513M1364 456Q1329 400 1376 389Q1393 397 1364 456','#fff1c3')
    base.alpha_composite(svg(marker,W,H,f'0 0 {W} {H}'))
    # Raised carved outlines. The bevel is concentrated along the underside.
    outer=glyph.resize((745,415)).filter(ImageFilter.MaxFilter(19)).resize((W,H),Image.Resampling.LANCZOS)
    for p in [18,12,6,0]:mask_layer(base,outer,'#123c45',(0,p))
    thick=glyph.resize((745,415)).filter(ImageFilter.MaxFilter(11)).resize((W,H),Image.Resampling.LANCZOS)
    mask_layer(base,thick,'#236668',(0,4))
    mask_layer(base,glyph,'#f7b85c',(0,10));mask_layer(base,glyph,'#fff6d8')
    draw=ImageDraw.Draw(base)
    fonts=ImageFont.truetype(f,66)
    at=735
    for j,k in enumerate('TIDE ISLAND'):
        draw.text((at+(j-5)*70,731),k,font=fonts,stroke_width=1.6,fill='#fff3d1',anchor='mm')
    for s in [-1,1]:
        draw.line((735+420*s,730,735+538*s,730),fill='#f9d788',width=5)
        x=735+563*s
        draw.polygon([(x-13,730),(x,715),(x+13,730),(x,745)],fill='#f9d788')
    shadow=base.getchannel('A').filter(ImageFilter.GaussianBlur(12))
    sh=Image.new('RGBA',base.size)
    mask_layer(sh,shadow.point(lambda n:int(n*.42)),'#07334a',(2,12))
    sh.alpha_composite(base)
    sh.save(out/'Title.png')
def make_paper():
    # White masks are tinted by Slate/Canvas; shadows have a separate nine-slice.
    sheet=Image.new('RGBA',(1024,768),(255,255,255,0))
    def mask(idx,radius,shadow=0,inset=5):
        im=Image.new('L',(768,768))
        box=(inset*3,inset*3,768-inset*3-1,768-inset*3-1)
        ImageDraw.Draw(im).rounded_rectangle(box,radius=radius*3,fill=255)
        if shadow:im=im.filter(ImageFilter.GaussianBlur(shadow*3))
        im=im.resize((256,256),Image.Resampling.LANCZOS)
        result=Image.new('RGBA',(256,256),'white');result.putalpha(im)
        sheet.paste(result,(idx%4*256,idx//4*256))
    mask(0,51)
    mask(1,40,12,32)
    mask(2,122)
    mask(3,93,12,35)
    random_seed=np.random.default_rng(606)
    yy,xx=np.mgrid[0:256,0:256]/255.
    for i,alpha in enumerate([np.maximum(0,1-xx)**2,yy**1.7,(1-yy)**1.7,np.clip(1-((xx-.5)**2+(yy-.5)**2)*4,0,1)**2,np.clip(random_seed.normal(.4,.20,(256,256)),0,1),np.clip(1-xx**2,0,1),np.clip(1-np.sqrt(((xx-.5)**2+(yy-.5)**2)*4),0,1),np.maximum(0,1-yy)]):
        im=Image.fromarray(np.rint(255*alpha).astype('uint8'))
        result=Image.new('RGBA',(256,256),'white');result.putalpha(im)
        sheet.paste(result,(i%4*256,256+i//4*256))
    sheet.save(out/'Masks.png')
def item_icons():
    lob=path('M13 82C42 14 57 14 83 38Q68 77 13 88Z','#e58031')+path('M14 78Q42 6 83 36L51 53Z','#ffa846')+line('M42 48L51 57M63 47L72 56M29 66l7 7',rust,3)+g(leaf(),23,-24,25,.44)
    a=path('M48 26Q28 16 16 32Q3 48 20 75Q45 96 72 78Q103 49 78 28Q67 15 48 26Z',red)+line('M21 48Q22 36 31 35',peach,6)+star(50,25,19,moss)+line('M50 23L65 11',jade,6)
    cotton=g(leaf(),0,13,65,.69)+''.join(circle(x,y,22,light,tan,2)for x,y in ((28,50),(65,48),(44,28),(49,56)))
    squash=line('M49 35L50 18L62 9',moss,9)+''.join(path('M50 29Q6 15 9 52T43 86Q86 90 92 54Q96 18 50 29Z',gold,rust,3)for _ in [1])+line('M40 30Q10 49 40 83M61 29Q90 46 61 82M51 33L51 82',rust,3)
    melon=circle(50,54,35,moss)+circle(50,50,34,celery)+line('M49 17Q2 47 49 82M51 17Q97 47 51 82M21 32L79 65M17 52L59 81M40 19L82 45','#ebedb8',3)+line('M50 19L54 9L69 8',moss,5)
    crab=line('M26 57L8 73M26 65L16 84M74 57L92 73M74 65L84 84M28 54L14 36M69 54L84 36',rust,5)+path('M25 44Q-1 39 9 12L17 25L29 15Q38 36 25 44M75 44Q101 39 91 12L83 25L71 15Q62 36 75 44',red)+r(20,39,60,41,20,red)+circle(36,39,9,paper)+circle(64,39,9,paper)+circle(36,40,4,night)+circle(64,40,4,night)
    shellsvg=path('M36 82Q-9 45 16 31Q20 16 32 21Q47 2 62 17Q74 12 83 29Q110 43 64 82Z','#ffbd91',rust,3)+line('M39 72L18 33M47 69L36 22M53 69L62 21M62 70L81 34',paper,4)
    log=path('M9 47L62 9Q83 6 93 36L43 84Z',wood)+line('M15 46L64 11M24 55L75 17M38 67L86 28',tan,6)+circle(28,65,22,'#efbd80',wood,4)+circle(28,65,13,'none',tan,3)+circle(28,65,5,tan)
    rock=path('M9 72L16 39L52 13L82 26L93 71L57 87Z','#6c818e')+path('M16 39L52 13L82 26L47 51Z','#bfd1cc')+path('M9 72L16 39L47 51L57 87Z','#8fa2a3')
    berry=g(leaf(),8,-22,19,.60)+''.join(circle(x,y,16,c,rust,2)+circle(x-5,y-5,4,peach)for x,y,c in ((31,42,red),(64,37,red),(53,61,rust),(30,71,'#d33750'),(75,65,'#bd3a58')))
    milk=r(31,12,38,37,6,sky)+path('M31 26Q31 36 18 43V84Q50 92 82 84V43Q69 37 69 26Z',light,sea,3)+r(20,49,60,23,3,sky)+r(29,10,42,13,3,red)
    eggs=g(path('M50 12C19 10 1 88 50 87C99 87 81 10 50 12',paper,tan,3)+line('M31 50Q34 35 44 29',light,6),d=17)
    flour=path('M22 14L78 14L70 34Q99 79 74 89H26Q1 80 30 34Z',paper,tan,3)+line('M26 33H74',wood,6)+g(wheat(),0,11,0,.59)
    juice=path('M19 26H81L72 87H29Z',lemon,red,4)+line('M53 57L68 12L81 9',mint,6)+path('M25 47H75L69 83H32Z',gold)+circle(25,26,16,peach,paper,3)
    cheese=path('M10 50L57 15L90 44V78L11 86Z',gold)+path('M10 50L57 15L90 44Z',lemon)+circle(29,61,5,tan)+circle(70,56,8,tan)+circle(53,72,6,tan)
    bolt=g(r(14,17,72,67,12,sea)+r(20,17,65,59,10,sky)+r(41,17,14,63,3,light)+line('M21 27H77',jade,3),d=18)
    furniture=line('M23 13V82M72 19V85M41 60V91',wood,9)+r(17,18,63,17,5,tan)+path('M16 43H70L91 58L34 64L13 54Z',tan,wood,3)
    pie=path('M10 52L20 79Q50 88 80 79L90 52',red)+r(11,23,78,44,18,gold)+line('M24 31L56 62M40 27L74 60M57 27L82 50M22 53L51 27M30 62L68 28M57 62L78 43',lemon,5)
    jar=r(18,21,64,68,14,sky)+r(16,16,68,14,4,navy)+r(19,40,62,36,6,paper)+g(fish(),0,6,0,.58)
    pearl=circle(50,52,33,lilac)+circle(50,48,30,'#ecdae5')+circle(44,46,25,'#fff1eb')+circle(55,35,10,light)+sparkle(79,22,1.5,lemon)
    honey=r(18,24,64,63,16,gold)+r(19,12,62,17,5,wood)+r(24,37,52,38,7,paper)+g(heart(),0,5,0,.46)
    bag0=path('M21 18H79V85H21Z',tan,wood,3)+r(22,26,56,49,1,paper)+line('M30 18V11H71V18',wood,5)
    vegetables=[wheat(),lob,a,cotton,squash,melon]
    return vegetables+[fish(),crab,shellsvg,log,rock,berry,milk,eggs,flour,bread(),juice,cheese,bolt,furniture,pot(),pie,g(bread(),0,10,0,.89)+g(sprout(),0,-4,0,.86)+g(bread(),0,-11,0,.91),jar,pearl,honey]+[g(bag0+g(e,0,0,0,.54),d=-12) for e in vegetables]+[g(fish(),-6,-5,0,.7)+line('M18 63Q24 88 55 80Q78 83 88 66',rust,6)]
if __name__=='__main__':
    cover();make_paper()
    atlas(item_icons(),'Goods.png')
