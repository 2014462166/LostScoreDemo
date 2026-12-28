#include "CastleHUD.h"
#include "PaperCharacter.h"
#include "PaperFlipbookComponent.h"
#include "Engine/Texture2D.h"

using namespace Castle;

#if !UE_BUILD_SHIPPING
void ACastleHUD::CycleArm()
{
    if(!Practice || Panel!=EPanel::Play || Swing>0) return;
    Row=(Run.Gear.Equipped+1)%ArmCount;
    Equip();
    Notify(Arms[Run.Gear.Equipped].Name);
}
#endif

void ACastleHUD::Equip()
{
    const int32 A=Run.Gear.At(Row);
    if(A==INDEX_NONE || Swing>0 || Run.Gear.Equipped==A) return;
    if(A && (!Rig || !Relics)) { Notify(TEXT("武器图集未载入")); return; }
    Run.Gear.Equipped=A;
    Notes=Satellites=0;
    Rage=SunBrand=Fire=0;
    Barrier=false;
    Hero->GetSprite()->SetHiddenInGame(A!=0);
    Checkpoint();
}

void ACastleHUD::ResetCombat()
{
    Guardian=Pattern=Volley=Skill=Notes=Satellites=0;
    Swing=FXTime=Impact=SunBrand=Fire=Frozen=Rage=Invulnerable=0;
    Barrier=false;
    Hit=true;
    Hero->GetSprite()->SetHiddenInGame(Run.Gear.Equipped!=0 && Rig && Relics);
}

void ACastleHUD::CombatTime(float Dt)
{
#if !UE_BUILD_SHIPPING
    if(Practice && Swing<=0)
    {
        Run.MP=60; MinorCD=MajorCD=0;
    }
#endif
    for(float* Time:{&MinorCD,&MajorCD,&SunBrand,&Fire,&Frozen,&Rage,&Invulnerable,&FXTime,&Impact})
        *Time=FMath::Max(0.f,*Time-Dt);
}

void ACastleHUD::ApplyCast()
{
    const int32 A=Run.Gear.Equipped;
    FXStart=X();
    FXHeight=Hero->GetActorLocation().Z;
    FXEnd=FXStart+Face*Range(A,Skill);
    if(Skill==1)
    {
        if(A==Tide) Barrier=true;
        if(A==Orbit) Satellites=3;
        if(A==Lyre){ Run.HP=FMath::Min(100,Run.HP+6+Notes*5); Notes=0; }
        if(A==Blood) Rage=6;
        if(A==Eclipse) Invulnerable=1.35f;
    }
    if(Skill==2)
    {
        if(A==Tide) Run.HP=FMath::Min(100,Run.HP+28);
        if(A==Hammer) Barrier=true;
    }
}

int32 ACastleHUD::HitPower(int32 Distance,int32 Life,int32 MaxLife)
{
    Impact=.32f;
    const int32 A=Run.Gear.Equipped;
    if(!Skill) Run.MP=FMath::Min(60,Run.MP+4);
    const int32 Base=Skill==2?11:Skill==1?5:Arms[A].Power;
    switch(A)
    {
        case Sun:
            if(Skill==1) SunBrand=7;
            if(Skill==2 && SunBrand>0){ SunBrand=0; return Base+9; }
            break;
        case Yew:
            if(Skill==2) Frozen=1.25f;
            return Base+(Distance>480?2:0);
        case Spear:
            if(Skill==1) Fire=8;
            if(Skill==2 && Fire>0){ Fire=0; return Base+11; }
            if(!Skill) return (Distance>=215?Base*2:Base)+int32(Fire>0);
            break;
        case Tide:
            if(Skill==2 && Guardian) BossX=FMath::Clamp(BossX+(BossX<X()?-200:200),-510,510);
            break;
        case Frost:
            if(!Skill && Frozen>0){ Frozen=0; return Base+6; }
            if(Skill) Frozen=Skill==1?1.45f:2.25f;
            break;
        case Orbit:
            if(Skill==2){ const int32 N=Satellites; Satellites=0; return Base+4*N; }
            if(!Skill && Satellites){ --Satellites; return Base+3; }
            break;
        case Lyre:
            if(!Skill) Notes=FMath::Min(3,Notes+1);
            if(Skill==2){ const int32 N=Notes; Notes=0; return Base+N*4; }
            break;
        case Blood:
            if(!Skill) Run.HP=FMath::Min(100,Run.HP+3);
            return Base+(Rage>0?3:0)+(Skill==2?(100-Run.HP)/6:0);
        case Eclipse:
            if(Skill==2 && Life*4<=MaxLife) return Life;
            break;
        case Hammer:
            if(Skill==1) Frozen=1.8f;
            return Base+int32(Skill>0)*3;
        default: break;
    }
    return Base;
}

