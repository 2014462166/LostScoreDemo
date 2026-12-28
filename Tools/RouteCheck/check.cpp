#include "CastleWatch.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <set>
#include <tuple>
#include <vector>

#ifdef NDEBUG
#error Route checks require assert() to be enabled
#endif

using namespace Castle;
bool SolveGlass(FBoard& B,int I=0)
{
    if(I==16) return B.Done();
    if(B.Fixed[I]) return SolveGlass(B,I+1);
    for(int N=1;N<=4;++N)
    {
        bool Free=true;
        for(int J=0;J<16;++J)
            if((I/4==J/4 || I%4==J%4) && B.Cells[J]==N) Free=false;
        if(!Free) continue;
        B.Cells[I]=N;
        if(SolveGlass(B,I+1)) return true;
        B.Cells[I]=0;
    }
    return false;
}
bool SolveStars(FBoard B)
{
    for(int Mask=0;Mask<65536;++Mask)
    {
        FBoard A=B;
        for(int I=0;I<16;++I) if(Mask&(1<<I)) A.Toggle(I);
        if(A.Done()) return true;
    }
    return false;
}

using FLayout=std::vector<std::pair<int,int>>;
std::vector<int> Incident[RoomCount];

int Passage(int A,int B)
{
    for(int K:Incident[A]) if(Links[K].Other(A)==B) return K;
    std::cerr<<"Missing passage "<<A<<" to "<<B<<"\n";
    std::abort();
}

void CheckGeometry()
{
    std::set<std::pair<int,int>> Paths;
    std::set<std::tuple<int,int,int>> Atlas;
    for(int K=0;K<Edges;++K)
    {
        const auto& L=Links[K];
        assert(Paths.insert(std::minmax(L.A,L.B)).second);
        Incident[L.A].push_back(K);
        Incident[L.B].push_back(K);
        if(Corridor(L))
        {
            assert(L.Kind==EDoor::Open);
            assert(abs(Center(L.A)-Center(L.B))==Span);
            assert(abs(Ground(L.A,L.X)-Ground(L.B,L.Y))<=160);
            assert((Center(L.B)-Center(L.A))*L.X>0 && L.X*L.Y<0);
            assert(MapRow(L.A)==MapRow(L.B) && abs(MapCol(L.A)-MapCol(L.B))==1);
        }
        if(Shaft(L))
        {
            assert(!Corridor(L) && L.X==L.Y && abs(MapRow(L.A)-MapRow(L.B))==1);
            assert(Center(L.A)==Center(L.B) && MapCol(L.A)==MapCol(L.B));
            assert(abs(BaseZ(L.A)-BaseZ(L.B))==1600);
            for(int I:{L.A,L.B})
            {
                assert(abs(L.At(I))>=240 && abs(L.At(I))<=650);
                assert(abs(L.At(I)-Rooms[I].Fire)>190);
                assert(abs(L.At(I)-Rooms[I].Cache)>180);
            }
        }
    }
    int MaxDegree=0;
    for(int I=0;I<RoomCount;++I)
    {
        if(!Atlas.emplace(Rooms[I].Chapter,MapCol(I),MapRow(I)).second)
        {
            for(int J=0;J<I;++J)
                if(Rooms[J].Chapter==Rooms[I].Chapter && MapCol(J)==MapCol(I) && MapRow(J)==MapRow(I))
                    std::cerr<<"Atlas collision: rooms "<<J<<" and "<<I<<" chapter "<<Rooms[I].Chapter
                             <<" column "<<MapCol(I)<<" row "<<MapRow(I)<<"\n";
        }
        assert(MapRow(I)>=-1 && MapRow(I)<=3);
        std::set<int> Neighbors;
        std::vector<int> Doors;
        for(int K:Incident[I])
        {
            const auto& L=Links[K];
            Neighbors.insert(L.Other(I));
            if(Corridor(L)) continue;
            // Non-walkable exits share the interaction button (93 units either side).
            const int X=L.At(I);
            assert(abs(X)<=701);
            for(int Other:Doors) assert(abs(X-Other)>=186);
            Doors.push_back(X);
        }
        // The finale also transitions to Dawn by dialogue.
        if(I==45) Neighbors.insert(46);
        if(I==46) Neighbors.insert(45);
        assert(!Neighbors.empty() && Neighbors.size()<=4);
        if(SiteOf(I)==8 || SiteOf(I)==13) assert(Neighbors.size()==1);
        if(Trial(I)==ETrial::Landing) assert(Neighbors.size()>=3);
        MaxDegree=std::max(MaxDegree,int(Neighbors.size()));
        // FollowCamera clamps to all AdjacentFloor cells. A gap in that
        // interval would expose geometry with no corresponding traversable seam.
        int Lo=Center(I),Hi=Lo,Visible=0;
        for(int B=0;B<RoomCount;++B) if(AdjacentFloor(I,B))
        {
            Lo=std::min(Lo,Center(B));
            Hi=std::max(Hi,Center(B));
            ++Visible;
            if(abs(Center(B)-Center(I))==Span) assert(Corridor(Links[Passage(I,B)]));
        }
        assert(Visible==1+(Hi-Lo)/Span);
    }
    assert(Atlas.size()==RoomCount);
    std::cout<<"Maximum destinations: "<<MaxDegree<<"\n";
}

