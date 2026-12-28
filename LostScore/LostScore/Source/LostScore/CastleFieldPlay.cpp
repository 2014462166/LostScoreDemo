#include "CastleHUD.h"
#include "PaperCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

using namespace Castle;

void ACastleHUD::AirStep()
{
    if(!Hero || !Run.Gear.Has(Sun) || AirUsed || Panel!=EPanel::Play || LoadingChapter ||
       LiftEdge!=INDEX_NONE || !Hero->GetCharacterMovement()->IsFalling()) return;
    const float Gravity=FMath::Abs(Hero->GetCharacterMovement()->GetGravityZ());
    Hero->LaunchCharacter(FVector(0,0,FMath::Sqrt(2*Gravity*210)),false,true);
    AirUsed=true;
    Pulse=.27f;
}
void ACastleHUD::WindStep()
{
    if(!Hero || !Run.Gear.Has(Yew) || Dashed || Gust>0 || Panel!=EPanel::Play ||
        LiftEdge!=INDEX_NONE || LoadingChapter) return;
    const int32 Dir=PlayerOwner->IsInputKeyDown(EKeys::A)?-1:PlayerOwner->IsInputKeyDown(EKeys::D)?1:
        Hero->GetActorForwardVector().X<0?-1:1;
    Hero->LaunchCharacter(FVector(Dir*926,0,68),true,true);
    Gust=.85f;
    Dashed=true;
}
int32 ACastleHUD::Perch() const
{
    if(Hero->GetCharacterMovement()->IsFalling()) return INDEX_NONE;
    const float Feet=Hero->GetActorLocation().Z-90-BaseZ(Run.Room);
    for(int32 J=0;J<6;++J)
    {
        const auto B=FieldStep(Run.Room,J);
        if(FMath::Abs(Feet-B.Top)<7 && FMath::Abs(X()-B.X)<B.Width*.5f+11) return J;
    }
    return INDEX_NONE;
}
float ACastleHUD::Flood(int32 Id) const
{
    const int32 Bits=Run.Devices[Id];
    int32 Open=0;
    for(int32 J=0;J<6;++J) if(Bits&(1<<J)) ++Open;
    // Each wheel permanently drains part of the nave, including after a retry.
    return 161+126*FMath::Sin(FieldClock*1.03f-1.7f)-47*Open;
}
void ACastleHUD::FieldAction(int32 J)
{
    const int32 Id=Run.Room;
    if(!HasField(Id) || Run.Cleared(Id) || J<0 || J>=6) return;
    const int32 Before=Run.Devices[Id],After=FieldProgress(Id,Before,J);
    if(Before==After || Before==FieldGoal(Id)) return;
    Run.Devices[Id]=uint8(After);
    Pulse=.28f;
    if(After==FieldGoal(Id))
    {
        Window=0;
        Carry=INDEX_NONE;
        if(!Keystone(Id)){ FinishSite(); return; }
        Notify(TEXT("封印已解  ·  回到下层中央"));
    }
    Checkpoint();
}
void ACastleHUD::CutSigil()
{
    const int32 Id=Run.Room;
    if(!HasField(Id) || Run.Cleared(Id) || Skill!=0) return;
    const auto K=FieldKind(Id);
    if(K!=EField::Pennant && K!=EField::Shade) return;
    // Only local blade / haft contact cuts a knot. A long-range shot cannot clear the room.
    for(int32 J=0;J<6;++J)
    {
        const auto B=FieldStep(Id,J);
        const float Gap=(B.X-X())*Face;
        if(Gap < -30 || Gap>141 || FMath::Abs(Hero->GetActorLocation().Z-BaseZ(Id)-B.Top-86)>82) continue;
        if(!(FieldGoal(Id)&(1<<J)) || Run.Devices[Id]&(1<<J)) continue;
        if(K==EField::Shade && (Carry!=J || Window<=0)) continue;
        Carry=INDEX_NONE;
        Window=0;
        FieldAction(J);
        return;
    }
}
bool ACastleHUD::UseField()
{
    const int32 Id=Run.Room;
    if(!HasField(Id) || Run.Cleared(Id) || Run.Devices[Id]==FieldGoal(Id)) return false;
    const auto K=FieldKind(Id);
    const int32 J=Perch();
    if(K==EField::Hearth && CloseTo(0,116))
    {
        Carry=0; Pulse=.31f;
        Notify(TEXT("取到火种  ·  将它送入一扇熄灭的窗"));
        return true;
    }
    if(J<0) return false;
    if(K==EField::Mirror) FieldAction(J);
    else if(K==EField::Sluice)
    {
        if(!(FieldGoal(Id)&(1<<J))) return false;
        if(Flood(Id)>FieldStep(Id,J).Top) Notify(TEXT("水压太强  ·  等潮线退到轮下"));
        else FieldAction(J);
    }
    else if(K==EField::Duet)
    {
        if(!(Run.Devices[Id]&(1<<J))) { Carry=J; Pulse=.3f; }
    }
    else return false;
    return true;
}

