#include "AfterHoursMode.h"
#include "CombatPaint.h"
#include "FloorGear.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"

using namespace DiceTable;

namespace
{
void StoryCaption(FCombatPaint& B,const FString& Text,FVector2D At,float Em,float Alpha,float Limit)
{
    if(Text.IsEmpty() || Alpha<=0) return;
    const FVector2D P=B.Pt(At);
    float Units=0;
    for(TCHAR C:Text) Units+=C>=0x2E80?1.f:.52f;
    const float Px=B.L.S*FMath::Min(Em,Limit/FMath::Max(1.f,Units));
    for(int32 D:{4,3,2})
        for(int32 X:{-1,0,1})
            B.Pen.Title(Text,P.X+X*D*.6f*B.L.S,P.Y+D*B.L.S,Px,FLinearColor(0,0,0,.30f*Alpha),.5f);
    for(int32 X:{-1,1}) B.Pen.Title(Text,P.X+X*B.L.S,P.Y-B.L.S,Px,FLinearColor(0,0,0,.45f*Alpha),.5f);
    B.Pen.Title(Text,P.X,P.Y,Px,B.Paper.CopyWithNewOpacity(Alpha),.5f);
}

// Wrapped to at most two lines. Base is where the last one sits.
double Sentence(FCombatPaint& B,const FString& Text,double Base,float Em,float Alpha,float Limit)
{
    if(Text.IsEmpty()) return Base;
    const auto Lines=Story::Wrap(Text);
    const double Step=Em*1.45, Top=Base-Step*(Lines.Num()-1);
    for(int32 I=0;I<Lines.Num();++I) StoryCaption(B,Lines[I],{0,Top+Step*I},Em,Alpha,Limit);
    return Top;
}

float Breathe(const FStageShot& Shot)
{
    if(!Shot.Speaking()) return 0;
    const float D=Story::Seconds(Shot.Lines[Shot.Line]);
    return FMath::SmoothStep(0.f,.25f,Shot.LineAge)*(1-FMath::SmoothStep(D-.25f,D,Shot.LineAge));
}
}

void AAfterHoursHUD::DrawStory(AAfterHoursMode& G)
{
    FCombatPaint B(Canvas);
    const auto& V=G.StoryView;
    const auto& Shot=V.Shot;
    const auto& R=G.Floor.Route;
    G.Floor.Hits.Reset();
    if(V.bReveal){DrawReveal(G);return;}
    if(Shot.Kind==EShot::Chapter){
        if(Shot.Speaking()) Sentence(B,Shot.Lines[Shot.Line],752,29,Breathe(Shot),1080);
        const float Dip=G.ChapterDip();
        if(Dip>0){
            // The words stay over the black between two rooms.
            DrawRect(FLinearColor(0,0,0,Dip),0,0,Canvas->SizeX,Canvas->SizeY);
            if(Shot.Speaking()) Sentence(B,Shot.Lines[Shot.Line],752,29,Breathe(Shot),1080);
        }
    }else if(G.Opening>=0){
        // An ordinary opponent gets the name and one note on a fixed clock.
        const float T=G.Opening, End=AAfterHoursMode::OpeningHold, Start=V.bApproach?.30f:.08f;
        const float A=FMath::SmoothStep(Start,Start+.28f,T)*(1-FMath::SmoothStep(End,End+.44f,T));
        const bool Boss=R.Enemy==FFloorRoute::BossClass;
        const auto Words=Story::Words(EShot::Entrance,0,R.BossId);
        const FString Note=!Boss?FString(Story::Arrival(R.Enemy)):Words.Num()?Words[0]:FString();
        const double Top=Sentence(B,Note,749,24,A,1080);
        StoryCaption(B,Boss?FString(Story::BossTitle(R.BossId)):FString(Story::OpponentTitle(R.Enemy)),{0,Top-62},48,A,980);
    }else if(Shot.Kind==EShot::Entrance){
        const float Start=V.bApproach?.30f:.08f;
        const float Stay=Shot.Out<0?1.f:1-FMath::SmoothStep(Shot.Out,Shot.Out+.44f,Shot.Age);
        // The name holds still over the tallest of the sentences.
        int32 Rows=1;
        for(const auto& L:Shot.Lines) Rows=FMath::Max(Rows,Story::Wrap(L).Num());
        StoryCaption(B,Story::BossTitle(R.BossId),{0,687-35.*(Rows-1)},48,FMath::SmoothStep(Start,Start+.28f,Shot.Age)*Stay,980);
        if(Shot.Speaking()) Sentence(B,Shot.Lines[Shot.Line],749,24,Breathe(Shot),1080);
    }else if(Shot.Kind==EShot::World || Shot.Kind==EShot::Prologue || Shot.Kind==EShot::Ending){
        if(Shot.Speaking()) Sentence(B,Shot.Lines[Shot.Line],752,29,Breathe(Shot),1080);
    }else if(Shot.Kind==EShot::Fall){
        // The inverted table lands where captions usually sit.
        const double Y=R.BossId==7?448.:736.;
        if(Shot.Speaking()) Sentence(B,Shot.Lines[Shot.Line],Y,29,Breathe(Shot),1060);
        const float A=FMath::SmoothStep(.68f,1.f,Shot.Age)*
            (Shot.Out<0?1.f:1-FMath::SmoothStep(Shot.Out,Shot.Out+.3f,Shot.Age));
        StoryCaption(B,Story::Archive(V.Side),{0,Y+52},22,A*.9f,1040);
    }
    if(V.Fade>=0) DrawRect(FLinearColor(0,0,0,V.Black()),0,0,Canvas->SizeX,Canvas->SizeY);
}

