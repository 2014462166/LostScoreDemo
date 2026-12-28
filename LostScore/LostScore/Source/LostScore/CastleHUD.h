#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/GameInstance.h"
#include "GameFramework/HUD.h"
#include "CastleRoute.h"
#include "CastleHUD.generated.h"

UCLASS()
class UCastleSession : public UGameInstance
{
    GENERATED_BODY()
public:
    Castle::FJourney Journey;
    bool Traveling=false;
};

UCLASS()
class ALostScoreMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ALostScoreMode();
};

UCLASS()
class ACastleHUD : public AHUD
{
    GENERATED_BODY()
public:
    ACastleHUD();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;
private:
    UPROPERTY() TObjectPtr<class APaperCharacter> Hero;
    UPROPERTY() TObjectPtr<AActor> Camera;
    UPROPERTY() TObjectPtr<class APaperSpriteActor> Skyline;
    UPROPERTY() TObjectPtr<class UPaperSprite> Horizon;
    UPROPERTY() TMap<int32,TObjectPtr<class UPaperSprite>> Insets;
    float SceneBlend=1;
    UPROPERTY() TArray<TObjectPtr<class UBoxComponent>> BeamsInRoom;
    UPROPERTY() TObjectPtr<UTexture2D> Portrait;
    UPROPERTY() TObjectPtr<class UFont> Letters;
    UPROPERTY() TObjectPtr<UTexture2D> Slash;
    UPROPERTY() TObjectPtr<UTexture2D> Icons;

    UPROPERTY() TObjectPtr<UTexture2D> Sovereign;
    UPROPERTY() TObjectPtr<UTexture2D> Rig;
    UPROPERTY() TObjectPtr<UTexture2D> Relics;
    Castle::FJourney Run;
    int32 Guardian=0, Pattern=0, Volley=0, Skill=0, Notes=0, Satellites=0;
    float Duration=.34f, MinorCD=0, MajorCD=0, SunBrand=0, Fire=0, Frozen=0, Rage=0, Invulnerable=0;
    float FXTime=0, FXLength=0, FXStart=0, FXHeight=0, FXEnd=0, Impact=0, ImpactX=0;
    bool Barrier=false;
    void CastMinor();
    void CastMajor();
    void BeginStrike(int32 Mode);
    void Equip();
    void CombatTime(float Dt);
    void ResetCombat();
    void ApplyCast();
    int32 HitPower(int32 Distance,int32 Life,int32 MaxLife);
    void StartGuardian(int32 Id);
    void WinGuardian();
    void GuardianTick(float Dt);
    float Warning() const;
    bool Threat(float Position) const;
    void DrawGuardian();
    void DrawArmory(const FVector2D& P,float Unit);
    void PaintStrike(float Unit);
    void Emblem(int32 Arm,float U,float V,float Size,float Angle=0,int32 Facing=1,bool Mask=false);
    void Glow(float U,float V,float Radius,uint32 Tint,float Alpha);
    void Flare(float U,float V,float Size,uint32 Tint);
    void Dial(float U,float V,float Radius,float Spin,uint32 Tint,int32 Teeth=12,float Ratio=1);
    void Ray(float U,float V,float A,float B,float Width,uint32 Tint);
    void DrawGearPage();
    void DrawCooldown();
#if !UE_BUILD_SHIPPING
    bool CheckGear=false, Practice=false;
    void CycleArm();
    void CheckArmory();
#endif
    bool Persistent=false;
    double LastSample=0,LastAction=0;
    int32 TimedRoom=INDEX_NONE;
    void RecordTime(bool Input);
    void ReportTime();
    int32 WatchTarget=0;
    bool WatchHit=false;
    void StepWatch(float Dt);
    bool WatchGuard() const;
    void DrawWatch();
    int32 FieldRoom=INDEX_NONE, Carry=INDEX_NONE, LastPerch=INDEX_NONE;
    float Window=0, Gust=0, FieldClock=0, Drown=0;
    bool AirUsed=false, Dashed=false;
    void StepField(float Dt);
    void DrawField(int32 Id);
    void DrawPerch(const Castle::FBeam& B,uint32 Hue,bool Lit);
    int32 Perch() const;
    float Flood(int32 Id) const;
    void FieldAction(int32 J);
    void CutSigil();
    bool UseField();
    void FinishSite();
    void AirStep();
    void WindStep();
    int32 BeastPosition(int32 Id) const;
    void PrepareRound();
    void FinishRound();
    void PaintLightPath();
    Castle::FLightPath PathBoard;
    bool ResumeCamp();
    void Checkpoint();
    void BuildWings();
    void DrawTrials(int32 Id);
    bool UseTrial();
    bool EnterPassage(int32 I);
    void StartPuzzle();
    void MoveCursor(int32 Dx,int32 Dy);
    void Choose();
    void DrawPuzzle();
    void DrawCrown();
    void CrownTick(float Dt);
    void FinishDuel();
    void Speak(int32 Scene);
    void Advance();
    int32 Cursor=0, BoardRoom=-1, Progress=0, Selected=-1;
    Castle::FBoard Board;
    int32 Dialogue=0, Line=0, BossHP=18, BossX=300, TargetX=0;
    float CastTime=0;
    bool Fighting=false, Warned=false, Struck=false;
    void DrawDialogue();
    enum class EPanel : uint8 { Play, Bag, Map, Puzzle, Story };
    EPanel Panel=EPanel::Play;
    int32 Tab=0, Row=0, Face=1, BeastHP=3;
    float Swing=0, Hurt=0, HitFlash=0, Cycle=0, NoticeTime=0, Pulse=0, Clock=0;
    bool Hit=false, Chibi=false;
    FString Message;
    int32 Chapter=0;
    bool LoadingChapter=false;
    float TitleAge=0, Opacity=1;
    int32 MapFocus=0;
    void PanMap(int32 Step);
    int32 LiftEdge=INDEX_NONE;
    float LiftTime=0;
    FVector LiftStart, LiftEnd;
    void Ride(float Dt);
    void Vertical(int32 Direction);
    void FollowCamera();
    void Title();
    void Weather();
    void Ornament(float U,float V,float Width,float Alpha);
    void DrawSite(int32 Id);

    float Origin() const { return Castle::Center(Run.Room); }
    float X() const;
    void BuildRoom();
    void Arrive(int32 Room, int32 Spawn);
    void Notify(const FString& Text);
    void Attack();
    void Heal();
    void Interact();
    void UseExit(int32 Index);
    void Strike();
    void Damage();
    int32 NearExit() const;
    bool NearCache() const;
    bool CloseTo(int32 Point, float Radius=93) const;
    void Book();
    void Atlas();
    void ShowPanel(EPanel Next);
    void LeftTab();
    void RightTab();
    void Previous();
    void Next();
    int32 Entries() const;
    void PaintWorld();
    void PaintVitals();
    void PaintBook();
    void PaintMap();
    void Box(float X0,float Y,float W,float H,uint32 Color,float Opacity=1.f);
    void Stroke(float X0,float Y,float X1,float Y1,uint32 Color,float Width=2);
    void Label(const FString& Text,float X0,float Y,float Size,uint32 Color,bool Center=false);
    void Icon(int32 Index,float X0,float Y,float Size,bool Reverse=false);
    void Frame(float X0,float Y,float W,float H);
    FVector2D Point(float LocalX,float Elevation) const;
    float Scale=1, PadX=0, PadY=0;
#if !UE_BUILD_SHIPPING
    bool Verify=false;
    int32 ProofStep=0;
    double CaptureAt=0;
    void CheckPlay();
#endif
};
