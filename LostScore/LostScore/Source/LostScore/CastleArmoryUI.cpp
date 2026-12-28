#include "CastleHUD.h"
#include "PaperCharacter.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "Engine/Texture2D.h"

using namespace Castle;
namespace
{
constexpr uint32 Ivory=0xfff8e6, Brass=0xf6d28a, Pale=0xb5cde5, Dark=0x0d0b1c;
constexpr int32 Hands[][2]={
#include "Grip.inl"
};
static_assert(UE_ARRAY_COUNT(Hands)==248);
FLinearColor LightColor(uint32 C,float Alpha)
{
    auto Tint=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
    Tint.A=Alpha;
    return Tint;
}
float Wave(float T){return FMath::Sin(PI*FMath::Clamp(T,0.f,1.f));}
}
void ACastleHUD::Emblem(int32 A,float U,float V,float Size,float Angle,int32 Facing,bool Mask)
{
    if(!Relics) return;
    const float Pivot=Mask?.5f:.625f;
    DrawTexture(Relics,PadX+(U-96*Size)*Scale,PadY+(V-256*Pivot*Size)*Scale,192*Size*Scale,256*Size*Scale,
        (A+(Facing<0?1:0))/11.f,Mask?.5f:0,Facing/11.f,.5f,LightColor(0xffffff,Opacity),
        BLEND_Translucent,1,false,Angle*Facing,FVector2D(.5f,Pivot));
}

