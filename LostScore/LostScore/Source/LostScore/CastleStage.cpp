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
        if(Chapter==7)
        {
            Horizon=LoadObject<UPaperSprite>(nullptr,TEXT("/Game/LostScore/Art/Chapters/S_Shrine7.S_Shrine7"));
            Skyline->SetActorScale3D(FVector(1940.f/1680,1,1092.f/939));
        }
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
    SetActorHiddenInGame(false);
    BuildWings();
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
            if(Fighting || (Run.Room==45 && Run.Confronted)) break;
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
    if(Fighting || (Run.Room==45 && Run.Confronted)) Min=Max=Origin();
    FVector Loc=Hero->GetActorLocation();
    const double XPos=FMath::Clamp(Loc.X,double(Min-701),double(Max+701));
    if(XPos!=Loc.X) { Loc.X=XPos; Hero->SetActorLocation(Loc); }
    const float CamX=Min==Max?float(Min):FMath::Clamp(float(Loc.X),Min+60.f,Max-60.f);
    const float Z=BaseZ(Run.Room)+342;
    Camera->SetActorLocation(FVector(CamX,2600,Z));
    if(Skyline)
    {
        const float K=Min==Max?.5f:(CamX-Min)/float(Max-Min);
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

void ACastleHUD::BuildWings()
{
    TMap<FString,UPaperSprite*> Library;
    auto Load=[&](FString Name)
    {
        if(!Library.Contains(Name))
            Library.Add(Name,LoadObject<UPaperSprite>(nullptr,*(TEXT("/Game/LostScore/Art/Chapters/S_")+Name+TEXT(".S_")+Name)));
        return Library[Name];
    };
    const FLinearColor Tints[]={{.84f,.75f,.9f},{.58f,.78f,.66f},{.94f,.65f,.51f},{.46f,.77f,.86f},
        {.73f,.86f,1.f},{.96f,.78f,.56f},{.55f,.53f,.83f},{1.f,.92f,.78f}};
    for(int32 Id=0;Id<RoomCount;++Id)
    {
        const auto& R=Rooms[Id];
        if(R.Chapter!=Chapter) continue;
        const int32 Mid=Center(Id);
        auto Paint=[&](FString Name,int32 Offset,int32 Y,int32 Bottom,float W,float H,float Light)
        {
            auto* Art=Load(Name);
            if(!Art) return;
            const auto Size=Art->GetSourceSize();
            auto* Layer=NewObject<UPaperSpriteComponent>(this);
            Layer->SetMobility(EComponentMobility::Movable);
            Layer->SetSprite(Art);
            Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Layer->SetWorldScale3D(FVector(W/Size.X,1,H/Size.Y));
            Layer->SetWorldLocation(FVector(Mid+Offset,Y,Bottom+H*.5));
            auto Tint=Tints[Chapter]*Light;
            Tint.A=1;
            Layer->SetSpriteColor(Tint);
            Layer->RegisterComponent();
        };
        const ETrial T=Trial(Id);
        if(Id>=CoreRooms)
        {
            for(int32 J=0;J<5;++J)
            {
                const int32 Off=(Xs[J]+Xs[J+1])/2, W=Xs[J+1]-Xs[J], Top=Ground(Id,Off);
                auto* Floor=NewObject<UBoxComponent>(this);
                Floor->SetBoxExtent(FVector(W*.5,100,180));
                Floor->SetWorldLocation(FVector(Mid+Off,0,Top-180));
                Floor->SetCollisionResponseToAllChannels(ECR_Block);
                Floor->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Floor->RegisterComponent();
                constexpr int32 Family[]={3,0,1,0,2,3,3,3};
                Paint(FString::Printf(TEXT("Tile%d_%d"),Family[Chapter],(J+Id)%3),Off,108,Top-315,W+1,315,1.f);
            }
            if(T==ETrial::Ascent) for(int32 J=0;J<4;++J)
            {
                const FBeam B=Flight(Id,J);
                auto* Beam=NewObject<UBoxComponent>(this);
                Beam->SetBoxExtent(FVector(B.Width*.5,100,6));
                Beam->SetWorldLocation(FVector(Mid+B.X,0,BaseZ(Id)+B.Top-6));
                Beam->SetCollisionResponseToAllChannels(ECR_Block);
                Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Beam->RegisterComponent();
                BeamsInRoom.Add(Beam);
            }
            if(SiteOf(Id)>=7 || District(Id)%3!=1)
                Insets.Add(Id,Load(FString::Printf(TEXT("Shrine%d"),SiteOf(Id)>=7?7:Chapter)));
            else if(District(Id)==4 && Chapter!=7)
            {
                constexpr int32 Interior[]={1,2,4,5,6,7,1,7};
                Insets.Add(Id,Load(FString::Printf(TEXT("Inset%d"),Interior[Chapter])));
            }
            const int32 Sign=Direction(District(Id));
            if(T==ETrial::Rest || T==ETrial::Shrine)
                Paint(TEXT("Pier1"),(T==ETrial::Rest?-604:575)*Sign,-175,BaseZ(Id)+70,336,438,.89f);
            if(T==ETrial::Stars || T==ETrial::Glass || T==ETrial::Bells || T==ETrial::Vault || T==ETrial::Shrine)
            {
                const int32 Prop[]={3,15,5,9,11,12,13,8};
                const FString Focus=T==ETrial::Stars?TEXT("Pier3"):T==ETrial::Shrine?TEXT("Pier2"):
                    FString::Printf(TEXT("Prop%d"),T==ETrial::Vault?11:Prop[Chapter]);
                Paint(Focus,0,-135,Ground(Id,0)-10,T==ETrial::Shrine?284:265,T==ETrial::Shrine?422:283,1.f);
            }
            if(T==ETrial::Watch || T==ETrial::Bells || T==ETrial::Rest)
                Paint(TEXT("Pier2"),385*Sign,-310,Ground(Id,385*Sign)-25,236,352,.66f);
        }
        else if(Id==Anchor(Chapter) || Id==Chapters[Chapter].Last)
        {
            if(Id==Anchor(Chapter)) Paint(TEXT("Pier1"),495,-220,Ground(Id,495)-15,375,477,.95f);
            if(Id!=45) Insets.Add(Id,Load(FString::Printf(TEXT("Shrine%d"),Chapter)));
        }
        else if(Id==Chapters[Chapter].First)
            Paint(TEXT("Pier2"),537,-244,Ground(Id,537)-13,255,380,.79f);

        if(Id%3!=1 || T==ETrial::Glass)
        {
            const int32 Offset=Id%2? -554:540;
            Paint(TEXT("Pier0"),Offset,-415,Ground(Id,Offset)-40,303,506+Id%5*55,.64f);
        }
        if(T==ETrial::Glass || T==ETrial::Watch || Id==45)
            Paint(TEXT("Pier1"),0,-405,Ground(Id,0)-28,620,728,.78f);
    }
}