// Model the permanent flags written when using a door. A link which opens
// from one side must stay usable in reverse once crossed, including cracked walls.
void CheckTraversal(int K)
{
    FJourney Test;
    const auto& L=Links[K];
    Test.Room=L.B;
    const bool OneWay=L.Kind==EDoor::Ladder || L.Kind==EDoor::Sluice;
    assert(Test.CanEnter(K)==(!OneWay && L.Kind!=EDoor::Cracked));
    Test.Room=L.A;
    if(L.Kind==EDoor::Seal)
    {
        assert(!Test.CanEnter(K));
        const int C=Rooms[L.A].Chapter;
        Test.Solved[L.A]=true;
        if(L.B==Chapters[C].Last)
        {
            assert(!Test.CanEnter(K));
            for(int D=0;D<Districts;++D) Test.Solved[Wing(C,D,6)]=true;
        }
    }
    if(L.Kind==EDoor::Cracked)
    {
        assert(!Test.CanEnter(K));
        Test.Unlocked[K]=true;
    }
    assert(Test.CanEnter(K));
    Test.Unlocked[K]=Test.Traversed[K]=true;
    Test.Room=L.B;
    assert(Test.CanEnter(K));
}

void CheckBranch(int C,int D)
{
    const auto Layout=Branch(C,D);
    const int Fork=Wing(C,D,7+Layout.ForkX);
    assert(Trial(Fork)==ETrial::Landing);
    const auto& Entry=Links[Passage(Wing(C,D,1),Wing(C,D,7))];
    assert(Shaft(Entry) && Entry.Kind==(D%2?EDoor::Cracked:EDoor::Lift));
    assert(MapRow(Entry.B)-MapRow(Entry.A)==BranchStep(C,D));
    std::set<int> Both;
    for(int S:{8,13})
    {
        FJourney Side;
        const int End=Wing(C,D,S);
        int Previous=Entry.A,Count=0;
        for(int K:{7,9,10,11,12})
        {
            if(S==Layout.Far() && K==12) continue;
            if(S==Layout.Deep() && K!=12 && K>7+Layout.ForkX) continue;
            int Id=Wing(C,D,K);
            Passage(Previous,Id);
            assert(Side.BranchMissing(End)==Id);
            Side.Solved[Id]=Side.Slain[Id]=Side.Looted[Id]=true;
            Both.insert(Id);
            Previous=Id;
            ++Count;
        }
        Passage(Previous,End);
        Both.insert(End);
        assert(Count>=3 && Count<=5 && Side.BranchMissing(End)==INDEX_NONE);
        if(S==13)
        {
            Side.Room=End;
            assert(Side.Collect() && !Side.Collect() && Side.RelicCount()==1);
        }
    }
    assert(Both.size()==7);
}

