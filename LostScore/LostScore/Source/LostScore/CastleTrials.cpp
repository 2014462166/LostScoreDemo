#include "CastleHUD.h"
#include "PaperCharacter.h"
#include "PaperFlipbookComponent.h"
#include "GameFramework/PlayerController.h"

using namespace Castle;
bool ACastleHUD::EnterPassage(int32 I)
{
    const int32 Id=Run.Room, Dest=Links[I].Other(Id);
    if(Rooms[Dest].Chapter>Chapter && !Run.Complete(Chapter))
    {
        Notify(FString::Printf(TEXT("门印未解  ·  %s 的高拱通往六座圣龛"),Rooms[Anchor(Chapter)].Name));
        return false;
    }

    if(Rooms[Dest].Chapter>Chapter && Chapter<6 && !Run.Gear.Has(Chapter+1))
    {
        StartGuardian(Chapter+1);
        return false;
    }
    if(Rooms[Dest].Chapter!=Chapter)
        UE_LOG(LogTemp,Display,TEXT("CastlePlaytime %s %.1f gameplay seconds"),Chapters[Chapter].Map,Run.Seconds[Chapter]);
    return true;
}

bool ACastleHUD::UseTrial()
{
    const int32 Id=Run.Room;
    if(Fighting) return true;
    if(Id==45 && CloseTo(0,135))
    {
        if(!Run.Complete(6)){ Notify(TEXT("铜环之门的高拱通往六座圣龛")); return true; }
        if(Run.Confronted) { Speak(Run.Allied?3:2); return true; }
        if(!Warned)
        {
            Warned=true;
            Notify(FString::Printf(TEXT("再次触碰魔冠便再无回头路  ·  王令物证  %d / 5"),Run.Evidence()));
            NoticeTime=5;
        }
        else Speak(1);
        return true;
    }
    if(Id==49 && CloseTo(0,135))
    {
        if(Run.Allied && Run.Complete(7))
        {
            if(Run.Solved[Id]) Speak(4);
            else StartPuzzle();
        }
        else Notify(TEXT("王印仍在  ·  万民钟楼的高拱通往民会"));
        return true;
    }
    if(Id<CoreRooms || !CloseTo(0,115)) return false;
    const ETrial T=Trial(Id);
    if(T==ETrial::Ascent || T==ETrial::Watch) return false;
    if(Run.Cleared(Id) && (T!=ETrial::Rest || Run.Solved[Id]))
    {
        if(T==ETrial::Shrine || T==ETrial::Vault) Speak(T==ETrial::Shrine?5:6);
        else Notify(TEXT("印记已亮"));
        return true;
    }
    const int32 Missing=T==ETrial::Shrine?Run.Missing(Id):
        (T==ETrial::Vault || T==ETrial::Cache)?Run.BranchMissing(Id):INDEX_NONE;
    if(Missing!=INDEX_NONE)
    {
        Notify(FString::Printf(TEXT("尚缺印记  ·  %s"),SiteName(Missing)));
        return true;
    }
    if(HasField(Id))
    {
        if(Run.Devices[Id]!=FieldGoal(Id))
        {
            Notify(FString(FieldName(FieldKind(Id)))+TEXT("  ·  高处的机关仍在运转"));
            return true;
        }
        if(T!=ETrial::Vault){ FinishSite(); return true; }
    }
    StartPuzzle();
    return true;
}

void ACastleHUD::PrepareRound()
{
    BoardRoom=Run.Room;
    const int32 Stage=Run.Stages[BoardRoom];
    Board.Prepare(BoardRoom,Stage);
    if(Board.Kind==ETrial::Landing) PathBoard.Prepare(1207+31*BoardRoom+Stage);
    Cursor=Progress=0;
    Selected=-1;
}

void ACastleHUD::StartPuzzle()
{
    if(BoardRoom!=Run.Room) PrepareRound();
    ShowPanel(EPanel::Puzzle);
}
void ACastleHUD::MoveCursor(int32 Dx,int32 Dy)
{
    RecordTime(true);
    if(Board.Kind==ETrial::Landing)
    {
        if(PathBoard.Move(Dx,Dy)) FinishRound();
    }
    else if(Board.Kind==ETrial::Hearing){ Cursor=(Cursor+Dx+Dy+5)%5; Progress=0; }
    else if(Board.Kind==ETrial::Archive) Cursor=(Cursor+Dx+Dy+3)%3;
    else Cursor=(Cursor+Dx+4)%4+4*((Cursor/4+Dy+4)%4);
}
void ACastleHUD::Choose()
{
    if(Board.Kind==ETrial::Landing)
    {
        if(PathBoard.Length>1) --PathBoard.Length;
        return;
    }
    if(Board.Kind==ETrial::Hearing)
    {
        if(Cursor!=Testimony[Run.Stages[Run.Room]/2]) { Progress=1; return; }
    }
    else if(Board.Kind==ETrial::Archive)
    {
        Progress=Cursor==Board.Phrase[Progress]?Progress+1:0;
        if(Progress<6) return;
    }
    else
    {
        if(Board.Kind==ETrial::Stars) Board.Toggle(Cursor);
        else if(Board.Fixed[Cursor]) return;
        else if(Board.Kind==ETrial::Glass) Board.Cells[Cursor]=(Board.Cells[Cursor]+1)%5;
        else
        {
            if(Progress>0){ Progress=0; Selected=-1; }
            if(Selected<0){ Selected=Cursor; return; }
            if(Selected==Cursor) return;
            if(!Board.Pair(Cursor,Selected)) { Progress=Cursor+1; return; }
            Board.Fixed[Cursor]=Board.Fixed[Selected]=true;
            Selected=-1;
        }
        if(!Board.Done()) return;
    }
    FinishRound();
}

