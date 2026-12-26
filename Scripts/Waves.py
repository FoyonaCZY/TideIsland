"""The swell that both the sea and the beach know about, so waterline, foam and wet sand agree.

HLSL for a Shade.block. Needs P (world position), Coast (tiles from the mean waterline, positive on land), Clock and Wind.
Gives  swellTall   height of the wave here in cm
       swellPhase  a crest passes when sin(swellPhase) is 1, waves roll towards the land
The sea adds swellTall*sin(swellPhase) to its surface. On the beach the same number says how far the water runs up.
"""
WAVES = """
float swellRoam=T.n2(P.xy*.00085)-.5;
float swellPhase=Clock*1.02-Coast*3.3+swellRoam*7.5;
float swellTall=lerp(3.6,9.,saturate((Wind.z-.7)/1.9))*exp(min(Coast,0.)*.30)*(.74+.26*sin(Clock*.23+swellRoam*9.));
"""
# Threads of foam around round holes: 0 in a hole, 1 on a thread. q in cells.
LACE = """
struct FLace
{
    float at(float2 q)
    {
        float2 i=floor(q),f=q-i;float a=9.,b=9.;
        [unroll] for(int y=-1;y<=1;y++)[unroll] for(int x=-1;x<=1;x++)
        {
            float2 o=float2(x,y);int2 k=int2(i+o);
            uint n=asuint(k.x)*1973u+asuint(k.y)*9277u+77u;n=(n<<13u)^n;n=n*(n*n*15731u+789221u)+1376312589u;
            float2 r=o+float2(float(n&0xffffu),float((n>>12u)&0xffffu))/65535.*.86+.07-f;float d=dot(r,r);
            if(d<a){b=a;a=d;}else if(d<b)b=d;
        }
        return 1.-smoothstep(.03,.26,sqrt(b)-sqrt(a));
    }
};
FLace L;
"""