void CheckWatch(int Id)
{
    for(int Wave=0;Wave<3;++Wave) for(int Target:{-700,-270,0,230,700})
    {
        const auto Plan=MakeWatch(Id,Wave,Target);
        assert(Plan.Wind>0 && Plan.Active>0 && Plan.Recover>0);
        assert(Plan.Lanes>0 && Plan.Lanes<=int(std::size(Plan.Lane)));
        assert(Plan.Position(0)==Plan.Home && Plan.Position(Plan.Period())==Plan.Home);
        assert(!Plan.Guards(0,Target) && !Plan.Guards(Plan.Wind+Plan.Active,Target));
        if(Rooms[Id].Chapter==0 && Wave>0) assert(Plan.Guards(.6f,Target));
        bool Moved=false,Attack=false;
        for(int Step=0;Step<=100;++Step)
        {
            const float T=Step*Plan.Period()/100;
            assert(abs(Plan.Position(T))<600);
            Moved|=Plan.Position(T)!=Plan.Home;
            bool Escape=false;
            for(int X=-700;X<=700;X+=35)
                for(int Height:{0,125})
                {
                    const bool Hit=Plan.Hits(T,float(X),float(Height));
                    if(T<Plan.Wind || T>Plan.Wind+Plan.Active) assert(!Hit);
                    Attack|=Hit;
                    Escape|=!Hit;
                }
            assert(Escape);
        }
        assert(Moved && Attack);
    }
}

// Test the exact six-bit transition table, including every state a player
// could save after a wrong turn, not just a single authored solution.
void CheckField(int Id)
{
    const int Goal=FieldGoal(Id);
    assert(Goal>0 && Goal<64);
    std::vector<int> Queue{0},Back{Goal},Predecessors[64];
    bool Seen[64]={true},CanFinish[64]{};
    CanFinish[Goal]=true;
    for(size_t I=0;I<Queue.size();++I) if(Queue[I]!=Goal)
        for(int J=0;J<6;++J)
        {
            const int Next=FieldProgress(Id,Queue[I],J);
            assert(Next>=0 && Next<64);
            Predecessors[Next].push_back(Queue[I]);
            if(!Seen[Next])
            {
                Seen[Next]=true;
                Queue.push_back(Next);
            }
        }
    for(size_t I=0;I<Back.size();++I)
        for(int Earlier:Predecessors[Back[I]]) if(!CanFinish[Earlier])
        {
            CanFinish[Earlier]=true;
            Back.push_back(Earlier);
        }
    assert(Seen[Goal] && Back.size()==Queue.size());

    // Hero speed, gravity and take-off speed from Tools/bake_chapters.py.
    // Start with all ledges reachable vertically from the walkable terraces.
    // For other hops, require enough airtime to travel centre to centre.
    constexpr double V=1200,G=980*3.67347,Speed=480;
    int Reachable=0;
    for(int J=0;J<6;++J)
    {
        const auto B=FieldStep(Id,J);
        const int Rise=B.Top+BaseZ(Id)-Ground(Id,B.X);
        assert(B.Id==Id && abs(B.X)+B.Width/2<Span/2 && (Rise>0 || (Rise==0 && B.Top==80)));
        if(Rise<=170) Reachable|=1<<J;
        if(J) assert(B.X-FieldStep(Id,J-1).X>=(B.Width+FieldStep(Id,J-1).Width)/2);
    }
    for(int Pass=0;Pass<6;++Pass)
        for(int J=0;J<6;++J) if(Reachable&(1<<J))
            for(int K=0;K<6;++K)
            {
                const auto A=FieldStep(Id,J),B=FieldStep(Id,K);
                const double Height=B.Top-A.Top;
                if(Height<=170 && abs(A.X-B.X)<Speed*(V+std::sqrt(V*V-2*G*Height))/G)
                    Reachable|=1<<K;
            }
    if(Reachable!=63) std::cerr<<"Unreachable field in room "<<Id<<" (platform mask "<<Reachable<<")\n";
    assert(Reachable==63);
}

// The optional feather ledges lie directly above a terrace. A first
// jump alone is insufficient there, even from any of the four other steps.
void CheckLoft(int Id)
{
    const auto B=Loft(Id);
    assert(B.Id==Id && Trial(Id)==ETrial::Rest && !HasField(Id));
    const int Rise=B.Top+BaseZ(Id)-Ground(Id,B.X);
    assert(abs(B.X)+B.Width/2<Span/2 && Rise>170 && Rise<=170+210);
    for(int J=0;J<5;++J)
    {
        const int Height=B.Top-80*Rooms[Id].Steps[J];
        if(Height>200) continue;
        // Include the capsule radius at take-off and the pickup radius on landing.
        const int Distance=std::max(Xs[J]-B.X,B.X-Xs[J+1])-28-79;
        const double Reach=480*(1200+std::sqrt(1200.*1200-7200.*Height))/3600;
        assert(Distance>Reach);
    }
}

