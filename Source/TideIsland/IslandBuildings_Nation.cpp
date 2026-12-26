#include "IslandBuildings.h"
#include "IslandSim.h"

namespace Tide::Clay::Kit
{
// A tidy block in the colour of its plan, one to three storeys, sized to the lot. Water lots get a deck on piles, quays a wall down to the sea bed.
void PlainBlock(FSite& S)
{
    Batch& M=S.M;const auto& Plan=Plans[S.Kind];const C Paint=Plan.Tint;const bool Water=Plan.Site==OnWater,Quay=Plan.Site==OnQuay;
    const double X=S.HX-7,Y=S.HY-7;constexpr double F=10,High=116;
    if(S.Kind==Landfill||S.Kind==SeaWall||S.Kind==Mangrove)
    {
        const FSkin Rock0(M,ESurf::Concrete);const double Up=S.Kind==Landfill?FMath::Lerp(-120.,16.,S.Done()?1.:S.Grow):34;
        for(int I=0;I<9;++I){const double A=(I%3-1)*150.+S.R(I)*40-20,B=(I/3-1)*150.+S.R(I+9)*40-20;M.Oval(V(A,B,Up-60),V(92,86,64),S.Kind==Mangrove?C(0x4a8f5f):S.Kind==Landfill?C(0xe0cfa0):C(0xa8adb0),9,5,.14);}
        return;
    }
    if(Water){for(double A:{-1.,1.})for(double B:{-1.,1.})Rod(M,V(A*(X-40),B*(Y-40),-240),V(A*(X-40),B*(Y-40),6),9,0x8a6a4a,6);Deck(S,V(-X,-Y,-6),V(X,Y,0),Decking);}
    else if(Quay){const FSkin Wall0(M,ESurf::Concrete);RoundBox(M,V(-X,-Y,-230),V(X,Y,0),10,3,0xa9afb2,0xc3c9cb);}
    else Pavement(S,-X,X,-Y,Y,0xd9ddde,0xcdd3d5,1,56);
    const int Floors=S.Level+(Plan.Group==1?1:0);const double Front0=FMath::Min(140.,S.HX*.42),X0=-S.HX+Front0,X1=S.HX-24,W=S.HY-26,Top=F+Floors*High+10;S.Reach(Top);
    Footing(S,V(X0,-W,F),V(X1,W,F),5);
    for(int I=0;I<Floors;++I)
    {
        const double Z=F+I*High;if(!S.Done()&&I&&S.Grow<double(I)/Floors)break;
        FMass Q(V(X0,-W,Z),V(X1,W,Z+High+(I==Floors-1?10:0)),EWall::Render,I?C(White):Mix(Paint,White,.35),Ink);Q.Round=14;
        const int Across=FMath::Max(1,int(W*2/118));for(int B=0;B<Across;++B){const double At=-W+W*2*(B+.5)/Across;if(!I&&B==Across/2)Q.Holes[Front].Add({At,0,82,96,EHole::GlassDoor});else Q.Holes[Front].Add({At,34,64,58});Q.Holes[Back].Add({At,34,60,54});}
        const int Deep=FMath::Max(1,int((X1-X0)/124));for(int D:{Left,Right})for(int B=0;B<Deep;++B)Q.Holes[D].Add({X0+(X1-X0)*(B+.5)/Deep,34,60,54});
        Raise(S,Q);
    }
    if(!S.Done())return;
    Parapet(S,V(X0,-W,0),V(X1,W,Top),9,White,Paint,0xccd3d4,14);RoofGear(S,V(X0+30,-W+30,Top-8),V(X1-20,W-30,Top-8),3,FMath::Min(9,2+Plan.Wide*Plan.Deep));
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,Top),Front);LightBox(S,Fr,Fr.Map(0),High+6,FMath::Min(200.,W*1.1),34,Paint,White);
    S.Lamp(V(X0-70,0,130),LampWarm,1.1);
}
}
