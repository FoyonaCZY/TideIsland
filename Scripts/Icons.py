"""Draws every interface icon, stock item and shop product of Tide Island from code.

    python Scripts/Icons.py                     draw all three sheets into Content/Island
    python Scripts/Icons.py --only bell,crab    redraw a few pictures, keep the rest
    python Scripts/Icons.py --draft --only bell quick look at one picture, sheets untouched
    python Scripts/Icons.py --list              sheet, cell number and name of every picture

Every picture is a little 3D model made of signed distance fields, lit by one shared studio, so the
whole set belongs together. Contact sheets for review land in Saved/Icons.

The file reads top to bottom: 1 plane shapes, 2 solids, 3 colour, 4 scene and renderer, 5 shared props,
6 Icons, 7 Goods, 8 Products, 9 sheets. To add a picture, write one function under its sheet:

    @icon
    def balloon(s):
        s.add(ball(.6).stretch(1,1.12,1).at(y=.2), CORAL, gloss=.8)
        s.add(pipe([(0,-.5),(.05,-.8),(-.03,-1.1)],.03), INK)

Units: about -1 to 1 across the picture, x right, y up, z towards the viewer. The renderer centres the
result and scales it to the same optical weight as its neighbours. Cell numbers follow the order of the
functions, so new pictures go at the end of their sheet.
"""
import os
for _k in ('OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','MKL_NUM_THREADS'):os.environ.setdefault(_k,'1')
import argparse,math,sys,time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'Content'/'Island'
REVIEW=ROOT/'Saved'/'Icons'
CELL,COLUMNS,MARGIN=192,8,12
f4=np.float32
pi=math.pi

# ---------------------------------------------------------------- 1. plane shapes
def _len(a,b):return np.sqrt(a*a+b*b)
def _len3(a,b,c):return np.sqrt(a*a+b*b+c*c)
def _smin(a,b,k):
    h=np.maximum(k-np.abs(a-b),0)/k
    return np.minimum(a,b)-h*h*h*k/6
class Flat:
    """A shape in the plane. f(x,y) is the signed distance to its outline, box its extent."""
    __slots__=('f','box','_grid','_swell')
    def __init__(s,f,box):s.f=f;s.box=tuple(map(float,box));s._grid=None;s._swell=None
    def __call__(s,x,y):return s.f(x,y)
    def at(s,x=0,y=0):
        f=s.f;a,b,c,d=s.box
        return Flat(lambda u,v:f(u-x,v-y),(a+x,b+y,c+x,d+y))
    def turn(s,deg):
        f=s.f;c,n=math.cos(math.radians(deg)),math.sin(math.radians(deg))
        a,b,e,d=s.box
        P=[(x*c-y*n,x*n+y*c) for x in (a,e) for y in (b,d)]
        return Flat(lambda u,v:f(u*c+v*n,v*c-u*n),(min(p[0] for p in P),min(p[1] for p in P),max(p[0] for p in P),max(p[1] for p in P)))
    def scale(s,k,ky=None):
        f=s.f;a,b,c,d=s.box
        if ky is None or ky==k:return Flat(lambda u,v:f(u/k,v/k)*k,(a*k,b*k,c*k,d*k))
        m=min(k,ky);return Flat(lambda u,v:f(u/k,v/ky)*m,(a*k,b*ky,c*k,d*ky))
    def flip(s):f=s.f;a,b,c,d=s.box;return Flat(lambda u,v:f(-u,v),(-c,b,-a,d))
    def flop(s):f=s.f;a,b,c,d=s.box;return Flat(lambda u,v:f(u,-v),(a,-d,c,-b))
    def sym(s):f=s.f;a,b,c,d=s.box;m=max(abs(a),abs(c));return Flat(lambda u,v:f(np.abs(u),v),(-m,b,m,d))
    def grow(s,r):f=s.f;a,b,c,d=s.box;return Flat(lambda u,v:f(u,v)-r,(a-r,b-r,c+r,d+r))
    def line(s,w):f=s.f;a,b,c,d=s.box;w*=.5;return Flat(lambda u,v:np.abs(f(u,v))-w,(a-w,b-w,c+w,d+w))
    def _join(s,o):return (min(s.box[0],o.box[0]),min(s.box[1],o.box[1]),max(s.box[2],o.box[2]),max(s.box[3],o.box[3]))
    def __or__(s,o):f,g=s.f,o.f;return Flat(lambda u,v:np.minimum(f(u,v),g(u,v)),s._join(o))
    def __and__(s,o):f,g=s.f,o.f;return Flat(lambda u,v:np.maximum(f(u,v),g(u,v)),s.box)
    def __sub__(s,o):f,g=s.f,o.f;return Flat(lambda u,v:np.maximum(f(u,v),-g(u,v)),s.box)
    def blend(s,o,k):f,g=s.f,o.f;return Flat(lambda u,v:_smin(f(u,v),g(u,v),k),s._join(o))
    def carve(s,o,k):f,g=s.f,o.f;return Flat(lambda u,v:-_smin(-f(u,v),g(u,v),k),s.box)
    def spin(s,n,phase=0):
        f=s.f;w=2*pi/n;m=max(map(abs,s.box))*1.42;p=math.radians(phase)
        def g(u,v):
            a=np.arctan2(v,u)-p;k=np.round(a/w)*w+p
            c,q=np.cos(k),np.sin(k);return f(u*c+v*q,v*c-u*q)
        return Flat(g,(-m,-m,m,m))
    def soft(s,r):
        """Round every corner, inside and outside, by blurring the distance field."""
        return _Baked(s,r).shape
    def baked(s):
        if s._grid is None:s._grid=_Baked(s,0)
        return s._grid
class _Baked:
    """A plane shape sampled on a grid: constant cost however complicated the outline."""
    def __init__(s,shape,blur=0):
        a,b,c,d=shape.box;pad=.10+blur*2
        s.h=h=max(max(c-a,d-b)/300.,.0045)
        s.x0,s.y0=a-pad,b-pad
        s.nx=int(math.ceil((c-a+2*pad)/h))+1;s.ny=int(math.ceil((d-b+2*pad)/h))+1
        X,Y=np.meshgrid((s.x0+h*np.arange(s.nx)).astype(f4),(s.y0+h*np.arange(s.ny)).astype(f4))
        rows=[shape.f(X[i:i+64],Y[i:i+64]) for i in range(0,s.ny,64)]
        s.v=np.concatenate(rows).astype(f4)
        if blur:
            k=max(1,int(round(blur/h)))
            for _ in range(3):s.v=_box(_box(s.v,k,0),k,1)
        s.shape=Flat(s.sample,shape.box);s.shape._grid=s
        s.flat=s.v.ravel()
    def sample(s,x,y,values=None):
        v=s.flat if values is None else values
        u=(x-s.x0)/s.h;w=(y-s.y0)/s.h
        cu=np.clip(u,0,s.nx-1.001);cw=np.clip(w,0,s.ny-1.001)
        i=cu.astype(np.int64);j=cw.astype(np.int64)
        fu=cu-i.astype(f4);fw=cw-j.astype(f4)
        k=j*s.nx+i
        top=v[k];top=top+(v[k+1]-top)*fu
        k+=s.nx
        low=v[k];low=low+(v[k+1]-low)*fu
        d=top+(low-top)*fw
        if values is not None:return d
        du=(u-cu)*s.h;dw=(w-cw)*s.h
        out=du*du+dw*dw
        return np.where(out>1e-10,np.sqrt(out+np.maximum(d,0)**2),d)
def _box(a,k,axis):
    """Running mean of width 2k+1 along one axis, edges repeated."""
    a=np.moveaxis(a,axis,0);n=a.shape[0]
    p=np.concatenate([np.repeat(a[:1],k+1,0),a,np.repeat(a[-1:],k,0)]).astype(np.float64)
    c=np.cumsum(p,0);r=(c[2*k+1:]-c[:n])/(2*k+1)
    return np.moveaxis(r,0,axis).astype(f4)
def _swell(shape):
    """Height squared of a balloon stretched over the outline, 1 at its fullest point: a Poisson solve
    that knows where the outline crosses each grid cell, so the surface has no ripples near the rim."""
    if shape._swell is not None:return shape._swell
    g=shape.baked();level=[];a=g.v
    while min(a.shape)>24 and len(level)<4:level.append(a);a=a[::2,::2]
    level.append(a);u=None
    for i,a in reversed(list(enumerate(level))):
        a=np.pad(a,1,mode='edge').astype(f4);m=a<0;h=g.h*2**i
        # Fraction of a cell to the outline in the four directions, 1 where the neighbour is inside too.
        def reach(n):return np.where(n<0,1,np.clip(a/np.minimum(a-n,-1e-9),.08,1))
        W,E=reach(np.roll(a,1,1)),reach(np.roll(a,-1,1));S,N=reach(np.roll(a,1,0)),reach(np.roll(a,-1,0))
        cw,ce,cs,cn=1/(W*(W+E)),1/(E*(W+E)),1/(S*(S+N)),1/(N*(S+N));cp=1/(1/(W*E)+1/(S*N))
        if u is None:u=np.zeros_like(a)
        else:
            v=np.zeros((u.shape[0]*2,u.shape[1]*2),f4);v[::2,::2]=u;v[1::2,::2]=(u+np.roll(u,-1,0))/2;v[:,1::2]=(v[:,::2]+np.roll(v[:,::2],-1,1))/2
            v=np.pad(v,((0,max(0,a.shape[0]-2-v.shape[0])),(0,max(0,a.shape[1]-2-v.shape[1]))),mode='edge')[:a.shape[0]-2,:a.shape[1]-2]
            u=np.pad(v,1)
        u=u*m
        yy,xx=np.mgrid[0:a.shape[0],0:a.shape[1]];red=((xx+yy)&1)*1.;red=red.astype(f4)
        k1,k2=(red*m).astype(f4),((1-red)*m).astype(f4)
        for it in range(60 if i<len(level)-1 else 90):
            w=1.55 if it<48 else 1.
            for c in (k1,k2):
                n=(cw*np.roll(u,1,1)+ce*np.roll(u,-1,1)+cs*np.roll(u,1,0)+cn*np.roll(u,-1,0)+h*h*.5)*cp
                u=u+c*w*(n-u)
        u=np.maximum(u,0)[1:-1,1:-1]
    # Outside the outline the height carries on downhill with the slope it had at the nearest rim.
    d=g.v;near=(d<-.6*g.h)&(d>-5*g.h);num=np.where(near,u/np.maximum(-d,1e-6),0);den=near.astype(f4)
    mean=float(num.sum()/max(den.sum(),1));top=mean*1e-7;low=1e-7;k=max(2,int(round(.018/g.h)))
    for w in (1,.05,.003,.0002):
        for _ in range(2):num=_box(_box(num,k,0),k,1);den=_box(_box(den,k,0),k,1)
        top=top+w*num;low=low+w*den;k=int(k*2.2)
    slope=top/low;full=np.where(d<-.6*g.h,u,-slope*d);m=max(float(full.max()),1e-6);full=(full/m).astype(f4)
    gy,gx=np.gradient(full,g.h);inner=_step(0,3*g.h,-d)
    shape._swell=(full.ravel(),((gx*gx+gy*gy)*inner+(slope/m)**2*(1-inner)).astype(f4).ravel());return shape._swell
def disc(r):return Flat(lambda x,y:_len(x,y)-r,(-r,-r,r,r))
def oval(a,b):
    def f(x,y):
        k0=_len(x/a,y/b);k1=_len(x/(a*a),y/(b*b));return k0*(k0-1)/np.maximum(k1,1e-6)
    return Flat(f,(-a,-b,a,b))
def rect(w,h,r=0):
    """Full width and height, corner radius."""
    a,b=w/2-r,h/2-r
    def f(x,y):
        u,v=np.abs(x)-a,np.abs(y)-b
        return _len(np.maximum(u,0),np.maximum(v,0))+np.minimum(np.maximum(u,v),0)-r
    return Flat(f,(-w/2,-h/2,w/2,h/2))
def half(x=0,y=0,deg=0):
    """Everything on one side of a line through x,y. deg 0 keeps what is below it."""
    n=(-math.sin(math.radians(deg)),math.cos(math.radians(deg)))
    return Flat(lambda u,v:(u-x)*n[0]+(v-y)*n[1],(-1.5,-1.5,1.5,1.5))
def _fillet(pts,r,n=8):
    out=[];m=len(pts)
    for i in range(m):
        p=np.array(pts[i][:2],float);q=np.array(pts[i-1][:2],float);s=np.array(pts[(i+1)%m][:2],float)
        w=pts[i][2] if len(pts[i])>2 else r
        a,b=q-p,s-p;la,lb=np.linalg.norm(a),np.linalg.norm(b)
        if w<=0 or la<1e-6 or lb<1e-6:out.append(tuple(p));continue
        a/=la;b/=lb;ang=math.acos(max(-1,min(1,float(a@b))))
        if ang>pi-.02:out.append(tuple(p));continue
        t=min(w/math.tan(ang/2),.5*min(la,lb));w=t*math.tan(ang/2)
        c=p+(a+b)/np.linalg.norm(a+b)*(w/math.sin(ang/2))
        a0=math.atan2(*(p+a*t-c)[::-1]);a1=math.atan2(*(p+b*t-c)[::-1])
        d=(a1-a0+pi)%(2*pi)-pi
        out+=[(c[0]+w*math.cos(a0+d*k/n),c[1]+w*math.sin(a0+d*k/n)) for k in range(n+1)]
    return out
def _polygon(v):
    v=[(float(a),float(b)) for a,b in v]
    v=[p for i,p in enumerate(v) if abs(p[0]-v[i-1][0])+abs(p[1]-v[i-1][1])>1e-6]
    def f(x,y):
        d=np.full(np.shape(x),9e9,f4);s=np.zeros(np.shape(x),bool)
        for i in range(len(v)):
            ax,ay=v[i];bx,by=v[i-1];ex,ey=bx-ax,by-ay
            wx,wy=x-ax,y-ay
            t=np.clip((wx*ex+wy*ey)/(ex*ex+ey*ey),0,1)
            d=np.minimum(d,(wx-ex*t)**2+(wy-ey*t)**2)
            c1=y>=ay;c2=y<by;c3=ex*wy>ey*wx
            s^=(c1&c2&c3)|~(c1|c2|c3)
        return np.where(s,-1,1).astype(f4)*np.sqrt(d)
    xs,ys=[p[0] for p in v],[p[1] for p in v]
    return _Baked(Flat(f,(min(xs),min(ys),max(xs),max(ys)))).shape
def poly(pts,r=0):
    """Polygon with rounded corners. A point may carry its own radius as a third number."""
    return _polygon(_fillet(pts,r))
def _spline(pts,closed,n=18):
    m=len(pts);out=[]
    P=[np.array(p[:2],float) for p in pts];sharp=[len(p)>2 and p[2] for p in pts]
    for i in range(m if closed else m-1):
        a,b=P[i],P[(i+1)%m]
        prev=P[i-1] if closed or i else a
        nxt=P[(i+2)%m] if closed or i+2<m else b
        ta=(b-a) if sharp[i] or (not closed and i==0) else (b-prev)*.5
        tb=(b-a) if sharp[(i+1)%m] or (not closed and i+2>=m) else (nxt-a)*.5
        for k in range(n):
            t=k/n;t2,t3=t*t,t*t*t
            out.append(tuple((2*t3-3*t2+1)*a+(t3-2*t2+t)*ta+(3*t2-2*t3)*b+(t3-t2)*tb))
    if not closed:out.append(tuple(P[-1]))
    return out
def curve(pts):
    """Smooth closed outline through the points. Give a point a third value of 1 to keep it sharp."""
    return _polygon(_spline(pts,True)).soft(.011)
def stroke(pts,w,smooth=False):
    """A line of width w with round ends."""
    v=_spline(pts,False,8) if smooth else [tuple(map(float,p[:2])) for p in pts]
    def f(x,y):
        d=None
        for (ax,ay),(bx,by) in zip(v,v[1:]):
            ex,ey=bx-ax,by-ay;wx,wy=x-ax,y-ay
            t=np.clip((wx*ex+wy*ey)/max(ex*ex+ey*ey,1e-9),0,1)
            e=(wx-ex*t)**2+(wy-ey*t)**2
            d=e if d is None else np.minimum(d,e)
        return np.sqrt(d)-w/2
    xs,ys=[p[0] for p in v],[p[1] for p in v];k=w/2
    return Flat(f,(min(xs)-k,min(ys)-k,max(xs)+k,max(ys)+k))
def bow2(r,a0,a1,w,ox=0,oy=0):
    """Arc of radius r between two angles in degrees, counter-clockwise, as a stroke of width w."""
    mid,hw=math.radians((a0+a1)/2),math.radians((a1-a0)/2)
    c,n=math.cos(mid),math.sin(mid);ex,ey=r*math.cos(hw),r*math.sin(hw)
    def f(x,y):
        x,y=x-ox,y-oy
        u,v=x*c+y*n,np.abs(y*c-x*n)
        a=np.arctan2(v,u)
        return np.where(a<hw,np.abs(_len(u,v)-r),_len(u-ex,v-ey))-w/2
    m=r+w/2;return Flat(f,(ox-m,oy-m,ox+m,oy+m))
def star(n,R,r,fillet=0,phase=90):
    P=[]
    for i in range(2*n):
        a=math.radians(phase)+i*pi/n;q=R if i%2==0 else r
        P.append((q*math.cos(a),q*math.sin(a),fillet if i%2==0 else fillet*.5))
    return poly(P,fillet)
def ngon(n,R,fillet=0,phase=90):
    return poly([(R*math.cos(math.radians(phase)+2*pi*i/n),R*math.sin(math.radians(phase)+2*pi*i/n)) for i in range(n)],fillet)
def heart2(k=1.):
    """Plump heart with a soft point."""
    return curve([(0,.52,1),(.22,.82),(.56,.90),(.88,.66),(.94,.28),(.76,-.12),(.42,-.50),(.12,-.80),(0,-.87),(-.12,-.80),(-.42,-.50),(-.76,-.12),(-.94,.28),(-.88,.66),(-.56,.90),(-.22,.82)]).soft(.02).scale(k)
def yuan2(k=1.):
    """The currency sign."""
    w=.17
    return (stroke([(-.36,.5),(0,.06),(.36,.5)],w)|stroke([(0,.06),(0,-.52)],w)|stroke([(-.30,-.03),(.30,-.03)],w*.86)|stroke([(-.30,-.27),(.30,-.27)],w*.86)).scale(k)
def tick2(k=1.,w=.2):return stroke([(-.36*k,-.02*k),(-.10*k,-.28*k),(.38*k,.27*k)],w*k)
def plus2(k=1.,w=.2):return stroke([(-.3*k,0),(.3*k,0)],w*k)|stroke([(0,-.3*k),(0,.3*k)],w*k)
def drop2(k=1.):return curve([(0,.62*k,1),(.15*k,.36*k),(.36*k,.02*k),(.37*k,-.22*k),(.2*k,-.43*k),(0,-.5*k),(-.2*k,-.43*k),(-.37*k,-.22*k),(-.36*k,.02*k),(-.15*k,.36*k)])
def stripes(period,share=.5,deg=0,offset=0):
    c,n=math.cos(math.radians(deg)),math.sin(math.radians(deg))
    def f(x,y):
        u=(x*c+y*n-offset)/period
        return (np.abs(u-np.round(u))-share/2)*period
    return Flat(f,(-2,-2,2,2))
def dots(period,r,stagger=True):
    def f(x,y):
        v=np.round(y/period);u=x/period+(.5*(v%2) if stagger else 0)
        return _len((u-np.round(u))*period,y-v*period)-r
    return Flat(f,(-2,-2,2,2))

# ---------------------------------------------------------------- 2. solids
def rotation(x=0,y=0,z=0):
    """Roll in the picture plane by z, tip the top towards the viewer by x, then turn about the upright axis by y."""
    a,b,c=(math.radians(v) for v in (x,y,z));C,S=math.cos,math.sin
    X=np.array([[1,0,0],[0,C(a),-S(a)],[0,S(a),C(a)]]);Y=np.array([[C(b),0,S(b)],[0,1,0],[-S(b),0,C(b)]]);Z=np.array([[C(c),-S(c),0],[S(c),C(c),0],[0,0,1]])
    return Y@X@Z
class Solid:
    """A body. f(x,y,z) is the distance to its surface, negative inside."""
    __slots__=('f',)
    def __init__(s,f):s.f=f
    def __call__(s,x,y,z):return s.f(x,y,z)
    def at(s,x=0,y=0,z=0):f=s.f;return Solid(lambda a,b,c:f(a-x,b-y,c-z))
    def turn(s,x=0,y=0,z=0):
        f=s.f;R=[[float(v) for v in r] for r in rotation(x,y,z).T]
        A,B,C=R
        return Solid(lambda a,b,c:f(a*A[0]+b*A[1]+c*A[2],a*B[0]+b*B[1]+c*B[2],a*C[0]+b*C[1]+c*C[2]))
    def flat(s):
        """Lay a shape on the ground: its face looks up, its top points away."""
        f=s.f;return Solid(lambda a,b,c:f(a,-c,b))
    def scale(s,k):f=s.f;return Solid(lambda a,b,c:f(a/k,b/k,c/k)*k)
    def stretch(s,x=1,y=1,z=1):f=s.f;m=min(x,y,z);return Solid(lambda a,b,c:f(a/x,b/y,c/z)*m)
    def __or__(s,o):f,g=s.f,o.f;return Solid(lambda a,b,c:np.minimum(f(a,b,c),g(a,b,c)))
    def __and__(s,o):f,g=s.f,o.f;return Solid(lambda a,b,c:np.maximum(f(a,b,c),g(a,b,c)))
    def __sub__(s,o):f,g=s.f,o.f;return Solid(lambda a,b,c:np.maximum(f(a,b,c),-g(a,b,c)))
    def blend(s,o,k):f,g=s.f,o.f;return Solid(lambda a,b,c:_smin(f(a,b,c),g(a,b,c),k))
    def carve(s,o,k):f,g=s.f,o.f;return Solid(lambda a,b,c:-_smin(-f(a,b,c),g(a,b,c),k))
    def meet(s,o,k):f,g=s.f,o.f;return Solid(lambda a,b,c:-_smin(-f(a,b,c),-g(a,b,c),k))
    def grow(s,r):f=s.f;return Solid(lambda a,b,c:f(a,b,c)-r)
    def shell(s,t):f=s.f;return Solid(lambda a,b,c:np.abs(f(a,b,c)+t/2)-t/2)
    def sym(s):f=s.f;return Solid(lambda a,b,c:f(np.abs(a),b,c))
    def symz(s):f=s.f;return Solid(lambda a,b,c:f(a,b,np.abs(c)))
    def spin(s,n,phase=0,axis='z'):
        """n copies around an axis, the first at angle phase. Model the original on the +x side."""
        f=s.f;w=2*pi/n;p=math.radians(phase)
        if axis=='z':
            def g(a,b,c):
                k=np.round((np.arctan2(b,a)-p)/w)*w+p;q,r=np.cos(k),np.sin(k);return f(a*q+b*r,b*q-a*r,c)
        else:
            def g(a,b,c):
                k=np.round((np.arctan2(c,a)-p)/w)*w+p;q,r=np.cos(k),np.sin(k);return f(a*q+c*r,b,c*q-a*r)
        return Solid(g)
    def warp(s,fn,safe=.8):
        """Move the points before measuring: fn(x,y,z) gives new x,y,z."""
        f=s.f;return Solid(lambda a,b,c:f(*fn(a,b,c))*safe)
    def dent(s,fn,safe=.8):
        """Add a small height field to the surface. fn(x,y,z) is subtracted from the distance."""
        f=s.f;return Solid(lambda a,b,c:(f(a,b,c)-fn(a,b,c))*safe)
def ball(r):return Solid(lambda x,y,z:_len3(x,y,z)-r)
def egg(a,b,c):
    def f(x,y,z):
        k0=_len3(x/a,y/b,z/c);k1=_len3(x/(a*a),y/(b*b),z/(c*c));return k0*(k0-1)/np.maximum(k1,1e-6)
    return Solid(f)
def box(w,h,d,r=.06):
    """Full sizes and edge radius."""
    a,b,c=w/2-r,h/2-r,d/2-r
    def f(x,y,z):
        u,v,q=np.abs(x)-a,np.abs(y)-b,np.abs(z)-c
        return _len3(np.maximum(u,0),np.maximum(v,0),np.maximum(q,0))+np.minimum(np.maximum(np.maximum(u,v),q),0)-r
    return Solid(f)
def drum(r,h,e=.05):
    """Upright cylinder: radius, full height, edge radius."""
    a,b=r-e,h/2-e
    def f(x,y,z):
        u,v=_len(x,z)-a,np.abs(y)-b
        return _len(np.maximum(u,0),np.maximum(v,0))+np.minimum(np.maximum(u,v),0)-e
    return Solid(f)
def coin3(r,t,e=.05):
    """Cylinder facing the viewer: radius, full thickness, edge radius."""
    a,b=r-e,t/2-e
    def f(x,y,z):
        u,v=_len(x,y)-a,np.abs(z)-b
        return _len(np.maximum(u,0),np.maximum(v,0))+np.minimum(np.maximum(u,v),0)-e
    return Solid(f)
def rod(a,b,r,r1=None):
    """Capsule from a to b, optionally tapering to r1."""
    a,b=[tuple(map(float,(*p,0)[:3])) for p in (a,b)];r1=r if r1 is None else r1
    ex,ey,ez=(b[i]-a[i] for i in range(3));q=ex*ex+ey*ey+ez*ez;k=1/math.sqrt(1+(r1-r)**2/max(q,1e-9))
    def f(x,y,z):
        u,v,w=x-a[0],y-a[1],z-a[2]
        t=np.clip((u*ex+v*ey+w*ez)/q,0,1)
        return (_len3(u-ex*t,v-ey*t,w-ez*t)-(r+(r1-r)*t))*k
    return Solid(f)
def pipe(pts,r,smooth=True,r1=None,n=6):
    """Round tube through the points."""
    P=[np.array((*p,0)[:3],float) for p in pts]
    if smooth and len(P)>2:
        out=[]
        for i in range(len(P)-1):
            a,b=P[i],P[i+1];ta=(b-P[i-1])*.5 if i else b-a;tb=(P[i+2]-a)*.5 if i+2<len(P) else b-a
            for k in range(n):
                t=k/n;out.append((2*t**3-3*t*t+1)*a+(t**3-2*t*t+t)*ta+(3*t*t-2*t**3)*b+(t**3-t*t)*tb)
        P=out+[P[-1]]
    P=[tuple(map(float,p)) for p in P];m=len(P)-1;r1=r if r1 is None else r1
    def f(x,y,z):
        d=None
        for i in range(m):
            a,b=P[i],P[i+1];ex,ey,ez=b[0]-a[0],b[1]-a[1],b[2]-a[2]
            u,v,w=x-a[0],y-a[1],z-a[2]
            t=np.clip((u*ex+v*ey+w*ez)/max(ex*ex+ey*ey+ez*ez,1e-9),0,1)
            e=_len3(u-ex*t,v-ey*t,w-ez*t)-(r+(r1-r)*(i+t)/m)
            d=e if d is None else np.minimum(d,e)
        return d
    return Solid(f)
def ring(R,r,rz=None):
    """Torus facing the viewer. rz flattens or thickens it."""
    if rz is None:return Solid(lambda x,y,z:_len(_len(x,y)-R,z)-r)
    k=r/rz;m=min(1,1/k);return Solid(lambda x,y,z:(_len(_len(x,y)-R,z*k)-r)*m)
def bow(R,r,a0,a1):
    """Part of a torus between two angles in degrees, round ends."""
    mid,hw=math.radians((a0+a1)/2),math.radians((a1-a0)/2);c,n=math.cos(mid),math.sin(mid);ex,ey=R*math.cos(hw),R*math.sin(hw)
    def f(x,y,z):
        u,v=x*c+y*n,np.abs(y*c-x*n);a=np.arctan2(v,u)
        return np.where(a<hw,_len(_len(u,v)-R,z),_len3(u-ex,v-ey,z))-r
    return Solid(f)
def slab(shape,t,e=.05,dome=0.):
    """A plane shape cut from a board: full thickness, edge radius. dome bulges the faces like a cushion."""
    g=shape.baked().sample;b=t/2-e
    if not dome:
        def f(x,y,z):
            u,v=g(x,y)+e,np.abs(z)-b
            return _len(np.maximum(u,0),np.maximum(v,0))+np.minimum(np.maximum(u,v),0)-e
        return Solid(f)
    bk=shape.baked();sw=_swell(shape)[0]
    def f(x,y,z):
        h=np.maximum(bk.sample(x,y,sw),0);u=g(x,y)+e;v=(np.abs(z)-b-dome*h*(1.7-.7*h))*.9
        return (_len(np.maximum(u,0),np.maximum(v,0))+np.minimum(np.maximum(u,v),0)-e)*.95
    return Solid(f)
def puff(shape,h):
    """A plane shape inflated like a balloon, h deep on each side."""
    bk=shape.baked();sw,sg=_swell(shape);q=h*h;x0,y0,x1,y1=shape.box
    cx,cy,ax,ay=(x0+x1)/2,(y0+y1)/2,(x1-x0)/2+.02,(y1-y0)/2+.02
    def f(x,y,z):
        # Exact for a sphere and for a flat sheet, close for everything between.
        u=q*bk.sample(x,y,sw);G=q*q*bk.sample(x,y,sg)+1e-6;zz=z*z
        d=2*(zz-u)/(np.sqrt(4*zz+G)+np.sqrt(4*np.maximum(u,0)+G))
        far=_len3(np.maximum(np.abs(x-cx)-ax,0),np.maximum(np.abs(y-cy)-ay,0),np.maximum(np.abs(z)-h-.02,0))
        return np.where(far>0,np.maximum(d*.92,far),d*.92)
    return Solid(f)
def lathe(shape):
    """Spin a profile (x is the radius) about the upright axis."""
    g=shape.baked().sample;return Solid(lambda x,y,z:g(_len(x,z),y))
def lathe_pts(pts,r=.03):
    """Lathe from a right-hand outline listed bottom to top; the axis side is closed for you."""
    P=[(-.2,pts[0][1],0)]+list(pts)+[(-.2,pts[-1][1],0)]
    return lathe(poly(P,r))
def cup3(r0,r1,h,e=.04):
    """Tapered cylinder standing on y=0: bottom radius, top radius, height."""
    return lathe_pts([(r0,0),(r1,h)],e)
def floor(y=0):return Solid(lambda a,b,c:b-y)
def above(y=0):return Solid(lambda a,b,c:y-b)
def behind(nx,ny,nz,d):
    """Everything behind the plane that faces nx,ny,nz at distance d from the origin."""
    m=math.sqrt(nx*nx+ny*ny+nz*nz);nx,ny,nz=nx/m,ny/m,nz/m
    return Solid(lambda x,y,z:x*nx+y*ny+z*nz-d)

# ---------------------------------------------------------------- 3. colour
TEAL,CORAL,YELLOW,BLUE,INK='#12B5A6','#FF6B5B','#FFC53D','#3D8BFF','#2B3D49'
ORANGE,RED,PINK,PURPLE,GREEN,LIME='#FF9A3D','#F0483E','#FF8FA8','#8D6BF2','#3DBB6C','#9BD04E'
SKY,MINT,LEMON,CREAM,WHITE,CLOUD='#8CCBF2','#A9E6D8','#FFE07A','#FFF0D2','#F6FAFC','#E4ECF1'
STEEL,SLATE,NAVY,WOOD,TAN,BROWN='#A9BCC9','#5C7384','#2F4C8C','#C98F56','#E9B878','#8A5638'
SKIN,HAIR,LEAF,SOIL,GLASS='#FFCFA6','#54392E','#5DBB46','#9C6B47','#BFE8F4'
def _rgb(c):
    if isinstance(c,str):c=c.lstrip('#');return np.array([int(c[i:i+2],16)/255 for i in (0,2,4)],float)
    return np.array(c,float)
def _linear(c):return np.where(c<=.04045,c/12.92,((np.maximum(c,0)+.055)/1.055)**2.4)
def _encode(c):return np.where(c<=.0031308,c*12.92,1.055*np.maximum(c,1e-9)**(1/2.4)-.055)
_M1=np.array([[.4122214708,.5363325363,.0514459929],[.2119034982,.6806995451,.1073969566],[.0883024619,.2817188376,.6299787005]])
_M2=np.array([[.2104542553,.7936177850,-.0040720468],[1.9779984951,-2.4285922050,.4505937099],[.0259040371,.7827717662,-.8086757660]])
_I1,_I2=np.linalg.inv(_M1),np.linalg.inv(_M2)
def _lab(c):return np.cbrt(_linear(_rgb(c))@_M1.T)@_M2.T
def _unlab(lab):return ((lab@_I2.T.astype(lab.dtype))**3)@_I1.T.astype(lab.dtype)
def _step(a,b,x):t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
_tones={}
def tones(c):
    """Shadow, body and light colour for a pigment. Shadows deepen and drift towards blue the way the
    eye expects (yellow through orange, green through teal), so nothing ever turns grey or muddy."""
    if c in _tones:return _tones[c]
    if isinstance(c,tuple) and isinstance(c[0],str):
        r=tuple(_lab(v) for v in c)
    else:
        L,a,b=_lab(c);C=math.hypot(a,b);h=math.degrees(math.atan2(b,a))%360
        vivid=float(_step(.02,.09,C))
        drift=-26*float(_step(20,88,h))*float(1-_step(100,118,h)) if h<118 else 20*float(_step(112,140,h))*float(1-_step(235,275,h))
        if h<30:drift=-8.
        if h>300:drift=-10.
        s=math.radians(h+drift);dark=.665+.05*float(_step(.75,.95,L))
        Ls=L*(dark if L>.42 else .72);Cs=C*(1.06 if L>.5 else 1.0)
        S=np.array([Ls,Cs*math.cos(s)-(1-vivid)*.004,Cs*math.sin(s)-(1-vivid)*(.056 if L>.6 else .014)])
        k=math.radians(h+max(-9,min(9,((95-h+180)%360-180)*.15)))
        lift=(1-L)*(.40 if L>.45 else .26);Ch=C*(.86 if L>.6 else .95)
        H=np.array([L+lift,Ch*math.cos(k),Ch*math.sin(k)])
        r=(S,np.array([L,a,b]),H)
    _tones[c]=r;return r
class fade:
    """A colour that runs from one pigment to another along an axis of the model."""
    def __init__(s,a,b,axis='y',lo=-1.,hi=1.):s.a,s.b,s.axis,s.lo,s.hi=a,b,axis,lo,hi
    def __call__(s,x,y,z):
        v={'x':x,'y':y,'z':z}[s.axis] if isinstance(s.axis,str) else s.axis(x,y,z)
        return _step(s.lo,s.hi,v)
TYRE='#465A69'

# ---------------------------------------------------------------- 4. scene and renderer
EYE=7.4
KEY=np.array([-3.1,4.1,5.0])
class Part:
    __slots__=('f','c','gloss','metal','glow','clear','paint','wrap','R','T','k','lo','hi','mid','rad','rough','shadow')
class Scene:
    def __init__(s):
        s.parts=[];s.R=np.eye(3);s.T=np.zeros(3);s.k=1.;s.look=np.eye(3);s.zoom=1.;s.shift=(0,0);s.root=s
    def add(s,solid,colour,gloss=.35,metal=0.,glow=0.,clear=0.,paint=(),wrap='xy',shadow=True):
        """Put a body in the scene.

        gloss 0 is felt, .35 painted wood, .8 glazed. metal mirrors the studio. glow lights it from within.
        clear makes it see-through: 0 is solid, .8 is window glass.
        paint is a list of (shape, colour): a Flat is projected along z (or by wrap: 'xz' from above,
        'zy' from the side, a number = rolled around an upright cylinder of that radius), a Solid colours what it contains."""
        p=Part();p.f=solid.f;p.c=colour;p.gloss=gloss;p.metal=metal;p.glow=glow;p.clear=clear
        p.paint=list(paint);p.wrap=wrap;p.R,p.T,p.k=s.R.copy(),s.T.copy(),s.k;p.shadow=shadow
        s.root.parts.append(p);return p
    def group(s,x=0,y=0,z=0,turn=(0,0,0),scale=1.):
        """A child frame: whatever is added to it moves, turns (pitch, yaw, roll) and scales together."""
        g=Scene.__new__(Scene);g.root=s.root;g.R=s.R@rotation(*turn);g.T=s.T+s.R@(np.array([x,y,z],float)*s.k);g.k=s.k*scale
        return g
    def view(s,yaw=0,pitch=0,roll=0):
        """Turn the whole model: yaw to the right, pitch to look down on it, roll in the picture."""
        s.root.look=rotation(z=roll)@rotation(x=pitch)@rotation(y=yaw)
    def fit(s,zoom=1.,x=0,y=0):
        """Optical correction after automatic framing: size factor and shift in 1/100 of the cell."""
        s.root.zoom=zoom;s.root.shift=(x,y)
