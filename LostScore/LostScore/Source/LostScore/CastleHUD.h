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
    Castle::FJourney Run;
    bool Persistent=false;
    double PausedAt=0;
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
