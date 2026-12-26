#pragma once
#include "IslandPose.h"

// Soft vinyl shapes for people and the things they hold. Bodies are in IslandCreature.cpp, things to hold in IslandAmbientArt.cpp.
// Nearly everything is a loft: a few hoops with a smooth skin over them, so one description serves every level of detail.
namespace Tide::Folk
{
// Joints of the adult reference, at rest: arms hanging, feet apart. S is -1 for the left side, +1 for the right.
namespace Rest
{
inline const V Hip(0,0,70),Belt(0,0,81),Rib(0,0,89),Nape(-1,0,115.5),Atlas(-1,0,123),Face(2,0,152),Knot(-20,0,160);
inline V Shoulder(int S){return V(-.5,S*20.5,107.5);}
inline V Elbow(int S){return V(-1.5,S*27.5,86.5);}
inline V Wrist(int S){return V(1.5,S*30.5,66);}
inline V Palm(int S){return V(3.2,S*31.2,58.5);}
inline V Thigh(int S){return V(0,S*9.4,68);}
inline V Knee(int S){return V(1.4,S*9.9,38.5);}
inline V Ankle(int S){return V(-1.5,S*10.4,8);}
}
struct FHoop
{
    V At=V::ZeroVector;double Front=1,Back=1,Side=1; // centre, then radii forwards, backwards and to both sides
    double Pow=2;                                    // 2 round, 4 nearly a box
    double Ink=1,Open=1;                             // brightness and ambient occlusion
    bool Hard=false;                                 // crease
    V Ahead=V::ZeroVector;                           // which way Front points, zero takes the loft's own
};
using FHoops=TArray<FHoop,TInlineAllocator<16>>;
using FRigger=TFunction<FRig(const V&)>;

FHoop HoopAt(TConstArrayView<FHoop> H,double Z);     // the surface between upright hoops, for things that lie on it
V OnHoop(const FHoop& H,double Angle,double Lift=0); // 0 is the front, positive turns towards +Y
FHoops Dome(FHoops H,double High,bool AtEnd=true);   // rounds off one end
inline FHoop Disc(V At,double R,double Ink=1,double Open=1,bool Hard=false){FHoop H;H.At=At;H.Front=H.Back=H.Side=R;H.Ink=Ink;H.Open=Open;H.Hard=Hard;return H;}
inline FHoop Hoop(V At,double Front,double Back,double Side,double Pow=2,double Ink=1,double Open=1,bool Hard=false)
{
    FHoop H;H.At=At;H.Front=Front;H.Back=Back;H.Side=Side;H.Pow=Pow;H.Ink=Ink;H.Open=Open;H.Hard=Hard;return H;
}

class FMold
{
public:
    FPart& Out;
    const int Lod;
    int Slot=Fixed;                      // whose paint. Fixed uses Ink as it is, the others multiply it
    C Ink=0xffffff;
    ESurf Surf=ESurf::Cloth;
    double Open=1,Sway=0;
    FRigger Rig;
    FTransform Frame=FTransform::Identity;
    TFunction<V(const V&)> Squeeze;      // last word on where a vertex goes, for hair that has to fit under a hat
    FMold(FPart& P,int L):Out(P),Lod(L){}

    FMold& Paint(int S,C K=0xffffff){Slot=S;Ink=K;return *this;}
    FMold& Made(ESurf S){Surf=S;return *this;}
    FMold& On(EBone Bone){Rig=[Bone](const V&){FRig R;R.A=R.B=R.D=Bone;return R;};return *this;}
    FMold& On(FRigger R){Rig=MoveTemp(R);return *this;}
    bool Fine()const{return Lod==0;}     // small details only for conversations
    bool Near()const{return Lod<2;}
    int Around(int Full)const{return Lod==0?Full:Lod==1?FMath::Max(6,Full*5/9):FMath::Max(4,Full*3/10);}
    int Along(int Full)const{return Lod==0?Full:Lod==1?FMath::Max(1,(Full+1)/2):1;}

    void Loft(TConstArrayView<FHoop> H,int Sides=16,int Rows=3,V Ahead=V::ForwardVector);
    void Loft(std::initializer_list<FHoop> H,int Sides=16,int Rows=3,V Ahead=V::ForwardVector){Loft(MakeArrayView(H.begin(),int32(H.size())),Sides,Rows,Ahead);}
    // Part of a loft between two angles in degrees, as a slab with soft edges: aprons, open jackets, pockets, straps.
    void Shell(TConstArrayView<FHoop> H,double From,double To,double Thick,int Sides=12,int Rows=2,V Ahead=V::ForwardVector);
    void Patch(TConstArrayView<FHoop> Body,double From,double To,double Low,double High,double Lift,int Sides=5); // lies on an upright loft
    void Ball(V At,V R,int Sides=10,int Rings=6,FRotator Turn=FRotator::ZeroRotator);
    void Cord(TConstArrayView<V> Path,double R0,double R1=-1,int Sides=6,int Rows=2);
    void Cord(std::initializer_list<V> Path,double R0,double R1=-1,int Sides=6,int Rows=2){Cord(MakeArrayView(Path.begin(),int32(Path.size())),R0,R1,Sides,Rows);}
    // A lock of hair: flat side against the head, thickest in the middle, pointed at the end.
    void Lock(TConstArrayView<V> Path,double Wide,double Thick,double Tip=.15,V Middle=Rest::Face,int Sides=7,int Rows=3,double Root=.55);
    void Lock(std::initializer_list<V> Path,double Wide,double Thick,double Tip=.15,V Middle=Rest::Face,int Sides=7,int Rows=3,double Root=.55)
    {Lock(MakeArrayView(Path.begin(),int32(Path.size())),Wide,Thick,Tip,Middle,Sides,Rows,Root);}
    void Block(V At,V Size,double Bevel=1,FRotator Turn=FRotator::ZeroRotator);
    void Grid(TConstArrayView<V> Points,TConstArrayView<double> Light,TConstArrayView<double> Clear,int Rows,int Columns,bool Closed); // any sheet of points, one extra point in front closes the top
    // Cloth and hair after the loft: every point from here on moves along its normal by what Push says, valleys darken, the light follows.
    struct FMark {int Point,Corner;};
    FMark Mark()const{return {Out.Points.Num(),Out.Faces.Num()};}
    void Press(FMark From,TFunctionRef<double(const V&)> Push);
private:
    int Add(const V& At,double Light,double Clear);
    void Face(int A,int B,int D){if(A!=B&&B!=D&&A!=D){Out.Faces.Add(A);Out.Faces.Add(B);Out.Faces.Add(D);}}
    void Finish(int Point,int Corner);
};

// Bones for the usual places.
FRig TorsoRig(const V& A);
FRig NeckRig(const V& A);
FRigger ArmRig(int Side);
FRigger LegRig(int Side);
FRig SkirtRig(const V& A);

// Things to hold, built around the grip: origin in the palm, +Z up along the thing, +X away from the body.
void BuildHold(FMold& M,EHold Thing);
}