def _march(f,o,D,t,far,steps,eps,relax=1.):
    """Sphere tracing for rays with a common origin. Returns the distance, or inf for a miss."""
    n=len(t);res=np.full(n,np.inf,f4);idx=np.arange(n);dx,dy,dz=D;t=t.copy()
    for i in range(steps):
        d=f(o[0]+dx*t,o[1]+dy*t,o[2]+dz*t)
        hit=d<eps*(1+i*.04)
        if hit.any():res[idx[hit]]=t[hit]+d[hit]
        t=t+np.maximum(d,eps)*relax
        keep=~hit&(t<far);m=int(keep.sum())
        if not m:break
        if m<len(t)*.85:t,dx,dy,dz,idx=t[keep],dx[keep],dy[keep],dz[keep],idx[keep]
        else:
            t=np.where(keep,t,far*2)
    return res
CHUNK=32768
class Renderer:
    def __init__(s,scene):
        s.scene=scene;s.parts=scene.parts
        for p in s.parts:
            p.R=scene.look@p.R;p.T=scene.look@p.T
            p.rough=None
            # Bounding sphere from a coarse probe of the field.
            g=np.linspace(-2.1/p.k,2.1/p.k,34,dtype=f4);X,Y,Z=np.meshgrid(g,g,g,indexing='ij');X,Y,Z=X.ravel(),Y.ravel(),Z.ravel()
            d=p.f(X,Y,Z);w=d<(g[1]-g[0])*.9
            if not w.any():w=d<=d.min()+1e-3
            c=[(v[w].min()+v[w].max())/2 for v in (X,Y,Z)]
            p.rad=float(np.sqrt(((X[w]-c[0])**2+(Y[w]-c[1])**2+(Z[w]-c[2])**2).max())+(g[1]-g[0])*.9)*p.k
            p.mid=p.R@(np.array(c)*p.k)+p.T
    def local(s,p,x,y,z):
        """View space to the frame a part was modelled in."""
        R=[[float(v)/p.k for v in r] for r in p.R.T];x,y,z=x-float(p.T[0]),y-float(p.T[1]),z-float(p.T[2])
        return tuple(x*r[0]+y*r[1]+z*r[2] for r in R)
    def field(s,x,y,z,reach=None,parts=None):
        """Distance to the nearest solid part, limited to reach."""
        d=None
        lo=(float(x.min()),float(y.min()),float(z.min()));hi=(float(x.max()),float(y.max()),float(z.max()))
        for p in parts or s.solid:
            if reach is not None:
                gap=math.sqrt(sum(max(lo[i]-p.mid[i],0,p.mid[i]-hi[i])**2 for i in range(3)))-p.rad
                if gap>reach:continue
            e=p.f(*s.local(p,x,y,z))*p.k
            d=e if d is None else np.minimum(d,e)
        return np.full(x.shape,9.,f4) if d is None else d
    def rays(s,cx,cy,half,n):
        """Unit directions through an n by n window of the picture plane."""
        g=(np.arange(n,dtype=f4)+.5)/n*2-1
        X,Y=np.meshgrid(cx+g*half,cy-g*half);X,Y=X.ravel().astype(f4),Y.ravel().astype(f4)
        L=np.sqrt(X*X+Y*Y+EYE*EYE);return X/L,Y/L,(-EYE/L).astype(f4)
    def cast(s,p,D,t0,far,steps=90,eps=.0007):
        """Hit distance of one part for a bundle of rays from the eye."""
        R=p.R.T/p.k;o=[float(v) for v in R@(np.array([0,0,EYE])-p.T)]
        out=np.empty(len(t0),f4)
        for i in range(0,len(t0),CHUNK):
            q=slice(i,i+CHUNK);dx,dy,dz=D[0][q],D[1][q],D[2][q]
            L=tuple((dx*float(R[k,0])+dy*float(R[k,1])+dz*float(R[k,2]))*p.k for k in range(3))
            out[q]=_march(p.f,o,L,t0[q]/p.k,far/p.k,steps,eps/p.k)*p.k
        return out
    def scout(s,cx,cy,half,n):
        """Coarse cone pass: for each part, where in the window it can appear and how far a ray may skip."""
        D=s.rays(cx,cy,half,n);cell=2*half/n
        for p in s.parts:
            c=p.mid-np.array([0,0,EYE]);b=c[0]*D[0]+c[1]*D[1]+c[2]*D[2];gap2=(c@c)-b*b
            t0=np.maximum(b-p.rad-cell,1.).astype(f4)
            may=np.sqrt(np.maximum(gap2,0))<p.rad+cell
            t=np.full(n*n,np.inf,f4)
            if may.any():
                w=np.nonzero(may)[0]
                t[w]=s.cast(p,[v[w] for v in D],t0[w],float(np.linalg.norm(c))+p.rad+.1,60,cell*.82)
            p.rough=t.reshape(n,n)
        return D
    def frame(s):
        """Find the outline, then choose window size so every picture carries the same optical weight."""
        n=150;half=1.9
        cx=cy=0.
        for _ in range(2):
            s.scout(cx,cy,half,n)
            m=np.zeros((n,n),bool)
            for p in s.parts:m|=np.isfinite(p.rough)
            ys,xs=np.nonzero(m);u=2*half/n
            x0,x1,y0,y1=cx-half+xs.min()*u,cx-half+(xs.max()+1)*u,cy+half-(ys.max()+1)*u,cy+half-ys.min()*u
            cx,cy=(x0+x1)/2,(y0+y1)/2;w,h=x1-x0,y1-y0
            if _==0:half=max(w,h)/2*1.12
        # exact silhouette
        D=s.rays(cx,cy,half,n);m=np.zeros(n*n,bool)
        for p in s.parts:
            w=np.nonzero(np.isfinite(p.rough.ravel()))[0]
            if len(w):m[w]|=np.isfinite(s.cast(p,[v[w] for v in D],p.rough.ravel()[w]*.985,EYE+3))
        m=m.reshape(n,n);ys,xs=np.nonzero(m);u=2*half/n
        x0,x1,y0,y1=cx-half+xs.min()*u,cx-half+(xs.max()+1)*u,cy+half-(ys.max()+1)*u,cy+half-ys.min()*u
        gx,gy=cx-half+(xs.mean()+.5)*u,cy+half-(ys.mean()+.5)*u
        area=float(m.sum())*u*u;w,h=x1-x0,y1-y0
        size=min((CELL-2*MARGIN)/max(w,h),139*CELL/192/math.sqrt(area))*s.scene.zoom
        size=min(size,(CELL-2*MARGIN+4)/max(w,h))
        bx,by=(x0+x1)/2,(y0+y1)/2
        def place(b,g,span):
            room=max(0.,(CELL-2*MARGIN)/size-span)/2
            return b+max(-room,min(room,(g-b)*.35))
        cx,cy=place(bx,gx,w),place(by,gy,h)
        return cx-s.scene.shift[0]*CELL/100/size,cy-s.scene.shift[1]*CELL/100/size,CELL/size/2
    def render(s,aa=3):
        s.solid=[p for p in s.parts if not p.clear and p.shadow]
        cx,cy,half=s.frame();coarse=96
        s.scout(cx,cy,half,coarse)
        N=CELL*aa;D=s.rays(cx,cy,half,N);n=N*N
        gy,gx=np.mgrid[0:N,0:N];cell=((gy*coarse//N)*coarse+gx*coarse//N).ravel()
        depth=np.full(n,np.inf,f4);who=np.full(n,-1,np.int16)
        for i,p in enumerate(s.parts):
            if p.clear:continue
            t=p.rough.ravel()[cell];w=np.nonzero(np.isfinite(t)&(t<depth+.3))[0]
            if not len(w):continue
            h=s.cast(p,[v[w] for v in D],t[w]*.985,EYE+3)
            ok=h<depth[w];w=w[ok];depth[w]=h[ok];who[w]=i
        colour=np.zeros((n,3),f4);alpha=np.zeros(n,f4)
        w=np.nonzero(who>=0)[0]
        w=w[np.argsort(who[w],kind='stable')]
        if len(w):
            colour[w]=s.light([v[w] for v in D],depth[w],who[w])[0];alpha[w]=1
        # See-through parts, nearest last.
        layers=[]
        for i,p in enumerate(s.parts):
            if not p.clear:continue
            t=p.rough.ravel()[cell];w=np.nonzero(np.isfinite(t))[0]
            if not len(w):continue
            h=s.cast(p,[v[w] for v in D],t[w]*.985,EYE+3);ok=h<depth[w];w=w[ok];h=h[ok]
            if not len(w):continue
            c,a=s.light([v[w] for v in D],h,np.full(len(w),i,np.int16))
            layers.append((float(np.median(h)),w,h,c,a))
        for _,w,h,c,a in sorted(layers,key=lambda v:-v[0]):
            a=a[:,None];under=alpha[w][:,None]
            out=a+under*(1-a)
            colour[w]=(c*a+colour[w]*under*(1-a))/np.maximum(out,1e-5);alpha[w]=out[:,0]
        return s.settle(colour,alpha,N,aa)
    def settle(s,colour,alpha,N,aa):
        """Average the samples in display space, weighted by coverage."""
        c=np.clip(_encode(colour),0,1).astype(f4)*alpha[:,None]
        px=np.concatenate([c,alpha[:,None]],1).reshape(N,N,4)
        if aa>1:
            k=Image.Resampling.LANCZOS if aa>2 else Image.Resampling.BOX
            px=np.stack([np.asarray(Image.fromarray(px[...,i]).resize((CELL,CELL),k)) for i in range(4)],-1)
        a=np.clip(px[...,3],0,1);a=np.where(a<.004,0,a)
        rgb=np.where(a[...,None]>0,px[...,:3]/np.maximum(a[...,None],1e-4),0)
        return np.concatenate([np.clip(rgb,0,1),a[...,None]],-1)
    def pigment(s,p,x,y,z):
        """Shadow, body and light colour at points in the part's own frame."""
        n=len(x);T=np.empty((n,3,3),f4)
        def lay(c,w=None):
            if isinstance(c,fade):
                m=(c(x,y,z) if w is None else c(x[w],y[w],z[w]))[:,None,None]
                v=np.array(tones(c.a),f4)*(1-m)+np.array(tones(c.b),f4)*m
            else:v=np.array(tones(c),f4)
            if w is None:T[:]=v
            else:T[w]=v
        lay(p.c)
        if p.paint:
            if p.wrap=='xy':u,v=x,y
            elif p.wrap=='xz':u,v=x,-z
            elif p.wrap=='zy':u,v=-z,y
            elif callable(p.wrap):u,v=p.wrap(x,y,z)
            else:u,v=np.arctan2(x,z)*float(p.wrap),y
            for shape,c in p.paint:
                m=(shape(u,v) if isinstance(shape,Flat) else shape(x,y,z))<0
                if m.any():lay(c,np.nonzero(m)[0])
        return T
    def light(s,D,t,who):
        """Shade surface points. Rays, distances and part numbers come in grouped by part."""
        n=len(t);rgb=np.empty((n,3),f4);al=np.ones(n,f4)
        for a in range(0,n,CHUNK):
            q=slice(a,min(n,a+CHUNK));tt=t[q];d=[v[q] for v in D];ww=who[q]
            x,y,z=d[0]*tt,d[1]*tt,EYE+d[2]*tt
            m=len(tt);Nx,Ny,Nz=(np.empty(m,f4) for _ in range(3));T=np.empty((m,3,3),f4)
            gloss,metal,glow,clear=(np.empty(m,f4) for _ in range(4))
            for i in np.unique(ww):
                p=s.parts[i];w=np.nonzero(ww==i)[0]
                lx,ly,lz=s.local(p,x[w],y[w],z[w]);e=.0032/p.k
                g=[0,0,0]
                for sx,sy,sz in ((1,-1,-1),(-1,-1,1),(-1,1,-1),(1,1,1)):
                    v=p.f(lx+sx*e,ly+sy*e,lz+sz*e);g[0]=g[0]+sx*v;g[1]=g[1]+sy*v;g[2]=g[2]+sz*v
                R=p.R;v=[g[0]*float(R[k,0])+g[1]*float(R[k,1])+g[2]*float(R[k,2]) for k in range(3)]
                L=np.maximum(_len3(*v),1e-9);Nx[w],Ny[w],Nz[w]=v[0]/L,v[1]/L,v[2]/L
                T[w]=s.pigment(p,lx,ly,lz)
                gloss[w],metal[w],glow[w],clear[w]=p.gloss,p.metal,p.glow,p.clear
            c,k=s.shade(x,y,z,Nx,Ny,Nz,d,T,gloss,metal,glow,clear);rgb[q]=c;al[q]=k
        return rgb,al
    HEMI=[(math.sqrt((i+.5)/7)*math.cos(2.4*i),math.sqrt((i+.5)/7)*math.sin(2.4*i),math.sqrt(1-(i+.5)/7)) for i in range(7)]
    def occlusion(s,x,y,z,Nx,Ny,Nz):
        """How much of the soft sky a point sees, from seven cones over the surface."""
        sg=np.where(Nz>=0,1,-1).astype(f4);a=-1/(sg+Nz);b=Nx*Ny*a
        T=(1+sg*Nx*Nx*a,sg*b,-sg*Nx);B=(b,sg+Ny*Ny*a,-Ny)
        total=np.zeros(len(x),f4);px,py,pz=x+Nx*.012,y+Ny*.012,z+Nz*.012
        for u,v,w in s.HEMI:
            u,v,w=u*.93,v*.93,w
            dx,dy,dz=T[0]*u+B[0]*v+Nx*w,T[1]*u+B[1]*v+Ny*w,T[2]*u+B[2]*v+Nz*w
            vis=np.ones(len(x),f4)
            for r,k in ((.045,.9),(.11,.95),(.25,.9),(.55,.7)):
                # A bare plane reads w*r along this cone, so only real neighbours darken it.
                o=np.clip(1-s.field(px+dx*r,py+dy*r,pz+dz*r,r)/(r*w*.86),0,1.25)
                vis*=1-k*np.minimum(o*o*1.15,1)
            total+=vis
        return total/len(s.HEMI)
    def shadow(s,x,y,z,lx,ly,lz,Nx,Ny,Nz):
        """Soft shadow of the key light."""
        n=len(x);res=np.ones(n,f4);face=Nx*lx+Ny*ly+Nz*lz;idx=np.nonzero(face>-.15)[0]
        x,y,z,lx,ly,lz=(v[idx] for v in (x+Nx*.016,y+Ny*.016,z+Nz*.016,lx,ly,lz));t=np.full(len(idx),.035,f4);r=np.ones(len(idx),f4);last=np.full(len(idx),9.,f4)
        for i in range(26):
            if not len(idx):break
            d=np.maximum(s.field(x+lx*t,y+ly*t,z+lz*t,.9),-.05)
            # Estimate the closest approach between two steps, which hides the stepping.
            b=np.where((d>0)&(d<last),d*d/(2*last),0);c=np.sqrt(np.maximum(d*d-b*b,0))*np.sign(d)
            r=np.minimum(r,.5+.5*c/(.12*np.maximum(t-b,.02)+.004));last=np.maximum(d,.004)
            t=t+np.clip(d*.8,.018,.22)
            keep=(r>0)&(t<2.6);m=int(keep.sum())
            if m<len(idx)*.8 or i==25:
                res[idx]=r
                idx,x,y,z,lx,ly,lz,t,r,last=(v[keep] for v in (idx,x,y,z,lx,ly,lz,t,r,last))
        res[idx]=r
        res=np.clip(res,0,1);return res*res*(3-2*res)
    def shade(s,x,y,z,Nx,Ny,Nz,D,T,gloss,metal,glow,clear):
        lx,ly,lz=float(KEY[0])-x,float(KEY[1])-y,float(KEY[2])-z;L=_len3(lx,ly,lz);lx,ly,lz=lx/L,ly/L,lz/L
        fall=(float(np.linalg.norm(KEY))/L)**1.5
        nv=np.clip(-(Nx*D[0]+Ny*D[1]+Nz*D[2]),0,1);nl=Nx*lx+Ny*ly+Nz*lz
        ao=s.occlusion(x,y,z,Nx,Ny,Nz);sh=s.shadow(x,y,z,lx,ly,lz,Nx,Ny,Nz)
        key=np.clip((nl+.24)/1.24,0,1)*fall*(.26+.74*sh)
        sky=.5+.5*Ny;fill=np.clip(Nx*.55-Ny*.10+Nz*.80,0,1)
        lit=.80*key+(.17*sky+.13*fill+.02)*ao
        lit=lit*(.60+.40*ao)
        lit=np.maximum(lit,glow)
        # Three-tone ramp in a perceptual colour space.
        u=_step(-.06,.62,lit)[:,None];v=_step(.60,1.12,lit)[:,None]
        lab=T[:,0]*(1-u)+T[:,1]*u;lab=lab*(1-v)+T[:,2]*v
        deep=np.clip((ao-.05)/.5,0,1);lab[:,0]*=(.86+.14*deep)
        # Edges: pale things darken a touch so they hold on white, dark things catch light so they hold on navy.
        edge=(1-nv)**3;pale=_step(.86,.97,T[:,1,0]);dim=1-_step(.34,.62,T[:,1,0])
        lab[:,0]+=edge*(-.085*pale+.16*dim+.03*(1-pale)*(1-dim));lab[:,2]-=edge*pale*.030
        c=np.maximum(_unlab(lab),0).astype(f4)
        # Back light from the right gives volume a second edge.
        rim=np.clip(Nx*.80+Ny*.26-Nz*.42,0,1)**1.5*(1-nv)**1.3*ao
        body=np.maximum(_unlab(T[:,2]),0).astype(f4)
        c+=body*(rim*(.42-.22*pale))[:,None]
        # Studio reflections: one large soft window by the key light, a strip on the right, sky above.
        k=2*(Nx*-D[0]+Ny*-D[1]+Nz*-D[2]);rx,ry,rz=k*Nx+D[0],k*Ny+D[1],k*Nz+D[2]
        g=gloss
        f=.04+.96*(1-nv)**5
        ku,kv=rx*lx+ry*ly+rz*lz,None
        # window coordinates around the key direction
        ax=lz/np.sqrt(lx*lx+lz*lz);az=-lx/np.sqrt(lx*lx+lz*lz)
        wu=rx*ax+rz*az;bx,by,bz=ly*az,lz*ax-lx*az,-ly*ax;wv=rx*bx+ry*by+rz*bz
        soft=.62-.50*g
        q=_len(np.maximum(np.abs(wu)-.13*g,0),np.maximum(np.abs(wv)-.17*g,0))
        win=(1-_step(.02+.10*g,.10+.10*g+soft,q))*(ku>0)
        spec=win*(.045+.56*g*g)*(.25+.75*sh)*(.4+.6*ao)
        strip=(1-_step(.05,.16+.4*(1-g),np.abs(rx-.86)))*_step(-.55,-.1,ry)*(1-_step(.35,.8,ry))*_step(-.2,.2,rz+.3)
        spec=spec+strip*g*g*.16*ao
        spec=spec+f*g*.55*_step(-.1,.9,ry)*ao
        if metal.any():
            m=metal[:,None]
            e=.30+.75*_step(-.05,.75,ry)+.55*win+.45*strip-.16*_step(.30,.0,np.abs(ry+.10))
            tint=np.maximum(_unlab(T[:,1]),0).astype(f4)
            mc=tint*(.42+.58*np.clip(lit,0,1.2))[:,None]*(e*(.45+.55*ao))[:,None]*1.35
            c=c*(1-m)+mc*m
        c=c+spec[:,None]*np.array([1.,.992,.97],f4)
        # Gentle shoulder instead of clipping.
        c=np.where(c>.82,.82+(1-np.exp(-(c-.82)/.22))*.19,c)
        a=np.ones(len(x),f4)
        if clear.any():
            a=np.where(clear>0,np.clip((1-clear)+clear*.66*(1-nv)**2+spec*1.5,0,1),1)
        return c,a.astype(f4)
def paint_cell(fn,aa=4):
    s=Scene();fn(s);return Renderer(s).render(aa)
SHEETS={'Icons':[],'Goods':[],'Products':[]}
def icon(fn):SHEETS['Icons'].append(fn);return fn
def good(fn):SHEETS['Goods'].append(fn);return fn
def product(fn):SHEETS['Products'].append(fn);return fn

# ---------------------------------------------------------------- 5. shared props
def cloud3(k=1.):
    """Three puffs on a flat base."""
    b=egg(.44,.42,.36).at(-.04,.22).blend(egg(.33,.31,.32).at(.42,.06,-.02),.16).blend(egg(.29,.27,.30).at(-.48,-.02,.02),.16).blend(rod((-.50,-.13),(.48,-.13),.20),.14)
    return b.scale(k)
def drop3(k=1.):return lathe(drop2(k))
def bust(g,shirt,hair=HAIR,long=False,skin=SKIN,face=True):
    """Head and shoulders, about 1.3 wide, cut flat at y -.74."""
    g.add(egg(.70,.64,.38).at(y=-.82).meet(above(-.74),.10).carve(egg(.26,.17,.5).at(0,-.16,.24),.03),shirt,gloss=.25)
    g.add(rod((0,-.40),(0,.05),.16).blend(egg(.27,.16,.2).at(0,-.32,.04),.08),skin,gloss=.25)
    g.add(egg(.355,.40,.36).at(y=.34).blend(egg(.27,.22,.27).at(0,.11,.04),.12)|egg(.07,.09,.06).at(.35,.30).sym(),skin,gloss=.3)
    if long:
        cap=egg(.41,.43,.42).at(0,.43,-.03).carve(egg(.36,.36,.40).at(.02,.14,.34),.05).blend(egg(.15,.46,.20).at(.34,.02,-.10).sym(),.12)
        cap=cap|egg(.24,.12,.10).turn(z=-24).at(.12,.66,.31)
    else:
        cap=egg(.41,.40,.41).at(0,.45,-.03).carve(egg(.40,.36,.40).at(0,.13,.30),.05).carve(box(2,.62,2,.05).at(0,-.02,.10),.05)
        cap=cap.blend(egg(.27,.13,.15).turn(z=-13).at(.09,.665,.245),.07).blend(egg(.14,.10,.12).turn(z=20).at(-.24,.62,.20),.06)
    g.add(cap,hair,gloss=.45)
    if face:
        g.add(egg(.042,.058,.03).at(.135,.31,.335).sym(),'#3A2A2A',gloss=.7)
        g.add(bow(.098,.015,214,326).turn(x=-8).at(0,.225,.346),'#A8442F',gloss=.3)
        g.add(egg(.06,.036,.02).turn(y=30).at(.215,.205,.285).sym(),'#FF9E8C',gloss=.1)
def fish3(g,body=BLUE,belly='#CFEFFF',fin=YELLOW):
    """Facing left, about 1.9 long."""
    shape=curve([(-.88,.02),(-.62,.34),(-.16,.50),(.30,.34),(.62,.10),(.66,-.10),(.30,-.36),(-.16,-.46),(-.62,-.30)])
    g.add(puff(curve([(.50,.02),(.78,.30),(1.04,.50,1),(.92,.02),(1.02,-.48,1),(.76,-.28)]),.10),fin,gloss=.5)
    g.add(puff(curve([(-.26,.38),(-.04,.74),(.36,.66),(.48,.30),(.1,.2)]),.09),fin,gloss=.5)
    g.add(puff(curve([(-.12,-.34),(.02,-.66),(.30,-.60),(.26,-.26)]),.08),fin,gloss=.5)
    g.add(puff(shape,.34),body,gloss=.7,paint=[(egg(1.0,.36,1.).turn(z=-3).at(-.10,-.42),belly)])
    g.add(puff(curve([(-.16,.02),(.10,.13),(.32,.02,1),(.20,-.16),(-.06,-.20)]),.07).turn(y=16).at(.02,-.02,.335),fin,gloss=.5)
    for z in (1,):
        g.add(egg(.125,.135,.07).at(-.53,.12,.235),WHITE,gloss=.8);g.add(egg(.072,.082,.05).at(-.555,.12,.285),'#22303A',gloss=.9)
    g.add(bow(.30,.016,118,238).at(-.05,.02,.32),shade(body),gloss=.3)
def shade(c,k=.80):
    """A deeper version of a pigment."""
    L,a,b=_lab(c);r=_encode(np.clip(((np.array([L*k,a*1.02,b*1.02])@_I2.T)**3)@_I1.T,0,1))
    return '#%02X%02X%02X'%tuple(int(round(float(v)*255)) for v in r)
def leaf2(l=1.,w=.36):
    """Leaf outline standing on its stem, base at the origin."""
    return curve([(0,l,1),(w*.62,l*.72),(w,l*.42),(w*.70,l*.14),(0,0,1),(-w*.70,l*.14),(-w,l*.42),(-w*.62,l*.72)])
def leaf3(g,l=1.,w=.36,colour=LEAF,vein='#B4E37C',h=.13,cup=.25):
    """A single leaf, base at the origin, tip up, curling forward."""
    bend=lambda x,y,z:(x,y,z-cup*(y/l)*(1-y/l)*l+abs(cup)*.35*np.abs(x))
    g.add(puff(leaf2(l,w),h).warp(bend,.86),colour,gloss=.55)
    g.add(pipe([(0,.02*l,h*.55),(0,.45*l,h*.93),(0,.86*l,h*.55)],.030*l,r1=.014*l).warp(bend,.86),vein,gloss=.3)
def yuan_coin(g,face='#FFB92E',rim=YELLOW,mark='#FFE28C'):
    """Gold coin with the currency sign, facing the viewer, radius .95."""
    edge=coin3(.95,.30,.07).dent(lambda x,y,z:np.where(np.abs(z)<.09,.007*np.cos(np.arctan2(y,x)*40)-.007,0),.9)
    g.add(edge-coin3(.76,.2,.04).at(z=.20),rim,gloss=.6,paint=[(disc(.765),face)])
    g.add(slab(yuan2(.98),.16,.05).at(z=.12),mark,gloss=.6)
def pin3(g,colour='#F0483E',dot=WHITE):
    """Map pin, tip at the origin, about 1.6 tall."""
    g.add(lathe(curve([(0,0,1),(.20,.38),(.50,.86),(.56,1.16),(.40,1.50),(0,1.66),(-.40,1.50),(-.56,1.16),(-.50,.86),(-.20,.38)])),colour,gloss=.7)
    g.add(coin3(.25,.16,.06).at(0,1.12,.50),dot,gloss=.4)
def ear3(g,n=5,colour='#F5B62F',tip='#FFDC7A',stem='#D9A02B',l=1.):
    """Ear of wheat, stem foot at the origin, about 1.9 tall for n 5."""
    p=.205;base=.62*l
    def rows(x,y,z):
        k=np.clip(np.round((y-base)/p),0,n-1);return x,y-base-k*p,z
    grain=egg(.114,.186,.112).turn(z=-27).at(.135,.03,0).sym()
    side=egg(.098,.172,.098).turn(x=24).at(0,.10,.11).symz()
    body=(grain|side).warp(rows,.92)
    g.add(body|egg(.095,.20,.095).at(0,base+n*p+.0,0),fade(colour,tip,'y',base,base+n*p+.2),gloss=.4)
    g.add(rod((0,0),(0,base+(n-1)*p),.042),stem,gloss=.3)
    for a in (-13,0,13):g.add(rod((0,0),(0,.42),.022,.008).turn(z=a).at(a*-.005,base+n*p+.06),tip,gloss=.3)
def truss2(w,h,p,b):
    """Lattice girder outline: two rails, a zigzag, closed ends."""
    a=w/2-b/2;k=1/math.sqrt(1+(4*a/p)**2)
    def f(x,y):
        t=y/p;zig=a*(4*np.abs(t-np.floor(t+.5))-1)
        inside=np.minimum(np.abs(np.abs(x)-a)-b/2,np.abs(x-zig)*k-b/2)
        inside=np.minimum(inside,np.abs(np.abs(y)-h/2+b/2)-b/2)
        return np.maximum(inside,np.maximum(np.abs(x)-w/2,np.abs(y)-h/2))
    return Flat(f,(-w/2,-h/2,w/2,h/2))
def girder(w,h,p=.30,b=.062):
    """Square lattice mast standing upright, centred."""
    t=truss2(w,h,p,b).baked().sample
    return Solid(lambda x,y,z:np.maximum(np.maximum(np.minimum(np.maximum(t(x,y),np.maximum(-np.abs(z)+w/2-b,np.abs(z)-w/2)),np.maximum(t(z,y),np.maximum(-np.abs(x)+w/2-b,np.abs(x)-w/2))),np.abs(y)-h/2),-9)-.006)
def flame2():return curve([(.02,1.02,1),(.10,.62),(.42,.28),(.62,-.14),(.54,-.62),(.24,-.92),(-.10,-.96),(-.46,-.76),(-.63,-.34),(-.54,.10),(-.38,.34,1),(-.24,.10),(-.16,.44),(-.12,.76)])
def bow3(g,colour,k=1.):
    """Ribbon bow, knot at the origin."""
    loop=puff(curve([(.04,.0),(.22,.24),(.50,.34),(.62,.14),(.52,-.08),(.24,-.10)]),.13)
    g.add(loop.scale(k).sym(),colour,gloss=.45);g.add(egg(.13*k,.14*k,.15*k).at(0,.02*k,.04*k),colour,gloss=.45)
def phone3(g,screen=True):
    """Smartphone, about 1 by 1.9."""
    g.add(slab(rect(1.04,1.96,.22),.20,.07),'#33454F',gloss=.8)
    g.add(slab(rect(.05,.24,.02),.08,.02).at(.52,.34),'#5C7384',gloss=.7)
    g.add(slab(rect(.92,1.84,.17),.03,.012).at(z=.095),fade('#37C8F5','#6E6BFF','y',-.7,.8),gloss=.7,glow=.62)
    g.add(slab(rect(.26,.075,.037),.02,.008).at(0,.80,.115),'#22303A',gloss=.8)
    g.add(slab(rect(.72,.44,.11),.04,.018).at(0,.44,.12),WHITE,gloss=.4,glow=.55)
    g.add(pipe([(-.26,.34,.15),(-.10,.46,.15),(.04,.40,.15),(.26,.56,.15)],.030,smooth=False),CORAL,gloss=.4,glow=.55)
    for i in range(3):
        for j in range(3):g.add(slab(rect(.20,.20,.06),.05,.02).at(-.26+.26*i,.06-.265*j,.12),[[CORAL,'#FFC53D','#2CCB8E'],['#FFC53D','#FFFFFF',CORAL],['#2CCB8E',CORAL,'#FFC53D']][j][i],gloss=.45,glow=.55)
    g.add(slab(rect(.34,.045,.022),.02,.008).at(0,-.82,.115),'#E8F6FF',gloss=.4,glow=.6)
def parcel3(g,w=1.44,h=1.10,d=1.30):
    """Closed kraft parcel with tape and an address label."""
    g.add(box(w,h,d,.07),'#DFA566',gloss=.15,paint=[(rect(.30,9),'#F7E3BC')])
    g.add(slab(rect(.60,.42,.05),.03,.012).at(-.32,-.22,d/2),WHITE,gloss=.2)
    g.add(slab(rect(.30,.045,.02)|rect(.40,.045,.02).at(.05,-.09),.02,.008).at(-.40,-.12,d/2+.018),'#8DA0AE',gloss=.1)
    for i,k in enumerate((.03,.05,.025,.045,.03)):g.add(slab(rect(k,.12,.005),.02,.005).at(-.53+.075*i,-.33,d/2+.018),INK,gloss=.1)
    g.add(slab(drop2(.16).flop(),.02,.008).at(-.12,-.24,d/2+.018),CORAL,gloss=.2)
def awning3(g,w,a=CORAL,b=WHITE,n=7,depth=.62):
    """Striped awning, back edge at the origin, leaning out towards the viewer."""
    p=w/n
    st=[(stripes(2*p,.5,offset=p if n%4==3 else 0),b)]
    g.add(slab(rect(w,depth,.05),.08,.03).turn(x=-58).at(0,-.13,depth*.42),a,gloss=.3,paint=st)
    sc=rect(w,.12).at(0,.05)
    for i in range(n):sc=sc|disc(p*.5).at((i-(n-1)/2)*p,0)
    g.add(slab(sc.soft(.008),.08,.03).at(0,-.33,depth*.83),a,gloss=.3,paint=st)
def cup3d(g,colour,drink,r=.60,h=.92,handle=True,inside='#FFF6EC'):
    """Cup standing on y 0 with something in it."""
    P=lathe_pts([(r*.56,0,.12),(r*.86,h*.34,.2),(r,h)],.05)
    g.add((P-lathe_pts([(r*.48,.10,.1),(r*.77,h*.36,.2),(r*.90,h*1.2)],.05)),colour,gloss=.7)
    g.add(drum(r*.885,.04,.012).at(y=h*.80),drink,gloss=.6)
    if handle:g.add(bow(.235,.075,-100,100).stretch(1,1.05,1).at(r*.93,h*.54),colour,gloss=.7)
def steam3(g,k=1.):
    for x,h in ((-.24,.46),(.0,.62),(.24,.46)):
        g.add(pipe([(x+.055*math.sin(2*pi*t),h*t) for t in np.linspace(0,1,9)],.045*k,r1=.030*k),'#C9DDE9',gloss=.2,glow=.5)
def tea3(g,drink,pearl=True,lid=True,straw=CORAL,fruit=None,film=None):
    """Tall takeaway cup, see-through, about 2 tall."""
    g.add(cup3(.455,.60,1.10,.05).at(y=-.95),drink,gloss=.4)
    if pearl:
        for j,(y,r) in enumerate(((-.85,.425),(-.70,.445),(-.55,.465))):
            g.add(ball(.088).at(r-.015).spin(11,90+(j%2)*180/11,'y').at(y=y),'#3D2522',gloss=.9)
    if fruit:fruit(g)
    g.add(rod((.02,-.10 if lid else .56,0),(.27,1.04,-.04),.095),straw,gloss=.5)
    g.add(lathe_pts([(.50,-1.0,.06),(.69,.46,.02)],.03),'#CFEAF6',gloss=.95,clear=.92)
    g.add(lathe_pts([(.62,.42),(.74,.42),(.74,.52),(.62,.52)],.03)-drum(.60,.4,.01).at(y=.47),'#F2F9FC',gloss=.7)
    if lid:g.add(lathe_pts([(.69,.50,.02),(.64,.72,.12),(.44,.88,.12),(.16,.92,.02)],.03),'#E2F3FB',gloss=.95,clear=.74)
    if film:g.add(drum(.70,.07,.03).at(y=.52),film,gloss=.6)
def face3(g,colour='#FFC93C',low='#FF9F1F'):
    """Round emoji head facing the viewer, radius .96. Returns the depth of its surface at x,y."""
    g.add(egg(.96,.96,.74),fade(low,colour,'y',-1.15,-.15),gloss=.45)
    return lambda x,y:.74*math.sqrt(max(0,1-(x*x+y*y)/.9216))
def arrow_head(x,y,deg,k=.42,r=.07):
    """Triangle whose tip points along deg, base centre at x,y."""
    return poly([(k*1.12,0),(-.02,k),(-.02,-k)],r).turn(deg).at(x,y)
def star3(g,R=.4,h=.12,colour='#FFE28C',gloss=.6):g.add(puff(star(5,R,R*.54,R*.17).soft(.012),h),colour,gloss=gloss)
def hand3(g,up=1):
    """Fist with the thumb out, sleeve on the left. up -1 points the thumb down."""
    y=lambda v:v*up
    skin='#FFC63A'
    f=box(.86,.96,.50,.22).at(-.02,y(-.30),-.02)
    g.add(f.blend(pipe([(-.18,y(-.10),.02),(-.14,y(.34),.04),(.06,y(.90),.05)],.20,r1=.165),.14),skin,gloss=.4)
    for i,(v,w) in enumerate(((.04,.50),(-.21,.54),(-.46,.50),(-.68,.42))):
        g.add(rod((.02,y(v),.22),(w,y(v),.18),.142 if i<3 else .125),skin,gloss=.4)
    g.add(slab(rect(.34,1.18,.13),.70,.12).at(-.66,y(-.30),-.02),BLUE if up>0 else CORAL,gloss=.4)
    g.add(slab(rect(.13,1.00,.06),.60,.06).at(-.44,y(-.30),-.02),WHITE,gloss=.3)
    return g
def surf2(l=1.,w=.33):return curve([(0,l,1),(w*.62,l*.62),(w,l*.05),(w*.80,-l*.62),(w*.36,-l*.95),(-w*.36,-l*.95),(-w*.80,-l*.62),(-w,l*.05),(-w*.62,l*.62)]).soft(.015)
def surfboard3(g,a='#22C3B2',b=YELLOW,c=WHITE,l=1.0,w=.33):
    o=surf2(l,w)
    g.add(slab(o,.13,.055).warp(lambda x,y,z:(x,y,z-.13*(y/l)**2+.03),.92),c,gloss=.42,paint=[(rect(9,.46).turn(-24).at(0,.20),a),(rect(9,.15).turn(-24).at(0,-.20),b),(rect(9,.9).at(0,-l-.02),a),(rect(.030,9),shade(a,.8))])
def eyes3(g,z,x=.31,y=.16,a=.085,b=.135):
    g.add(egg(a,b,.05).turn(y=20).at(x,y,z(x,y)-.005).sym(),'#4A3222',gloss=.85)
    g.add(ball(.030).at(x-.025,y+.055,z(x,y)+.045)|ball(.030).at(-x-.025,y+.055,z(x,y)+.045),WHITE,gloss=.2,glow=.8)
def drape(g,z):
    """Carry a flat shape onto the emoji head: returns the warp that follows its curve."""
    return lambda x,y,w:(x,y,w-.74*np.sqrt(np.maximum(1-(x*x+y*y)/.9216,.02)))
def moped3(g,a=TEAL,b='#F6FAFC'):
    """Electric moped facing left, wheels on y -.86."""
    for x in (-.72,.62):
        g.add(coin3(.30,.17,.06).at(x,-.56),TYRE,gloss=.4);g.add(coin3(.15,.20,.04).at(x,-.56),'#DCE5EB',gloss=.6)
    g.add(rod((-.72,-.56,.13),(-.44,.30,.10),.05).symz(),'#AFC0CC',gloss=.7,metal=.3)
    g.add(slab(curve([(-.98,-.40),(-.90,-.24),(-.72,-.18),(-.54,-.24),(-.46,-.40),(-.56,-.36),(-.72,-.30),(-.88,-.35)]),.24,.05),a,gloss=.6)
    shield=curve([(-.50,.42),(-.36,.40),(-.24,.06),(-.12,-.34),(.02,-.48),(.36,-.48),(.36,-.62),(-.16,-.62),(-.30,-.44),(-.42,-.04),(-.56,.26)])
    g.add(slab(shield,.42,.09),a,gloss=.6)
    rear=curve([(.20,-.52),(.16,-.10),(.22,.02),(.60,.06),(.98,.10),(1.04,.0),(.96,-.18),(.86,-.24),(.62,-.22),(.40,-.30),(.32,-.52)])
    g.add(slab(rear,.46,.12,.03),a,gloss=.6)
    g.add(slab(curve([(.14,.02),(.16,.15),(.42,.17),(.70,.20),(1.0,.23),(1.06,.14),(.96,.06),(.5,.03)]),.42,.09),'#4A5F70',gloss=.35)
    g.add(rod((-.47,.30),(-.40,.60),.06),'#AFC0CC',gloss=.7)
    g.add(egg(.16,.15,.17).at(-.50,.46,0),b,gloss=.6);g.add(egg(.06,.10,.11).at(-.62,.46,0),'#FFE28C',gloss=.8,glow=.6)
    g.add(rod((-.38,.62,-.36),(-.38,.62,.36),.05),'#4A5F70',gloss=.5);g.add(rod((-.36,.62,.24),(-.33,.62,.42),.07).symz(),INK,gloss=.4)
    g.add(box(.16,.07,.10,.03).at(.98,-.06,0),'#FF5C55',gloss=.7,glow=.5)
def brolly3(g,a=BLUE,b='#DCEBFF',n=8,pole='#8DA0AE',grip=CORAL):
    """Open umbrella, pole through the origin, canopy about 2 wide. Without a grip the pole runs straight down."""
    def rim(x,y,z):
        t=np.arctan2(z,x)*n/2;return y+.22-.12*np.abs(np.cos(t))
    cut=Solid(lambda x,y,z:-rim(x,y,z)*.7);gore=Solid(lambda x,y,z:np.cos(np.arctan2(z,x)*n/2))
    pleat=lambda x,y,z:-.050*(1-np.abs(np.cos(np.arctan2(z,x)*n/2)))**2*_step(.05,.6,_len(x,z))
    g.add((egg(1.03,.82,1.03).dent(pleat,.85).shell(.06)&cut).at(0,.02),a,gloss=.45,paint=[(gore,b)])
    g.add(ball(.05).at(1.0,-.205,0).spin(n,180/n,'y'),pole,gloss=.6)
    g.add(rod((0,.80),(0,.98),.045),pole,gloss=.6);g.add(rod((0,-.70 if grip else -1.1),(0,.76),.045),pole,gloss=.7,metal=.3)
    if grip:g.add(pipe([(0,-.62,0),(0,-.90,0),(.10,-1.06,0),(.25,-1.04,0),(.31,-.90,0)],.075),grip,gloss=.6)
def beachring(g,a=CORAL,b=WHITE):
    seg=Solid(lambda x,y,z:np.cos(np.arctan2(y,x)*4+.6))
    g.add(ring(.66,.30),a,gloss=.7,paint=[(seg,b)])
def wheat3(g):
    ear3(g.group(-.10,-1.02,-.10,turn=(0,-12,25)),5,l=1.05);ear3(g.group(.10,-1.02,-.06,turn=(0,12,-25)),5,l=1.05);ear3(g.group(0,-1.02,.12),5,l=1.35)
    leaf3(g.group(.02,-.90,.20,turn=(-8,0,64),scale=.66),1.1,.17,'#9CC94A','#CFE88A',.06,.4);leaf3(g.group(-.02,-.90,.18,turn=(-8,0,-64),scale=.66),1.1,.17,'#9CC94A','#CFE88A',.06,.4)
def carrot3(g):
    """Tip down, crown at y .45."""
    for a,l,x in ((26,.72,-.05),(-24,.76,.05),(2,.90,0)):leaf3(g.group(x,.42,.0,turn=(-6,0,a)),l,.20,'#58B84A','#A9E27C',.09,.25)
    p=[(.10,.52),(.34,.42),(.38,.20),(.30,-.30),(.16,-.80),(.05,-1.06)];body=lathe(curve([(-x,y) for x,y in p[::-1]]+p))
    groove=lambda x,y,z:-.030*sum((1-_step(0,.045,np.abs(y-h)))*_step(-.15,.25,np.sin(np.arctan2(z,x)*1.0+q)) for h,q in ((.20,0.4),(-.08,2.2),(-.34,.2),(-.60,2.0)))
    g.add(body.dent(groove,.8),fade('#FF7A1F','#FF9A35','y',-.9,.4),gloss=.45)
def tomato3(g):
    body=egg(.88,.74,.86).dent(lambda x,y,z:.030*np.cos(np.arctan2(z,x)*5+.5)*_step(-.1,.7,y)-.10*np.exp(-(x*x+z*z)/.05)*(y>0),.75)
    g.add(body.at(y=-.12),fade('#E5342B','#FF5B47','y',-.9,.6),gloss=.75)
    for i in range(5):leaf3(g.group(0,.50,0,turn=(68,i*72+20,0)),.50,.13,'#4DAF45','#8FD763',.05,-.35)
    g.add(pipe([(0,.46,0),(.02,.66,0),(.12,.84,.02)],.065,r1=.05),'#4DAF45',gloss=.35)
def cotton3(g):
    """Open boll: five tufts sitting in a brown star of husks."""
    g.add(pipe([(.10,-1.05,-.05),(.02,-.74,0),(0,-.40,0)],.075),'#7E9A48',gloss=.25)
    leaf3(g.group(.06,-.70,.0,turn=(0,10,-64)),.74,.24,'#6DB24B','#B4E37C',.07,.4)
    for i in range(5):
        a=-90+72*i+36
        g.add(puff(leaf2(1.02,.25),.09).turn(z=a-90).at(0,.02,-.06),'#A9713C',gloss=.25)
    g.add(egg(.34,.22,.30).at(0,-.42,0),'#A9713C',gloss=.25)
    b=None
    for i in range(5):
        a=math.radians(-90+72*i);k=ball(.34).at(.40*math.cos(a),.06+.40*math.sin(a),.12+.02*i);b=k if b is None else b.blend(k,.03)
    b=b.blend(ball(.34).at(0,.06,.30),.04)
    g.add(b.dent(lambda x,y,z:.013*np.sin(x*15+1)*np.sin(y*14)*np.sin(z*15+2),.8),'#FCFDFE',gloss=.05)
def pumpkin3(g):
    lobe=egg(.40,.66,.36).at(.46,0,0).spin(9,90,'y')|egg(.55,.58,.55)
    g.add(lobe.at(y=-.14),fade('#F27A1A','#FFA63A','y',-.75,.45),gloss=.45)
    g.add(pipe([(0,.40,0),(.02,.62,0),(.14,.82,.04)],.115,r1=.085),'#5E9A3C',gloss=.3)
    leaf3(g.group(.06,.50,.06,turn=(30,20,-72)),.52,.22,'#5DBB46','#B4E37C',.06,.4)
def melon3(g,slice_=True):
    """Hami melon: netted golden rind, with a wedge of orange flesh in front."""
    def net(x,y,z):
        a=np.arctan2(z,y);w=.35*np.sin(x*7+a*2);u=a*3.6+w;v=x*5.2
        return np.minimum(np.abs(np.sin(u+v+.5*np.sin(v*1.7))),np.abs(np.sin(u-v+.6*np.sin(u*1.3+1))))-.13
    m=g.group(.10,.20,-.24,turn=(0,0,16));m.add(egg(.94,.70,.70),fade('#B7C250','#DCCB58','y',-.5,.5),gloss=.3,paint=[(Solid(net),'#F6F2C0')])
    m.add(pipe([(.90,.0,0),(1.04,.04,0),(1.12,.14,0)],.055),'#7F9A45',gloss=.3)
    if slice_:
        w=g.group(-.16,-.36,.48,turn=(8,-14,-12),scale=1.06);moon=(disc(.86).at(0,.34)&half(0,.06)).soft(.02)
        w.add(slab(moon,.34,.05),'#A9BE4E',gloss=.3);inner=(disc(.76).at(0,.34)&half(0,.075)).soft(.02)
        w.add(slab(inner,.37,.04),'#FF9A3E',gloss=.45,paint=[(disc(.36).at(0,.34),'#FFC27A')])
        for x in (-.26,-.09,.09,.26):w.add(egg(.032,.058,.03).turn(z=x*120).at(x,-.02+.16*abs(x),.19),'#FFF1D0',gloss=.4)
def crab3(g,c='#FF5A3C'):
    d=shade(c,.86)
    for i,(y,l) in enumerate(((-.16,.62),(-.30,.58),(-.42,.46))):g.add(pipe([(.50,y,.0),(.62+.30*l,y+.06-.08*i,.06),(.66+.52*l,y-.34-.02*i,.10)],.068,r1=.035,smooth=False).sym(),d,gloss=.5)
    g.add(pipe([(.56,-.02,.06),(.84,.10,.10),(.88,.36,.10)],.085).sym(),d,gloss=.5)
    claw=(curve([(-.20,-.26),(-.30,.10),(-.20,.42),(.0,.58,1),(-.02,.24),(.06,.16,1),(.16,.26),(.26,.46,1),(.32,.10),(.20,-.22),(.0,-.32)])).soft(.012)
    g.add(puff(claw,.17).turn(z=10).at(.86,.56,.12).sym(),c,gloss=.6)
    g.add(rod((.18,.20,.16),(.20,.50,.20),.045).sym(),d,gloss=.5);g.add(ball(.135).at(.20,.58,.21).sym(),WHITE,gloss=.8);g.add(ball(.075).at(.185,.59,.30).sym(),'#22303A',gloss=.9)
    g.add(egg(.74,.47,.46).at(0,-.16),c,gloss=.6);g.add(bow(.15,.026,205,335).at(0,-.16,.462).turn(x=0),'#8E2A1C',gloss=.3)
    g.add(egg(.06,.045,.03).at(.42,-.02,.385).sym()|egg(.045,.035,.03).at(.30,.12,.385).sym(),'#FF9A7F',gloss=.4)
def scallop3(g,a='#FF9E8C',b='#FFC9B8'):
    """Fan shell, hinge at the bottom."""
    o=curve([(-.16,-.80),(-.62,-.36),(-.94,.10),(-.86,.52),(-.50,.82),(0,.94),(.50,.82),(.86,.52),(.94,.10),(.62,-.36),(.16,-.80)]).soft(.02)
    rib=lambda x,y:np.cos(np.arctan2(x,y+1.02)*15.5)
    r=lambda x,y:_len(x,y+1.02)
    g.add(slab(poly([(-.36,-.92),(.36,-.92),(.24,-.62),(-.24,-.62)],.08),.22,.09),a,gloss=.5)
    body=puff(o,.36).dent(lambda x,y,z:.032*rib(x,y)*_step(.35,.9,r(x,y)),.75)
    g.add(body,a,gloss=.5,paint=[(Flat(lambda x,y:-rib(x,y)+.15,(-1,-1,1,1)),b),(Flat(lambda x,y:np.abs(r(x,y)-1.62)-.045,(-1,-1,1,1)),'#FFF0E8'),(Flat(lambda x,y:np.abs(r(x,y)-1.24)-.030,(-1,-1,1,1)),'#FFF0E8')])
def berry3(g,x,y,z,r,turn=(0,0,0),c='#4A67D6'):
    b=g.group(x,y,z,turn=turn,scale=r)
    b.add(ball(1.).dent(lambda X,Y,Z:-.16*np.exp(-(X*X+Y*Y)/.07)*(Z>0),.7),c,gloss=.45)
    b.add(puff(star(5,.46,.24,.06).soft(.02),.10).at(z=.95),shade(c,.74),gloss=.3);b.add(egg(.14,.14,.08).at(z=1.0),shade(c,.58),gloss=.2)
def berries3(g):
    leaf3(g.group(.10,.42,-.10,turn=(-6,0,-58)),.92,.30,'#5DBB46','#B4E37C',.09,.4);leaf3(g.group(-.06,.44,-.10,turn=(-6,0,44)),.86,.28,'#4DAF45','#A9E27C',.09,.4)
    berry3(g,-.02,.24,-.06,.42,(-24,8,0),'#4F6CDB');berry3(g,-.46,-.26,.10,.43,(6,-26,0),'#5B7BE8');berry3(g,.46,-.22,.08,.43,(-4,26,0),'#4763CF');berry3(g,.02,-.44,.36,.42,(12,2,0),'#5572E2')
def crumb2(w=1.,h=1.):
    """Outline of a slice of toast."""
    return curve([(-.44*w,-.50*h),(-.46*w,-.10*h),(-.44*w,.12*h),(-.56*w,.28*h),(-.50*w,.46*h),(-.26*w,.54*h),(0,.56*h),(.26*w,.54*h),(.50*w,.46*h),(.56*w,.28*h),(.44*w,.12*h),(.46*w,-.10*h),(.44*w,-.50*h),(.30*w,-.54*h),(-.30*w,-.54*h)])
def toast3(g):
    o=crumb2(1.34,1.34)
    g.add(slab(o,1.30,.10).at(z=-.30),fade('#C97B30','#EBA650','y',-.7,.7),gloss=.3)
    g.add(slab(o.grow(-.075),.06,.02).at(z=.36),'#FFEBC6',gloss=.1)
    h=g.group(.16,-.06,.62,turn=(-10,4,-4),scale=.94);h.add(slab(o,.20,.06),'#D98A3A',gloss=.3);h.add(slab(o.grow(-.085),.23,.03),'#FFEBC6',gloss=.1,paint=[(dots(.30,.018),'#F3D49C')])
def tee3(g,c='#3D8BFF'):
    """T-shirt with a sunset print."""
    o=poly([(-.24,.80,.08),(-.52,.74,.10),(-1.04,.36,.10),(-.80,-.04,.09),(-.56,.10,.05),(-.58,-.88,.10),(.58,-.88,.10),(.56,.10,.05),(.80,-.04,.09),(1.04,.36,.10),(.52,.74,.10),(.24,.80,.08),(.13,.64,.10),(-.13,.64,.10)],.08).soft(.016)
    g.add(slab(o,.30,.12,.05),c,gloss=.2)
    g.add(slab(bow2(.22,196,344,.075,0,.85),.30,.03).at(0,-.02,.03),shade(c,.86),gloss=.2)
    sun=(disc(.27)&half(0,-.02).flop()).at(0,-.10);wave=stroke([(-.36,-.27),(-.24,-.21),(-.12,-.27),(0,-.21),(.12,-.27),(.24,-.21),(.36,-.27)],.07,True)
    g.add(slab(disc(.42).at(0,-.16),.04,.012).at(z=.195),WHITE,gloss=.2,paint=[(sun,'#FF8A4D'),(wave,'#2F9BFF'),(wave.at(0,-.14),'#7CC4FF')])
def chair3(g,c='#FF8A3D'):
    """Folding camping chair facing the viewer."""
    f='#52687A';r=.045
    for z in (.44,-.40):g.add(rod((-.62,-.92,z),(.62,-.10,z),r)|rod((.62,-.92,z),(-.62,-.10,z),r),f,gloss=.6,metal=.2)
    g.add((rod((.62,-.92,.44),(.62,-.10,-.40),r)|rod((.62,-.92,-.40),(.62,-.10,.44),r)).sym(),f,gloss=.6,metal=.2)
    g.add(rod((.62,-.10,-.40),(.68,.98,-.66),r).sym()|rod((.62,-.10,.44),(.64,.28,.44),r).sym(),f,gloss=.6,metal=.2)
    g.add(slab(rect(1.26,.92,.08),.08,.035).flat().warp(lambda x,y,z:(x,y+.13*(1-(x/.63)**2),z),.9).at(0,-.06,.02),c,gloss=.2)
    g.add(slab(rect(1.36,.84,.12),.09,.04).warp(lambda x,y,z:(x,y,z+.12*(1-(x/.68)**2)),.9).turn(x=-13).at(0,.56,-.56),c,gloss=.2,paint=[(rect(2,.13).at(0,.72),shade(c,.84))])
    g.add(slab(rect(.22,.94,.09),.08,.035).flat().at(.66,.30,-.02).sym(),shade(c,.84),gloss=.25)
    for x in (-.62,.62):
        for z in (.44,-.40):g.add(ball(.075).at(x,-.94,z),TYRE,gloss=.4)
def jar3(g,fill,lid,label=WHITE,r=.62,h=1.30,full=.86,band=(.24,.98),marks=(),glass='#D5EEF8'):
    """Glass jar standing on y -.92: contents, lid, wrap-around label. marks are painted on the label, unrolled."""
    y=-.92
    g.add(lathe_pts([(r-.09,y+.06,.10),(r-.05,y+.10,.10),(r-.05,y+h*full,.10),(r-.20,y+h*full+.02,.02)],.08),fill,gloss=.5)
    g.add(lathe_pts([(r+.014,y+band[0],.01),(r+.014,y+band[1],.01)],.01)-drum(r-.02,4,.01),label,gloss=.25,wrap=r+.014,paint=marks)
    g.add(lathe_pts([(r-.04,y,.12),(r,y+.12,.12),(r,y+h-.10,.16),(r-.12,y+h+.08,.05)],.10),glass,gloss=.95,clear=.93)
    g.add(drum(r-.03,.30,.06).at(y=y+h+.18),lid,gloss=.5)
    g.add((drum(r-.015,.24,.03).at(y=y+h+.16)).dent(lambda x,yy,z:.010*np.cos(np.arctan2(x,z)*30),.85),shade(lid,.90),gloss=.4)
def packet3(g,c,crop,k=.40,dy=0.):
    """Seed packet with a little model of the crop on the front."""
    g.add(slab(rect(1.36,1.86,.07),.16,.05,.05),c,gloss=.35)
    d=shade(c,.84)
    g.add(slab((rect(1.38,.30,.06).at(0,.80)-disc(.065).at(0,.82)).soft(.01),.24,.04).dent(lambda x,yy,z:.007*np.cos(x*50)*(yy>.70),.8),d,gloss=.35)
    g.add(slab(rect(1.38,.12,.05).at(0,-.89),.22,.04).dent(lambda x,yy,z:.007*np.cos(x*50),.8),d,gloss=.35)
    g.add(slab(disc(.50).at(0,.10),.09,.03).at(z=.12),'#FFFBF0',gloss=.2)
    g.add(slab(rect(.66,.12,.06).at(0,-.57)|rect(.36,.08,.04).at(0,-.73),.05,.018).at(z=.125),WHITE,gloss=.2)
    crop(g.group(0,.10+dy,.28,scale=k))
def fishmark2(k=1.):
    """Flat little fish for labels, facing left."""
    return (oval(.62*k,.34*k)|poly([(.42*k,0),(.92*k,.34*k),(.92*k,-.34*k)],.06*k))-disc(.07*k).at(-.34*k,.08*k)
def lemon3(g,r=.30,t=.10):
    """Slice of lemon facing the viewer."""
    g.add(coin3(r,t,t*.4),'#FFC928',gloss=.5,paint=[(disc(r*.86),'#FFF6CC'),(disc(r*.78)-(stripes(9,.0)|Flat(lambda x,y:np.abs(np.sin(np.arctan2(y,x)*4))*_len(x,y)-.020-r*.06,(-1,-1,1,1))),'#FFDF4F')])
def blueberry_tea(g):
    def fruit(k):
        for i,(a,y,r) in enumerate(((-34,-.74,.115),(8,-.80,.12),(44,-.62,.115),(-12,-.50,.11),(28,-.30,.11),(-46,-.36,.11),(-16,-.12,.105),(50,-.10,.105))):
            a=math.radians(a);R=.47+.08*(y+.8);berry3(k,R*math.sin(a),y,R*math.cos(a),r,(0,math.degrees(a)*.6,0),'#3F57C4')
        lemon3(k.group(.17,-.02,.545,turn=(-4,18,0)),.20,.07)
        lemon3(k.group(-.30,-.60,.46,turn=(-6,-36,0)),.17,.06)
        for x,y,z,t in ((-.22,.20,.22,(10,30,20)),(.16,.22,.30,(30,-20,-14)),(.04,.20,-.20,(0,50,10))):k.add(box(.26,.24,.26,.06).turn(*t).at(x,y,z),'#E6F5FF',gloss=.9)
    tea3(g,fade('#8D5BE8','#FF9CC2','y',-.9,.15),pearl=False,straw='#3D8BFF',fruit=fruit)
def grilled3(g):
    """Whole grilled fish on an oval plate, lying on y 0."""
    k=lambda f:f.stretch(1.22,1,1)
    g.add(k(lathe_pts([(.42,-.10,.02),(.66,-.06,.05),(.84,.07,.02),(.80,.09,.02),(.62,.0,.05)],.02)),WHITE,gloss=.6,paint=[(Solid(lambda x,y,z:np.abs(_len(x/1.22,z)-.745)-.024),'#4FA9F5')])
    f=g.group(-.03,.12,-.02,turn=(-90,0,8),scale=1.06)
    body=curve([(-.88,-.02),(-.56,.24),(-.06,.33),(.40,.20),(.62,.07),(.62,-.09),(.36,-.22),(-.08,-.32),(-.56,-.26)])
    f.add(puff(curve([(.52,.0),(.76,.24),(.98,.36,1),(.88,.0),(.98,-.36,1),(.74,-.24)]),.07),'#A85A24',gloss=.4);f.add(puff(curve([(-.22,.24),(-.04,.44),(.22,.36),(.30,.16)]),.06),'#A85A24',gloss=.4)
    marks=None
    for x in (-.30,-.08,.14,.36):
        q=stroke([(x-.08,-.17),(x+.08,.17)],.062);marks=q if marks is None else marks|q
    f.add(puff(body,.20).at(z=.02),fade('#C9702A','#F0A64B','y',-.35,.25),gloss=.65,paint=[(marks,'#7A3D18')])
    f.add(egg(.055,.055,.03).at(-.62,.06,.15),'#FFF6E2',gloss=.6);f.add(egg(.03,.03,.02).at(-.62,.06,.18),'#3A2A22',gloss=.8)
    lemon3(g.group(.58,.14,.36,turn=(-78,0,0)),.20,.08);lemon3(g.group(.80,.17,.18,turn=(-70,0,20)),.18,.08)
    leaf3(g.group(-.62,.10,.42,turn=(-86,0,-70)),.42,.13,'#4DAF45','#A9E27C',.05,.2);leaf3(g.group(-.60,.12,.44,turn=(-80,0,-120)),.34,.11,'#5DBB46','#B4E37C',.05,.2)
def pie3(g):
    """Whole pumpkin pie standing on y -.2."""
    g.add(lathe_pts([(.68,-.26,.05),(.92,.06,.03),(.80,.06,.03)],.04),'#C3CDD5',gloss=.7,metal=.3)
    def crimp(x,y,z):return .045*np.cos(np.arctan2(z,x)*16)
    g.add(ring(.86,.135).flat().at(y=.10).dent(crimp,.75),fade('#D98A3A','#F3BC6B','y',.0,.22),gloss=.35)
    g.add(drum(.80,.22,.05).at(y=.06),'#F2882B',gloss=.55,wrap='xz',paint=[(disc(.62).line(.02),'#E67618')])
    c=lathe_pts([(.34,.14,.08),(.30,.27,.08),(.20,.36,.08),(.05,.50,.03)],.06).dent(lambda x,y,z:.035*np.cos(np.arctan2(z,x)*6+y*9),.7)
    g.add(c,'#FFF9EE',gloss=.3)
def sandwich3(g):
    """Triangle sandwich: crumb on the long cut side towards the viewer, crust on the other two."""
    tri=poly([(-1.02,-.40),(1.02,-.40),(0,.62)],.09).soft(.01);crust=[(tri.grow(.03)-tri.grow(-.09)-half(0,-.30),'#D98F40')]
    def layer(y,t,grow,c,gloss,edge=.03,wavy=False,paint=()):
        b=slab(tri.grow(grow),t,edge).flat()
        if wavy:b=b.warp(lambda x,y,z:(x,y+.035*np.sin(x*13)*np.sin(z*13+1),z),.8)
        g.add(b.at(y=y),c,gloss=gloss,wrap='xz',paint=paint)
    layer(-.50,.26,0,'#F6D59C',.1,.07,paint=crust);layer(-.33,.07,.05,'#7CCB4B',.35,wavy=True)
    layer(-.225,.13,.01,'#F25A4C',.5,.05);layer(-.12,.075,.03,'#FFC93A',.4);layer(-.03,.11,.02,'#FF9E9A',.35,.045)
    layer(.065,.07,.06,'#8FD763',.35,wavy=True);layer(.235,.26,0,'#F6D59C',.1,.07,paint=crust)
def sauce3(g):
    y=-.31
    jar3(g,'#CF452A','#FF6B5B','#FFF7EA',marks=[(fishmark2(.50).at(-.07,y),'#F0483E'),(rect(9,.055).at(0,y+.29),'#FFC53D'),(rect(9,.055).at(0,y-.29),'#FFC53D')],glass='#F7CDBD')
    for a,y in ((-34,.10),(-10,.15),(16,.09),(42,.15)):
        t=math.radians(a);g.add(ball(.055).at(.545*math.sin(t),y,.545*math.cos(t)),'#FFB74A',gloss=.6)
def clam3(g):
    """Open shell with a pearl."""
    rib=lambda x,y,z:.030*np.cos(np.arctan2(x,y+.8)*13)*_step(.25,.8,_len(x,y+.8))
    o=curve([(-.24,-.62),(-.70,-.28),(-.98,.16),(-.86,.60),(-.48,.88),(0,.98),(.48,.88),(.86,.60),(.98,.16),(.70,-.28),(.24,-.62)]).soft(.02)
    b=g.group(0,.10,-.42,turn=(-14,0,0))
    b.add(puff(o,.30).dent(rib,.75),'#8D7BE8',gloss=.5);b.add(puff(o.grow(-.09),.16).at(z=.20).dent(rib,.75),'#FFD9E6',gloss=.6)
    f=g.group(0,-.52,.02)
    f.add(lathe_pts([(.40,-.34,.12),(.80,-.16,.16),(1.0,.12,.03),(.92,.13,.03),(.72,-.04,.12),(.30,-.16,.05)],.03).stretch(1,1,.86).dent(lambda x,y,z:.030*np.cos(np.arctan2(x,z)*13)*_step(.35,.8,_len(x,z)),.72),'#8D7BE8',gloss=.5)
    f.add(egg(.80,.12,.68).at(y=-.02),'#FFD0E0',gloss=.6)
    g.add(ball(.36).at(0,-.20,.14),'#FFF6F0',gloss=.95)
def honey3(g):
    y=-.42;hexa=ngon(6,.225,.03)
    jar3(g,fade('#F5880C','#FFB020','y',-.9,.2),'#FFC53D',WHITE,r=.68,h=1.16,band=(.24,.76),marks=[(hexa.at(0,y),'#FFB72E'),(hexa.grow(-.07).at(-.42,y),'#FFDC7A'),(hexa.grow(-.07).at(.42,y),'#FFDC7A')],glass='#FFE2A0')
def tag3(g,c=YELLOW):
    """Price tag hanging from the origin."""
    g.add(pipe([(0,0,0),(-.04,-.14,.02),(.02,-.26,.03)],.016),WHITE,gloss=.3)
    g.add(slab((poly([(-.17,-.36),(0,-.20),(.17,-.36),(.17,-.76),(-.17,-.76)],.05)-disc(.035).at(0,-.32)).soft(.006),.05,.02).at(z=.03),c,gloss=.4);g.add(slab(yuan2(.24),.03,.01).at(0,-.56,.065),'#7A5410',gloss=.3)
def slice3(g,layers,r=1.5,a=21,crust=None):
    """Wedge of cake pointing at the viewer: layers are (height, colour, gloss) from the bottom."""
    P=[(0,.72)]+[(r*math.sin(math.radians(t)),.72-r*math.cos(math.radians(t))) for t in np.linspace(-a,a,9)]
    w=poly([(x,y,.05) for x,y in P],.05).soft(.008).flop();y=-.55
    for h,c,gl in layers:g.add(slab(w,h,min(.035,h*.3)).flat().at(y=y+h/2),c,gloss=gl);y+=h
    return y
def dipper3(g):
    g.add(rod((0,0),(0,1.0),.045,.055),'#D9A05F',gloss=.35);
    for i in range(5):g.add(egg(.17-.02*abs(i-2),.045,.17-.02*abs(i-2)).at(y=-.02-.085*i),'#C98A45',gloss=.4)
def cup_lid3(g,y,r,c):
    g.add(lathe_pts([(r+.02,y,.02),(r+.03,y+.10,.03),(r-.04,y+.12,.02),(r-.09,y+.24,.05),(.1,y+.25,.02)],.03),c,gloss=.5)
def noodles3(g,r=.6,c='#FFD98A'):
    """A nest of noodles filling a bowl of radius r at y 0."""
    def f(x,y,z):
        d=None
        for (cx,cz,k) in ((-.18,.10,1.),(.22,-.06,1.1),(.02,.30,.9)):
            q=_len(x-cx*r/.6,z-cz*r/.6);e=np.sqrt((np.abs(q-np.round(q/.085)*.085))**2+(y-.02*np.cos(q*9+k*3)-.05*k*np.exp(-q*q*6))**2)-.042
            d=e if d is None else np.minimum(d,e)
        return np.maximum(d*.8,_len(x,z)-r)
    g.add(Solid(f)|egg(r,.06,r).at(y=-.03),c,gloss=.45)
def croissant3(g):
    """Croissant in the picture plane, horns down, about 2 wide."""
    n=9
    for i in range(n):
        t=(i-(n-1)/2)/((n-1)/2);a=t*84;k=1-.66*abs(t)**1.35
        x,y=.70*math.sin(math.radians(a)),.62*math.cos(math.radians(a))-.42
        g.add(egg(.155,.40*k+.03,.36*k+.03).turn(z=-a*.86).at(x,y,.10*(1-abs(t))-.02*abs(i-4)),fade('#C96F26','#F5B560','y',y-.38*k,y+.34*k),gloss=.6)
def swirl2(r=.18,w=.045,turns=2.2):
    """A spiral, for fish-cake slices and labels."""
    p=r/turns
    def f(x,y):
        q=_len(x,y);a=np.arctan2(y,x)/(2*pi);k=np.round(q/p-a);return np.maximum(np.abs(q-(k+a)*p)-w/2,q-r)
    return Flat(f,(-r,-r,r,r))
def plate3(g,r=1.0,c=WHITE,rim='#4FA9F5'):
    """Round plate lying on y 0."""
    g.add(lathe_pts([(r*.52,-.12,.02),(r*.80,-.06,.05),(r,.08,.02),(r*.96,.10,.02),(r*.76,0,.05)],.02),c,gloss=.6,wrap='xz',paint=[(disc(r*.87).line(.035),rim)])
def bowl3(g,c,r=.98,h=.74,inside='#FFF9F0'):
    """Deep bowl standing on y 0, open top at y h."""
    P=lathe(curve([(-r,h),(-r*.93,h*.52),(-r*.62,h*.12),(-r*.42,0),(r*.42,0),(r*.62,h*.12),(r*.93,h*.52),(r,h),(r*.5,h+.0),(-r*.5,h+.0)]).soft(.01))
    I=lathe(curve([(-r*.92,h*1.25),(-r*.86,h*.56),(-r*.54,h*.20),(r*.54,h*.20),(r*.86,h*.56),(r*.92,h*1.25)]).soft(.01))
    g.add(P.carve(I,.03),c,gloss=.65,paint=[(I.grow(.025),inside)])
def shrimp3(g,c='#FF8A5C'):
    n=8
    for i in range(n):
        t=i/(n-1);a=math.radians(205-225*t);k=.205-.10*t
        g.add(egg(k*1.12,k,k).turn(z=math.degrees(a)+90).at(.33*math.cos(a),.33*math.sin(a),0),[c,'#FFA583'][i%2],gloss=.6)
    a=math.radians(-24);g.add(puff(curve([(0,0),(.16,.20,1),(.12,.02),(.24,-.08,1),(.04,-.09)]),.04).turn(z=-70).at(.33*math.cos(a),.33*math.sin(a)),'#F2603C',gloss=.5)
def skewer3(g,items,x0=-1.18,x1=1.22):
    """Stick along x with pieces on it: items are (solid, colour, gloss)."""
    g.add(rod((x0,0),(x1,0),.038,.030),'#E3B877',gloss=.3)
    for b,c,gl in items:g.add(b,c,gloss=gl)
def strawberry3(g):
    """Strawberry, point up, radius about 1."""
    p=[(0,1.15),(.40,.92),(.78,.36),(.86,-.14),(.60,-.56),(0,-.66)]
    seed=Solid(lambda x,y,z:np.maximum(.88-np.cos(np.arctan2(x,z)*7+np.round(y/.30)*pi),np.abs(y/.30-np.round(y/.30))-.16))
    g.add(lathe(curve(p+[(-x,y) for x,y in p[-2:0:-1]])),'#F0423E',gloss=.8,paint=[(seed,'#FFD98A')])
    for i in range(5):leaf3(g.group(0,-.60,0,turn=(100,i*72,0)),.80,.24,'#4DAF45','#8FD763',.08,.3)
def sand3(g,r=.8,k=.7):
    g.add(egg(r,.30,r*k).meet(above(-.06),.05).dent(lambda x,y,z:.010*np.sin(x*14+z*5)*np.sin(z*15+1),.85),'#F7DFAE',gloss=.08)
def drumstick3(g):
    """Fried drumstick, bone pointing up."""
    g.add(rod((0,.30),(0,.86),.085)|ball(.115).at(-.06,.90)|ball(.115).at(.07,.88),'#FFF3E0',gloss=.4)
    g.add(egg(.36,.50,.34).at(y=-.10).blend(egg(.17,.24,.17).at(y=.34),.16).dent(lambda x,y,z:.026*np.sin(x*21+1)*np.sin(y*19)*np.sin(z*20+2)+.010*np.sin(x*41)*np.sin(y*43+1),.68),fade('#C26A22','#F0A03E','y',-.6,.45),gloss=.45)
def ebike3(g,c='#FFC02E'):
    """Shared e-bike facing left, wheels on y -.86."""
    d='#4A5F70'
    for x in (-.70,.66):
        g.add(ring(.36,.062).at(x,-.44),TYRE,gloss=.4);g.add(coin3(.085,.16,.04).at(x,-.44),'#C3D2DC',gloss=.6)
        g.add(rod((-.32,0),(.32,0),.014).spin(4).at(x,-.44),'#B9C7D0',gloss=.4)
    g.add(bow(.46,.045,40,150).at(.66,-.44)|bow(.46,.045,30,140).at(-.70,-.44),c,gloss=.5)
    g.add(pipe([(-.46,.42,0),(-.30,-.10,0),(.06,-.40,0)],.085)|rod((.06,-.40),(.34,.24),.07)|rod((.06,-.44),(.66,-.44),.055)|rod((.30,.10),(.66,-.44),.05),c,gloss=.55)
    g.add(slab(rect(.20,.46,.07),.17,.06).turn(z=-24).at(.24,-.02,.0),d,gloss=.4)
    g.add(rod((-.46,.42),(-.52,.64),.05)|rod((-.46,.42),(-.70,-.44),.055)|rod((-.50,.44),(-.76,.40),.035),'#C3D2DC',gloss=.6,metal=.2)
    g.add(rod((-.50,.66,-.34),(-.50,.66,.34),.045),d,gloss=.5);g.add(rod((-.46,.66,.22),(-.42,.65,.40),.062).symz(),TYRE,gloss=.4)
    g.add(rod((.34,.24),(.38,.44),.05),'#C3D2DC',gloss=.6);g.add(egg(.24,.085,.15).at(.42,.48),TYRE,gloss=.4)
    g.add((cup3(.20,.27,.34,.04)-cup3(.16,.23,.5,.03).at(y=.06)).at(-.80,.26),d,gloss=.4,wrap=.26,paint=[(stripes(.10,.4),'#7F95A5')])
    g.add(egg(.045,.06,.06).at(-1.03,.38),'#FFE28C',gloss=.8,glow=.6)
    g.add(coin3(.11,.12,.04).at(.06,-.42,.06),d,gloss=.5);g.add(rod((.06,-.42,.12),(-.10,-.58,.12),.035),'#C3D2DC',gloss=.5);g.add(box(.16,.05,.14,.02).at(-.12,-.60,.18),TYRE,gloss=.3)
def whistle3(g,c=CORAL):
    g.add(coin3(.46,.52,.09).at(.0,-.02)-coin3(.14,2,.02).at(.0,-.02),c,gloss=.6)
    g.add(box(.86,.30,.42,.08).at(-.50,.28),c,gloss=.6);g.add(box(.16,.12,.30,.03).at(-.34,.42),shade(c,.62),gloss=.2)
    g.add(ball(.13).at(.02,-.04),'#FFE28C',gloss=.6);g.add(ring(.13,.035).turn(y=0).at(.52,.22),'#C3D2DC',gloss=.7,metal=.3)
def sack3(g,front,side,r=.07):
    """A bag cut from its front and side outlines."""
    return slab(front,3,.02).meet(slab(side,3,.02).turn(y=90),r)
# ---------------------------------------------------------------- 6. Icons.png
@icon
def sun(s):
    s.add(ball(.62),YELLOW,gloss=.5)
    s.add(rod((.86,0),(1.03,0),.125).spin(8,22.5),'#FF9F2E',gloss=.45)
@icon
def cloud(s):
    g=s.group(.34,.24,-.42);g.add(cloud3(.86),'#8FC3F5',gloss=.25)
    s.add(cloud3(1.),WHITE,gloss=.25)
@icon
def rain(s):
    s.add(cloud3(1.).at(y=.30),'#A9BFD6',gloss=.25)
    for x,y in ((-.44,-.44),(.04,-.60),(.52,-.44)):s.add(drop3(.42).turn(z=-14).at(x,y),BLUE,gloss=.8)
@icon
def heatwave(s):
    g=s.group(-.22,.16,-.2,scale=.98);g.add(ball(.60),'#FFA02E',gloss=.5)
    g.add(rod((.85,0),(1.00,0),.125).spin(8,0),'#FF6B3D',gloss=.45)
    t=s.group(.56,-.20,.46,turn=(0,0,-8),scale=1.16)
    t.add(rod((0,-.44),(0,.66),.20).blend(ball(.33).at(y=-.56),.10),'#D3E6F4',gloss=.6)
    t.add(rod((0,-.40,.10),(0,.62,.10),.135),WHITE,gloss=.4)
    t.add(ball(.255).at(0,-.56,.12)|rod((0,-.50,.16),(0,.34,.16),.095),'#F0433A',gloss=.8)
@icon
def typhoon(s):
    s.view(yaw=-10,pitch=16)
    def arm(r0,r1,w,a0=22,span=205):
        P=[]
        for e in (1,-1):
            for i in range(25):
                t=i/24 if e>0 else 1-i/24;a=math.radians(a0+span*t);r=r0+(r1-r0)*t**.85+e*w*min(1,t*1.6)**.7;P.append((r*math.cos(a),r*math.sin(a)))
        return _polygon(P).soft(.02)
    a=arm(1.03,.40,.19);b=arm(.86,.34,.10,30,200)
    s.add(slab(((a|a.turn(180)).blend(disc(.64),.10)-disc(.22)).soft(.014),.30,.10,.05),'#2F7DF0',gloss=.6)
    s.add(slab(((b|b.turn(180)).blend(disc(.47),.10)-disc(.24)).soft(.014),.16,.07,.03).at(z=.15),'#7CC4FF',gloss=.6)
@icon
def coin(s):
    s.view(yaw=-24,pitch=8)
    yuan_coin(s)
@icon
def heart(s):s.add(puff(heart2(.95),.50),'#FF5C62',gloss=.7)
@icon
def friends(s):
    bust(s.group(.44,.12,-.40,scale=.94),'#FF8A5B',hair='#6B4430',long=True)
    bust(s.group(-.30,-.06,.30),TEAL)
@icon
def gold_star(s):s.add(puff(star(5,1.,.54,.17).soft(.03),.36),YELLOW,gloss=.65)
@icon
def tools(s):
    g=s.group(0,0,-.10,turn=(0,0,40))
    w=(rect(.30,1.3,.15)|disc(.36).at(0,.74)|disc(.27).at(0,-.74)).soft(.03)-(rect(.27,.5,.05).at(0,1.02)|disc(.135).at(0,.80)|ngon(6,.135,.03).at(0,-.74))
    g.add(slab(w,.24,.08),'#8FA9BC',gloss=.65,metal=.25)
    g=s.group(0,0,.17,turn=(0,0,-40))
    g.add(rod((0,.1),(0,-.86),.075),'#C3D2DC',gloss=.7,metal=.3)
    g.add(slab(poly([(-.12,-.80),(.12,-.80),(.10,-1.10),(-.10,-1.10)],.03),.10,.03),'#C3D2DC',gloss=.7,metal=.3)
    g.add(lathe_pts([(.15,.08),(.21,.18),(.15,.30),(.23,.46),(.24,.86),(.17,1.06)],.07),CORAL,gloss=.6)
    g.add(lathe_pts([(.19,.50),(.262,.52),(.262,.62),(.19,.64)],.02),YELLOW,gloss=.6)
@icon
def cart(s):
    s.view(yaw=-24,pitch=14)
    o=poly([(-.62,.40),(.86,.40),(.66,-.26),(-.40,-.26)],.10);i=poly([(-.54,.90),(.79,.90),(.60,-.18),(-.33,-.18)],.06)
    s.add((slab(o,.94,.05)-slab(i,.80,.03)),TEAL,gloss=.5,paint=[((stripes(.27,.18,offset=.02)|stripes(.24,.17,90,.04))&poly([(-.50,.28),(.74,.28),(.58,-.16),(-.32,-.16)],.05),shade(TEAL,.80))])
    s.add(slab(poly([(-.50,.26),(.76,.26),(.60,-.18),(-.32,-.18)],.05),.76,.02),shade(TEAL,.62),gloss=.1)
    s.add(pipe([(-.44,.30,0),(-.72,.66,0),(-.98,.70,0)],.05).symz().warp(lambda x,y,z:(x,y,z-.40),1.),SLATE,gloss=.6)
    s.add(rod((-.99,.70,-.44),(-.99,.70,.44),.095),CORAL,gloss=.6)
    s.add(pipe([(-.36,-.20,0),(-.30,-.50,0),(.62,-.50,0)],.05,smooth=False).warp(lambda x,y,z:(x,y,np.abs(z)-.36),1.),SLATE,gloss=.6)
    for x in (-.24,.54):
        s.add(coin3(.17,.15,.05).warp(lambda a,b,c,x=x:(a-x,b+.68,np.abs(c)-.36),1.),TYRE,gloss=.5)
        s.add(coin3(.07,.18,.03).warp(lambda a,b,c,x=x:(a-x,b+.68,np.abs(c)-.36),1.),'#DDE7ED',gloss=.6)
@icon
def backpack(s):
    s.view(yaw=-20,pitch=8)
    body=curve([(-.60,-.86),(-.66,-.20),(-.54,.52),(0,.88),(.54,.52),(.66,-.20),(.60,-.86),(.40,-.95),(-.40,-.95)])
    s.add(bow(.17,.055,-10,190).at(0,.86,-.06),NAVY,gloss=.4)
    s.add(slab(body,.66,.20,.05),'#4A95FF',gloss=.35)
    s.add(slab(rect(.98,.72,.20),.26,.11,.03).at(0,-.52,.36),'#2F6FE0',gloss=.35)
    s.add(slab(rect(.86,.36,.16),.20,.08,.02).at(0,.30,.33),'#2F6FE0',gloss=.35)
    s.add(slab(rect(.78,.065,.03),.06,.025).at(0,-.33,.50),YELLOW,gloss=.6)
    s.add(slab(rect(.10,.26,.05),.07,.03).at(.25,-.44,.53),'#FFE28A',gloss=.6)
    s.add(slab(rect(.64,.055,.025),.05,.02).at(0,.40,.44),YELLOW,gloss=.6)
    s.add(slab(rect(.20,.80,.10),.40,.09).at(.66,-.45,.02).sym(),'#2F6FE0',gloss=.35)
@icon
def checklist(s):
    s.view(yaw=-16,pitch=8,roll=4)
    s.add(slab(rect(1.42,1.80,.20),.16,.06),'#FF9447',gloss=.4)
    s.add(slab(rect(1.18,1.50,.10),.05,.02).at(0,-.06,.10),WHITE,gloss=.2)
    s.add(slab(rect(.62,.24,.10),.16,.06).at(0,.80,.13)|slab(disc(.15),.12,.05).at(0,.94,.10),SLATE,gloss=.6,metal=.2)
    for i in range(3):
        y=.36-.42*i
        s.add(slab(rect(.27,.27,.08),.06,.025).at(-.34,y,.14),[GREEN,GREEN,'#D5DFE6'][i],gloss=.4)
        if i<2:s.add(slab(tick2(.24,.24),.05,.02).at(-.34,y,.18),WHITE,gloss=.4)
        s.add(slab(rect(.56 if i%2==0 else .44,.10,.05),.04,.018).at(.14-.06*(i%2),y,.135),'#AFC0CC',gloss=.2)
@icon
def fold_map(s):
    s.view(yaw=-14,pitch=30)
    zig=lambda x:.30*np.abs((x/1.24-np.floor(x/1.24+.5))*2)*.62
    sheet=slab(rect(1.86,1.34,.06),.07,.03).warp(lambda x,y,z:(x,y,z-zig(x+.31)),.85)
    river=stroke([(-1.1,.44),(-.60,.20),(-.20,.24),(.10,-.10),(.40,-.62),(.44,-.9)],.30,True);road=stroke([(-.95,-.42),(-.35,-.30),(.05,.30),(.50,.42),(1.0,.18)],.10,True)
    s.add(sheet,'#A5DB7C',gloss=.15,paint=[(river,'#6EC3F2'),(road,'#FFF4D8'),(rect(.34,.26,.05).at(.62,-.12),'#FFD979'),(rect(.26,.24,.05).at(-.62,-.06),'#C8EBA6'),((stripes(1.24,.016,0,-.31)|stripes(1.24,.016,0,.31)),'#8CC56A')])
    pin3(s.group(.02,.16,.30,turn=(-30,0,0),scale=.62))
@icon
def wallet(s):
    s.view(yaw=-22,pitch=16)
    for x,a,c in ((.12,-7,'#FF8D8D'),(-.10,4,'#FF6F73')):
        s.add(slab(rect(1.18,.86,.07),.05,.02).turn(z=a).at(x,.44,-.02-.07*(a>0)+.05),c,gloss=.25,paint=[(rect(1.0,.68,.05).line(.035).turn(a).at(x,.44),'#FFD9D6'),(disc(.17).at(x,.52),'#FFD9D6')])
    s.add(box(1.72,1.14,.44,.15).at(0,-.18),'#2C6E8F',gloss=.4)
    s.add(slab(rect(1.60,1.0,.13).line(.022),.03,.012).at(0,-.18,.215),'#5AA3C2',gloss=.3)
    s.add(slab(rect(.74,.42,.19),.18,.07).at(.60,-.16,.24),'#235872',gloss=.4)
    s.add(coin3(.115,.12,.045).at(.42,-.16,.35),YELLOW,gloss=.7)
@icon
def ship(s):
    s.view(yaw=-28,pitch=13)
    side=poly([(-.98,.02,.04),(1.12,.10,.03),(.86,-.46,.10),(-.86,-.46,.12)]);plan=curve([(-1.0,.27,1),(.45,.27),(1.12,0,1),(.45,-.27),(-1.0,-.27,1)])
    hull=slab(side,1.2,.02).meet(slab(plan,2.4,.02).flat(),.04)
    s.add(hull,'#2E67C8',gloss=.5,paint=[(half(0,-.26),'#F2574B'),(rect(4,.055).at(0,-.235),WHITE)])
    s.add(box(1.46,.06,.42,.025).at(-.21,.05),'#DCE5EB',gloss=.3)
    col=[CORAL,YELLOW,TEAL,BLUE,'#FF9A3D','#F6FAFC',CORAL,TEAL]
    for i in range(4):
        for j in range(2 if i<3 else 1):
            s.add(box(.29,.235,.42,.03).at(-.30+.315*i,.20+.245*j),col[(i*2+j*3)%8],gloss=.35,paint=[(stripes(.058,.32),shade(col[(i*2+j*3)%8],.88))])
    s.add(box(.36,.70,.42,.05).at(-.73,.42),WHITE,gloss=.35,paint=[(rect(.7,.13,.02).at(-.73,.58),'#3E8FD0')])
    s.add(box(.40,.05,.46,.02).at(-.73,.79),CORAL,gloss=.4)
    s.add(drum(.085,.26,.03).at(-.80,.93),CORAL,gloss=.5)
@icon
def gear(s):
    s.view(yaw=-20,pitch=10)
    t=poly([(.55,-.20),(.92,-.145),(.92,.145),(.55,.20)],.05)
    s.add(slab((disc(.70)|t.spin(8,22.5)).soft(.022)-disc(.34),.40,.10),'#7F9BB3',gloss=.6,metal=.12)
    s.add(slab(disc(.42)-disc(.24),.48,.07),'#4FC3E8',gloss=.6)
@icon
def envelope(s):
    s.view(yaw=-18,pitch=10,roll=-3)
    s.add(box(1.78,1.24,.24,.11),'#4E9BFF',gloss=.45)
    s.add(slab(poly([(-.80,-.54),(.80,-.54),(.10,.10),(-.10,.10)],.10),.05,.02).at(z=.115),'#6FB3FF',gloss=.45)
    s.add(slab(poly([(-.86,.60),(.86,.60),(0,-.20)],.15),.09,.035).turn(x=3).at(0,.0,.15),'#A9D4FF',gloss=.45)
    s.add(coin3(.20,.13,.05).at(0,-.02,.20),CORAL,gloss=.6);s.add(slab(heart2(.105),.05,.02).at(0,-.02,.28),WHITE,gloss=.4)
@icon
def pan(s):
    s.view(pitch=58)
    g=s.group(-.12,0,-.1,turn=(0,-52,0))
    o=lathe_pts([(.70,0),(.92,.24)],.04)-lathe_pts([(.64,.06),(.86,.60)],.05)
    g.add(o,'#4B6172',gloss=.6);g.add(drum(.70,.05,.02).at(y=.055),'#33454F',gloss=.4)
    g.add(rod((.90,.15,0),(1.08,.20,0),.08),'#A9BCC9',gloss=.7,metal=.3);g.add(rod((1.12,.21,0),(1.52,.28,0),.13,.15),CORAL,gloss=.5)
    e=s.group(-.12,.10,-.1)
    e.add(slab(curve([(-.54,.02),(-.36,.40),(.02,.36),(.34,.48),(.54,.10),(.36,-.24),(.10,-.52),(-.22,-.38),(-.50,-.32)]),.09,.04,.02).flat(),WHITE,gloss=.5)
    e.add(egg(.23,.16,.23).at(-.02,.05,-.04),'#FFB020',gloss=.8)
@icon
def tree(s):
    s.view(yaw=-10,pitch=6)
    s.add(lathe_pts([(.17,-1.02),(.12,-.70),(.10,-.10)],.04)|rod((0,-.52,0),(.26,-.20,.06),.055),BROWN,gloss=.2)
    f=ball(.52).at(0,.38,0)
    for x,y,z,r in ((-.44,.10,.10,.40),(.42,.12,.02,.42),(.02,-.02,.30,.36),(.27,.56,-.02,.34),(-.29,.52,.10,.33),(.0,.76,.02,.34)):f=f.blend(ball(r).at(x,y,z),.10)
    s.add(f,fade('#3FA352','#8FD254','y',-.2,.95),gloss=.25)
@icon
def leaf(s):
    s.view(yaw=14,pitch=-6,roll=-38)
    g=s.group(0,-.80,0)
    g.add(pipe([(0,-.34,0),(.02,-.10,.02),(0,.10,.04)],.055),'#8ACB4A',gloss=.4)
    veins=None
    for h in (.42,.78,1.12):
        v=stroke([(0,h),(.16,h+.14),(.40-.10*(h>1),h+.27)],.035,True).sym();veins=v if veins is None else veins|v
    bend=lambda x,y,z:(x,y,z-.22*(y/1.86)*(1-y/1.86)*1.86+.077*np.abs(x))
    g.add(puff(leaf2(1.86,.60),.17).warp(bend,.86),LEAF,gloss=.55,paint=[(veins,'#8FD763')])
    g.add(pipe([(0,.04,.09),(0,.84,.16),(0,1.60,.09)],.050,r1=.022).warp(bend,.86),'#B9E880',gloss=.3)
@icon
def wheat_ears(s):
    ear3(s.group(.02,-1.0,-.10,turn=(0,-10,-16)),5)
    ear3(s.group(-.02,-1.0,.12,turn=(0,14,17),scale=.94),5)
    leaf3(s.group(.0,-.86,.22,turn=(-8,0,52),scale=.62),1.1,.17,'#9CC94A','#CFE88A',.06,.4)
    leaf3(s.group(.0,-.86,.10,turn=(-8,0,-58),scale=.56),1.1,.17,'#9CC94A','#CFE88A',.06,.4)
@icon
def fish(s):
    s.view(yaw=12,pitch=4,roll=-6);fish3(s)
@icon
def carton(s):
    s.view(yaw=-32,pitch=28)
    s.add(box(1.24,.94,1.10,.04).at(y=-.22)-box(1.12,.96,.98,.02).at(y=-.10),'#DDA362',gloss=.12,paint=[(poly([(.30,-.10),(.44,-.26),(.35,-.26),(.35,-.46),(.25,-.46),(.25,-.26),(.16,-.26)],.02),'#A86F38')])
    s.add(box(1.10,.04,.96,.01).at(y=-.46),'#A9713C',gloss=0.)
    f=slab(rect(1.18,.42,.05).at(0,.20),.05,.02)
    s.add(f.turn(x=52).at(0,.235,.53),'#EDBE84',gloss=.12);s.add(f.turn(x=-38).at(0,.235,-.53),'#E8B577',gloss=.12)
    q=slab(rect(1.04,.42,.05).at(0,.20),.05,.02)
    s.add(q.turn(x=48,y=90).at(.60,.235,0),'#E3AD6D',gloss=.12);s.add(q.turn(x=42,y=-90).at(-.60,.235,0),'#F2C68E',gloss=.12)
@icon
def seedling(s):
    s.view(pitch=10)
    s.add(egg(.82,.42,.62).at(y=-.80).meet(above(-.92),.06).dent(lambda x,y,z:.014*np.sin(x*15+z*4)*np.sin(z*13+1)*np.sin(y*14),.8),SOIL,gloss=.1)
    s.add(pipe([(0,-.60,.10),(.03,-.24,.10),(0,.10,.08)],.075,r1=.06),'#7CC24A',gloss=.4)
    leaf3(s.group(.0,.02,.10,turn=(-10,-14,52)),1.06,.36,'#5DBB46','#C4EE8E',.13,.5)
    leaf3(s.group(.0,.06,.08,turn=(-6,14,-36)),1.20,.40,'#7CCB4B','#D2F39B',.13,.5)
@icon
def crane(s):
    s.view(yaw=-24,pitch=8)
    y='#FFC021'
    s.add(girder(.34,1.62,.34,.075).at(-.34,-.20,0),y,gloss=.45)
    s.add(box(.74,.14,.62,.05).at(-.34,-1.04),SLATE,gloss=.4)
    s.add(girder(.24,1.42,.32,.065).turn(z=90).at(.58,.68,0),y,gloss=.45);s.add(girder(.24,.56,.30,.065).turn(z=90).at(-.76,.68,0),y,gloss=.45)
    s.add(box(.30,.34,.40,.05).at(-.92,.60),'#5C7384',gloss=.4)
    s.add(box(.36,.36,.40,.07).at(-.32,.70),WHITE,gloss=.4,paint=[(rect(.24,.17,.04).at(-.30,.72),'#4AA8E8')])
    s.add(lathe_pts([(.13,.86),(.035,1.12)],.03).at(-.34,0,0),y,gloss=.45)
    s.add(rod((-.34,1.10),(1.02,.78),.022)|rod((-.34,1.10),(-.95,.78),.022),SLATE,gloss=.3)
    s.add(box(.17,.10,.26,.03).at(.86,.54),SLATE,gloss=.4);s.add(rod((.86,.50),(.86,.08),.022),SLATE,gloss=.3)
    s.add(box(.50,.32,.36,.04).at(.86,-.12),CORAL,gloss=.4,paint=[(stripes(.10,.28),shade(CORAL,.86))])
@icon
def house(s):
    s.view(yaw=-34,pitch=18)
    s.add(slab(rect(1.96,1.50,.22),.12,.05).flat().at(0,-.72),'#9BD35E',gloss=.15)
    s.add(slab(rect(.34,.40,.02),.13,.01).flat().at(.44,-.715,.60),'#E4ECF1',gloss=.2)
    s.add(box(1.56,.66,1.06,.05).at(0,-.34,-.06),WHITE,gloss=.2)
    s.add(slab(rect(.80,.42,.04),.05,.015).at(-.27,-.34,.475),'#58B4F0',gloss=.9,paint=[(rect(.04,1).at(-.27,-.34),WHITE)])
    s.add(slab(rect(.32,.56,.04),.07,.02).at(.46,-.40,.475),TEAL,gloss=.4);s.add(ball(.035).at(.56,-.40,.53),YELLOW,gloss=.7)
    s.add(box(1.70,.11,1.20,.04).at(0,.03,-.04),'#5C7384',gloss=.3)
    s.add(box(1.02,.56,.86,.05).at(-.20,.34,-.10),CORAL,gloss=.25)
    s.add(slab(rect(.62,.32,.04),.05,.015).at(-.20,.35,.335),'#7CC9F5',gloss=.9,paint=[(rect(.04,1).at(-.20,.35),WHITE)])
    s.add(box(1.16,.11,1.0,.04).at(-.20,.66,-.09),'#5C7384',gloss=.3)
    s.add(ball(.17).at(.56,.21,.14).blend(ball(.12).at(.42,.18,.26),.05),'#5DBB46',gloss=.2)
    s.add(ball(.18).at(-.82,-.54,.50).blend(ball(.13).at(-.66,-.58,.58),.05),'#4DAF52',gloss=.2)
@icon
def person(s):bust(s,TEAL)
@icon
def camera(s):
    s.view(yaw=-20,pitch=12)
    s.add(box(.62,.28,.36,.09).at(-.02,.50),'#EEF3F6',gloss=.4)
    s.add(drum(.13,.14,.04).at(.56,.52),CORAL,gloss=.6);s.add(drum(.10,.08,.03).at(-.60,.50),'#8FA6B6',gloss=.6)
    s.add(box(1.72,1.10,.52,.18).at(0,-.08),'#3F5B70',gloss=.4,paint=[(half(0,.14).flop().at(0,.28),'#EEF3F6')])
    s.add(coin3(.50,.26,.07).at(0,-.12,.28),'#EEF3F6',gloss=.5);s.add(coin3(.42,.34,.06).at(0,-.12,.30),'#2C404E',gloss=.6)
    s.add(coin3(.32,.12,.05).at(0,-.12,.44),'#3F5B70',gloss=.6)
    s.add(egg(.27,.27,.10).at(0,-.12,.48),fade('#7B5CF0','#2AA8F2','y',-.40,.14),gloss=1.)
    s.add(slab(rect(.26,.14,.04),.05,.02).at(-.60,.27,.26),'#FFE9A8',gloss=.8)
    s.add(slab(disc(.055),.05,.02).at(.62,.27,.26),CORAL,gloss=.6)
@icon
def locate(s):
    s.view(yaw=-8,pitch=14,roll=-42)
    a=poly([(0,1.02),(.76,-.76),(0,-.40),(-.76,-.76)],.13)
    s.add(slab(a,.30,.10,.05),'#3D8BFF',gloss=.55,paint=[(rect(2,3).at(1,0),'#2569E0')])
@icon
def moon(s):
    c=(disc(.92)-disc(.76).at(.42,.26)).soft(.035)
    s.add(puff(c,.34),'#FFCB45',gloss=.5)
    s.add(puff(star(5,.28,.155,.05).soft(.012),.10).turn(z=10).at(.40,.42,.1),'#FFB52E',gloss=.5)
    s.add(puff(star(5,.18,.10,.03).soft(.01),.07).turn(z=-12).at(.72,-.02,.1),'#FFB52E',gloss=.5)
@icon
def helmet(s):
    s.view(yaw=-34,pitch=16)
    y='#FFC021'
    d=egg(.80,.74,.92).at(y=-.30).meet(above(-.30),.04)
    s.add(d,y,gloss=.65)
    s.add(slab(curve([(0,1.32),(.52,1.10),(.86,.42),(.88,-.30),(.60,-.84),(0,-1.02),(-.60,-.84),(-.88,-.30),(-.86,.42),(-.52,1.10)]).flop(),.11,.05).flat().warp(lambda x,y,z:(x,y+.10*np.maximum(z-.6,0),z),.95).at(y=-.33),y,gloss=.65)
    s.add((egg(.86,.82,.985).at(y=-.30).meet(slab(rect(.26,3,.06),3,.02),.04)&above(-.22)),'#FFD65C',gloss=.65)
    for x in (.42,):s.add((egg(.835,.785,.955).at(y=-.30).meet(slab(rect(.11,3,.04),3,.02).at(x),.03).sym()&above(-.18)),'#FFD65C',gloss=.65)
    s.add(coin3(.17,.10,.04).turn(x=-20).at(0,.06,.92),WHITE,gloss=.5)
@icon
def loaf(s):
    s.view(yaw=-24,pitch=26,roll=12)
    b=egg(1.02,.58,.60).at(y=.06).meet(above(-.36),.14);cuts=None
    for x in (-.50,-.02,.46):
        c=egg(.13,.42,.44).turn(z=-32).at(x+.10,.50-.16*x*x,.20);cuts=c if cuts is None else cuts|c
    s.add(b.dent(lambda x,y,z:-.045*(1-_step(-.02,.10,cuts.f(x,y,z))),.8),fade('#D98432','#F7BC66','y',-.4,.5),gloss=.35,paint=[(cuts.grow(.035),'#D9832F'),(cuts,'#FFEBC4')])
@icon
def phone(s):
    s.view(yaw=-24,pitch=8,roll=8);phone3(s)
@icon
def chat(s):
    s.view(yaw=-12,pitch=8)
    a=(rect(1.36,1.0,.34).at(-.24,.26)|poly([(-.72,-.02),(-.30,-.08),(-.74,-.52)],.05)).soft(.02)
    b=(rect(1.16,.82,.30).at(.40,-.36)|poly([(.62,-.62),(.92,-.52),(.90,-.98)],.05)).soft(.02)
    s.add(slab(a,.34,.12,.04).at(z=-.16),'#3D8BFF',gloss=.55)
    for i in (-1,0):s.add(ball(.095).stretch(1,1,.6).at(-.30+.34*i,.36,.05),WHITE,gloss=.4)
    s.add(ball(.095).stretch(1,1,.6).at(.04,.36,.05),WHITE,gloss=.4)
    s.add(slab(b,.34,.12,.04).at(z=.22),'#2CCB8E',gloss=.55)
    s.add(slab(rect(.66,.105,.05)|rect(.44,.105,.05).at(-.11,-.24),.08,.03).at(.38,-.25,.42),WHITE,gloss=.3)
@icon
def flame(s):
    s.view(yaw=-6)
    s.add(puff(flame2(),.42),fade('#F4432F','#FF9A2E','y',-.5,.75),gloss=.6)
    s.add(puff(flame2().scale(.62),.22).at(.03,-.34,.27),fade('#FFB02A','#FFD94F','y',-.8,.1),gloss=.5,glow=.55)
    s.add(puff(drop2(.52),.13).at(.05,-.56,.46),'#FFF3B8',gloss=.3,glow=.7)
@icon
def bell(s):
    s.view(pitch=6,roll=-12)
    s.add(ring(.14,.062).at(0,.94),'#F29A1F',gloss=.6)
    s.add(ball(.21).at(0,-.72),'#F28C1F',gloss=.7)
    p=[(0,.90),(.30,.84),(.52,.60),(.61,.22),(.68,-.14),(.88,-.44),(.90,-.60),(.76,-.70),(.3,-.72)]
    s.add(lathe(curve(p+[(-x,y) for x,y in p[:0:-1]])),YELLOW,gloss=.75,paint=[(rect(4,.085).at(0,-.30),'#FFE694')])
@icon
def calendar(s):
    s.view(yaw=-18,pitch=10)
    s.add(slab(rect(1.60,1.56,.24),.26,.08),WHITE,gloss=.25)
    s.add(slab(rect(1.60,1.56,.24)&half(0,.36).flop().at(0,.72),.32,.08),'#FF5C55',gloss=.45)
    for x in (-.40,.40):s.add(rod((x,.60,.10),(x,.92,.10),.085),SLATE,gloss=.6)
    for i in range(4):
        for j in range(3):
            on=(i,j)==(2,1);s.add(slab(rect(.25,.23,.07),.07 if on else .04,.02).at(-.51+.34*i,.12-.32*j,.14),TEAL if on else '#C5D3DD',gloss=.4)
@icon
def chart(s):
    s.view(yaw=-16,pitch=8)
    s.add(slab(rect(1.80,1.44,.22),.18,.06),WHITE,gloss=.25)
    for i,h in enumerate((.30,.46,.62,.86)):s.add(slab(rect(.26,h,.07),.10,.035).at(-.57+.38*i,-.52+h/2,.12),'#A9D3FF',gloss=.35)
    s.add(pipe([(-.66,-.10,.27),(-.26,.18,.27),(.10,.02,.27),(.56,.52,.27)],.062,smooth=False),'#0FB58F',gloss=.5)
    s.add(slab(poly([(.20,0),(-.14,.20),(-.14,-.20)],.05),.13,.05).turn(z=47).at(.63,.60,.27),'#0FB58F',gloss=.5)
@icon
def card(s):
    s.view(yaw=-22,pitch=20,roll=12)
    s.add(slab(rect(1.72,1.08,.15),.07,.03).turn(z=-13).at(.06,.16,-.20),'#FFB53D',gloss=.5)
    s.add(slab(rect(1.80,1.14,.16),.07,.03),fade('#6A6CFF','#2AA5FF','x',-.9,.9),gloss=.6)
    s.add(slab(rect(.34,.27,.07),.04,.015).at(-.58,.14,.045),'#FFD66B',gloss=.8,metal=.2,paint=[(stripes(.09,.12,90,.14),'#E0A93A')])
    for i in range(4):s.add(slab(rect(.26,.075,.035),.03,.012).at(-.60+.35*i,-.17,.04),'#DDEBFF',gloss=.3)
    s.add(slab(rect(.62,.065,.03),.03,.012).at(-.42,-.38,.04),'#B9D5FF',gloss=.3)
    for r in (.09,.19,.29):s.add(slab(bow2(r,-46,46,.055),.03,.012).at(.50,.26,.04),WHITE,gloss=.3)
@icon
def truck(s):
    s.view(yaw=30,pitch=14)
    s.add(box(1.94,.12,.62,.04).at(.02,-.42),'#3B4D5A',gloss=.3)
    s.add(box(1.22,.92,.80,.07).at(.38,.10),WHITE,gloss=.3,paint=[(rect(3,.17).at(0,-.16),TEAL)])
    cab=poly([(-.24,-.40),(-.24,.36,.05),(-.58,.36,.10),(-.84,.02,.08),(-.96,-.06,.08),(-.96,-.40)],.06)
    s.add(slab(cab,.74,.08),CORAL,gloss=.55,paint=[(poly([(-.32,.27),(-.56,.27),(-.75,.02),(-.32,.02)],.04),'#54B6F0')])
    s.add(slab(rect(.56,.31,.05),.05,.02).turn(z=0).turn(x=0,y=-90).turn(z=-37).at(-.725,.185),'#6CC4F5',gloss=.9)
    s.add(egg(.05,.075,.085).at(-.95,-.18,.24).symz(),'#FFE28C',gloss=.8);s.add(box(.10,.10,.78,.04).at(-.95,-.36),'#DDE5EB',gloss=.4)
    for x in (-.58,.64):
        for z in (.34,-.30):
            s.add(coin3(.215,.18,.06).at(x,-.46,z),TYRE,gloss=.4);s.add(coin3(.11,.20,.04).at(x,-.46,z),'#DDE7ED',gloss=.6)
@icon
def parcel(s):
    s.view(yaw=-34,pitch=25);parcel3(s)
@icon
def shop(s):
    s.view(yaw=-20,pitch=10)
    s.add(box(1.90,.10,1.0,.04).at(0,-.80,.06),'#C5D0D8',gloss=.2)
    s.add(box(1.62,1.36,.72,.06).at(0,-.10),WHITE,gloss=.2)
    s.add(box(1.70,.10,.80,.04).at(0,.60),'#5C7384',gloss=.3)
    s.add(slab(rect(.80,.62,.05),.05,.02).at(-.30,-.40,.355),'#5BB8F2',gloss=.9);s.add(slab(rect(.80,.05,.02),.09,.02).at(-.30,-.70,.36),'#DDE5EB',gloss=.3)
    s.add(slab(rect(.44,.80,.06),.07,.025).at(.46,-.36,.355),TEAL,gloss=.45,paint=[(rect(.28,.42,.05).at(.46,-.26),'#9BE3F5')])
    awning3(s.group(0,.36,.34),1.86)
    s.add(slab(rect(.98,.30,.13),.16,.06).at(0,.80,.24),YELLOW,gloss=.5);s.add(slab(rect(.56,.09,.045),.05,.02).at(0,.80,.33),WHITE,gloss=.3)
@icon
def ticket(s):
    s.view(yaw=-14,pitch=10,roll=18)
    b=(rect(1.90,1.06,.16)-disc(.17).at(-.95)-disc(.17).at(.95)).soft(.014)
    s.add(slab(b,.14,.05),'#FF6B5B',gloss=.45,paint=[(Flat(lambda x,y:np.maximum(np.abs(x-.42)-.020,np.abs(y/.17-np.round(y/.17))*.17-.045),(-1,-1,1,1)),'#FFD2CB')])
    s.add(puff(star(5,.36,.19,.06).soft(.014),.11).at(-.28,0,.09),'#FFD54F',gloss=.6)
    for i in range(3):s.add(slab(rect(.20,.085,.04),.04,.015).at(.67,.22-.22*i,.075),WHITE,gloss=.3)
@icon
def bed(s):
    s.view(yaw=-38,pitch=26)
    s.add(slab(rect(1.28,1.05,.16),.16,.06).at(0,.02,-.90),'#D99A58',gloss=.3)
    s.add(box(1.28,.26,1.86,.06).at(0,-.36,.04),'#D99A58',gloss=.3)
    s.add(box(1.18,.26,1.72,.10).at(0,-.16,.04),WHITE,gloss=.2)
    s.add(box(1.28,.26,1.12,.11).at(0,-.10,.40),'#3D8BFF',gloss=.25)
    s.add(box(1.29,.10,.26,.05).at(0,.04,-.14),'#A9CEFF',gloss=.25)
    for x in (-.29,.29):s.add(slab(rect(.52,.36,.13),.20,.095,.05).turn(x=-62).at(x,.10,-.54),WHITE,gloss=.25)
    for x in (-.54,.54):s.add(box(.12,.24,.12,.03).at(x,-.54,.86),'#B87B3F',gloss=.3)
@icon
def coffee(s):
    s.view(yaw=0,pitch=24)
    s.add(lathe_pts([(.40,-.74),(.98,-.60,.03),(.98,-.54,.03),(.40,-.66)],.03),'#F3F7F9',gloss=.6)
    cup3d(s.group(-.06,-.66,0),CORAL,'#6B3F28')
    steam3(s.group(-.06,.50,0))
@icon
def bubbletea(s):
    s.view(pitch=10,roll=-6);tea3(s,'#D7A073')
@icon
def cutlery(s):
    s.view(roll=-10)
    f=s.group(-.42,0,0)
    prong=rect(.62,.68,.19).at(0,.56)-(rect(.10,.62,.05).at(.115,.80)|rect(.10,.62,.05).at(-.115,.80))
    f.add(slab((prong|rect(.21,.60,.06).at(0,.10)).soft(.022),.15,.055),'#BACBD7',gloss=.75,metal=.3)
    f.add(slab(poly([(-.14,.04),(.14,.04),(.21,-.92),(-.21,-.92)],.12),.28,.12),TEAL,gloss=.5)
    k=s.group(.42,0,0)
    k.add(slab(curve([(-.16,.0,1),(-.16,.66),(-.02,.90,1),(.21,.62),(.25,.28),(.20,.0,1)]).soft(.015),.14,.05),'#BACBD7',gloss=.75,metal=.3)
    k.add(slab(poly([(-.15,.04),(.17,.04),(.225,-.92),(-.195,-.92)],.12),.28,.12),TEAL,gloss=.5)
@icon
def bag(s):
    s.view(yaw=-26,pitch=12)
    for z in (-.16,.24):s.add(bow(.30,.045,-8,188).stretch(1,1.15,1).at(0,.50,z),'#C9423C' if z>0 else '#A93531',gloss=.4)
    s.add(slab(poly([(-.66,.56,.04),(.66,.56,.04),(.78,-.86,.10),(-.78,-.86,.10)],.06),.72,.06).warp(lambda x,y,z:(x,y,z*(1+.10*(y-.5))),.9)-box(1.2,.30,.60,.04).at(0,.55),CORAL,gloss=.35)
    s.add(bow(.30,.050,205,335).at(0,-.02,.44).warp(lambda x,y,z:(x,y,z+.036*y),1.),WHITE,gloss=.4);s.add(ball(.055).at(.22,.12,.42).sym(),WHITE,gloss=.4)
@icon
def tissue(s):
    s.view(yaw=-46,pitch=18)
    s.add(coin3(.74,1.06,.06)-coin3(.25,2,.02),WHITE,gloss=.12,paint=[(disc(.52).line(.014)|disc(.63).line(.014)|disc(.41).line(.014),'#D5E0E8')])
    s.add(coin3(.262,1.0,.02)-coin3(.205,2,.02),'#C99A67',gloss=.1)
    s.add(box(.05,.98,1.05,.02).at(.725,-.46),WHITE,gloss=.12,paint=[(stripes(.33,.045,90,.10),'#CBD8E2')])
@icon
def wifi(s):
    s.view(yaw=-14,pitch=10)
    s.add(ball(.19).at(0,-.62),'#1F7DF2',gloss=.6)
    for r,c in ((.52,'#2F8DFA'),(.92,'#4BA5FF'),(1.32,'#74C0FF')):s.add(bow(r,.150,48,132).at(0,-.62),c,gloss=.6)
@icon
def bolt(s):
    s.view(yaw=-14,pitch=6,roll=-4)
    s.add(slab(poly([(.12,.98),(-.74,-.16),(-.17,-.16),(-.34,-.98),(.74,.26),(.17,.26),(.46,.98)],.10),.44,.13,.05),fade('#FF9F1C','#FFD23F','y',-.9,.5),gloss=.6)
@icon
def drop(s):s.add(lathe(drop2(1.62)),fade('#1F74EE','#59C3FF','y',-.8,.7),gloss=.95)
@icon
def dustbin(s):
    s.view(yaw=-10,pitch=17)
    s.add(cup3(.54,.68,1.22,.07).at(y=-.92).dent(lambda x,y,z:.020*np.cos(np.arctan2(x,z)*12)*_step(-.80,-.68,y)*(1-_step(.05,.18,y)),.85),'#9CBBD2',gloss=.45)
    s.add(drum(.78,.16,.07).at(y=.36),CORAL,gloss=.5);s.add(lathe_pts([(.68,.40),(.60,.56),(.30,.62)],.06),'#FF8272',gloss=.5)
    s.add(bow(.17,.055,0,180).at(0,.60),'#4E6B80',gloss=.5)
@icon
def clock(s):
    s.view(yaw=-18,pitch=8)
    s.add(coin3(.96,.36,.12)-coin3(.80,.3,.04).at(z=.24),'#3D8BFF',gloss=.55)
    s.add(coin3(.82,.10,.03).at(z=.06),WHITE,gloss=.3)
    s.add(slab(rect(.16,.065,.03).at(.63),.05,.02).spin(4).at(z=.12),'#8DA0AE',gloss=.2);s.add(slab(disc(.032).at(.64),.05,.02).spin(12,30).at(z=.115),'#AFC0CC',gloss=.2)
    s.add(rod((0,0,.17),(-.30,.24,.17),.068),INK,gloss=.5);s.add(rod((0,0,.20),(.26,.46,.20),.055),INK,gloss=.5)
    s.add(coin3(.10,.12,.04).at(z=.24),CORAL,gloss=.6)
@icon
def lock(s):
    s.view(yaw=-16,pitch=8)
    s.add(pipe([(-.40,-.10,0),(-.40,.52,0),(-.28,.80,0),(0,.92,0),(.28,.80,0),(.40,.52,0),(.40,-.10,0)],.125),'#9FB4C3',gloss=.75,metal=.35)
    s.add(slab(rect(1.40,1.10,.26),.56,.15,.04).at(0,-.42),'#FFBE2E',gloss=.6)
    s.add(coin3(.15,.06,.02).at(0,-.32,.32)|rod((0,-.36,.30),(0,-.62,.30),.055),'#5A4322',gloss=.4)
@icon
def done(s):
    s.view(yaw=-14,pitch=8)
    s.add(coin3(.96,.30,.12)-coin3(.80,.2,.05).at(z=.22),'#2BC177',gloss=.5,paint=[(disc(.80),'#34CD84')])
    s.add(slab(tick2(1.28,.22),.20,.08).at(z=.16),WHITE,gloss=.5)
@icon
def warning(s):
    s.view(yaw=-14,pitch=6)
    s.add(slab(ngon(3,1.24,.26),.34,.13,.03),'#FFC22E',gloss=.55)
    s.add(rod((0,.40,.24),(0,-.10,.24),.125,.095),'#3F3222',gloss=.6);s.add(ball(.125).at(0,-.36,.22),'#3F3222',gloss=.6)
@icon
def trophy(s):
    s.view(pitch=19)
    y='#FFC02B'
    s.add(bow(.30,.09,-112,112).at(.60,.46).sym(),'#F5A91F',gloss=.7)
    p=[(.62,.96),(.71,.93),(.71,.56),(.58,.18),(.30,-.08),(.14,-.24),(.13,-.38),(.26,-.52)]
    s.add(lathe(curve([(-x,y) for x,y in p[::-1]]+p)).carve(egg(.60,.55,.60).at(0,1.04,0),.03),y,gloss=.75)
    s.add(drum(.36,.14,.05).at(y=-.54),y,gloss=.7);s.add(drum(.50,.30,.06).at(y=-.78),'#4A5F70',gloss=.5)
    star3(s.group(0,.38,.68,turn=(-8,0,0)),.30,.09,'#FFF0B3')
@icon
def gift(s):
    s.view(yaw=-32,pitch=22)
    s.add(box(1.30,.94,1.20,.06).at(y=-.42),CORAL,gloss=.35,paint=[(rect(.28,9),YELLOW)]);s.add(box(1.31,.95,.27,.05).at(y=-.42),YELLOW,gloss=.4)
    s.add(box(1.46,.30,1.36,.07).at(y=.14),'#FF7F6E',gloss=.35);s.add(box(.29,.31,1.375,.07).at(y=.145),'#FFD35C',gloss=.4);s.add(box(1.475,.31,.28,.07).at(y=.145),'#FFD35C',gloss=.4)
    bow3(s.group(0,.38,.08,turn=(0,32,0)),'#FFD35C',1.05)
@icon
def redpacket(s):
    s.view(yaw=-18,pitch=8,roll=8)
    s.add(slab(rect(1.30,1.86,.16),.16,.06),'#F0443C',gloss=.4)
    s.add(slab(rect(1.30,1.86,.16)&disc(1.25).at(0,1.36),.08,.03).at(z=.075),'#FF6658',gloss=.4)
    s.add(slab(disc(1.25).at(0,1.36).line(.03)&rect(1.22,1.8,.12),.04,.012).at(z=.105),'#FFD15C',gloss=.5)
    g=s.group(0,.11,.15,scale=.34);g.add(coin3(.95,.30,.09),'#FFC93C',gloss=.6);g.add(slab(yuan2(.98),.16,.05).at(z=.17),'#C8761A',gloss=.5)
@icon
def megaphone(s):
    s.view(yaw=22,pitch=4,roll=16)
    c=lathe(poly([(-.72,.86),(-.20,-.42),(.20,-.42),(.72,.86)],.06)).carve(lathe(poly([(-.62,1.0),(-.10,-.2),(.10,-.2),(.62,1.0)],.05)),.02).turn(z=90)
    s.add(c,WHITE,gloss=.4);s.add(lathe(poly([(-.62,.62),(-.06,-.22),(.06,-.22),(.62,.62)],.03)).turn(z=90).at(.10),'#FFD9CF',gloss=.2)
    s.add((ring(.715,.075).turn(y=90)).at(-.84),CORAL,gloss=.5)
    s.add(drum(.25,.34,.07).turn(z=90).at(.52),CORAL,gloss=.5)
    s.add(slab(poly([(.10,-.22),(.38,-.22),(.46,-.80),(.18,-.80)],.09),.24,.08),SLATE,gloss=.4)
    for a in (28,0,-28):s.add(rod((-1.16,0),(-1.42,0),.062).turn(z=a),YELLOW,gloss=.5)
@icon
def person_add(s):
    bust(s,BLUE,hair='#3E2F2B')
    g=s.group(.56,-.46,.52);g.add(coin3(.40,.20,.08),'#2BC177',gloss=.5);g.add(slab(plus2(.72,.24),.14,.05).at(z=.10),WHITE,gloss=.5)
@icon
def key(s):
    s.view(yaw=-16,pitch=8,roll=-45)
    y='#FFBE2E'
    k=((disc(.52).at(0,.52)|rect(.30,1.30,.10).at(0,-.32)|rect(.46,.20,.06).at(.20,-.82)|rect(.38,.20,.06).at(.18,-.46)).soft(.018)-disc(.21).at(0,.60))
    s.add(slab(k,.30,.10),y,gloss=.7);s.add(slab(disc(.40).at(0,.52).line(.055),.345,.02),'#FFDB7D',gloss=.6)
@icon
def pin(s):
    s.view(pitch=4);pin3(s)
@icon
def move(s):
    s.view(yaw=-14,pitch=12)
    a=rect(.31,1.4,.06)|rect(1.4,.31,.06)
    for d in range(4):a=a|arrow_head(.56*math.cos(d*pi/2),.56*math.sin(d*pi/2),d*90,.43,.08)
    s.add(slab(a.soft(.014),.32,.11,.02),'#3D8BFF',gloss=.55)
@icon
def undo(s):
    s.view(yaw=-14,pitch=10)
    P=[(-.22,.50),(.0,.50)]+[(.12+.56*math.cos(math.radians(a)),-.06+.56*math.sin(math.radians(a))) for a in range(90,-91,-12)]+[(-.16,-.62)]
    s.add(slab((stroke(P,.27)|arrow_head(-.22,.50,180,.44,.08)).soft(.014),.28,.10,.02),'#FF9A2E',gloss=.55)
@icon
def dropper(s):
    s.view(roll=-42)
    s.add(lathe_pts([(.07,-.86),(.12,-.70),(.27,-.50),(.27,.20)],.05)-lathe_pts([(.03,-1.),(.07,-.66),(.21,-.48),(.21,.3)],.03),'#D8EEF7',gloss=.9,clear=.66)
    s.add(lathe_pts([(.05,-.81),(.09,-.68),(.215,-.48),(.215,-.06)],.03),'#1CC3AE',gloss=.6)
    s.add(drum(.45,.21,.07).at(y=.28),'#4A5F70',gloss=.5);s.add(drum(.32,.18,.05).at(y=.44),'#6F8798',gloss=.5)
    s.add(lathe(curve([(0,1.12),(.27,1.03),(.39,.78),(.32,.56),(.26,.42),(-.26,.42),(-.32,.56),(-.39,.78),(-.27,1.03)])),CORAL,gloss=.65)
    s.add(drop3(.44).turn(z=42).at(.20,-1.14),'#1CC3AE',gloss=.85)
@icon
def layers(s):
    s.view(yaw=45,pitch=34)
    for y,c in ((-.46,'#3D8BFF'),(-.04,'#22C3B2'),(.38,'#FFC53D')):s.add(slab(rect(1.36,1.36,.24),.16,.07,.01).flat().at(0,y),c,gloss=.45)
@icon
def rotate(s):
    s.view(yaw=-14,pitch=10)
    a=bow2(.64,82,366,.27)|arrow_head(.64*math.cos(math.radians(80)),.64*math.sin(math.radians(80)),-10,.42,.08)
    s.add(slab(a.soft(.014),.28,.10,.02),'#14B8A2',gloss=.55)
@icon
def bulldozer(s):
    s.view(yaw=28,pitch=14)
    y='#FFBE22'
    for z in (.36,-.36):
        s.add(slab(rect(1.34,.44,.22),.26,.06).at(.22,-.56,z),TYRE,gloss=.4);s.add(slab(disc(.13).at(-.24)|disc(.13).at(.66)|disc(.10).at(.21,-.03),.30,.04).at(0,-.56,z),'#C4D1DA',gloss=.5)
    s.add(slab(poly([(-.44,-.34),(.86,-.34),(.86,.10,.10),(-.30,.10,.10),(-.44,-.02,.08)],.05),.56,.09),y,gloss=.5,paint=[(stripes(.10,.40,90)&rect(.34,.24).at(-.16,-.14),shade(y,.78))])
    s.add(slab(poly([(.10,.06),(.80,.06),(.76,.76),(.20,.76)],.06),.54,.05),'#4A5F70',gloss=.4)
    s.add(slab(poly([(.20,.14),(.72,.14),(.69,.68),(.27,.68)],.05),.58,.02),'#7CCBF5',gloss=.9);s.add(box(.44,.44,.02,.01).turn(y=-90,z=0).at(.135,.40,0),'#7CCBF5',gloss=.9)
    s.add(box(.84,.10,.70,.04).at(.47,.80),y,gloss=.5)
    s.add(rod((-.16,.06,.12),(-.16,.42,.12),.055),'#4A5F70',gloss=.5)
    s.add(rod((-.86,-.46,.40),(.0,-.42,.40),.065).symz(),shade(y,.86),gloss=.4)
    s.add(slab(curve([(-.98,.10),(-.86,.12,1),(-.80,-.20),(-.82,-.50),(-.98,-.80,1),(-1.12,-.76),(-.98,-.50),(-.94,-.18)]).soft(.01),1.18,.05),'#FFCB45',gloss=.5)
@icon
def roller(s):
    s.view(yaw=-16,pitch=12,roll=-14)
    s.add(drum(.30,1.34,.07).turn(z=90).at(-.10,.62),CORAL,gloss=.45);s.add(drum(.23,1.42,.04).turn(z=90).at(-.10,.62),'#E9EFF3',gloss=.4)
    s.add(pipe([(.60,.62,0),(.86,.62,0),(.86,.10,0),(.0,.02,0),(.0,-.26,0)],.055,smooth=False),'#9FB4C3',gloss=.7,metal=.3)
    s.add(lathe_pts([(.15,-1.06),(.18,-.80),(.13,-.44),(.16,-.22)],.06),'#3D8BFF',gloss=.5)
    s.add(slab((rect(.92,.52,.05).at(-.20,.40)|rect(.17,.42,.085).at(-.46,.08)|rect(.17,.60,.085).at(.08,.02)|rect(.17,.30,.085).at(-.19,.14)).soft(.02),.10,.045).at(z=-.27),'#FF8A78',gloss=.55)
@icon
def play(s):
    s.view(yaw=-12,pitch=8)
    s.add(slab(poly([(1.02,0),(-.62,.92),(-.62,-.92)],.22),.44,.16,.04),TEAL,gloss=.42);s.fit(.94)
@icon
def pause(s):
    s.view(yaw=-12,pitch=8)
    s.add(slab(rect(.56,1.56,.17).at(-.46)|rect(.56,1.56,.17).at(.46),.44,.16,.04),TEAL,gloss=.42);s.fit(.92)
@icon
def forward(s):
    s.view(yaw=-12,pitch=8)
    t=poly([(.92,0),(-.12,.74),(-.12,-.74)],.17)
    s.add(slab(t.at(-.86),.40,.14,.03),TEAL,gloss=.42);s.add(slab(t.at(.10),.40,.14,.03),TEAL,gloss=.42)
@icon
def picture(s):
    s.view(yaw=-18,pitch=8,roll=-4)
    s.add(slab(rect(1.90,1.56,.20),.22,.08),WHITE,gloss=.35)
    hill=curve([(-.9,-.9),(-.9,-.12),(-.52,.20),(-.20,-.06),(.14,-.30),(.5,-.9)]);far=curve([(-.2,-.9),(.05,-.20),(.42,.08),(.9,-.20),(.95,-.9)])
    s.add(slab(rect(1.56,1.20,.10),.05,.02).at(z=.11),fade('#BDE7FF','#4FB0F7','y',-.3,.6),gloss=.7,paint=[(disc(.17).at(.38,.30),'#FFD54F'),(far,'#63C76F'),(hill,'#2FA866'),(rect(4,.5).at(0,-.68),'#2BB8C9')])
@icon
def music(s):
    s.view(yaw=-14,pitch=6,roll=6)
    c='#8D6BF2'
    for x,y in ((-.50,-.64),(.52,-.44)):s.add(egg(.38,.29,.26).turn(z=22).at(x,y),c,gloss=.65)
    s.add(rod((-.21,-.58),(-.21,.58),.105)|rod((.81,-.38),(.81,.80),.105),c,gloss=.65)
    s.add(slab(poly([(-.32,.80),(.92,1.08),(.92,.58),(-.32,.30)],.10),.30,.10),'#A98BFF',gloss=.65)
@icon
def globe(s):
    s.view(roll=-12)
    asia=curve([(-.74,.30),(-.70,.52),(-.52,.70),(-.34,.62),(-.10,.76),(.22,.74),(.50,.62),(.70,.42),(.52,.42),(.46,.28),(.34,.30),(.38,.12),(.24,.0),(.20,-.16),(.12,-.02),(.02,.06),(-.08,-.18),(-.22,.08),(-.36,.04),(-.40,-.10),(-.56,.08),(-.52,.22)]).soft(.024)
    aus=curve([(.18,-.50),(.36,-.40),(.52,-.46),(.62,-.58),(.48,-.72),(.26,-.68)]).soft(.024);isl=oval(.10,.05).turn(-30).at(.20,-.27)|oval(.10,.05).turn(14).at(.44,-.24)|oval(.05,.11).turn(-28).at(.62,.22)|oval(.045,.07).at(.46,-.04)
    afr=curve([(-1.0,.0),(-.82,-.02),(-.68,-.16),(-.72,-.36),(-.82,-.54),(-1.02,-.4)]).soft(.02);land=asia|aus|isl|afr
    s.add(ball(.95).dent(lambda x,y,z:np.where(z>0,.020*(1-_step(-.022,.022,land.f(x,y))),0),.8),fade('#1F6FE8','#46A6FF','y',-.9,.7),gloss=.6,paint=[(land,'#5CC55A')])
    s.add(cloud3(.27).at(.52,.60,.62)|cloud3(.25).at(-.34,-.50,.80),WHITE,gloss=.2)
@icon
def drone(s):
    s.view(yaw=-26,pitch=22)
    s.add(pipe([(.22,.36,.20),(.66,.42,.50)],.085).sym().symz(),'#4A5F70',gloss=.5)
    s.add(drum(.125,.24,.04).at(.68,.46,.52).sym().symz(),'#4A5F70',gloss=.5)
    s.add(drum(.44,.035,.015).at(.68,.61,.52).sym().symz(),'#7CC8F7',gloss=.8,clear=.35)
    s.add(ball(.065).at(.68,.63,.52).sym().symz(),CORAL,gloss=.6)
    s.add(egg(.50,.28,.44).at(y=.38),WHITE,gloss=.55,paint=[(egg(1,.10,1).at(y=.36),TEAL)])
    s.add(ball(.13).at(0,.26,.37),'#22303A',gloss=.95)
    s.add(pipe([(.38,.20,.30),(.42,-.06,.32)],.05).sym().symz(),'#4A5F70',gloss=.5)
    s.add(box(1.0,.74,.80,.06).at(y=-.44),'#DFA566',gloss=.15,paint=[(rect(.22,9),'#F7E3BC')])
@icon
def moped(s):
    s.view(yaw=26,pitch=8);moped3(s)
@icon
def umbrella(s):
    s.view(yaw=12,pitch=9,roll=-16);brolly3(s,CORAL,'#FFD3C8',grip='#4A5F70')
@icon
def swimring(s):
    s.view(yaw=-22,pitch=24);beachring(s)
@icon
def surfboard(s):
    s.view(yaw=-24,pitch=6,roll=-32);surfboard3(s,w=.40,c='#FFE9A8',b=CORAL);s.fit(1.04)
@icon
def eye(s):
    s.view(pitch=4)
    a=curve([(-1.02,0,1),(-.60,.44),(0,.64),(.60,.44),(1.02,0,1),(.60,-.44),(0,-.64),(-.60,-.44)]).soft(.02)
    s.add(slab(a,.26,.10),'#2F6FE0',gloss=.55);s.add(puff(a.grow(-.12),.26).at(z=.04),WHITE,gloss=.5)
    s.add(egg(.40,.40,.20).at(z=.20),'#35B6F2',gloss=.8,paint=[(disc(.40).line(.05),'#1F7DD8')]);s.add(egg(.20,.20,.12).at(z=.32),'#1D2B35',gloss=.9)
    s.add(egg(.085,.085,.04).at(-.13,.14,.42),WHITE,gloss=.3,glow=.9)
@icon
def bench(s):
    s.view(yaw=-34,pitch=20)
    for i in range(3):
        s.add(box(1.90,.085,.21,.035).at(0,-.12,-.18+.245*i),'#DB9A56',gloss=.35)
        s.add(box(1.90,.20,.085,.035).turn(x=-12).at(0,.18+.245*i,-.34-.052*i),'#E5A864',gloss=.35)
    for x in (-.70,.70):
        s.add(pipe([(x,-.76,.40),(x,-.20,.38),(x,-.20,-.30),(x,.80,-.52)],.055,smooth=False)|rod((x,-.20,-.30),(x,-.76,-.42),.055),'#4A5F70',gloss=.5)
        s.add(pipe([(x,-.20,.38),(x,.16,.36),(x,.18,-.30)],.05,smooth=False),'#4A5F70',gloss=.5)
@icon
def happy(s):
    z=face3(s);eyes3(s,z)
    m=(disc(.44).at(0,-.10)&half(0,-.16)).soft(.03);w=drape(s,z)
    s.add(slab(m,.10,.03).warp(w,.8),'#7A2E22',gloss=.3,paint=[(oval(.26,.17).at(0,-.52),'#FF6B6B')])
    s.add(slab(m&half(0,-.27).flop().at(0,-.54),.14,.03).warp(w,.8),WHITE,gloss=.4)
    s.add(slab(oval(.12,.075).at(.60,-.10).sym(),.04,.015).warp(w,.8),'#FFA04E',gloss=.2)
@icon
def neutral(s):
    z=face3(s);eyes3(s,z);s.add(slab(rect(.62,.11,.055).at(0,-.32),.12,.045).warp(drape(s,z),.8),'#6B3F22',gloss=.5)
@icon
def angry(s):
    z=face3(s,'#FF7A4D','#E63B2E');w=drape(s,z);eyes3(s,z,y=.06)
    s.add(slab(stroke([(-.56,.42),(-.17,.20)],.13)|stroke([(.56,.42),(.17,.20)],.13),.15,.05).warp(w,.8),'#5A231C',gloss=.4)
    s.add(slab(bow2(.34,38,142,.12,0,-.70),.12,.045).warp(w,.8),'#5A231C',gloss=.5)
@icon
def loving(s):
    z=face3(s);w=drape(s,z)
    for x in (-.36,.36):s.add(puff(heart2(.30),.13).turn(y=24*(x>0)-24*(x<0),x=-8).at(x,.20,z(x,.2)+.0),'#F5414B',gloss=.7)
    m=(disc(.44).at(0,-.10)&half(0,-.18)).soft(.03)
    s.add(slab(m,.10,.03).warp(w,.8),'#7A2E22',gloss=.3,paint=[(oval(.26,.17).at(0,-.52),'#FF6B6B')]);s.add(slab(m&half(0,-.28).flop().at(0,-.56),.14,.03).warp(w,.8),WHITE,gloss=.4)
@icon
def sleepy(s):
    g=s.group(-.12,-.12,0);z=face3(g);w=drape(g,z)
    for x in (-.34,.34):g.add(slab(bow2(.17,200,340,.085,x,.16),.12,.035).warp(w,.8),'#5A3A22',gloss=.4)
    g.add(slab(oval(.14,.17).at(.0,-.36),.10,.03).warp(w,.8),'#7A2E22',gloss=.3)
    g.add(slab(oval(.13,.08).at(.60,-.12)|oval(.13,.08).at(-.60,-.12),.05,.02).warp(w,.8),'#FF9A5C',gloss=.2)
    for x,y,k in ((.66,.72,.30),(1.02,1.05,.20)):
        q=stroke([(-.5*k,.5*k),(.5*k,.5*k),(-.5*k,-.5*k),(.5*k,-.5*k)],.30*k);s.add(slab(q.soft(.01),.16,.05).at(x,y,.36),BLUE,gloss=.6)
@icon
def thumb_up(s):
    s.view(yaw=-14,pitch=6,roll=-6);hand3(s,1)
@icon
def thumb_down(s):
    s.view(yaw=-14,pitch=6,roll=6);hand3(s,-1)
@icon
def crown(s):
    s.view(pitch=16,yaw=8)
    def top(x,y,z):
        t=np.arctan2(x,z)*5/(2*pi);u=np.abs(t-np.round(t))*2;return (y-(.70-.74*_step(0,1,u)))*.62
    band=Solid(lambda x,y,z:np.maximum(np.maximum(np.abs(_len(x,z)-(.74+.16*(y+.5)))-.045,top(x,y,z)),-.62-y)-.02)
    s.add(band.at(y=.02),'#FFBE28',gloss=.75)
    s.add(ball(.12).at(.935,.74,0).spin(5,90,'y'),'#FFD75E',gloss=.8)
    s.add(lathe_pts([(.70,-.70),(.83,-.70),(.86,-.38),(.73,-.38)],.05)-drum(.66,3,.01),'#FFD04A',gloss=.75)
    s.add(egg(.075,.105,.06).at(.865,-.54,0).spin(5,90,'y'),CORAL,gloss=.9);s.add(egg(.065,.065,.05).at(.86,-.54,0).spin(5,126,'y'),'#3D8BFF',gloss=.9)
@icon
def medal(s):
    s.view(yaw=-12,pitch=6)
    for a,x,z in ((24,-.34,-.06),(-24,.34,-.12)):
        s.add(slab(rect(.46,1.06,.03),.07,.025).turn(z=a).at(x,.52,z),'#3D8BFF',gloss=.35,paint=[(rect(.15,3).turn(a).at(x,.52),WHITE)])
    s.add(slab(rect(.34,.14,.05),.14,.05).at(0,.16,.02),'#F2A21F',gloss=.6)
    s.add(coin3(.62,.24,.09).at(0,-.40,.02)-coin3(.47,.2,.03).at(0,-.40,.20),'#FFC02B',gloss=.7,paint=[(disc(.475).at(0,-.40),'#F7A823')]);star3(s.group(0,-.40,.12),.36,.11,'#FFE28C')
@icon
def receipt(s):
    s.view(yaw=-20,pitch=8,roll=5)
    n=5;w=1.36;P=[(-w/2,.98),(w/2,.98)]+[(w/2-w*i/(2*n),-.88+(.17 if i%2 else -.06)) for i in range(2*n+1)]
    rows=[(rect(.50,.085,.04).at(-.24,.40-.23*i)|rect(.22,.085,.04).at(.42,.40-.23*i),'#8FA5B6') for i in range(3)]
    s.add(slab(poly(P,.02),.09,.03).warp(lambda x,y,z:(x,y,z-.10*np.sin(y*2.1)),.9),'#E4EFF7',gloss=.2,paint=[(rect(.66,.13,.06).at(0,.70),TEAL)]+rows+[(rect(1.08,.03).at(0,-.26),'#A9BCCA'),(rect(.34,.15,.07).at(-.34,-.46),'#5F7482'),(rect(.48,.15,.07).at(.28,-.46),CORAL)])
@icon
def question(s):
    s.view(yaw=-14,pitch=6)
    q=(bow2(.42,-50,192,.40,0,.40)|stroke([(.270,.08),(.03,-.12),(0,-.32)],.40,True)).soft(.02)
    s.add(slab(q,.44,.17,.03),'#3D8BFF',gloss=.6);s.add(egg(.24,.24,.23).at(0,-.80),'#3D8BFF',gloss=.6)
@icon
def snow(s):
    """Cell 96. The five kinds of weather are the first five cells, this is what showers turn into in winter."""
    s.add(cloud3(1.).at(y=.32),'#D3E3F3',gloss=.25)
    for x,y,k,a in ((-.62,-.40,.86,10),(.04,-.66,.98,-8),(.68,-.40,.86,22)):
        g=s.group(x,y,.10,turn=(0,0,a),scale=k)
        g.add(rod((0,0),(.28,0),.064).spin(6)|(rod((.16,0),(.235,.10),.042)|rod((.16,0),(.235,-.10),.042)).spin(6),'#3FA9F5',gloss=.6)
@icon
def banknote(s):
    s.view(yaw=-20,pitch=20,roll=8)
    def note(g,c,d):
        o=rect(1.96,1.06,.10);g.add(slab(o,.09,.035).warp(lambda x,y,z:(x,y,z-.06*np.sin(x*2.2)),.9),c,gloss=.25,paint=[(o.grow(-.10).line(.045),d)])
    note(s.group(.10,.26,-.22,turn=(0,0,9)),'#33A565','#8FE0A8');n=s.group(0,-.06,.04);note(n,'#3DBB6C','#B5F0C4')
    n.add(coin3(.36,.06,.02).at(z=.06),'#B5F0C4',gloss=.3)
    S=stroke([(.155,.125),(.08,.20),(-.06,.21),(-.155,.12),(-.09,.02),(.09,-.03),(.155,-.12),(.06,-.21),(-.08,-.20),(-.155,-.125)],.085,True)|rect(.07,.60,.03)
    n.add(slab(S.soft(.006),.06,.02).at(z=.105),'#1E8A50',gloss=.4)
    for x in (-.72,.72):n.add(coin3(.085,.05,.02).at(x,0,.05-.0*x),'#B5F0C4',gloss=.3)
@icon
def ballot(s):
    s.view(yaw=-28,pitch=22)
    s.add(box(1.52,1.10,1.10,.09).at(y=-.42),'#3D8BFF',gloss=.4,paint=[(rect(9,.10).at(0,-.84),'#2F6FE0')])
    s.add(box(1.66,.18,1.24,.07).at(y=.16)-box(.98,.5,.16,.03).at(y=.2),'#6FB3FF',gloss=.45);s.add(box(1.0,.08,.18,.02).at(y=.12),'#1F4F9E',gloss=.1)
    s.add(slab(rect(.86,1.04,.06),.06,.02).turn(z=-6).at(.02,.60,.0),WHITE,gloss=.2)
    p=s.group(.03,.72,.05,turn=(0,0,-6));p.add(slab(tick2(.62,.17),.07,.03),'#2BC177',gloss=.5)
    s.add(slab(star(5,.30,.16,.05).soft(.01),.07,.025).at(0,-.42,.57),WHITE,gloss=.4)
@icon
def gavel(s):
    s.view(yaw=-22,pitch=16)
    g=s.group(.04,.28,.10,turn=(0,0,38))
    g.add(rod((0,-.10),(0,-1.42),.095,.12),'#D99A58',gloss=.4);g.add(rod((0,-1.16),(0,-1.44),.145),'#B9753C',gloss=.4)
    h=drum(.33,1.06,.06).turn(z=90);g.add(h,'#C27C42',gloss=.45)
    for x in (-.45,.45):g.add(drum(.39,.20,.06).turn(z=90).at(x),'#A9632F',gloss=.45)
    for x in (-.27,.27):g.add(drum(.345,.07,.02).turn(z=90).at(x),YELLOW,gloss=.7)
    s.add(drum(.56,.18,.06).at(-.52,-.72,.10),'#C27C42',gloss=.4);s.add(drum(.68,.14,.05).at(-.52,-.88,.10),'#A9632F',gloss=.4)
@icon
def flag(s):
    s.view(yaw=-20,pitch=10)
    s.add(rod((-.72,-.92),(-.72,.98),.065),'#C3D2DC',gloss=.7,metal=.3);s.add(ball(.115).at(-.72,1.04),YELLOW,gloss=.8)
    s.add(drum(.44,.14,.05).at(-.72,-.98),'#5C7384',gloss=.5);s.add(drum(.28,.12,.05).at(-.72,-.86),'#7F98A8',gloss=.5)
    wave=lambda x,y,z:(x,y-.05*np.sin((x+.7)*3.2),z-.13*np.sin((x+.7)*3.4)*np.clip(x+.75,0,1))
    s.add(slab(rect(1.66,1.06,.07).at(.18,.40),.09,.03).warp(wave,.85),TEAL,gloss=.35,paint=[(rect(9,.20).at(0,-.02),WHITE),(rect(9,.12).at(0,-.10),YELLOW),(star(5,.29,.15,.03).at(-.18,.52),WHITE)])
@icon
def jet(s):
    s.view(yaw=38,pitch=20,roll=-10)
    s.add(lathe(curve([(0,1.20),(.13,1.10),(.235,.80),(.245,.0),(.20,-.62),(.07,-1.16),(-.07,-1.16),(-.20,-.62),(-.245,.0),(-.235,.80),(-.13,1.10)])).turn(z=90),WHITE,gloss=.5,paint=[(rect(3,.045).at(0,-.09),TEAL)])
    s.add(slab(poly([(-.10,.12),(.34,.12),(.80,1.18,.05),(.54,1.18,.05)],.03),.09,.035).flat().warp(lambda x,y,z:(x,y+.06,-np.abs(z)),.95),'#DCE6EC',gloss=.45)
    s.add(slab(poly([(.80,.02),(1.06,.02),(1.24,.50,.04),(1.08,.50,.04)],.02),.07,.03).flat().warp(lambda x,y,z:(x,y-.04,-np.abs(z)),.95),'#DCE6EC',gloss=.45)
    s.add(slab(poly([(.62,.10),(1.10,.06),(1.26,.72,.06),(1.02,.72,.08)],.03),.08,.03),TEAL,gloss=.5)
    s.add(drum(.125,.42,.05).turn(z=90).warp(lambda x,y,z:(x-.12,y+.22,np.abs(z)-.52),1.),CORAL,gloss=.5)
    s.add(slab(poly([(-1.03,.05),(-.86,.05),(-.84,.17),(-.95,.15)],.02),.24,.02),'#2F7DD0',gloss=.9)
    for i in range(7):s.add(ball(.038).warp(lambda x,y,z,i=i:(x+.62-.18*i,y-.075,np.abs(z)-.225),1.),'#3E8FD0',gloss=.8)
@icon
def freighter(s):
    s.view(yaw=-34,pitch=20)
    side=poly([(-1.06,.02,.04),(1.18,.14,.03),(.92,-.50,.10),(-.94,-.50,.12)]);plan=curve([(-1.08,.29,1),(.48,.29),(1.18,0,1),(.48,-.29),(-1.08,-.29,1)])
    s.add(slab(side,1.2,.02).meet(slab(plan,2.4,.02).flat(),.04),'#22A08F',gloss=.5,paint=[(half(0,-.28),'#F2574B'),(rect(4,.05).at(0,-.255),WHITE)])
    s.add(box(1.52,.07,.44,.025).at(-.22,.06),'#E4C48A',gloss=.3)
    for i in range(3):s.add(box(.33,.12,.36,.04).at(-.26+.40*i,.14),'#F2A24A',gloss=.4)
    for x in (-.06,.34):
        s.add(rod((x,.10),(x,.62),.045),YELLOW,gloss=.5);s.add(rod((x,.36),(x+.30,.66),.032),YELLOW,gloss=.5)
    s.add(box(.36,.72,.46,.05).at(-.80,.44),WHITE,gloss=.35,paint=[(rect(.8,.12,.02).at(-.80,.62),'#3E8FD0'),(rect(.8,.05,.02).at(-.80,.36),'#A9CDE6')])
    s.add(box(.44,.06,.56,.02).at(-.78,.82),'#22A08F',gloss=.4);s.add(drum(.10,.30,.03).at(-.88,.98),CORAL,gloss=.5)
@icon
def container(s):
    s.view(yaw=-36,pitch=20)
    c='#FF7A3D';f=shade(c,.86);s.add(box(2.04,1.0,.94,.03),shade(c,.93),gloss=.4)
    for i in range(9):s.add(slab(rect(.115,.94,.03),1.02,.04).at(-.84+.21*i),c,gloss=.4)
    for z in (-.30,-.10,.10,.30):s.add(slab(rect(2.09,.94,.03),.095,.03).at(0,0,z),c,gloss=.4)
    for y in (-.50,.50):s.add(box(2.14,.10,1.08,.03).at(y=y),f,gloss=.4)
    for x in (-1.02,1.02):s.add(box(.11,1.08,1.08,.03).at(x),f,gloss=.4)
    s.add(slab(rect(.70,.36,.05),.05,.02).at(.44,.10,.52),WHITE,gloss=.3)
    for z in (-.20,.20):s.add(rod((1.10,-.46,z),(1.10,.46,z),.035),'#DCE6EC',gloss=.6)
@icon
def factory(s):
    s.view(yaw=-26,pitch=16)
    s.add(box(2.0,.12,1.24,.05).at(0,-.80,.02),'#9BD35E',gloss=.15)
    roof=poly([(-.92,-.74),(.92,-.74),(.92,.10),(.92,.10),(.92,.40),(.36,.04),(.36,.40),(-.20,.04),(-.20,.40),(-.92,-.02)],.02)
    s.add(slab(roof,.94,.04),'#F6FAFC',gloss=.3,paint=[(rect(9,.14).at(0,-.68),CORAL)])
    for x in (.92,.36,-.20):s.add(slab(poly([(x+.02,.44),(x-.74,-.02),(x-.74,-.10),(x+.02,.35)],.015),1.0,.02),'#5C7384',gloss=.4)
    for x in (-.60,-.10):s.add(slab(rect(.34,.26,.04),.05,.02).at(x,-.36,.475),'#58B4F0',gloss=.9)
    s.add(slab(rect(.48,.50,.04),.06,.02).at(.52,-.46,.475),TEAL,gloss=.4,paint=[(stripes(.12,.18,90),shade(TEAL,.8))])
    for x,h in ((-.70,1.20),(-.34,.96)):s.add(cup3(.135,.105,h,.03).at(x,-.10,-.26),CORAL,gloss=.45,paint=[(rect(9,.12).at(0,-.10+h*.86),WHITE)])
    s.add(cloud3(.36).at(-.40,1.26,-.26),'#E6EFF5',gloss=.1)
@icon
def badge(s):
    s.view(yaw=-14,pitch=8)
    o=curve([(0,1.0,1),(.36,.82),(.80,.80,1),(.82,.10),(.50,-.62),(0,-1.02,1),(-.50,-.62),(-.82,.10),(-.80,.80,1),(-.36,.82)]).soft(.03)
    s.add(slab(o,.30,.10,.03),YELLOW,gloss=.65);s.add(slab(o.grow(-.14),.40,.05,.03),'#2F6FE0',gloss=.5)
    star3(s.group(0,.04,.26),.46,.12,'#FFE28C')
@icon
def firetruck(s):
    s.view(yaw=30,pitch=15)
    r='#F0443C';s.add(box(2.06,.12,.64,.04).at(.06,-.44),'#3B4D5A',gloss=.3)
    s.add(box(1.30,.74,.80,.07).at(.44,.0),r,gloss=.5,paint=[(rect(3,.13).at(0,-.20),WHITE)])
    for i in range(3):s.add(slab(rect(.32,.26,.04),.05,.02).at(.06+.38*i,.12,.40),'#D3DEE5',gloss=.5,paint=[(stripes(.075,.25,90),'#A9BAC5')])
    cab=poly([(-.24,-.42),(-.24,.42,.05),(-.68,.42,.10),(-.88,.04,.08),(-.96,-.08,.08),(-.96,-.42)],.06)
    s.add(slab(cab,.76,.08),r,gloss=.55,paint=[(poly([(-.32,.32),(-.62,.32),(-.78,.03),(-.32,.03)],.04),'#54B6F0')])
    s.add(slab(rect(.56,.32,.05),.05,.02).turn(y=-90).turn(z=-28).at(-.81,.20),'#6CC4F5',gloss=.9)
    s.add(box(.16,.11,.52,.045).at(-.50,.50),'#3D8BFF',gloss=.8,glow=.4)
    l=s.group(.22,.60,0,turn=(0,0,8))
    for z in (-.17,.17):l.add(rod((-.94,0,z),(.98,0,z),.050),'#E9EFF3',gloss=.6)
    for i in range(8):l.add(rod((-.82+.235*i,0,-.17),(-.82+.235*i,0,.17),.035),'#C3D2DC',gloss=.5)
    s.add(egg(.05,.075,.085).at(-.95,-.20,.24).symz(),'#FFE28C',gloss=.8);s.add(box(.10,.10,.78,.04).at(-.95,-.38),'#DDE5EB',gloss=.4)
    for x in (-.60,.36,.82):
        s.add(coin3(.215,.18,.06).warp(lambda a,b,c,x=x:(a-x,b+.48,np.abs(c)-.33),1.),TYRE,gloss=.4);s.add(coin3(.11,.20,.04).warp(lambda a,b,c,x=x:(a-x,b+.48,np.abs(c)-.33),1.),'#DDE7ED',gloss=.6)
@icon
def hospital(s):
    s.view(yaw=-26,pitch=16)
    s.add(slab(rect(2.04,1.36,.20),.12,.05).flat().at(0,-.84),'#9BD35E',gloss=.15)
    win=Flat(lambda x,y:np.maximum(np.abs((x/.30-np.round(x/.30))*.30)-.085,np.abs(((y+.12)/.34-np.round((y+.12)/.34))*.34)-.085),(-2,-2,2,2))
    s.add(box(1.76,.98,.84,.06).at(0,-.32,-.04),WHITE,gloss=.25,paint=[(win&rect(1.62,.62).at(0,-.20),'#58B4F0')])
    s.add(box(.80,1.52,.96,.06).at(0,-.06,-.02),'#F6FAFC',gloss=.25);s.add(box(.90,.11,1.06,.04).at(0,.74,-.02),TEAL,gloss=.4)
    for x in (-.64,.64):s.add(box(.54,.10,.94,.04).at(x,.20,-.04),TEAL,gloss=.4)
    s.add(slab(plus2(.80,.25),.10,.04).at(0,.32,.48),'#F0443C',gloss=.5)
    s.add(slab(rect(.44,.46,.04),.06,.02).at(0,-.56,.475),'#4FB0F0',gloss=.9,paint=[(rect(.035,1),WHITE)]);s.add(box(.62,.08,.30,.03).at(0,-.26,.58),CORAL,gloss=.4)
@icon
def graduate(s):
    s.view(yaw=0,pitch=26)
    s.add(cup3(.62,.56,.52,.05).at(y=-.52).stretch(1,1,.94),'#2F4C8C',gloss=.3)
    s.add(slab(rect(1.60,1.60,.08),.13,.045).flat().turn(y=45).at(y=.10),'#3B62B5',gloss=.35);s.add(drum(.11,.10,.04).at(y=.20),YELLOW,gloss=.6)
    s.add(pipe([(0,.21,0),(.50,.20,.26),(.86,.17,.42),(.90,-.10,.46),(.90,-.34,.46)],.036),YELLOW,gloss=.5)
    s.add(ball(.10).at(.90,-.36,.46),'#F2A81F',gloss=.5);s.add(cup3(.15,.075,.42,.03).at(.90,-.82,.46).dent(lambda x,y,z:.014*np.cos(np.arctan2(x-.9,z-.46)*10),.8),YELLOW,gloss=.4)
@icon
def wave(s):
    s.view(yaw=-16,pitch=8)
    o=curve([(-1.10,-.72),(-1.06,-.40),(-.72,-.10),(-.46,.40),(.02,.80),(.52,.82),(.86,.52),(.90,.16,1),(.66,.36),(.38,.34),(.20,.12),(.24,-.18),(.54,-.36),(1.10,-.42),(1.12,-.72)]).soft(.02)
    back=curve([(-1.0,-.70),(-.98,-.10),(-.62,.16),(-.30,-.02),(.10,-.40),(.6,-.30),(1.04,-.10),(1.10,-.70)]).soft(.02)
    s.add(slab(back,.30,.10).at(0,.10,-.34),'#7CC4FF',gloss=.5)
    s.add(slab(o,.46,.14,.02),fade('#1F6FE8','#3FB1FF','y',-.7,.8),gloss=.7,paint=[(stroke([(-.86,-.44),(-.40,.02),(-.06,.46),(.28,.60)],.085,True),'#8FD6FF'),(stroke([(-.42,-.46),(-.10,-.06),(.02,.20)],.07,True),'#8FD6FF')])
    foam=None
    for x,y,r in ((-.30,.62,.17),(-.02,.84,.20),(.32,.95,.20),(.64,.86,.19),(.88,.62,.17),(.95,.34,.13)):
        q=ball(r).at(x,y,.06);foam=q if foam is None else foam.blend(q,.13)
    s.add(foam,WHITE,gloss=.3);b=None
    for x,r in ((-1.0,.17),(-.72,.20),(-.40,.18),(-.08,.21),(.26,.18),(.58,.20),(.92,.18)):
        q=ball(r).at(x,-.68,.20);b=q if b is None else b.blend(q,.12)
    s.add(b,WHITE,gloss=.3)
@icon
def coral(s):
    s.view(yaw=-10,pitch=8)
    def tree(g,c,k=1.):
        t=None
        for P,r in (([(0,-.8,0),(.02,-.30,0),(-.04,.20,.02),(.02,.82,0)],.165),([(0,-.36,0),(-.34,-.12,.06),(-.52,.24,.08),(-.50,.60,.06)],.130),([(0,-.20,0),(.36,.02,.04),(.52,.34,.06),(.60,.72,.04)],.130),([(-.46,.10,.08),(-.74,.20,.12),(-.84,.44,.12)],.095),([(.48,.22,.06),(.78,.26,.10),(.92,.44,.10)],.095),([(-.02,.22,.02),(.20,.40,.12),(.26,.66,.14)],.095)):
            q=pipe(P,r,r1=r*.82);t=q if t is None else t.blend(q,.06)
        g.add(t.dent(lambda x,y,z:.012*np.sin(x*24)*np.sin(y*24+1)*np.sin(z*24),.8),c,gloss=.4)
    tree(s,fade('#F0506E','#FF8FA0','y',-.8,.8))
    s.add(egg(.86,.26,.56).at(0,-.88).meet(above(-.80),.06),'#F0D6A2',gloss=.1)
    f=s.group(.70,-.46,.42);f.add(rod((-.16,-.34),(-.02,.16),.10)|rod((.06,-.34),(.14,.0),.09)|rod((.24,-.34),(.34,.10),.085),'#FFB63D',gloss=.5)
    s.add(ball(.26).at(-.62,-.70,.34).dent(lambda x,y,z:.018*np.sin(x*22+2*np.sin(y*14))*np.sin(y*20),.8),'#8D6BF2',gloss=.4)
@icon
def stamp(s):
    s.view(yaw=-18,pitch=8,roll=-6)
    def teeth(x,y):
        d=rect(1.62,1.90,.02).f(x,y);p=.18
        u=np.abs(x)-.81;v=np.abs(y)-.95
        h=np.minimum(_len((x/p-np.round(x/p))*p,v),_len((y/p-np.round(y/p))*p,u))-.052
        return np.maximum(d,-h)
    s.add(slab(Flat(teeth,(-.81,-.95,.81,.95)),.13,.03),WHITE,gloss=.2)
    trunk=stroke([(-.10,-.52),(-.02,-.16),(.10,.24)],.09,True);fr=None
    for a,l in ((0,.52),(38,.44),(150,.52),(195,.40),(100,.34),(-28,.36)):
        q=leaf2(l,.085).turn(a-90).at(.10,.24);fr=q if fr is None else fr|q
    s.add(slab(rect(1.22,1.50,.05),.04,.015).at(z=.075),fade('#FFD98A','#FF8F6B','y',-.2,.75),gloss=.35,paint=[(disc(.26).at(-.26,.30),'#FFF2C0'),(rect(4,.46).at(0,-.56),'#2BB3D6'),(oval(.44,.16).at(-.04,-.52),'#F6E0A6'),(trunk,'#8A5638'),(fr,'#2FA35A')])
@icon
def newspaper(s):
    s.view(yaw=-20,pitch=16,roll=5)
    s.add(slab(rect(1.60,1.94,.07),.12,.045).at(.14,-.04,-.14),'#D3E0E9',gloss=.15);s.add(slab(rect(1.66,1.98,.08),.16,.06),'#F3F7FA',gloss=.15)
    ln=[(rect(.54,.06,.03).at(.40,.18-.15*i),'#A9BCCA') for i in range(4)]+[(rect(1.30,.06,.03).at(0,-.52-.15*i),'#A9BCCA') for i in range(3)]
    s.add(slab(rect(1.42,1.74,.04),.02,.008).at(z=.085),'#F3F7FA',gloss=.1,paint=[(rect(1.34,.25,.05).at(0,.68),'#2B3D49'),(rect(1.34,.05,.02).at(0,.46),CORAL)]+ln)
    for i,w in enumerate((.20,.12,.22,.14,.20)):s.add(slab(rect(w,.11,.03),.03,.01).at(-.44+.215*i,.68,.10),WHITE,gloss=.2)
    s.add(slab(rect(.68,.62,.05),.04,.015).at(-.33,-.05,.10),fade('#BDE7FF','#58B4F0','y',-.3,.2),gloss=.4,paint=[(disc(.10).at(-.14,.10),YELLOW),(curve([(-.7,-.4),(-.68,-.16),(-.46,.02),(-.28,-.14),(-.10,-.06),(.04,-.4)]),'#4DBB6A')])
@icon
def oil_barrel(s):
    s.view(yaw=-16,pitch=22)
    s.add(drum(.72,1.70,.06).dent(lambda x,y,z:.05*np.exp(-((np.abs(y)-.30)/.055)**2),.75),'#2F6FE0',gloss=.55)
    s.add(ring(.70,.055).flat().at(y=.85),'#5C96F2',gloss=.6);s.add(ring(.70,.055).flat().at(y=-.85),'#5C96F2',gloss=.6)
    s.add(drum(.12,.12,.03).at(.34,.88,.18),'#C3D2DC',gloss=.7,metal=.3)
    s.add(slab(disc(.36),.10,.03).at(0,0,.74),YELLOW,gloss=.4);s.add(slab(drop2(.50),.08,.03).at(0,.02,.80),'#2B3D49',gloss=.7)
@icon
def percent(s):
    s.view(yaw=-14,pitch=8)
    s.add(slab(stroke([(-.52,-.80),(.52,.80)],.30),.36,.13,.02),'#FF9A2E',gloss=.55)
    for x,y in ((-.56,.48),(.56,-.48)):s.add(slab(disc(.40).at(x,y)-disc(.15).at(x,y),.36,.13,.02),'#FF9A2E',gloss=.55)
@icon
def bank_front(s):
    s.view(yaw=-22,pitch=12)
    s.add(box(2.06,.15,1.06,.04).at(0,-.86),'#A9BCC9',gloss=.3);s.add(box(1.86,.15,.92,.04).at(0,-.72),'#C5D3DD',gloss=.3)
    s.add(box(1.52,.86,.56,.03).at(0,-.24,-.12),'#2F7FB8',gloss=.3)
    for x in (-.66,-.22,.22,.66):s.add(cup3(.125,.105,.84,.02).at(x,-.66,.28),WHITE,gloss=.35);s.add(box(.30,.08,.30,.02).at(x,.20,.28),WHITE,gloss=.3)
    s.add(box(1.86,.16,.92,.04).at(0,.31),'#F6FAFC',gloss=.3)
    s.add(slab(poly([(-1.0,.38),(1.0,.38),(0,.98)],.05),.94,.05),'#E4ECF1',gloss=.3)
    s.add(coin3(.20,.10,.04).at(0,.60,.49),YELLOW,gloss=.6)
@icon
def cable_globe(s):
    s.view(roll=-8,pitch=12)
    grid=Solid(lambda x,y,z:np.minimum(np.abs(y/.38-np.round(y/.38))*.38,np.abs(np.sin(np.arctan2(x,z)*3))*_len(x,z)*.33)-.022)
    s.add(ball(.86).at(0,.10),fade('#1F6FE8','#46A6FF','y',-.8,.6),gloss=.6,paint=[(grid.at(0,.10),'#A9D8FF')])
    P=[(.98*math.cos(t),.10+.62*math.sin(t+.5)*.55,.98*math.sin(t)) for t in np.linspace(math.radians(-150),math.radians(52),14)]
    s.add(pipe(P+[(.34,.30,.98),(.02,.10,1.04),(-.24,-.24,1.02),(-.33,-.60,.92),(-.34,-.90,.85)],.075,n=3),YELLOW,gloss=.5)
    g=s.group(-.34,-1.02,.84,turn=(0,0,-6));g.add(box(.34,.36,.26,.07),'#2B3D49',gloss=.5);g.add(box(.26,.20,.20,.03).at(0,-.24),'#C3D2DC',gloss=.7,metal=.3)
@icon
def rocket(s):
    s.view(yaw=-10,pitch=4,roll=-34)
    p=[(.0,1.14),(.20,.90),(.36,.46),(.38,.0),(.28,-.50)]
    s.add(lathe(curve([(-x,y) for x,y in p[::-1]]+p[1:])),WHITE,gloss=.55,paint=[(half(0,.62).flop().at(0,1.24),CORAL),(rect(9,.10).at(0,-.36),CORAL)])
    s.add(slab(poly([(.24,.04),(.70,-.42,.08),(.70,-.80,.08),(.24,-.46)],.04),.12,.05).spin(3,30,'y'),CORAL,gloss=.5)
    s.add(coin3(.20,.14,.05).at(0,.32,.34),'#5C7384',gloss=.5);s.add(egg(.145,.145,.06).at(0,.32,.41),'#58C0F5',gloss=.95)
    s.add(cup3(.26,.18,.16,.03).at(y=-.64),'#5C7384',gloss=.5)
    f=[(.0,-1.24),(.16,-.92),(.19,-.66)];s.add(lathe(curve([(0,-1.30,1),(.18,-.94),(.19,-.64),(-.19,-.64),(-.18,-.94)])),fade('#FF6B3D','#FFC53D','y',-1.2,-.66),gloss=.4,glow=.5)
@icon
def rugby(s):
    s.view(yaw=-16,pitch=8,roll=-34)
    b=lathe(curve([(0,1.06),(.26,.90),(.52,.50),(.62,0),(.52,-.50),(.26,-.90),(0,-1.06),(-.26,-.90),(-.52,-.50),(-.62,0),(-.52,.50),(-.26,.90)]))
    s.add(b.dent(lambda x,y,z:-.018*np.exp(-(np.sin(np.arctan2(x,z)*2+.9)/.09)**2),.85),WHITE,gloss=.5,paint=[(half(0,.70).flop().at(0,1.40),TEAL),(half(0,-.70),TEAL),(rect(9,.06).at(0,.60),YELLOW),(rect(9,.06).at(0,-.60),YELLOW),(star(5,.26,.13,.03).at(.0,.0),CORAL)])
@icon
def handshake(s):
    s.view(yaw=-6,pitch=10)
    def arm(g,skin,cuff,z):
        g.add(box(.40,.70,.56,.12).at(-1.0,-.02,0),cuff,gloss=.35);g.add(box(.14,.58,.46,.06).at(-.73,-.02,0),WHITE,gloss=.3)
    a=s.group(0,0,-.03,turn=(0,0,-10));arm(a,None,BLUE,0);b=s.group(0,0,.03,turn=(0,0,10));b0=b
    for k,x in ((TEAL,1),):b.add(box(.40,.70,.56,.12).at(1.0,-.02,0),k,gloss=.35);b.add(box(.14,.58,.46,.06).at(.73,-.02,0),WHITE,gloss=.3)
    sk='#FFC48F';dk='#A86A43'
    b.add(rod((.66,.0,.0),(.02,.0,.0),.29).stretch(1,1,1),dk,gloss=.35)
    a.add(rod((-.66,.0,.0),(.06,.02,.0),.29),sk,gloss=.35)
    for i in range(4):b.add(rod((-.02-.02*i,.24-.165*i,.14),(-.32-.02*i,.20-.165*i,.28),.098),dk,gloss=.35)
    a.add(rod((-.16,.16,.22),(.22,.32,.26),.118),sk,gloss=.35)
    for i in range(3):a.add(rod((.10+.04*i,-.14-.09*i,.10),(.36,-.16-.10*i,.06),.085),sk,gloss=.35)
    for x,y,t in ((0,.72,90),(-.30,.62,115),(.30,.62,65)):s.add(rod((x,y),(x+.20*math.cos(math.radians(t)),y+.20*math.sin(math.radians(t))),.055),YELLOW,gloss=.5)
@icon
def radar(s):
    s.view(yaw=-16,pitch=10)
    s.add(coin3(1.0,.30,.10),'#5C7384',gloss=.5)
    sweep=poly([(0,0),(.86*math.cos(math.radians(80)),.86*math.sin(math.radians(80))),(.86*math.cos(math.radians(58)),.86*math.sin(math.radians(58))),(.86*math.cos(math.radians(34)),.86*math.sin(math.radians(34)))],0)
    s.add(coin3(.84,.34,.04),'#0E5F55',gloss=.6,paint=[(sweep,'#2FD6A4'),(disc(.62).line(.030)|disc(.34).line(.030)|rect(1.7,.026)|rect(.026,1.7),'#2C9C86')])
    s.add(rod((0,0,.20),(.80*math.cos(math.radians(80)),.80*math.sin(math.radians(80)),.20),.035),'#8FFFD6',gloss=.4,glow=.6)
    for x,y,c,r in ((.34,.22,YELLOW,.085),(-.42,.16,'#8FFFD6',.065),(-.10,-.48,CORAL,.085),(.48,-.26,'#8FFFD6',.055)):s.add(egg(r,r,.06).at(x,y,.18),c,gloss=.4,glow=.5)
    s.add(ball(.09).at(0,0,.19),WHITE,gloss=.4)
# ---------------------------------------------------------------- 7. Goods.png
@good
def wheat(s):wheat3(s)
@good
def carrot(s):
    s.view(roll=-38);carrot3(s)
@good
def tomato(s):
    s.view(yaw=0,pitch=18);tomato3(s)
@good
def cotton(s):
    s.view(pitch=6);cotton3(s)
@good
def pumpkin(s):
    s.view(pitch=16);pumpkin3(s)
@good
def melon(s):
    s.view(pitch=8);melon3(s)
@good
def seafish(s):
    s.view(yaw=12,pitch=4,roll=8)
    shape=curve([(-.96,-.02),(-.62,.26),(-.10,.36),(.40,.24),(.74,.07),(.78,-.07),(.40,-.24),(-.10,-.36),(-.62,-.28)])
    s.add(puff(curve([(.66,.02),(.88,.26),(1.12,.44,1),(1.0,.0),(1.12,-.42,1),(.88,-.24)]),.08),'#3F78A8',gloss=.5)
    s.add(puff(curve([(-.20,.28),(-.06,.52),(.22,.44),(.34,.22)]),.07),'#3F78A8',gloss=.5);s.add(puff(curve([(.0,-.26),(.10,-.48),(.34,-.40),(.34,-.18)]),.06),'#3F78A8',gloss=.5)
    band=Flat(lambda x,y:np.abs((x+.10*np.sin(y*12))/.17-np.round((x+.10*np.sin(y*12))/.17))*.17-.034,(-2,-2,2,2))&(rect(1.05,.30).at(.12,.26))
    s.add(puff(shape,.27),'#5E9BC7',gloss=.85,paint=[(egg(1.3,.32,1.).at(0,-.26),'#EAF3F8'),(band,'#2F6390')])
    s.add(puff(curve([(-.22,-.02),(.02,.08),(.20,-.02,1),(.08,-.16),(-.12,-.16)]),.05).turn(y=14).at(-.10,-.02,.27),'#7FB4D8',gloss=.5)
    s.add(egg(.10,.10,.05).at(-.66,.07,.17),'#FFF3C9',gloss=.8);s.add(egg(.060,.062,.04).at(-.67,.07,.21),'#22303A',gloss=.9);s.add(bow(.28,.014,120,240).at(-.14,.0,.255),'#3F78A8',gloss=.3)
@good
def crab(s):
    s.view(pitch=10);crab3(s)
@good
def shell(s):
    s.view(yaw=-10,pitch=8,roll=-8);scallop3(s)
@good
def planks(s):
    s.view(yaw=-36,pitch=24)
    def plank(y,z,x,c,a):
        q=s.group(x,y,z,turn=(0,a,0));q.add(box(1.90,.24,.42,.035),c,gloss=.25,wrap='xz',paint=[(stroke([(-1,.08),(-.3,.02),(.3,.09),(1,.05)],.022,True)|stroke([(-1,-.09),(-.2,-.05),(.5,-.11),(1,-.07)],.022,True),shade(c,.88))])
        q.add(box(.02,.19,.37,.008).at(-.945),'#F7D9A8',gloss=.1,wrap='zy',paint=[(oval(.12,.06).line(.018)|oval(.05,.02),'#D9A766')])
    plank(-.42,.26,0,'#D99A55',0);plank(-.42,-.22,.02,'#E3A761',0);plank(-.16,.24,.04,'#E9B06B',3);plank(-.16,-.24,-.04,'#DB9D58',-2);plank(.10,.02,.0,'#F0BB7A',-9)
@good
def gravel(s):
    s.view(yaw=-10,pitch=18)
    def stone(x,y,z,a,b,c,turn,colour):
        k=egg(a,b,c)
        for nx,ny,nz in ((.3,.9,.3),(-.8,.35,.5),(.75,.1,.66),(.1,-.2,1.02),(-.2,.75,-.6)):
            m=math.sqrt(nx*nx+ny*ny+nz*nz);k=k.meet(behind(nx,ny,nz,.81*math.sqrt((nx*a)**2+(ny*b)**2+(nz*c)**2)/m),.07)
        s.add(k.turn(*turn).at(x,y,z),colour,gloss=.2)
    stone(-.46,-.36,.10,.52,.40,.44,(0,20,6),'#8FA3B1');stone(.44,-.40,.16,.50,.36,.42,(0,-30,-8),'#A9BAC5');stone(.02,.12,-.06,.52,.42,.44,(0,50,4),'#B9C7D0')
    stone(0,-.56,.62,.32,.22,.28,(0,10,0),'#C8D3DA');stone(-.74,-.60,.56,.22,.16,.2,(0,60,0),'#B9C7D0');stone(.76,-.62,.58,.20,.15,.2,(0,0,0),'#8FA3B1')
@good
def blueberries(s):
    s.view(pitch=10);berries3(s)
@good
def milk(s):
    s.view(pitch=10)
    p=[(.40,-.98),(.50,-.90),(.50,.14),(.44,.38),(.27,.66),(.25,.92)]
    s.add(lathe_pts([(.39,-.94,.08),(.455,-.84,.08),(.455,.12,.14),(.40,.34,.14),(.30,.50,.03)],.08),'#FCFDFE',gloss=.3)
    s.add(lathe_pts([(.515,-.66,.01),(.515,.02,.01)],.01)-drum(.47,4,.01),'#4FA9F5',gloss=.35,wrap=.515,paint=[(drop2(.36).at(0,-.31),WHITE),(rect(9,.05).at(0,-.06),'#BFE0FF'),(rect(9,.05).at(0,-.60),'#BFE0FF')])
    s.add(lathe_pts([(.40,-1.0,.10),(.50,-.90,.10),(.50,.14,.16),(.44,.38,.16),(.27,.66,.10),(.26,.80,.02)],.08),'#D5EEF8',gloss=.95,clear=.88)
    s.add(drum(.32,.26,.06).at(y=.88).dent(lambda x,y,z:.010*np.cos(np.arctan2(x,z)*20),.85),'#2F7DF0',gloss=.5)
@good
def eggs(s):
    s.view(yaw=-26,pitch=34)
    c='#8CC3B0'
    s.add(box(1.94,.40,1.26,.12).at(y=-.42),c,gloss=.1);s.add(box(2.02,.09,1.34,.04).at(y=-.24),'#A5D6C5',gloss=.1)
    l=s.group(0,-.20,-.66,turn=(-22,0,0));l.add(box(2.0,1.04,.26,.12).at(y=.52)-box(1.78,.84,.3,.08).at(0,.52,.12),c,gloss=.1)
    for i in range(3):
        for j in range(2):s.add(egg(.265,.34,.265).at(-.62+.62*i,-.08,-.29+.58*j),['#FFE3C2','#F3C096'][(i+j)%2],gloss=.35)
@good
def flour(s):
    s.view(yaw=-27,pitch=12)
    # Paper sack: full at the bottom, pinched flat at a pinked top edge.
    front=poly([(-.70,-.96,.10),(-.72,.50,.10),(-.64,.98,.01)]+[(-.64+1.28*i/10,.98+(.075 if i%2 else 0),.01) for i in range(1,10)]+[(.64,.98,.01),(.72,.50,.10),(.70,-.96,.10)],.05)
    side=poly([(-.44,-.96,.10),(-.46,.36,.25),(-.075,.80,.10),(-.065,1.2,.0),(.065,1.2,.0),(.075,.80,.10),(.46,.36,.25),(.44,-.96,.10)],.1)
    s.add(sack3(s,front,side),'#FFF1D9',gloss=.12,paint=[(rect(9,.52).at(0,-.84),'#3D9BF5'),(rect(9,.07).at(0,-.55),'#FFC53D'),(rect(9,.05).at(0,.80),'#EBCFA0')])
    s.add(slab(disc(.42),.06,.02).at(0,-.04,.46),'#3D9BF5',gloss=.25);s.add(slab(disc(.36).line(.03),.05,.012).at(0,-.04,.485),'#BFE0FF',gloss=.25)
    ear3(s.group(0,-.37,.55,scale=.36),4,'#FFC53D','#FFE28C','#FFC53D',l=.6)
@good
def bread(s):
    s.view(yaw=-32,pitch=18);toast3(s)
@good
def fruit_tea(s):
    s.view(pitch=10,roll=-6);blueberry_tea(s)
@good
def cheese(s):
    s.view(yaw=-22,pitch=26)
    plan=poly([(-1.06,-.34,.06),(1.0,-.46,.06),(.72,.62,.10),(.40,.80,.14)],.06)
    k=slab(plan,.92,.05).flat();h=None
    for x,y,z,r in ((-.42,.10,.42,.13),(.14,-.18,.46,.19),(.62,.20,.48,.14),(-.08,.32,.40,.09),(-.72,-.22,.38,.10),(.60,-.28,.50,.09),(.30,.50,-.10,.16),(-.18,.50,.14,.10),(.62,.50,-.46,.11)):
        q=ball(r).at(x,y,z);h=q if h is None else h|q
    s.add(k.carve(h,.03),'#FFC93A',gloss=.35,paint=[(h.grow(.02),'#F2A81F')])
@good
def tee(s):
    s.view(yaw=-14,pitch=6);tee3(s)
@good
def chair(s):
    s.view(yaw=-30,pitch=14);chair3(s)
@good
def fish_dish(s):
    s.view(pitch=57);grilled3(s)
@good
def pie(s):
    s.view(pitch=44);pie3(s)
@good
def sandwich(s):
    s.view(yaw=-16,pitch=24);sandwich3(s)
@good
def sauce(s):
    s.view(yaw=0,pitch=12);sauce3(s)
@good
def pearl(s):
    s.view(pitch=14);clam3(s)
@good
def honey(s):
    s.view(pitch=12);honey3(s)
@good
def seeds_wheat(s):
    s.view(yaw=-18,pitch=8,roll=5);packet3(s,'#FFC02E',wheat3,.42,.02)
@good
def seeds_carrot(s):
    s.view(yaw=-18,pitch=8,roll=5);packet3(s,'#FF8B36',lambda g:carrot3(g.group(0,0,0,turn=(0,0,-34))),.46)
@good
def seeds_tomato(s):
    s.view(yaw=-18,pitch=8,roll=5);packet3(s,'#FF625A',tomato3,.46)
@good
def seeds_cotton(s):
    s.view(yaw=-18,pitch=8,roll=5);packet3(s,'#4FA3F5',cotton3,.44)
@good
def seeds_pumpkin(s):
    s.view(yaw=-18,pitch=8,roll=5);packet3(s,'#7E66EC',pumpkin3,.50)
@good
def seeds_melon(s):
    s.view(yaw=-18,pitch=8,roll=5);packet3(s,'#2CBF8F',melon3,.42)
@good
def bait(s):
    s.view(yaw=-8,pitch=30)
    s.add((cup3(.60,.76,.86,.06)-cup3(.52,.68,1.2,.05).at(y=.10)).at(y=-.72),'#2F9BEF',gloss=.45,wrap=.72,paint=[(rect(9,.40).at(0,-.32),WHITE),(fishmark2(.40).at(0,-.32),'#FF6B5B')])
    s.add(ring(.735,.07).flat().at(y=.13),'#56B3FA',gloss=.5)
    s.add(egg(.68,.17,.68).at(y=-.02).dent(lambda x,y,z:.028*np.sin(x*17+z*3)*np.sin(z*16+1),.75),'#8A5B3E',gloss=.15)
    for q,a in (([(-.42,.06,.16),(-.30,.38,.22),(-.08,.34,.26),(.02,.14,.30)],0),([(.18,.06,-.08),(.24,.46,-.06),(.46,.60,-.02),(.62,.44,.04)],1),([(-.20,.08,-.26),(-.26,.42,-.24),(-.46,.56,-.22)],2)):
        s.add(pipe(q,.088,r1=.07).dent(lambda x,y,z:.008*np.sin(y*60+x*40),.8),['#FF8FA0','#F5788C','#FF9FAE'][a],gloss=.6)
@good
def coconuts(s):
    s.view(yaw=-12,pitch=20)
    hair=lambda x,y,z:.020*np.sin(np.arctan2(z,x)*26+y*5)*(1-np.abs(y)*.7)
    n=s.group(-.30,.16,-.36,turn=(-26,14,18));n.add(egg(.72,.76,.72).dent(hair,.8),fade('#7A4A2C','#A9703F','y',-.7,.7),gloss=.2)
    for a in range(3):n.add(egg(.085,.05,.085).at(.17*math.cos(a*2.094+.5),.715,.17*math.sin(a*2.094+.5)),'#4C2C1C',gloss=.3)
    h=s.group(.34,-.28,.42,turn=(38,0,-16))
    h.add((egg(.74,.70,.74).dent(hair,.8).meet(floor(.02),.03)-ball(.50).at(y=.02)),'#8E5B34',gloss=.2)
    h.add((ball(.68).meet(floor(.055),.04)-egg(.50,.44,.50).at(y=.06)),WHITE,gloss=.4)
    h.add(drum(.47,.10,.02).at(y=-.16),'#D5EEF8',gloss=.95)
@good
def coconut_oil(s):
    s.view(pitch=12)
    nut=disc(.27).at(0,-.29)
    jar3(s,'#FFE9A6','#4DB053',r=.66,h=1.26,label=WHITE,marks=[(rect(9,.07).at(0,-.62),'#8FD763'),(rect(9,.07).at(0,.02),'#8FD763'),(nut,'#8E5B34'),(nut.grow(-.065),'#FFF6E2'),(drop2(.24).at(0,-.30),'#FFC53D')])
@good
def sugarcane(s):
    s.view(yaw=-8,pitch=8)
    def cane(x,z,a,l,c,d):
        g=s.group(x,-1.02,z,turn=(0,0,a));k=5;p=l/k
        g.add(Solid(lambda X,Y,Z:np.maximum(_len(X,Z)-.160-.026*np.exp(-((Y/p-np.round(Y/p))*p/.045)**2),np.abs(Y-l/2)-l/2)*.8),fade(c,'#D9DE7E','y',.2,l),gloss=.45,paint=[(Flat(lambda X,Y:np.abs((Y/p-np.round(Y/p))*p)-.026,(-1,-1,1,3)),d)])
        for e,q,w in ((-1,.70,.10),(1,.78,.10),(-1,.44,.08),(1,.50,.08)):
            g.add(pipe([(0,l-.04,.05),(.07*e,l+q*.40,.05),(.20*e,l+q*.80,.08),(.46*e,l+q*.98,.14)],w,r1=.012,n=5).stretch(1,1,.45),['#5DBB46','#7CCB4B'][q>.6],gloss=.4)
    cane(-.36,-.12,7,1.62,'#B2688C','#7E4468');cane(.38,-.06,-8,1.54,'#C07A8E','#8A4A66');cane(.02,.18,0,1.80,'#C98A86','#935268')
    s.add((egg(.68,.13,.44).at(0,-.42,.04)-egg(.60,.3,.36).at(0,-.42,.04)),TEAL,gloss=.4);s.add(ball(.11).at(.06,-.42,.48),TEAL,gloss=.4)
@good
def sugar(s):
    s.view(yaw=-25,pitch=20)
    front=poly([(-.62,-.72,.10),(-.66,.36,.10),(-.60,.80,.06),(.60,.80,.06),(.66,.36,.10),(.62,-.72,.10)],.05)
    side=poly([(-.38,-.72,.10),(-.42,.30,.2),(-.10,.86,.06),(.10,.86,.06),(.42,.30,.2),(.38,-.72,.10)],.1)
    b=s.group(-.20,.16,-.30);b.add(sack3(b,front,side),'#3D9BF5',gloss=.15,paint=[(rect(9,.09).at(0,.52),'#BFE0FF'),(rect(9,.12).at(0,-.62),'#2F7DE0')])
    b.add(slab(disc(.36),.06,.02).at(0,-.04,.43),WHITE,gloss=.25)
    q=slab(rect(.34,.34,.05),.05,.02).turn(z=45).at(0,-.04,.47);b.add(q,'#9FD3FF',gloss=.4)
    for x,y,z,a in ((.34,-.60,.44,16),(.84,-.62,.20,-22),(.02,-.62,.66,-34),(.56,-.24,.34,38)):s.add(box(.40,.36,.40,.05).turn(y=a).at(x,y,z),'#FCFDFE',gloss=.35)
@good
def vanilla(s):
    s.view(yaw=-8,pitch=10)
    for q,r in (([(-.92,-.70,-.05),(-.40,-.44,.0),(.26,-.06,.04),(.92,.66,.02)],.075),([(-.70,-.94,.12),(-.10,-.62,.16),(.52,-.20,.16),(1.02,.30,.10)],.080),([(-1.0,-.40,-.16),(-.56,-.16,-.12),(.06,.30,-.10),(.60,.94,-.10)],.070)):
        s.add(pipe(q,r,r1=r*.72,n=8),'#5A3524',gloss=.6);s.add(ball(.10).at(*q[0]),'#4A2B1E',gloss=.5)
    f=s.group(-.10,.12,.34,turn=(-8,12,0),scale=.94)
    for i in range(5):
        a=90+72*i;f.add(puff(leaf2(.86,.27),.09).turn(z=a-90),fade('#FFE7A0','#FFFDF2',lambda x,y,z:_len(x,y),.05,.55),gloss=.4)
    f.add(lathe(curve([(-.30,.50),(-.20,.18),(-.10,-.10),(.10,-.10),(.20,.18),(.30,.50)])).carve(egg(.23,.40,.23).at(y=.52),.03).turn(x=58).at(0,-.02,.10),'#FFD257',gloss=.5)
    leaf3(s.group(.34,-.30,.30,turn=(0,10,-104)),.74,.25,'#4DAF45','#A9E27C',.07,.35)
@good
def sardine_tin(s):
    s.view(yaw=-22,pitch=38)
    o=rect(1.80,1.18,.34)
    s.add(slab(o,.44,.07).flat()-slab(o.grow(-.09),.5,.03).flat().at(y=.14),'#C9D6DE',gloss=.75,metal=.25)
    s.add(slab(o.grow(.025),.05,.02).flat().at(y=.20)-slab(o.grow(-.08),.2,.02).flat().at(y=.20),'#E6EEF2',gloss=.8,metal=.25)
    s.add(slab(o.grow(.004),.24,.02).flat().at(y=-.03)-slab(o.grow(-.05),.6,.02).flat(),'#F2574B',gloss=.4,paint=[(rect(9,.05).at(0,.06),YELLOW),(rect(9,.05).at(0,-.12),YELLOW)])
    s.add(slab(o.grow(-.10),.05,.02).flat().at(y=.02),'#F6B53C',gloss=.9)
    for i,z in enumerate((-.34,.0,.34)):
        g=s.group(.02*(i%2),.10,z,turn=(-90,0,0),scale=.72)
        g.add(puff(curve([(-1.0,0),(-.66,.22),(-.06,.25),(.62,.10),(.86,.03),(.86,-.03),(.62,-.10),(-.06,-.25),(-.66,-.22)]),.16),fade('#DCE9F0','#5E9BC7','y',-.18,.14),gloss=.8)
        g.add(puff(curve([(.78,0),(1.02,.20,1),(.96,0),(1.02,-.20,1)]),.05),'#4A85B2',gloss=.6);g.add(ball(.05).at(-.72,.05,.13),'#22303A',gloss=.9)
    # The lid is rolled back on its key.
    s.add(slab(rect(1.60,.62,.10),.05,.02).turn(x=-14).at(0,.52,-.62),'#D9E4EA',gloss=.75,metal=.25,paint=[(fishmark2(.42).at(0,.52),'#F2574B')])
    s.add(rod((-.62,.86,-.70),(.62,.86,-.70),.13),'#C9D6DE',gloss=.8,metal=.25);s.add(ring(.15,.045).turn(y=20).at(.92,.90,-.66),'#8FA9BC',gloss=.7,metal=.3)
@good
def bottled_water(s):
    s.view(pitch=10,yaw=0)
    def bottle(g,cap,band):
        g.add(lathe_pts([(.33,-1.0,.10),(.37,-.88,.08),(.37,.30,.18),(.15,.62,.06)],.07),fade('#3FAFFF','#B4E6FF','y',-1.,.5),gloss=.5)
        g.add(lathe_pts([(.36,-1.04,.10),(.41,-.92,.08),(.41,.32,.22),(.18,.68,.06),(.18,.82,.02)],.07).dent(lambda x,y,z:.014*np.cos(y*26)*((y<-.52)|(y>.10))*(y<.32),.85),'#D5EFFB',gloss=.95,clear=.88)
        g.add(lathe_pts([(.422,-.48,.01),(.422,.08,.01)],.01)-drum(.385,4,.01),band,gloss=.4,wrap=.42,paint=[(drop2(.30).at(0,-.20),WHITE),(rect(9,.05).at(0,.03),'#D7F1FF')])
        g.add(drum(.22,.22,.05).at(y=.88).dent(lambda x,y,z:.009*np.cos(np.arctan2(x,z)*18),.85),cap,gloss=.5)
    bottle(s.group(-.42,.10,-.20,turn=(0,0,5)),CORAL,CORAL);bottle(s.group(.36,-.06,.22,turn=(0,0,-5)),TEAL,TEAL)
@good
def phosphate(s):
    s.view(yaw=-26,pitch=16)
    tub=slab(poly([(-1.0,.30),(1.0,.30),(.64,-.56),(-.64,-.56)],.09),1.10,.07)-slab(poly([(-.90,.60),(.90,.60),(.58,-.42),(-.58,-.42)],.06),.94,.05)
    s.add(tub,'#4A90E8',gloss=.45,paint=[(rect(9,.10).at(0,.22),'#2F6FD0')]);s.add(slab(rect(1.36,.12,.05),.86,.04).at(0,-.62),'#3B4D5A',gloss=.4)
    for x in (-.42,.42):
        s.add(coin3(.24,.14,.05).warp(lambda a,b,c,x=x:(a-x,b+.78,np.abs(c)-.42),1.),TYRE,gloss=.5);s.add(coin3(.10,.17,.03).warp(lambda a,b,c,x=x:(a-x,b+.78,np.abs(c)-.42),1.),'#DDE7ED',gloss=.6)
    def rock(x,y,z,a,b,c,t,k):
        e=egg(a,b,c)
        for nx,ny,nz in ((.3,.9,.3),(-.8,.35,.5),(.75,.1,.66),(.1,-.2,1.02),(-.2,.75,-.6)):
            m=math.sqrt(nx*nx+ny*ny+nz*nz);e=e.meet(behind(nx,ny,nz,.80*math.sqrt((nx*a)**2+(ny*b)**2+(nz*c)**2)/m),.06)
        s.add(e.turn(*t).at(x,y,z),k,gloss=.2)
    rock(-.46,.36,.10,.42,.32,.40,(0,20,8),'#E2C892');rock(.42,.34,.14,.42,.30,.38,(0,-30,-6),'#EBD6A6');rock(-.02,.42,-.20,.44,.36,.38,(0,50,0),'#D3B579')
    rock(.0,.74,.06,.38,.28,.34,(0,10,6),'#F2E2BC');rock(-.02,.34,.36,.28,.20,.20,(0,40,0),'#D9BE88');rock(.72,.34,-.18,.22,.18,.2,(0,0,0),'#D3B579')
@good
def cement(s):
    s.view(yaw=-27,pitch=14)
    front=poly([(-.74,-.92,.12),(-.78,.40,.12),(-.72,.92,.05),(.72,.92,.05),(.78,.40,.12),(.74,-.92,.12)],.05)
    side=poly([(-.44,-.92,.14),(-.48,.40,.25),(-.30,.86,.10),(.30,.86,.10),(.48,.40,.25),(.44,-.92,.14)],.1)
    s.add(sack3(s,front,side),'#B9C4CB',gloss=.12,paint=[(rect(9,.36).at(0,-.78),YELLOW),(rect(9,.07).at(0,-.55),'#5C7384'),(rect(9,.12).at(0,.80),'#94A4AE')])
    wall=rect(.42,.18,.03).at(-.23,.33)|rect(.42,.18,.03).at(.23,.33)|rect(.20,.18,.03).at(-.34,.11)|rect(.42,.18,.03).at(0,.11)|rect(.20,.18,.03).at(.34,.11)|rect(.42,.18,.03).at(-.23,-.11)|rect(.42,.18,.03).at(.23,-.11)
    s.add(slab(wall,.07,.025).at(0,0,.49),'#F2674F',gloss=.3)
    t=s.group(.60,-.62,.86,turn=(-58,0,40),scale=.92);t.add(slab(poly([(0,.86,.06),(.34,.06,.08),(.0,-.06,.05),(-.34,.06,.08)],.05),.06,.022),'#DCE6EC',gloss=.8,metal=.25)
    t.add(pipe([(0,.0,.02),(0,-.14,.18),(0,-.30,.20)],.045),'#A9BCC9',gloss=.7,metal=.3);t.add(rod((0,-.34,.20),(0,-.74,.20),.105),CORAL,gloss=.5)
@good
def jerrycan(s):
    s.view(yaw=-26,pitch=12)
    o=poly([(-.72,-.98,.14),(-.72,.52,.16),(-.40,.84,.12),(.72,.84,.16),(.72,-.98,.14)],.1)
    s.add(slab(o,.72,.13),'#F0483E',gloss=.5)
    x=stroke([(-.42,-.66),(.42,.24)],.12)|stroke([(.42,-.66),(-.42,.24)],.12);s.add(slab((rect(1.08,1.20,.12).at(0,-.20).line(.06)|x).soft(.012),.80,.05),'#D93B33',gloss=.5)
    s.add(slab(disc(.36).at(0,-.20),.86,.06),'#FFF6E8',gloss=.3);s.add(slab(drop2(.50).at(0,-.19),.90,.04),'#2B3D49',gloss=.7)
    s.add(pipe([(-.08,.78,0),(-.06,1.08,0),(.56,1.08,0),(.60,.78,0)],.085,smooth=False),'#D93B33',gloss=.5)
    s.add(drum(.17,.34,.05).turn(z=42).at(-.62,.78),YELLOW,gloss=.5);s.add(drum(.21,.12,.04).turn(z=42).at(-.70,.87),'#F2A81F',gloss=.5)
@good
def steel_sheet(s):
    s.view(yaw=-32,pitch=22)
    for i in range(4):s.add(slab(rect(2.0-.06*(i%2),1.24,.04),.09,.03).flat().at(.03*(i%2),-.80+.135*i,.0),['#8FA6B6','#B4C5D0','#9DB2C0','#C6D4DD'][i],gloss=.7,metal=.25)
    c=s.group(.0,.22,.0,turn=(0,0,0))
    sp=lambda x,y:np.cos((_len(x,y)*46-np.arctan2(y,x)))
    c.add((coin3(.60,1.0,.05)-coin3(.24,1.4,.03)),'#B9CAD5',gloss=.75,metal=.25,paint=[(Flat(lambda x,y:np.maximum(sp(x,y)-.0,_len(x,y)-.565),(-1,-1,1,1)),'#8FA6B6')])
    c.add((coin3(.625,.16,.04)-coin3(.58,.4,.02)).at(z=.22),CORAL,gloss=.4);c.add((coin3(.625,.16,.04)-coin3(.58,.4,.02)).at(z=-.22),CORAL,gloss=.4)
    for x in (-.52,.52):s.add(slab(poly([(-.22,-.10),(.22,-.10),(-.16*np.sign(x),.16)],.03),1.0,.03).at(x*1.0,-.27,0),'#D99A58',gloss=.3)
@good
def machine_parts(s):
    s.view(yaw=-18,pitch=12)
    t=poly([(.48,-.17),(.80,-.12),(.80,.12),(.48,.17)],.045)
    g=s.group(-.26,.22,-.16);g.add(slab((disc(.62)|t.spin(10)).soft(.018)-disc(.24)-disc(.075).at(.42).spin(5,18),.34,.08),'#8FA9BC',gloss=.65,metal=.25);g.add(slab(disc(.34)-disc(.20),.44,.06),'#FFB52E',gloss=.6)
    b=s.group(.52,-.46,.30);b.add(coin3(.50,.32,.06)-coin3(.36,.5,.03),'#C6D4DD',gloss=.8,metal=.3);b.add(coin3(.25,.32,.05)-coin3(.13,.5,.02),'#C6D4DD',gloss=.8,metal=.3);b.add(coin3(.40,.12,.02)-coin3(.2,.5,.02),'#4A5F70',gloss=.4);b.add(ball(.075).at(.305,0,.06).spin(9),WHITE,gloss=.9)
    k=s.group(-.62,-.72,.36,turn=(0,0,62));k.add(drum(.115,.86,.03).at(y=-.12).dent(lambda x,y,z:.022*np.cos(y*62)*(y<.12),.75),'#A9BCC9',gloss=.7,metal=.3)
    k.add(slab(ngon(6,.27,.03),.20,.04).flat().at(y=.38),CORAL,gloss=.6)
@good
def medicine(s):
    s.view(yaw=0,pitch=14)
    b=s.group(-.22,.06,-.20)
    b.add(lathe_pts([(.50,-.98,.10),(.58,-.88,.08),(.58,.30,.14),(.42,.50,.06),(.42,.60,.02)],.07),'#FF9A3D',gloss=.75)
    b.add(lathe_pts([(.595,-.72,.01),(.595,.12,.01)],.01)-drum(.55,4,.01),WHITE,gloss=.3,wrap=.595,paint=[(plus2(.62,.20).at(0,-.26),'#F0483E'),(rect(.44,.05,.02).at(0,-.60),'#C5D3DD')])
    b.add(drum(.50,.36,.06).at(y=.72).dent(lambda x,y,z:.012*np.cos(np.arctan2(x,z)*28),.85),WHITE,gloss=.45)
    def pill(x,y,z,a,c,d):
        g=s.group(x,y,z,turn=(-20,0,a));g.add(rod((-.24,0),(.24,0),.175),c,gloss=.8,paint=[(half(0,0,-90),d)])
    pill(.56,-.70,.40,24,'#F0483E',WHITE);pill(.80,-.34,.10,-50,'#3D8BFF',WHITE)
    s.add(coin3(.21,.13,.05).turn(x=-62).at(.02,-.86,.66),'#9BE3C8',gloss=.5,paint=[])
# ---------------------------------------------------------------- 8. Products.png
@product
def water(s):
    s.view(pitch=8,roll=-8)
    s.add(lathe_pts([(.42,-1.0,.10),(.46,-.88,.08),(.46,.24,.18),(.18,.54,.06)],.08),fade('#4FB9FF','#A9E0FF','y',-1.,.4),gloss=.5)
    s.add(lathe_pts([(.46,-1.04,.10),(.50,-.92,.08),(.50,.26,.22),(.22,.60,.06),(.22,.76,.02)],.08).dent(lambda x,y,z:.016*np.cos(y*26)*((y<-.56)|(y>.06))*(y<.26),.85),'#D5EFFB',gloss=.95,clear=.88)
    s.add(lathe_pts([(.512,-.52,.01),(.512,.04,.01)],.01)-drum(.47,4,.01),'#2F7DF0',gloss=.4,wrap=.51,paint=[(poly([(-.32,-.42),(-.11,-.12),(.02,-.27),(.13,-.16),(.34,-.42)],.02),WHITE),(rect(9,.05).at(0,-.02),'#8FD0FF')])
    s.add(drum(.27,.24,.05).at(y=.83).dent(lambda x,y,z:.010*np.cos(np.arctan2(x,z)*20),.85),'#2F7DF0',gloss=.5)
@product
def crisps(s):
    s.view(yaw=-16,pitch=8,roll=6)
    o=curve([(-.70,.92,1),(-.62,.30),(-.68,-.30),(-.72,-.92,1),(0,-.88),(.72,-.92,1),(.68,-.30),(.62,.30),(.70,.92,1),(0,.88)]).soft(.012)
    s.add(slab(o,.18,.06,.24),'#FFC12E',gloss=.6,paint=[(rect(9,.60).at(0,.70),'#F2504A'),(rect(9,.07).at(0,.36),WHITE)])
    for y in (.86,-.86):s.add(slab(rect(1.40,.14,.03),.13,.035).dent(lambda x,yy,z:.012*np.cos(x*50),.8).at(0,y),'#D93F3A' if y>0 else '#F0A91E',gloss=.6)
    s.add(slab(rect(.80,.17,.08),.06,.025).at(0,.58,.27),WHITE,gloss=.3)
    for x,y,a in ((-.20,-.16,20),(.20,-.12,-24),(.02,-.46,4)):s.add(egg(.33,.24,.05).warp(lambda X,Y,Z:(X,Y,Z-.45*X*X+.30*Y*Y),.8).turn(z=a,x=-10).at(x,y,.36+.04*(y<-.3)),'#FFDD7A',gloss=.25,paint=[(oval(.26,.17).line(.018).turn(a).at(x,y),'#F0B347')])
@product
def cupnoodle(s):
    s.view(yaw=0,pitch=26)
    s.add(cup3(.50,.74,1.22,.06).at(y=-.98)-cup3(.42,.66,1.2,.05).at(y=-.70),WHITE,gloss=.35,wrap=.64,paint=[(rect(9,.56).at(0,-.42),'#F2504A'),(rect(9,.06).at(0,-.08),'#FFC53D'),(rect(9,.06).at(0,-.76),'#FFC53D'),(disc(.21).at(0,-.42),'#FFF7E8'),(swirl2(.155,.050,1.7).at(0,-.42),'#F2504A')])
    s.add(ring(.735,.045).flat().at(y=.24),WHITE,gloss=.4)
    noodles3(s.group(0,.12,.04),.60)
    s.add(slab(disc(.74)&half(0,.10).flop().at(0,.2),.035,.015).flat().warp(lambda x,y,z:(x,y-.75*np.maximum(-z-.02,0)**1.5,z),.7).at(0,.30,-.10),'#FFC53D',gloss=.4)
    steam3(s.group(.02,.36,.12),.9)
@product
def fruitcup(s):
    s.view(pitch=22)
    pal=['#FF9A3E','#FFD54F','#FF5F57','#FF9A3E','#8FD763','#FFC53D']
    rng=np.random.default_rng(4);k=0
    s.add(cup3(.44,.58,.80,.05).at(y=-.84),fade('#FF9F45','#FFD879','y',-.8,.1),gloss=.4)
    for y,n,r in ((-.68,8,.43),(-.36,8,.48),(-.05,8,.51)):
        for i in range(n):
            a=2*pi*i/n+y*3;k+=1
            if (k*7)%5==1:s.add(ball(.125).at(r*math.sin(a),y,r*math.cos(a)),'#4A63D0',gloss=.5)
            else:s.add(box(.27,.27,.22,.06).turn(int(rng.integers(-24,24)),math.degrees(a),int(rng.integers(-30,30))).at(r*math.sin(a)*.96,y,r*math.cos(a)*.96),pal[(k*5)%6],gloss=.6)
    for i,(x,y,z) in enumerate(((-.26,.12,.12),(.10,.16,.20),(.30,.10,-.10),(-.06,.18,-.20),(-.34,.08,-.14))):s.add(box(.30,.27,.27,.07).turn(20*i,40*i,15*i).at(x,y,z),pal[(i*2)%6],gloss=.6)
    s.add(ball(.14).at(.28,.24,.16),'#4A63D0',gloss=.5);s.add(ball(.13).at(-.10,.32,.06),'#4A63D0',gloss=.5)
    s.add(lathe_pts([(.47,-.92,.06),(.68,.20,.02)],.03),'#CFEAF6',gloss=.95,clear=.92);s.add(ring(.685,.05).flat().at(y=.20),'#EAF6FB',gloss=.7)
    s.add(rod((.18,.20,-.06),(.36,.62,-.14),.06),'#2CBF8F',gloss=.5);s.add(ball(.12).at(.37,.66,-.15),'#2CBF8F',gloss=.5)
@product
def sunscreen(s):
    s.view(yaw=-18,pitch=8,roll=8)
    s.add(slab(curve([(-.42,-.52),(-.52,.20),(-.58,.96,1),(.58,.96,1),(.52,.20),(.42,-.52)]).soft(.01),.10,.04,.30),'#FFB82E',gloss=.6,paint=[(rect(9,.10).at(0,-.36),'#FF7F45'),(rect(9,.40).at(0,.95),'#FF9A2E')])
    s.add(slab(rect(1.18,.17,.03),.13,.04).dent(lambda x,yy,z:.010*np.cos(x*56),.8).at(0,.92),'#FF8F2A',gloss=.5)
    s.add(coin3(.19,.06,.025).at(0,.34,.345),WHITE,gloss=.4);s.add(slab(rect(.12,.075,.035).at(.32),.06,.02).spin(8).at(0,.34,.335),WHITE,gloss=.4)
    s.add(slab(rect(.46,.10,.05),.05,.018).at(0,-.16,.325),WHITE,gloss=.3)
    s.add(drum(.36,.42,.07).stretch(1,1,.86).at(y=-.76),WHITE,gloss=.5);s.add(drum(.37,.05,.02).stretch(1,1,.86).at(y=-.60),'#FF7F45',gloss=.5)
@product
def shutbrolly(s):
    s.view(roll=-42,yaw=0)
    p=[(.06,.98),(.16,.80),(.32,.32),(.41,-.18),(.33,-.40)]
    s.add(lathe(curve([(-x,y) for x,y in p[::-1]]+p)).dent(lambda x,y,z:.048*np.cos(np.arctan2(x,z)*5+y*2.0)*_step(1.0,.5,y),.72),fade('#2F7DF0','#55A6FF','y',-.4,.9),gloss=.4)
    s.add(rod((0,.94),(0,1.12),.050),'#C3D2DC',gloss=.6);s.add(drum(.44,.14,.05).at(y=.0),'#FFC53D',gloss=.4)
    s.add(rod((0,-.40),(0,-.62),.065),'#C3D2DC',gloss=.7,metal=.3)
    s.add(pipe([(0,-.58,0),(0,-.86,0),(-.09,-1.04,0),(-.26,-1.10,0),(-.42,-1.0,0),(-.45,-.82,0)],.108),'#C98A4B',gloss=.5)
@product
def pastry(s):
    s.view(pitch=14,roll=0)
    b=s.group(.42,.28,-.55);b.add(egg(.60,.46,.50).meet(above(-.28),.12),fade('#D98432','#F7BC66','y',-.2,.35),gloss=.5)
    for i in range(18):
        t=i*2.4;r=.09+.024*i;b.add(egg(.045,.022,.028).turn(y=i*50).at(r*math.cos(t),.46*math.sqrt(max(0,1-(r/.60)**2)),r*.84*math.sin(t)),'#FFF3D6',gloss=.3)
    croissant3(s.group(-.14,-.22,.20,turn=(0,0,10),scale=1.12))
@product
def pie_slice(s):
    s.view(yaw=-34,pitch=26)
    y=slice3(s,[(.11,'#E2A354',.3),(.46,'#F2882B',.55)])
    s.add(bow(1.40,.155,67,113).flat().at(0,y-.05,.72).dent(lambda X,Y,Z:.018*np.cos(np.arctan2(X,.72-Z)*46),.8),'#EDB568',gloss=.35)
    c=lathe_pts([(.27,0,.07),(.24,.12,.07),(.16,.20,.06),(.04,.32,.03)],.05).dent(lambda x,q,z:.03*np.cos(np.arctan2(z,x)*6+q*10),.7);s.add(c.at(0,y-.01,-.16),'#FFF9EE',gloss=.3)
@product
def berry_cake(s):
    s.view(pitch=24)
    s.add(lathe_pts([(.50,-.86,.03),(1.02,-.76,.03),(1.0,-.70,.03),(.5,-.72)],.02),'#BFE0FF',gloss=.6)
    s.add(drum(.80,.80,.09).at(y=-.34),'#FFF6EA',gloss=.3,wrap=.8,paint=[(rect(9,.07).at(0,-.36),'#F2C98A'),(rect(9,.05).at(0,-.52),'#8D6BF2')])
    def drip(x,y,z):
        a=np.arctan2(x,z);return y-(-.16-.12*np.cos(a*8+.6)-.05*np.cos(a*5))
    s.add(Solid(lambda x,y,z:np.maximum(drum(.835,.84,.10).at(y=-.335).f(x,y,z),-drip(x,y,z)*.62)-.004),'#9A7BF5',gloss=.7)
    for i in range(6):
        a=2*pi*i/6+.3;s.add(lathe_pts([(.17,0,.05),(.13,.10,.05),(.03,.20,.02)],.04).at(.56*math.cos(a),.07,.56*math.sin(a)),'#FFF9F2',gloss=.3)
        berry3(s,.56*math.cos(a+.52),.17,.56*math.sin(a+.52),.13,(-60,20*i,0),'#4A63D0')
    for x,z in ((-.14,.08),(.15,.10),(.0,-.14)):berry3(s,x,.19,z,.165,(-55,x*100,0),'#4F6CDB')
    leaf3(s.group(.02,.26,.0,turn=(-20,0,-50)),.36,.12,'#5DBB46','#B4E37C',.04,.3);leaf3(s.group(-.02,.26,.0,turn=(-20,0,50)),.32,.11,'#5DBB46','#B4E37C',.04,.3)
@product
def pearl_tea(s):
    s.view(pitch=10,roll=-6);tea3(s,fade('#9A5B33','#F0CDA2','y',-.95,-.1),lid=False,straw=TEAL,film='#FF8FA8')
@product
def berry_tea(s):
    s.view(pitch=10,roll=-6);blueberry_tea(s)
@product
def lemon_tea(s):
    s.view(pitch=10,roll=-6)
    def fruit(k):
        for a,y,r in ((-20,-.62,.25),(34,-.30,.26),(-36,-.10,.24)):
            t=math.radians(a);R=.50+.08*(y+.8);lemon3(k.group(R*math.sin(t),y,R*math.cos(t),turn=(-4,a,a)),r,.07)
        for x,y,z,t in ((-.22,.20,.22,(10,30,20)),(.16,.22,.30,(30,-20,-14)),(.04,.20,-.20,(0,50,10))):k.add(box(.26,.24,.26,.06).turn(*t).at(x,y,z),'#E6F5FF',gloss=.9)
        leaf3(k.group(-.14,.26,.10,turn=(0,0,40)),.36,.13,'#5DBB46','#B4E37C',.04,.3)
    tea3(s,fade('#F08A1E','#FFCB45','y',-.9,.2),pearl=False,straw='#2CBF8F',fruit=fruit)
@product
def softserve(s):
    s.view(pitch=10,roll=8)
    grid=Flat(lambda u,v:np.minimum(np.abs(np.sin(u*11+v*10)),np.abs(np.sin(u*11-v*10)))*.09-.019,(-3,-3,3,3))
    s.add(lathe_pts([(.09,-.98,.05),(.53,.02,.03)],.03),'#EBAA58',gloss=.3,wrap=.53,paint=[(grid,'#C98336')])
    s.add(drum(.58,.19,.06).at(y=.04),'#E0983F',gloss=.35)
    coil=[]
    for i in range(61):
        t=i/60;a=-1.9+t*2*pi*3.4;r=.42*(1-t)**.72+.03*t;coil.append((r*math.cos(a),.27+.84*t**.92,r*math.sin(a)))
    s.add(pipe(coil,.245,smooth=False,r1=.05)|lathe_pts([(.46,.12),(.12,.80)],.05),'#FFF8EE',gloss=.45)
@product
def americano(s):
    s.view(pitch=12,roll=-6)
    s.add(cup3(.44,.62,1.42,.05).at(y=-1.0),WHITE,gloss=.35)
    s.add(lathe_pts([(.515,-.62,.02),(.605,.10,.02)],.02),'#8A5638',gloss=.25)
    b=s.group(0,-.27,.60,turn=(-7,0,24));b.add(egg(.17,.23,.07),'#FFE2B8',gloss=.3,paint=[(stroke([(.0,-.24),(.05,-.08),(-.05,.08),(0,.24)],.05,True),'#8A5638')])
    cup_lid3(s,.42,.63,'#3B4B57');s.add(egg(.11,.03,.06).at(.0,.675,.40),'#22303A',gloss=.3)
@product
def latte(s):
    s.view(pitch=48,yaw=-14)
    s.add(lathe_pts([(.50,-.62,.03),(1.06,-.44,.04),(1.05,-.38,.04),(.5,-.52)],.03),'#8CCBF2',gloss=.6)
    g=s.group(0,-.52,0);cup3d(g,'#F7FAFC','#B9773F',r=.76,h=.84)
    h=heart2(.46);art=h.at(0,-.02)-h.scale(.72).at(0,.0).line(.05)
    g.add(drum(.672,.03,.012).at(y=.845*.80+.012),'#B9773F',gloss=.5,wrap='xz',paint=[(disc(.61),'#D2935A'),(art,'#FFF3E0')])
@product
def club(s):
    s.view(yaw=-16,pitch=24);sandwich3(s);s.add(rod((.02,.30,-.10),(.02,.98,-.10),.028),'#E9B878',gloss=.3);s.add(ball(.15).at(.02,.62,-.10),'#8CC24A',gloss=.7);s.add(ball(.05).at(-.03,.62,.04),'#F0483E',gloss=.6)
@product
def cheesecake(s):
    s.view(yaw=-34,pitch=26)
    y=slice3(s,[(.17,'#B97A3E',.2),(.60,'#FFF1C6',.35),(.09,'#F0524A',.75)])
    for a,r,k in ((-9,1.05,.0),(8,.92,.1),(0,1.24,.0)):
        t=math.radians(a);strawberry3(s.group(r*math.sin(t),y+.06,.72-r*math.cos(t),turn=(8,a*4,a*1.2),scale=.21))
    s.add(ball(.10).at(.02,y,.36),'#F0524A',gloss=.8)
@product
def fish_tray(s):
    s.view(yaw=-22,pitch=46)
    o=box(1.96,.40,1.44,.14)-box(1.78,.50,1.26,.11).at(y=.18)
    s.add(o.at(y=-.12),'#8DA3B4',gloss=.65,metal=.12);s.add(box(.12,.09,.56,.04).at(1.03,.02).sym(),'#5F7688',gloss=.6);s.add(box(1.80,.10,1.28,.04).at(y=-.08),'#E0452C',gloss=.85)
    f=s.group(-.04,.06,-.02,turn=(-90,0,8),scale=1.06)
    body=curve([(-.86,-.02),(-.54,.28),(-.04,.38),(.40,.24),(.60,.08),(.60,-.10),(.36,-.26),(-.06,-.37),(-.54,-.30)])
    f.add(puff(curve([(.50,.0),(.70,.24),(.88,.34,1),(.82,.0),(.88,-.34,1),(.68,-.24)]),.07),'#A85A24',gloss=.4);marks=None
    for x in (-.28,-.02,.24):
        q=stroke([(x-.08,-.20),(x+.08,.20)],.075);marks=q if marks is None else marks|q
    f.add(puff(body,.24).at(z=.02),fade('#D07A2E','#F5AE52','y',-.35,.25),gloss=.7,paint=[(marks,'#7A3D18')]);f.add(egg(.06,.06,.03).at(-.60,.06,.18),'#FFF6E2',gloss=.6);f.add(egg(.034,.034,.02).at(-.60,.06,.21),'#3A2A22',gloss=.8)
    for x,z,a in ((-.60,.46,20),(.16,.50,-30),(.66,.40,50),(-.30,-.48,-20),(.44,-.46,30)):s.add(pipe([(-.13,0,.02),(0,.03,-.02),(.14,.0,.03)],.058,r1=.022).turn(y=a).at(x,.03,z),'#FF6A50',gloss=.8)
    for x,z in ((-.22,.50),(.42,.48),(-.70,-.38),(.10,-.50),(.74,-.14)):s.add(coin3(.085,.05,.02).turn(x=-70,y=x*90).at(x,.03,z),'#7CCB4B',gloss=.5)
    for a,x,z in ((-50,-.14,.05),(40,.10,-.04),(100,.02,.10)):leaf3(s.group(x,.32,z,turn=(-80,0,a)),.32,.11,'#4DAF45','#A9E27C',.04,.3)
@product
def crab_dish(s):
    s.view(pitch=30)
    plate3(s.group(0,-.40,.05),1.14)
    crab3(s.group(0,.02,.04,turn=(-24,0,0),scale=.90))
    for x in (-.34,.0,.34):s.add(pipe([(x,.98,-.3),(x+.07,1.13,-.3),(x-.05,1.28,-.3),(x+.02,1.42,-.3)],.042,r1=.026),'#C9DDE9',gloss=.2,glow=.5)
    lemon3(s.group(.70,-.24,.62,turn=(-60,0,0)),.20,.08)
@product
def seafood_noodles(s):
    s.view(pitch=36)
    bowl3(s.group(0,-.74,0),'#3D8BFF',1.02,.78);s.add(drum(.90,.06,.02).at(y=-.10),'#F3B85A',gloss=.7);noodles3(s.group(-.06,-.02,-.02),.74)
    shrimp3(s.group(-.40,.12,.20,turn=(-46,10,10),scale=.98));shrimp3(s.group(.02,.14,-.36,turn=(-40,-10,-30),scale=.86))
    e=s.group(.42,.12,.22,turn=(-58,14,0));e.add(egg(.27,.31,.10),WHITE,gloss=.5);e.add(egg(.15,.16,.07).at(0,-.03,.06),'#FFA426',gloss=.7)
    for x,z,a in ((.50,-.30,-40),(.62,-.16,-66)):leaf3(s.group(x*.6,.08,z,turn=(-50,0,a)),.44,.15,'#4DAF45','#A9E27C',.05,.3)
    for z in (-.10,.06):s.add(rod((.10,.26,-.50+z),(1.32,.62,-.86+z),.038,.05),'#E05A3C',gloss=.4)
@product
def tomato_egg(s):
    s.view(pitch=40)
    plate3(s.group(0,-.22,0),1.06);b=None
    for x,y,z,k in ((-.40,0,.16,.30),(-.04,.06,.36,.32),(.38,0,.20,.30),(.02,.16,-.02,.36),(-.36,.04,-.26,.28),(.36,.04,-.28,.28),(0,0,-.44,.26),(-.62,-.06,0,.20),(.62,-.06,-.02,.20),(.24,-.04,.52,.20),(-.30,-.04,.52,.20)):
        q=egg(k,k*.72,k*.92).at(x,y,z);b=q if b is None else b.blend(q,.05)
    s.add(b.dent(lambda x,y,z:.022*np.sin(x*15+1)*np.sin(z*14+2)+.010*np.sin(x*31)*np.sin(z*29+1),.75),fade('#FFB61F','#FFDA55','y',-.1,.34),gloss=.4)
    for x,y,z,t in ((-.30,.24,.34,(-24,24,8)),(.22,.28,.22,(-18,-30,-14)),(-.10,.34,-.14,(-10,10,4)),(.50,.12,-.06,(-14,-70,-16)),(-.56,.12,-.06,(-14,60,14)),(.10,.12,.60,(-30,-6,-4))):
        w=s.group(x,y,z,turn=t);w.add(egg(.29,.19,.19).meet(behind(0,-.83,.55,.05),.025),'#F0443A',gloss=.8)
        w.add(egg(.245,.15,.15)&behind(0,-.83,.55,.056)&behind(0,.83,-.55,-.02),'#FF7F6E',gloss=.6)
    for i in range(12):
        a=i*2.4;r=.10+.045*i;s.add(coin3(.060,.055,.02).turn(x=-70+i*9,y=i*40).at(r*math.cos(a),.42-.42*r,r*math.sin(a)),'#62BE45',gloss=.4)
@product
def kebab(s):
    s.view(roll=40,yaw=0,pitch=6)
    for j,(y,z) in enumerate(((.38,-.12),(-.38,.14))):
        g=s.group(-.05+.10*j,y,z);it=[]
        for i,k in enumerate('mgmym' if j==0 else 'myrmg'):
            x=-.70+.35*i
            if k=='m':it.append((box(.38,.58,.52,.17).turn(x=14*i).dent(lambda X,Y,Z,i=i:.016*np.sin(X*19+i)*np.sin(Y*18+j)*np.sin(Z*17),.8).at(x),['#A8562B','#B9632F'][i%2],.6))
            else:it.append((box(.18,.62,.56,.08).turn(x=20).at(x),{'g':'#5DBB46','y':'#FFC02E','r':'#F0483E'}[k],.65))
        skewer3(g,it,-1.10,1.20)
@product
def squid(s):
    s.view(roll=40,yaw=0,pitch=6)
    g=s.group(0,0,0,scale=1.0);c='#F28C5A';body=curve([(-.92,0,1),(-.70,.24),(-.24,.38),(.16,.35),(.32,.22),(.32,-.22),(.16,-.35),(-.24,-.38),(-.70,-.24)])
    marks=stripes(.25,.24,18)&rect(.86,.56).at(-.22)
    g.add(rod((-1.35,0),(1.45,0),.050),'#E3B877',gloss=.3)
    g.add(puff(curve([(-.98,.0,1),(-.78,.50),(-.38,.48,1),(-.44,.0),(-.38,-.48,1),(-.78,-.50)]),.09),shade(c,.92),gloss=.6)
    g.add(puff(body,.30),fade('#E0693A','#F9A878','y',-.35,.3),gloss=.75,paint=[(marks,'#A9431F')])
    g.add(egg(.24,.26,.23).at(.42),c,gloss=.6)
    for y in (.13,-.13):g.add(ball(.075).at(.44,y,.20),WHITE,gloss=.8);g.add(ball(.045).at(.45,y,.255),'#2A2A33',gloss=.9)
    for k in (-3,-2,-1,1,2,3):g.add(pipe([(.54,.060*k,.04),(.80,.095*k,.13),(1.0,.15*k,.06),(1.16,.12*k,.11)],.080,r1=.042),[c,'#F9A878'][k%2],gloss=.6)
@product
def beer(s):
    s.view(yaw=0,pitch=14)
    s.add(bow(.36,.095,-96,96).stretch(.92,1.15,1).at(.52,-.14),'#D5EEF8',gloss=.95,clear=.55)
    s.add(drum(.56,1.34,.08).at(-.10,-.24),fade('#F29A12','#FFC93C','y',-.9,.4),gloss=.5,glow=.35)
    for x,y,z in ((-.34,-.5,.42),(-.10,-.20,.54),(.10,-.62,.52),(-.22,.10,.50),(.16,.02,.48),(-.02,-.80,.55)):s.add(ball(.035).at(x,y,z),'#FFF0B8',gloss=.6)
    s.add(drum(.645,1.62,.10).at(-.10,-.20).dent(lambda x,y,z:.028*np.cos(np.arctan2(x+.10,z)*10)*_step(-.86,-.70,y)*(1-_step(.20,.36,y)),.8),'#E4F3FA',gloss=.95,clear=.92)
    f=egg(.62,.20,.62).at(-.10,.62)
    for a in range(9):f=f.blend(ball(.20+.04*(a%3)).at(-.10+.45*math.cos(a*.7),.68+.05*(a%2),.45*math.sin(a*.7)),.06)
    f=f.blend(ball(.30).at(-.10,.82,.0),.10).blend(egg(.12,.24,.12).at(-.40,.44,.52),.10);s.add(f,'#FFFBF2',gloss=.3)
@product
def tshirt(s):
    s.view(yaw=-14,pitch=6)
    s.add(pipe([(0,.62,0),(0,.92,0),(.10,1.04,0),(.02,1.16,0),(-.10,1.08,0)],.038),'#8DA0AE',gloss=.7,metal=.3)
    tee3(s);tag3(s.group(.50,.02,.20,turn=(0,0,-8),scale=.95))
@product
def campchair(s):
    s.view(yaw=30,pitch=14);chair3(s);tag3(s.group(-.76,.28,.42,turn=(0,-30,0),scale=.86))
@product
def windchime(s):
    s.view(yaw=-8,pitch=10)
    s.add(pipe([(-.50,.60,0),(0,1.0,0),(.50,.60,0)],.020,smooth=False)|pipe([(0,.60,.44),(0,1.0,0),(0,.60,-.44)],.020,smooth=False),'#C98F56',gloss=.3);s.add(ball(.07).at(0,1.02),CORAL,gloss=.6)
    s.add(ring(.60,.075).flat().at(y=.56),'#D9A05F',gloss=.4)
    R=[(-.60,.0,-.42,'#FF9E8C','#FFC9B8'),(-.30,.50,-.84,'#8CCBF2','#C9E8FB'),(.04,.58,-.40,'#FFD36B','#FFE9B0'),(.34,.48,-.90,'#B79CF5','#DACBFB'),(.60,.0,-.50,'#5CD0BE','#A9EBDF')]
    for i,(x,z,y,a,b) in enumerate(R):
        s.add(rod((x,.54,z),(x,y+.10,z),.016),'#B9C7D0',gloss=.3)
        for k in range(3):
            q=.34-.20*k
            if q>y+.26:s.add(ball(.062).at(x,q,z),[CORAL,WHITE,TEAL,YELLOW,BLUE][(i+k)%5],gloss=.7)
        scallop3(s.group(x,y,z,turn=(0,-x*30,(-8,6,-4,8,-6)[i]),scale=.27),a,b)
@product
def necklace(s):
    s.view(yaw=-14,pitch=8)
    o=curve([(-.18,.98),(-.24,.70),(-.34,.48),(-.72,.28),(-.84,-.10),(-.62,-.70),(-.30,-.94),(.30,-.94),(.62,-.70),(.84,-.10),(.72,.28),(.34,.48),(.24,.70),(.18,.98),(0,1.02)]).soft(.02)
    s.add(slab(o,.24,.10,.16),'#3C55A8',gloss=.2)
    P=[(-.27,.62,.10),(-.36,.40,.19),(-.43,.14,.25),(-.36,-.14,.285),(-.19,-.35,.30),(0,-.42,.31)];P=P+[(-x,y,z) for x,y,z in P[-2::-1]]
    Q=np.array([[a[k]+(b[k]-a[k])*t/12 for k in range(3)] for a,b in zip(P,P[1:]) for t in range(12)]+[P[-1]]);d=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(Q,axis=0),axis=1))]);n=23
    for i in range(n):
        t=i/(n-1);u=np.array([np.interp(t*d[-1],d,Q[:,k]) for k in range(3)]);s.add(ball(.080-.030*abs(2*t-1)**1.4).at(*map(float,u)),'#FFF6F0',gloss=.95)
    s.add(drop3(.26).at(0,-.62,.31),'#FFC53D',gloss=.8);s.add(ball(.065).at(0,-.64,.40),'#22C3B2',gloss=.95)
