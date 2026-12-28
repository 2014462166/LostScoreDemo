// Included in Castle after the room table. Stable bit positions in camp v5.
enum EArm : int32 { SteelSword, Sun, Yew, Spear, Tide, Frost, Orbit, Lyre, Blood, Eclipse, Hammer, ArmCount };
struct FArm
{
    const TCHAR *Name,*Owner,*Basic,*Minor,*Major;
    uint32 Color;
    int32 Reach,Power,Life;
    float Speed;
};
inline constexpr FArm Arms[]={
    {TEXT("骑士长剑"),TEXT("白塔"),TEXT("近身斩击 · 可击碎裂纹"),TEXT(""),TEXT(""),0xa2caff,159,1,0,.34f},
    {TEXT("日冕圣杖"),TEXT("白塔守望者"),TEXT("曦光 · 远距光束"),TEXT("烙日 · 标记敌人"),TEXT("天门 · 全场落光，消耗印记增伤"),0xffc462,670,2,18,.52f},
    {TEXT("风祷羽弓"),TEXT("无声猎王"),TEXT("逐风 · 远射距离越长越强"),TEXT("穿林 · 穿透护甲的追风箭"),TEXT("翠雨 · 全场箭雨并缠足"),0x57ffbd,1350,2,32,.44f},
    {TEXT("炽旗长枪"),TEXT("落日军团长"),TEXT("突刺 · 枪尖命中加倍"),TEXT("燃旗 · 贯穿并点燃"),TEXT("千军 · 正面长阵，引爆余火"),0xff733c,315,2,40,.48f},
    {TEXT("潮汐圣铃"),TEXT("沉钟侍祭"),TEXT("回声 · 环形音波"),TEXT("静水 · 抵消下一击"),TEXT("满潮 · 治疗并震退敌人"),0x5ddcff,345,2,48,.52f},
    {TEXT("冰霜剑"),TEXT("永冬执灯人"),TEXT("雪刃 · 击碎冻结增伤"),TEXT("凝霜 · 冻结敌人"),TEXT("极夜 · 全场冰棘并冻结"),0x99ffff,205,3,58,.42f},
    {TEXT("星轨轮刃"),TEXT("黄金占星官"),TEXT("弧轮 · 中距离回旋"),TEXT("卫星 · 召出三枚护星"),TEXT("星坠 · 引爆剩余护星"),0xd593ff,540,2,64,.4f},
    {TEXT("余音弦琴"),TEXT("魔王 Fll"),TEXT("拨弦 · 连续命中积蓄和弦"),TEXT("合奏 · 和弦转为治疗"),TEXT("终止式 · 全场和弦爆发"),0xff99cf,730,2,58,.42f},
    {TEXT("嗜血魔剑"),TEXT("殉血公爵"),TEXT("噬心 · 命中汲取生命"),TEXT("血契 · 献出生命换取狂热"),TEXT("红月 · 全场斩，残血更强"),0xff2959,225,3,98,.48f},
    {TEXT("蚀月镰"),TEXT("食星者"),TEXT("勾月 · 双向收割"),TEXT("虚相 · 短暂无敌并反斩"),TEXT("黑日 · 全场斩杀虚弱敌人"),0x9a72ff,280,3,124,.5f},
    {TEXT("破誓圣锤"),TEXT("王印化身"),TEXT("重击 · 破甲"),TEXT("震地 · 近身定身"),TEXT("无冠 · 双向地裂并获得护盾"),0xffdd8f,210,5,82,.68f}
};
static_assert(UE_ARRAY_COUNT(Arms)==ArmCount);
constexpr int32 Warden(int32 Id)
{
    if(Id==Wing(1,5,13)) return Blood;
    if(Id==Wing(4,2,13)) return Eclipse;
    const int32 C=Rooms[Id].Chapter;
    return Id!=Chapters[C].Last?0:C==7?Hammer:C+1;
}
constexpr bool Rare(int32 A){ return A==Blood || A==Eclipse; }
constexpr int32 Cost(int32 Skill){ return Skill==2?36:Skill==1?12:0; }
constexpr bool Radial(int32 A,int32 Skill)
{
    return A==Tide || A==Eclipse || (Skill>0 && (A==Orbit || A==Lyre || A==Hammer)) || (Skill==2 && A!=Spear);
}
constexpr int32 Range(int32 A,int32 Skill)
{
    if(!Skill) return Arms[A].Reach;
    if(Skill==2) return A==Spear?1150:1600;
    constexpr int32 Dist[]={0,900,1450,560,385,390,460,740,260,425,390};
    return Dist[A];
}
struct FArmory
{
    uint32 Owned=1;
    int32 Equipped=SteelSword;
    bool Has(int32 A) const { return A>=0 && A<ArmCount && (Owned&(1u<<A)); }
    bool Valid() const { return Has(0) && Has(Equipped) && Owned<(1u<<ArmCount); }
    bool Grant(int32 A)
    {
        if(A<=0 || A>=ArmCount || Has(A)) return false;
        Owned|=1u<<A;
        return true;
    }
    int32 At(int32 Row) const
    {
        for(int32 I=0;I<ArmCount;++I) if(Has(I) && Row--==0) return I;
        return INDEX_NONE;
    }
    int32 Count() const
    {
        int32 N=0;
        for(int32 I=0;I<ArmCount;++I) if(Has(I)) ++N;
        return N;
    }
};
