#include "CastleHUD.h"
#include "Engine/Canvas.h"
#include "InputKeyEventArgs.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "PaperCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"

using namespace Castle;
namespace
{
constexpr uint32 Ink=0x080d14, Night=0x101820, Steel=0x24303b, Rim=0x8197a4, Gold=0xe7debf;
constexpr uint32 Cream=0xf8f7ef, Muted=0xa5bcc8, Ice=0xb3e5f8, Rose=0xff8993;
FLinearColor Dye(uint32 Hex,float Alpha=1)
{
    FLinearColor C=FLinearColor::FromSRGBColor(FColor(Hex>>16,(Hex>>8)&255,Hex&255));
    C.A=Alpha;
    return C;
}
}

void ACastleHUD::Box(float U,float V,float W,float H,uint32 Hex,float Alpha)
{
    DrawRect(Dye(Hex,Alpha*Opacity),PadX+Scale*U,PadY+Scale*V,W*Scale,H*Scale);
}
void ACastleHUD::Stroke(float U,float V,float U2,float V2,uint32 Hex,float Weight)
{
    DrawLine(PadX+Scale*U,PadY+Scale*V,PadX+Scale*U2,PadY+Scale*V2,Dye(Hex,Opacity),Weight*Scale);
}
void ACastleHUD::Label(const FString& Text,float U,float V,float Size,uint32 Hex,bool Center)
{
    if(!Letters)
    {
        Letters=DuplicateObject<UFont>(GEngine->GetLargeFont(),this);
        Letters->LegacyFontSize=40;
    }
    UFont* Font=Letters;
    float W=0,H=0;
    GetTextSize(TEXT("菲"),W,H,Font,1.f);
    const float K=Size*Scale/FMath::Max(1.f,H);
    if(Center) GetTextSize(Text,W,H,Font,K);
    const float Tx=FMath::RoundToFloat(PadX+U*Scale-(Center?W/2:0));
    const float Ty=FMath::RoundToFloat(PadY+V*Scale);
    DrawText(Text,Dye(0x080713,.95f*Opacity),Tx+1,Ty+1,Font,K);
    DrawText(Text,Dye(Hex,Opacity),Tx,Ty,Font,K);
}
void ACastleHUD::Ornament(float U,float V,float Width,float Alpha)
{
    const float Before=Opacity;
    for (int32 Side:{-1,1})
    {
        for(int32 I=0;I<20;++I)
        {
            Opacity=Before*Alpha*(1-I*.05f);
            Stroke(U+Side*(10+I*Width/20),V,U+Side*(10+(I+1)*Width/20),V,Cream,1);
        }
        Opacity=Before*Alpha;
        for(int32 D:{-1,1})
        {
            Stroke(U,V+D*6,U+Side*9,V,Gold,1.15f);
            Stroke(U+Side*12,V,U+Side*24,V+D*4,Gold,1);
            Stroke(U+Side*24,V+D*4,U+Side*35,V,Gold,1);
        }
    }
    Box(U-1.5,V-1.5,3,3,Cream);
    Opacity=Before;
}
void ACastleHUD::Frame(float U,float V,float W,float H)
{
    Box(U,V,W,H,Ink,.69f);
    Ornament(U+W/2,V,W*.5f,.95f);
    Ornament(U+W/2,V+H,W*.5f,.8f);
}
void ACastleHUD::Icon(int32 I,float U,float V,float Size,bool Reverse)
{
    if(Icons) DrawTexture(Icons,PadX+Scale*U,PadY+Scale*V,Size*Scale,Size*Scale,
        (I+int32(Reverse))*.125f,0,Reverse?-.125f:.125f,1);
}
FVector2D ACastleHUD::Point(float LocalX,float Elevation) const
{
    FVector2D P=FVector2D::ZeroVector;
    PlayerOwner->ProjectWorldLocationToScreen(FVector(Origin()+LocalX,0,Elevation),P,true);
    return (P-FVector2D(PadX,PadY))/Scale;
}
void ACastleHUD::PaintVitals()
{
    // A small silver medallion with two tapering glass gauges.
    for(int32 I=0;I<2;++I)
    {
        const float Y=I?65:46, W=I?151:204, H=I?6:9;
        const float Value=I?Run.MP/60.f:Run.HP/100.f;
        Box(89,Y-3,W+2,H+6,Ink,.84f);
        Box(90,Y-1,W,H+2,Rim,.69f);
        Box(90,Y,W,H,Ink);
        if(Value>0)
        {
            Box(90,Y,W*Value,H,I?0x619cc8:0xb1425e);
            Box(90,Y,W*Value,2,I?0xb0def6:0xf094a5);
        }
        Stroke(90+W,Y-1,100+W,Y+H*.5f,Cream,1);
        Stroke(90+W,Y+H+1,100+W,Y+H*.5f,Cream,1);
        Stroke(100+W,Y+H*.5f,117+W,Y+H*.5f,Rim,1);
    }
    for(int32 J=-34;J<=34;++J)
    {
        const float W=FMath::Sqrt(35.f*35-J*J);
        Box(65-W,61+J,2*W,1.1f,Ink,.86f);
    }
    if(Portrait) DrawTexture(Portrait,PadX+34*Scale,PadY+30*Scale,62*Scale,62*Scale,
        138.f/2816,25.f/720,87.f/2816,87.f/720);
    for(int32 I=0;I<64;++I)
    {
        const double A=I*PI/32,B=(I+1)*PI/32;
        Stroke(65+35*FMath::Cos(A),61+35*FMath::Sin(A),65+35*FMath::Cos(B),61+35*FMath::Sin(B),Cream,1.4f);
    }
    for(int32 I=0;I<3;++I)
    {
        const float U=116+I*21;
        for(int32 J=-7;J<=7;++J)
        {
            const float W=(8-FMath::Abs(J))*.73f;
            Box(U-W-1,88+J,2*W+2,1.2f,Ink);
            Box(U-W,88+J,2*W,1.2f,I<Run.Charges?Cream:Steel);
            if(W>1.6f) Box(U-W+1,88+J,2*W-2,1.2f,I<Run.Charges?(J<0?0xfffcea:0xd5bf82):Ink);
        }
    }
}
void ACastleHUD::Title()
{
    if(TitleAge>4.25f) return;
    Opacity=FMath::SmoothStep(0.f,.72f,TitleAge)*(1-FMath::SmoothStep(2.92f,4.25f,TitleAge));
    Box(0,0,1600,900,0x030910,.56f);
    const auto& Info=Chapters[Chapter];
    Label(Info.Number,800,359,28,Gold,true);
    Ornament(800,408,198,1);
    Label(Info.Name,800,420,59,Cream,true);
    Ornament(800,509,264,1);
    Opacity=1;
}
void ACastleHUD::Weather()
{
    const uint32 Tone[]={0xffc48d,0xc7eeae,0xff6a59,0xb6ebe9,0xe8faff,0xffe6a6,0xeee5ff,0xffdf97};
    const int32 N=Chapter==4?196:56;
    for(int32 I=0;I<N;++I)
    {
        const float Speed=1+(I%5)*.21f;
        const float T=Clock*Speed;
        const float Wind=Chapter==4?-96.f:Chapter==3?0.f:15.f;
        const float U=FMath::Fmod(17000+I*311+FMath::Fmod(Wind*T,1660.f)-Camera->GetActorLocation().X*.11f+FMath::Sin(T*.6f+I)*32,1660.f)-30;
        const float V=FMath::Fmod(I*571+T*(Chapter==4?76:26),932.f)-16;
        const float J=(Chapter==1 || Chapter==3)?900-V:V;
        if(J<780)
        {
            const float Size=Chapter==0||Chapter==2?5:2;
            const float Glint=.44f+.29f*FMath::Sin(T+I);
            Box(U,J,Speed*Size,Speed*1.5f,Tone[Chapter],Glint);
            if(Chapter==0 || Chapter==2) Box(U+2,J+2,Speed*2,Speed*1.5f,Tone[Chapter],Glint*.75f);
        }
    }
    if(Chapter==3)
    {
        Box(0,747,1600,153,0x143745,.52f);
        for(int32 J=0;J<62;++J)
            Box(FMath::Fmod(73*J+Clock*8,1600.f),748+J*J%135,13+J%34,1,Ice,.32f);
    }
}
void ACastleHUD::DrawSite(int32 Id)
{
    const auto& R=Rooms[Id];
    const int32 DX=Center(Id)-Origin();
    auto At=[&](int32 Offset,int32 Lift){return Point(DX+Offset,Ground(Id,Offset)+Lift);};
    const float Bob=3*FMath::Sin(Clock*3);
    for(const auto& B:Beams) if(B.Id==Id)
    {
        const auto G=Point(DX+B.X,BaseZ(Id)+B.Top);
        Box(G.X-B.Width/2,G.Y,B.Width,15,Ink);
        Box(G.X-B.Width/2,G.Y,B.Width,3,Gold);
        for(int32 S:{-1,1})
        {
            const float U=G.X+S*(B.Width/2-10);
            Stroke(U,G.Y-700,U,G.Y,Steel,1);
            Box(U-2,G.Y+5,4,4,Cream);
        }
    }
    DrawField(Id);
    DrawTrials(Id);
    if(Id==4 || Id==30)
    {
        for(int32 K=0;K<15;++K)
        {
            const int32 GX=-490+K*63;
            const auto G=At(GX,0);
            for(int32 S:{-1,1}) Stroke(G.X-11,G.Y+5+S*4,G.X+7,G.Y+2+S*4,Ink,3);
        }
    }
    for(int32 I=0;I<Edges;++I)
    {
        const auto& L=Links[I];
        if(!L.Touches(Id) || Corridor(L)) continue;
        const auto G=At(L.At(Id),0);
        if(L.Kind==EDoor::Cracked && !Run.Unlocked[I])
        {
            Stroke(G.X-8,G.Y,G.X+4,G.Y-32,Gold,2);
            Stroke(G.X+4,G.Y-32,G.X-9,G.Y-42,Gold,2);
            Stroke(G.X-9,G.Y-42,G.X+5,G.Y-63,Gold,1);
        }
        else if(Shaft(L))
        {
            const bool Open=Run.CanEnter(I);
            if(!Open) continue;
            const int32 Dir=Rooms[L.Other(Id)].Row>R.Row?1:-1;
            const float U=G.X, V=G.Y;
            const bool Ladder=L.Kind==EDoor::Ladder || L.Kind==EDoor::Cracked;
            const uint32 Tone=(IsSideRoom(L.A) || IsSideRoom(L.B))?Ice:Gold;
            const float Rail=Ladder?23.f:49.f;
            for(int32 Side:{-1,1})
            {
                const float A=U+Side*Rail;
                const float End=Dir>0?V+235:V-810;
                Stroke(A,V,A,End,Ink,5);
                Stroke(A,V,A,End,Tone,1);
                Box(A-3,V-5,6,6,Tone);
            }
            if(Ladder)
                for(int32 J=1;J<=(Dir>0?10:34);++J)
                    Stroke(U-Rail,V+Dir*J*23,U+Rail,V+Dir*J*23,Tone,2);
            Box(U-60,V-6,120,10,Ink);
            Box(U-60,V-6,120,3,Tone);
            const float Mark=V-214+(Open?Bob:0);
            if(Open)
            {
                for(int32 J=0;J<2;++J) for(int32 Side:{-1,1})
                {
                    const float Tip=Mark+Dir*J*10;
                    Stroke(U,Tip,U+Side*11,Tip-Dir*7,Ink,5);
                    Stroke(U,Tip,U+Side*11,Tip-Dir*7,Tone,2);
                }
            }
            else
            {
                Box(U-8,Mark-4,16,13,Steel);
                Box(U-3,Mark,6,6,Gold);
                Stroke(U-5,Mark-4,U,Mark-12,Gold);
                Stroke(U,Mark-12,U+5,Mark-4,Gold);
            }
        }
        else if(L.Kind==EDoor::Sluice && Id>=CoreRooms)
        {
            const bool Open=Run.Unlocked[I];
            for(int32 J=-2;J<=2;++J)
            {
                const float V=G.Y-(Open?159:0);
                Stroke(G.X+J*15,V,G.X+J*15,V-181,Steel,5);
                Stroke(G.X+J*15+2,V,G.X+J*15+2,V-181,Gold,1);
            }
            if(Run.CanEnter(I)) Flare(G.X,G.Y-104+Bob,19,Gold);
        }
        else if(Id==Run.Room && (Run.CanEnter(I) || (L.Kind==EDoor::Seal && L.A==Id)))
        {
            const float U=G.X, V=G.Y-127+Bob;
            for(int32 D:{-1,1})
            {
                Stroke(U,V-13,U+D*7,V,Cream,1.6f);
                Stroke(U,V+13,U+D*7,V,Cream,1.6f);
            }
            Box(U-1.5,V-1.5,3,3,Cream);
        }
    }
    if(R.Fire!=None)
    {
        const auto F=At(R.Fire,0);
        Icon(7,F.X-28,F.Y-60+Bob*.6f,58);
    }
    if(!Run.Looted[Id] && R.Cache!=None)
    {
        const auto F=Point(DX+R.Cache,CacheHeight(Id)+46);
        Icon(R.Find==EFind::Score?6:R.Find==EFind::Relic?3:int32(R.Find),F.X-18,F.Y-18+Bob,36);
        Stroke(F.X-5,F.Y-26+Bob,F.X+5,F.Y-26+Bob,Gold,1);
        Stroke(F.X,F.Y-33+Bob,F.X,F.Y-19+Bob,Cream,1);
    }
    if(Id!=Run.Room && !Run.Slain[Id] && R.Beast!=None)
    {
        const auto B=At(BeastPosition(Id),0);
        Icon(0,B.X-52,B.Y-100+Bob,104);
    }
}
void ACastleHUD::PaintWorld()
{
    const int32 Id=Run.Room;
    const auto& R=Rooms[Id];
    const FVector2D P=Point(X(),Hero->GetActorLocation().Z);
    const float Unit=(Point(100,0).X-Point(0,0).X)/100;
    const float Bob=4*FMath::Sin(Clock*3);
    Weather();
    if(LiftEdge!=INDEX_NONE)
    {
        const float Shroud=FMath::Sin(PI*LiftTime);
        Box(0,0,1600,900,Ink,.42f*Shroud);
        for(int32 Side:{-1,1})
        {
            const float U=P.X+Side*71;
            Stroke(U,0,U,900,Ink,6);
            Stroke(U,0,U,900,Gold,1.5f);
            for(int32 K=-1;K<12;++K)
            {
                const float Z=K*90+FMath::Fmod(float(Hero->GetActorLocation().Z),90.f);
                Box(U-3,Z-4,6,8,Cream);
            }
        }
        DrawArmory(P,Unit);
        Box(P.X-83,P.Y+88,166,14,Ink);
        Box(P.X-83,P.Y+88,166,3,Gold);
        Ornament(P.X,P.Y+99,72,1);
        return;
    }
    for(int32 J=0;J<RoomCount;++J)
        if(AdjacentFloor(Id,J) && FMath::Abs(Rooms[J].Col-R.Col)<=1) DrawSite(J);
    if(FXTime>0 && Skill==2) PaintStrike(Unit);
    if(BeastHP>0 && Trial(Id)==ETrial::Watch) DrawWatch();
    else if(BeastHP>0 && R.Beast!=None)
    {
        const int32 Enemy=BeastPosition(Id);
        const auto B=Point(Enemy,Ground(Id,Enemy));
        if(Cycle>.12f && Cycle<1.03f)
        {
            const float Height=Cycle<.75f?4:58;
            Box(B.X-175*Unit,B.Y-6,350*Unit,5,0xf55053,.8f);
            for(int32 I=-5;I<=5;++I)
            {
                const float U=B.X+I*30*Unit;
                Stroke(U-9,B.Y,U,B.Y-Height,Rose,4);
                Stroke(U,B.Y-Height,U+6,B.Y,0xbf3356,4);
            }
        }
        Icon(0,B.X-52+HitFlash*66,B.Y-100+Bob,104,X()<Enemy);
        for(int32 J=0;J<3;++J) Box(B.X-33+J*23,B.Y-116,20,6,J<BeastHP?Rose:Steel);
    }
    DrawCrown();
    DrawGuardian();
    DrawArmory(P,Unit);
    if(Swing>0 && !Run.Gear.Equipped)
    {
        const float T=1-Swing/.34f;
        const int32 I=FMath::Clamp(int32(T*8),0,7);
        if(!Chibi && Slash)
        {
            const float K=Unit*90/92;
            DrawTexture(Slash,PadX+(P.X-176*K)*Scale,PadY+(P.Y-120*K)*Scale,352*K*Scale,240*K*Scale,
                (I+(Face<0?1:0))*.125f,0,Face*.125f,1);
        }
        if(T>.21f && T<.82f)
        {
            for(int32 J=0;J<14;++J)
            {
                const float A=T*3.45f-2.1f-J*.047f;
                Stroke(P.X+Face*157*Unit*FMath::Cos(A),P.Y+145*Unit*FMath::Sin(A),
                       P.X+Face*157*Unit*FMath::Cos(A+.055f),P.Y+145*Unit*FMath::Sin(A+.055f),J<6?Cream:Gold,7-J*.43f);
            }
        }
    }
    if(Pulse>0)
        for(int32 I=0;I<8;++I)
        {
            const float U=P.X+FMath::Sin(I*2.39f)*69,V=P.Y+Pulse*171-110-I*8;
            Box(U-2,V-7,4,14,Ice); Box(U-7,V-2,14,4,Cream);
        }
    if(Hurt>.73f) Box(0,0,1600,900,0xf11a37,.13f);
    if(NoticeTime>0)
    {
        Opacity=FMath::Min(1.f,NoticeTime*3);
        Label(Message,800,806,22,Cream,true);
        Ornament(800,843,165,.78f);
        Opacity=1;
    }
}
void ACastleHUD::PaintBook()
{
    Frame(264,126,1072,648);
    Label(TEXT("菲比的背包"),320,167,40,Gold);
    Label(Chapters[Chapter].Number,1170,178,22,Muted);
    const TCHAR* Tabs[]={TEXT("材料"),TEXT("武器"),TEXT("技能"),TEXT("遗物")};
    for(int32 I=0;I<4;++I)
    {
        Box(318+I*242,249,236,58,I==Tab?0x31414a:Night);
        if(I==Tab) Box(318+I*242,303,236,4,Gold);
        Label(Tabs[I],436+I*242,262,27,I==Tab?Gold:Muted,true);
    }
    if(Tab==1){ DrawGearPage(); return; }
    struct FItem { int32 Symbol; FString Name, Amount, Info, Hint; };
    TArray<FItem> Items;
    if(Tab==0)
    {
        for(int32 C=1;C<=5;++C) if(Run.Solved[Wing(C,3,8)])
            Items.Add({3,Proofs[C-1],TEXT("1"),Chapters[C].Name,FString::Printf(TEXT("王令物证   %d / 5"),Run.Evidence())});
        if(Run.Plumes()) Items.Add({5,TEXT("白塔羽片"),FString::FromInt(Run.Plumes()),TEXT("每一片都让治愈多恢复一点生命。"),TEXT("营火高台  ·  追忆")});
        if(Run.Thread) Items.Add({2,TEXT("金丝线"),FString::FromInt(Run.Thread),TEXT("从荆棘中抽出的金色细线。"),TEXT("材料  ·  采集或击败荆棘兽获得")});
        if(Run.Medal) Items.Add({3,TEXT("旧钟铜片"),FString::FromInt(Run.Medal),TEXT("边缘刻着褪色的音符。"),TEXT("材料  ·  旧村遗物")});
        for(int32 J=0;J<RoomCount;++J) if(Run.Looted[J] && Rooms[J].Find==EFind::Score)
            Items.Add({6,FString::Printf(TEXT("乐章《%s》"),Chapters[Rooms[J].Chapter].Song),TEXT("1"),Chapters[Rooms[J].Chapter].Name,TEXT("应答  ·  已记录")});
    }
    if(Tab==3)
        for(int32 I=OriginalRooms;I<RoomCount;++I) if(Run.Looted[I] && Rooms[I].Find==EFind::Relic)
            Items.Add({3,Rooms[I].Name,TEXT("1"),Tales[Rooms[I].Chapter][District(I)].Name,
                FString(Chapters[Rooms[I].Chapter].Number)+TEXT("  ·  支路遗物")});

    if(Tab==2)
    {
        Items.Add({1,TEXT("治愈"),FString::Printf(TEXT("%d/3"),Run.Charges),FString::Printf(TEXT("恢复 %d 点生命，消耗 1 次治愈。"),40+Run.Plumes()),TEXT("白露补充 1 次，篝火补满")});
        if(Run.Gear.Has(Sun)) Items.Add({5,TEXT("踏光"),TEXT("被动"),TEXT("跳起后，还能借光升高一次。"),TEXT("白塔守望者  ·  永久")});
        if(Run.Gear.Has(Yew)) Items.Add({5,TEXT("穿风"),TEXT("主动"),TEXT("朝面前疾行，落地后再度借力。"),TEXT("无声猎王  ·  永久")});
        if(Run.Looted[11]) Items.Add({5,TEXT("静水守护"),TEXT("被动"),TEXT("受到攻击时消耗 15 魔力，抵挡 10 点伤害。"),TEXT("魔力不足时失效")});
    }
    Box(719,337,2,295,Steel);
    if(Items.IsEmpty())
    {
        Icon(2,754,375,92);
        Label(Tab==3?TEXT("尚未发现遗物"):TEXT("尚未获得材料"),800,488,28,Cream,true);
    }
    else
    {
        Row=FMath::Clamp(Row,0,Items.Num()-1);
        for(int32 I=FMath::Max(0,Row-3);I<FMath::Min(Items.Num(),FMath::Max(4,Row+1));++I)
        {
            const int32 Y=342+(I-FMath::Max(0,Row-3))*78;
            Box(318,Y,368,76,I==Row?Steel:Ink);
            if(I==Row) Box(318,Y,4,76,Gold);
            Icon(Items[I].Symbol,337,Y+10,54);
            Label(Items[I].Name,407,Y+22,24,I==Row?Cream:Muted);
            Label(Items[I].Amount,633,Y+25,20,Gold,true);
        }
        const auto& Item=Items[Row];
        Icon(Item.Symbol,941,336,114);
        Label(Item.Name,998,465,29,Gold,true);
        Label(Item.Info,998,531,22,Cream,true);
        Label(Item.Hint,998,577,21,Ice,true);
    }
    Box(318,670,962,2,Rim);
    Ornament(800,709,134,.75f);
}
void ACastleHUD::PanMap(int32 Step)
{
    int32 Next=MapFocus;
    for(int32 I=0;I<RoomCount;++I) if(Run.OnMap(I))
    {
        const int32 X=MapCol(I);
        if((X-MapFocus)*Step>0 && (Next==MapFocus || (Next-X)*Step>0)) Next=X;
    }
    MapFocus=Next;
}

