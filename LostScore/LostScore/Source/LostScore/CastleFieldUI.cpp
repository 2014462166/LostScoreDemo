#include "CastleHUD.h"
#include "PaperCharacter.h"
#include "Engine/Texture2D.h"

using namespace Castle;
namespace
{
constexpr uint32 BrassEdge=0xffdb99,WhiteWax=0xfff5d9,Dormant=0x716888,Cold=0x91eaff;
constexpr uint32 FieldDye[]={0xffdf96,0xffac59,0xff5749,0x67eaff,0x9cceff,0xdba6ff,0xff88bd,0xffdc85};
constexpr const TCHAR* Rule[]={
    TEXT("踏上闪光的星座，循光攀登"),TEXT("在下层炉前取火，送入三扇窗"),
    TEXT("靠近结绳，挥击斩落军旗"),TEXT("退潮时转动闸轮，避开深水"),
    TEXT("在余火熄灭前踏上下一盏灯"),TEXT("转动棱镜，令相邻镜光与上方星纹相合"),
    TEXT("踏出倒影，赶往对岸击碎它"),TEXT("让 Fll 留守一端，再踏上对侧琴座")
};
}
void ACastleHUD::DrawPerch(const FBeam& B,uint32 Hue,bool Lit)
{
    const float DX=Center(B.Id)-Origin();
    const auto G=Point(DX+B.X,BaseZ(B.Id)+B.Top);
    const float U=G.X,V=G.Y,W=(Point(DX+B.X+B.Width*.5f,BaseZ(B.Id)+B.Top).X-U);
    // The blade, hat and face stay visible while passing through a one-way ledge.
    const float Feet=Hero->GetActorLocation().Z-BaseZ(B.Id)-90;
    if(B.Id==Run.Room && FMath::Abs(X()-B.X)<B.Width*.5f+52 && Feet<B.Top-8 && Feet>B.Top-201)
    {
        for(int32 Side:{-1,1}) Box(U+Side*(W-4)-4,V,8,3,Hue,.85f);
        return;
    }
    Box(U-W,V,2*W,8,0x100f24,.81f);
    Box(U-W,V,2*W,2.5f,Hue);
    for(int32 D:{-1,1})
    {
        const float End=U+D*(W-4);
        Stroke(End,V,End-14*D,V+14,Hue,1.3f);
        Stroke(End,V,End,V+12,BrassEdge,1);
        Box(End-2,V-2,4,5,WhiteWax);
    }
    if(Lit) Glow(U,V,74,Hue,.62f);
}
void ACastleHUD::DrawField(int32 Id)
{
    const float DX=Center(Id)-Origin(),Z=BaseZ(Id);
    const bool Here=Id==Run.Room;
    if(HasLoft(Id))
    {
        const auto B=Loft(Id);
        DrawPerch(B,BrassEdge,false);
        const auto At=Point(DX+B.X,Z+B.Top);
        for(int32 D:{-1,1}) Stroke(At.X+D*64,At.Y,At.X+D*64,-10,Dormant,1);
        if(!Run.Feathers[Id])
        {
            const float V=At.Y-51-7*FMath::Sin(Clock*2);
            Glow(At.X,V,80,Cold,.77f);
            for(int32 I=-5;I<=5;++I)
            {
                const float W=12-FMath::Abs(I)*1.8f;
                Stroke(At.X+I*2-W,V-I*4,At.X+I*2+W,V-I*4-6,WhiteWax,2);
            }
            Stroke(At.X-17,V+33,At.X+11,V-22,BrassEdge,2);
            if(Here && !Run.Gear.Has(Sun) && FMath::Abs(X()-B.X)<124 && Panel==EPanel::Play)
                Label(TEXT("白塔的羽片在等一双能踏光的靴子"),800,146,20,BrassEdge,true);
        }
    }
    if(!HasField(Id)) return;
    const bool Clear=Run.Cleared(Id);
    const auto K=FieldKind(Id);
    const uint32 C=FieldDye[int32(K)];
    const int32 Goal=FieldGoal(Id),Bits=Clear?Goal:Run.Devices[Id];
    const bool Quiet=Bits==Goal;
    const bool Guide=Here && !Fighting && Panel==EPanel::Play && LiftEdge==INDEX_NONE;
    const int32 Next=NextLight(Id,Bits);
    const auto Altar=Point(DX,Ground(Id,0));
    if(K==EField::Sluice && !Quiet)
    {
        const float Level=Point(DX,Z+Flood(Id)).Y;
        const float L=Point(DX-740,Z).X,H=Point(DX+740,Z).X;
        Box(L,Level,H-L,FMath::Max(0.f,907.f-float(Level)),0x045589,.43f);
        for(int32 I=0;I<46;++I)
        {
            const float U=FMath::Lerp(L,H,I/46.f),X2=FMath::Lerp(L,H,(I+1)/46.f);
            const float P=Clock*3+I*.59f;
            Stroke(U,Level+FMath::Sin(P)*4,X2,Level+FMath::Sin(P+.59f)*4,Cold,2);
            if(I%3==0) Box(U,Level+12+FMath::Cos(P)*4,19,1.5f,WhiteWax,.56f);
        }
    }
    if(K==EField::Hearth && !Quiet)
    {
        Glow(Altar.X,Altar.Y-57,135,C,.94f);
        Icon(7,Altar.X-32,Altar.Y-62,64);
        if(Here && Carry>=0)
        {
            const auto P=Point(X(),Hero->GetActorLocation().Z+106);
            Flare(P.X,P.Y,19,C);
        }
    }
    for(int32 J=0;J<6;++J)
    {
        const auto B=FieldStep(Id,J);
        const auto P=Point(DX+B.X,Z+B.Top);
        const float U=P.X,V=P.Y-47;
        const bool Lit=(Bits&(1<<J))!=0;
        const bool Wanted=(Goal&(1<<J))!=0;
        const uint32 Tint=Lit?BrassEdge:Wanted?C:Dormant;
        DrawPerch(B,Tint,Lit);
        if(Quiet || (!Wanted && K!=EField::Mirror)) continue;
        const float Bob=FMath::Sin(Clock*3+J)*4;
        if(K==EField::Spire || K==EField::Beacon)
        {
            if(J==Next)
            {
                Glow(U,V,107,C,.95f);
                Dial(U,V,29+Bob*.57f,Clock*.57f,C,6);
                Flare(U,V,17+Bob,C);
            }
            else if(Lit) Flare(U,V,13,BrassEdge);
            else Box(U-3,V-3,6,6,Dormant);
            if(K==EField::Beacon)
            {
                for(int32 D:{-1,1}) Stroke(U+13*D,V+8,U+5*D,V+45,Tint,2);
                Stroke(U-15,V+8,U+15,V+8,WhiteWax,2);
            }
            if(Lit && K==EField::Spire)
                for(int32 I=1;I<FieldSize(Id);++I) if(FieldOrder(Id,I)==J)
                {
                    const auto Other=FieldStep(Id,FieldOrder(Id,I-1));
                    const auto End=Point(DX+Other.X,Z+Other.Top+47);
                    Stroke(U,V,End.X,End.Y,BrassEdge,1);
                }
        }
        if(K==EField::Hearth)
        {
            Box(U-22,V-24,44,62,0x1a1725);
            for(int32 D:{-1,1})
            {
                Stroke(U+24*D,V+39,U+24*D,V-22,BrassEdge,2);
                Stroke(U+24*D,V-22,U,V-41,BrassEdge,2);
                Box(U+10*D-7,V-17,14,45,Lit?C:0x364357,.95f);
            }
            if(Lit) Glow(U,V,111,C,.94f);
            else Flare(U,V+4,9,Cold);
        }
        if(K==EField::Pennant && !Lit)
        {
            Stroke(U,V-127,U,V+1,BrassEdge,2);
            for(int32 L=0;L<17;++L)
            {
                const float Y=V-104+L*4.7f,Shift=FMath::Sin(Clock*3+J+L*.24f)*5;
                const float W=L<11?19:19-(L-11)*3;
                Box(U+Shift-W,Y,2*W,5,L==0?BrassEdge:0x962238);
                Box(U+Shift-W,Y,2,5,BrassEdge);
            }
            Flare(U,V-3,12+Bob,C);
        }
        if(K==EField::Sluice)
        {
            Dial(U,V,29,Lit?Clock:0,Tint,8);
            Stroke(U-22,V,U+22,V,Tint,2);
            Stroke(U,V-22,U,V+22,Tint,2);
            if(!Lit && B.Top>=Flood(Id)) Flare(U,V,12+Bob,C);
        }
        if(K==EField::Mirror)
        {
            const uint32 FaceTint=Lit?0xf0c1ff:0x37284c;
            for(int32 D:{-1,1})
            {
                Stroke(U,V-28,U+D*17,V,BrassEdge,2);
                Stroke(U,V+28,U+D*17,V,BrassEdge,2);
                Stroke(U,V-19,U+D*9,V,FaceTint,6);
                Stroke(U,V+19,U+D*9,V,FaceTint,6);
            }
            if(Lit) Glow(U,V,60,C,.95f);
            if(Wanted) Flare(U,V-53,12,BrassEdge);
            else Box(U-4,V-55,8,6,Dormant);
            if(Lit==Wanted) Box(U-7,V+32,14,3,BrassEdge);
        }
        if(K==EField::Shade || K==EField::Duet)
        {
            if(!Lit) Dial(U,V+40,43,Clock*.7f,C,6,.24f);
            if(Here && Carry==J)
            {
                if(K==EField::Shade && Portrait)
                {
                    DrawTexture(Portrait,PadX+(U-176)*Scale,PadY+(P.Y-212)*Scale,352*Scale,240*Scale,
                        J>=3?.125f:0,0,J>=3?-.125f:.125f,1/3.f,FLinearColor(1,.15f,.46f,.72f));
                }
                else if(!Sovereign) Emblem(Lyre,U,V+16,.76f);
                Glow(U,V,128,C,.94f);
                if(K==EField::Duet)
                {
                    const auto Twin=FieldStep(Id,5-J);
                    const auto End=Point(DX+Twin.X,Z+Twin.Top+47);
                    Stroke(U,V,End.X,End.Y,BrassEdge,2);
                    Flare(End.X,End.Y,22,C);
                }
            }
        }
    }
    if(!Guide) return;
    if(K==EField::Pennant && !Quiet && (Keystone(Id) || District(Id)>0))
    {
        const float Phase=FMath::Fmod(FieldClock,3.6f);
        const auto B=FieldStep(Id,(int32(FieldClock/3.6f)+Id)%6);
        const auto P=Point(B.X,Ground(Id,B.X));
        if(Phase>2.1f)
        {
            Box(P.X-68,0,136,P.Y,0xec3553,Phase>3.29f?.49f:.13f);
            for(int32 I=-1;I<=1;++I) Ray(P.X+I*47,0,P.X+I*47,P.Y*FMath::Clamp((Phase-2.1f)/1.19f,0.f,1.f),3,C);
        }
    }
    if(Keystone(Id) && Quiet) Flare(Altar.X,Altar.Y-178,26,C);
    if(Clear) return;
    const FString Name=FString(Tales[Chapter][District(Id)].Name)+TEXT("  ·  ")+SiteName(Id);
    Label(Name,800,104,23,BrassEdge,true);
    const TCHAR* Hint=Quiet?TEXT("下层中央的印记已苏醒"):Rule[int32(K)];
    if(!Quiet && K==EField::Hearth && Carry>=0) Hint=TEXT("把火种送入一扇暗窗，再回炉边取火");
    if(!Quiet && K==EField::Duet && Carry>=0) Hint=TEXT("沿金线抵达另一端");
    if(Quiet || FieldClock<7.f || FMath::Abs(X())<160)
        Label(Hint,800,141,19,WhiteWax,true);
    if(Window>0)
    {
        Box(695,174,210,4,0x251933);
        Box(695,174,210*FMath::Min(1.f,Window/(Keystone(Id)?(K==EField::Shade?7.5f:8.f):10.f)),4,C);
    }
    if(Trial(Id)==ETrial::Shrine)
    {
        for(int32 S=1;S<=5;++S)
        {
            const float X1=Altar.X+(S-3)*26,V=Altar.Y-121;
            Box(X1-6,V-6,12,12,Run.Cleared(Id-6+S)?BrassEdge:Dormant);
            if(Mandatory(Id)&(1<<S)) Flare(X1,V-16,6,WhiteWax);
        }
        const int32 Needed=Run.MarksNeeded(Id);
        const FString Cost=FString::Printf(TEXT("印记  %d / %d"),FMath::Min(Needed,Run.CompleteMarks(Id)),Needed);
        Label(Cost+(Needed<Quota(Id)?TEXT("  ·  遗物 −1"):TEXT("")),Altar.X,Altar.Y-95,17,BrassEdge,true);
    }
}
