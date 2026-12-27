// Pure rules shared by the HUD and the route checks.
inline constexpr const TCHAR* Proofs[]={TEXT("封户簿"),TEXT("军需底联"),TEXT("铸造账"),TEXT("截信令"),TEXT("王印密诏")};
inline constexpr const TCHAR* Instruments[]={TEXT(""),TEXT("拨动八音盒"),TEXT("叩响铜鼓"),TEXT("引风入管"),TEXT("拼合散页"),TEXT("轻叩铜环")};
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
    void Prepare(int32 Id)
    {
        *this=FBoard{};
        Kind=Trial(Id);
        Pattern=(Rooms[Id].Chapter+District(Id)/2)%4;
        Complement=(Rooms[Id].Chapter+District(Id))%2!=0;
        uint32 State=Id+101;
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