void CheckFeathers()
{
    FJourney J;
    assert(J.Plumes()==0);
    int Count=0;
    for(int I=0;I<RoomCount;++I) if(HasLoft(I))
    {
        CheckLoft(I);
        J.Feathers[I]=true;
        ++Count;
        assert(J.Plumes()==Count);
        J.HP=20;
        J.Charges=FJourney::MaxHeals;
        assert(J.Heal() && J.HP==60+Count && J.Charges==2);
        J.HP=99;
        assert(J.Heal() && J.HP==100 && J.Charges==1);
        assert(!J.Heal() && J.Charges==1);
    }
    assert(Count==2*UE_ARRAY_COUNT(Chapters));
    std::cout<<Count<<" lofts, healing bonus OK\n";
}

void CheckMarks(int C,int D)
{
    const int First=Wing(C,D),Shrine=First+6;
    const int Required=Mandatory(Shrine),Needed=Quota(Shrine);
    assert(Required>0 && (Required&~62)==0 && Needed>=3 && Needed<=5);
    assert(FieldKind(Shrine)==EField(C));
    for(int Mask=0;Mask<64;Mask+=2) for(int Relic=0;Relic<=1;++Relic)
    {
        FJourney J;
        J.Looted[Wing(C,(D+1)%Districts,13)]=true;
        J.Looted[Wing(C,D,13)]=Relic;
        assert(J.MarksNeeded(Shrine)==Needed-Relic);
        int Count=0;
        for(int S=1;S<=5;++S) if(Mask&(1<<S))
        {
            J.Solved[First+S]=J.Slain[First+S]=J.Looted[First+S]=true;
            ++Count;
        }
        const int Missing=J.Missing(Shrine);
        assert(J.CompleteMarks(Shrine)==Count);
        assert((Missing==INDEX_NONE)==(Count>=Needed-Relic && (Mask&Required)==Required));
        if(Missing!=INDEX_NONE)
        {
            assert(Missing>First && Missing<Shrine && !J.Cleared(Missing));
            if(Required&~Mask) assert(Required&(1<<SiteOf(Missing)));
        }
    }
}

void CheckMap(int C)
{
    // Even when every chapter is known, geometry and reveal flags are local.
    FJourney J;
    std::fill_n(J.Visited,RoomCount,true);
    std::fill_n(J.Traversed,Edges,true);
    J.Room=Chapters[C].First;
    for(int I=0;I<RoomCount;++I) assert(J.OnMap(I)==(Rooms[I].Chapter==C));
    for(int K=0;K<Edges;++K)
    {
        const auto& L=Links[K];
        assert(J.OnMapEdge(K)==(Rooms[L.A].Chapter==C && Rooms[L.B].Chapter==C));
        for(int I:{L.A,L.B})
        {
            J.Visited[I]=false;
            assert(!J.OnMapEdge(K));
            J.Visited[I]=true;
        }
        J.Traversed[K]=false;
        assert(!J.OnMapEdge(K));
        J.Traversed[K]=true;
    }
}