void ACastleHUD::PaintMap()
{
    Frame(114,104,1372,692);
    const int32 Id=Run.Room;
    const int32 Current=Rooms[Id].Chapter;
    Label(Chapters[Current].Name,170,134,36,Gold);
    const FString Area=Id<CoreRooms?FString(Rooms[Id].Name):
        FString(Tales[Current][District(Id)].Name)+(SiteOf(Id)==0?TEXT(""):FString(TEXT("  /  "))+SiteName(Id));
    Label(Area,1180,143,25,Cream,true);
    Box(170,201,1260,1,Rim);

    // The full strip and the readable close-up use exactly the same fog of war.
    int32 Left=MapCol(Id),Right=Left;
    for(int32 I=0;I<RoomCount;++I) if(Run.OnMap(I))
    {
        Left=FMath::Min(Left,MapCol(I));
        Right=FMath::Max(Right,MapCol(I));
    }
    const int32 Count=FMath::Min(9,Right-Left+1);
    const int32 First=FMath::Clamp(MapFocus-4,Left,Right-Count+1);
    auto DrawStrip=[&](bool Small)
    {
        const float DX=Small?FMath::Min(45.f,1180.f/(Right-Left+1)):FMath::Min(191.f,1230.f/Count);
        const float DY=Small?13:78;
        const float Middle=Small?(Left+Right)*.5f:First+(Count-1)*.5f;
        const float W=DX*.402f,H=Small?5:26;
        auto Visible=[&](int32 I)
        {
            return Run.OnMap(I) && (Small || (MapCol(I)>=First && MapCol(I)<First+Count));
        };
        auto Pos=[&](int32 I)
        {
            return FVector2D(800+DX*(MapCol(I)-Middle),(Small?642:407)+DY*(MapRow(I)-1));
        };
        if(Small)
        {
            const float U=800+DX*(First-Middle-.5f);
            Box(U,610,Count*DX,64,Gold,.09f);
            Box(U,673,Count*DX,2,Gold);
        }
        for(int32 I=0;I<Edges;++I)
        {
            const auto& L=Links[I];
            if(!Run.OnMapEdge(I) || !Visible(L.A) || !Visible(L.B)) continue;
            const auto A=Pos(L.A),B=Pos(L.B);
            const bool Side=IsSideRoom(L.A) || IsSideRoom(L.B);
            Stroke(A.X,A.Y,B.X,B.Y,Side?Ice:Gold,Small?1.5f:3.f);
            if(!Small && Shaft(L))
                for(int32 J=-1;J<=1;++J)
                    Stroke(A.X-5,(A.Y+B.Y)/2+J*6,A.X+5,(A.Y+B.Y)/2+J*6,Ice,2);
        }
        for(int32 I=0;I<RoomCount;++I) if(Visible(I))
        {
            const auto P=Pos(I);
            const bool Here=I==Id, Lit=I>=CoreRooms && Run.Cleared(I) && SiteOf(I)!=0;
            const uint32 Border=Here?Cream:IsSideRoom(I)?Ice:Lit?Gold:Rim;
            Box(P.X-W,P.Y-H,W*2,H*2,Border);
            if(Small)
            {
                if(Here) Box(P.X-2,P.Y-10,4,20,Cream);
                continue;
            }
            Box(P.X-W+2,P.Y-H+2,W*2-4,H*2-4,Here?0x755d47:Lit?0x313441:Night);
            const float FontSize=FMath::Min(23.f,(2*W-7)/FString(SiteName(I)).Len());
            Label(SiteName(I),P.X,P.Y-FontSize*.53f,FontSize,Here?Cream:Lit?Gold:Muted,true);
            if(!IsSideRoom(I) && SiteOf(I)>0 && SiteOf(I)<6 && (Mandatory(I)&(1<<SiteOf(I))))
                Flare(P.X,P.Y-H,8,Lit?Gold:Ice);
            if(Rooms[I].Fire!=None) Icon(7,P.X+W-15,P.Y-H-9,23);
            if(Here) Icon(5,P.X-W-9,P.Y-H-9,25);
        }
    };
    DrawStrip(false);
    if(Right-Left>=9) DrawStrip(true);
    Box(170,702,1260,1,Rim);
    Icon(5,176,733,27); Label(TEXT("当前位置"),211,733,20,Cream);
    Icon(7,340,733,27); Label(TEXT("篝火"),378,733,20,Cream);
    if(Run.OnMap(Wing(Current,0)))
        Label(FString::Printf(TEXT("圣龛    %d / 6"),Run.Lit(Current)),1218,733,21,Gold);
}
void ACastleHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Hero || !Canvas) return;
    Scale=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    PadX=(Canvas->SizeX-1600*Scale)/2;
    PadY=(Canvas->SizeY-900*Scale)/2;
    PaintWorld();
    if(Panel==EPanel::Play) { PaintVitals(); DrawCooldown(); Title(); }
    if(Panel!=EPanel::Play)
    {
        Box(0,0,1600,900,Ink,Panel==EPanel::Story?.32f:.78f);
        if(Panel==EPanel::Bag) PaintBook();
        else if(Panel==EPanel::Story) DrawDialogue();
        else if(Panel==EPanel::Puzzle) DrawPuzzle();
        else PaintMap();
    }
