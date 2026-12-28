#include "CastleWatch.h"
#include "CastleHUD.h"
#include "PaperCharacter.h"

using namespace Castle;

int32 ACastleHUD::BeastPosition(int32 Id) const
{
    if(Trial(Id)!=ETrial::Watch) return Rooms[Id].Beast;
    const auto Plan=MakeWatch(Id,Run.Waves[Id],WatchTarget);
    return Id==Run.Room?Plan.Position(Cycle):Plan.Home;
}

bool ACastleHUD::WatchGuard() const
{
    if(Trial(Run.Room)!=ETrial::Watch || Frozen>0 || Skill==2 ||
       Run.Gear.Equipped==Hammer || (Run.Gear.Equipped==Yew && Skill==1)) return false;
    return MakeWatch(Run.Room,Run.Waves[Run.Room],WatchTarget).Guards(Cycle,X());
}

void ACastleHUD::StepWatch(float Dt)
{
    const int32 Id=Run.Room;
    const float HeroX=X();
    if(Cycle<=0)
    {
        WatchTarget=FMath::RoundToInt(HeroX);
        WatchHit=false;
    }
    const auto Plan=MakeWatch(Id,Run.Waves[Id],WatchTarget);
    const float End=FMath::Min(Cycle+Dt,Plan.Period());
    const float Above=float(Hero->GetActorLocation().Z)-90.f-Ground(Id,HeroX);
    // Sample fast-moving fronts on slow frames. A single cast cannot hit twice.
    if(!WatchHit && End>=Plan.Wind)
    {
        const float Start=FMath::Max(Cycle,Plan.Wind);
        const int32 Steps=FMath::Max(1,FMath::CeilToInt(60.f*(End-Start)));
        for(int32 I=0;I<=Steps;++I)
        {
            if(!Plan.Hits(Start+(End-Start)*I/Steps,HeroX,Above)) continue;
            WatchHit=true;
            Damage();
            if(Run.Room!=Id) return;
            break;
        }
    }
    Cycle=End>=Plan.Period()?0:End;
}

