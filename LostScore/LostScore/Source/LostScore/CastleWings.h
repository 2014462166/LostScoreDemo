// Included inside namespace Castle after the original map tables.
// Keep room IDs stable across route revisions. Each section runs west to east.
inline constexpr int32 Districts=6, Sites=9, CoreRooms=UE_ARRAY_COUNT(Core);
inline constexpr int32 WingSize=Districts*Sites;

// The first 482 room IDs belong to existing camp records. Append new
// locations in a separate block, preserving every previously earned clue.
inline constexpr int32 OriginalRooms=CoreRooms+WingSize*UE_ARRAY_COUNT(Chapters);
inline constexpr int32 AddedSites=5, MainRow=5;
inline constexpr int32 RoomCount=OriginalRooms+AddedSites*Districts*UE_ARRAY_COUNT(Chapters);
constexpr int32 Wing(int32 C,int32 D,int32 Site=0)
{
    return Site<Sites?CoreRooms+C*WingSize+D*Sites+Site:
        OriginalRooms+(C*Districts+D)*AddedSites+Site-Sites;
}
constexpr int32 SectionOf(int32 Id)
{
    return Id<OriginalRooms?(Id-CoreRooms)/Sites:(Id-OriginalRooms)/AddedSites;
}
constexpr int32 District(int32 Id) { return Id<CoreRooms?-1:SectionOf(Id)%Districts; }
constexpr int32 SiteOf(int32 Id)
{
    if(Id<CoreRooms) return -1;
    return Id<OriginalRooms?(Id-CoreRooms)%Sites:Sites+(Id-OriginalRooms)%AddedSites;
}
constexpr int32 Anchor(int32 C) { return C==1?4:Chapters[C].Last-1; }
constexpr bool IsSideRoom(int32 Id)
{
    if(Id>=CoreRooms) return SiteOf(Id)>=7;
    return Core[Id].Row!=1;
}

// A positive profile climbs first. A negative one descends first. Plan
// each chapter as a sequence of silhouettes rather than alternating floors.
inline constexpr int32 Courses[][Districts]={
    { 2, 1, 3,-5, 1, 6}, // White Tower: sheltered walk, vault, bell tower
    {-6, 2, 1,-4,-3, 5}, // Village: roof, village street, wells
    { 1,-1,-6, 3, 2, 5}, // Poppies: field, sunk trench, ridge
    {-4,-3, 1,-6,-2, 5}, // Chapel: submerged organ shafts
    { 3,-5, 1, 6,-4, 1}, // Winter: ravine and cable tower
    { 5, 4,-2, 3, 1, 6}, // Capital: balconies and high audience hall
    {-6, 3, 2, 1,-5,-4}, // Finale: broken stair and descending stage
    { 6,-5, 2, 4,-3, 1}  // Dawn: rise from the docks, approach the plaza
};
static_assert(UE_ARRAY_COUNT(Courses)==UE_ARRAY_COUNT(Chapters));
constexpr int32 BranchStep(int32 C,int32 D){ return Courses[C][D]>0?1:-1; }
constexpr int32 Profile(int32 C,int32 D){ return Courses[C][D]*BranchStep(C,D); }

// The last digit is the eastward column. The tens digit is the height
// away from the camp floor. Only adjacent cells in the route are connected.
inline constexpr int32 Ridges[][7]={
    {},
    {0,1, 2, 3, 4, 5,6},
    {0,1,11,12,13, 3,4},
    {0,1, 2,12,13,14,4},
    {0,1,11,12,13,14,4},
    {0,1, 2,12,13, 3,4},
    {0,1,11,21,22,12,2}
};
struct FOffsets
{
    int32 X[UE_ARRAY_COUNT(Chapters)][Districts+1]{};
    constexpr FOffsets()
    {
        for(int32 C=0;C<UE_ARRAY_COUNT(Chapters);++C)
            for(int32 D=0;D<Districts;++D)
                X[C][D+1]=X[C][D]+Ridges[Profile(C,D)][6]+1;
    }
};
inline constexpr FOffsets Starts{};

