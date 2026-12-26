#pragma once
#include "IslandClay.h"

struct FTIPerson;
struct FTIGuest;

// People: one skeleton, one box of body parts and clothes, two ways to draw them.
//   DrawCharacter(Batch,Look,Pose,At)  on the CPU, for portraits, menus, festivals, anything that already has a Batch
//   UIslandCrowd (IslandCrowd.h)       hundreds of them as instances, bent in the vertex shader (Scripts/Materials/crowd.py)
// Both bend the same vertices with the same bones, so nobody changes shape between the two.
// A figure stands on Z=0, faces local +X and has its right hand at +Y. The adult reference is 190 tall, 2.8 heads.
//
//   Folk::FLook Look=Folk::LookOf(Resident,WorkplaceKind);          // or LookOf(Guest,Member), PlayerLook(...), Uniform(Look,Kind)
//   Folk::FPose Pose=Folk::Act(Folk::EAct::Photo,Time,Seed);        // or Folk::Walk(...), then change any joint by hand
//   Folk::DrawCharacter(Batch,Look,Pose,FTransform(FRotator(0,Yaw,0),Where));
namespace Tide::Folk
{
using Clay::V;
using Clay::P;
using Clay::C;
using Clay::ESurf;

// ---------------------------------------------------------------- what somebody wears
enum class EHair : uint8 {Bald,Crop,Quiff,Fade,Curtain,Bob,Long,Ponytail,Bun,Twins,Perm,Wavy,Pixie,Thin,Count};
enum class ETop : uint8 {Tee,Stripe,Print,Polo,Shirt,Hoodie,Jacket,Cardigan,Tank,Track,Cook,LabCoat,Puffer,Aloha,Raincoat,Count};
enum class ELow : uint8 {Trousers,Jeans,Track,Shorts,Skirt,Midi,Count};
enum class EShoe : uint8 {Sneaker,Slide,Boot,Loafer,Bare,Count};
enum class EHat : uint8 {None,Cap,CapBack,Bucket,Beanie,Visor,Helmet,Toque,Headphones,Hood,Count};
enum class EOver : uint8 {None,Apron,Vest,Bib,Lanyard,Count};
enum class EWear : uint8 {None,Round,Square,Shades,Pencil,Flour,Count};                    // on the face or behind the ear
enum class EBag : uint8 {None,Backpack,Tote,Sling,Camera,Ring,Count};
enum class EHold : uint8 {None,Phone,Tea,Coffee,IceCream,Skewer,Beer,ShopBag,PaperBag,Camera,Gimbal,Flag,Rod,Bucket,Board,Umbrella,Fan,
    Laptop,Tablet,Clipboard,Book,Hammer,Wrench,WaterCan,Broom,Tray,Wok,Ladle,Box,Speaker,Balloon,Lolly,Hoe,Dough,Trolley,Axe,Case,Drill,
    Mic,Sticks,Guitar,Glowstick,Sparkler,Binoculars,Flaglet,Cup,Rag,Count};

// Paint slots. A vertex either has its own pigment (slot 0) or takes one of these from the person wearing it.
enum ESlot : uint8 {Fixed,Skin,Hair,Top,Trim,Low,Shoe,Hat,Bag,Thing,SlotCount};
struct FLook
{
    EHair Hair=EHair::Crop;ETop Top=ETop::Tee;ELow Low=ELow::Jeans;EShoe Shoe=EShoe::Sneaker;EHat Hat=EHat::None;
    EOver Over=EOver::None;EWear Wear=EWear::None;EBag Bag=EBag::None;
    C Ink[SlotCount]={0xffffff,0xf4c8a4,0x2f2826,0xf4f5f2,0xffffff,0x4d6f9e,0xf2f3f1,0x2f4770,0x39424a,0xffc53d};
    float Tall=1,Girth=1,Head=1,Legs=1,Stoop=0;     // proportions against the adult reference
    bool Lash=false,Grey=false;                      // longer lashes, laugh lines
    EHold Only=EHold::None;                          // nobody at all: just this thing, standing on the ground
    int No=-1;                                       // number on chest and back: 0..99 on a race bib, 100 more for white digits on the jersey itself
    C& operator[](ESlot S){return Ink[S];}
    C operator[](ESlot S)const{return Ink[S];}
};
FLook LookOf(const FTIPerson& Resident,int WorkKind=-1);        // WorkKind: building kind while on shift, dresses them for the job. -2 building site, -3 day off
FLook LookOf(const FTIGuest& Guest,int Member);
FLook PlayerLook(int Coat,int Hair,int Hat);
FLook PortraitLook(int Index);                                  // the same person the portrait sheet shows, see IslandAvatar.h
void Uniform(FLook& Look,int Kind);
void DressForWeather(FLook& Look,int Season,int Weather);
void Raincoat(FLook& Look);                                     // in the colour of what they wear, hood up

// ---------------------------------------------------------------- how they stand
// Every joint is one number, so poses blend, fade and add up without special cases. Angles in degrees, lengths in units of the
// adult reference. L is the left hand (-Y), R the right hand (+Y).
enum EJoint : uint8
{
    HipX,HipY,HipZ,HipPitch,HipRoll,HipYaw,         // pelvis against standing upright. Pitch + leans forward, Roll + to the right
    RibPitch,RibRoll,RibYaw,                        // chest against the pelvis
    HeadPitch,HeadRoll,HeadYaw,                     // head against the chest. Pitch + looks down
    HandLX,HandLY,HandLZ,ElbowL,PalmLPitch,PalmLRoll,PalmLYaw,GripL, // wrist against the shoulder in chest space, Y outwards. Elbow + lifts it sideways
    HandRX,HandRY,HandRZ,ElbowR,PalmRPitch,PalmRRoll,PalmRYaw,GripR, // Palm turns the hand. Grip 0: from the forearm, 1: from the chest
    FootLX,FootLY,FootLZ,FootLPitch,FootLYaw,       // ankle against standing still, Pitch + lifts the heel
    FootRX,FootRY,FootRZ,FootRPitch,FootRYaw,
    KneesOut,
    ThingLPitch,ThingLRoll,ThingLYaw,FollowL,       // what the hand holds. Follow 0: stays upright, 1: moves with the hand
    ThingRPitch,ThingRRoll,ThingRYaw,FollowR,
    Mirth,Talking,BrowUp,EyesClosed,EyesHappy,GazeY,GazeZ,                // Mirth -1 sad .. 1 smiling, Talking opens the mouth
    HairPitch,HairRoll,Squash,
    JointCount
};
struct FPose
{
    float J[JointCount]={};
    EHold Left=EHold::None,Right=EHold::None;
    FPose(){J[Mirth]=.6f;}
    float& operator[](EJoint I){return J[I];}
    float operator[](EJoint I)const{return J[I];}
    void Blend(const FPose& To,float T){for(int I=0;I<JointCount;++I)J[I]+=(To.J[I]-J[I])*T;}
};
// What somebody is doing while they are not walking. Seed keeps two people from moving in step.
enum class EAct : uint8
{
    Idle,LookAround,Phone,Wait,Impatient,Chat,Listen,Laugh,Wave,Point,Photo,Snap,Selfie,Sip,Eat,Sit,SitPhone,SitSip,SitEat,SitChat,SitLaptop,SitWrite,Nap,Lounge,
    Browse,Read,Admire,Stretch,Dance,Fish,Clap,Cheer,FanSelf,
    Serve,Shake,Wok,Grill,Knead,Hammer,Drill,Water,Hoe,Sweep,Type,Teach,Check,Guard,Carry,Stack,Nurse,Wipe,
    Sing,Drum,Strum,Keys,                                       // the band, all on one beat of 126 to the minute
    Chop,Gather,Plant,Cast,Give,Pay,Count
};
FPose Act(EAct What,double Time,int Seed);
FPose Still(int Portrait);                                      // how somebody looks into a camera: portrait number, or -1 for the boss trying on clothes
// Phase counts steps pairs (1 = left and right), Speed in cm per second against the reference body, Bounce for children.
struct FStride {double Length=1,Rate=0;};                      // how far one pair of steps carries, and pairs per second
FStride StrideAt(double Speed,double Leg=1);
FPose Walk(double Phase,double Speed,double Bounce=0,double Turn=0);
bool Seated(EAct What);
void Perch(FPose& Pose,const FLook& Look,double High,EAct What);  // fits a seated pose to a seat this far above the floor

// ---------------------------------------------------------------- bones
enum EBone : uint8
{
    Pelvis,Waist,Chest,Neck,Skull,Scalp,Tail,Eyes,Brows,Smile,Mouth,Lids,
    ShoulderL,ArmL,ElbL,ForeL,PalmL,ShoulderR,ArmR,ElbR,ForeR,PalmR,
    ThighL,KneeL,ShinL,SoleL,ThighR,KneeR,ShinR,SoleR,
    HoldL,HoldR,BoneCount
};
struct FBone {FVector4f Row[3];};                               // 3x4, maps the rest figure into the posed one
struct FSkeleton {FBone B[BoneCount];};
// Root places the figure: rotation, position and overall size.
void Solve(FSkeleton& Out,const FLook& Look,const FPose& Pose,const FTransform& Root);
inline FVector3f Move(const FBone& M,const FVector3f& A){return FVector3f(M.Row[0].X*A.X+M.Row[0].Y*A.Y+M.Row[0].Z*A.Z+M.Row[0].W,M.Row[1].X*A.X+M.Row[1].Y*A.Y+M.Row[1].Z*A.Z+M.Row[1].W,M.Row[2].X*A.X+M.Row[2].Y*A.Y+M.Row[2].Z*A.Z+M.Row[2].W);}
inline FVector3f Turn(const FBone& M,const FVector3f& A){return FVector3f(M.Row[0].X*A.X+M.Row[0].Y*A.Y+M.Row[0].Z*A.Z,M.Row[1].X*A.X+M.Row[1].Y*A.Y+M.Row[1].Z*A.Z,M.Row[2].X*A.X+M.Row[2].Y*A.Y+M.Row[2].Z*A.Z);}

// ---------------------------------------------------------------- body parts
// A person is a handful of parts. Part ids are stable, meshes are built the first time somebody needs them.
enum class EGroup : uint8 {Face,Hair,Hat,Wear,Top,Over,Low,Shoe,Bag,Hold,Number};
inline uint16 PartId(EGroup G,int Index){return uint16(uint16(G)<<8|uint16(Index&255));}
using FParts=TArray<uint16,TInlineAllocator<12>>;
void PartsOf(const FLook& Look,const FPose& Pose,FParts& Out);  // the pose says what the hands hold and whether a skirt lies over the knees
const TArray<uint16>& AllParts();                               // everything somebody on the island may put on or pick up
constexpr int Lods=3;                                           // 0 conversation, 1 play view, 2 overview

struct FRig {uint8 A=0,B=0,D=0;float WA=1,WB=0;};               // three bones move a vertex, the last one gets what is left
struct FPoint {FVector3f At,Out,Ink;float Open=1,Sway=0;uint8 Slot=0,Surf=0;FRig Rig;};
struct FPart {TArray<FPoint> Points;TArray<int32> Faces;};      // faces look outwards along (B-A)x(D-A)
const FPart& PartMesh(uint16 Id,int Lod);

// Draws one person into a batch. At places the feet, turns and scales.
void DrawCharacter(Clay::Batch& B,const FLook& Look,const FPose& Pose,const FTransform& At,int Lod=0);
}