#if !UE_BUILD_SHIPPING
    if(CheckGear) CheckArmory();
    else if(Verify) CheckPlay();
#endif
}
#if !UE_BUILD_SHIPPING
// Development-only traversal across all eight packaged map paths.
void ACastleHUD::CheckPlay()
{
    if(FPlatformTime::Seconds()<CaptureAt || FScreenshotRequest::IsScreenshotRequested()) return;
    CaptureAt=FPlatformTime::Seconds()+.31;
    auto Snap=[&](const TCHAR* Kind)
    {
        FString File=FString::Printf(TEXT("%s_%s.png"),Chapters[Chapter].Map,Kind);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("CastleCheck")/File,false,false);
    };
    UE_LOG(LogTemp,Display,TEXT("ChapterCheck %d step %d room %d z %.0f time %.1f thread %d"),
        Chapter,ProofStep,Run.Room,Hero->GetActorLocation().Z,TitleAge,Run.Thread);
    switch(ProofStep++)
    {
    case 0:
        if(TitleAge<1.f){ --ProofStep; return; }
        Snap(TEXT("Title"));
        break;
    case 1:
        if(TitleAge<4.4f){ --ProofStep; return; }
        Snap(TEXT("Play"));
        break;
    case 2:
        if(!Chapter){ Run.Collect(); Book(); RightTab(); }
        else Arrive(Chapters[Chapter].First+1,-60);
        break;
    case 3: if(!Chapter) Snap(TEXT("Bag")); break;
    case 4: if(!Chapter) Atlas(); else if(Chapter<6) Arrive(Chapter==1?5:Chapters[Chapter].Last+2,-60); break;
    case 5: Snap(Chapter==0?TEXT("Map"):TEXT("Interior")); break;
    case 6:
        if(!Chapter) Atlas();
        Arrive(Anchor(Chapter),610);
        ProofStep=30;
        break;
    case 30:
        Interact();
        ensureAlways(Run.Room==Wing(Chapter,0));
        Arrive(Wing(Chapter,0),-150);
        ProofStep=7;
        break;
    case 22:
    {
        const int32 A=Wing(Chapter,0,1);
        Arrive(A,-330);
        ProofStep=23;
        break;
    }
    case 23:
        Snap(TEXT("Landing"));
        break;
    case 24:
        Vertical(BranchStep(Chapter,0));
        ensureAlways(LiftEdge!=INDEX_NONE);
        break;
    case 25:
        Snap(TEXT("Lift"));
        break;
    case 26:
        if(LiftEdge!=INDEX_NONE){ --ProofStep; break; }
        ensureAlways(Run.Room==Wing(Chapter,0,7));
        Vertical(-BranchStep(Chapter,0));
        ensureAlways(LiftEdge!=INDEX_NONE);
        break;
    case 27:
        if(LiftEdge!=INDEX_NONE){ --ProofStep; break; }
        ensureAlways(Run.Room==Wing(Chapter,0,1));
        for(int32 J=0;J<RoomCount;++J)
            ensureAlways(!Run.OnMap(J) || Rooms[J].Chapter==Chapter);
        for(int32 J=0;J<Edges;++J)
            ensureAlways(!Run.OnMapEdge(J) || (Rooms[Links[J].A].Chapter==Chapter && Rooms[Links[J].B].Chapter==Chapter));
        if(Chapter==0)
        {
            for(int32 J=0;J<RoomCount;++J) if(Rooms[J].Chapter==Chapter) Run.Visited[J]=true;
            for(int32 J=0;J<Edges;++J)
                if(Rooms[Links[J].A].Chapter==Chapter && Rooms[Links[J].B].Chapter==Chapter) Run.Traversed[J]=true;
            Atlas();
        }
        break;
    case 28: if(Chapter==0) Snap(TEXT("BranchMap")); break;
    case 29:
        if(Chapter==0) Atlas();
        if(Chapter==1 || Chapter==4)
        {
            Arrive(Wing(Chapter,Chapter==1?5:2,13),0);
            Run.Looted[Run.Room]=Run.Solved[Run.Room]=true;
            ProofStep=51;
            break;
        }
        Arrive(Wing(Chapter,0,7+Branch(Chapter,0).ForkX),0);
        ProofStep=32;
        break;
    case 51:
        Interact();
        ensureAlways(Fighting && Guardian==(Chapter==1?Blood:Eclipse));
        break;
    case 52:
        Snap(TEXT("Rare"));
        break;
    case 53:
        if(Guardian)
        {
            BossHP=1;
            Face=1;
            Hero->SetActorLocation(FVector(Origin()+BossX-60,0,Ground(Run.Room,BossX)+92));
            Strike();
            ensureAlways(!Fighting && Run.Gear.Has(Chapter==1?Blood:Eclipse));
        }
        Arrive(Wing(Chapter,0,7+Branch(Chapter,0).ForkX),0);
        ProofStep=32;
        break;
    case 32:
        ensureAlways(Trial(Run.Room)==ETrial::Landing && HasField(Run.Room));
        if(!Chapter) Snap(TEXT("Fork"));
        ProofStep=34;
        break;
    case 34:
        Arrive(Wing(Chapter,0,13),0);
        break;
    case 35:
        Interact();
        ensureAlways(Panel==EPanel::Play && !Run.Looted[Run.Room]);
        for(int32 S:{7,9,10,11,12})
        {
            const int32 Id=Wing(Chapter,0,S);
            Run.Solved[Id]=Run.Slain[Id]=Run.Looted[Id]=true;
        }
        Run.Devices[Run.Room]=FieldGoal(Run.Room);
        Interact();
        ensureAlways(Panel==EPanel::Play);
        ensureAlways(Run.Looted[Run.Room] && Run.RelicCount()==Chapter+1+int32(Chapter>=1)+int32(Chapter>=4));
        ensureAlways(Run.MarksNeeded(Wing(Chapter,0,6))==Quota(Wing(Chapter,0,6))-1);
        // Reach the far bank, release its grate, then walk back through the same gate.
        for(int32 I=PreviousEdges;I<Edges;++I)
        {
            const auto& Link=Links[I];
            if(Rooms[Link.A].Chapter!=Chapter) continue;
            Arrive(Link.B,Link.At(Link.B));
            ensureAlways(!Run.CanEnter(I));
            Arrive(Link.A,Link.At(Link.A));
            Interact();
            ensureAlways(Run.Room==Link.B && Run.CanEnter(I) && Run.Traversed[I]);
            Arrive(Link.B,Link.At(Link.B));
            Interact();
            ensureAlways(Run.Room==Link.A);
        }
        if(Chapter==0)
        {
            Arrive(Wing(0,0,1),0);
            ProofStep=36;
            break;
        }
        Arrive(Wing(Chapter,0,2),0);
        ProofStep=8;
        break;
    case 36: case 37: case 38: case 39:
    {
        // Place above each ledge and let character movement resolve the landing.
        const int32 K=ProofStep-37;
        ensureAlways(Run.Lamps[Run.Room]==(1<<K)-1);
        const auto B=Flight(Run.Room,K);
        Hero->SetActorLocation(FVector(Origin()+B.X,0,BaseZ(Run.Room)+B.Top+105));
        break;
    }
    case 40:
        ensureAlways(Run.Lamps[Run.Room]==7);
        Interact();
        ensureAlways(Panel==EPanel::Play && Run.Cleared(Run.Room));
        Arrive(Wing(0,0,3),0);
        break;
    case 41:
        for(int32 K=0;K<3;++K)
        {
            const int32 Id=Run.Room;
            ensureAlways(Run.Waves[Id]==K && BeastHP==3);
            Hero->SetActorLocation(FVector(Origin()+BeastPosition(Id)-90,0,Ground(Id,0)+92));
            Face=1;
            if(K)
            {
                Cycle=.6f;
                Strike();
                ensureAlways(BeastHP==3);
            }
            Cycle=0;
            for(int32 N=0;N<3;++N) Strike();
        }
        ensureAlways(Run.Slain[Run.Room] && Run.Cleared(Run.Room));
        Arrive(Wing(0,0,3),0);
        ProofStep=44;
        break;
    case 44:
        ensureAlways(Panel==EPanel::Play && Run.Cleared(Run.Room));
        Arrive(Wing(Chapter,0,2),0);
        ProofStep=8;
        break;
    case 7:
        ensureAlways(!Run.Complete(Chapter));
        ensureAlways(FMath::Abs(Hero->GetActorLocation().Z-Ground(Run.Room,-150)-90)<6);
        Snap(TEXT("Wing"));
        ProofStep=Chapter==1?54:22;
        break;
    case 54:
        ensureAlways(Run.Gear.Has(Sun));
        Arrive(Wing(Chapter,0),-515);
        break;
    case 55:
        Hero->Jump();
        CaptureAt=FPlatformTime::Seconds()+.22;
        break;
    case 56:
        ensureAlways(Hero->GetCharacterMovement()->IsFalling());
        AirStep();
        Hero->StopJumping();
        ensureAlways(AirUsed);
        CaptureAt=FPlatformTime::Seconds()+.94;
        break;
    case 57:
        UE_LOG(LogTemp,Display,TEXT("SkyTest feather=%d feet=%.1f gravity=%.0f jump=%.0f"),Run.Feathers[Run.Room],
            Hero->GetActorLocation().Z-BaseZ(Run.Room)-90,Hero->GetCharacterMovement()->GetGravityZ(),Hero->GetCharacterMovement()->JumpZVelocity);
        ensureAlways(Run.Feathers[Run.Room]);
        ProofStep=22;
        break;
    case 8:
        for(int32 J=1;J<=5;++J)
            if(Trial(Wing(Chapter,0,J))==ETrial::Stars) Arrive(Wing(Chapter,0,J),0);
        NoticeTime=0;
        CaptureAt=FPlatformTime::Seconds()+.64;
        break;
    case 9:
        ensureAlways(int32(FieldKind(Run.Room))==Chapter);
        Snap(TEXT("Field"));
        if(Chapter==7) ProofStep=58;
        break;
    case 58:
    {
        const auto B=FieldStep(Run.Room,0);
        Hero->SetActorLocation(FVector(Origin()+B.X,0,BaseZ(Run.Room)+B.Top+92));
        Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        Interact();
        ensureAlways(Carry==0);
        Hero->SetActorLocation(FVector(Origin(),0,Ground(Run.Room,0)+92));
        break;
    }
    case 59:
        Snap(TEXT("Duet"));
        ProofStep=10;
        break;
    case 10:
    {
        // Exercise the live action handlers. Only movement between marked ledges is simulated.
        const int32 TestId=Run.Room;
        const auto K=FieldKind(TestId);
        const auto Place=[&](int32 J)
        {
            const auto Ledge=FieldStep(TestId,J);
            Hero->SetActorLocation(FVector(Origin()+Ledge.X,0,BaseZ(TestId)+Ledge.Top+92));
            Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            LastPerch=INDEX_NONE;
            FieldClock=0;
            ensureAlways(Perch()==J);
            StepField(0);
        };
        for(int32 I=0;I<6 && !Run.Cleared(TestId);++I)
        {
            const int32 J=K==EField::Beacon || K==EField::Spire?FieldOrder(TestId,I):I;
            if(K==EField::Mirror)
            {
                if((1+((TestId*19+District(TestId)*7)%63))&(1<<J)){ Place(J); Interact(); }
                continue;
            }
            if(!(FieldGoal(TestId)&(1<<J)) || (Run.Devices[TestId]&(1<<J))) continue;
            if(K==EField::Hearth)
            {
                Hero->SetActorLocation(FVector(Origin(),0,Ground(TestId,0)+92));
                Interact();
            }
            Place(J);
            if(K==EField::Sluice || K==EField::Duet) Interact();
            if(K==EField::Duet || K==EField::Shade) Place(5-J);
            if(K==EField::Pennant || K==EField::Shade) Strike();
        }
        ensureAlways(Run.Cleared(TestId) && Panel==EPanel::Play);
        UE_LOG(LogTemp,Display,TEXT("FieldTest %d completed=%d bits=%d"),Chapter,Run.Cleared(TestId),Run.Devices[TestId]);
        // Check the real altar handler with exactly the discounted number of marks.
        const int32 Shrine=Wing(Chapter,0,6);
        Arrive(Shrine,0);
        for(int32 S=1;S<=5;++S)
        {
            const int32 Id=Wing(Chapter,0,S);
            const bool Required=(Mandatory(Shrine)&(1<<S))!=0;
            Run.Slain[Id]=Run.Solved[Id]=Run.Looted[Id]=Required;
        }
        Run.Devices[Shrine]=FieldGoal(Shrine);
        Interact();
        ensureAlways(Panel==EPanel::Play && !Run.Cleared(Shrine));
        for(int32 S=1;S<=5 && Run.Missing(Shrine)!=INDEX_NONE;++S)
        {
            const int32 Id=Wing(Chapter,0,S);
            Run.Slain[Id]=Run.Solved[Id]=Run.Looted[Id]=true;
        }
        ensureAlways(Run.CompleteMarks(Shrine)==Quota(Shrine)-1);
        Interact();
        ensureAlways(Panel==EPanel::Story && Dialogue==5 && Run.Cleared(Shrine));
        if(Panel==EPanel::Story) Advance();
        Arrive(Wing(Chapter,3,8),0);
        for(int32 S:{7,9,10,11,12})
        {
            const int32 Id=Wing(Chapter,3,S);
            Run.Solved[Id]=Run.Slain[Id]=Run.Looted[Id]=true;
        }
        break;
    }
    case 11:
        Run.Devices[Run.Room]=FieldGoal(Run.Room);
        Interact();
        ensureAlways(Panel==EPanel::Puzzle);
        for(int32 J=0;J<Rounds(Run.Room) && Panel==EPanel::Puzzle;++J) FinishRound();
        break;
    case 12: Snap(TEXT("Trace")); break;
    case 13:
        ensureAlways(Panel==EPanel::Story);
        if(Panel==EPanel::Story) Advance();
        for(int32 D=0;D<Districts;++D) Run.Solved[Wing(Chapter,D,6)]=true;
        Arrive(Wing(Chapter,5,6),610);
        ProofStep=31;
        break;
    case 31:
        Interact();
        ensureAlways(Run.Room==Chapters[Chapter].Last);
        Arrive(Chapters[Chapter].Last,Chapter<6?619:0);
        ProofStep=14;
        break;
    case 14:
        Snap(TEXT("End"));
        break;
    case 15:
        if(Chapter!=6)
        {
            Interact();
            ensureAlways(Fighting && Guardian==Warden(Run.Room));
            if(Guardian)
            {
                BossHP=1;
                Face=1;
                Hero->SetActorLocation(FVector(Origin()+BossX-80,0,Ground(Run.Room,BossX)+92));
                Strike();
                ensureAlways(!Fighting && Run.Gear.Has(Warden(Run.Room)));
                Arrive(Chapters[Chapter].Last,Chapter<6?619:0);
                ProofStep=50;
                break;
            }
        }
        if(Chapter==6) ProofStep=16;
        [[fallthrough]];
    case 50:
        ProofStep=16;
        Interact();
        if(Chapter==6)
        {
            ensureAlways(Run.CanPersuade());
            Interact();
            for(int32 I=0;I<4;++I) Advance();
            ensureAlways(Fighting);
        }
        break;
    case 16:
        if(Chapter==7)
        {
            ensureAlways(Panel==EPanel::Puzzle && Board.Kind==ETrial::Hearing);
            Snap(TEXT("Hearing"));
            ProofStep=42;
        }
        else Snap(TEXT("Battle"));
        break;
    case 42:
        Choose();
        ensureAlways(Progress==1 && Run.Stages[49]==0);
        for(int32 K=0;K<UE_ARRAY_COUNT(Testimony);++K)
        {
            ensureAlways(Board.Kind==ETrial::Hearing);
            MoveCursor(Testimony[K],0);
            Choose();
            ensureAlways(Run.Stages[49]==2*K+1);
            FinishRound();
        }
        ensureAlways(Panel==EPanel::Story && Run.Solved[49]);
        break;
    case 43:
        Snap(TEXT("Dawn"));
        ProofStep=17;
        break;
    case 17:
        if(Chapter==6)
        {
            Run.Solved[Wing(5,3,8)]=false;
            ensureAlways(!Run.CanPersuade());
            Hero->SetActorLocation(FVector(Origin()+BossX-95,0,Ground(45,BossX)+92));
            Face=1;
            CastTime=1.4f;
            BossHP=1;
            Strike();
            ensureAlways(Dialogue==2 && !Run.Allied && !Fighting);
        }
        else ensureAlways(Chapter==7 && Run.Allied && Dialogue==4);
        break;
    case 18: if(Chapter==6) Snap(TEXT("Regret")); break;
    case 19:
        if(Chapter==6)
        {
            ShowPanel(EPanel::Story);
            Run.Solved[Wing(5,3,8)]=true;
            BossHP=1;
            Fighting=true;
            Strike();
            ensureAlways(Dialogue==3 && Run.Allied);
        }
        break;
    case 20: if(Chapter==6) Snap(TEXT("Accord")); break;
    case 21:
        if(Chapter==6){ for(int32 I=0;I<8;++I) Advance(); break; }
        [[fallthrough]];
    default: FPlatformMisc::RequestExit(false); Verify=false; break;
    }
}
#endif