@product
def honeypot(s):
    s.view(pitch=12)
    honey3(s.group(-.12,.06,-.05));d=s.group(.46,-.66,.80,turn=(0,0,-30),scale=.92);dipper3(d);s.add(egg(.17,.10,.15).at(.42,-.92,.80),'#FFB020',gloss=.9)
@product
def saucejar(s):
    s.view(pitch=12);sauce3(s.group(-.12,.06,-.05));shrimp3(s.group(.50,-.56,.78,turn=(0,0,-12),scale=1.02))
@product
def postcards(s):
    s.view(yaw=-14,pitch=10)
    def card_(g,sky,low,item):
        g.add(slab(rect(1.56,1.10,.07),.05,.02),WHITE,gloss=.25);g.add(slab(rect(1.40,.94,.04),.03,.01).at(z=.02),sky,gloss=.4,paint=low);item(g)
    card_(s.group(-.24,.34,-.26,turn=(0,0,16)),'#FFB05C',[(half(0,-.10),'#FF7F6E')],lambda g:None)
    card_(s.group(.16,.20,-.12,turn=(0,0,-3)),'#8CD9B4',[(half(0,-.05),'#4DB98A')],lambda g:None)
    def sea(g):
        g.add(slab(poly([(.42,.38),(.62,.38),(.62,.13),(.42,.13)],.01),.03,.008).at(z=.035),CORAL,gloss=.3,paint=[(heart2(.07).at(.52,.255),WHITE)])
    waves=stroke([(-.9,-.27),(-.6,-.20),(-.3,-.27),(0,-.20),(.3,-.27),(.6,-.20),(.9,-.27)],.05,True)
    card_(s.group(.14,-.26,.06,turn=(0,0,-15)),fade('#FFE3A0','#6FC3F7','y',-.1,.5),[(disc(.17).at(-.10,-.02),'#FFFFFF'),(disc(.15).at(-.10,-.02),'#FFB02E'),(half(0,-.06),'#2FA5DB'),(half(0,-.30),'#FBE3AE'),(waves,'#D9F3FF')],sea)