// ForkX is the original ordinal along the branch, not a world coordinate.
// Keep the identities of the fork, archive and relic stable in old saves.
enum class ESpur : uint8 { Gallery, Cliff, Hook, Belfry };
struct FBranch
{
    int32 ForkX, Turn;
    bool DeepVault;
    ESpur Form=ESpur::Gallery;
    constexpr int32 Far() const { return DeepVault?13:8; }
    constexpr int32 Deep() const { return DeepVault?8:13; }
    constexpr int32 Cell(int32 S) const
    {
        if(S==7) return 11;
        if(Form==ESpur::Belfry)
        {
            // A tight fork above the first landing; the arms double back.
            if(S==12) return 20;
            if(S==Deep()) return 10;
            return S==Far()?13:21+S-9;
        }
        if(Form==ESpur::Hook)
        {
            if(S==12) return 10+ForkX-1;
            if(S==Deep()) return ForkX==3?13:12;
            return S==Far()?24:21+S-9;
        }
        if(S==Far()) return Form==ESpur::Cliff?24:15;
        if(S==Deep()) return 20+ForkX+(Form==ESpur::Cliff?-1:Turn);
        return S==12?20+ForkX:10+S-7;
    }
    constexpr int32 Depth(int32 S) const { return S<7?0:Cell(S)/10; }
};
constexpr bool Shortcut(int32 D) { return D==1 || D==4; }
constexpr FBranch Branch(int32 C,int32 D)
{
    constexpr FBranch Shapes[]={{2,1,false},{4,-1,true},{3,-1,false},{3,1,true},{4,1,false},{2,-1,true}};
    auto B=Shapes[(D+C*5)%Districts];
    if(Profile(C,D)==6) B.Form=ESpur::Belfry;
    else if(!Shortcut(D) && B.ForkX>2 && Profile(C,D)!=1) B.Form=ESpur::Hook;
    else if(B.ForkX<4 && Profile(C,D)!=1) B.Form=ESpur::Cliff;
    return B;
}

// Split movement and camera bounds at each shaft. Two closed rooms may
// touch on the map without sharing a walkable floor through their wall.
constexpr int32 GalleryRun(int32 S,int32 P,const FBranch& B)
{
    if(S<=6)
    {
        if(P==1) return 0;
        if(P==6) return S<2?0:S==2?1:S<5?2:S-2;
        if(S<=(P==3 || P==5?2:1)) return 0;
        return S>=(P==2 || P==5?5:6)?2:1;
    }
    if(B.Form==ESpur::Belfry)
        return S==7?5:S==B.Deep()?6:S==B.Far()?7:8;
    if(S==12 || S==B.Deep()) return 5;
    if(B.Form==ESpur::Hook && S==7) return 6;
    if(B.Form==ESpur::Cliff && S==B.Far()) return 6;
    return 7;
}

inline constexpr const TCHAR* Treasures[][Districts]={
    {TEXT("木剑穗"),TEXT("压花书签"),TEXT("旧勋带"),TEXT("灯芯剪"),TEXT("星针"),TEXT("窗边羽")},
    {TEXT("面包模"),TEXT("小麦秤"),TEXT("木马鞍"),TEXT("空门牌"),TEXT("铜铃舌"),TEXT("布兔扣")},
    {TEXT("白鹿徽"),TEXT("红绳结"),TEXT("刻字铲"),TEXT("半枚月桂"),TEXT("花种袋"),TEXT("石匠锉")},
    {TEXT("水尺钉"),TEXT("风管簧"),TEXT("银钟耳"),TEXT("工匠印"),TEXT("琴键"),TEXT("麦车轮")},
    {TEXT("羊毛袖"),TEXT("冰橇钉"),TEXT("索铃"),TEXT("驿站戳"),TEXT("黑鳞片"),TEXT("纸灯芯")},
    {TEXT("贴金刷"),TEXT("小铜环"),TEXT("二人凳"),TEXT("椅背牌"),TEXT("试刻石"),TEXT("旧谱架")},
    {TEXT("烤面包签"),TEXT("铁锁舌"),TEXT("玻璃甲"),TEXT("褪色勋章"),TEXT("备用弦"),TEXT("冠带")},
    {TEXT("渡船票"),TEXT("断剑牌"),TEXT("闸轮栓"),TEXT("还信袋"),TEXT("议席签"),TEXT("新门环")}
};
static_assert(UE_ARRAY_COUNT(Treasures)==UE_ARRAY_COUNT(Chapters));

struct FProcession
{
    const TCHAR* Name;
    const TCHAR* Trace;
    const TCHAR* Secret;
};
inline constexpr FProcession Tales[][Districts]={
#include "CastleTales.inl"
};
static_assert(UE_ARRAY_COUNT(Tales)==UE_ARRAY_COUNT(Chapters));