void ACastleHUD::DrawTrials(int32 Id)
{
    const int32 Offset=Center(Id)-Origin();
    const auto T=Trial(Id);
    if(T==ETrial::Ascent)
    {
        for(int32 I=0;I<4;++I)
        {
            const auto B=Flight(Id,I);
            const auto P=Point(Offset+B.X,BaseZ(Id)+B.Top);
            Box(P.X-65,P.Y,130,14,Ink);
            Box(P.X-65,P.Y,130,3,Gold);
            Ornament(P.X,P.Y+8,54,.85f);
            if(I<3) Box(P.X-6,P.Y-16,12,12,(Run.Lamps[Id]&(1<<I))?Gold:Steel);
            for(int32 S:{-1,1}) Stroke(P.X+S*57,P.Y,P.X+S*57,P.Y-675,Steel,1);
        }
    }
    if(Id!=Run.Room || Panel==EPanel::Story) return;
    if(Fighting) return;
    const int32 Prize=Warden(Id);
    if(Prize && Prize!=Lyre && !Run.Gear.Has(Prize) && (Rare(Prize)?Run.Looted[Id]:Run.Complete(Chapter)))
    {
        const auto Seal=Point(0,Ground(Id,0)+206);
        Glow(Seal.X,Seal.Y,100,Arms[Prize].Color,.9f);
        Emblem(Prize,Seal.X,Seal.Y+6*FMath::Sin(Clock*2),.44f,0,1,true);
        if(Panel==EPanel::Play && FMath::Abs(X())<236)
            Label(FString(Rare(Prize)?TEXT("禁忌挑战  ·  "):TEXT("守关者  ·  "))+Arms[Prize].Owner,800,135,26,Arms[Prize].Color,true);
        return;
    }
    if(HasField(Id)) return;
    const int32 Spot=MemorySpot(Id);
    const int32 Altar=Spot==None?0:Spot;
    const auto P=Point(Altar,Ground(Id,Altar)+235);
    if(Spot!=None || T==ETrial::Rest || (Id==45 && !Fighting) || Id==49)
    {
        const uint32 Tint=Run.Solved[Id]?Gold:Ice;
        const float V=P.Y+5*FMath::Sin(Clock*2);
        for(int32 S:{-1,1})
        {
            Stroke(P.X-13,V,P.X,V+17*S,Tint,2);
            Stroke(P.X+13,V,P.X,V+17*S,Tint,2);
        }
        if(!Run.Solved[Id]) Box(P.X-3,V-3,6,6,Cream);
    }
    if(Id>=CoreRooms && FMath::Abs(X())<360 && Panel==EPanel::Play)
    {
        const TCHAR* Hint=T==ETrial::Ascent?TEXT("悬梁  ·  踏亮三盏灯，登顶取印"):
            Rooms[Id].Name;
        const FString Area=SiteOf(Id)==0?FString():FString(Tales[Chapter][District(Id)].Name)+TEXT("  ·  ");
        Label(Area+Hint,800,132,24,Gold,true);
    }
}

