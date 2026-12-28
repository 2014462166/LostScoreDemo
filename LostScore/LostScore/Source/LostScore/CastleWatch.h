#pragma once
#include "CastleRoute.h"

namespace Castle
{
// Clock and hit geometry are independent of rendering, including for moving fronts.
// Each lane covers a ground interval, a tall strike, or the space above a standing hero.
enum class EWatchHeight : uint8 { Low, Pillar, High };
enum class EWatchMove : uint8 { Bell, Roots, Lance, Tide, Hail, Mirror, Strings, Gate };

inline constexpr float WatchJump=69.f;
inline constexpr float WatchCeiling=195.f;

inline float WatchMix(float A,float B,float T)
{
    return T<=0?A:T>=1?B:A+(B-A)*T;
}

struct FWatchLane
{
    float From=0, To=0, Radius=0, Delay=0, Length=0;
    EWatchHeight Height=EWatchHeight::Low;

    float CenterAt(float Phase) const { return WatchMix(From,To,(Phase-Delay)/Length); }
    bool Live(float Phase) const { return Phase>=Delay && Phase<Delay+Length; }
    bool Hits(float Phase,float PlayerX,float Feet) const
    {
        if(!Live(Phase)) return false;
        if(Height==EWatchHeight::Low && Feet>WatchJump) return false;
        if(Height==EWatchHeight::High && Feet+180.f<WatchCeiling) return false;
        const float Gap=PlayerX-CenterAt(Phase);
        return Gap>=-Radius && Gap<=Radius;
    }
};

struct FWatchPlan
{
    EWatchMove Move{};
    int32 Wave=0, Side=1, Home=0, Lanes=0;
    float Poise=0, Land=0, Wind=0, Active=0, Recover=0;
    FWatchLane Lane[4]{};

