#pragma once
#include "CoreMinimal.h"

namespace Castle
{
enum class EFind : uint8 { None, Dew, Thread, Medal, Score, Ward, Relic };
enum class EDoor : uint8 { Open, Cracked, Ladder, Sluice, Lift, Seal };
struct FRoom
{
    const TCHAR* Name;
    int32 Col, Row;
    // Left to right, five connected terraces. One step is 80 cm.
    int32 Steps[5];
    int32 Fire, Beast, Cache;
    EFind Find;
    int32 Chapter;
};
struct FPassage
{
    int32 A, X, B, Y;
    EDoor Kind = EDoor::Open;
    int32 Other(int32 Id) const { return Id == A ? B : A; }
    int32 At(int32 Id) const { return Id == A ? X : Y; }
    bool Touches(int32 Id) const { return Id == A || Id == B; }
};
inline constexpr int32 None = -9999;
struct FChapter { const TCHAR* Map; const TCHAR* Number; const TCHAR* Name; int32 First, Last; const TCHAR* Song; };
inline constexpr FChapter Chapters[] = {
    {TEXT("L_Prologue"),TEXT("序章"),TEXT("同一段路，走过许多年"),0,13,TEXT("")},
    {TEXT("L_Village"),TEXT("第一章"),TEXT("无人村庄与寂静森林"),2,8,TEXT("故乡")},
    {TEXT("L_Poppies"),TEXT("第二章"),TEXT("落日花海"),14,18,TEXT("誓言")},
    {TEXT("L_Chapel"),TEXT("第三章"),TEXT("沉没教堂"),21,25,TEXT("麦穗")},
    {TEXT("L_Winter"),TEXT("第四章"),TEXT("永冬雪原"),28,32,TEXT("归途")},
    {TEXT("L_Capital"),TEXT("第五章"),TEXT("旧日王都"),35,39,TEXT("新生")},
    {TEXT("L_Finale"),TEXT("终章"),TEXT("琴室之前"),42,45,TEXT("")},
    {TEXT("L_Dawn"),TEXT("真终章"),TEXT("让每一扇窗自己亮起"),46,49,TEXT("")},
};
inline constexpr FRoom Core[] = {
    {TEXT("白塔花园"),0,1,{0,1,2,3,4},-687,None,-305,EFind::Thread,0},
    {TEXT("落钟长廊"),1,1,{3,2,1,1,0},None,None,394,EFind::Dew,0},
    {TEXT("旧村庭院"),0,1,{0,1,1,1,0},-362,None,320,EFind::Thread,1},
    {TEXT("荆棘断墙"),1,1,{0,1,3,2,1},None,-303,320,EFind::Dew,1},
    {TEXT("木马路口"),2,1,{1,0,0,1,2},None,304,-340,EFind::Thread,1},
    {TEXT("八音盒阁楼"),0,0,{2,3,1,1,2},None,None,-60,EFind::Score,1},
    {TEXT("听风檐廊"),2,0,{3,2,0,2,3},None,-310,350,EFind::Dew,1},
    {TEXT("旧井底"),1,2,{3,1,0,0,2},None,35,-98,EFind::Medal,1},
    {TEXT("林缘营地"),3,1,{2,1,0,0,1},-150,None,360,EFind::Dew,1},
    {TEXT("倒悬钟楼"),1,0,{1,3,2,0,2},None,30,12,EFind::Medal,1},
    {TEXT("暗渠"),2,2,{1,0,2,3,1},None,296,-275,EFind::Dew,1},
    {TEXT("无声水室"),3,2,{0,2,3,2,0},None,None,0,EFind::Ward,1},
    {TEXT("第三个黄昏"),2,1,{0,1,1,2,1},None,None,320,EFind::Medal,0},
    {TEXT("塔窗内侧"),3,1,{1,2,3,2,1},None,None,None,EFind::None,0},
    {TEXT("花海西坡"),0,1,{1,0,1,1,2},-342,None,None,EFind::None,2},
    {TEXT("铁甲遗骸"),1,1,{2,3,1,2,1},None,-280,297,EFind::Dew,2},
    {TEXT("长眠之碑"),2,1,{1,2,0,1,1},None,None,None,EFind::None,2},
    {TEXT("倒旗残墙"),3,1,{1,0,2,2,1},None,-280,297,EFind::Medal,2},
    {TEXT("落日隘口"),4,1,{1,1,0,1,1},None,None,297,EFind::Dew,2},
    {TEXT("战鼓台"),2,0,{2,1,3,1,1},None,-280,297,EFind::Thread,2},
    {TEXT("送别壁画"),3,0,{1,2,3,1,2},None,None,0,EFind::Score,2},
    {TEXT("水淹中庭"),0,1,{1,0,2,2,1},-342,None,None,EFind::None,3},
    {TEXT("斜塔栈桥"),1,1,{1,1,0,1,1},None,-280,297,EFind::Dew,3},
    {TEXT("空钟架"),2,1,{2,1,3,1,1},None,None,None,EFind::None,3},
    {TEXT("破窗回廊"),3,1,{1,2,2,1,2},None,-280,297,EFind::Medal,3},
    {TEXT("圣坛出口"),4,1,{2,0,1,3,1},None,None,297,EFind::Dew,3},
    {TEXT("风轮室"),2,0,{2,2,1,0,1},None,-280,297,EFind::Thread,3},
    {TEXT("管风琴阁"),3,0,{1,2,3,1,2},None,None,0,EFind::Score,3},
    {TEXT("驿站营火"),0,1,{1,2,2,1,2},-342,None,None,EFind::None,4},
    {TEXT("风雪邮路"),1,1,{2,0,1,3,2},None,-280,297,EFind::Dew,4},
    {TEXT("双轨冰谷"),2,1,{2,2,1,0,1},None,None,None,EFind::None,4},
    {TEXT("钢索断崖"),3,1,{1,3,2,1,1},None,-280,297,EFind::Medal,4},
    {TEXT("山口灯塔"),4,1,{1,2,3,2,1},None,None,297,EFind::Dew,4},
    {TEXT("驿站下层"),2,2,{1,1,1,1,1},None,-280,297,EFind::Thread,4},
    {TEXT("藏信阁楼"),3,2,{1,2,3,1,2},None,None,0,EFind::Score,4},
    {TEXT("旧都外郭"),0,1,{1,3,2,1,1},-342,None,None,EFind::None,5},
    {TEXT("王冠长街"),1,1,{1,2,3,2,1},None,-280,297,EFind::Dew,5},
    {TEXT("叩门壁画"),2,1,{1,1,1,1,1},None,None,None,EFind::None,5},
    {TEXT("翼下花园"),3,1,{1,2,0,2,1},None,-280,297,EFind::Medal,5},
    {TEXT("议事厅外"),4,1,{1,0,1,1,1},None,None,297,EFind::Dew,5},
    {TEXT("乐师侧廊"),2,0,{2,3,1,2,1},None,-280,297,EFind::Thread,5},
    {TEXT("旧音乐厅"),3,0,{1,2,3,1,2},None,None,0,EFind::Score,5},
    {TEXT("门前篝火"),0,1,{1,0,0,1,1},-342,None,None,EFind::None,6},
    {TEXT("守卫庭院"),1,1,{1,1,1,1,1},None,None,297,EFind::Dew,6},
    {TEXT("铜环之门"),2,1,{1,2,2,2,2},None,None,None,EFind::None,6},
    {TEXT("窗下琴室"),3,1,{2,1,1,1,1},None,None,297,EFind::Medal,6},
    {TEXT("渡河灯船"),0,1,{1,1,1,1,1},-330,None,None,EFind::None,7},
    {TEXT("南渠水门"),1,1,{1,2,1,1,1},None,None,-325,EFind::Dew,7},
    {TEXT("万民钟楼"),2,1,{1,1,2,1,1},None,None,None,EFind::None,7},
    {TEXT("黎明广场"),3,1,{1,1,1,1,1},None,None,None,EFind::None,7},
};
inline constexpr FPassage CoreLinks[] = {
    {0,606,1,-619},
    {1,619,12,-619},
    {12,619,13,-619},
    {13,619,2,-619},
    {2,619,3,-619},
    {3,619,4,-619},
    {4,619,8,-619},
    {4,0,6,0,EDoor::Cracked},
    {6,-619,9,619},
    {9,-619,5,619},
    {5,0,2,0,EDoor::Ladder},
    {3,0,7,-619,EDoor::Cracked},
    {7,619,10,-619},
    {10,619,11,-619},
    {11,619,4,-610,EDoor::Sluice},
    {8,619,14,-619},
    {14,619,15,-619},
    {15,619,16,-619},
    {16,619,17,-619},
    {17,619,18,-619},
    {16,0,19,-580,EDoor::Cracked},
    {19,619,20,-619},
    {20,470,17,0,EDoor::Ladder},
    {18,619,21,-619},
    {21,619,22,-619},
    {22,619,23,-619},
    {23,619,24,-619},
    {24,619,25,-619},
    {23,0,26,-580,EDoor::Cracked},
    {26,619,27,-619},
    {27,470,24,0,EDoor::Ladder},
    {25,619,28,-619},
    {28,619,29,-619},
    {29,619,30,-619},
    {30,619,31,-619},
    {31,619,32,-619},
    {30,0,33,-580,EDoor::Cracked},
    {33,619,34,-619},
    {34,470,31,0,EDoor::Ladder},
    {32,619,35,-619},
    {35,619,36,-619},
    {36,619,37,-619},
    {37,619,38,-619},
    {38,619,39,-619},
    {37,0,40,-580,EDoor::Cracked},
    {40,619,41,-619},
    {41,470,38,0,EDoor::Ladder},
    {39,619,42,-619},
    {42,619,43,-619},
    {43,619,44,-619},
    {44,619,45,-619},
    {46,619,47,-619},{47,619,48,-619},{48,619,49,-619},
};
#include "CastleWings.h"
inline constexpr int32 Span=1480;
inline int32 Center(int32 Id) { return Rooms[Id].Col*Span; }
inline int32 BaseZ(int32 Id) { return (1-Rooms[Id].Row)*1600; }
inline bool Corridor(const FPassage& L)
{
    return AdjacentFloor(L.A,L.B);
}
inline constexpr int32 Xs[] = {-740,-450,-150,150,450,740};
inline int32 Ground(int32 Room, float X)
{
    int32 Lane=0;
    while (Lane < 4 && X >= Xs[Lane+1]) ++Lane;
    return BaseZ(Room) + 80 * Rooms[Room].Steps[Lane];
}
// The lower route stays open under these one-way beams.
struct FBeam { int32 Id, X, Top, Width; };
inline constexpr FBeam Beams[] = {
    {20,-300,310,134},{20,-107,410,115},{20,0,530,122},
    {27,-300,310,134},{27,-107,410,115},{27,0,530,122},
    {34,-300,310,134},{34,-107,410,115},{34,0,530,122},
    {41,-300,310,134},{41,-107,410,115},{41,0,530,122},
    {5,-310,386,144},{5,-60,526,132},
    {7,-537,370,144},{7,-321,456,126},{7,-98,521,124},
    {9,556,312,144},{9,371,407,128},{9,192,473,112},{9,12,540,112},
    {11,285,320,142},{11,509,444,116},{11,281,510,108},{11,0,537,122}
};
inline int32 CacheHeight(int32 Id)
{
    if(Trial(Id)==ETrial::Ascent) return BaseZ(Id)+565;
    for(const auto& Beam:Beams)
        if(Beam.Id==Id && Beam.X==Rooms[Id].Cache) return BaseZ(Id)+Beam.Top;
    return Ground(Id,Rooms[Id].Cache);
}
#include "CastleBoard.h"
#include "CastleArms.h"
#include "CastleField.h"
// Keep optional memory shrines away from existing pickups, exits and enemies.
inline int32 MemorySpot(int32 Id)
{
    if(Id>=CoreRooms || Id==45 || Id==49 || Rooms[Id].Find==EFind::Score) return None;
    const auto& R=Rooms[Id];
    // The four-way village junction has a hatch at the center.
    if(Id==4) return 185;
    for(int32 X:{0,300,-300,560,-560,100,-100})
    {
        if(FMath::Abs(R.Fire-X)<200 || FMath::Abs(R.Beast-X)<265 || FMath::Abs(R.Cache-X)<200) continue;
        bool Free=true;
        for(int32 K=0;K<Edges;++K)
            if(Links[K].Touches(Id) && !Corridor(Links[K]) && FMath::Abs(Links[K].At(Id)-X)<200)
                Free=false;
        if(Free) return X;
    }
    return None;
}
struct FJourney
{
    FArmory Gear;
    static constexpr int32 MaxHeals = 3;
    int32 Room=0, Home=0, HP=100, MP=60, Charges=MaxHeals, Thread=0, Medal=0;
    bool Visited[RoomCount]={}, Looted[RoomCount]={}, Slain[RoomCount]={};
    bool Unlocked[Edges]={}, Traversed[Edges]={};
    uint8 Stages[RoomCount]={}, Waves[RoomCount]={}, Lamps[RoomCount]={};
    uint8 Devices[RoomCount]={};
    bool Feathers[RoomCount]={};
    float ActiveSeconds[RoomCount]={};
    int32 Spawn=-550;
    bool Solved[RoomCount]={};
    bool Allied=false, Confronted=false;
    float Seconds[UE_ARRAY_COUNT(Chapters)]={};
    bool OnMap(int32 Id) const
    {
        return Rooms[Id].Chapter==Rooms[Room].Chapter && Visited[Id];
    }
    bool OnMapEdge(int32 Edge) const
    {
        const auto& L=Links[Edge];
        return Traversed[Edge] && OnMap(L.A) && OnMap(L.B);
    }
    int32 Evidence() const
    {
        int32 N=0;
        for(int32 C=1;C<=5;++C) if(Solved[Wing(C,3,8)]) ++N;
        return N;
    }
    bool CanPersuade() const { return Evidence()==5; }
    int32 Lit(int32 C) const
    {
        int32 N=0;
        for(int32 D=0;D<Districts;++D) if(Solved[Wing(C,D,6)]) ++N;
        return N;
    }
    bool Complete(int32 C) const { return Lit(C)==Districts; }
    bool Cleared(int32 Id) const
    {
        switch(Trial(Id))
        {
            case ETrial::Cache: case ETrial::Ascent: return Looted[Id];
            case ETrial::Watch: return Slain[Id] && Solved[Id];
            case ETrial::Rest: return true;
            default: return Solved[Id];
        }
    }
    int32 BranchMissing(int32 Id) const
    {
        const int32 C=Rooms[Id].Chapter,D=District(Id);
        const auto B=Branch(C,D);
        const bool Deep=SiteOf(Id)==B.Deep();
        if(!Cleared(Wing(C,D,7))) return Wing(C,D,7);
        for(int32 X=2;X<=(Deep?B.ForkX:4);++X)
            if(!Cleared(Wing(C,D,7+X))) return Wing(C,D,7+X);
        const int32 Last=Wing(C,D,12);
        return Deep && !Cleared(Last)?Last:INDEX_NONE;
    }
    // A keepsake from this district can stand in for one ordinary mark.
    // Required marks are checked separately and cannot be bought off.
    int32 MarksNeeded(int32 Id) const
    {
        return Quota(Id)-int32(Looted[Wing(Rooms[Id].Chapter,District(Id),13)]);
    }
    int32 Missing(int32 Id) const
    {
        const int32 First=Id-SiteOf(Id);
        int32 Count=0,MissingId=INDEX_NONE;
        for(int32 S=1;S<=5;++S)
        {
            if(Cleared(First+S)) ++Count;
            else if(Mandatory(Id)&(1<<S)) return First+S;
            else if(MissingId==INDEX_NONE) MissingId=First+S;
        }
        return Count>=MarksNeeded(Id)?INDEX_NONE:MissingId;
    }
    int32 CompleteMarks(int32 Id) const
    {
        int32 N=0;
        const int32 W=Id-SiteOf(Id);
        for(int32 J=1;J<=5;++J) if(Cleared(W+J)) ++N;
        return N;
    }
    int32 RelicCount() const
    {
        int32 N=0;
        for(int32 I=OriginalRooms;I<RoomCount;++I) if(Looted[I] && Rooms[I].Find==EFind::Relic) ++N;
        return N;
    }
    int32 SongCount() const
    {
        int32 Result=0;
        for(int32 I=0;I<RoomCount;++I) if(Looted[I] && Rooms[I].Find==EFind::Score) ++Result;
        return Result;
    }
    int32 Plumes() const
    {
        int32 N=0;
        for(int32 C=0;C<8;++C)
            for(int32 D:{0,4}) N+=int32(Feathers[Wing(C,D)]);
        return N;
    }
    bool Heal()
    {
        if (HP<=0 || HP>=100 || Charges==0) return false;
        --Charges;
        HP=FMath::Min(100,HP+40+Plumes());
        return true;
    }
    bool CanEnter(int32 Edge) const
    {
        const auto& L=Links[Edge];
        if(!L.Touches(Room)) return false;
        if(L.Kind==EDoor::Seal)
        {
            if(Room==L.B) return true; // Backtrack even from a migrated save.
            return Solved[L.A] && (L.B>=CoreRooms || Complete(Rooms[L.A].Chapter));
        }
        return Unlocked[Edge] || L.Kind==EDoor::Open || L.Kind==EDoor::Lift ||
            (Room==L.A && (L.Kind==EDoor::Ladder || L.Kind==EDoor::Sluice));
    }
    void Rest()
    {
        HP=100; MP=60; Charges=MaxHeals;
    }
    bool Collect()
    {
        if (Looted[Room]) return false;
        switch (Rooms[Room].Find)
        {
            case EFind::Dew:
                if (Charges>=MaxHeals) return false;
                ++Charges;
                break;
            case EFind::Thread: ++Thread; break;
            case EFind::Medal: ++Medal; break;
            case EFind::None: return false;
            default: break;
        }
        Looted[Room]=true;
        return true;
    }
};
}
