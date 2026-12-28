#include "CastleHUD.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

using namespace Castle;
namespace
{
const FString CampSlotName=TEXT("LostScore_Camp_v1");

constexpr int32 PathsFor(int32 Version)
{
    return Version==1?542:Version==2?662:Version==3?OriginalEdges:Version<6?PreviousEdges:Edges;
}

// Previous layouts had an extra entrance in each chapter and (in v2)
// fifteen bridge and lift links. Keep unlocks only for equivalent routes.
int32 LegacyIndex(int32 Old,int32 Version,bool& Moved)
{
    if(Version>=4) return Old;
    const int32 Base=UE_ARRAY_COUNT(CoreLinks);
    if(Version==3)
    {
        if(Old>=Base && ((Old-Base)%10==7 || (Old-Base)%10==8)) return INDEX_NONE;
        return Old;
    }
    if(Old<Base)
    {
        Moved=Links[Old].B>=CoreRooms || Links[Old].Kind==EDoor::Sluice;
        return Old;
    }
    if(Old>=PathsFor(1)) return INDEX_NONE;
    const int32 ChapterIndex=(Old-Base)/61, Local=(Old-Base)%61-1;
    if(Local<0 || Local%10>=7) return INDEX_NONE;
    Moved=Version==1 && Local%10==6;
    return Base+ChapterIndex*60+Local;
}

int32 CurrentEdge(int32 Old,int32 Version,bool& Moved)
{
    if(Version>=6) return Old;
    const int32 K=LegacyIndex(Old,Version,Moved);
    if(K==INDEX_NONE || K<UE_ARRAY_COUNT(CoreLinks)) return K;
    const auto& L=Links[K];
    // v4/v5 ladders always ran from site 11 to site 4. A displaced
    // ladder has a different destination, so its new gate starts locked.
    if(L.Kind==EDoor::Ladder && (SiteOf(L.A)!=11 || SiteOf(L.B)!=4))
        return INDEX_NONE;
    // Existing entrances retain broken-wall progress. Re-discover a
    // displaced lift or corridor before drawing it on the chapter map.
    const int32 C=Rooms[L.A].Chapter,D=District(L.A);
    if(L.Kind!=EDoor::Seal)
    {
        auto OldBranch=Branch(C,D);
        OldBranch.Form=ESpur::Gallery;
        const int32 A=SiteOf(L.A),B=SiteOf(L.B);
        const int32 PreviousX=(B<7?B:OldBranch.Cell(B)%10)-(A<7?A:OldBranch.Cell(A)%10);
        const int32 PreviousY=(OldBranch.Depth(B)-OldBranch.Depth(A))*((C+D)%2?-1:1);
        Moved=Moved || Rooms[L.B].Col-Rooms[L.A].Col!=PreviousX || Rooms[L.B].Row-Rooms[L.A].Row!=PreviousY;
    }
    return K;
}

bool SerializeRun(FArchive& Ar,FJourney& J,int32 Version=6)
{
    int32 Count=Version<4?OriginalRooms:RoomCount, Paths=PathsFor(Version);
    Ar << Version << Count << Paths;
    if(Version<1 || Version>6 || Count!=(Version<4?OriginalRooms:RoomCount) || Paths!=PathsFor(Version)) return false;
    Ar << J.Home << J.HP << J.MP << J.Charges << J.Thread << J.Medal;
    auto Flag=[&](bool& B)
    {
        uint8 V=B?1:0;
        Ar << V;
        B=V==1;
    };
    Flag(J.Allied);
    Flag(J.Confronted);
    for(int32 I=0;I<Count;++I)
    {
        Flag(J.Visited[I]); Flag(J.Solved[I]); Flag(J.Looted[I]); Flag(J.Slain[I]);
    }
    for(int32 I=0;I<Paths;++I)
    {
        bool Moved=false;
        const int32 K=CurrentEdge(I,Version,Moved);
        bool Open=K!=INDEX_NONE && J.Unlocked[K];
        bool Seen=K!=INDEX_NONE && J.Traversed[K];
        Flag(Open); Flag(Seen);
        if(Ar.IsLoading() && K!=INDEX_NONE)
        {
            J.Unlocked[K]=Open;
            J.Traversed[K]=Seen && !Moved;
        }
    }
    for(float& Duration:J.Seconds) Ar << Duration;
    for(int32 I=0;I<Count;++I)
    {
        if(Version<4)
        {
            if(Ar.IsLoading() && ((Trial(I)==ETrial::Watch && J.Slain[I]) ||
                (Trial(I)==ETrial::Ascent && J.Looted[I]))) J.Solved[I]=true;
            continue;
        }
        Ar << J.Stages[I] << J.Waves[I] << J.Lamps[I] << J.ActiveSeconds[I];
        if(J.Stages[I]>=(Version<6?PreviousRounds(I):FMath::Max(1,Rounds(I))) || J.Waves[I]>3 || J.Lamps[I]>7 ||
            !FMath::IsFinite(J.ActiveSeconds[I]) || J.ActiveSeconds[I]<0) return false;
        if(Version>=6)
        {
            Ar << J.Devices[I];
            Flag(J.Feathers[I]);
            if(J.Devices[I]>63 || (J.Feathers[I] && !HasLoft(I))) return false;
        }
        else if(Ar.IsLoading() && I!=49)
        {
            // Credit a partly completed board chain towards the physical part.
            // Narrative rewards still require the altar and its route prerequisites.
            if(HasField(I) && J.Stages[I]>0)
            {
                J.Devices[I]=FieldGoal(I);
                if(!Keystone(I)) J.Solved[I]=true;
            }
            J.Stages[I]=0;
            if(Trial(I)==ETrial::Watch && J.Slain[I]) J.Solved[I]=true;
        }
    }
    if(Version>=5)
    {
        Ar << J.Gear.Owned << J.Gear.Equipped;
        if(!J.Gear.Valid()) return false;
    }
    else if(Ar.IsLoading())
    {
        // Grandfather previously crossed chapter gates, never optional challenges.
        for(int32 C=0;C<6;++C)
            if(J.Visited[Chapters[C+1].First] && J.Complete(C)) J.Gear.Grant(C+1);
        if(J.Confronted) J.Gear.Grant(Lyre);
        if(J.Solved[49]) J.Gear.Grant(Hammer);
    }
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
            J.Gear.Owned==Run.Gear.Owned && J.Gear.Equipped==Run.Gear.Equipped &&
            J.Devices[Run.Room]==Run.Devices[Run.Room] && J.Feathers[Run.Room]==Run.Feathers[Run.Room] &&
            J.Stages[Run.Room]==Run.Stages[Run.Room] && J.Waves[Run.Room]==Run.Waves[Run.Room] &&
            J.Lamps[Run.Room]==Run.Lamps[Run.Room] && J.ActiveSeconds[Run.Room]==Run.ActiveSeconds[Run.Room] &&
            J.Evidence()==Run.Evidence() && J.Allied==Run.Allied && J.Solved[Run.Room]==Run.Solved[Run.Room]);
        for(int32 V:{1,2,3,4,5})
        {
            TArray<uint8> OldBytes;
            FMemoryWriter OldWriter(OldBytes);
            ensureAlways(SerializeRun(OldWriter,Run,V));
            FMemoryReader OldReader(OldBytes);
            FJourney Migrated;
            ensureAlways(SerializeRun(OldReader,Migrated) && OldReader.AtEnd() &&
                Migrated.Home==Run.Home && Migrated.Evidence()==Run.Evidence() &&
                Migrated.Lit(Chapter)==Run.Lit(Chapter));
        }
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