@product
def boards(s):
    s.view(yaw=-16,pitch=10)
    surfboard3(s.group(-.36,.10,-.14,turn=(-6,0,9)),CORAL,YELLOW,'#FFF1D0',l=1.0,w=.34);surfboard3(s.group(.30,.04,.10,turn=(-6,0,-7)),'#22B8E0','#FFFFFF','#FFE28C',l=.96,w=.34)
    sand3(s.group(0,-.88,.06),.86,.62);tag3(s.group(.52,0,.32,turn=(0,0,-6),scale=1.05))
@product
def lesson(s):
    s.view(yaw=-12,pitch=8)
    surfboard3(s.group(-.26,.14,-.34,turn=(0,0,-20)),'#22C3B2',CORAL,'#FFE9A8',l=1.08,w=.42)
    s.add(pipe([(.62,-.12,.40),(.82,.16,.36),(.80,.52,.24),(.54,.66,.14),(.34,.46,.10),(.44,.14,.16)],.055),'#3D8BFF',gloss=.4)
    whistle3(s.group(.30,-.48,.42,turn=(0,-14,-6),scale=.98),'#FFB72E')
@product
def roomkey(s):
    s.view(yaw=-14,pitch=8)
    k=s.group(-.40,.02,.05,turn=(0,0,20),scale=.86);y='#FFBE2E'
    o=((disc(.42).at(0,.56)|rect(.21,1.30,.08).at(0,-.32)|rect(.36,.16,.05).at(-.15,-.84)|rect(.29,.16,.05).at(-.13,-.52)).soft(.018)-disc(.20).at(0,.60))
    k.add(slab(o,.22,.08),y,gloss=.7)
    s.add(ring(.40,.046).turn(y=24,x=-6).at(-.06,.70,.05),'#A9BCC9',gloss=.7,metal=.3)
    t=s.group(.42,-.24,.0,turn=(0,0,-16))
    t.add(slab((rect(.86,1.40,.26).at(0,-.10)-disc(.095).at(0,.42)).soft(.01),.16,.06),TEAL,gloss=.45)
    h=(poly([(-.27,-.02),(0,.24),(.27,-.02)],.05)|rect(.40,.34,.04).at(0,-.17));t.add(slab(h.soft(.008),.06,.02).at(0,-.20,.09),WHITE,gloss=.3);t.add(slab(rect(.12,.18,.03),.04,.012).at(0,-.45,.125),TEAL,gloss=.3)
