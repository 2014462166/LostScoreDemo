// Included inside namespace Castle after the original map tables.
// A procession visits six districts per chapter. Even districts run east,
// odd ones west. Two hidden rooms return via a one-way shortcut.
inline constexpr int32 Districts=6, Sites=9, CoreRooms=UE_ARRAY_COUNT(Core);
inline constexpr int32 WingSize=Districts*Sites;
inline constexpr int32 RoomCount=CoreRooms+WingSize*UE_ARRAY_COUNT(Chapters);
constexpr int32 Wing(int32 C,int32 D,int32 Site=0) { return CoreRooms+C*WingSize+D*Sites+Site; }
constexpr int32 District(int32 Id) { return Id<CoreRooms?-1:(Id-CoreRooms)%WingSize/Sites; }
constexpr int32 SiteOf(int32 Id) { return Id<CoreRooms?-1:(Id-CoreRooms)%Sites; }
constexpr int32 Anchor(int32 C) { return Chapters[C].First+1; }
constexpr int32 Direction(int32 D) { return D%2?-1:1; }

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

enum class ETrial : uint8 { Rest, Stars, Bells, Glass, Watch, Ascent, Shrine, Archive, Vault };
constexpr ETrial Trial(int32 Id)
{
    constexpr ETrial Order[][Sites]={
        {ETrial::Rest,ETrial::Ascent,ETrial::Stars,ETrial::Watch,ETrial::Glass,ETrial::Bells,ETrial::Shrine,ETrial::Ascent,ETrial::Vault},
        {ETrial::Rest,ETrial::Watch,ETrial::Glass,ETrial::Ascent,ETrial::Bells,ETrial::Stars,ETrial::Shrine,ETrial::Watch,ETrial::Vault},
        {ETrial::Rest,ETrial::Bells,ETrial::Ascent,ETrial::Glass,ETrial::Stars,ETrial::Watch,ETrial::Shrine,ETrial::Glass,ETrial::Vault},
        {ETrial::Rest,ETrial::Glass,ETrial::Watch,ETrial::Stars,ETrial::Bells,ETrial::Ascent,ETrial::Shrine,ETrial::Stars,ETrial::Vault}
    };
    return Id<CoreRooms?ETrial::Archive:Order[(Id-CoreRooms)/Sites%4][SiteOf(Id)];
}
constexpr const TCHAR* TrialName(ETrial T)
{
    constexpr const TCHAR* Names[]={TEXT("灯台"),TEXT("星盘"),TEXT("钟列"),TEXT("花窗"),TEXT("守门庭"),TEXT("悬梁"),TEXT("圣龛"),TEXT("藏室"),TEXT("密档")};
    return Names[int32(T)];
}
struct FRoomTable
{
    FRoom Data[RoomCount]{};
    constexpr const FRoom& operator[](int32 I) const { return Data[I]; }
    constexpr const FRoom* begin() const { return Data; }
    constexpr const FRoom* end() const { return Data+RoomCount; }
    constexpr FRoomTable()
    {
        for(int32 I=0;I<CoreRooms;++I) Data[I]=Core[I];
        for(int32 I=CoreRooms;I<RoomCount;++I)
        {
            const int32 C=(I-CoreRooms)/WingSize,D=District(I),S=SiteOf(I);
            const int32 X=S<7?S:2+S-7;
            const ETrial T=Trial(I);
            FRoom& R=Data[I];
            R={S==0?Tales[C][D].Name:TrialName(T),D%2?6-X:X,3+2*D+(S>=7),
               {1,1,1,1,1},None,None,None,EFind::None,C};
            if(S==0) R.Fire=-340*Direction(D);
            if(T==ETrial::Watch) R.Beast=0;
            if(T==ETrial::Ascent)
            {
                R.Find=EFind::Medal;
                R.Cache=0;
            }
            else if(S==6) { R.Find=EFind::Dew; R.Cache=-295*Direction(D); }
            if(T!=ETrial::Watch && T!=ETrial::Ascent)
            {
                R.Steps[1]=(I*7+D)%3;
                R.Steps[3]=(I*5+C)%3;
                R.Steps[2]=1+(I+D)%2;
            }
        }
    }
};
inline constexpr FRoomTable Rooms{};
inline constexpr int32 Edges=UE_ARRAY_COUNT(CoreLinks)+UE_ARRAY_COUNT(Chapters)*(Districts*10+1);
struct FPassages
{
    FPassage Data[Edges]{};
    constexpr const FPassage& operator[](int32 I) const { return Data[I]; }
    constexpr FPassages()
    {
        int32 N=0;
        for(const auto& L:CoreLinks) Data[N++]=L;
        for(int32 C=0;C<UE_ARRAY_COUNT(Chapters);++C)
        {
            Data[N++]={Anchor(C),495,Wing(C,0),-610};
            for(int32 D=0;D<Districts;++D)
            {
                const int32 W=Wing(C,D),K=Direction(D);
                for(int32 S=0;S<6;++S) Data[N++]={W+S,619*K,W+S+1,-619*K};
                Data[N++]={W+2,-435*K,W+7,-600*K,EDoor::Cracked};
                Data[N++]={W+7,619*K,W+8,-619*K};
                Data[N++]={W+8,480*K,W+4,437*K,EDoor::Ladder};
                if(D+1<Districts) Data[N++]={W+6,575*K,W+Sites,610*K};
                else Data[N++]={W+6,575*K,Chapters[C].Last,-472,EDoor::Ladder};
            }
        }
    }
};
inline constexpr FPassages Links{};