void ACastleHUD::DrawPuzzle()
{
    Frame(345,115,910,670);
    const ETrial T=Board.Kind;
    Label(FString::Printf(TEXT("%d   /   %d"),Run.Stages[Run.Room]+1,Rounds(Run.Room)),800,740,21,Gold,true);
    if(T==ETrial::Landing){ PaintLightPath(); return; }
    if(T==ETrial::Hearing)
    {
        Label(TEXT("黎明广场  ·  五地听证"),800,164,36,Gold,true);
        Label(Witnesses[Run.Stages[49]/2],800,283,24,Cream,true);
        Ornament(800,364,165,.85f);
        Label(TEXT("哪件物证能印证这段证言？"),800,411,24,Ice,true);
        for(int32 I=0;I<5;++I)
        {
            const int32 U=800+(I-2)*156;
            Box(U-73,500,146,88,Cursor==I?Gold:Rim);
            Box(U-70,503,140,82,Ink);
            Label(Proofs[I],U,528,24,Cursor==I?Gold:Muted,true);
        }
        if(Progress) Label(TEXT("这份记录与证言不符。再翻一翻。"),800,654,22,Rose,true);
        return;
    }
    if(T==ETrial::Archive)
    {
        Label(Instruments[Chapter],800,190,40,Gold,true);
        const TCHAR* Signs[][3]={{},{TEXT("春"),TEXT("夏"),TEXT("秋")},{TEXT("左"),TEXT("中"),TEXT("右")},
            {TEXT("风"),TEXT("水"),TEXT("管")},{TEXT("山"),TEXT("雪"),TEXT("灯")},{TEXT("轻"),TEXT("停"),TEXT("重")}};
        for(int32 I=0;I<6;++I)
            Label(Signs[Chapter][Board.Phrase[I]],575+I*90,345,34,I<Progress?Gold:Muted,true);
        for(int32 I=0;I<3;++I)
        {
            const int32 U=600+I*200;
            if(I==Cursor) Frame(U-73,482,146,120);
            Label(Signs[Chapter][I],U,518,45,I==Cursor?Gold:Muted,true);
        }
        Label(TEXT("照着旧痕，依次回应"),800,698,23,Ice,true);
        return;
    }
    Label(TrialName(T),800,152,38,Gold,true);
    const TCHAR* Stars[]={TEXT("触碰一星，四邻同变。让群星同时亮起"),TEXT("触碰一星，斜邻同变。让群星同时亮起"),
        TEXT("触碰一星，整行整列同变。让群星同时亮起"),TEXT("触碰一星，周围八星同变。让群星同时亮起")};
    const TCHAR* Rule=T==ETrial::Bells?(Board.Complement?TEXT("揭开两枚钟印，两数相加为九即可共鸣"):TEXT("揭开两枚同纹的钟印，让八对钟印相认")):
        T==ETrial::Stars?Stars[Board.Pattern]:
        TEXT("金色刻纹不可改动。每行每列填入一至四，各不重复");
    Label(Rule,800,224,24,Ice,true);
    const TCHAR* Marks[]={TEXT(""),TEXT("月"),TEXT("翼"),TEXT("雪"),TEXT("花"),TEXT("风"),TEXT("云"),TEXT("雨"),TEXT("日")};
    for(int32 I=0;I<16;++I)
    {
        const int32 U=632+112*(I%4),V=329+112*(I/4);
        const bool Focus=Cursor==I;
        Box(U-51,V-51,102,102,Focus?Gold:Rim);
        Box(U-49,V-49,98,98,Focus?0x414358:Night);
        if(Focus) Ornament(U,V+44,44,1);
        const int32 N=Board.Cells[I];
        if(T==ETrial::Stars)
        {
            for(int32 D=0;D<8;++D)
            {
                const float A=PI*.25f*D,R=D%2?14:29;
                Stroke(U,V,U+R*FMath::Cos(A),V+R*FMath::Sin(A),N?Gold:Steel,3);
            }
            Box(U-3,V-3,6,6,N?Cream:Rim);
        }
        else
        {
            const bool FaceUp=Board.Fixed[I] || I==Selected || Progress==I+1;
            const FString Mark=T==ETrial::Glass || (Board.Complement && FaceUp)?(N?FString::FromInt(N):FString()):FString(FaceUp?Marks[N]:TEXT("·"));
            Label(Mark,U,V-22,40,Board.Fixed[I]?Gold:Ice,true);
        }
    }
}