    float Period() const { return Wind+Active+Recover; }
    int32 Position(float Time) const
    {
        if(Time>=Period()) return Home;
        if(Time<=Wind) return int32(WatchMix(float(Home),Poise,Time/Wind));
        if(Time<=Wind+Active) return int32(WatchMix(Poise,Land,(Time-Wind)/Active));
        return int32(WatchMix(Land,float(Home),(Time-Wind-Active)/Recover));
    }
    bool Hits(float Time,float PlayerX,float Feet) const
    {
        if(Time<Wind || Time>=Wind+Active) return false;
        for(int32 I=0;I<Lanes;++I)
            if(Lane[I].Hits(Time-Wind,PlayerX,Feet)) return true;
        return false;
    }
    bool Guards(float Time,float PlayerX) const
    {
        if(Time<.18f || Time>=Wind+Active) return false;
        const float Forward=(PlayerX-Position(Time))*Side;
        switch(Move)
        {
            case EWatchMove::Bell: return Wave!=0;
            case EWatchMove::Roots: return Forward>0 && Time<Wind;
            case EWatchMove::Lance: return Forward>0;
            case EWatchMove::Tide: return Forward>160 || Forward< -160;
            case EWatchMove::Hail: return Time<Wind;
            case EWatchMove::Mirror: return Forward<130 && Forward> -130;
            case EWatchMove::Strings: return Time>=Wind;
            case EWatchMove::Gate: return Time<Wind+Active*.68f;
        }
        return false;
    }
};

// TargetX is locked at the start of a cast. Retreating, crossing behind the enemy
// and waiting in the safe pocket must never cause the warning to track the player.
inline FWatchPlan MakeWatch(int32 Id,int32 Wave,int32 TargetX)
{
    using H=EWatchHeight;
    FWatchPlan P;
    P.Wave=Wave;
    P.Move=EWatchMove(Rooms[Id].Chapter);
    const bool BranchFight=SiteOf(Id)>=7;
    const int32 Variant=(District(Id)+SiteOf(Id)+Wave)%3;
    P.Home=Wave==0?0:((Id+Wave)%2?1:-1)*(286+38*Variant);
    P.Side=TargetX<P.Home?-1:1;
    const float S=float(P.Side), OriginX=float(P.Home);
    auto Limit=[](float Value){return Value< -545.f?-545.f:Value>545.f?545.f:Value;};
    P.Poise=Limit(OriginX+S*(26+Variant*9));
    P.Land=Limit(P.Poise-S*54);
    P.Recover=BranchFight?.85f:1.08f;
    auto Add=[&](float A,float B,float R,float Delay,float Time,H Height)
    {
        P.Lane[P.Lanes++]={A,B,R,Delay,Time,Height};
        if(Delay+Time>P.Active) P.Active=Delay+Time;
    };
    switch(P.Move)
    {
        case EWatchMove::Bell:
        {
            // The first bell is a low local slam. The echo reaches further out.
            P.Wind=1.16f;
            Add(P.Poise,P.Poise,153+Variant*17.f,0,.22f,H::Low);
            if(Wave>0)
            {
                const float Outer=P.Poise+S*(298+Variant*14);
                Add(Outer,Outer,78,.4f,.19f,H::Low);
                if(Wave==2) Add(2*P.Poise-Outer,2*P.Poise-Outer,78,.4f,.19f,H::Low);
            }
            break;
        }
        case EWatchMove::Roots:
        {
            // A snare sprouts at the locked footprint. The beast darts in to flank.
            P.Wind=1.06f;
            P.Land=Limit(TargetX-S*60);
            Add(float(TargetX),float(TargetX),85+9.f*Variant,.12f,.3f,H::Pillar);
            if(Wave) Add(TargetX+S*202,TargetX+S*202,58,.34f,.19f,H::Pillar);
            break;
        }
        case EWatchMove::Lance:
        {
            P.Wind=.94f;
            P.Poise=Limit(OriginX-S*62);
            P.Land=Limit(TargetX+S*(150+Variant*37));
            Add(P.Poise,P.Land,69,0,.58f-.06f*Wave,H::Low);
            break;
        }
        case EWatchMove::Tide:
        {
            // Inward movement opens a melee pocket between the two crests.
            P.Wind=.92f;
            const float Gap=118+Variant*22.f;
            for(float D:{-1.f,1.f}) Add(P.Poise+D*Gap,D*790,52,0,.92f-.07f*Wave,H::Low);
            break;
        }
        case EWatchMove::Hail:
        {
            P.Wind=1.10f;
            P.Poise=Limit(OriginX-S*97);
            Add(float(TargetX),float(TargetX),68,0,.18f,H::Pillar);
            for(float D:{-1.f,1.f})
            {
                const float At=TargetX+D*(232+Variant*34.f);
                Add(At,At,61,D==S?.27f:.51f,.18f,H::Pillar);
            }
            break;
        }
        case EWatchMove::Mirror:
        {
            // Both marked columns are fixed to the room's axis of symmetry.
            P.Wind=1.02f;
            P.Land=Limit(-P.Poise);
            const float MarkX=TargetX<0?-float(TargetX):float(TargetX);
            Add(MarkX,MarkX,77,0,.21f,H::Pillar);
            if(MarkX>77) Add(-MarkX,-MarkX,77,.17f,.21f,H::Pillar);
            if(Wave) Add(-S*342,-S*342,62,.44f,.17f,H::Pillar);
            break;
        }
        case EWatchMove::Strings:
        {
            // Alternate the order across rooms. A low string can be cleared by a
            // jump; under a high string the safe response is to stay grounded.
            P.Wind=.93f;
            const bool HighFirst=Variant!=0;
            Add(0,0,740,0,.14f,HighFirst?H::High:H::Low);
            Add(0,0,740,.98f,.15f,HighFirst?H::Low:H::High);
            P.Land=Limit(P.Poise+S*124);
            break;
        }
        case EWatchMove::Gate:
        {
            P.Wind=1.1f;
            const float Gap=117-Variant*12.f;
            for(float D:{-1.f,1.f}) Add(D*740,P.Poise+D*Gap,48,0,1.17f-.1f*Wave,H::Pillar);
            P.Land=P.Poise+S*21;
            break;
        }
    }
    P.Wind-=.045f*Wave+(BranchFight?.08f:0);
    return P;
}
}
