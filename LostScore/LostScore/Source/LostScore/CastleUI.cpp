#include "CastleHUD.h"
#include "Engine/Canvas.h"
#include "InputKeyEventArgs.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "PaperCharacter.h"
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
    const uint32 Tone[]={0xffc48d,0xc7eeae,0xff6a59,0xb6ebe9,0xe8faff,0xffe6a6,0xeee5ff};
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
        else if(Id==Run.Room && Run.CanEnter(I))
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
        Icon(R.Find==EFind::Score?6:int32(R.Find),F.X-18,F.Y-18+Bob,36);
        Stroke(F.X-5,F.Y-26+Bob,F.X+5,F.Y-26+Bob,Gold,1);
        Stroke(F.X,F.Y-33+Bob,F.X,F.Y-19+Bob,Cream,1);
    }
    if(Id!=Run.Room && !Run.Slain[Id] && R.Beast!=None)
    {
        const auto B=At(R.Beast,0);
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
    for(int32 J=0;J<RoomCount;++J)
        if(Rooms[J].Chapter==Chapter && Rooms[J].Row==R.Row && FMath::Abs(Rooms[J].Col-R.Col)<=1) DrawSite(J);
    if(BeastHP>0 && R.Beast!=None)
    {
        const auto B=Point(R.Beast,Ground(Id,R.Beast));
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
        Icon(0,B.X-52+HitFlash*66,B.Y-100+Bob,104,X()<R.Beast);
        for(int32 J=0;J<3;++J) Box(B.X-33+J*23,B.Y-116,20,6,J<BeastHP?Rose:Steel);
    }
    if(Swing>0)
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
    const TCHAR* Tabs[]={TEXT("材料"),TEXT("武器"),TEXT("技能")};
    for(int32 I=0;I<3;++I)
    {
        Box(318+I*322,249,316,58,I==Tab?0x31414a:Night);
        if(I==Tab) Box(318+I*322,303,316,4,Gold);
        Label(Tabs[I],476+I*322,262,27,I==Tab?Gold:Muted,true);
    }
    struct FItem { int32 Symbol; FString Name, Amount, Info, Hint; };
    TArray<FItem> Items;
    if(Tab==0)
    {
        if(Run.Thread) Items.Add({2,TEXT("金丝线"),FString::FromInt(Run.Thread),TEXT("从荆棘中抽出的金色细线。"),TEXT("材料  ·  采集或击败荆棘兽获得")});
        if(Run.Medal) Items.Add({3,TEXT("旧钟铜片"),FString::FromInt(Run.Medal),TEXT("边缘刻着褪色的音符。"),TEXT("材料  ·  旧村遗物")});
        for(int32 J=0;J<RoomCount;++J) if(Run.Looted[J] && Rooms[J].Find==EFind::Score)
            Items.Add({6,FString::Printf(TEXT("乐章《%s》"),Chapters[Rooms[J].Chapter].Song),TEXT("1"),Chapters[Rooms[J].Chapter].Name,TEXT("应答  ·  已记录")});
    }
    if(Tab==1) Items.Add({4,TEXT("骑士长剑"),TEXT("装备中"),TEXT("向面前挥剑，可以斩断脆弱的障碍。"),TEXT("近战攻击   ·   不消耗魔力")});
    if(Tab==2)
    {
        Items.Add({1,TEXT("治愈"),FString::Printf(TEXT("%d/3"),Run.Charges),TEXT("恢复 40 点生命，消耗 1 次治愈。"),TEXT("白露补充 1 次，篝火补满")});
        if(Run.Looted[11]) Items.Add({5,TEXT("静水守护"),TEXT("被动"),TEXT("受到攻击时消耗 15 魔力，抵挡 10 点伤害。"),TEXT("魔力不足时失效")});
    }
    Box(719,337,2,295,Steel);
    if(Items.IsEmpty())
    {
        Icon(2,754,375,92);
        Label(TEXT("尚未获得材料"),800,488,28,Cream,true);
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
        const auto& Selected=Items[Row];
        Icon(Selected.Symbol,941,336,114);
        Label(Selected.Name,998,465,29,Gold,true);
        Label(Selected.Info,998,531,22,Cream,true);
        Label(Selected.Hint,998,577,21,Ice,true);
    }
    Box(318,670,962,2,Rim);
    Ornament(800,709,134,.75f);
}
void ACastleHUD::PaintMap()
{
    Frame(145,135,1310,630);
    Label(Chapters[Chapter].Name,203,169,38,Gold);
    Label(FString(TEXT("所在位置   /   "))+Rooms[Run.Room].Name,1076,181,23,Cream);
    Box(204,235,1192,2,Rim);
    // Derive bounds only from discovered rooms. No ghost exits or room count.
    int32 MaxCol=0,MinRow=1,MaxRow=1;
    for(int32 I=0;I<RoomCount;++I) if(Run.Visited[I] && Rooms[I].Chapter==Chapter)
    {
        MaxCol=FMath::Max(MaxCol,Rooms[I].Col);
        MinRow=FMath::Min(MinRow,Rooms[I].Row);
        MaxRow=FMath::Max(MaxRow,Rooms[I].Row);
    }
    auto MapPoint=[=](int32 I)
    {
        return FVector2D(800+196*(Rooms[I].Col-MaxCol*.5f),448+123*(Rooms[I].Row-(MinRow+MaxRow)*.5f));
    };
    for(int32 I=0;I<Edges;++I) if(Run.Traversed[I] && Rooms[Links[I].A].Chapter==Chapter && Rooms[Links[I].B].Chapter==Chapter)
    {
        const auto A=MapPoint(Links[I].A), B=MapPoint(Links[I].B);
        Stroke(A.X,A.Y,B.X,B.Y,Rim,6);
        Stroke(A.X,A.Y,B.X,B.Y,Gold,2);
    }
    for(int32 I=0;I<RoomCount;++I) if(Run.Visited[I] && Rooms[I].Chapter==Chapter)
    {
        const auto P=MapPoint(I);
        const bool Here=I==Run.Room;
        Box(P.X-83,P.Y-34,166,68,Here?Gold:Rim);
        Box(P.X-80,P.Y-31,160,62,Here?0x47435b:Ink);
        Label(Rooms[I].Name,P.X,P.Y-14,23,Here?Gold:Cream,true);
        if(Rooms[I].Fire!=None) Icon(7,P.X+54,P.Y-49,30);
        if(Here) Icon(5,P.X-86,P.Y-50,34);
    }
    Box(204,659,1192,2,Rim);
    Icon(5,207,692,32); Label(TEXT("当前位置"),251,694,22,Cream);
    Icon(7,406,692,32); Label(TEXT("篝火"),451,694,22,Cream);
}
void ACastleHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Hero || !Canvas) return;
    Scale=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    PadX=(Canvas->SizeX-1600*Scale)/2;
    PadY=(Canvas->SizeY-900*Scale)/2;
    PaintWorld();
    if(Panel==EPanel::Play) { PaintVitals(); Title(); }
    if(Panel!=EPanel::Play)
    {
        Box(0,0,1600,900,Ink,.78f);
        if(Panel==EPanel::Bag) PaintBook();
        else PaintMap();
    }
#if !UE_BUILD_SHIPPING
    if(Verify) CheckPlay();
#endif
}
#if !UE_BUILD_SHIPPING
// Development-only traversal across all seven packaged map paths.
void ACastleHUD::CheckPlay()
{
    if(FPlatformTime::Seconds()<CaptureAt || FScreenshotRequest::IsScreenshotRequested()) return;
    CaptureAt=FPlatformTime::Seconds()+.85;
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
        Arrive(Chapters[Chapter].Last,619);
        break;
    case 7: Snap(TEXT("End")); break;
    case 8:
        if(Chapter<6){ Interact(); break; }
        [[fallthrough]];
    default: FPlatformMisc::RequestExit(false); Verify=false; break;
    }
}
#endif