void ACastleHUD::DrawCrown()
{
    if(!Sovereign || (Run.Room!=45 && Chapter!=7)) return;
    const bool Ally=Chapter==7;
    const bool Fall=!Ally && Run.Confronted;
    const bool Play=Fighting && !Guardian && CastTime<1.22f;
    const bool Holding=Ally && !Fighting && FieldRoom==Run.Room && Carry>=0 &&
        HasField(Run.Room) && FieldKind(Run.Room)==EField::Duet;
    const auto Seat=Holding?FieldStep(Run.Room,Carry):FBeam{};
    const int32 Pos=Holding?Seat.X:Ally?FMath::Clamp(FMath::RoundToInt(X())-200,-600,600):BossX;
    const auto Feet=Point(Pos,Holding?BaseZ(Run.Room)+Seat.Top:Ground(Run.Room,Pos));
    const bool Flip=Pos<X();
    const float U=Fall?1451.f:Play?721.f:0.f;
    const float W=Fall?721.f:Play?714.f:719.f;
    const float H=Ally?193:260;
    const float Start=Feet.X-H*(Flip?.60f:.40f);
    // The violin bow crosses the empty upper corner of the idle cell.
    auto Strip=[&](float Top,float Height,float Width)
    {
        const float Left=Start+(Flip?H*(1-Width/W):0);
        DrawTexture(Sovereign,PadX+Left*Scale,PadY+(Feet.Y-H*.96f+H*Top)*Scale,H*Scale*Width/W,H*Scale*Height,
            (U+(Flip?Width:0))/2172.f,Top,(Flip?-Width:Width)/2172.f,Height,HitFlash>0?Dye(0xff91a2):FLinearColor::White);
    };
    if(!Fall && !Play){ Strip(0,.3f,609); Strip(.3f,.7f,W); }
    else Strip(0,1,W);
    if(!Fighting || Guardian) return;
    Label(TEXT("魔王    Fll"),800,55,29,Gold,true);
    Box(487,99,626,10,Ink);
    Box(490,102,620.f*BossHP/Arms[Lyre].Life,4,Rose);
    if(Play)
    {
        for(int32 I=0;I<(BossHP<=Arms[Lyre].Life*2/3?2:1);++I)
        {
            const int32 At=I?-TargetX:TargetX;
            const auto P=Point(At,Ground(45,At));
            Box(P.X-96,0,192,P.Y,Rose,CastTime>=1.1f?.68f:.16f);
            Box(P.X-96,P.Y-8,192,8,Rose);
            Box(P.X-1,0,2,P.Y*FMath::Min(1.f,CastTime/1.12f),Cream);
        }
        if(BossHP<=Arms[Lyre].Life/3) for(int32 J=0;J<5;++J)
        {
            const auto P=Point(Xs[J],Ground(45,Xs[J]));
            Box(P.X,P.Y-65,Xs[J+1]-Xs[J],65,Rose,.20f+CastTime*.18f);
        }
    }
}