void ACastleHUD::StartGuardian(int32 Id)
{
    if(Fighting || !Id || Run.Gear.Has(Id) || Warden(Run.Room)!=Id || Id==Lyre) return;
    Guardian=Id;
    BossHP=Arms[Id].Life;
    BossX=X()>0?-312:312;
    TargetX=FMath::RoundToInt(X());
    Fighting=true;
    Volley=0;
    Pattern=Id%4;
    CastTime=0;
    Struck=false;
    NoticeTime=0;
    Hurt=.65f;
}

void ACastleHUD::WinGuardian()
{
#if !UE_BUILD_SHIPPING
    if(Practice){ BossHP=Arms[Guardian].Life; return; }
#endif
    const int32 Prize=Guardian;
    Fighting=false;
    Guardian=0;
    Frozen=Fire=SunBrand=0;
    if(!Run.Gear.Grant(Prize)) return;
    Run.MP=60;
    Pulse=.62f;
    if(Prize==Sun) Notify(TEXT("日冕圣杖  ·  获得踏光，可在空中再跳一次"));
    else if(Prize==Yew) Notify(TEXT("风祷羽弓  ·  获得穿风，可向前疾行"));
    else Notify(FString(TEXT("获得武器  ·  "))+Arms[Prize].Name);
    NoticeTime=4;
    Checkpoint();
}

float ACastleHUD::Warning() const
{
    return (Rare(Guardian)?.85f:1.22f)-(BossHP*2<Arms[Guardian].Life?.18f:0.f);
}

// Preview and collision use the same horizontal intervals.
bool ACastleHUD::Threat(float Position) const
{
    const float Gap=FMath::Abs(Position-TargetX);
    switch(Pattern)
    {
        case 0: return Gap<=110 || (Rare(Guardian) && FMath::Abs(Position+TargetX)<=110);
        case 1: return FMath::Abs(Position-BossX)<=310;
        case 2: return true; // jump the low sweep
        default: return Gap<=86 || FMath::Abs(Gap-325)<=76;
    }
}

void ACastleHUD::GuardianTick(float Dt)
{
#if !UE_BUILD_SHIPPING
    if(Practice) return;
#endif
    CastTime+=Dt;
    const float Wind=Warning();
    if(!Struck && CastTime>=Wind)
    {
        Struck=true;
        const float Height=Hero->GetActorLocation().Z-Ground(Run.Room,X());
        if(Threat(X()) && (Pattern!=2 || Height<164)) Damage();
        if(!Fighting) return;
    }
    if(CastTime<Wind+(Rare(Guardian)?.65f:1.17f)) return;
    ++Volley;
    // Each guardian has an opening and a second phase, with tighter alternating casts on side paths.
    constexpr int32 Rotations[][4]={{},{1,0,1,2},{2,0,3,0},{3,1,2,1},{0,2,0,3},{1,3,0,2},
        {2,1,3,2},{},{0,1,3,2},{1,3,2,0},{2,3,1,0}};
    const bool Enraged=BossHP*2<=Arms[Guardian].Life;
    Pattern=Rotations[Guardian][Volley%(Enraged?4:2)];
    if(Rare(Guardian) || (Enraged && Volley%2==0)) BossX=-BossX;
    TargetX=FMath::RoundToInt(X());
    CastTime=0;
    Struck=false;
}
