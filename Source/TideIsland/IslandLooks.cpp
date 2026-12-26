#include "IslandPose.h"
#include "IslandAvatar.h"
#include "IslandSim.h"
#include "IslandRegulars.h"

// Who wears what: residents, the people with a story, guests by type, the boss, and the clothes that come with a job.
namespace Tide
{
bool Womanly(const FString& Name)
{
    for(const TCHAR* One:WomenNames)if(Name.EndsWith(One))return true;
    for(const TCHAR* One:MenNames)if(Name.EndsWith(One))return false;
    for(const TCHAR* Man:{TEXT("爷"),TEXT("叔"),TEXT("伯"),TEXT("师傅"),TEXT("哥")})if(Name.Contains(Man))return false;
    for(TCHAR A:FString(TEXT("香敏姨婶奶婆姐妹丽娟婷静芳珊英红兰燕玲梅霞倩怡琪诺涵雅莉洁佳欣娜萍莲凤琴云桂毛")))for(TCHAR B:Name)if(A==B)return true;
    return false;
}
bool Outsider(int Index)
{
    for(int I:{int(StudentSong),int(ShyGuest),int(BuyerChen),int(BossQiao),int(CoffeeGao),int(AgentKen),int(OfficeMeng),int(InspectorZheng),int(SupplierDu),int(ProducerXu),int(OldFan)})if(I==Index)return true;
    return false;
}
// Faces that belong to somebody already: people from outside and the regular guests. No resident gets one of them by chance.
static bool Taken(int Index)
{
    if(Outsider(Index))return true;
    for(const auto& R:Regulars)if(R.Face==Index||R.Second==Index||R.Third==Index)return true;
    return false;
}
int PortraitIndex(const FTIPerson& Person)
{
    if(Person.Face>=0&&Person.Face<PortraitVariants)return Person.Face;
    if(Person.StoryArc>=0&&Person.StoryArc<6)return Person.StoryArc;
    if(Person.Name==Names[6])return 6;
    if(Person.Name==Names[11])return 7;
    const int Age=Person.Age<18?0:Person.Age>=62?2:1;const bool Woman=Womanly(Person.Name);
    for(const auto& Band:FaceBands)if(Band.Age==Age&&Band.Woman==Woman)
    {
        uint32 I=(uint32(Person.Id)*7u+uint32(Person.Color)*5u+uint32(Person.Trait)*13u)%uint32(Band.Count);
        while(Taken(Band.First+int(I)))I=(I+1)%uint32(Band.Count);
        return Band.First+int(I);
    }
    return NamedFaces;
}
namespace Folk
{
namespace
{
constexpr C White=0xf7f7f4,Black=0x2f343b,Grey=0xb7bfc6,Navy=0x2f4a75,Denim=0x5478a8,Sky=0x8fb6da,Washed=0xa9c3dc,Khaki=0xd2b98d,Olive=0x7f8d5c,Mint=0x9fdcc8,Teal=0x12b5a6,Coral=0xff7f6d,Sun=0xffce4a,
    Blue=0x3d8bff,Lilac=0xb7a3e4,Pink=0xf6a5be,Red=0xe2453d,Orange=0xff9a3f,Cream=0xf5e8cf,Brown=0x7c573f,Wine=0x9a3f4f,Forest=0x3c7a5a,HiVis=0xd7f04a;
constexpr C Skins[]={0xfbdcc2,0xf7d0b0,0xf2c29c,0xe8b188,0xcf9468,0xa56e49,0x7e533a};
constexpr C Natural[]={0x2a2422,0x3b2c26,0x54392c,0x2a2422,0x6d4531,0x33292a};
constexpr C Dyed[]={0xa8744a,0xc79a62,0x8c5a44,0xb98a6a,0xd9a3b4,0x9a8f8a};
struct FDice // the same seed always rolls the same person
{
    uint32 S;
    uint32 Roll(){S=S*1664525u+1013904223u;uint32 X=S;X^=X>>15;X*=2246822519u;X^=X>>13;X*=3266489917u;return X^X>>16;}
    int operator()(int Sides){return int(Roll()%uint32(Sides));}
    double Share(){return Roll()/4294967296.;}
    template<int Count> C Of(const C (&List)[Count]){return List[(*this)(Count)];}
    template<class T,int Count> T Any(const T (&List)[Count]){return List[(*this)(Count)];}
};
void Grow(FLook& L,int Age) // 0 toddler to 3 teenager, 4 adult, 5 old
{
    static const double Tall[]={.52,.62,.74,.88,1,.95},Head[]={1.42,1.32,1.2,1.08,1,1.02},Legs[]={.74,.82,.9,.97,1,.97};
    L.Tall*=float(Tall[Age]);L.Head*=float(Head[Age]);L.Legs*=float(Legs[Age]);
    if(Age==5){L.Stoop=7;L.Grey=true;}
}
void Shape(FLook& L,FDice& D,bool Woman)
{
    L.Tall=float((Woman?.955:1.01)+D.Share()*.07-.035);L.Girth=float((Woman?.93:1.)+FMath::Square(D.Share())*.26);L.Lash=Woman;
}
void Everyday(FLook& L,FDice& D,bool Woman)
{
    static const ETop Men[]={ETop::Tee,ETop::Print,ETop::Polo,ETop::Shirt,ETop::Hoodie,ETop::Jacket,ETop::Stripe},Women[]={ETop::Stripe,ETop::Cardigan,ETop::Hoodie,ETop::Shirt,ETop::Tee,ETop::Jacket,ETop::Print};
    static const ELow MenLow[]={ELow::Jeans,ELow::Trousers,ELow::Shorts,ELow::Jeans},WomenLow[]={ELow::Jeans,ELow::Skirt,ELow::Midi,ELow::Shorts,ELow::Trousers,ELow::Skirt};
    static const C Tops[]={White,Coral,Teal,Sun,Mint,Sky,Grey,Navy,Lilac,Orange,Cream,Forest,Red,Blue},Lows[]={Khaki,Navy,Grey,Olive,Black,Cream},Jeans[]={Denim,Sky,Navy,Denim,Washed},Shoes[]={White,White,Black,Coral,Teal,Navy,Sun};
    L.Top=Woman?D.Any(Women):D.Any(Men);L.Low=Woman?D.Any(WomenLow):D.Any(MenLow);
    L[Top]=D.Of(Tops);L[Trim]=L[Top]==White?D.Of(Tops):White;L[Low]=L.Low==ELow::Jeans?D.Of(Jeans):D.Of(Lows);
    if(L.Low==ELow::Skirt||L.Low==ELow::Midi){static const C Skirts[]={White,Navy,Pink,Sun,Mint,Coral,Black,Lilac};L[Low]=D.Of(Skirts);if(L[Low]==L[Top])L[Top]=White;if(D(3)==0){L.Top=D(2)?ETop::Print:ETop::Tee;L[Top]=L[Low];L[Trim]=L[Low]==White?C(Coral):C(White);}} // one in three wears a dress
    L[Shoe]=D.Of(Shoes);
}
constexpr EHair MenHair[]={EHair::Crop,EHair::Quiff,EHair::Fade,EHair::Curtain,EHair::Crop,EHair::Curtain},WomenHair[]={EHair::Bob,EHair::Long,EHair::Ponytail,EHair::Bun,EHair::Wavy,EHair::Pixie,EHair::Ponytail,EHair::Long},
    GirlHair[]={EHair::Twins,EHair::Ponytail,EHair::Bob,EHair::Bun,EHair::Twins},BoyHair[]={EHair::Crop,EHair::Curtain,EHair::Fade,EHair::Quiff},GrannyHair[]={EHair::Perm,EHair::Pixie,EHair::Perm,EHair::Bun,EHair::Bob},GrandpaHair[]={EHair::Thin,EHair::Crop,EHair::Bald,EHair::Thin,EHair::Fade};
constexpr C Greys[]={0xc9cbcd,0xe6e6e3,0x9da1a6,0xd8d5cf};
// The people everybody on the island knows by name.
FLook Named(int Who)
{
    FLook L;
    switch(Who)
    {
    case 0: // 李桂香, runs the seafood place
        L.Hair=EHair::Ponytail;L[Hair]=0x2a2422;L[Skin]=0xf2c19c;L.Lash=true;L.Girth=1.03f;L.Tall=.97f;L.Top=ETop::Polo;L[Top]=White;L.Over=EOver::Apron;L[Trim]=0xe03d36;L.Low=ELow::Jeans;L[Low]=Denim;L[Shoe]=0xe03d36;break;
    case 1: // 陈水生, the boatman
        L.Hair=EHair::Crop;L[Hair]=0x2a2422;L[Skin]=0xb87a50;L.Tall=1.04f;L.Girth=1.06f;L.Top=ETop::Polo;L[Top]=0x3f7fa8;L[Trim]=White;L.Low=ELow::Trousers;L[Low]=Khaki;L.Hat=EHat::Cap;L[Hat]=0x26406b;L.Shoe=EShoe::Slide;L[Shoe]=0x26406b;break;
    case 2: // 吴敏, the teacher who does the weather
        L.Hair=EHair::Bob;L[Hair]=0x33292a;L[Skin]=0xfbdcc2;L.Lash=true;L.Tall=.95f;L.Girth=.94f;L.Wear=EWear::Round;L.Top=ETop::Cardigan;L[Top]=0x8fcfbd;L[Trim]=White;L.Low=ELow::Midi;L[Low]=0x3b5578;L.Shoe=EShoe::Loafer;L[Shoe]=0x7a4a35;break;
    case 3: // 周师傅, the builder. Pencil behind the ear
        L.Hair=EHair::Crop;L[Hair]=0x8d8f92;L[Skin]=0xcf9469;L.Tall=.96f;L.Girth=1.27f;L.Grey=true;L.Wear=EWear::Pencil;L.Top=ETop::Tee;L[Top]=0x5f7486;L.Over=EOver::Vest;L[Trim]=0xff8a2a;L.Low=ELow::Trousers;L[Low]=0x4a4f57;L.Shoe=EShoe::Boot;L[Shoe]=0xc79045;break;
    case 4: // 毛毛, left the tech company to bake
        L.Hair=EHair::Bun;L[Hair]=0x7a4a34;L[Skin]=0xf9d6b9;L.Lash=true;L.Tall=.94f;L.Girth=1;L.Wear=EWear::Flour;L.Top=ETop::Hoodie;L[Top]=0xf4b7c6;L[Trim]=White;L.Low=ELow::Jeans;L[Low]=Washed;L[Shoe]=White;L.Over=EOver::None;break;
    case 5: // 林大鹏, came for three days
        L.Hair=EHair::Curtain;L[Hair]=0x4a3329;L[Skin]=0xf0c09a;L.Tall=1.06f;L.Girth=.98f;L.Hat=EHat::Bucket;L[Hat]=0xe7d3a8;L.Top=ETop::Tee;L[Top]=0xffb84a;L[Trim]=White;L.Low=ELow::Shorts;L[Low]=0x5c7a63;L.Bag=EBag::Camera;L[Bag]=0x2f343b;L[Shoe]=White;break;
    case 6: // 陈小虎, fourteen
        L.Hair=EHair::Crop;L[Hair]=0x2a2422;L[Skin]=0xebb892;L.Tall=.99f;Grow(L,3);L.Top=ETop::Track;L[Top]=0x2b5fc4;L[Trim]=White;L.Low=ELow::Track;L[Low]=0x2b5fc4;L.Hat=EHat::Headphones;L[Hat]=0xe2453d;L[Shoe]=White;break;
    default: // 方阿姨, dances
        L.Hair=EHair::Perm;L[Hair]=0x5b4038;L[Skin]=0xeebd97;L.Lash=true;L.Tall=.92f;L.Girth=1.16f;L.Grey=true;L.Top=ETop::Track;L[Top]=0xf0609a;L[Trim]=White;L.Low=ELow::Track;L[Low]=0xf0609a;L[Shoe]=White;break;
    }
    return L;
}
}

// Outsiders: seen in messages, on the question page and on the phone, so the face has to say who it is.
static FLook Visitor(int Index)
{
    FLook L;L.Tall=1.01f;L.Low=ELow::Trousers;L[Low]=Navy;L.Shoe=EShoe::Loafer;L[Shoe]=Black;L[Hair]=0x2a2422;L[Skin]=0xf0c099;
    switch(Index)
    {
    case StudentSong: // third year of sociology, with a questionnaire
        L.Hair=EHair::Ponytail;L.Lash=true;L.Tall=.95f;L.Girth=.94f;L[Skin]=0xf9d3b4;L.Wear=EWear::Round;L.Top=ETop::Hoodie;L[Top]=0x9fc6ea;L[Trim]=White;L.Low=ELow::Jeans;L[Low]=Denim;L.Shoe=EShoe::Sneaker;L[Shoe]=White;L.Bag=EBag::Backpack;L[Bag]=0xffce4a;break;
    case ShyGuest: // wants to propose tonight
        L.Hair=EHair::Quiff;L[Hair]=0x3b2c26;L[Skin]=0xf4c5a0;L.Top=ETop::Shirt;L[Top]=0xf4f6fa;L[Trim]=White;L.Low=ELow::Trousers;L[Low]=0x46536a;break;
    case BuyerChen: // buys for the supermarket on the other side
        L.Hair=EHair::Bob;L.Lash=true;L.Tall=.96f;L.Girth=1.05f;L[Skin]=0xf2c29b;L.Wear=EWear::Square;L.Top=ETop::Polo;L[Top]=0x1f9d6b;L[Trim]=0xffce4a;L.Over=EOver::Lanyard;break;
    case BossQiao: // runs Golden Bay, very pleased with himself
        L.Hair=EHair::Quiff;L[Hair]=0x1d1b1c;L[Skin]=0xd9a272;L.Girth=1.2f;L.Grey=true;L.Top=ETop::Jacket;L[Top]=0xe6bf57;L[Trim]=0x8c2f4a;L[Low]=0xf3efe6;break;
    case CoffeeGao: // lives in a coffee van
        L.Hair=EHair::Curtain;L[Hair]=0x54392c;L[Skin]=0xe6ae82;L.Hat=EHat::Beanie;L[Hat]=0xe0a13c;L.Top=ETop::Tee;L[Top]=0xf5e8cf;L.Over=EOver::Apron;L[Trim]=0x6b4a38;L.Low=ELow::Jeans;L[Low]=Navy;break;
    case AgentKen: // cannot say who the client is
        L.Hair=EHair::Fade;L[Hair]=0x232124;L[Skin]=0xeab48a;L.Wear=EWear::Shades;L.Top=ETop::Jacket;L[Top]=0x2c3038;L[Trim]=0x3b4048;L[Low]=0x2c3038;L.Bag=EBag::Sling;L[Bag]=Black;break;
    case OfficeMeng: // organises the team outing of a printer company
        L.Hair=EHair::Crop;L[Hair]=0x33292a;L[Skin]=0xf7cfae;L.Wear=EWear::Square;L.Top=ETop::Shirt;L[Top]=0xbcd6ee;L.Over=EOver::Lanyard;L[Trim]=Blue;break;
    case InspectorZheng: // food inspection, not allowed to announce it
        L.Hair=EHair::Crop;L[Hair]=0x2a2422;L[Skin]=0xefbd96;L.Girth=.95f;L.Top=ETop::Polo;L[Top]=0xf4f6f8;L[Trim]=0x2f5f9f;L.Over=EOver::Lanyard;L.Hat=EHat::Cap;L[Hat]=0x2f5f9f;break;
    case SupplierDu: // brings goods by boat
        L.Hair=EHair::Crop;L[Hair]=0x77787a;L[Skin]=0xb87a50;L.Girth=1.24f;L.Grey=true;L.Top=ETop::Stripe;L[Top]=0x2f5a7d;L[Trim]=White;L.Hat=EHat::CapBack;L[Hat]=0xd8472f;L[Low]=0x5a6068;break;
    case ProducerXu: // needs two streets closed
        L.Hair=EHair::Curtain;L[Hair]=0x4a3f3c;L[Skin]=0xe3a97e;L.Girth=1.12f;L.Hat=EHat::Cap;L[Hat]=0x2f343b;L.Wear=EWear::Square;L.Top=ETop::Jacket;L[Top]=0x6f7a55;L[Trim]=0x2f343b;L[Low]=Black;break;
    default: // 老范, retired to Sanya
        L.Hair=EHair::Thin;L[Hair]=0xc9cbcd;L[Skin]=0xb9794c;Grow(L,5);L.Stoop=3;L.Girth=1.16f;L.Top=ETop::Aloha;L[Top]=0x1d9fb0;L[Trim]=0xff7f6d;L.Low=ELow::Shorts;L[Low]=0xf5e8cf;L.Shoe=EShoe::Slide;break;
    }
    return L;
}
FLook PortraitLook(int Index)
{
    Index=FMath::Clamp(Index,0,PortraitVariants-1);
    if(Index<NamedFaces)return Named(Index);
    if(Outsider(Index))return Visitor(Index);
    const FFaceBand* Band=&FaceBands[0];for(const auto& B:FaceBands)if(Index>=B.First&&Index<B.First+B.Count)Band=&B;
    const int I=Index-Band->First;FDice D{uint32(Index*2654435761u)};
    FLook L;Shape(L,D,Band->Woman);Everyday(L,D,Band->Woman);
    static const C Coat[]={0xe95738,0x1c7c91,0xeab543,0x729d56,0x8267a6,0xd76580,0x445675,0xf0d7a9,0x369e90,0xf4f5f2,0xe68139,0x4974b8};
    // Every neighbour in the sheet differs in hair and colour, so faces in a list stay apart.
    L[Top]=Coat[(I*5+Band->First)%12];L[Trim]=L[Top]==0xf4f5f2?Coat[(I*7+3)%9]:White;
    static const C Faces[]={0xfbdcc2,0xf7d0b0,0xf4c8a4,0xf9d6ba,0xf1c09a,0xfbdcc2,0xecb78f,0xdda277};L[Skin]=Faces[(I*3+D(2))%8];
    if(Band->Age==0)
    {
        L.Hair=Band->Woman?GirlHair[I%5]:BoyHair[I%4];L[Hair]=Natural[I%6];Grow(L,I%3==2?3:2);
        if(L.Low==ELow::Midi)L.Low=ELow::Skirt;if(L.Top==ETop::Shirt||L.Top==ETop::Cardigan)L.Top=ETop::Tee;
        if(!Band->Woman&&I%5==1){L.Hat=EHat::CapBack;L[Hat]=Coat[(I+4)%12];}
    }
    else if(Band->Age==2)
    {
        L.Hair=Band->Woman?GrannyHair[I%5]:GrandpaHair[I%5];L[Hair]=Greys[I%4];Grow(L,5);
        static const ETop Old[]={ETop::Cardigan,ETop::Polo,ETop::Shirt,ETop::Jacket,ETop::Track};L.Top=Old[(I*3)%5];L.Low=Band->Woman&&I%3==0?ELow::Midi:ELow::Trousers;L[Low]=I%2?Navy:Khaki;
        if(I%3==1)L.Wear=EWear::Square;if(!Band->Woman&&I%4==2){L.Hat=EHat::Cap;L[Hat]=I%3?Navy:Khaki;}
    }
    else
    {
        L.Hair=Band->Woman?WomenHair[(I*3+I/8)%8]:MenHair[(I*5+I/6)%6];L[Hair]=I%7==3?Dyed[(I/7)%3]:Natural[(I+I/6)%6];
        if(I%6==1)L.Wear=I%4<2?EWear::Round:EWear::Square;
        if(I%9==4&&L.Hair!=EHair::Bun&&L.Hair!=EHair::Perm){L.Hat=EHat::Cap;L[Hat]=Coat[(I+7)%12];}
    }
    if(L[Low]==L[Top])L[Low]=Denim;
    return L;
}
FLook PlayerLook(int Coat,int HairStyle,int HatKind)
{
    static const EHair Cuts[]={EHair::Quiff,EHair::Bob,EHair::Curtain,EHair::Ponytail};static const C Shades[]={0x46322a,0x8a5638,0xd9a95c,0x242226};
    static const EHat Hats[]={EHat::None,EHat::Cap,EHat::Bucket,EHat::Beanie};
    FLook L;const int H=FMath::Abs(HairStyle)%4;
    L.Hair=Cuts[H];L[Hair]=Shades[H];L.Lash=H%2==1;L.Hat=Hats[FMath::Abs(HatKind)%4];
    L.Top=ETop::Jacket;L[Top]=Clay::Coats[FMath::Abs(Coat)%12];L[Trim]=White;L.Low=ELow::Jeans;L[Low]=Denim;L[Shoe]=White;L[Skin]=0xf6cfae;
    L[Hat]=Clay::Mix(L[Top],0x22304a,.45);L.Bag=EBag::Backpack;L[Bag]=0x3b4654;L.Tall=1.02f;
    return L;
}
void Uniform(FLook& L,int Kind)
{
    const C Own=L[Top];(void)Own;
    auto Apron=[&](C Cloth,C Shirt,EHat Head,C HeadInk){L.Top=ETop::Tee;L[Top]=Shirt;L.Over=EOver::Apron;L[Trim]=Cloth;L.Hat=Head;L[Hat]=HeadInk;L.Bag=EBag::None;if(L.Low==ELow::Skirt||L.Low==ELow::Midi){L.Low=ELow::Trousers;L[Low]=Navy;}};
    auto Pants=[&](ELow K,C Ink0,EShoe S,C ShoeInk){L.Low=K;L[Low]=Ink0;L.Shoe=S;L[Shoe]=ShoeInk;};
    switch(Kind)
    {
    case JuiceBar:Apron(0xf08cb4,White,EHat::Visor,0xf08cb4);break;
    case Bakery:Apron(0xf2c14e,White,EHat::Visor,0xf2c14e);break;
    case Cafe:Apron(0x2f6f5c,Black,EHat::None,Black);break;
    case Market:Apron(0x1fa66a,White,EHat::None,0x1fa66a);break;
    case GiftShop:L.Top=ETop::Polo;L[Top]=0xff8f86;L[Trim]=White;L.Over=EOver::Lanyard;break;
    case Kitchen:L.Top=ETop::Cook;L[Top]=White;L[Trim]=0xe2453d;L.Over=EOver::None;L.Hat=EHat::Toque;L[Hat]=White;Pants(ELow::Trousers,0x3a4048,EShoe::Loafer,Black);break;
    case Barbecue:L.Top=ETop::Tee;L[Top]=Black;L.Over=EOver::Apron;L[Trim]=0xd8472f;L.Hat=EHat::CapBack;L[Hat]=0xd8472f;Pants(ELow::Jeans,Navy,EShoe::Sneaker,Black);break;
    case Inn:case Hotel:L.Top=ETop::Shirt;L[Top]=White;L[Trim]=0x2f5f9f;L.Over=EOver::Lanyard;Pants(ELow::Trousers,0x2d3d5c,EShoe::Loafer,Black);break;
    case Clinic:L.Top=ETop::LabCoat;L[Top]=White;L[Trim]=0x8fd4e6;L.Over=EOver::None;Pants(ELow::Trousers,0x7fb7cc,EShoe::Sneaker,White);break;
    case Beach:L.Top=ETop::Tank;L[Top]=0xe2322d;L[Trim]=0xffd23f;L.Over=EOver::None;L.Hat=EHat::Cap;L[Hat]=0xffd23f;Pants(ELow::Shorts,0xe2322d,EShoe::Slide,0xffd23f);break;
    case SurfShop:L.Top=ETop::Tee;L[Top]=0x2aa7d8;L[Trim]=0xffd23f;Pants(ELow::Shorts,0xf4efe0,EShoe::Slide,0x2f4a75);L.Hat=EHat::CapBack;L[Hat]=0xff7f6d;break;
    case Farm:case Greenhouse:case Orchard:case Ranch:case Coop:case Hive:L.Top=ETop::Tee;L.Over=EOver::Bib;L.Hat=EHat::Cap;L[Hat]=0x3c8a55;Pants(ELow::Trousers,0x4a6ea0,EShoe::Boot,0x3f7a4c);break;
    case ParcelStation:case Warehouse:L.Top=ETop::Jacket;L[Top]=0xf39a32;L[Trim]=0x2f343b;L.Hat=EHat::Cap;L[Hat]=0xf39a32;L.Over=EOver::None;Pants(ELow::Trousers,0x3a4048,EShoe::Sneaker,White);break;
    case Fishery:L.Top=ETop::Tee;L[Top]=0x2f7f92;L.Over=EOver::Bib;L.Hat=EHat::Beanie;L[Hat]=0xf08a3c;Pants(ELow::Trousers,0xf2b632,EShoe::Boot,0xf2b632);break;
    case Mill:case Creamery:case Loom:case Cannery:L.Top=ETop::Polo;L[Top]=0x8fc7d9;L[Trim]=White;L.Over=EOver::Apron;L[Trim]=0xeef2f3;L.Hat=EHat::Toque;L[Hat]=0xeef2f3;Pants(ELow::Trousers,0x506478,EShoe::Boot,White);break;
    case Workshop:L.Top=ETop::Tee;L.Over=EOver::Bib;L.Hat=EHat::CapBack;L[Hat]=0x8a5a3c;Pants(ELow::Trousers,0x8a6a4a,EShoe::Boot,0x9a6a3c);break;
    case Recycle:case Well:case Solar:case Wind:L.Top=ETop::Tee;L[Top]=0x3c7a5a;L.Over=EOver::Vest;L[Trim]=0xff8a2a;L.Hat=EHat::Cap;L[Hat]=0xff8a2a;Pants(ELow::Trousers,0x3c5a4c,EShoe::Boot,Black);break;
    case Museum:L.Top=ETop::Polo;L[Top]=0x2f6fc0;L[Trim]=White;L.Over=EOver::Lanyard;Pants(ELow::Trousers,0x2d3d5c,EShoe::Sneaker,White);break;
    case Cinema:L.Top=ETop::Tee;L[Top]=0x7a3fb0;L[Trim]=0xffd23f;L.Hat=EHat::Visor;L[Hat]=0xffd23f;L.Over=EOver::Lanyard;break;
    case Station:case Ferris:L.Top=ETop::Shirt;L[Top]=0xdcecf8;L[Trim]=Navy;L.Hat=EHat::Cap;L[Hat]=Navy;L.Over=EOver::Lanyard;Pants(ELow::Trousers,Navy,EShoe::Loafer,Black);break;
    case Camp:L.Top=ETop::Tee;L[Top]=0x5c8a5a;L[Trim]=Sun;L.Hat=EHat::Bucket;L[Hat]=Khaki;Pants(ELow::Shorts,Khaki,EShoe::Boot,Brown);break;
    case School:L.Top=ETop::Shirt;L.Over=EOver::Lanyard;break;
    case -2:L.Top=ETop::Tee;L.Over=EOver::Vest;L[Trim]=HiVis;L.Hat=EHat::Helmet;L[Hat]=0xffc52e;Pants(ELow::Trousers,0x3f5878,EShoe::Boot,0xc79045);break; // building site
    default:break;
    }
    if(L.Hair==EHair::Bun&&L.Hat!=EHat::None&&L.Hat!=EHat::Visor&&L.Hat!=EHat::Headphones)L.Hair=EHair::Ponytail; // a bun does not fit under a cap
    if(L.Hair==EHair::Perm&&L.Hat!=EHat::None&&L.Hat!=EHat::Visor&&L.Hat!=EHat::Headphones)L.Hair=EHair::Bob;
}
void Raincoat(FLook& L)
{
    L.Top=ETop::Raincoat;L.Over=EOver::None;L.Bag=EBag::None;L.Hat=EHat::Hood;L[Hat]=L[Top];L.Shoe=EShoe::Boot;L[Shoe]=Clay::Mix(L[Top],0x1d2838,.45);
    if(L.Low==ELow::Midi||L.Low==ELow::Skirt){L.Low=ELow::Trousers;L[Low]=Navy;}if(L.Wear==EWear::Shades)L.Wear=EWear::None;
}
void DressForWeather(FLook& L,int SeasonId,int WeatherId)
{
    const bool Work=L.Over!=EOver::None||L.Top==ETop::Cook||L.Top==ETop::LabCoat;
    if(SeasonId==3&&!Work)
    {
        // Winter: padded jackets, long trousers, a beanie for some.
        const uint32 Key=L[Top]*31u+L[Hair]*7u+L[Skin];
        if(L.Top!=ETop::Track&&L.Top!=ETop::Hoodie)L.Top=Key%3==0?ETop::Hoodie:ETop::Puffer;
        if(L.Top==ETop::Puffer&&L[Trim]==White)L[Trim]=Key%2?0xe2453d:0xf0d9a8;
        if(L.Low==ELow::Shorts||L.Low==ELow::Skirt)L.Low=ELow::Jeans,L[Low]=Denim;
        if(L.Shoe==EShoe::Slide)L.Shoe=EShoe::Sneaker;
        if(L.Hat==EHat::None&&Key%4==1&&L.Hair!=EHair::Bun&&L.Hair!=EHair::Perm){L.Hat=EHat::Beanie;L[Hat]=Clay::Mix(L[Top],White,.35);}
    }
    if((SeasonId==1||WeatherId==Heat)&&!Work)
    {
        if(L.Top==ETop::Hoodie||L.Top==ETop::Jacket||L.Top==ETop::Cardigan)L.Top=ETop::Tee;
        if(L.Low==ELow::Jeans&&(L[Shoe]&1))L.Low=ELow::Shorts;
        if(L.Hat==EHat::Beanie)L.Hat=EHat::Bucket;
    }
    if(WeatherId==Gale&&SeasonId!=3&&!Work)
    {
        // No umbrella survives this.
        const uint32 Key=L[Top]*31u+L[Hair]*7u+L[Skin];static const C Dyes[]={0xffcb3d,0x19a79b,0xff6b52,0x3d6fd0,0xf6a5be,0xffcb3d,0x7fc241};
        if(Key%5<3){L[Top]=Dyes[Key/5%7];Raincoat(L);}
    }
}
FLook LookOf(const FTIPerson& R,int WorkKind)
{
    const int Face=PortraitIndex(R);FLook L=PortraitLook(Face);
    if(Face>=NamedFaces)
    {
        // Two people may share a portrait, never a whole wardrobe.
        FDice D{uint32(R.Id)*2654435761u};L.Tall*=float(.97+D.Share()*.06);L.Girth*=float(.97+D.Share()*.08);
        if(R.Age<6)L.Tall*=.74f,L.Head*=1.12f,L.Legs*=.86f;else if(R.Age<11)L.Tall*=.87f,L.Head*=1.05f,L.Legs*=.94f;
        if(D(4)==0&&R.Age>=12){static const EBag Bags[]={EBag::Tote,EBag::Backpack,EBag::Sling};static const C Dyes[]={Cream,Navy,Coral,Khaki,Teal};L.Bag=D.Any(Bags);L[Bag]=D.Of(Dyes);}
        static const C Things[]={0x3d8bff,0xff6b5b,0x12b5a6,0x2f343b,0xf6a5be,0xffc53d,0x8a6fe0};L[Thing]=Things[uint32(R.Id)*5u%7u];
    }
    if(WorkKind==-3)
    {
        // Off today, and it shows: slides, shorts, something with palm trees on it.
        FDice D{uint32(R.Id)*40503u+11u};static const C Loud[]={Coral,Teal,Sun,Blue,Pink,Mint,Orange,Lilac},Light[]={White,Khaki,Navy,Cream,Denim};
        L.Over=EOver::None;L.Bag=D(4)?EBag::None:EBag::Tote;L[Bag]=Cream;L.Shoe=EShoe::Slide;L[Shoe]=D.Of(Loud);
        const int K=D(5);L.Top=K<3?ETop::Aloha:K==3?ETop::Tank:ETop::Print;L[Top]=D.Of(Loud);L[Trim]=L[Top]==Sun||L[Top]==Orange?C(White):C(Sun);
        L.Low=L.Lash&&D(3)==0?ELow::Skirt:ELow::Shorts;L[Low]=D.Of(Light);if(D(3))L.Wear=EWear::Shades;
        L.Hat=EHat::None;if(D(5)<2){if(L.Hair==EHair::Bun||L.Hair==EHair::Perm)L.Hair=EHair::Ponytail;L.Hat=EHat::Bucket;L[Hat]=0xeed9a6;}
    }
    else if(R.Age<18&&R.Age>=6&&Face>=NamedFaces&&WorkKind==School){L.Top=ETop::Track;L[Top]=0x2b5fc4;L[Trim]=White;L.Low=ELow::Track;L[Low]=0x2b5fc4;L.Bag=EBag::Backpack;L[Bag]=R.Id%2?0xe2453d:0x3aa7a0;L.Hat=EHat::None;}
    else if(WorkKind!=-1)
    {
        const FLook Self=L;Uniform(L,WorkKind);
        if(Face==0){L=Self;}                                                     // her red apron is the uniform
        if(Face==3&&WorkKind==-2){L=Self;L.Hat=EHat::Helmet;L[Hat]=0xffc52e;L[Trim]=HiVis;}
        if(Face==4&&WorkKind==Bakery){L=Self;L.Over=EOver::Apron;L[Trim]=0xf2c14e;}
    }
    return L;
}
FLook LookOf(const FTIGuest& Guest,int Member)
{
    if(Guest.Regular>0&&Guest.Regular<=CountRegulars)
    {
        // Somebody we know looks like their picture, every time.
        const auto& R=Regulars[Guest.Regular-1];const int Face=Member==0?R.Face:Member==1?R.Second:Member==2?R.Third:-1;if(Face>=0)return PortraitLook(Face);
    }
    const uint32 Seed=uint32(Guest.Look)*2654435761u+uint32(Guest.Id)*40503u;
    FDice Party{Seed},D{Seed+uint32(Member+1)*7919u};
    FLook L;bool Woman=D(2)==0;
    static const C Bright[]={Coral,Teal,Sun,Mint,Pink,Blue,Lilac,Orange,White,Red},Dyes[]={Cream,Navy,Coral,Khaki,Teal,Lilac,Sun,Black};
    auto Head=[&](bool W){L.Hair=W?D.Any(WomenHair):D.Any(MenHair);L[Hair]=D(6)==0?D.Of(Dyed):D.Of(Natural);};
    auto Tan=[&](int Least){const int A=D(4),B=D(4);L[Skin]=Skins[FMath::Min(6,Least+FMath::Min(A,B))];if(D(20)==0)L[Skin]=Skins[5+D(2)];};
    auto Fresh=[&](bool W){Shape(L,D,W);Everyday(L,D,W);Head(W);Tan(0);};
    auto Cover=[&](EHat Kind,C Dye){if(L.Hair==EHair::Bun||L.Hair==EHair::Perm)L.Hair=EHair::Ponytail;L.Hat=Kind;L[Hat]=Dye;};
    switch(Guest.Type)
    {
    case Couple:
    {
        Woman=Member%2==1;if(Party(9)==0)Woman=Party(2)==0;Fresh(Woman);
        // Same shirt, or the same two colours the other way round.
        const C A=Party.Of(Bright),B=A==White?C(Navy):C(White);const bool Twins=Party(2)==0;
        L.Top=Twins?(Party(3)==0?ETop::Aloha:Party(2)?ETop::Print:ETop::Stripe):Party(2)?ETop::Hoodie:ETop::Shirt;L[Top]=Twins||Member%2==0?A:B;L[Trim]=Twins||Member%2==0?B:A;
        L.Low=Woman?(D(3)?ELow::Skirt:ELow::Shorts):(D(2)?ELow::Jeans:ELow::Shorts);L[Low]=Woman?White:Denim;if(L[Low]==L[Top])L[Low]=Denim;L[Shoe]=White;
        if(Woman&&D(3)==0)Cover(EHat::Bucket,Cream);if(!Woman&&D(3)==0)Cover(EHat::Cap,A);if(D(3)==0)L.Wear=EWear::Shades;if(Woman){L.Bag=EBag::Tote;L[Bag]=Cream;}
        break;
    }
    case Family:
        if(Member>=2)
        {
            Woman=D(2)==0;Shape(L,D,Woman);Everyday(L,D,Woman);L.Girth=1;L.Tall=1;Tan(0);
            L.Hair=Woman?D.Any(GirlHair):D.Any(BoyHair);L[Hair]=D.Of(Natural);Grow(L,Member==2?1+D(2):D(2));
            L.Top=D(4)?(D(2)?ETop::Print:ETop::Stripe):ETop::Hoodie;L[Top]=D.Of(Bright);L[Trim]=L[Top]==White?C(Red):C(White);L.Low=Woman&&D(2)?ELow::Skirt:ELow::Shorts;L[Low]=Woman?C(Pink):C(Navy);if(L[Low]==L[Top])L[Low]=White;
            if(D(3)==0){L.Bag=EBag::Ring;L[Bag]=D.Of(Bright);if(L[Bag]==White)L[Bag]=Coral;}if(!Woman&&D(2))Cover(EHat::CapBack,D.Of(Bright));else if(D(3)==0)Cover(EHat::Bucket,Sun);
        }
        else {Woman=Member==1;Fresh(Woman);if(!Woman){L.Bag=EBag::Backpack;L[Bag]=Party.Of(Dyes);L.Girth*=1.08f;if(D(5)<2){L.Top=ETop::Aloha;L[Trim]=L[Top]==White?C(Coral):C(White);}}else if(D(2)){L.Bag=EBag::Tote;L[Bag]=Cream;}if(D(3)==0)Cover(EHat::Cap,D.Of(Dyes));}
        break;
    case Student:
        Fresh(Woman);L.Tall*=.98f;if(D(4)==0)L[Hair]=D.Of(Dyed);L.Top=D(3)?(D(2)?ETop::Hoodie:ETop::Print):ETop::Jacket;L[Top]=D.Of(Bright);L[Trim]=L[Top]==White?C(Black):C(White);
        L.Low=Woman&&D(2)?ELow::Skirt:D(2)?ELow::Jeans:ELow::Shorts;L[Low]=D(2)?C(Black):C(Sky);L.Bag=EBag::Backpack;L[Bag]=D.Of(Dyes);if(D(3)==0){Cover(EHat::Headphones,D.Of(Bright));}else if(D(3)==0)Cover(EHat::CapBack,D.Of(Dyes));
        break;
    case Tide::Worker:
        Fresh(Woman);L.Top=ETop::Shirt;{static const C Office[]={White,0xcfe0f2,0xe9e2d4,Sky,White};L[Top]=D.Of(Office);}L[Trim]=White;L.Low=Woman&&D(2)?ELow::Midi:ELow::Trousers;L[Low]=D(2)?C(Navy):C(0x4b5158);L.Shoe=EShoe::Loafer;L[Shoe]=D(2)?C(Black):C(Brown);
        L.Bag=EBag::Sling;L[Bag]=D(2)?C(0x3a3f47):C(0x8a5f42);if(D(3)==0)L.Wear=EWear::Square;
        break;
    case Retired6:
        Woman=D(5)<3;Shape(L,D,Woman);Everyday(L,D,Woman);Tan(1);L.Hair=Woman?D.Any(GrannyHair):D.Any(GrandpaHair);L[Hair]=D(3)?D.Of(Greys):C(0x4a3f3c);Grow(L,5);L.Girth*=1.06f;
        {static const ETop Tops[]={ETop::Track,ETop::Jacket,ETop::Polo,ETop::Cardigan};static const C Dye[]={0xf0609a,0x7a5fc0,0x2f8f9f,0x4f86c9,0xc94f5f,0x5f9f6f};L.Top=D.Any(Tops);L[Top]=D.Of(Dye);L[Trim]=White;}
        L.Low=ELow::Trousers;L[Low]=D(2)?C(Black):C(Khaki);L.Hair=L.Hair==EHair::Perm||L.Hair==EHair::Bun?EHair::Bob:L.Hair;L.Hat=EHat::Cap;L[Hat]=0xe0332c;if(D(2)){L.Bag=EBag::Sling;L[Bag]=D.Of(Dyes);}if(D(3)==0)L.Wear=EWear::Shades;
        if(Member==0){Grow(L,4);L=FLook();FDice Guide{Seed+5};Woman=Guide(2)==0;Shape(L,Guide,Woman);L.Hair=Woman?EHair::Ponytail:EHair::Crop;L[Hair]=Natural[0];L[Skin]=Skins[2];L.Top=ETop::Polo;L[Top]=White;L[Trim]=0xe0332c;L.Low=ELow::Trousers;L[Low]=Navy;L.Hat=EHat::Cap;L[Hat]=0xe0332c;L.Over=EOver::Lanyard;L.Bag=EBag::Backpack;L[Bag]=Navy;L[Thing]=Sun;return L;}
        break;
    case Angler:
        Woman=D(5)==0;Fresh(Woman);Tan(2);L.Girth*=1.08f;L.Top=D(2)?ETop::Shirt:ETop::Tee;L[Top]=D(2)?C(Olive):C(0x5f8fa8);L.Over=D(2)?EOver::Vest:EOver::None;L[Trim]=0xc7b184;L.Low=ELow::Trousers;L[Low]=Khaki;L.Shoe=EShoe::Boot;L[Shoe]=0x4f6b4a;Cover(D(2)?EHat::Bucket:EHat::Cap,D(2)?C(Olive):C(Khaki));if(D(2))L.Wear=EWear::Shades;
        break;
    case Surfer:
        Fresh(Woman);Tan(3);L[Hair]=D(2)?C(0xc79a62):D.Of(Natural);L.Hair=Woman?(D(2)?EHair::Wavy:EHair::Ponytail):(D(2)?EHair::Curtain:EHair::Quiff);L.Top=D(3)?ETop::Tank:ETop::Aloha;L[Top]=D.Of(Bright);L[Trim]=L[Top]==White?C(Teal):C(White);L.Low=ELow::Shorts;{static const C Boards[]={0x2aa7d8,0xff7f6d,0xffce4a,0x3c7a5a,0x2f4a75};L[Low]=D.Of(Boards);}if(L[Low]==L[Top])L[Low]=Navy;L.Shoe=EShoe::Slide;L[Shoe]=Navy;L.Girth*=.97f;
        break;
    case Blogger:
        Woman=D(3)>0;Fresh(Woman);L.Hair=Woman?(D(2)?EHair::Wavy:EHair::Long):EHair::Curtain;L[Hair]=D.Of(Dyed);L.Top=D(2)?ETop::Shirt:ETop::Tee;L[Top]=White;L[Trim]=Pink;L.Low=Woman?ELow::Skirt:ELow::Trousers;L[Low]=Woman?D.Of(Bright):C(Cream);if(L[Low]==White)L[Low]=Lilac;Cover(EHat::Bucket,L[Low]);L.Wear=D(2)?EWear::Shades:EWear::None;L.Bag=EBag::Sling;L[Bag]=Cream;
        break;
    case Remote:default:
        Fresh(Woman);L.Top=D(2)?ETop::Hoodie:ETop::Tee;{static const C Calm[]={Grey,0x5f6f86,Forest,Cream,0x8a7fae};L[Top]=D.Of(Calm);}L[Trim]=White;L.Low=D(2)?ELow::Trousers:ELow::Shorts;L[Low]=D(2)?C(0x5a6068):C(Khaki);Cover(EHat::Headphones,D(2)?C(White):C(Black));L.Bag=EBag::Backpack;L[Bag]=0x4b5560;if(D(2))L.Wear=EWear::Round;
        break;
    }
    {static const C Things[]={0xff6b5b,0x12b5a6,0xffc53d,0x3d8bff,0xf6a5be,0x8a6fe0,0xf7f7f4};L[Thing]=D.Of(Things);}
    return L;
}
}
}