void ACastleHUD::PaintLightPath()
{
    Label(TEXT("巡灯"),800,152,38,Gold,true);
    Label(TEXT("每盏灯只经过一次，最后抵达蓝星。沿原路可退回"),800,222,23,Ice,true);
    auto U=[](int32 I){ return 800+82*(I%5-2); };
    auto V=[](int32 I){ return 482+82*(I/5-2); };
    const auto& Path=PathBoard;
    const int32 Goal=Path.Solution[Path.Count-1];
    for(int32 I=0;I<25;++I)
    {
        if(!Path.Active[I]) continue;
        Box(U(I)-36,V(I)-36,72,72,I==Goal?Ice:Rim);
        Box(U(I)-33,V(I)-33,66,66,Ink);
        Box(U(I)-4,V(I)-4,8,8,Steel);
    }
    for(int32 K=0;K<Path.Length;++K)
    {
        const int32 I=Path.Trail[K];
        if(K>0) Stroke(U(Path.Trail[K-1]),V(Path.Trail[K-1]),U(I),V(I),Gold,5);
        Box(U(I)-7,V(I)-7,14,14,Gold);
        if(K==Path.Length-1)
        {
            Box(U(I)-16,V(I)-16,32,32,Gold);
            Box(U(I)-10,V(I)-10,20,20,Cream);
        }
    }
    for(int32 S:{-1,1})
    {
        Stroke(U(Goal)-18,V(Goal),U(Goal),V(Goal)+22*S,0x70ccff,4);
        Stroke(U(Goal)+18,V(Goal),U(Goal),V(Goal)+22*S,0x70ccff,4);
    }
}