@product
def tent(s):
    s.view(yaw=-34,pitch=15)
    tri=curve([(-1.02,-.62,1),(-.52,.06),(0,.80,1),(.52,.06),(1.02,-.62,1)]).soft(.012);L=1.62
    s.add(slab(rect(2.40,2.10,.45),.10,.04).flat().at(0,-.68,-.08),'#8FCF5E',gloss=.12)
    s.add(slab(tri,L,.05).at(z=-.10),'#FF8A3D',gloss=.3,wrap='zy',paint=[(rect(.12,9).at(.48,0)|rect(.12,9).at(-.28,0),'#FFB566')])
    z=-.10+L/2;legs=(tri.grow(.035)-tri.grow(-.085)-half(0,-.54)|stroke([(-.96,-.60),(-.86,-.50)],.115)|stroke([(.96,-.60),(.86,-.50)],.115)).soft(.01)
    s.add(slab(legs,.16,.05).at(z=z),'#FFF3E0',gloss=.3)
    door=curve([(-.56,-.66,1),(-.30,-.16),(0,.38,1),(.30,-.16),(.56,-.66,1)])
    s.add(slab(door,.05,.02).at(z=z),'#2F4C6E',gloss=.15)
    flap=curve([(.0,.42,1),(-.14,.20),(-.24,-.02),(-.30,-.24),(-.42,-.64,1),(-.62,-.64,1),(-.42,-.24),(-.24,.10)]).soft(.01)
    s.add(slab(flap,.13,.055).at(z=z+.03).sym(),'#FFB04F',gloss=.3);s.add(rod((-.42,-.24,z+.12),(-.26,-.22,z+.12),.03)|rod((.42,-.24,z+.12),(.26,-.22,z+.12),.03),'#3D8BFF',gloss=.4)
    s.add(rod((-.10,.72,z),(.12,1.02,z),.032)|rod((.10,.72,z),(-.12,1.02,z),.032),'#C98F56',gloss=.3);s.add(rod((0,.80,-.10-L/2),(0,.98,-.10-L/2),.032),'#C98F56',gloss=.3)