void ACastleHUD::DrawWatch()
{
    const int32 Id=Run.Room;
    const auto Plan=MakeWatch(Id,Run.Waves[Id],WatchTarget);
    const int32 Enemy=Plan.Position(Cycle);
    const auto OriginPoint=Point(0,Ground(Id,0));
    const float Unit=(Point(100,0).X-Point(0,0).X)/100;
    const float Mid=OriginPoint.X,FloorY=OriginPoint.Y;
    const float U=Mid+Enemy*Unit;
    const float Phase=Cycle-Plan.Wind;
    constexpr uint32 Family[]={0xffd27d,0x82f1ad,0xff9965,0x60dcff,0xb6edff,0xf2bcff,0xf793bc,0xf2e8b3};
    const uint32 Accent=Family[Rooms[Id].Chapter];
    constexpr uint32 Danger=0xff5071, Light=0xffedda, Ice=0x95deff;
    const bool Locked=Frozen>0;
    const bool Guarded=!Locked && Plan.Guards(Cycle,X());
    const float WindupRatio=FMath::Clamp(Cycle/Plan.Wind,0.f,1.f);
    const float Lift=Locked?0.f:3*FMath::Sin(Clock*3);
    const float V=FloorY-55+Lift;
    auto ScreenX=[&](float Pos){ return Mid+FMath::Clamp(Pos,-721.f,721.f)*Unit; };

    // A line across the floor is jumpable. Upright barbs mean leave the column.
    // For the two strings, preview the second only once the first has passed.
    for(int32 I=0;I<Plan.Lanes;++I)
    {
        const auto& Lane=Plan.Lane[I];
        if(Phase>=Lane.Delay+Lane.Length) continue;
        if(Plan.Move==EWatchMove::Strings && I && Phase<Plan.Lane[0].Length) continue;
        const bool Live=Lane.Live(Phase);
        const bool Tall=Lane.Height==EWatchHeight::Pillar;
        const bool Above=Lane.Height==EWatchHeight::High;
        const float Now=Lane.CenterAt(Phase);
        const float A=ScreenX(Now-Lane.Radius),B=ScreenX(Now+Lane.Radius);
        const float Begin=ScreenX(FMath::Min(Now,Lane.To)-Lane.Radius);
        const float End=ScreenX(FMath::Max(Now,Lane.To)+Lane.Radius);
        if(End-Begin<1) continue;
        const uint32 Hue=Locked?Ice:Danger;
        const float Height=Tall?394.f:Above?WatchCeiling+26:WatchJump;
        const float Base=FloorY-(Above?WatchCeiling*Unit:0.f);
        const float Top=FloorY-Height*Unit;
        const float Fill=FMath::Clamp(Cycle/(Plan.Wind+Lane.Delay),0.f,1.f);
        Box(Begin,Base-4,End-Begin,4,Hue,.78f);
        if(!Live)
        {
            Box(Begin,Top,End-Begin,Base-Top,Hue,.07f+.08f*Fill);
            Box(Begin,Base-3,(End-Begin)*Fill,2,Light,.85f);
            if(Lane.From!=Lane.To)
            {
                const float Dir=Lane.To>Lane.From?1.f:-1.f;
                for(float X0=Begin+17;X0<End-17;X0+=58)
                {
                    Stroke(X0-7*Dir,Base-22,X0+4*Dir,Base-15,Hue,2);
                    Stroke(X0-7*Dir,Base-8,X0+4*Dir,Base-15,Hue,2);
                }
            }
            if(Tall)
            {
                Stroke(A,Base,A,Top,Hue,1);
                Stroke(B,Base,B,Top,Hue,1);
                Stroke(A,Top,B,Top,Hue,1);
                if(Plan.Move==EWatchMove::Hail)
                    Flare((A+B)*.5f,Top+Fill*57,13+10*Fill,Ice);
                if(Plan.Move==EWatchMove::Roots)
                    for(float X0=A+7;X0<B;X0+=22)
                        Stroke(X0,Base,X0+7,Base-27*Fill,Accent,3);
            }
            continue;
        }
        if(B-A<1) continue;
        Box(A,Top,B-A,Base-Top,Hue,.29f);
        Ray(A,Base-6,B,Base-6,5,Hue);
        if(Tall)
        {
            Ray(A,Top,A,Base,4,Hue);
            Ray(B,Top,B,Base,4,Hue);
            const float Lean=Plan.Move==EWatchMove::Roots?15.f:0.f;
            for(float X0=A+14;X0<B-8;X0+=32)
            {
                Stroke(X0,Base,X0+Lean,Top,Accent,3);
                Stroke(X0+Lean,Top,X0+8,Top+31,Light,2);
            }
        }
        else
        {
            for(float X0=A+10;X0<B-9;X0+=35)
            {
                Stroke(X0-8,Base,X0,Top,Light,2);
                Stroke(X0,Top,X0+8,Base,Hue,3);
            }
        }
    }

    // Different silhouettes reinforce the tell without adding a button legend.
    const float S=float(Plan.Side);
    const float Charge=Phase<0?WindupRatio:Phase<Plan.Active?1.f:0.f;
    Glow(U,V,102,Accent,.25f+.35f*Charge);
    switch(Plan.Move)
    {
        case EWatchMove::Bell:
            Dial(U,FloorY,55+22*Charge,Clock*.6f,Accent,6,.19f);
            break;
        case EWatchMove::Roots:
            for(int32 I=0;I<4;++I)
            {
                const float H=V-30+I*18;
                Stroke(U-S*28,H,U-S*(65+I*4),H-35+I*12,Accent,3);
            }
            break;
        case EWatchMove::Lance:
            Ray(U-S*54,V+22,U+S*(75+36*Charge),V+22,5,Accent);
            for(int32 D:{-1,1})
                Stroke(U+S*(75+36*Charge),V+22,U+S*(48+36*Charge),V+22+D*9,Light,2);
            break;
        case EWatchMove::Tide:
            for(int32 I=0;I<2;++I) Dial(U,V+29+I*14,90-I*23,Clock*.47f,Accent,8,.22f);
            break;
        case EWatchMove::Hail:
            for(int32 D:{-1,1})
            {
                const float EndX=U+62*D;
                Stroke(U+24*D,V+5,EndX,V-62,Ice,4);
                Stroke(EndX,V-62,U+46*D,V+24,Accent,2);
            }
            break;
        case EWatchMove::Mirror:
            for(int32 D:{-1,1})
                Dial(U+59*D,V,23,Clock*.36f*D,Accent,4);
            break;
        case EWatchMove::Strings:
            for(int32 I=-2;I<=2;++I)
                Stroke(U-79,V+I*9+27,U+79,V+I*9-27,Accent,1.4f);
            break;
        case EWatchMove::Gate:
            for(int32 D:{-1,1})
            {
                const float Edge=U+D*(74-18*Charge);
                Stroke(Edge,V-36,Edge,V+42,Accent,3);
                Stroke(Edge,V-36,Edge-D*21,V-52,Light,2);
            }
            break;
    }

    Icon(0,U-52+HitFlash*66,V-45,104,X()<Enemy);
    if(Guarded || Locked)
    {
        for(int32 D:{-1,1})
        {
            const float Edge=U+D*51;
            Stroke(Edge,V-33,Edge,V+23,Ice,3);
            Stroke(Edge,V+23,U,V+55,Ice,3);
            Stroke(Edge,V-33,U,V-47,Ice,2);
        }
    }
    for(int32 I=0;I<3;++I)
    {
        Box(U-33+I*23,V-61,20,6,I<BeastHP?Danger:0x24303b);
        Box(U-16+I*12,V-77,8,8,I<=Run.Waves[Id]?Accent:0x24303b);
    }
}
