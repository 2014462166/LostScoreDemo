// Pure rules shared by the HUD and the route checks.
inline constexpr const TCHAR* Proofs[]={TEXT("封户簿"),TEXT("军需底联"),TEXT("铸造账"),TEXT("截信令"),TEXT("王印密诏")};
inline constexpr const TCHAR* Instruments[]={TEXT(""),TEXT("拨动八音盒"),TEXT("叩响铜鼓"),TEXT("引风入管"),TEXT("拼合散页"),TEXT("轻叩铜环")};

// Start with a serpentine solution. Reversing a suffix whose first cell
// touches the tail preserves the path, so every generated layout is solvable.
struct FLightPath
{
    int32 Solution[25]{}, Trail[25]{};
    int32 Count=0, Length=0;
    bool Active[25]{};
    static bool Neighbor(int32 A,int32 B)
    {
        return FMath::Abs(A%5-B%5)+FMath::Abs(A/5-B/5)==1;
    }
    void Prepare(uint32 Seed)
    {
        *this=FLightPath{};
        auto Next=[&](){ Seed=Seed*1664525u+1013904223u; return Seed>>9; };
        for(int32 I=0;I<25;++I) Solution[I]=(I/5)*5+(I/5%2?4-I%5:I%5);
        for(int32 Step=0;Step<75;++Step)
        {
            if(Step%5==0)
                for(int32 I=0;I<12;++I)
                {
                    const int32 Tmp=Solution[I];
                    Solution[I]=Solution[24-I]; Solution[24-I]=Tmp;
                }
            int32 Options[4]{},N=0;
            for(int32 I=0;I<23;++I)
                if(Neighbor(Solution[I],Solution[24])) Options[N++]=I;
            if(!N) continue;
            for(int32 A=Options[Next()%N]+1,B=24;A<B;++A,--B)
            {
                const int32 Tmp=Solution[A];
                Solution[A]=Solution[B]; Solution[B]=Tmp;
            }
        }
        Count=18+Next()%7;
        for(int32 I=0;I<Count;++I) Active[Solution[I]]=true;
        Trail[0]=Solution[0];
        Length=1;
    }
    bool Move(int32 Dx,int32 Dy)
    {
        const int32 At=Trail[Length-1],To=At+Dx+5*Dy;
        if(To<0 || To>=25 || !Neighbor(At,To) || !Active[To]) return false;
        if(Length>1 && To==Trail[Length-2]) { --Length; return false; }
        if(Length==Count || (To==Solution[Count-1] && Length<Count-1)) return false;
        for(int32 I=0;I<Length;++I) if(Trail[I]==To) return false;
        Trail[Length++]=To;
        return Length==Count;
    }
};

// Each witness at Dawn identifies a different piece of the original case.
inline constexpr int32 Testimony[]={3,0,2,1,4};
inline constexpr const TCHAR* Witnesses[]={
    TEXT("驿卒    回信在雪停前就到了。有人命我把它们锁进地窖。"),
    TEXT("村妇    孩子才生下来三天。是谁替她答了那一声愿意？"),
    TEXT("钟匠    那些哑掉的钟，最后都铸成了王室的誓环。"),
    TEXT("老兵    进村前夜，近卫就从粮仓领走了六桶火油。"),
    TEXT("菲比    哥哥把剑交给我的时候，就知道公主为何戴上魔冠。")};
static_assert(UE_ARRAY_COUNT(Testimony)==UE_ARRAY_COUNT(Witnesses));
constexpr int32 PreviousRounds(int32 Id)
{
    if(Id==49) return 2*UE_ARRAY_COUNT(Testimony);
    const ETrial T=Trial(Id);
    if(T==ETrial::Shrine || T==ETrial::Vault || T==ETrial::Cache) return 6;
    if(T==ETrial::Watch || T==ETrial::Ascent || T==ETrial::Rest) return 2;
    if(T==ETrial::Landing) return 2;
    return 3;
}
constexpr int32 Rounds(int32 Id)
{
    if(Id==49) return 10;
    if(Id==45) return 0;
    if(Trial(Id)==ETrial::Rest || Trial(Id)==ETrial::Archive || Trial(Id)==ETrial::Vault) return 1;
    return 0;
}
constexpr ETrial RoundKind(int32 Id,int32 Stage)
{
    constexpr ETrial Pool[]={ETrial::Stars,ETrial::Glass,ETrial::Bells,ETrial::Landing};
    if(Id==49) return Stage%2==0?ETrial::Hearing:Pool[(Stage/2)%4];
    const auto T=Trial(Id);
    if(T==ETrial::Archive && Rooms[Id].Find==EFind::Score && Stage==Rounds(Id)-1)
        return ETrial::Archive;
    int32 First=(Id*7+Rooms[Id].Chapter)%4;
    for(int32 K=0;K<4;++K) if(T==Pool[K]) First=K;
    return Pool[(First+Stage*(Id%2?1:3))%4];
}