void ACastleHUD::FinishRound()
{
    const int32 Id=Run.Room;
    if(++Run.Stages[Id]<Rounds(Id))
    {
        PrepareRound();
        Checkpoint();
        return;
    }
    Run.Stages[Id]=0;
    BoardRoom=-1;
    ShowPanel(EPanel::Puzzle);
    FinishSite();
}

void ACastleHUD::FinishSite()
{
    const int32 Id=Run.Room;
    if(Run.Solved[Id]) return;
    Pulse=.7f;
    Run.Solved[Id]=true;
    const auto T=Trial(Id);
    if(Id==49) Speak(4);
    else if(T==ETrial::Shrine || T==ETrial::Vault)
        Speak(T==ETrial::Shrine?5:6);
    else if(T==ETrial::Cache || T==ETrial::Ascent || Rooms[Id].Find==EFind::Score)
    {
        Run.Collect();
        if(T==ETrial::Cache)
        {
            const int32 Altar=Wing(Chapter,District(Id),6);
            Notify(FString(Rooms[Id].Name)+(Run.Solved[Altar]?TEXT("  ·  遗物已收藏"):TEXT("  ·  可抵本区一枚普通印记")));
        }
        else if(T==ETrial::Ascent) Notify(TEXT("悬梁点亮  ·  旧钟铜片 × 1"));
        else Notify(FString::Printf(TEXT("应答  ·  《%s》"),Chapters[Chapter].Song));
    }
    else if(T==ETrial::Rest || T==ETrial::Archive)
    {
        ++Run.Thread;
        Run.MP=60;
        Notify(TEXT("追忆完成  ·  金丝线 × 1，魔力已恢复"));
    }
    else Notify(FString(SiteName(Id))+TEXT("  ·  印记已亮"));
    if(SiteOf(Id)>=1 && SiteOf(Id)<=5 && Run.CompleteMarks(Id)==5)
    {
        Run.Thread+=2;
        Run.MP=60;
        Notify(TEXT("五印共鸣  ·  金丝线 × 2，魔力恢复"));
    }
    ReportTime();
    Checkpoint();
}
void ACastleHUD::FinishDuel()
{
    Fighting=false;
    Run.Confronted=true;
    Run.Gear.Grant(Lyre);
    Run.Allied=Run.CanPersuade();
    Swing=0;
    Hero->GetSprite()->SetHiddenInGame(Run.Gear.Equipped!=0 && Rig && Relics);
    Speak(Run.Allied?3:2);
}
void ACastleHUD::CrownTick(float Dt)
{
    if(!Fighting) return;
    if(Frozen>0) return;
    if(Guardian){ GuardianTick(Dt); return; }
    CastTime+=Dt;
    if(CastTime>=1.12f && !Struck)
    {
        Struck=true;
        const bool Pillar=FMath::Abs(X()-TargetX)<96;
        const bool Echo=BossHP<=Arms[Lyre].Life*2/3 && FMath::Abs(X()+TargetX)<96;
        const bool Sweep=BossHP<=Arms[Lyre].Life/3 && Hero->GetActorLocation().Z-Ground(45,X())<155;
        if(Pillar || Echo || Sweep) Damage();
        if(!Fighting) return;
    }
    if(CastTime>=2.65f)
    {
        CastTime=0; Struck=false;
        if(BossHP<=Arms[Lyre].Life*2/3) BossX=-BossX;
        TargetX=FMath::RoundToInt(X());
    }
}
namespace
{
constexpr const TCHAR* Opening[]={
    TEXT("菲比    那晚，你真的是被它带走的吗？"),
    TEXT("Fll    是我开的窗。也是我戴上魔冠，把他们的誓言锁在这里。"),
    TEXT("Fll    听，王印在叫你跪下。你能握住剑多久？"),
    TEXT("菲比    放开他们。让我听见他们自己的声音。")};
constexpr const TCHAR* Regret[]={
    TEXT("菲比的剑穿过魔冠。Fll 倒在她怀里，弓毛一根根松开。"),
    TEXT("钟声响了。城中所有人同时跪下，连摇篮里的孩子都举起了右手。"),
    TEXT("琴盒底下是五地的拒誓书。王兄在封面亲笔写下了处置的办法。"),
    TEXT("「公主若以魔冠替民受誓，就派菲比去。她信我。」"),
    TEXT("原来 Fll 一停弓，王印就能替每个人答应。菲比亲手杀死了挡在王印前的人。"),
    TEXT("菲比    我练了那么多年，竟然连停下这一剑都办不到。"),
    TEXT("她在白塔窗下坐到天亮。一遍又一遍地，替永远不会来的第二遍数拍子。")};
constexpr const TCHAR* Mercy[]={
    TEXT("剑尖划开冠带。菲比松开手，把封户簿和军需底联按在弓弦上。"),
    TEXT("菲比    烧村的是近卫。村民被记成自愿，连还不会说话的孩子也是。"),
    TEXT("Fll    他们把钟熔了。只要我放下弓，所有人的沉默都会变成誓言。"),
    TEXT("菲比    我有铸造账，还有被拦下的信。他们早已回答了。"),
    TEXT("Fll    你要把我交给你哥哥吗？"),
    TEXT("菲比    密诏上有他的印，也有我的名字。他借我的手杀你。我愿意当众作证。"),
    TEXT("菲比    让我替你撑住这根弦。一起把信送回去，好吗？"),
    TEXT("Fll    ……弓要拿轻些。对，就这样。我们走。")};
constexpr const TCHAR* Dawn[]={
    TEXT("王印碎裂的那一刻，没有一座钟响。"),
    TEXT("过了一会儿，河岸有人敲了一下锅沿。然后是第二家，第三家。"),
    TEXT("菲比和 Fll 把王室的账册交给五地议席。再没有人能替别人在誓词上签名。"),
    TEXT("菲比    谱上只有一遍。以前，为什么总要拉两遍？"),
    TEXT("Fll    第一遍留给母亲。后来我发现，树下有人会跟着晃脚。"),
    TEXT("她把琴盒挪开了半个身位。菲比坐过去。这一次，第二遍由她们一起开始。")};
const TCHAR* CastleLine(int32 Scene,int32 Index)
{
    switch(Scene)
    {
        case 1: return Index<UE_ARRAY_COUNT(Opening)?Opening[Index]:nullptr;
        case 2: return Index<UE_ARRAY_COUNT(Regret)?Regret[Index]:nullptr;
        case 3: return Index<UE_ARRAY_COUNT(Mercy)?Mercy[Index]:nullptr;
        case 4: return Index<UE_ARRAY_COUNT(Dawn)?Dawn[Index]:nullptr;
        default: return nullptr;
    }
}
}

