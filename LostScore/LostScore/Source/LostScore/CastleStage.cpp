#include "CastleHUD.h"
#include "Components/BoxComponent.h"
#include "PaperCharacter.h"
#include "PaperSpriteActor.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"

using namespace Castle;

void ACastleHUD::BuildRoom()
{
    if(auto* Cam=Cast<ACameraActor>(Camera))
    {
        auto& PP=Cam->GetCameraComponent()->PostProcessSettings;
        PP.bOverride_AutoExposureMethod=true;
        PP.AutoExposureMethod=AEM_Manual;
        PP.bOverride_AutoExposureBias=true;
        PP.AutoExposureBias=0;
        PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
        PP.AutoExposureApplyPhysicalCameraExposure=false;
        PP.bOverride_VignetteIntensity=true;
        PP.VignetteIntensity=.46f;
        PP.bOverride_BloomIntensity=true;
        PP.BloomIntensity=.12f;
    }
    if(Skyline)
    {
        Horizon=Skyline->GetRenderComponent()->GetSprite();
        // Each inset depicts a different event, with the same calibrated bounds.
        const int32 Scenes[][2]={{1,0},{12,0},{13,1},{5,2},{6,2},{9,2},{8,3},{7,5},{10,5},{11,5},
            {16,4},{19,4},{20,4},{26,5},{27,5},{33,6},{34,6},{37,4},{40,7},{41,7},{45,1}};
        for(const auto& Pair : Scenes)
        {
            if(Rooms[Pair[0]].Chapter!=Chapter) continue;
            const FString Path=FString::Printf(TEXT("/Game/LostScore/Art/Chapters/S_Inset%d.S_Inset%d"),Pair[1],Pair[1]);
            if(auto* Art=LoadObject<UPaperSprite>(nullptr,*Path)) Insets.Add(Pair[0],Art);
        }
    }
    // Stone terraces and scenery are authored into each map. One-way beams
    // receive transient collision so ascent never catches the underside.
    SetActorEnableCollision(true);
    for (const auto& B:Beams)
    {
        if(Rooms[B.Id].Chapter!=Chapter) continue;
        auto* Surface=NewObject<UBoxComponent>(this);
        Surface->SetBoxExtent(FVector(B.Width*.5,100,6));
        Surface->SetWorldLocation(FVector(Center(B.Id)+B.X,0,BaseZ(B.Id)+B.Top-6));
        Surface->SetCollisionResponseToAllChannels(ECR_Block);
        Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Surface->RegisterComponent();
        BeamsInRoom.Add(Surface);
    }
}

void ACastleHUD::FollowCamera()
{
    // Only walking across a seam marks a main path traversed.
    if(FMath::Abs(X())>Span*.5f)
    {
        for(int32 I=0;I<Edges;++I)
        {
            const auto& L=Links[I];
            if(!Corridor(L) || !L.Touches(Run.Room)) continue;
            const int32 NextId=L.Other(Run.Room);
            if((Center(NextId)-Origin())*X()<=0) continue;
            Run.Traversed[I]=true;
            Run.Room=NextId;
            Run.Visited[NextId]=true;
            BeastHP=Run.Slain[NextId]?0:3;
            HitFlash=Cycle=0;
            break;
        }
    }
    int32 Min=Center(Run.Room),Max=Min;
    for (const auto& R:Rooms) if(R.Chapter==Chapter && R.Row==Rooms[Run.Room].Row)
    {
        Min=FMath::Min(Min,R.Col*Span);
        Max=FMath::Max(Max,R.Col*Span);
    }
    FVector Loc=Hero->GetActorLocation();
    const double XPos=FMath::Clamp(Loc.X,double(Min-701),double(Max+701));
    if(XPos!=Loc.X) { Loc.X=XPos; Hero->SetActorLocation(Loc); }
    const float CamX=FMath::Clamp(float(Loc.X),Min+60.f,Max-60.f);
    const float Z=BaseZ(Run.Room)+342;
    Camera->SetActorLocation(FVector(CamX,2600,Z));
    if(Skyline)
    {
        const float K=(CamX-Min)/float(Max-Min);
        Skyline->SetActorLocation(FVector(CamX+138-276*K,-770,Z+10));
        auto* Sprite=Skyline->GetRenderComponent();
        UPaperSprite* Target=Insets.Contains(Run.Room)?Insets[Run.Room].Get():Horizon.Get();
        if(Sprite->GetSprite()!=Target)
        {
            Sprite->SetSprite(Target);
            SceneBlend=.24f;
        }
        FLinearColor Filter=Rooms[Run.Room].Row==2 ? FLinearColor(.34f,.47f,.62f) :
            Rooms[Run.Room].Row==0 ? FLinearColor(.69f,.74f,.83f) :
            FLinearColor(.68f,.72f,.80f);
        Filter*=SceneBlend;
        Filter.A=1;
        if(!Sprite->GetSpriteColor().Equals(Filter)) Sprite->SetSpriteColor(Filter);
    }
}
