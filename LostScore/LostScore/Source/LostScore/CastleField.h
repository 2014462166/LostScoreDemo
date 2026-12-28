// Included in Castle after the room, beam and weapon tables.
enum class EField : uint8 { Spire, Hearth, Pennant, Sluice, Beacon, Mirror, Shade, Duet };

constexpr bool HasField(int32 Id)
{
    const ETrial T=Trial(Id);
    return T==ETrial::Stars || T==ETrial::Glass || T==ETrial::Bells || T==ETrial::Landing ||
           T==ETrial::Shrine || T==ETrial::Vault || T==ETrial::Cache;
}
constexpr bool Keystone(int32 Id)
{
    return Trial(Id)==ETrial::Shrine || Trial(Id)==ETrial::Vault || Trial(Id)==ETrial::Cache;
}
constexpr EField FieldKind(int32 Id)
{
    // The signature action returns at the shrine. Side rooms combine earlier motifs.
    constexpr int32 Score[8][6]={
        {0,1,2,0,5,4}, {1,0,2,4,1,5}, {2,4,0,6,2,1}, {3,0,5,3,1,6},
        {4,2,1,3,0,4}, {5,0,6,2,5,3}, {6,5,2,4,6,0}, {7,1,3,5,4,7}
    };
    const int32 C=Rooms[Id].Chapter,D=District(Id);
    const ETrial T=Trial(Id);
    if(T==ETrial::Stars || T==ETrial::Shrine) return EField(C);
    if(T==ETrial::Landing) return EField(Score[C][(D+4)%6]);
    if(T==ETrial::Vault) return EField(Score[C][(D+3)%6]);
    if(T==ETrial::Cache) return EField(Score[C][(D+1)%6]);
    return EField(Score[C][1+(D+(T==ETrial::Glass?0:2))%5]);
}

constexpr const TCHAR* FieldName(EField K)
{
    constexpr const TCHAR* Names[]={TEXT("追光塔"),TEXT("失火的家门"),TEXT("倒旗阵"),TEXT("潮下闸"),
        TEXT("接力烽台"),TEXT("折光阵"),TEXT("逆影庭"),TEXT("双声廊")};
    return Names[int32(K)];
}
constexpr const TCHAR* SiteName(int32 Id)
{
    return HasField(Id) && !Keystone(Id) && Trial(Id)!=ETrial::Landing ? FieldName(FieldKind(Id)) : Rooms[Id].Name;
}
constexpr int32 Quota(int32 Id)
{
    constexpr int32 Needed[][6]={{3,3,4,3,4,4},{3,4,3,4,3,5},{4,3,4,4,3,4},{3,4,4,3,4,5},
        {4,3,3,4,4,5},{3,4,3,4,4,5},{4,4,3,4,3,5},{3,3,4,4,4,5}};
    return Needed[Rooms[Id].Chapter][District(Id)];
}
constexpr int32 Mandatory(int32 Id)
{
    const int32 D=District(Id),W=Wing(Rooms[Id].Chapter,D);
    int32 Mask=0;
    for(int32 I=1;I<=5;++I)
    {
        const auto T=Trial(W+I);
        if(T==ETrial::Stars || (D==2 && T==ETrial::Watch) || (D==4 && T==ETrial::Ascent)) Mask|=1<<I;
    }
    return Mask;
}

