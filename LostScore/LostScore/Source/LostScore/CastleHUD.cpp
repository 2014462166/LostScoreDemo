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
        !FParse::Param(FCommandLine::Get(),TEXT("CastleCheck")) && !GetWorld()->IsPlayInEditor();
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
    Key(EKeys::J,&ACastleHUD::Attack);
    Key(EKeys::Q,&ACastleHUD::Heal);
    Key(EKeys::E,&ACastleHUD::Interact);
    Key(EKeys::B,&ACastleHUD::Book);
    Key(EKeys::M,&ACastleHUD::Atlas);
    Key(EKeys::Left,&ACastleHUD::LeftTab); Key(EKeys::A,&ACastleHUD::LeftTab);
    Key(EKeys::Right,&ACastleHUD::RightTab); Key(EKeys::D,&ACastleHUD::RightTab);
    Key(EKeys::Up,&ACastleHUD::Previous); Key(EKeys::W,&ACastleHUD::Previous);
    Key(EKeys::Down,&ACastleHUD::Next); Key(EKeys::S,&ACastleHUD::Next);
#if !UE_BUILD_SHIPPING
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
    if(Panel==EPanel::Story && NextPanel!=EPanel::Story) return;
    if(Panel==EPanel::Puzzle && NextPanel!=EPanel::Puzzle) NextPanel=EPanel::Puzzle;
    const EPanel Wanted=Panel==NextPanel ? EPanel::Play : NextPanel;
    if (Wanted!=EPanel::Play && Panel==EPanel::Play && !PlayerOwner->SetPause(true)) return;
    if (Wanted==EPanel::Play && !PlayerOwner->SetPause(false)) return;
    if(Panel==EPanel::Puzzle || Panel==EPanel::Story)
        Run.Seconds[Chapter]+=float(FPlatformTime::Seconds()-PausedAt);
    Panel=Wanted;
    if(Panel==EPanel::Puzzle || Panel==EPanel::Story) PausedAt=FPlatformTime::Seconds();
}
int32 ACastleHUD::Entries() const
{
    if (Tab==0) return int32(Run.Thread>0)+int32(Run.Medal>0)+Run.SongCount()+Run.Evidence();
    return Tab==1 ? 1 : 1+int32(Run.Looted[11]);
}
void ACastleHUD::LeftTab(){ if(Panel==EPanel::Puzzle){ MoveCursor(-1,0); return; } if(Panel==EPanel::Bag){ Tab=(Tab+2)%3; Row=0; } }
void ACastleHUD::RightTab(){ if(Panel==EPanel::Puzzle){ MoveCursor(1,0); return; } if(Panel==EPanel::Bag){ Tab=(Tab+1)%3; Row=0; } }
void ACastleHUD::Previous(){ if(Panel==EPanel::Puzzle){ MoveCursor(0,-1); return; } if(Panel==EPanel::Bag && Entries()) Row=(Row+Entries()-1)%Entries(); }
void ACastleHUD::Next(){ if(Panel==EPanel::Puzzle){ MoveCursor(0,1); return; } if(Panel==EPanel::Bag && Entries()) Row=(Row+1)%Entries(); }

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
        if(!Corridor(Links[I]) && Run.CanEnter(I) && CloseTo(Links[I].At(Run.Room))) return I;
    return INDEX_NONE;
}
void ACastleHUD::UseExit(int32 I)
{
    if(!Run.CanEnter(I) || !EnterPassage(I)) return;
    Run.Unlocked[I]=Run.Traversed[I]=true;
    const int32 Dest=Links[I].Other(Run.Room);
    const int32 Door=Links[I].At(Dest);
    Arrive(Dest,Door==0 ? -106 : Door-FMath::Sign(Door)*103);
}
void ACastleHUD::Arrive(int32 Room,int32 Spawn)
{
    if(LoadingChapter) return;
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
    Fighting=false;
    BossHP=18; CastTime=0; BossX=300; Warned=false;
    Run.Room=Room;
    Run.Visited[Room]=true;
    BeastHP=Run.Slain[Room]?0:3;
    Swing=HitFlash=Cycle=0;
    Hero->GetSprite()->SetHiddenInGame(false);

    Hero->GetCharacterMovement()->StopMovementImmediately();
    Hero->SetActorLocation(FVector(Origin()+Spawn,0,Ground(Room,Spawn)+93),false,nullptr,ETeleportType::TeleportPhysics);
    Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Hurt=.65f;
    FollowCamera();
}
void ACastleHUD::Interact()
{
    if(Panel==EPanel::Story){ Advance(); return; }
    if(Panel==EPanel::Puzzle){ Choose(); return; }
    if (LoadingChapter || Panel!=EPanel::Play || Swing>0 || Hero->GetCharacterMovement()->IsFalling()) return;
    const auto& R=Rooms[Run.Room];
    if (CloseTo(R.Fire))
    {
        Run.Home=Run.Room;
        Run.Rest();
        Pulse=.7f;
        Checkpoint();
        Notify(Run.Room==8 ? (Run.Looted[5]?TEXT("抵达林缘 · 带回了《故乡》"):TEXT("抵达林缘 · 可以回村探索")) : TEXT("篝火已点亮  ·  生命、魔力与治愈次数已恢复"));
        return;
    }
    if (UseTrial()) return;
    if (NearCache())
    {
        if(R.Find==EFind::Score){ StartPuzzle(); return; }
        if(!Run.Collect()){ Notify(TEXT("治愈次数已满，露滴留在原处")); return; }
        Checkpoint();
        switch(R.Find)
        {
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
    if(Panel!=EPanel::Play || Swing>0) return;
    if(!Run.Heal()){ Notify(Run.HP==100?TEXT("生命已满"):TEXT("治愈次数已用尽")); return; }
    Pulse=.65f;
    Notify(TEXT("治愈  ·  生命恢复"));
}
void ACastleHUD::Attack()
{
    if(Panel!=EPanel::Play || Swing>0) return;
    Face=Hero->GetActorForwardVector().X<0?-1:1;
    if(PlayerOwner->IsInputKeyDown(EKeys::D)) Face=1;
    if(PlayerOwner->IsInputKeyDown(EKeys::A)) Face=-1;
    const auto* Clip=Hero->GetSprite()->GetFlipbook();
    Chibi=Clip && Clip->GetPathName().Contains(TEXT("/Knight/"));
    Swing=.34f;
    Hit=false;
    if(!Chibi && Slash) Hero->GetSprite()->SetHiddenInGame(true);
}
void ACastleHUD::Strike()
{
    Hit=true;
    const auto& R=Rooms[Run.Room];
    auto InBlade=[&](int32 P)
    {
        const float Forward=(P-X())*Face;
        return Forward>=-12 && Forward<=159 && CloseTo(P,160);
    };
    for(int32 I=0;I<Edges;++I)
    {
        if(Links[I].A==Run.Room && Links[I].Kind==EDoor::Cracked && !Run.Unlocked[I] && InBlade(Links[I].X))
        {
            Run.Unlocked[I]=true;

            Notify(TEXT("裂纹后传来了风声"));
        }
    }
    if(Fighting && InBlade(BossX))
    {
        if(CastTime<1.22f){ Notify(TEXT("魔冠在抵挡剑锋，弓落下时光芒才会熄灭")); return; }
        HitFlash=.17f;
        if(--BossHP<=0) FinishDuel();
        return;
    }
    if(BeastHP<=0 || !InBlade(R.Beast)) return;
    HitFlash=.17f;
    --BeastHP;
    if(BeastHP==0)
    {
        Run.Slain[Run.Room]=true;
        ++Run.Thread;
        Run.MP=FMath::Min(60,Run.MP+10);
        Notify(TEXT("荆棘兽消散  ·  金丝线 × 1"));
    }
}
void ACastleHUD::Damage()
{
    if(Hurt>0) return;
    const bool Ward=Run.Looted[11] && Run.MP>=15;
    Run.HP-=Ward ? 10 : 20;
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
    Run.Seconds[Chapter]+=Dt;
    SceneBlend=FMath::Min(1.f,SceneBlend+Dt*2.6f);
    TitleAge+=Dt;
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
        if(!Hit && Swing<=.21f) Strike();
        if(Swing<=0) Hero->GetSprite()->SetHiddenInGame(false);
    }
    if(Panel!=EPanel::Play) return;
    CrownTick(Dt);
    const int32 Beast=Rooms[Run.Room].Beast;
    if(BeastHP>0 && Beast!=None)
    {
        if(CloseTo(Beast,241)) Cycle=FMath::Fmod(Cycle+Dt,Trial(Run.Room)==ETrial::Watch?1.44f:1.94f);
        else Cycle=0;
        if(Cycle>=.75f && Cycle<=1.02f && CloseTo(Beast,175)) Damage();
    }
    if(Hero->GetActorLocation().Z < BaseZ(Run.Room)-390)
    {
        Run.Rest();
        Arrive(Run.Home,Rooms[Run.Home].Fire);
    }
}