void ACastleHUD::Glow(float U,float V,float R,uint32 C,float Alpha)
{
    if(!Relics || Alpha<=0 || R<=0) return;
    DrawTexture(Relics,PadX+(U-R)*Scale,PadY+(V-R)*Scale,2*R*Scale,2*R*Scale,
        0,.5f,1/11.f,.375f,LightColor(C,Alpha*Opacity),BLEND_Translucent);
}
void ACastleHUD::Flare(float U,float V,float R,uint32 C)
{
    Glow(U,V,3.7f*R,C,.68f);
    for(int32 S:{-1,1})
    {
        Stroke(U,V,U+R*.78f*S,V,C,1.4f);
        Stroke(U,V,U,V+R*S,C,1.5f);
        Stroke(U-R*.19f,V,U,V+R*.34f*S,Ivory,1.3f);
        Stroke(U+R*.19f,V,U,V+R*.34f*S,Ivory,1.3f);
    }
    Box(U-1.7f,V-1.7f,3.4f,3.4f,Ivory);
}
void ACastleHUD::Ray(float U,float V,float A,float B,float Width,uint32 Tint)
{
    const float Len=FMath::Sqrt((A-U)*(A-U)+(B-V)*(B-V));
    if(Len<1 || Width<.1f) return;
    const float Angle=FMath::RadiansToDegrees(FMath::Atan2(B-V,A-U));
    const float Soft=FMath::Max(10.f,Width*6);
    if(Relics)
    {
        // Stretch the radial falloff along the ray. Canvas lines don't alpha-blend their wide fringe.
        DrawTexture(Relics,PadX+((U+A)*.5f-Len)*Scale,PadY+((V+B)*.5f-Soft)*Scale,
            Len*2*Scale,Soft*2*Scale,0,.5f,1/11.f,.375f,LightColor(Tint,.79f*Opacity),
            BLEND_Translucent,1,false,Angle,FVector2D(.5f,.5f));
    }
    Stroke(U,V,A,B,Tint,FMath::Max(1.f,Width*.51f));
    Stroke(U,V,A,B,Ivory,FMath::Max(.8f,Width*.21f));
}
void ACastleHUD::Dial(float U,float V,float Radius,float Spin,uint32 Tint,int32 Teeth,float Ratio)
{
    const int32 N=Teeth*6;
    auto At=[&](float A,float R){return FVector2D(U+R*FMath::Cos(A),V+R*Ratio*FMath::Sin(A));};
    for(int32 I=0;I<N;++I)
    {
        const float A=Spin+2*PI*I/N,Step=2*PI/N;
        const auto Outer=At(A,Radius),Next=At(A+Step,Radius);
        Stroke(Outer.X,Outer.Y,Next.X,Next.Y,Tint,1.5f);
        const auto Inner=At(A,Radius*.89f),End=At(A+Step,Radius*.89f);
        if(I%6!=0) Stroke(Inner.X,Inner.Y,End.X,End.Y,Brass,1);
        if(I%6==0)
        {
            const auto Tip=At(A,Radius*1.11f),Tail=At(A,Radius*.79f);
            for(int32 S:{-1,1})
            {
                const auto Side=At(A+Step*.57f*S,Radius*.96f);
                Stroke(Tip.X,Tip.Y,Side.X,Side.Y,Ivory,1);
                Stroke(Tail.X,Tail.Y,Side.X,Side.Y,Tint,1);
            }
            Glow(Outer.X,Outer.Y,16,Tint,.85f);
        }
    }
}
void ACastleHUD::DrawGearPage()
{
    Box(719,337,2,332,0x495575);
    Row=FMath::Clamp(Row,0,Run.Gear.Count()-1);
    const int32 Top=FMath::Clamp(Row-2,0,FMath::Max(0,Run.Gear.Count()-5));
    for(int32 I=Top;I<FMath::Min(Top+5,Run.Gear.Count());++I)
    {
        const int32 A=Run.Gear.At(I),Y=342+(I-Top)*63;
        Box(315,Y,379,60,Row==I?0x273144:Dark,.88f);
        if(Row==I) Box(315,Y,3,60,Brass);
        Emblem(A,348,Y+39,.22f,25);
        Label(Arms[A].Name,398,Y+14,23,Row==I?Ivory:Pale);
        if(A==Run.Gear.Equipped) Label(TEXT("装备中"),606,Y+19,17,Brass);
    }
    const int32 A=Run.Gear.At(Row);
    const auto& Weapon=Arms[A];
    Glow(1008,407,156,Weapon.Color,.49f);
    Dial(1008,413,78,Clock*.05f,Weapon.Color,8);
    Emblem(A,1008+(A==Yew?0:-19),A==Yew?410:440,A==Yew?.98f:.76f,A==Yew?0:32);
    Label(Weapon.Name,1005,506,30,Weapon.Color,true);
    Label(Weapon.Basic,1005,552,21,Ivory,true);
    if(A)
    {
        Label(Weapon.Minor,1005,588,21,Pale,true);
        Label(Weapon.Major,1005,624,21,Brass,true);
    }
    Label(FString::Printf(TEXT("%d  /  %d"),Row+1,Run.Gear.Count()),505,678,19,Brass,true);
    Label(FString(Rare(A)?TEXT("禁忌  ·  "):A?TEXT("圣器  ·  "):TEXT("初始  ·  "))+Weapon.Owner,1005,683,20,Pale,true);
    Ornament(800,735,125,.75f);
}
void ACastleHUD::DrawCooldown()
{
    const int32 A=Run.Gear.Equipped;
    if(!A) return;
    for(int32 I=0;I<2;++I)
    {
        const float U=192+I*31,V=89;
        const float Remaining=I?MajorCD:MinorCD;
        const float T=1-Remaining/(I?13.f:4.f);
        const uint32 C=Run.MP<Cost(1+I)?0x657383:Arms[A].Color;
        if(Remaining<=0) Glow(U,V,19,C,.78f);
        for(int32 S:{-1,1})
        {
            Stroke(U-9,V,U,V+9*S,Brass,1);
            Stroke(U+9,V,U,V+9*S,Brass,1);
        }
        for(int32 J=0;J<14*T;++J)
        {
            const float W=7-FMath::Abs(7-J);
            Box(U-W,V+7-J,2*W,1.2f,C);
        }
    }
}
void ACastleHUD::DrawGuardian()
{
    if(!Guardian || !Fighting) return;
    const auto& Weapon=Arms[Guardian];
    const uint32 C=Weapon.Color;
    const auto B=Point(BossX,Ground(Run.Room,BossX));
    const float U=B.X,V=B.Y-147+FMath::Sin(Clock*3)*9;
    const float T=FMath::Clamp(CastTime/Warning(),0.f,1.f);
    const int32 S=BossX<X()?1:-1;
    const float Coat=Rare(Guardian)?1.29f:1.06f;
    Glow(U,V,240,C,.58f);
    Dial(U,V-67,113*Coat,Clock*.26f,C,12);
    Dial(U,B.Y,115*Coat,-Clock*.45f,C,8,.15f);
    for(int32 I=0;I<4;++I)
    {
        const float A=Clock*.8f+I*PI*.5f;
        Flare(U+120*Coat*FMath::Cos(A),V-57+120*Coat*FMath::Sin(A),10,C);
    }
    Emblem(Guardian,U,V,Coat,0,1,true);
    Emblem(Guardian,U+S*65*Coat,V+18,Coat*.91f,Struck?112:32-26*T,S);
    Glow(U,V-18,58,C,.76f);
    if(HitFlash>0) Glow(U,V,185,Ivory,HitFlash*6);
    Label(Weapon.Owner,800,51,28,Brass,true);
    Box(489,96,622,10,Dark);
    Box(492,99,616.f*BossHP/Weapon.Life,4,C);
    Ornament(800,119,95,.66f);
    if(CastTime>Warning()+.18f) return;
#if !UE_BUILD_SHIPPING
    if(Practice) return;
#endif
    const float H=Pattern==2?64:Struck?430:T*66+12;
    for(int32 J=-700;J<700;J+=20)
    {
        if(!Threat(J+10)) continue;
        const auto L=Point(J,Ground(Run.Room,J+10)),R=Point(J+20,Ground(Run.Room,J+10));
        Box(L.X,L.Y-H,R.X-L.X+1,H,0xff416a,Struck?.51f:.19f);
        Box(L.X,L.Y-6,R.X-L.X+1,6,0xff4260,.91f);
        if(J%60==0) Ray(L.X,L.Y,L.X,L.Y-H,Struck?6:2,0xff6382);
    }
}