void ACastleHUD::StepField(float Dt)
{
    const int32 Id=Run.Room;
    if(FieldRoom!=Id)
    {
        FieldRoom=Id;
        Carry=LastPerch=INDEX_NONE;
        FieldClock=Drown=Window=0;
    }
    Gust=FMath::Max(0.f,Gust-Dt);
    if(!Hero->GetCharacterMovement()->IsFalling()) AirUsed=Dashed=false;
    if(Fighting) return;
    FieldClock+=Dt;
    const float Feet=Hero->GetActorLocation().Z-90-BaseZ(Id);
    if(HasLoft(Id) && !Run.Feathers[Id] && Run.Gear.Has(Sun))
    {
        const auto B=Loft(Id);
        if(FMath::Abs(X()-B.X)<79 && FMath::Abs(Feet-B.Top)<7 && !Hero->GetCharacterMovement()->IsFalling())
        {
            Run.Feathers[Id]=true;
            Pulse=.65f;
            Notify(TEXT("找到白塔羽片  ·  治愈量永久增加 1"));
            Checkpoint();
        }
    }
    if(!HasField(Id) || Run.Cleared(Id)) return;
    const auto K=FieldKind(Id);
    const int32 Bits=Run.Devices[Id],Goal=FieldGoal(Id);
    if(Bits==Goal) return;
    const int32 J=Perch();
    if(Window>0)
    {
        Window=FMath::Max(0.f,Window-Dt);
        if(Window==0)
        {
            if(K==EField::Beacon)
            {
                // Snow puts out the last exposed lamp. Earlier beacons are shelters.
                Run.Devices[Id]&=~(1<<Carry);
                Notify(TEXT("风吹灭了末灯  ·  从上一个光点继续"));
                Checkpoint();
            }
            Carry=INDEX_NONE;
        }
    }
    if(K==EField::Sluice)
    {
        Drown=Feet+80<Flood(Id)?Drown+Dt:0.f;
        if(Drown>1.45f){ Drown=0; Damage(); return; }
    }
    if(K==EField::Pennant && (Keystone(Id) || District(Id)>0))
    {
        // Telegraph the volley at the ground it will actually hit.
        const int32 Lane=(int32(FieldClock/3.6f)+Id)%6;
        if(FMath::Fmod(FieldClock,3.6f)>3.29f && FMath::Abs(X()-FieldStep(Id,Lane).X)<68)
        {
            Damage();
            if(Run.Room!=Id) return;
        }
    }
    if(J==LastPerch) return;
    LastPerch=J;
    if(J<0 || !(Goal&(1<<J)) || (Run.Devices[Id]&(1<<J))) return;
    switch(K)
    {
        case EField::Spire: FieldAction(J); break;
        case EField::Hearth:
            if(Carry!=INDEX_NONE){ Carry=INDEX_NONE; FieldAction(J); }
            break;
        case EField::Beacon:
            if(J==NextLight(Id,Run.Devices[Id]))
            {
                Carry=J; Window=Keystone(Id)?8.f:10.f;
                FieldAction(J);
            }
            break;
        case EField::Shade:
            if(Carry==INDEX_NONE){ Carry=5-J; Window=Keystone(Id)?7.5f:10.f; }
            break;
        case EField::Duet:
            if(Carry==5-J){ Carry=INDEX_NONE; FieldAction(J); }
            break;
        default: break;
    }
}
