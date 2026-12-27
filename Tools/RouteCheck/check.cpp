#include "CastleRoute.h"
#include <cassert>
#include <iostream>
#include <set>
#include <tuple>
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
int main()
{
    std::set<std::tuple<int,int,int>> Places;
    int Puzzles=0;
    for(int I=0;I<RoomCount;++I)
    {
        const auto& R=Rooms[I];
        assert(Places.emplace(R.Chapter,R.Col,R.Row).second);
        for(int J=1;J<5;++J) assert(abs(R.Steps[J]-R.Steps[J-1])<=2);
        if(Trial(I)==ETrial::Ascent)
        {
            for(int J=1;J<4;++J)
                assert(abs(Flight(I,J).X-Flight(I,J-1).X)<=210);
            assert(Flight(I,3).X==R.Cache && Flight(I,3).Top+BaseZ(I)==CacheHeight(I));
        }
        if(Trial(I)==ETrial::Glass || Trial(I)==ETrial::Stars || Trial(I)==ETrial::Bells)
        {
            FBoard B; B.Prepare(I);
            assert(!B.Done());
            if(Trial(I)==ETrial::Glass) assert(SolveGlass(B));
            if(Trial(I)==ETrial::Stars) assert(SolveStars(B));
            if(Trial(I)==ETrial::Bells)
                for(int K=1;K<=8;++K) assert(std::count(B.Cells,B.Cells+16,K)==2);
            ++Puzzles;
        }
    }
    for(int C=0;C<8;++C)
    {
        std::set<int> Reached{Chapters[C].First};
        for(int Pass=0;Pass<RoomCount;++Pass)
        {
            auto Old=Reached.size();
            for(int E=0;E<Edges;++E)
            {
                const auto& L=Links[E];
                assert(L.A!=L.B && L.A>=0 && L.A<RoomCount && L.B>=0 && L.B<RoomCount);
                if(Rooms[L.A].Chapter!=C || Rooms[L.B].Chapter!=C) continue;
                if(Corridor(L))
                {
                    assert(abs(Center(L.A)-Center(L.B))==Span);
                    assert(abs(Ground(L.A,L.X)-Ground(L.B,L.Y))<=160);
                }
                if(Reached.count(L.A)) Reached.insert(L.B);
                if(Reached.count(L.B) && L.Kind==EDoor::Open) Reached.insert(L.A);
            }
            if(Old==Reached.size()) break;
        }
        for(int I=0;I<RoomCount;++I) if(Rooms[I].Chapter==C) assert(Reached.count(I));
        std::cout<<Chapters[C].Map<<": "<<Reached.size()<<" reachable\n";
    }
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