@product
def keycard(s):
    s.view(yaw=-20,pitch=14,roll=8)
    s.add(slab(rect(1.34,1.62,.10),.09,.03).at(.0,-.16,-.02),'#FFF1D6',gloss=.25,paint=[(rect(1.16,1.44,.07).at(0,-.16).line(.022),'#E8C27A')])
    c=s.group(.05,.36,.09,turn=(0,0,-8));c.add(slab(rect(1.04,1.56,.13),.07,.03),fade('#2F4C8C','#4B79E0','y',-.7,.7),gloss=.65)
    c.add(slab(rect(1.04,.17),.03,.008).at(0,.44,.025),'#FFC53D',gloss=.6)
    for r in (.10,.21,.32):c.add(slab(bow2(r,-46,46,.062),.05,.018).at(-.14,.04,.04),WHITE,gloss=.4)
    s.add(slab(rect(1.36,.78,.10)-disc(.17).at(0,.40),.07,.03).at(0,-.59,.17),'#FFF7E8',gloss=.25,paint=[(rect(1.18,.60,.07).at(0,-.59).line(.022),'#E8C27A')])
    s.add(puff(star(5,.17,.09,.03).soft(.008),.04).at(0,-.70,.20),'#F2A21F',gloss=.6)
@product
def parasol(s):
    s.view(yaw=0,pitch=-4)
    g=s.group(.06,.10,-.10,turn=(12,0,-16));brolly3(g,CORAL,WHITE,grip=None)
    sand3(s.group(.0,-.92,.10),.92,.60);s.add(puff(star(5,.20,.10,.05).soft(.014),.06).turn(x=-52,y=0,z=14).at(-.44,-.70,.50),'#FF9A3D',gloss=.3)
    bl=s.group(.46,-.56,.42);bl.add(ball(.24),WHITE,gloss=.6,paint=[(Solid(lambda x,y,z:np.cos(np.arctan2(x*.9+y*.4,z)*3)),'#3D8BFF')])
