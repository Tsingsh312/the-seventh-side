#pragma once
#include "CoreMinimal.h"

namespace Tide
{
enum class EPhase : uint8 { Play, Resolve, Draft, Won, Lost };
enum class EGift : uint8 {
    Ember, Shell, Glass, Pearl, Ink, // die upgrades
    Twins, Seven, Steps, Short, Shore, // patterns
    Gap, Extra, Frost, Anchor, Quick, // rule changes
    Count
};
struct FGiftText {const TCHAR* Name; const TCHAR* Rule;};
inline constexpr FGiftText Gifts[]={
    {TEXT("余烬"),TEXT("朱红每次发动再造成 2 伤")},
    {TEXT("冰镜"),TEXT("湖蓝每次发动还造成 2 伤")},
    {TEXT("重影"),TEXT("紫晶再复制一次前技")},
    {TEXT("金箔"),TEXT("琥珀入链时额外获得 4 盾")},
    {TEXT("沉铁"),TEXT("黑金收尾时额外造成 4 伤")},
    {TEXT("复调"),TEXT("每次同点相连加 3 伤、2 盾")},
    {TEXT("暗礁"),TEXT("每次合七相连加 4 伤")},
    {TEXT("阶梯"),TEXT("每次相差一点相连加 2 伤")},
    {TEXT("短拍"),TEXT("只出两颗时加 4 伤、4 盾")},
    {TEXT("靠岸"),TEXT("每次近邻相连加 3 伤、3 盾")},
    {TEXT("跳音"),TEXT("差两点也能连，并加 3 伤")},
    {TEXT("长调"),TEXT("前三颗点数各异，可接第四颗")},
    {TEXT("潮痕"),TEXT("每 2 点溢出的盾转为 1 伤")},
    {TEXT("浮标"),TEXT("1、2 起手加 6 盾")},
    {TEXT("初潮"),TEXT("本回合不重掷，出手加 4 伤")}
};
inline constexpr const TCHAR* Skill[]={
    TEXT("琥珀  ·  下个技能翻倍"),TEXT("湖蓝  ·  4 盾"),TEXT("朱红  ·  4 伤"),
    TEXT("黑金  ·  2 伤  2 盾"),TEXT("紫晶  ·  复制前技")
};
enum class EFoe : uint8 { Ripple, Rust, Undertow, Mirror, Breaker, Mist, Bell, Deep };
struct FFoeText {const TCHAR* Name;const TCHAR* Rule;};
inline constexpr FFoeText Foes[]={
    {TEXT("涟漪"),TEXT("")},{TEXT("锈锚"),TEXT("同点破甲 4")},
    {TEXT("回流"),TEXT("合七减攻 5")},{TEXT("镜湖"),TEXT("同点激怒 +5")},
    {TEXT("浪尖"),TEXT("近邻减攻 5")},{TEXT("雾灯"),TEXT("1、2 起手破甲 5")},
    {TEXT("晚钟"),TEXT("三连以上攻 +4")},{TEXT("深潮"),TEXT("合七或同点破甲 5")}
};
struct FForecast
{
    int Hit=0, Shield=0, Incoming=0, Armor=0, Lost=0;
    bool Kill=false;
};
struct FRun
{
    static constexpr int MaxHp=18, Depth=5;
    static constexpr float Reach=5.5f;
    int Seed=0, Room=1, Hp=MaxHp, Enemy=0, MaxEnemy=0, Turn=1, Rolls=0;
    EPhase Phase=EPhase::Play;
    EFoe Foe=EFoe::Ripple;
    EGift Offers[3]={};
    TArray<EGift> Owned;
    TArray<int> Chain;
    FVector2D Pos[5]={};
    FForecast Last;
    bool Has(EGift Id) const {return Owned.Contains(Id);}
    const FFoeText& Rival() const {return Foes[int(Foe)];}
    void BeginRoom()
    {
        constexpr int Life[]={18,23,28,34,42};
        FRandomStream Stream(Seed ^ (Room*1013));
        Foe=Room==1?EFoe::Ripple:Room==Depth?EFoe::Deep:EFoe(1+(Room-2)*2+Stream.RandRange(0,1));
        Enemy=MaxEnemy=Life[Room-1];
        Turn=1; Rolls=0; Chain.Reset(); Phase=EPhase::Play;
    }
    void Start(int InSeed)
    {
        Seed=InSeed; Room=1; Hp=MaxHp; Owned.Reset(); BeginRoom();
    }
    int Intent() const
    {
        const int Attacks[][3]={{5,8,7},{7,10,6},{9,6,12},{7,12,10},{10,14,8}};
        return Attacks[Room-1][(Turn-1)%3]+2*FMath::Max(0,Turn-3);
    }
    bool Near(int A,int B) const {return FVector2D::DistSquared(Pos[A],Pos[B])<=Reach*Reach;}
    int Limit(TConstArrayView<int> V) const
    {
        if(Chain.Num()<3 || !Has(EGift::Extra)) return 3;
        const int A=V[Chain[0]],B=V[Chain[1]],C=V[Chain[2]];
        return A!=B && B!=C && C!=A?4:3;
    }
    bool CanAdd(int I,TConstArrayView<int> V) const
    {
        if(Phase!=EPhase::Play || !V.IsValidIndex(I) || V[I]==0 || Chain.Contains(I) || Chain.Num()>=Limit(V)) return false;
        if(Chain.IsEmpty()) return true;
        const int J=Chain.Last(), Diff=FMath::Abs(V[I]-V[J]);
        return Diff<=1 || V[I]+V[J]==7 || Near(I,J) || (Diff==2 && Has(EGift::Gap));
    }
    FForecast Preview(TConstArrayView<int> V) const
    {
        FForecast P;
        P.Incoming=Intent();
        bool Same=false, Seven=false, Close=false;
        int Previous=-1, Boost=1;
        for(int K=0;K<Chain.Num();++K){
            const int I=Chain[K];
            if(K){
                int J=Chain[K-1], Diff=FMath::Abs(V[I]-V[J]);
                if(Diff==0){Same=true;if(Has(EGift::Twins)){P.Hit+=3;P.Shield+=2;}}
                if(V[I]+V[J]==7){Seven=true;if(Has(EGift::Seven)) P.Hit+=4;}
                if(Near(I,J)){Close=true;if(Has(EGift::Shore)){P.Hit+=3;P.Shield+=3;}}
                if(Diff==1 && Has(EGift::Steps)) P.Hit+=2;
                if(Diff==2 && Has(EGift::Gap)) P.Hit+=3;
            }
            ++P.Hit;
            int SkillId=I==4?Previous:I;
            const int Times=Boost*(I==4 && Has(EGift::Glass)?2:1);
            Boost=1;
            switch(SkillId){
            case 0: Boost=2*Times;break;
            case 1: P.Shield+=4*Times; if(Has(EGift::Shell)) P.Hit+=2*Times;break;
            case 2: P.Hit+=(Has(EGift::Ember)?6:4)*Times;break;
            case 3: P.Hit+=2*Times;P.Shield+=2*Times;break;
            default:P.Hit+=Times;break; // echo opening
            }
            if(I==0 && Has(EGift::Pearl)) P.Shield+=4;
            Previous=SkillId;
        }
        const bool Low=!Chain.IsEmpty() && V[Chain[0]]<=2;
        if(!Chain.IsEmpty()){
            if(Chain.Last()==3 && Has(EGift::Ink)) P.Hit+=4;
            if(Chain.Num()==2 && Has(EGift::Short)){P.Hit+=4;P.Shield+=4;}
            if(Low && Has(EGift::Anchor)) P.Shield+=6;
            if(Rolls==1 && Has(EGift::Quick)) P.Hit+=4;
        }
        switch(Foe){
        case EFoe::Rust: P.Armor=Same?0:4;break;
        case EFoe::Undertow: if(Seven) P.Incoming-=5;break;
        case EFoe::Mirror: if(Same) P.Incoming+=5;break;
        case EFoe::Breaker: if(Close) P.Incoming-=5;break;
        case EFoe::Mist: P.Armor=Low?0:5;break;
        case EFoe::Bell: if(Chain.Num()>=3) P.Incoming+=4;break;
        case EFoe::Deep: P.Armor=Same||Seven?0:5;break;
        default:break;
        }
        if(Has(EGift::Frost)) P.Hit+=FMath::Max(0,P.Shield-P.Incoming)/2;
        P.Hit=FMath::Max(0,P.Hit-P.Armor);
        P.Kill=P.Hit>=Enemy;
        P.Lost=P.Kill?0:FMath::Max(0,P.Incoming-P.Shield);
        return P;
    }
    bool Commit(TConstArrayView<int> V)
    {
        if(Phase!=EPhase::Play || Rolls==0 || Chain.IsEmpty()) return false;
        Last=Preview(V);
        Enemy=FMath::Max(0,Enemy-Last.Hit); Hp=FMath::Max(0,Hp-Last.Lost);
        Phase=EPhase::Resolve;
        return true;
    }
    void Finish()
    {
        if(Phase!=EPhase::Resolve) return;
        if(Hp<=0){Phase=EPhase::Lost;return;}
        if(Enemy<=0){
            if(Room==Depth){Phase=EPhase::Won;return;}
            FRandomStream Stream(Seed ^ (Room*7321));
            for(int Group=0;Group<3;Group++){
                TArray<EGift> Choices;
                for(int Id=5*Group;Id<5*Group+5;++Id) if(!Has(EGift(Id))) Choices.Add(EGift(Id));
                Offers[Group]=Choices[Stream.RandRange(0,Choices.Num()-1)];
            }
            Phase=EPhase::Draft;
        }else{
            ++Turn; Rolls=0; Chain.Reset(); Phase=EPhase::Play;
        }
    }
    void Choose(int Index)
    {
        if(Phase!=EPhase::Draft || Index<0 || Index>3) return;
        if(Index==3) Hp=FMath::Min(MaxHp,Hp+7);
        else Owned.Add(Offers[Index]);
        ++Room; BeginRoom();
    }
};
}