void ACastleHUD::DrawArmory(const FVector2D& P,float Unit)
{
    const int32 A=Run.Gear.Equipped;
    if(!Rig || !Relics || !A) return;
    auto* Sprite=Hero->GetSprite();
    const auto* Flip=Sprite->GetFlipbook();
    const bool StrikeNow=Swing>0;
    const int32 S=StrikeNow?Face:(Hero->GetActorForwardVector().X<0?-1:1);
    const float T=1-Swing/Duration,K=Unit*90/92;
    const bool Casting=A==Sun || A==Tide || A==Orbit || A==Lyre;
    const uint32 C=Arms[A].Color;
    int32 Cell=0;
    float Angle=A==Yew?0:Casting?16:A==Spear?64:77;
    if(StrikeNow)
    {
        const bool Invoke=Casting || Skill==2;
        Cell=(Invoke?216:A==Yew?232:200)+FMath::Clamp(int32(T*16),0,15);
        if(Invoke) Angle=14+22*Wave(T);
        else if(A!=Yew) Angle=75-95*Wave(FMath::Min(T*1.9f,1.f))+65*Wave((T-.31f)*1.52f);
    }
    else if(Flip)
    {
        const FString Name=Flip->GetName();
        const int32 Offset=Name.EndsWith(TEXT("Run"))?24:Name.EndsWith(TEXT("Rise"))?40:
            Name.EndsWith(TEXT("Fall"))?48:Name.EndsWith(TEXT("Nap"))?56:
            Name.EndsWith(TEXT("Hat"))?104:Name.EndsWith(TEXT("Polish"))?152:0;
        Cell=Offset+FMath::Clamp(Sprite->GetPlaybackPositionInFrames(),0,Offset==0?23:Offset==24?15:Offset>=56?47:7);
        if(Offset==152) Angle-=34*Wave((Cell-152)/48.f);
        if(A!=Yew) Angle+=3*FMath::Sin(Clock*2);
    }
    DrawTexture(Rig,PadX+(P.X-176*K)*Scale,PadY+(P.Y-120*K)*Scale,352*K*Scale,240*K*Scale,
        (Cell%16+(S<0?1:0))/16.f,(Cell/16)/16.f,S/16.f,1/16.f);
    const float U=P.X+S*Hands[Cell][0]*K,V=P.Y+Hands[Cell][1]*K;
    if(A==Orbit) Angle=Clock*100;
    if(A==Yew && StrikeNow && Skill!=2)
    {
        const float Pull=34*Wave(T*2.22f);
        for(int32 D:{-1,1}) Stroke(U-S*34*K,V+70*D*K,U-S*(48+Pull)*K,V,Ivory,1.15f);
        if(Pull>0) Ray(U-S*(48+Pull)*K,V,U+S*(76-Pull)*K,V,2,C);
    }
    const float Size=K*(A==Yew?.94f:A==Orbit?.72f:A==Spear?1.18f:.84f);
    const float Pivot=A==Orbit?46*Size:0;
    const float Rad=FMath::DegreesToRadians(Angle);
    Emblem(A,U-S*Pivot*FMath::Sin(Rad),V+Pivot*FMath::Cos(Rad),Size,Angle,S);
    Glow(U+S*FMath::Sin(Rad)*Size*105,V-FMath::Cos(Rad)*Size*105,41,C,.45f);
    if(Barrier || Invulnerable>0 || Rage>0) Dial(P.X,P.Y,98,Clock*.67f,C,10);
    for(int32 I=0;I<Satellites+Notes;++I)
    {
        const float B=Clock*3+I*PI*2/3;
        Flare(P.X+100*FMath::Cos(B),P.Y+47*FMath::Sin(B),17,C);
    }
    if(Frozen>0 || SunBrand>0 || Fire>0)
    {
        const int32 Target=Fighting?BossX:BeastPosition(Run.Room);
        if(Target!=None && (Fighting || BeastHP>0))
        {
            const auto B=Point(Target,Ground(Run.Room,Target)+76);
            Dial(B.X,B.Y,65,Clock*.33f,C,6);
            Flare(B.X,B.Y-72,17,C);
        }
    }
    if(FXTime>0 && Skill!=2) PaintStrike(Unit);
    if(Impact>0)
    {
        const float Q=1-Impact/.32f;
        const auto At=Point(ImpactX,Ground(Run.Room,ImpactX)+89);
        Glow(At.X,At.Y,187*(1-Q),C,.96f);
        for(int32 I=0;I<16;++I)
        {
            const float B=I*2.4f,D=Q*(55+(I%5)*19);
            const auto End=At+FVector2D(FMath::Cos(B),FMath::Sin(B))*D;
            Stroke(End.X,End.Y,End.X+(End.X-At.X)*.24f,End.Y+(End.Y-At.Y)*.24f,I%2?Ivory:C,2);
        }
    }
}