@product
def aquarium(s):
    s.view(yaw=-16,pitch=8)
    s.add(coin3(1.0,.34,.13)-coin3(.80,1,.04),'#22B8A6',gloss=.6);s.add(ball(.062).at(.90,0,.15).spin(8,22.5),'#FFD75E',gloss=.8)
    s.add(coin3(.82,.10,.02).at(z=-.12),fade('#1F6FD8','#6FD0FA','y',-.8,.8),gloss=.3,glow=.5)
    s.add(slab(disc(.80)&half(0,-.50).at(0,0),.16,.05).at(z=-.03),'#F7DFAE',gloss=.1)
    for x,h,c in ((-.50,.46,'#3DBB6C'),(-.38,.32,'#5CD08A'),(.52,.40,'#FF7F9E'),(.62,.26,'#FF9FB6')):s.add(pipe([(x,-.62,-.02),(x+.05,-.62+h*.4,-.02),(x-.05,-.62+h*.75,-.02),(x+.02,-.62+h,-.02)],.055,r1=.035),c,gloss=.4)
    f=s.group(.02,.06,.10,scale=.52);body=curve([(-.88,.02),(-.60,.40),(-.10,.54),(.36,.36),(.62,.12),(.62,-.12),(.34,-.38),(-.10,-.50),(-.60,-.36)])
    f.add(puff(curve([(.50,.02),(.74,.34),(1.02,.42,1),(.96,.02),(1.02,-.40,1),(.74,-.32)]),.10),'#FF8A2B',gloss=.5);f.add(puff(curve([(-.30,.44),(-.10,.78),(.30,.66),(.40,.30)]),.09),'#FF8A2B',gloss=.5);f.add(puff(curve([(-.16,-.40),(.0,-.70),(.28,-.58),(.24,-.26)]),.08),'#FF8A2B',gloss=.5)
    bands=(rect(.24,2).at(-.26)|rect(.22,2).at(.30));f.add(puff(body,.34),'#FF8A2B',gloss=.7,paint=[(bands.grow(.045),'#3A3A44'),(bands,WHITE)])
    f.add(egg(.12,.13,.06).at(-.60,.13,.20),WHITE,gloss=.8);f.add(egg(.07,.08,.05).at(-.62,.13,.25),'#22303A',gloss=.9)
    for x,y,r in ((-.52,.34,.062),(-.60,.52,.044),(-.44,.58,.036)):s.add(ball(r).at(x*.96,y,.02),'#E6F8FF',gloss=.9)
    s.add(slab(bow2(.66,118,158,.07),.02,.006).at(z=.17),WHITE,gloss=.2,clear=.45)
