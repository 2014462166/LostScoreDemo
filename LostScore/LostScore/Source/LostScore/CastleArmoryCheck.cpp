#include "CastleHUD.h"
#if !UE_BUILD_SHIPPING
#include "PaperCharacter.h"
#include "UnrealClient.h"

// -ArmoryCheck never reads or writes a player's camp. Test in an actual boss arena.
void ACastleHUD::CheckArmory()
{
    using namespace Castle;
    if(FPlatformTime::Seconds()<CaptureAt || FScreenshotRequest::IsScreenshotRequested()) return;
    CaptureAt=FPlatformTime::Seconds()+.14;
    auto Snap=[&](FString Kind)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("CastleCheck")/(TEXT("Gear_")+Kind+TEXT(".png")),false,false);
    };
    if(Practice)
    {
        if(ProofStep==0)
        {
            ensureAlways(!Persistent && Run.Gear.Count()==ArmCount && Run.Gear.Equipped==Sun && Fighting);
            Snap(TEXT("Practice"));
            CycleArm();
            ensureAlways(Run.Gear.Equipped==Yew);
            CastMajor();
            ensureAlways(Skill==2 && Swing>0);
            CaptureAt=FPlatformTime::Seconds()+1.6;
            ++ProofStep;
            return;
        }
        ensureAlways(BossHP<Arms[Hammer].Life && Run.MP==60 && MajorCD==0);
        Interact();
        ensureAlways(BossX<0 && BossHP==Arms[Hammer].Life);
        UE_LOG(LogTemp,Display,TEXT("ArmoryCheck finished practice"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(ProofStep==0)
    {
        ensureAlways(Rig && Relics && Run.Gear.Count()==1);
        CastMinor(); CastMajor();
        ensureAlways(Swing==0 && Run.MP==60);
        TitleAge=20;
        for(int32 I=1;I<ArmCount;++I) Run.Gear.Grant(I);
        Arrive(Chapters[0].Last,-250);
        Verify=true;
        for(int32 I=1;I<ArmCount;++I)
        {
            Run.Gear.Equipped=I;
            Checkpoint();
        }
        Verify=false;
        Tab=1;
        Row=Blood;
        Book();
        Equip();
    }
    else if(ProofStep==1) Snap(TEXT("Book"));
    else if(ProofStep==2)
    {
        Book();
        Run.Gear.Owned&=~(1u<<Sun);
        StartGuardian(Sun);
        ensureAlways(Guardian==Sun);
        Run.Gear.Grant(Sun);
        CastTime=0;
        Snap(TEXT("Duel"));
    }
    else if(ProofStep<=62)
    {
        const int32 N=(ProofStep-3)/2,A=N/3+1,Mode=N%3;
        if(ProofStep%2)
        {
            ResetCombat();
            Fighting=true;
            Guardian=Sun;
            BossX=Mode==2?297:Range(A,Mode)>=600?339:Range(A,Mode)>=400?135:Mode==1?-60:-112;
            BossHP=Arms[Sun].Life;
            CastTime=0;
            Struck=false;
            MinorCD=MajorCD=0;
            Run.MP=60; Run.HP=80;
            Row=A;
            Equip();
            BeginStrike(Mode);
            Face=1;
            ensureAlways(Swing>0 && Run.MP==60-Cost(Mode));
            CaptureAt=FPlatformTime::Seconds()+Duration*(Mode==2?.58:.49);
        }
        else
        {
            if(!Hit && Swing>0){ CaptureAt=FPlatformTime::Seconds()+.025; return; }
            ensureAlways(Hit && BossHP<Arms[Sun].Life);
            Snap(FString::Printf(TEXT("%02d_%d"),A,Mode));
        }
    }
    else if(ProofStep==63)
    {
        Fighting=false;
        Arrive(Wing(0,0,13),0);
        ensureAlways(Warden(Wing(1,5,13))==Blood && Warden(Wing(4,2,13))==Eclipse);
        Run.Gear.Equipped=Orbit;
        BossX=590; Guardian=Sun; Fighting=true; BossHP=18; Face=1;
        Skill=0;
        Strike();
        ensureAlways(BossHP==18); // Outside the 540-unit orbit.
        BossX=-365;
        Strike();
        ensureAlways(BossHP==18); // Facing away.
        Face=-1;
        Strike();
        ensureAlways(BossHP==16);
        Fighting=false;
        ResetCombat();
        Run.Gear.Equipped=Frost;
        Skill=1;
        HitPower(116,15,18);
        ensureAlways(Frozen>0);
        Skill=0;
        ensureAlways(HitPower(116,15,18)==9 && Frozen==0);
        Run.Gear.Equipped=Sun;
        Skill=1; HitPower(230,37,40);
        Skill=2;
        ensureAlways(HitPower(230,37,40)==20 && SunBrand==0);
        Run.Gear.Equipped=Eclipse;
        ensureAlways(HitPower(150,23,100)==23 && HitPower(150,26,100)==11);
        Run.Gear.Equipped=Blood;
        Run.HP=15; Run.MP=60; MinorCD=0;
        CastMinor();
        ensureAlways(Run.HP==15 && Run.MP==60 && Swing==0);
        Run.HP=90; Run.MP=11;
        CastMinor();
        ensureAlways(Run.HP==90 && Run.MP==11 && Swing==0);
        Run.MP=60; MinorCD=2;
        CastMinor();
        ensureAlways(Run.HP==90 && Run.MP==60 && Swing==0);
        Run.Gear.Equipped=SteelSword;
        Run.Gear.Owned=1;
        ensureAlways(!Run.Gear.Has(Blood));
        UE_LOG(LogTemp,Display,TEXT("ArmoryCheck finished 30 casts"));
        FPlatformMisc::RequestExit(false);
    }
    ++ProofStep;
}
#endif