enum class ETrial : uint8 { Rest, Stars, Bells, Glass, Watch, Ascent, Shrine, Archive, Vault, Cache, Landing, Hearing };
constexpr ETrial Trial(int32 Id)
{
    constexpr ETrial Order[][Sites]={
        {ETrial::Rest,ETrial::Ascent,ETrial::Stars,ETrial::Watch,ETrial::Glass,ETrial::Bells,ETrial::Shrine,ETrial::Ascent,ETrial::Vault},
        {ETrial::Rest,ETrial::Watch,ETrial::Glass,ETrial::Ascent,ETrial::Bells,ETrial::Stars,ETrial::Shrine,ETrial::Watch,ETrial::Vault},
        {ETrial::Rest,ETrial::Bells,ETrial::Ascent,ETrial::Glass,ETrial::Stars,ETrial::Watch,ETrial::Shrine,ETrial::Glass,ETrial::Vault},
        {ETrial::Rest,ETrial::Glass,ETrial::Watch,ETrial::Stars,ETrial::Bells,ETrial::Ascent,ETrial::Shrine,ETrial::Stars,ETrial::Vault}
    };
    if(Id<CoreRooms) return ETrial::Archive;
    const int32 S=SiteOf(Id),Index=SectionOf(Id);
    if(S<Sites) return Order[Index%4][S];
    if(S==13) return ETrial::Cache;
    if(S==12) return Index%2?ETrial::Ascent:ETrial::Watch;
    if(S==7+Branch(Index/Districts,Index%Districts).ForkX) return ETrial::Landing;
    return (Index+S)%2?ETrial::Watch:ETrial::Ascent;
}
constexpr const TCHAR* TrialName(ETrial T)
{
    constexpr const TCHAR* Names[]={TEXT("灯台"),TEXT("星盘"),TEXT("钟列"),TEXT("花窗"),TEXT("守门庭"),TEXT("悬梁"),TEXT("圣龛"),TEXT("藏室"),TEXT("密档"),TEXT("遗物"),TEXT("岔道"),TEXT("听证")};
    return Names[int32(T)];
}
struct FRoomTable
{
    FRoom Data[RoomCount]{};
    int32 Run[RoomCount]{};
    constexpr const FRoom& operator[](int32 I) const { return Data[I]; }
    constexpr const FRoom* begin() const { return Data; }
    constexpr const FRoom* end() const { return Data+RoomCount; }
    constexpr FRoomTable()
    {
        for(int32 I=0;I<CoreRooms;++I) Data[I]=Core[I];
        for(int32 I=CoreRooms;I<RoomCount;++I)
        {
            const int32 C=SectionOf(I)/Districts,D=District(I),S=SiteOf(I);
            const FBranch B=Branch(C,D);
            const int32 P=Profile(C,D);
            const int32 Cell=S<=6?Ridges[P][S]:B.Cell(S);
            const int32 Col=Starts.X[C][D]+Cell%10;
            const int32 Row=MainRow+Cell/10*(S<=6?-1:1)*BranchStep(C,D);
            Run[I]=GalleryRun(S,P,B);
            const ETrial T=Trial(I);
            FRoom& R=Data[I];
            R={S==0?Tales[C][D].Name:TrialName(T),Col,Row,
               {1,1,1,1,1},None,None,None,EFind::None,C};
            if(S==0) R.Fire=-340;
            if(T==ETrial::Landing){ R.Find=EFind::Dew; R.Cache=-318; }
            if(T==ETrial::Cache){ R.Name=Treasures[C][D]; R.Find=EFind::Relic; R.Cache=0; }
            if(T==ETrial::Watch) R.Beast=0;
            if(T==ETrial::Ascent)
            {
                R.Find=EFind::Medal;
                R.Cache=0;
            }
            else if(S==6) { R.Find=EFind::Dew; R.Cache=-295; }
            if(T!=ETrial::Watch && T!=ETrial::Ascent)
            {
                // Different contours inside a gallery. Leave the seam at
                // one step so a lift never opens onto a vertical wall.
                constexpr int32 Relief[][3]={
                    {1,1,1},{0,1,2},{2,1,0},{0,2,0},{2,0,2},
                    {1,3,2},{2,3,1},{2,2,0},{0,2,2}
                };
                const int32 Pattern=(P+C*3+D+S*5)%UE_ARRAY_COUNT(Relief);
                for(int32 J=0;J<3;++J) R.Steps[J+1]=Relief[Pattern][J];
            }
        }
    }
};
inline constexpr FRoomTable Rooms{};
inline constexpr int32 SectionEdges=10;
inline constexpr int32 OriginalEdges=UE_ARRAY_COUNT(CoreLinks)+UE_ARRAY_COUNT(Chapters)*Districts*SectionEdges;
inline constexpr int32 PreviousEdges=OriginalEdges+UE_ARRAY_COUNT(Chapters)*(Districts*4+2);
inline constexpr int32 Edges=PreviousEdges+UE_ARRAY_COUNT(Chapters)*2;
struct FPassages
{
    FPassage Data[Edges]{};
    constexpr const FPassage& operator[](int32 I) const { return Data[I]; }
    static constexpr FPassage Join(int32 A,int32 B,int32 LiftX=355)
    {
        const int32 Dx=Rooms[B].Col-Rooms[A].Col;
        if(!Dx) return {A,LiftX,B,LiftX,EDoor::Lift};
        return {A,Dx*619,B,-Dx*619};
    }
    constexpr FPassages()
    {
        int32 N=0;
        for(auto L:CoreLinks)
        {
            const int32 C=Rooms[L.A].Chapter;
            if(L.A==Anchor(C) && L.B==Chapters[C].Last)
                L={L.A,610,Wing(C,0),-610};
            Data[N++]=L;
        }
        for(int32 C=0;C<UE_ARRAY_COUNT(Chapters);++C)
            for(int32 D=0;D<Districts;++D)
            {
                const int32 W=Wing(C,D);
                for(int32 S=0;S<6;++S)
                    Data[N++]=Join(W+S,W+S+1,(S==2 && Profile(C,D)==6) || S==4?-355:355);
                Data[N++]={W+1,-330,W+7,-330,D%2?EDoor::Cracked:EDoor::Lift};
                Data[N++]=Join(W+7,Wing(C,D,9));
                Data[N++]=Join(Wing(C,D,9),Wing(C,D,10));
                const int32 Next=D+1<Districts?Wing(C,D+1):Chapters[C].Last;
                Data[N++]={W+6,610,Next,-610,EDoor::Seal};
            }
        for(int32 C=0;C<UE_ARRAY_COUNT(Chapters);++C)
            for(int32 D=0;D<Districts;++D)
            {
                const FBranch B=Branch(C,D);
                const int32 Fork=Wing(C,D,7+B.ForkX);
                Data[N++]=Join(Wing(C,D,10),Wing(C,D,11));
                Data[N++]=Join(Wing(C,D,11),Wing(C,D,B.Far()));
                Data[N++]=Join(Fork,Wing(C,D,12));
                Data[N++]=Join(Wing(C,D,12),Wing(C,D,B.Deep()));
                if(Shortcut(D))
                {
                    const bool Bend=Profile(C,D)==2;
                    const int32 From=Wing(C,D,Bend?10:11);
                    const int32 To=Wing(C,D,Bend?5:Profile(C,D)==1?4:6);
                    Data[N++]={From,-555,To,-555,EDoor::Ladder};
                }
            }
        // Through-grates can only be released from the far bank. Append to
        // avoid shifting any saved index for a pre-existing door.
        for(int32 C=0;C<UE_ARRAY_COUNT(Chapters);++C)
            for(int32 D=0;D<Districts;++D)
            {
                const int32 P=Profile(C,D);
                if(P==5 || P==6)
                    Data[N++]={Wing(C,D,P==5?5:6),-619,Wing(C,D,P==5?2:1),619,EDoor::Sluice};
            }
    }
};
inline constexpr FPassages Links{};
constexpr bool Shaft(const FPassage& L)
{
    return L.A>=CoreRooms && L.B>=CoreRooms && Rooms[L.A].Col==Rooms[L.B].Col;
}
constexpr bool AdjacentFloor(int32 A,int32 B)
{
    const auto& R=Rooms[A];
    if(R.Chapter!=Rooms[B].Chapter || R.Row!=Rooms[B].Row || District(A)!=District(B)) return false;
    if(A>=CoreRooms) return Rooms.Run[A]==Rooms.Run[B];
    const int32 End=Chapters[R.Chapter].Last;
    return (A==End)==(B==End);
}
constexpr int32 MapCol(int32 Id)
{
    const auto& R=Rooms[Id];
    const int32 Last=Chapters[R.Chapter].Last;
    if(Id>=CoreRooms) return Rooms[Last].Col+R.Col;
    return R.Col+(Id==Last?Starts.X[R.Chapter][Districts]:0);
}
constexpr int32 MapRow(int32 Id) { return Rooms[Id].Row-(Id>=CoreRooms?MainRow-1:0); }


// Count both directions, including locked and inter-chapter passages.
constexpr bool ValidExits()
{
    int32 Degree[RoomCount]{};
    for(int32 I=0;I<Edges;++I)
    {
        const auto& L=Links[I];
        if(L.A<0 || L.A>=RoomCount || L.B<0 || L.B>=RoomCount || L.A==L.B) return false;
        if(++Degree[L.A]>4 || ++Degree[L.B]>4) return false;
    }
    return true;
}
static_assert(ValidExits(), "Every scene must have at most four exits");