FLayout CheckChapter(int C)
{
    CheckMap(C);
    std::set<EField> Mechanics;
    std::set<FLayout> ShrineContours;
    int MainMarks=0;
    for(int D=0;D<Districts;++D)
    {
        CheckBranch(C,D);
        CheckMarks(C,D);
        const int Shrine=Wing(C,D,6);
        MainMarks+=Quota(Shrine);
        FLayout Terraces;
        for(int J=0;J<6;++J)
        {
            const auto B=FieldStep(Shrine,J);
            Terraces.emplace_back(B.X,B.Top);
        }
        assert(ShrineContours.insert(Terraces).second);
        for(int S=1;S<=6;++S)
        {
            const int Id=Wing(C,D,S);
            if(HasField(Id)) Mechanics.insert(FieldKind(Id));
        }
    }
    assert(Mechanics.size()>=5 && Mechanics.count(EField(C)));
    assert(MainMarks>=21 && MainMarks<=23);
    int Ladders=0,Returns=0,Shafts=0;
    for(int K=0;K<Edges;++K)
    {
        const auto& L=Links[K];
        if(L.A<CoreRooms || Rooms[L.A].Chapter!=C) continue;
        if(L.Kind==EDoor::Ladder)
        {
            assert(IsSideRoom(L.A) && !IsSideRoom(L.B) && Shaft(L));
            ++Ladders;
        }
        if(L.Kind==EDoor::Sluice)
        {
            assert(!IsSideRoom(L.A) && !IsSideRoom(L.B) && !Corridor(L));
            assert(District(L.A)==District(L.B) && SiteOf(L.A)>SiteOf(L.B)+1);
            ++Returns;
        }
    }
    assert(Ladders==2 && Returns==2);
    FJourney J;
    FLayout Route;
    int Here=Chapters[C].First;
    for(;;)
    {
        Route.emplace_back(MapCol(Here),MapRow(Here));
        assert(Route.size()<RoomCount);
        if(Here==Chapters[C].Last) break;
        J.Room=Here;
        int Next=-1;
        for(int K:Incident[Here])
        {
            const auto& L=Links[K];
            if(L.A!=Here || L.Kind==EDoor::Sluice || L.Kind==EDoor::Ladder) continue;
            const int B=L.B;
            if(Rooms[B].Chapter!=C || IsSideRoom(B)) continue;
            assert(Next==-1);
            if(Shaft(L))
            {
                ++Shafts;
                assert(L.Kind==EDoor::Lift);
            }
            else
            {
                assert(MapCol(B)==MapCol(Here)+1 && MapRow(B)==MapRow(Here));
                assert(L.At(Here)>0 && L.At(B)<0);
            }
            if(L.Kind==EDoor::Seal)
            {
                assert(!J.CanEnter(K) && Trial(Here)==ETrial::Shrine);
                J.Solved[Here]=true;
            }
            assert(J.CanEnter(K));
            Next=B;
        }
        assert(Next>=0);
        Here=Next;
    }
    assert(J.Complete(C));
    // Walk every discovered route starting from a fresh set of locked shortcuts.
    std::set<int> Reached{Chapters[C].First};
    for(;;)
    {
        const auto Old=Reached.size();
        for(int K=0;K<Edges;++K)
        {
            const auto& L=Links[K];
            if(Rooms[L.A].Chapter!=C || Rooms[L.B].Chapter!=C) continue;
            for(int I:{L.A,L.B}) if(Reached.count(I))
            {
                J.Room=I;
                if(I==L.A && L.Kind==EDoor::Cracked) J.Unlocked[K]=true;
                if(J.CanEnter(K))
                {
                    J.Unlocked[K]=true;
                    Reached.insert(L.Other(I));
                }
            }
        }
        if(Reached.size()==Old) break;
    }
    int MainCount=0,Lofts=0;
    for(int I=0;I<RoomCount;++I) if(Rooms[I].Chapter==C)
    {
        assert(Reached.count(I));
        MainCount+=!IsSideRoom(I);
        if(HasLoft(I)) ++Lofts;
    }
    assert(Lofts==2 && Shafts>0);
    assert(Route.size()==size_t(MainCount));
    assert(MainCount==46 || MainCount==47);
    std::cout<<Chapters[C].Map<<": "<<Route.size()<<" main ("<<Shafts<<" lifts, "<<Returns<<" returns), "
             <<Reached.size()<<" total, "<<MainMarks<<" marks, "<<Mechanics.size()<<" field types, map isolated\n";
    return Route;
}

