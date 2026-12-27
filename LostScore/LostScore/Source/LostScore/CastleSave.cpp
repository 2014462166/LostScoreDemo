#include "CastleHUD.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

using namespace Castle;
namespace
{
const FString CampSlotName=TEXT("LostScore_Camp_v1");

bool SerializeRun(FArchive& Ar,FJourney& J)
{
    int32 Version=1, Count=RoomCount, Paths=Edges;
    Ar << Version << Count << Paths;
    if(Version!=1 || Count!=RoomCount || Paths!=Edges) return false;
    Ar << J.Home << J.HP << J.MP << J.Charges << J.Thread << J.Medal;
    auto Flag=[&](bool& B)
    {
        uint8 V=B?1:0;
        Ar << V;
        B=V==1;
    };
    Flag(J.Allied);
    Flag(J.Confronted);
    for(int32 I=0;I<RoomCount;++I)
    {
        Flag(J.Visited[I]); Flag(J.Solved[I]); Flag(J.Looted[I]); Flag(J.Slain[I]);
    }
    for(int32 I=0;I<Edges;++I) { Flag(J.Unlocked[I]); Flag(J.Traversed[I]); }
    for(float& Duration:J.Seconds) Ar << Duration;
    return !Ar.IsError() && J.Home>=0 && J.Home<RoomCount && Rooms[J.Home].Fire!=None &&
        J.HP>0 && J.HP<=100 && J.MP>=0 && J.MP<=60 && J.Charges>=0 && J.Charges<=3 &&
        (Rooms[J.Home].Chapter!=7 || (J.Allied && J.CanPersuade()));
}
}

void ACastleHUD::Checkpoint()
{
#if !UE_BUILD_SHIPPING
    if(Verify)
    {
        TArray<uint8> TrialBytes;
        FMemoryWriter W(TrialBytes);
        ensureAlways(SerializeRun(W,Run));
        FJourney J;
        FMemoryReader R(TrialBytes);
        ensureAlways(SerializeRun(R,J) && R.AtEnd() && J.Home==Run.Home &&
            J.Evidence()==Run.Evidence() && J.Allied==Run.Allied && J.Solved[Run.Room]==Run.Solved[Run.Room]);
        return;
    }
#endif
    if(!Persistent || LoadingChapter || Fighting || (Run.Confronted && !Run.Allied)) return;
    TArray<uint8> Bytes;
    FMemoryWriter Output(Bytes);
    if(!SerializeRun(Output,Run) || !UGameplayStatics::SaveDataToSlot(Bytes,CampSlotName,0))
    {
        UE_LOG(LogTemp,Warning,TEXT("Castle: checkpoint write failed"));
        Notify(TEXT("未能保存营火记录"));
    }
}

bool ACastleHUD::ResumeCamp()
{
    TArray<uint8> Bytes;
    if(!UGameplayStatics::LoadDataFromSlot(Bytes,CampSlotName,0)) return false;
    FMemoryReader Input(Bytes);
    FJourney Saved;
    if(!SerializeRun(Input,Saved) || !Input.AtEnd())
    {
        Persistent=false;
        UE_LOG(LogTemp,Warning,TEXT("Castle: unrecognized checkpoint, playing without overwriting it"));
        return false;
    }
    Run=Saved;
    Run.Room=Run.Home;
    Run.Spawn=Rooms[Run.Home].Fire;
    if(Rooms[Run.Room].Chapter!=Chapter)
    {
        const int32 Camp=Run.Home;
        Arrive(Camp,Run.Spawn);
        return true;
    }
    return false;
}