@product
def cinema(s):
    s.view(yaw=0,pitch=14)
    g=s.group(-.14,0,0,turn=(0,-14,0));g.add(cup3(.46,.66,1.18,.05).at(y=-1.0),WHITE,gloss=.3,wrap=.6,paint=[(stripes(.314,.5),'#F2504A')]);rng=np.random.default_rng(8)
    pts=[(r*math.cos(a),y,r*math.sin(a)) for n,r,y in ((9,.56,.22),(7,.40,.40),(4,.20,.56)) for a in np.linspace(0,2*pi,n,endpoint=False)]+[(0,.62,0),(0,.30,0)]
    for i,(x,y,z) in enumerate(pts):
        q=None
        for j in range(4):
            v=rng.normal(size=3);v/=np.linalg.norm(v);b=ball(.125).at(*(.085*float(t) for t in v));q=b if q is None else q.blend(b,.02)
        g.add(q.at(x,y,z),['#FFF6DC','#FFE9B0','#FFF1CC'][i%3],gloss=.2)
    t=s.group(.40,-.46,.74,turn=(-6,0,16),scale=.62);b=(rect(1.70,.96,.14)-disc(.16).at(-.85)-disc(.16).at(.85)).soft(.014)
    t.add(slab(b,.13,.05),'#FFC02E',gloss=.45,paint=[(Flat(lambda x,y:np.maximum(np.abs(x-.40)-.02,np.abs(y/.17-np.round(y/.17))*.17-.045),(-1,-1,1,1)),'#FFEBB0')])
    t.add(slab(poly([(.24,0),(-.14,.22),(-.14,-.22)],.06),.09,.03).at(-.20,0,.08),'#F2504A',gloss=.5)
@product
def ferris(s):
    s.view(yaw=-22,pitch=8)
    for z in (.36,-.36):s.add(pipe([(-.52,-1.06,z*1.15),(0,.10,z),(.52,-1.06,z*1.15)],.066,smooth=False),WHITE,gloss=.5)
    s.add(slab(rect(1.60,1.10,.20),.13,.05).flat().at(0,-1.12),'#22B8A6',gloss=.4)
    for z in (.15,-.15):
        s.add(ring(.78,.048).at(0,.10,z),'#4B8DF8',gloss=.6);s.add(rod((.06,0),(.78,0),.024).spin(8,0).at(0,.10,z),'#9CCBFF',gloss=.5)
    s.add(coin3(.16,.84,.05).at(0,.10),CORAL,gloss=.6);s.add(puff(star(5,.13,.07,.02).soft(.006),.03).at(0,.10,.43),YELLOW,gloss=.5)
    for i in range(8):
        a=math.radians(22.5+45*i);x,y=.80*math.cos(a),.10+.80*math.sin(a);c=[CORAL,YELLOW,'#2CCB8E','#A98BFF'][i%4]
        s.add(rod((x,y,-.20),(x,y,.20),.035),'#5C7384',gloss=.4)
        s.add(box(.33,.29,.50,.095).at(x,y-.15),c,gloss=.5,paint=[(rect(.23,.115,.04).at(x,y-.115),'#E6F6FF')])
@product
def angling(s):
    s.view(yaw=-8,pitch=6)
    s.add(pipe([(-.90,-.92,0),(-.52,-.20,0),(-.04,.54,0),(.36,.88,0),(.74,.86,0)],.078,r1=.030),'#3D8BFF',gloss=.6)
    s.add(rod((-.96,-1.02),(-.70,-.54),.130,.11),'#5C7384',gloss=.4);s.add(coin3(.23,.24,.07).at(-.52,-.38,.10),YELLOW,gloss=.6);s.add(rod((-.52,-.38,.24),(-.34,-.50,.28),.038),'#C3D2DC',gloss=.6);s.add(ball(.062).at(-.33,-.51,.30),CORAL,gloss=.5)
    s.add(rod((.74,.86),(.74,.42),.016),'#9FB4C3',gloss=.3);s.add(egg(.12,.15,.12).at(.74,.34),WHITE,gloss=.6,paint=[(half(0,.34).flop().at(0,.68),'#F2504A')])
    fish3(s.group(.34,-.40,.20,turn=(0,10,-52),scale=.76),'#FF8A4D','#FFE3C9','#FFC53D')
@product
def ebike(s):
    s.view(yaw=24,pitch=8);ebike3(s)
@product
def cola(s):
    s.view(pitch=14,roll=-8)
    p=[(.42,-1.0),(.50,-.90),(.50,.76),(.40,.92),(.42,.98)]
    s.add(lathe_pts([(.40,-1.0,.04),(.54,-.88,.08),(.54,.74,.10),(.43,.93,.04)],.05),'#EE3F3A',gloss=.75,wrap=.54,paint=[(stroke([(-1.7,-.5),(-1.2,.1),(-.7,-.30),(-.2,-.28),(.3,.22),(.8,.30),(1.3,-.3),(1.7,-.5)],.24,True),WHITE),(stroke([(-1.7,-.76),(-1.2,-.16),(-.7,-.56),(-.2,-.54),(.3,-.04),(.8,.04),(1.3,-.56),(1.7,-.76)],.06,True),'#FFD5D0')])
    s.add(ring(.43,.035).flat().at(y=.94)|ring(.41,.035).flat().at(y=-1.0),'#D5DEE5',gloss=.8,metal=.35);s.add(drum(.41,.04,.01).at(y=.92),'#B9C7D0',gloss=.7,metal=.3)
    s.add(slab(oval(.13,.19)-oval(.07,.08).at(0,-.07),.035,.012).flat().at(0,.965,.04),'#E9EFF3',gloss=.7,metal=.2)
    for a,y,r in ((-30,.42,.045),(-46,.10,.035),(34,-.40,.045),(10,.54,.035),(-14,-.62,.04)):
        t=math.radians(a);s.add(ball(r).at(.545*math.sin(t),y,.545*math.cos(t)),'#FFC9C4',gloss=.95)
@product
def coconut(s):
    s.view(pitch=24)
    g=s.group(-.20,.04,-.18);g.add(egg(.74,.76,.72).meet(above(-.68),.06)&Solid(lambda x,y,z:y-.48),fade('#4FA83C','#8FD254','y',-.7,.5),gloss=.4)
    g.add(drum(.50,.10,.03).at(y=.47),'#F3F0DC',gloss=.3);g.add(drum(.33,.12,.03).at(y=.48),'#DDF1F7',gloss=.8)
    g.add(rod((.06,.40,0),(.34,1.20,-.10),.065),CORAL,gloss=.5)
    h=s.group(.50,-.42,.54,turn=(-30,-16,0),scale=1.12);nut=(ball(.46)&Solid(lambda x,y,z:z-.05)).carve(ball(.315).at(z=.10),.03)
    h.add(nut,'#8A5638',gloss=.2,paint=[(ball(.405).at(z=.03),'#FFFDF6')])
@product
def corn(s):
    s.view(roll=-38,yaw=0)
    def kern(x,y,z):
        a=np.arctan2(x,z)*14/(2*pi);r=np.round(a);v=y/.128+.5*(r%2);return a-r,v-np.round(v),r,np.round(v)
    body=lathe(curve([(0,1.04),(.20,.90),(.34,.50),(.37,.0),(.33,-.44),(.0,-.60),(-.33,-.44),(-.37,.0),(-.34,.50),(-.20,.90)]))
    def bump(x,y,z):
        u,v,_,_=kern(x,y,z);return .040*np.sqrt(np.maximum(1-(u*u+v*v)*3.4,0))-.010
    char=Solid(lambda x,y,z:np.where(np.mod(np.sin(kern(x,y,z)[2]*12.9+kern(x,y,z)[3]*78.2)*43758.5,1.)<.13,-1.,1.))
    s.add(body.dent(bump,.7),'#FFC72E',gloss=.6,paint=[(char,'#D9862B')])
    s.add(rod((0,-.5),(0,-1.18),.055),'#E3B877',gloss=.3)
    for a,x in ((26,.12),(-26,-.12),(4,.0)):leaf3(s.group(x,-.72,.10 if a==4 else .02,turn=(-6 if a==4 else 0,0,-a)),.92 if a!=4 else .62,.22,'#7CC24A','#B9E880',.06,.35)
@product
def smoothie(s):
    s.view(pitch=10)
    def glass(p):p=[(*p[0],1)]+p[1:];return lathe(curve([(-q[0],*q[1:]) for q in p[::-1]]+p))
    s.add(glass([(.52,.30),(.45,.06),(.39,-.16),(.45,-.42),(.37,-.64),(.14,-.72)]),fade('#FF6F8E','#FFC24A','y',-.68,.24),gloss=.5)
    s.add(glass([(.66,.56),(.60,.36),(.51,.06),(.45,-.16),(.51,-.44),(.42,-.72),(.14,-.82)]),'#EAF6FB',gloss=.95,clear=.92)
    s.add(lathe_pts([(.46,-1.0,.05),(.44,-.91,.04),(.12,-.86,.04),(.15,-.76,.02)],.03),'#CFE8F3',gloss=.9,clear=.45)
    f=egg(.58,.21,.58).at(y=.46).blend(egg(.40,.19,.40).at(y=.66),.05).blend(ball(.17).at(.02,.82),.06);s.add(f,'#FFF9F0',gloss=.3)
    s.add(rod((.14,.5,-.05),(.40,1.10,-.14),.08),'#22B8A6',gloss=.5);strawberry3(s.group(-.18,.86,.16,turn=(150,0,14),scale=.26))
    lemon3(s.group(.58,.56,.12,turn=(0,-24,0),scale=1.),.29,.09)
@product
def doughnut(s):
    s.view(pitch=42,yaw=-10)
    s.add(ring(.62,.36,.34).flat(),'#E3A255',gloss=.35)
    def drip(x,y,z):
        a=np.arctan2(z,x);return -(y+.02+.055*np.sin(a*7)+.035*np.sin(a*4+1))
    s.add(ring(.62,.385,.365).flat().meet(Solid(lambda x,y,z:drip(x,y,z)*.8),.05),'#FF7FA3',gloss=.8);rng=np.random.default_rng(5);n=0
    for i in range(60):
        a=i*2.39996;r=.42+.42*rng.random();h=.365*math.sqrt(max(0,1-((r-.62)/.385)**2))
        if h<.22:continue
        n+=1;x,z=r*math.cos(a),r*math.sin(a);t=rng.random()*pi;dx,dz=.055*math.cos(t),.055*math.sin(t);s.add(rod((x-dx,h+.012,z-dz),(x+dx,h+.012,z+dz),.028),[YELLOW,WHITE,'#5AC8FA','#7B61E8','#34D399'][n%5],gloss=.4)
        if n>25:break
@product
def chicken(s):
    s.view(pitch=16)
    for x,z,a,k in ((-.40,-.10,16,.82),(.42,-.12,-18,.82),(.0,-.26,2,.86),(-.16,.20,150,.70),(.24,.22,206,.70)):drumstick3(s.group(x,.46 if abs(a)<90 else .30,z,turn=(0,a*2,a),scale=k))
    s.add(cup3(.50,.72,1.10,.05).at(y=-1.0)-cup3(.42,.64,1.2,.05).at(y=-.80),WHITE,gloss=.35,wrap=.64,paint=[(stripes(.402,.5),'#F2504A')]);s.add(ring(.71,.045).flat().at(y=.10),WHITE,gloss=.4)
    s.add(coin3(.27,.07,.03).turn(x=-10).at(0,-.42,.66),YELLOW,gloss=.5);d=s.group(0,-.42,.72,turn=(-10,0,40),scale=.22);d.add(slab((oval(.36,.5).at(0,-.1)|rect(.20,.7,.08).at(0,.45)|disc(.15).at(-.09,.82)|disc(.15).at(.09,.82)).soft(.03),.16,.06),'#B5541F',gloss=.4)

# ---------------------------------------------------------------- 9. sheets
def bleed(c):
    """Give fully transparent pixels the colour of the nearest edge, so filtering never pulls in black."""
    rgb,a=c[...,:3].copy(),c[...,3];w=(a>.02).astype(float);rgb*=w[...,None];level=[(rgb,w)]
    while min(w.shape)>1:
        h,k=(v//2*2 for v in w.shape)
        rgb=sum(rgb[i:h:2,j:k:2] for i in (0,1) for j in (0,1));w=sum(w[i:h:2,j:k:2] for i in (0,1) for j in (0,1))
        level.append((rgb,w))
    fill=level[-1][0]/max(float(level[-1][1].max()),1e-6)
    for rgb,w in reversed(level[:-1]):
        up=np.repeat(np.repeat(fill,2,0),2,1);up=np.pad(up,((0,w.shape[0]-up.shape[0]),(0,w.shape[1]-up.shape[1]),(0,0)),mode='edge')
        fill=np.where(w[...,None]>0,rgb/np.maximum(w[...,None],1e-6),up)
    return np.concatenate([np.where(a[...,None]>.02,c[...,:3],fill),a[...,None]],-1)
def cell_file(sheet,i):return REVIEW/'cells'/f'{sheet}_{i:02d}.png'
def work(job):
    sheet,i,aa=job;t=time.time();fn=SHEETS[sheet][i]
    im=Image.fromarray(np.rint(bleed(paint_cell(fn,aa))*255).astype(np.uint8),'RGBA')
    im.save(cell_file(sheet,i));return sheet,i,fn.__name__,time.time()-t
def shrink(im,size):
    """What the interface shows: box-filtered mip levels blended the way the engine blends them."""
    a=np.asarray(im).astype(float)/255;a[...,:3]*=a[...,3:];mips=[a]
    while mips[-1].shape[0]>6:
        b=mips[-1];mips.append((b[::2,::2]+b[1::2,::2]+b[::2,1::2]+b[1::2,1::2])/4)
    lod=max(0.,math.log2(CELL/size));lo=int(lod);t=lod-lo
    def look(b):
        n=b.shape[0];u=np.clip((np.arange(size)+.5)/size*n-.5,0,n-1.001);i=u.astype(int);f=u-i
        b=b[i]*(1-f)[:,None,None]+b[i+1]*f[:,None,None];return b[:,i]*(1-f)[None,:,None]+b[:,i+1]*f[None,:,None]
    return look(mips[lo])*(1-t)+look(mips[min(lo+1,len(mips)-1)])*t if t else look(mips[lo])
BACK={'white':'#FFFFFF','dark':'#1D2B35','green':'#5FA557'}
def board(items,size,back,columns,gap=8,label=False):
    """Contact sheet of finished cells on one background."""
    step=size+gap;foot=13 if label else 0;rows=-(-len(items)//columns);bg=np.array(_rgb(BACK[back]))
    a=np.empty((rows*(step+foot)+gap,columns*step+gap,3));a[:]=bg
    for k,(_,_,im) in enumerate(items):
        y,x=gap+k//columns*(step+foot),gap+k%columns*step;c=shrink(im,size)
        a[y:y+size,x:x+size]=c[...,:3]+a[y:y+size,x:x+size]*(1-c[...,3:])
    out=Image.fromarray(np.rint(np.clip(a,0,1)*255).astype(np.uint8))
    if label:
        pen=ImageDraw.Draw(out);ink='#5F707B' if back=='white' else '#E4ECF1'
        for k,(sheet,i,_) in enumerate(items):
            pen.text((gap+k%columns*step+size/2,gap+k//columns*(step+foot)+size+6),f'{i} {SHEETS[sheet][i].__name__}',fill=ink,anchor='mm')
    return out
def stack(images,back='#FFFFFF'):
    w=max(i.width for i in images);out=Image.new('RGB',(w,sum(i.height for i in images)),back);y=0
    for i in images:out.paste(i,(0,y));y+=i.height
    return out
def beside(images,back='#FFFFFF'):
    out=Image.new('RGB',(sum(i.width for i in images),max(i.height for i in images)),back);x=0
    for i in images:out.paste(i,(x,0));x+=i.width
    return out
def closeup(items,name='look.png'):
    """One picture to judge a handful of cells: large on white and navy, then at both small sizes."""
    rows=[board(items,160,b,8,label=b=='white') for b in ('white','dark')]+[board(items,64,b,16,6) for b in BACK]
    tiny=beside([board(items,24,b,8,6) for b in BACK]);rows.append(tiny.resize((tiny.width*2,tiny.height*2),Image.Resampling.NEAREST))
    stack(rows).save(REVIEW/name)
def load(sheet):
    return [(sheet,i,Image.open(cell_file(sheet,i)).convert('RGBA')) for i in range(len(SHEETS[sheet])) if cell_file(sheet,i).exists()]
def assemble(sheet):
    items=load(sheet);n=len(SHEETS[sheet])
    if len(items)<n:print(f'{sheet}: {n-len(items)} cells missing, sheet not written');return
    page=Image.new('RGBA',(COLUMNS*CELL,-(-n//COLUMNS)*CELL),(255,255,255,0))
    for _,i,im in items:page.paste(im,(i%COLUMNS*CELL,i//COLUMNS*CELL))
    page.save(OUT/f'{sheet}.png',optimize=True)
    for back in BACK:
        board(items,160,back,8,label=True).save(REVIEW/f'{sheet}_160_{back}.png')
        board(items,64,back,16).save(REVIEW/f'{sheet}_64_{back}.png')
        board(items,24,back,24).save(REVIEW/f'{sheet}_24_{back}.png')
    print(f'{sheet}.png {page.size[0]} x {page.size[1]}, {n} cells')
def overview():
    """Everything on one page, the quickest way to compare weight and colour across the sheets."""
    items=[c for k in SHEETS for c in load(k)]
    for back in ('white','dark'):board(items,96,back,15,gap=6).save(REVIEW/f'Everything_96_{back}.png')
def main():
    ap=argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--only',default='',help='comma separated names, Sheet:number or Sheet:from-to')
    ap.add_argument('--draft',action='store_true',help='fast preview in Saved/Icons/look.png, sheets untouched')
    ap.add_argument('--look',default='look.png');ap.add_argument('--workers',type=int,default=3);ap.add_argument('--quiet',action='store_true')
    ap.add_argument('--list',action='store_true',help='print sheet, cell number and name of every picture')
    o=ap.parse_args();(REVIEW/'cells').mkdir(parents=True,exist_ok=True)
    if o.list:
        for k,v in SHEETS.items():
            for i,f in enumerate(v):print(k,i,f.__name__)
        return
    every=[(k,i) for k,v in SHEETS.items() for i in range(len(v))];jobs=[]
    for w in filter(None,(v.strip() for v in o.only.split(','))):
        if ':' in w:
            k,r=w.split(':');a,_,b=r.partition('-');jobs+=[(k,i) for i in range(int(a),int(b or a)+1) if i<len(SHEETS[k])]
        elif w in SHEETS:jobs+=[j for j in every if j[0]==w]
        else:
            hit=[j for j in every if SHEETS[j[0]][j[1]].__name__==w]
            if not hit:sys.exit(f'no picture called {w}')
            jobs+=hit
    jobs=list(dict.fromkeys(jobs)) if o.only else every
    aa=2 if o.draft else 4;t=time.time()
    with ProcessPoolExecutor(max(1,min(o.workers,len(jobs)))) as pool:
        for sheet,i,name,dt in pool.map(work,[(*j,aa) for j in jobs]):
            if not o.quiet:print(f'{sheet} {i:02d} {name} {dt:.1f}s',flush=True)
    print(f'{len(jobs)} pictures in {time.time()-t:.0f}s')
    if o.only:
        items=[(k,i,Image.open(cell_file(k,i)).convert('RGBA')) for k,i in jobs]
        for n in range(0,len(items),16):closeup(items[n:n+16],o.look if n==0 else o.look.replace('.png',f'_{n//16+1}.png'))
    if not o.draft:
        for sheet in dict.fromkeys(k for k,_ in jobs):assemble(sheet)
        overview()
if __name__=='__main__':main()