int main()
{
    std::set<std::tuple<int,int,int>> Places;
    FArmory Gear;
    assert(Gear.Valid() && Gear.Count()==1 && Gear.At(0)==SteelSword && Gear.At(1)==INDEX_NONE);
    for(int I=0;I<RoomCount;++I)
    {
        const int A=Warden(I);
        if(!A) continue;
        assert(Gear.Grant(A) && !Gear.Grant(A) && Gear.Valid());
        assert(Rare(A)?Trial(I)==ETrial::Cache:I==Chapters[Rooms[I].Chapter].Last);
        for(int Mode=0;Mode<=2;++Mode) assert(Range(A,Mode)>0);
    }
    assert(Gear.Count()==ArmCount && Cost(0)==0 && Cost(1)<Cost(2));
    for(int I=0;I<ArmCount;++I) assert(Gear.At(I)==I);
    Gear.Equipped=ArmCount;
    assert(!Gear.Valid());
    Gear.Equipped=Frost;
    Gear.Owned=1;
    assert(!Gear.Valid());
    std::cout<<"8 chapter drops, 2 rare drops, armory ordering and invalid saves OK\n";
    int Puzzles=0,Fields=0,Watches=0;
    for(int I=0;I<RoomCount;++I)
    {
        const auto& R=Rooms[I];
        assert(Places.emplace(R.Chapter,R.Col,R.Row).second);
        for(int J=1;J<5;++J) assert(abs(R.Steps[J]-R.Steps[J-1])<=2);
        if(Trial(I)==ETrial::Watch){ CheckWatch(I); ++Watches; }
        if(HasField(I)){ CheckField(I); ++Fields; }
        if(Trial(I)==ETrial::Ascent)
        {
            for(int J=1;J<4;++J)
                assert(abs(Flight(I,J).X-Flight(I,J-1).X)<=210);
            assert(Flight(I,3).X==R.Cache && Flight(I,3).Top+BaseZ(I)==CacheHeight(I));
        }
        if(I<CoreRooms && I!=45 && I!=49 && R.Find!=EFind::Score)
            assert(MemorySpot(I)!=None);
        if(I==45) continue;
        if(I==49) assert(std::set<int>(std::begin(Testimony),std::end(Testimony))==std::set<int>({0,1,2,3,4}));
        for(int Stage=0;Stage<Rounds(I);++Stage)
        {
            FBoard B; B.Prepare(I,Stage);
            if(B.Kind==ETrial::Glass) assert(!B.Done() && SolveGlass(B));
            if(B.Kind==ETrial::Stars) assert(!B.Done() && SolveStars(B));
            if(B.Kind==ETrial::Bells)
                for(int K=1;K<=8;++K) assert(std::count(B.Cells,B.Cells+16,K)==2);
            if(B.Kind==ETrial::Landing)
            {
                FLightPath P; P.Prepare(1207+31*I+Stage);
                assert(P.Count>=18 && P.Count<=24);
                assert(std::count(P.Active,P.Active+25,true)==P.Count);
                for(int K=1;K<P.Count;++K)
                {
                    const int A=P.Solution[K-1],To=P.Solution[K];
                    const int Dx=To%5-A%5,Dy=To/5-A/5;
                    if(K==1)
                    {
                        assert(!P.Move(Dx,Dy) && P.Length==2);
                        assert(!P.Move(-Dx,-Dy) && P.Length==1);
                    }
                    assert(P.Move(Dx,Dy)==(K==P.Count-1));
                    assert(P.Length==K+1);
                }
            }
            ++Puzzles;
        }
    }

    CheckFeathers();
    std::cout<<Fields<<" fields, "<<Watches<<" watch rooms, "<<UE_ARRAY_COUNT(Chapters)*Districts*64<<" seal combinations OK\n";
    CheckGeometry();
    for(int K=0;K<Edges;++K) CheckTraversal(K);
    std::set<FLayout> Profiles;
    for(int C=0;C<UE_ARRAY_COUNT(Chapters);++C) Profiles.insert(CheckChapter(C));
    std::cout<<Profiles.size()<<" distinct main layouts\n";
    assert(Profiles.size()==std::size(Chapters));
    for(int Mask=0;Mask<32;++Mask)
    {
        FJourney J;
        for(int C=1;C<=5;++C) J.Solved[Wing(C,3,8)]=Mask&(1<<(C-1));
        assert(J.CanPersuade()==(Mask==31));
        for(int I=0;I<RoomCount;++I) J.Looted[I]=true;
        assert(J.SongCount()==5 && J.CanPersuade()==(Mask==31));
    }
    std::cout<<RoomCount<<" sites, "<<Edges<<" edges, "<<Puzzles<<" boards, 32 evidence combinations OK\n";
}