struct FBoard
{
    int32 Cells[16]{};
    int32 Pattern=0;
    bool Complement=false;
    bool Pair(int32 A,int32 B) const
    {
        return Complement?Cells[A]+Cells[B]==9:Cells[A]==Cells[B];
    }
    bool Fixed[16]{};
    int32 Phrase[6]{};
    ETrial Kind=ETrial::Archive;

    void Toggle(int32 P)
    {
        for(int32 I=0;I<16;++I)
        {
            const int32 X=FMath::Abs(I%4-P%4),Y=FMath::Abs(I/4-P/4);
            const bool Touch=Pattern==0 ? X+Y<=1 : Pattern==1 ? X==Y && X<=1 :
                Pattern==2 ? X==0 || Y==0 : X<=1 && Y<=1;
            if(Touch) Cells[I]^=1;
        }
    }
    void Prepare(int32 Id,int32 Stage=0)
    {
        *this=FBoard{};
        Kind=RoundKind(Id,Stage);
        if(Kind==ETrial::Hearing) return;
        Pattern=(Rooms[Id].Chapter+District(Id)/2+Stage/2)%4;
        Complement=(Rooms[Id].Chapter+District(Id)+Stage/4)%2!=0;
        uint32 State=Id+101+Stage*1897;
        auto Rand=[&](int32 N){ State=State*1664525u+1013904223u; return int32((State>>12)%N); };
        if(Kind==ETrial::Archive)
        {
            constexpr int32 Patterns[][6]={{0,1,2,1,0,2},{2,0,1,2,1,0},{1,2,0,0,1,2},{2,1,2,0,1,0},{0,0,2,0,0,2}};
            for(int32 I=0;I<6;++I) Phrase[I]=Patterns[Rooms[Id].Chapter-1][I];
            return;
        }
        if(Kind==ETrial::Stars)
        {
            for(int32& V:Cells) V=1;
            // Work backwards from a lit window. Toggling twice is identity.
            for(int32 I=0;I<7+District(Id);++I) Toggle(Rand(16));
            if(Done()) Toggle(0);
        }
        else if(Kind==ETrial::Glass)
        {
            const int32 Shift=Rand(4),Step=Rand(2)?1:3;
            for(int32 I=0;I<16;++I)
                if(Rand(10)<4) { Fixed[I]=true; Cells[I]=1+(I/4+Step*(I%4)+Shift)%4; }
            Fixed[0]=false; Cells[0]=0;
        }
        else
        {
            for(int32 I=0;I<16;++I)
            {
                Cells[I]=I/2+1;
                const int32 J=Rand(I+1),V=Cells[I];
                Cells[I]=Cells[J]; Cells[J]=V;
            }
        }
    }
    bool Done() const
    {
        for(int32 I=0;I<16;++I)
        {
            if(Kind==ETrial::Stars && !Cells[I]) return false;
            if(Kind==ETrial::Bells && !Fixed[I]) return false;
            if(Kind==ETrial::Glass)
            {
                if(!Cells[I]) return false;
                for(int32 J=0;J<I;++J)
                    if((I/4==J/4 || I%4==J%4) && Cells[I]==Cells[J]) return false;
            }
        }
        return Kind!=ETrial::Archive;
    }
};
inline FBeam Flight(int32 Id,int32 J)
{
    const int32 Side=((Id/3+Id)%2?1:-1);
    constexpr int32 Paths[][4]={{-510,-340,-170,0},{-175,-345,-175,0},{-175,0,175,0}};
    return {Id,Side*Paths[(Id/5)%3][J],205+120*J,130};
}