// The outer pads can be embedded in the floor. Every pattern has a way up
// without an ability. Positions, silhouettes and widths vary independently.
constexpr FBeam FieldStep(int32 Id,int32 J)
{
    constexpr int32 Profiles[][6]={
        {208,330,452,550,425,300}, {300,421,533,454,332,208},
        {207,333,455,455,333,207}, {208,331,414,310,430,546},
        {534,410,286,410,334,208}, {208,332,454,338,452,332},
        {208,334,458,568,458,334}, {330,450,332,452,329,208},
        {80,216,350,350,216,80}, {80,218,346,437,326,208},
        {480,362,290,340,216,80}, {208,220,342,470,470,350},
        {208,322,448,448,322,208}, {208,322,308,308,322,208},
        {208,341,470,346,217,208}, {208,228,350,350,228,208},
        {208,334,396,492,389,518}, {518,389,492,396,334,208},
        {208,342,476,476,342,208}, {208,308,420,420,308,208}
    };
    constexpr int32 Positions[][6]={
        {-526,-319,-112,90,294,498}, {-562,-326,-100,100,326,562},
        {-502,-335,-118,118,335,502}, {-552,-326,-153,46,225,457},
        {-457,-225,-46,153,326,552}, {-560,-374,-142,64,309,545}
    };
    constexpr int32 Variants[][6]={
        {0,6,1,4,16,17}, {12,15,2,13,19,18}, {8,9,10,14,11,5}, {15,14,13,12,2,3},
        {9,10,8,5,11,16}, {13,14,4,7,3,11}, {7,16,17,5,0,4}, {2,13,12,15,18,19}
    };
    const auto K=FieldKind(Id);
    const int32 D=District(Id),S=SiteOf(Id);
    const int32 Seed=Id+7*D+Rooms[Id].Chapter*3;
    const int32 Pick=(D+(S==6?3:S==8?2:S==13?4:Trial(Id)==ETrial::Stars?0:1))%6;
    const int32 Shape=Variants[int32(K)][Pick];
    const int32 Layout=K==EField::Duet?Seed%3:Shape>=8 && Shape<=10?1:Seed%6;
    const int32 X=Positions[Layout][J],H=Profiles[Shape][J];
    const int32 Width=H==80?184:(Keystone(Id)?112:132)+((Seed+J*2)%4)*10;
    return {Id,X,H,Width};
}
constexpr bool HasLoft(int32 Id){ return SiteOf(Id)==0 && (District(Id)==0 || District(Id)==4); }
constexpr FBeam Loft(int32 Id){ return {Id,District(Id)==0?-515:521,385,166}; }
constexpr int32 FieldSize(int32 Id)
{
    return Keystone(Id) || District(Id)>=4 ? 6 : District(Id)>=2 ? 5 : 4;
}
constexpr int32 FieldOrder(int32 Id,int32 K)
{
    constexpr int32 Sequences[][6]={{0,1,2,3,4,5},{5,4,3,2,1,0},{2,1,0,5,4,3},
        {3,4,5,0,1,2},{0,2,1,3,5,4},{5,3,4,2,0,1}};
    return Sequences[(District(Id)+SiteOf(Id)+Rooms[Id].Chapter)%6][K];
}
constexpr int32 MirrorToggle(int32 J){return ((1<<J) | (2<<J) | ((1<<J)>>1))&63;}
constexpr int32 MirrorGoal(int32 Id)
{
    const int32 Code=1+((Id*19+District(Id)*7)%63);
    int32 Goal=0;
    for(int32 J=0;J<6;++J) if(Code&(1<<J)) Goal^=MirrorToggle(J);
    return Goal;
}
constexpr int32 FieldGoal(int32 Id)
{
    switch(FieldKind(Id))
    {
        case EField::Mirror: return MirrorGoal(Id);
        case EField::Hearth: return (Id%2?0x25:0x29);
        case EField::Sluice: return Keystone(Id)?0x33:0x23;
        case EField::Shade: case EField::Duet: return 63;
        default: break;
    }
    int32 Mask=0;
    for(int32 J=0;J<FieldSize(Id);++J) Mask|=1<<FieldOrder(Id,J);
    return Mask;
}
constexpr int32 NextLight(int32 Id,int32 Bits)
{
    for(int32 J=0;J<FieldSize(Id);++J)
        if(!(Bits&(1<<FieldOrder(Id,J)))) return FieldOrder(Id,J);
    return INDEX_NONE;
}
constexpr int32 FieldProgress(int32 Id,int32 Bits,int32 J)
{
    if(J<0 || J>=6) return Bits;
    const auto K=FieldKind(Id);
    if(K==EField::Mirror) return Bits^MirrorToggle(J);
    if(K==EField::Duet || K==EField::Shade) return Bits|(1<<J)|(1<<(5-J));
    if((K==EField::Beacon || K==EField::Spire) && NextLight(Id,Bits)!=J) return Bits;
    return Bits|((1<<J)&FieldGoal(Id));
}