void ACastleHUD::Speak(int32 Scene)
{
    Dialogue=Scene;
    Line=0;
    ShowPanel(EPanel::Story);
}
void ACastleHUD::Advance()
{
    if(CastleLine(Dialogue,Line+1)){ ++Line; return; }
    ShowPanel(EPanel::Story);
    if(Dialogue>=2 && Dialogue<=4 && !Run.Solved[Run.Room])
    {
        Run.Solved[Run.Room]=true;
        ReportTime();
    }
    if(Dialogue>=5 || Dialogue==1) Checkpoint();
    if(Dialogue==1)
    {
        NoticeTime=0;
        Fighting=true;
        BossHP=Arms[Lyre].Life;
        Struck=false;
        CastTime=0;
        TargetX=FMath::RoundToInt(X());
        Hurt=.6f;
    }
    else if(Dialogue==3) Arrive(46,-545);
    if(Dialogue>=1 && Dialogue<=4)
        UE_LOG(LogTemp,Display,TEXT("CastlePlaytime %s %.1f active seconds"),Chapters[Chapter].Map,Run.Seconds[Chapter]);
}
void ACastleHUD::DrawDialogue()
{
    const int32 D=District(Run.Room);
    const TCHAR* Headers[]={TEXT(""),TEXT("魔王  ·  Fll"),TEXT("结局一  ·  没有第二遍"),TEXT("放下剑的那一刻"),TEXT("结局二  ·  窗下的人")};
    const bool Read=D>=0 && Dialogue>=5;
    const TCHAR* Header=Read?Tales[Chapter][D].Name:Headers[Dialogue];
    const TCHAR* Text=Read?(Dialogue==5?Tales[Chapter][D].Trace:Tales[Chapter][D].Secret):CastleLine(Dialogue,Line);
    Frame(153,119,1294,230);
    Label(Header,800,156,35,0xf4dca5,true);
    Label(Text,800,227,25,0xfff9ed,true);
    if(Dialogue==6 && D==3 && Chapter>0 && Chapter<6)
        Label(FString::Printf(TEXT("王令物证    %d / 5"),Run.Evidence()),800,291,22,0xc8e0ff,true);
    else Ornament(800,304,115,.8f);
}
