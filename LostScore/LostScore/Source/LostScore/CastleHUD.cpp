#include "CastleHUD.h"
#include "PaperCharacter.h"
#include "PaperFlipbookComponent.h"
#include "PaperFlipbook.h"
#include "Components/InputComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/Texture2D.h"
#include "PaperSpriteActor.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

using namespace Castle;

ALostScoreMode::ALostScoreMode()
{
    HUDClass=ACastleHUD::StaticClass();
    DefaultPawnClass=nullptr; // White Tower uses its placed, auto-possessed PaperCharacter.
}

ACastleHUD::ACastleHUD()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    static ConstructorHelpers::FObjectFinder<UTexture2D> Head(TEXT("/Game/LostScore/Characters/Phoebe/Idle/T_Phoebe_Idle"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> Sword(TEXT("/Game/LostScore/Art/Interface/T_Phoebe_Slash"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> Bits(TEXT("/Game/LostScore/Art/Interface/T_CastleBits"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> Body(TEXT("/Game/LostScore/Art/Interface/T_ArmoryRig.T_ArmoryRig"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> Weapons(TEXT("/Game/LostScore/Art/Interface/T_Reliquary.T_Reliquary"));
    Rig=Body.Object;
    Relics=Weapons.Object;
    Portrait=Head.Object; Slash=Sword.Object; Icons=Bits.Object;
}

void ACastleHUD::BeginPlay()
{
    Super::BeginPlay();
    if (!PlayerOwner) return;
    Hero=Cast<APaperCharacter>(PlayerOwner->GetPawn());
    Camera=PlayerOwner->GetViewTarget();
    if (!Hero || !Camera || Hero==Camera)
    {
        UE_LOG(LogTemp,Warning,TEXT("Castle: missing White Tower pawn or side camera"));
        Hero=nullptr;
        return;
    }
    const FString CurrentMap=UGameplayStatics::GetCurrentLevelName(this,true);
    for(int32 C=0;C<UE_ARRAY_COUNT(Chapters);++C)
        if(CurrentMap==Chapters[C].Map) Chapter=C;
    Persistent=FParse::Param(FCommandLine::Get(),TEXT("CastleJourney")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("ArmoryPractice")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("CastleCheck")) && !FParse::Param(FCommandLine::Get(),TEXT("ArmoryCheck")) && !GetWorld()->IsPlayInEditor();
    auto* Session=Cast<UCastleSession>(GetGameInstance());
    if(Session && Session->Traveling && Rooms[Session->Journey.Room].Chapter==Chapter)
    {
        Run=Session->Journey;
        Session->Traveling=false;
    }
    else
    {
        Run.Room=Run.Home=Chapters[Chapter].First;
        Run.Spawn=-550;
        if(Persistent && Chapter==0 && ResumeCamp()) return;
    }
    TArray<AActor*> PaintedSkies;
    UGameplayStatics::GetAllActorsWithTag(this,FName(TEXT("Skyline")),PaintedSkies);
    if(PaintedSkies.Num()) Skyline=Cast<APaperSpriteActor>(PaintedSkies[0]);
    if(Chapter>=6) Sovereign=LoadObject<UTexture2D>(nullptr,TEXT("/Game/LostScore/Art/Chapters/T_Sovereign.T_Sovereign"));
    BuildRoom();
    Arrive(Run.Room,Run.Spawn);
    FollowCamera();
    EnableInput(PlayerOwner);
    if(Persistent && Chapter==7) Checkpoint();
    auto Key=[this](FKey K,void (ACastleHUD::*Handler)())
    {
        auto& Binding=InputComponent->BindKey(K,IE_Pressed,this,Handler);
        Binding.bExecuteWhenPaused=true;
        Binding.bConsumeInput=false;
    };
    Key(EKeys::SpaceBar,&ACastleHUD::AirStep);
    Key(EKeys::LeftShift,&ACastleHUD::WindStep);
    Key(EKeys::J,&ACastleHUD::Attack);
    Key(EKeys::Q,&ACastleHUD::CastMajor);
    Key(EKeys::E,&ACastleHUD::CastMinor);
    Key(EKeys::R,&ACastleHUD::Heal);
    Key(EKeys::F,&ACastleHUD::Interact);
    Key(EKeys::B,&ACastleHUD::Book);
    Key(EKeys::M,&ACastleHUD::Atlas);
    Key(EKeys::Left,&ACastleHUD::LeftTab); Key(EKeys::A,&ACastleHUD::LeftTab);
    Key(EKeys::Right,&ACastleHUD::RightTab); Key(EKeys::D,&ACastleHUD::RightTab);
    Key(EKeys::Up,&ACastleHUD::Previous); Key(EKeys::W,&ACastleHUD::Previous);
    Key(EKeys::Down,&ACastleHUD::Next); Key(EKeys::S,&ACastleHUD::Next);
#if !UE_BUILD_SHIPPING
    Practice=FParse::Param(FCommandLine::Get(),TEXT("ArmoryPractice"));
    if(Practice)
    {
        Key(EKeys::Tab,&ACastleHUD::CycleArm);
        Arrive(Chapters[0].Last,-243);
        Run.Gear.Owned=(1u<<ArmCount)-1;
        Run.Gear.Equipped=Sun;
        Hero->GetSprite()->SetHiddenInGame(true);
        TitleAge=20;
        Fighting=true;
        BossHP=Arms[Hammer].Life; Guardian=Hammer; BossX=245;
        Notify(TEXT("试武场  ·  日冕圣杖"));
    }
    CheckGear=FParse::Param(FCommandLine::Get(),TEXT("ArmoryCheck"));
    Verify=FParse::Param(FCommandLine::Get(),TEXT("CastleCheck"));
    CaptureAt=FPlatformTime::Seconds()+1.5;
#endif
    UE_LOG(LogTemp,Display,TEXT("Castle: active %s in %s"),*Hero->GetName(),*CurrentMap);
}

float ACastleHUD::X() const { return Hero->GetActorLocation().X-Origin(); }
void ACastleHUD::Notify(const FString& Text) { Message=Text; NoticeTime=2.2f; }
void ACastleHUD::Book() { ShowPanel(EPanel::Bag); }
void ACastleHUD::Atlas() { ShowPanel(EPanel::Map); }
void ACastleHUD::ShowPanel(EPanel NextPanel)
{
    if(LiftEdge!=INDEX_NONE || (Panel==EPanel::Story && NextPanel!=EPanel::Story)) return;
    if(Panel==EPanel::Puzzle && NextPanel!=EPanel::Puzzle) NextPanel=EPanel::Puzzle;
    const EPanel Wanted=Panel==NextPanel ? EPanel::Play : NextPanel;
    if (Wanted!=EPanel::Play && Panel==EPanel::Play && !PlayerOwner->SetPause(true)) return;
    if (Wanted==EPanel::Play && !PlayerOwner->SetPause(false)) return;
    RecordTime(true);
    Panel=Wanted;
    if(Panel==EPanel::Map) MapFocus=MapCol(Run.Room);

}
int32 ACastleHUD::Entries() const
{
    if (Tab==3) return Run.RelicCount();
    if (Tab==0) return int32(Run.Plumes()>0)+int32(Run.Thread>0)+int32(Run.Medal>0)+Run.SongCount()+Run.Evidence();
    return Tab==1 ? Run.Gear.Count() : 1+int32(Run.Looted[11])+int32(Run.Gear.Has(Sun))+int32(Run.Gear.Has(Yew));
}
void ACastleHUD::LeftTab(){ if(Panel==EPanel::Map){ PanMap(-1); return; } if(Panel==EPanel::Puzzle){ MoveCursor(-1,0); return; } if(Panel==EPanel::Bag){ Tab=(Tab+3)%4; Row=0; } }
void ACastleHUD::RightTab(){ if(Panel==EPanel::Map){ PanMap(1); return; } if(Panel==EPanel::Puzzle){ MoveCursor(1,0); return; } if(Panel==EPanel::Bag){ Tab=(Tab+1)%4; Row=0; } }
void ACastleHUD::Previous(){ if(Panel==EPanel::Play){ Vertical(-1); return; } if(Panel==EPanel::Puzzle){ MoveCursor(0,-1); return; } if(Panel==EPanel::Bag && Entries()) Row=(Row+Entries()-1)%Entries(); }
void ACastleHUD::Next(){ if(Panel==EPanel::Play){ Vertical(1); return; } if(Panel==EPanel::Puzzle){ MoveCursor(0,1); return; } if(Panel==EPanel::Bag && Entries()) Row=(Row+1)%Entries(); }

bool ACastleHUD::CloseTo(int32 PointX,float Radius) const
{
    return FMath::Abs(X()-PointX)<Radius &&
        FMath::Abs(Hero->GetActorLocation().Z-Ground(Run.Room,PointX)-92)<65;
}
bool ACastleHUD::NearCache() const
{
    return !Run.Looted[Run.Room] && FMath::Abs(X()-Rooms[Run.Room].Cache)<82 &&
        FMath::Abs(Hero->GetActorLocation().Z-CacheHeight(Run.Room)-92)<42;
}
int32 ACastleHUD::NearExit() const
{
    for(int32 I=0; I<Edges; ++I)
    {
        const auto& L=Links[I];
        if(!L.Touches(Run.Room) || Corridor(L)) continue;
        const bool Locked=L.A==Run.Room && L.Kind==EDoor::Seal;
        if((Locked || Run.CanEnter(I)) && CloseTo(L.At(Run.Room))) return I;
    }
    return INDEX_NONE;
}
void ACastleHUD::UseExit(int32 I)
{
    const FPassage& L=Links[I];
    if(!Run.CanEnter(I))
    {
        if(L.Kind==EDoor::Seal)
            for(int32 D=0;D<=District(L.A);++D)
                if(!Run.Solved[Wing(Chapter,D,6)])
                {
                    Notify(FString(Tales[Chapter][D].Name)+TEXT("  ·  圣龛尚未点亮"));
                    break;
                }
        return;
    }
    if(!EnterPassage(I)) return;
    const int32 Dest=L.Other(Run.Room);
    const int32 Door=L.At(Dest);
    if(Shaft(L))
    {
        LiftEdge=I;
        LiftTime=0;
        LiftStart=Hero->GetActorLocation();
        LiftEnd=FVector(Center(Dest)+Door,0,Ground(Dest,Door)+93);
        Hero->GetCharacterMovement()->StopMovementImmediately();
        Hero->GetCharacterMovement()->DisableMovement();
        Hero->SetActorEnableCollision(false);
        return;
    }
    Run.Unlocked[I]=Run.Traversed[I]=true;
    Arrive(Dest,Door==0 ? -106 : Door-FMath::Sign(Door)*103);
    if(L.Kind==EDoor::Sluice && !LoadingChapter) Checkpoint();
}
void ACastleHUD::Arrive(int32 Room,int32 Spawn)
{
    if(LoadingChapter) return;
    RecordTime(false);
    if(Rooms[Room].Chapter!=Chapter)
    {
        if(auto* Session=Cast<UCastleSession>(GetGameInstance()))
        {
            LoadingChapter=true;
            Session->Journey=Run;
            Session->Journey.Room=Room;
            Session->Journey.Spawn=Spawn;
            if(Rooms[Run.Home].Chapter!=Rooms[Room].Chapter)
                Session->Journey.Home=Chapters[Rooms[Room].Chapter].First;
            Session->Traveling=true;
            const FString Path=FString(TEXT("/Game/LostScore/Maps/"))+Chapters[Rooms[Room].Chapter].Map;
            UGameplayStatics::OpenLevel(this,FName(*Path));
        }
        return;
    }
    ResetCombat();
    Fighting=false;
    BossHP=18; CastTime=0; BossX=300; Warned=false;
    FieldRoom=INDEX_NONE;
    Run.Room=Room;
    RecordTime(false);
    Run.Visited[Room]=true;
    BeastHP=Run.Slain[Room]?0:3;
    Swing=HitFlash=Cycle=0;
    Hero->GetSprite()->SetHiddenInGame(Run.Gear.Equipped!=0 && Rig && Relics);

    Hero->GetCharacterMovement()->StopMovementImmediately();
    Hero->SetActorLocation(FVector(Origin()+Spawn,0,Ground(Room,Spawn)+93),false,nullptr,ETeleportType::TeleportPhysics);
    Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Hurt=.65f;
    FollowCamera();
}
void ACastleHUD::Interact()
{
    RecordTime(true);
#if !UE_BUILD_SHIPPING
    if(Practice && Panel==EPanel::Play && Swing<=0)
    {
        Run.Rest();
        MinorCD=MajorCD=0;
        BossX=BossX>0?-325:325;
        BossHP=Arms[Guardian].Life;
        return;
    }
#endif
    if(Panel==EPanel::Story){ Advance(); return; }
    if(Panel==EPanel::Bag && Tab==1){ Equip(); return; }
    if(Panel==EPanel::Puzzle){ Choose(); return; }
    if (LiftEdge!=INDEX_NONE || LoadingChapter || Panel!=EPanel::Play || Swing>0 || Hero->GetCharacterMovement()->IsFalling()) return;
    const auto& R=Rooms[Run.Room];
    if(Fighting) return;
    const int32 Enemy=Warden(Run.Room);
    if(Enemy && Enemy!=Lyre && !Run.Gear.Has(Enemy) && CloseTo(0,135) &&
       (Rare(Enemy)?Run.Looted[Run.Room]:Run.Complete(Chapter)))
    {
        StartGuardian(Enemy);
        return;
    }
    if (CloseTo(R.Fire))
    {
        Run.Home=Run.Room;
        Run.Rest();
        Pulse=.7f;
        Checkpoint();
        Notify(Run.Room==8 ? (Run.Looted[5]?TEXT("抵达林缘 · 带回了《故乡》"):TEXT("抵达林缘 · 可以回村探索")) : TEXT("篝火已点亮  ·  生命、魔力与治愈次数已恢复"));
        return;
    }
    if(!Run.Solved[Run.Room] && CloseTo(MemorySpot(Run.Room),85)){ StartPuzzle(); return; }
    if (UseField() || UseTrial()) return;
    if (NearCache())
    {
        if(Trial(Run.Room)==ETrial::Ascent)
        {
            if(Run.Lamps[Run.Room]!=7){ Notify(TEXT("先落在三座下层悬梁上，点亮梁灯")); return; }
            FinishSite();
            return;
        }
        if(R.Find==EFind::Score){ StartPuzzle(); return; }
        if(!Run.Collect()){ Notify(TEXT("治愈次数已满，露滴留在原处")); return; }
        Checkpoint();
        switch(R.Find)
        {
        case EFind::Relic: Notify(FString(TEXT("支路遗物  ·  "))+R.Name); break;
        case EFind::Thread: Notify(TEXT("获得  ·  金丝线 × 1")); break;
        case EFind::Dew: Notify(TEXT("拾取白露  ·  治愈次数 +1")); break;
        case EFind::Medal: Notify(TEXT("获得  ·  旧钟铜片 × 1")); break;
        case EFind::Score: Notify(FString::Printf(TEXT("乐章《%s》"),Chapters[Chapter].Song)); break;
        case EFind::Ward: Notify(TEXT("学会静水守护  ·  受击消耗魔力减伤")); break;
        default: break;
        }
        return;
    }
    const int32 Door=NearExit();
    if(Door!=INDEX_NONE) UseExit(Door);
}
void ACastleHUD::Heal()
{
    if(LiftEdge!=INDEX_NONE || Panel!=EPanel::Play || Swing>0) return;
    if(!Run.Heal()){ Notify(Run.HP==100?TEXT("生命已满"):TEXT("治愈次数已用尽")); return; }
    Pulse=.65f;
    Notify(TEXT("治愈  ·  生命恢复"));
}
void ACastleHUD::Attack(){ BeginStrike(0); }
void ACastleHUD::CastMinor(){ BeginStrike(1); }
void ACastleHUD::CastMajor(){ BeginStrike(2); }
void ACastleHUD::BeginStrike(int32 Mode)
{
    if(!Hero || LoadingChapter || LiftEdge!=INDEX_NONE || Panel!=EPanel::Play || Swing>0) return;
    const int32 A=Run.Gear.Equipped;
    if(Mode && !A) return;
    if((Mode==1 && MinorCD>0) || (Mode==2 && MajorCD>0)) return;
    if(Run.MP<Cost(Mode)){ Notify(TEXT("魔力不足")); return; }
    if(A==Blood && Mode==1 && Run.HP<=15){ Notify(TEXT("生命不足以缔结血契")); return; }
    RecordTime(true);
    Skill=Mode;
    Run.MP-=Cost(Mode);
    if(Mode==1) MinorCD=4;
    if(Mode==2) MajorCD=13;
    if(A==Blood && Mode==1) Run.HP-=15;
    Face=Hero->GetActorForwardVector().X<0?-1:1;
    if(PlayerOwner->IsInputKeyDown(EKeys::D)) Face=1;
    if(PlayerOwner->IsInputKeyDown(EKeys::A)) Face=-1;
    const auto* Clip=Hero->GetSprite()->GetFlipbook();
    Chibi=Clip && Clip->GetPathName().Contains(TEXT("/Knight/"));
    Duration=Mode==2?1.38f:Mode==1?.68f:Arms[A].Speed;
    Swing=Duration;
    FXLength=Duration;
    FXTime=Duration;
    FXStart=X();
    FXHeight=Hero->GetActorLocation().Z;
    FXEnd=FXStart+Face*Range(A,Mode);
    Hit=false;
    if((!A && !Chibi && Slash) || (A && Rig && Relics)) Hero->GetSprite()->SetHiddenInGame(true);
}
void ACastleHUD::Strike()
{
    Hit=true;
    const auto& R=Rooms[Run.Room];
    const int32 A=Run.Gear.Equipped;
    ApplyCast();
    CutSigil();
    auto InBlade=[&](int32 P)
    {
        const float Forward=(P-X())*Face;
        const float Reach=Range(A,Skill);
        if(!A) return Forward>=-12 && Forward<=159 && CloseTo(P,160);
        const float DZ=FMath::Abs(Hero->GetActorLocation().Z-Ground(Run.Room,P)-92);
        return (Forward>=-12 || Radial(A,Skill)) && FMath::Abs(Forward)<=Reach &&
            (DZ<145 || Skill==2 || Reach>450);
    };
    for(int32 I=0;I<Edges;++I)
    {
        if(Links[I].A==Run.Room && Links[I].Kind==EDoor::Cracked && !Run.Unlocked[I] && InBlade(Links[I].X))
        {
            Run.Unlocked[I]=true;
            Checkpoint();
            Notify(TEXT("裂纹后传来了风声"));
        }
    }
    if(Fighting && InBlade(BossX))
    {
        if(!Guardian && Frozen<=0 && CastTime<1.22f){ Notify(TEXT("魔冠在抵挡剑锋，弓落下时光芒才会熄灭")); return; }
        HitFlash=.17f;
        ImpactX=FXEnd=BossX;
        BossHP-=HitPower(FMath::RoundToInt(FMath::Abs(X()-BossX)),BossHP,Arms[Guardian?Guardian:Lyre].Life);
        if(BossHP<=0)
        {
            if(Guardian) WinGuardian();
            else FinishDuel();
        }
        return;
    }
    if(BeastHP<=0 || R.Beast==None || !InBlade(BeastPosition(Run.Room))) return;
    if(WatchGuard())
    {
        Notify(TEXT("藤甲合拢  ·  趁它收招时反击"));
        return;
    }
    HitFlash=.17f;
    ImpactX=FXEnd=BeastPosition(Run.Room);
    BeastHP=FMath::Max(0,BeastHP-HitPower(FMath::RoundToInt(FMath::Abs(X()-ImpactX)),BeastHP,3));
    if(BeastHP==0)
    {
        if(Trial(Run.Room)==ETrial::Watch && ++Run.Waves[Run.Room]<3)
        {
            BeastHP=3;
            Cycle=HitFlash=SunBrand=Fire=Frozen=0;
            Checkpoint();
            return;
        }
        Run.Slain[Run.Room]=true;
        ++Run.Thread;
        Run.MP=FMath::Min(60,Run.MP+10);
        if(Trial(Run.Room)==ETrial::Watch){ FinishSite(); return; }
        Notify(TEXT("荆棘兽消散  ·  金丝线 × 1"));
        Checkpoint();
    }
}
void ACastleHUD::Damage()
{
    if(Hurt>0 || Invulnerable>0) return;
    if(Barrier){ Barrier=false; Hurt=.7f; Pulse=.3f; return; }
    const bool Ward=Run.Looted[11] && Run.MP>=15;
    const int32 Taken=Rare(Guardian)?32:20;
    Run.HP-=Ward ? Taken/2 : Taken;
    if(Ward) Run.MP-=15;
    Hurt=.85f;
    if(Run.HP<=0)
    {
        Run.Rest();
        Arrive(Run.Home,Rooms[Run.Home].Fire);
        Notify(TEXT("在上一次休息的篝火旁苏醒"));
    }
}
void ACastleHUD::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Hero || LoadingChapter || Panel!=EPanel::Play) return;
    Clock+=Dt;
    CombatTime(Dt);
    RecordTime(Hero->GetVelocity().SizeSquared()>1 || Swing>0 || LiftEdge!=INDEX_NONE);
    SceneBlend=FMath::Min(1.f,SceneBlend+Dt*2.6f);
    TitleAge+=Dt;
    if(LiftEdge!=INDEX_NONE){ Ride(Dt); return; }
    FollowCamera();
    const float Feet=Hero->GetActorLocation().Z-90;
    for(UBoxComponent* Support : BeamsInRoom)
    {
        const float Top=Support->GetComponentLocation().Z+6;
        const auto Mode=Feet>=Top-1 && Hero->GetVelocity().Z<=0 ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision;
        if(Support->GetCollisionEnabled()!=Mode) Support->SetCollisionEnabled(Mode);
    }
    Hurt=FMath::Max(0.f,Hurt-Dt);
    HitFlash=FMath::Max(0.f,HitFlash-Dt);
    Pulse=FMath::Max(0.f,Pulse-Dt);
    NoticeTime=FMath::Max(0.f,NoticeTime-Dt);
    if(Swing>0)
    {
        Swing=FMath::Max(0.f,Swing-Dt);
        if(!Hit && Swing<=Duration*(Skill==2?.53f:.62f)) Strike();
        if(Swing<=0) Hero->GetSprite()->SetHiddenInGame(Run.Gear.Equipped!=0 && Rig && Relics);
    }
    if(Panel!=EPanel::Play) return;
    CrownTick(Dt);
    StepField(Dt);
    if(Trial(Run.Room)==ETrial::Ascent && !Run.Looted[Run.Room])
    {
        for(int32 I=0;I<3;++I)
        {
            const auto B=Flight(Run.Room,I);
            if(FMath::Abs(X()-B.X)<73 && FMath::Abs(Feet-BaseZ(Run.Room)-B.Top)<6 &&
               !Hero->GetCharacterMovement()->IsFalling() && !(Run.Lamps[Run.Room]&(1<<I)))
            {
                Run.Lamps[Run.Room]|=1<<I;
                Pulse=.28f;
                Checkpoint();
            }
        }
    }
    const int32 Beast=BeastPosition(Run.Room);
    if(BeastHP>0 && Trial(Run.Room)==ETrial::Watch)
    {
        if(Frozen<=0) StepWatch(Dt);
    }
    else if(BeastHP>0 && Beast!=None && Frozen<=0)
    {
        if(CloseTo(Beast,241)) Cycle=FMath::Fmod(Cycle+Dt,1.94f);
        else Cycle=0;
        if(Cycle>=.75f && Cycle<=1.02f && CloseTo(Beast,175)) Damage();
    }
    if(Hero->GetActorLocation().Z < BaseZ(Run.Room)-390)
    {
        Run.Rest();
        Arrive(Run.Home,Rooms[Run.Home].Fire);
    }
}

void ACastleHUD::Vertical(int32 Step)
{
    if(!Hero || LiftEdge!=INDEX_NONE || LoadingChapter || Swing>0 || Fighting ||
        Hero->GetCharacterMovement()->IsFalling()) return;
    const int32 I=NearExit();
    if(I==INDEX_NONE || !Shaft(Links[I])) return;
    const int32 Dest=Links[I].Other(Run.Room);
    if((Rooms[Dest].Row-Rooms[Run.Room].Row)*Step>0) UseExit(I);
}

void ACastleHUD::Ride(float Dt)
{
    LiftTime=FMath::Min(1.f,LiftTime+Dt/.82f);
    const float T=FMath::SmoothStep(0.f,1.f,LiftTime);
    // Move in front of the terrace facing while passing through its floor.
    FVector Cab=FMath::Lerp(LiftStart,LiftEnd,double(T));
    Cab.Y=210;
    Hero->SetActorLocation(Cab,false,nullptr,ETeleportType::TeleportPhysics);
    FollowCamera();
    if(LiftTime<1.f) return;
    const int32 I=LiftEdge;
    LiftEdge=INDEX_NONE;
    const auto& L=Links[I];
    const int32 Dest=L.Other(Run.Room);
    const bool NewPath=!Run.Unlocked[I];
    Run.Unlocked[I]=Run.Traversed[I]=true;
    Hero->SetActorLocation(LiftEnd,false,nullptr,ETeleportType::TeleportPhysics);
    Hero->SetActorEnableCollision(true);
    Arrive(Dest,L.At(Dest));
    if(NewPath && L.Kind==EDoor::Ladder) Notify(TEXT("已放下回程梯"));
    Checkpoint();
}


void ACastleHUD::RecordTime(bool Input)
{
    const double Now=FPlatformTime::Seconds();
    if(TimedRoom!=INDEX_NONE && (Panel==EPanel::Play || Panel==EPanel::Story || Panel==EPanel::Puzzle))
    {
        const float Delta=float(FMath::Max(0.,FMath::Min(Now,LastAction+20.)-LastSample));
        Run.Seconds[Rooms[TimedRoom].Chapter]+=Delta;
        if(!Run.Solved[TimedRoom]) Run.ActiveSeconds[TimedRoom]+=Delta;
    }
    if(TimedRoom!=Run.Room)
    {
        if(TimedRoom!=INDEX_NONE && !Run.Solved[TimedRoom]) ReportTime();
        TimedRoom=Run.Room;
        LastAction=Now;
    }
    if(Input) LastAction=Now;
    LastSample=Now;
}

void ACastleHUD::ReportTime()
{
    if(TimedRoom==INDEX_NONE) return;
    const int32 Id=TimedRoom;
    const bool Key=Keystone(Id) || Id==45 || Id==49;
    UE_LOG(LogTemp,Display,TEXT("CastleNode chapter=%d room=%d active=%.1f min=%d max=%d clear=%d route=%s name=%s"),
        Rooms[Id].Chapter,Id,Run.ActiveSeconds[Id],Key?300:120,Key?480:180,int32(Run.Solved[Id]),
        Id<CoreRooms?TEXT("core"):SiteOf(Id)>=7?TEXT("branch"):SiteOf(Id)==0?TEXT("camp"):TEXT("main"),
        Rooms[Id].Name);
}

void ACastleHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if(TimedRoom!=INDEX_NONE && !LoadingChapter)
    {
        RecordTime(false);
        if(!Run.Solved[TimedRoom]) ReportTime();
    }
    Super::EndPlay(Reason);
}