void AAfterHoursHUD::DrawStoryCard(AAfterHoursMode& G)
{
    using P=FVector2D;
    using C=FLinearColor;
    using I=ECombatIcon;
    using A=EFloorAction;
    auto& F=G.Floor;
    const auto& V=G.StoryView;
    const auto& R=F.Route;
    const bool Won=R.bWon;
    FCombatPaint B(Canvas);
    const float Alpha=FMath::SmoothStep(0.f,.48f,V.CardAge);
    const float W=Canvas->SizeX*.5f,H=Canvas->SizeY;
    const double X=(Won?1.:-1.)*W/(2.*B.L.S);
    const float Width=FMath::Min(744.f,W/B.L.S-64.f);
    const C Accent=Won?B.Gold:C(.64f,.76f,.84f);
    auto Ink=[Alpha](C Tint){return Tint.CopyWithNewOpacity(Alpha);};
    F.Hits.Reset();
    DrawRect(C(.007f,.011f,.015f,Alpha),0,0,2*W,H);
    // QA can begin without passing through DrawHeroes.
    if(Posters.IsEmpty()){
        for(const TCHAR* Name:{TEXT("Priest.png"),TEXT("Captain.png"),TEXT("Witch.png"),TEXT("Home.png")})
            Posters.Add(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Posters")/Name));
    }
    if(Posters.IsValidIndex(F.Hero) && Posters[F.Hero]){
        const auto* Tex=Posters[F.Hero].Get();
        const P Size(Tex->GetSizeX(),Tex->GetSizeY());
        const double Zoom=FMath::Max(W/Size.X,H/Size.Y);
        const P UV(W/(Size.X*Zoom),H/(Size.Y*Zoom));
        constexpr double Hold[]={.62,.45,.40};
        const C Tint=Won?C(1,1,1,Alpha):C(.28f,.33f,.39f,Alpha);
        Canvas->K2_DrawTexture(Posters[F.Hero],P(Won?0:W,0),P(W,H),
            P((1-UV.X)*Hold[F.Hero],(1-UV.Y)*.16),UV,Tint);
    }
    auto Hit=[&](P At,float Wide,A Action,int32 Arg){
        if(Alpha<1.f) return false;
        const FFloorHit Item{B.Pt(At),P(Wide,58)*(.5*B.L.S),Action,Arg};
        F.Hits.Add(Item);
        return Item.Contains(G.Pointer);
    };
    B.Label(FFloorHeroes::Name(F.Hero),{X,74},24,Ink(Accent),Width);
    StoryCaption(B,Won?R.Title:FString(Story::LossTitle()),{X,145},56,Alpha,Width);
    const FString Closing=!V.Closing.IsEmpty()?V.Closing:
        FString(Won?Story::VictoryLine():Story::Defeat(F.Hero,R.Layer));
    const auto Rows=Story::Wrap(Closing);
    for(int32 I=0;I<Rows.Num();++I) StoryCaption(B,Rows[I],{X,208.+29*I},24,Alpha,Width);
    B.Label(R.EnemyName(),{X,286},24,Ink(Accent),Width);
    B.Label(FString::Printf(TEXT("第 %d 层    %d 站     ·     %d 胜    生命 %d"),R.Layer,R.TotalNodes(),R.Wins,R.HP),
        {X,330},20,Ink(B.Paper),Width);
    auto Metric=[&](double DX,I Icon,int32 Value,C Hue){
        B.Mark(Icon,{X+DX-26,377},24,Ink(Hue));
        B.Label(FString::FromInt(Value),{X+DX+18,377},23,Ink(Hue),86);
    };
    Metric(-139,I::Sword,F.Damage,B.Gold);
    Metric(0,I::Shield,F.Guarded,B.Ice);
    Metric(139,I::Heart,F.Lost,B.Red);
    if(Won && V.Fresh>0)
        B.Label(FString::Printf(TEXT("解锁 %d 种骰子"),V.Fresh),{X,419},19,Ink(B.Gold),Width);

    // Two columns, seven rows. Paging never truncates the last item or a duplicate.
    const int32 Count=R.Bag.Num()+R.Gear.Num();
    const int32 Pages=FMath::Max(1,(Count+13)/14);
    const int32 Page=FMath::Clamp(V.Page,0,Pages-1);
    B.Label(FString::Printf(TEXT("骰袋    %d 颗        装备    %d"),R.Bag.Num(),R.Gear.Num()),
        {X,463},19,Ink(Accent),Width);
    for(int32 J=0;J<14 && Page*14+J<Count;++J){
        const int32 K=Page*14+J;
        const bool Die=R.Bag.IsValidIndex(K);
        const FString Text=Die?R.Bag[K].Name():FString(FFloorGear::Name(R.Gear[K-R.Bag.Num()]));
        const P At(X+((J%2)-.5)*Width*.46,500.+(J/2)*28.);
        B.Label(Text,At,18,Ink(Die?B.Tier(FFloorDie::TierOf(R.Bag[K].Kind)):B.Mist),Width*.42f);
    }
    if(Pages>1){
        for(int32 D:{-1,1}) if(Page+D>=0 && Page+D<Pages){
            const P At(X+D*96,714);
            B.Mark(I::Back,At,22,Ink(Hit(At,65,A::Page,D)?Accent:B.Mist),D<0?0.f:180.f);
        }
        B.Label(FString::Printf(TEXT("%d / %d"),Page+1,Pages),{X,714},18,Ink(B.Mist));
    }
    if(F.Claimed) B.Label(F.bSaveFailed?FString(TEXT("无法写入收藏记录")):
        TEXT("已收藏   ")+FFloorDie(F.Claimed==1?35:20).Name(),{X,756},18,Ink(Accent),Width);
    const P Action(X,803);
    const bool Hot=Hit(Action,456,A::Restart,0);
    B.FloatingLabel(F.Trophy()?TEXT("纪念骰 · 下局第二战可选"):TEXT("再来一局"),
        Action-P(0,Hot?3:0),24,Ink(Hot?Accent:B.Paper),Width);
    B.Label(FString::Printf(TEXT("本局编号  %d"),F.Seed),{X,862},16,Ink(B.Mist),Width);
}