// Screen-space ornaments follow projected world anchors. Normal casts never
// tint the whole view. Ultimates bloom once and taper before movement resumes.
void ACastleHUD::PaintStrike(float Unit)
{
    const int32 A=Run.Gear.Equipped;
    const float T=FMath::Clamp(1-FXTime/FXLength,0.f,1.f);
    const float Strength=Wave(T),S=Face;
    const bool Great=Skill==2;
    const float FireT=FMath::SmoothStep(.23f,.58f,T);
    const float Rise=FMath::SmoothStep(0.f,.42f,T);
    const auto AnchorPoint=Point(FXStart,FXHeight);
    const float U=AnchorPoint.X,V=AnchorPoint.Y;
    const auto EndPoint=Point(FXEnd,Ground(Run.Room,FXEnd)+84);
    const float EndX=EndPoint.X,EndY=EndPoint.Y;
    const uint32 C=Arms[A].Color;
    const float Saved=Opacity;
    Opacity=Saved*FMath::Min(1.f,Strength*2.5f);
    auto Arc=[&](float X0,float Y0,float R,float Begin,float Length,float Thick,uint32 Color)
    {
        for(int32 I=1;I<=35;++I)
        {
            const float B=Begin+Length*(I-1)/35,A2=Begin+Length*I/35;
            const float R2=R+I*.36f;
            Stroke(X0+S*R2*FMath::Cos(B),Y0+R2*FMath::Sin(B),X0+S*R2*FMath::Cos(A2),Y0+R2*FMath::Sin(A2),
                Color,.8f+Thick*FMath::Sin(PI*I/36));
        }
    };
    auto Shard=[&](float X0,float Y0,float DX,float DY,float R)
    {
        const float X1=X0+DX,Y1=Y0+DY;
        Glow(X1,Y1,2*R,C,.7f);
        Ray(X0,Y0,X1,Y1,3,C);
        for(int32 J:{-1,1})
        {
            const float X2=X0+DX*.28f+J*R,Y2=Y0+DY*.28f;
            Stroke(X0,Y0,X2,Y2,C,2);
            Stroke(X2,Y2,X1,Y1,J<0?Ivory:C,2);
            Stroke(X2,Y2,X0+DX*.63f,Y0+DY*.63f,C,1);
        }
    };
    if(Great)
    {
        Box(0,0,1600,900,A==Blood?0x260317:A==Frost?0x071835:0x100925,.72f*Strength);
        Glow(U,V,520,C,.43f*Strength);
        // One expanding field of motes, with individual lifetimes and paths.
        for(int32 J=1;J<=74;++J)
        {
            const float Phase=FMath::Fmod(T+J*.618f,1.f);
            const float PX=FMath::Fmod(J*371.9f+80*FMath::Sin(J+T*5),1600.f);
            const float PY=(A==Frost || A==Yew)?Phase*900:900-Phase*900;
            const float R=(4+J%12)*Wave(Phase);
            if(J%4==0) Flare(PX,PY,R,C);
            else Stroke(PX,PY,PX-S*R*.48f,PY+R,J%2?C:Ivory,1.7f);
        }
    }
    if(A==Sun)
    {
        if(Great)
        {
            const float X0=800,Y0=231;
            Glow(X0,Y0,565,C,.96f);
            for(int32 J=0;J<36;++J)
            {
                const float B=J*PI/18+.24f*T;
                const float R=(J%3?218:370)*Rise;
                Stroke(X0+86*FMath::Cos(B),Y0+86*FMath::Sin(B),X0+R*FMath::Cos(B),Y0+R*FMath::Sin(B),Brass,J%3?1:3);
            }
            for(int32 D:{-1,1})
                for(int32 J=0;J<9;++J)
                {
                    const float SX=800+D*(142+J*27)*Rise,SY=211+J*11;
                    const float EX=SX+D*(374-J*26)*Rise,EY=SY-185+J*20+T*34;
                    Ray(SX,SY,EX,EY,7,C);
                    const float Bend=J*1.65f;
                    for(int32 Feather=0;Feather<9;++Feather)
                    {
                        const float F=Feather/9.f;
                        const float X2=FMath::Lerp(SX,EX,F),Y2=FMath::Lerp(SY,EY,F);
                        Stroke(X2,Y2,X2+D*(32-Bend),Y2+12*Wave(F),J%2?Ivory:Brass,1);
                    }
                    Stroke(SX,SY+19,EX,EY,Ivory,1.7f);
                    Flare(SX,SY,9,C);
                }
            Dial(X0,Y0,172*Rise,T*.7f,C,16);
            Dial(X0,Y0,117*Rise,-T*1.3f,Ivory,8);
            Emblem(Sun,800,374,1.28f);
            Flare(X0,Y0,62*Strength,C);
            for(int32 J=-3;J<=3;++J)
            {
                const float X1=800+J*224;
                const float Reach=FMath::SmoothStep(.19f+FMath::Abs(J)*.042f,.48f+FMath::Abs(J)*.04f,T);
                const float Y1=Reach*773;
                if(Reach>0 && (J || Y1>262))
                {
                    Ray(X1,J?0:262,X1,Y1,(J?10:19)*Strength,C);
                    Dial(X1,Y1,104*Strength,T,C,8,.17f);
                    Flare(X1,Y1,42*Strength,C);
                }
            }
        }
        else
        {
            Dial(U+S*95,V-29,Skill?81:39,T*2,C,8);
            const float Q=FMath::SmoothStep(.06f,.4f,T);
            const float X1=FMath::Lerp(U+S*90,EndX,Q),Y1=FMath::Lerp(V-29,EndY,Q);
            Ray(U+S*90,V-29,X1,Y1,(Skill?14:5)*Strength,C);
            Flare(X1,Y1,29,C);
            if(Skill) Dial(X1,Y1,72*Rise,-T*2,C,10);
        }
    }
    else if(A==Yew)
    {
        const int32 N=Great?23:Skill?5:1;
        for(int32 J=0;J<N;++J)
        {
            const float Q=Great?FMath::Fmod(T*1.45f+J*.372f,1.f):FMath::SmoothStep(.09f,.49f,T);
            const float X1=Great?J*78+S*(Q-.5f)*350:FMath::Lerp(U+S*53,EndX,Q);
            const float Y1=Great?Q*910:FMath::Lerp(V,EndY,Q)+(Skill?(J-2)*53*Wave(Q):0);
            const float DX=Great?S*43:FMath::Clamp(X1-U-S*53,-113.f,113.f);
            const float DY=Great?111:DX*(Y1-V)/FMath::Max(1.f,FMath::Abs(X1-U-S*53))*S;
            Ray(X1-DX,Y1-DY,X1,Y1,4,C);
            for(int32 D:{-1,1}) Stroke(X1,Y1,X1-DX*.16f+DY*.055f*D,Y1-DY*.16f-DX*.055f*D,Ivory,2);
            Flare(X1,Y1,10,C);
        }
        if(Great)
            for(int32 J=0;J<5;++J) Dial(151+J*326,88+J%2*47,124*Rise,T,C,9,.3f);
    }
    else if(A==Spear)
    {
        const int32 N=Great?9:Skill?3:1;
        for(int32 J=0;J<N;++J)
        {
            const float Offset=(J-N/2)*(Great?56:33);
            const float X1=U+S*Unit*Range(A,Skill)*FMath::SmoothStep(.05f+J*.018f,.45f+J*.015f,T);
            const float Y1=V+Offset;
            if(Great) Emblem(Spear,X1-S*111,Y1,.82f,90,Face);
            Ray(U+S*16,Y1,X1,Y1,Skill?9:4,C);
            for(int32 D:{-1,1}) Ray(X1,Y1,X1-S*52,Y1+D*13,2,C);
            Flare(X1,Y1,17,C);
        }
        if(Skill) Dial(U+S*105,V,Great?268:106,T,C,16,.96f);
    }
    else if(A==Tide || A==Lyre)
    {
        if(A==Tide)
        {
            for(int32 I=0;I<4;++I)
            {
                const float Phase=FMath::Fmod(T+.25f*I,1.f);
                Opacity=Saved*Strength*Wave(Phase);
                Dial(U,V+60,Phase*(Great?1020:Skill?384:310),T-I*.23f,C,12,.34f+I*.08f);
            }
            Opacity=Saved*Strength;
            if(Great)for(int32 J=0;J<68;++J)
            {
                const float X1=J*24,Y1=655+54*FMath::Sin(T*11+J*.23f);
                Ray(X1,Y1,X1+24,655+54*FMath::Sin(T*11+(J+1)*.23f),8,C);
                Glow(X1,Y1,124,C,.36f);
            }
        }
        else
        {
            const float Start=Great?0:U,Width=Great?1600:S*Range(A,Skill);
            for(int32 J=0;J<5;++J)
            {
                for(int32 I=0;I<52;++I)
                {
                    const float B=T*8+I*.19f+J*.15f;
                    const float Y1=(Great?430:V)+(J-2)*(Great?34:13),H=Great?98:27;
                    Stroke(Start+Width*I/52,Y1+H*FMath::Sin(B),Start+Width*(I+1)/52,Y1+H*FMath::Sin(B+.19f),J%2?C:Ivory,2);
                    if((I+7*J)%18==0) Flare(Start+Width*I/52,Y1+H*FMath::Sin(B),14,C);
                }
            }
            if(Great)for(int32 J=0;J<5;++J)
            {
                const float X1=238+J*282,Y1=305+63*FMath::Sin(T*5+J);
                Dial(X1,Y1,108*Rise,T,C,8);
                Emblem(Lyre,X1,Y1+72,.8f);
            }
        }
    }

    else if(A==Orbit)
    {
        const int32 N=Great?7:Skill?3:1;
        for(int32 J=0;J<N;++J)
        {
            const float B=J*2*PI/N+T*(Great?3:7);
            const float Radius=Rise*(Great?518:145);
            const float X1=Skill?(Great?800:U)+Radius*FMath::Cos(B):U+S*540*Strength;
            const float Y1=Skill?(Great?429:V)+.54f*Radius*FMath::Sin(B):V-60*FMath::Sin(T*PI*2);
            Dial(X1,Y1,Great?102:55,T*4,C,8);
            Emblem(Orbit,X1,Y1,.73f,T*470);
            if(Great) Ray(X1,Y1,800,429,4*FireT,C);
            Flare(X1,Y1,15,C);
        }
        if(Great) Flare(800,429,113*Strength,C);
    }
    else if(A==Frost || A==Hammer)
    {
        if(Great || Skill || A==Hammer)
        {
            const int32 Count=Great?21:Skill?7:3;
            for(int32 J=0;J<Count;++J)
            {
                const float X1=Great?J*80:U+S*(43+J*53);
                const float Q=FMath::SmoothStep(.1f+.015f*J,.39f+.015f*J,T);
                const float Y1=V+85;
                const float H=(Great?176+161*(1+FMath::Cos(J*3.63f)):60+J*15)*Q;
                if(A==Frost) Shard(X1,Y1,(J%2?-39:23)*Q,-H,12+H*.046f);
                else
                {
                    Ray(X1-41,Y1+18,X1,Y1-9,3,C);
                    Ray(X1,Y1-9,X1+38,Y1+18,4,C);
                    Glow(X1,Y1,H*.55f,C,Strength);
                    if(Great && J%4==2) Emblem(Hammer,X1,Y1-H*.35f-130,1,180);
                }
            }
        }
        if(Great && A==Frost)
        {
            Dial(800,314,201*Rise,T*.59f,C,12);
            for(int32 I=0;I<6;++I)
            {
                const float B=I*PI/3+T*.59f;
                const FVector2D D(FMath::Cos(B),FMath::Sin(B)),Root(800,314);
                const auto Tip=Root+D*(196*Rise);
                Ray(800,314,Tip.X,Tip.Y,6,C);
                for(int32 J:{1,2})for(int32 Side:{-1,1})
                {
                    const auto Joint=Root+D*(J*62*Rise);
                    const auto To=Joint+(D+FVector2D(-D.Y,D.X)*Side)*(38*Rise);
                    Ray(Joint.X,Joint.Y,To.X,To.Y,3,C);
                }
            }
            Flare(800,314,63,C);
        }
        if(!Great) Arc(U,V,143,-2.4f+T*1.16f,2.8f*Rise,12,C);
    }
    else if(A==Blood || A==Eclipse)
    {
        if(Great)
        {
            const float R=(A==Blood?158:213)*Rise;
            Glow(800,337,R*2.8f,C,.96f);
            for(int32 I=-70;I<=70;++I)
            {
                const float Q=I/71.f,W=R*FMath::Sqrt(1-Q*Q);
                Box(800-W,337+R*Q,W*2,2*R/141+1,A==Blood?0x860f2c:Dark,.94f);
            }
            Dial(800,337,R+24,T*.67f,C,18);
            Arc(800,337,R,-1.2f+T,4.2f,13,C);
            for(int32 D:{-1,1})
            {
                const float Y1=337+D*220;
                Ray(800,337,800+S*D*835*FireT,Y1,16*Strength,C);
                if(A==Blood) Ray(800,337,800+S*D*835*FireT,674-Y1,10*Strength,C);
                for(int32 J=0;J<16;++J)
                {
                    const float Q=J/16.f;
                    const float X1=800+S*D*835*FireT*Q;
                    const float Y2=337+(Y1-337)*Q;
                    Ray(X1,Y2,X1-D*32*S,Y2-D*(11+Wave(Q)*38),2,C);
                    if(J%3==0) Flare(X1,Y2,12,C);
                }
            }
            Dial(800,337,R*.76f,-T,C,10);
            Emblem(A,800,427,.97f,22);
            Flare(800,337,49*Strength,C);
        }
        else
        {
            const float R=(Skill?220:162)*Unit;
            for(int32 I=0;I<4;++I)
                Arc(U,V,R-I*11,-2.34f+T*1.78f-I*.17f,A==Blood?2.73f*Rise:5.9f*Rise,I==1?2:10-I*2,I==1?Ivory:C);
            if(A==Blood)
                for(int32 I=0;I<12;++I)
                {
                    const float Q=FMath::Fmod(I*.33f+T,1.f);
                    Glow(FMath::Lerp(EndX,U,Q),V-FMath::Sin(Q*PI)*(36+I*10),22,C,1);
                }
        }
    }
    Opacity=Saved;
}
