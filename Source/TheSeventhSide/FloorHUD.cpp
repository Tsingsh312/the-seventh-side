#include "AfterHoursMode.h"
#include "CombatPaint.h"
#include "FloorHeroes.h"
#include "RivalDice.h"
#include "FloorGear.h"
#include "Engine/Texture2D.h"

namespace DiceTable::GearArt{void DrawItem(FCombatPaint& B,FVector2D At,float Size,int32 Id);}

void AAfterHoursHUD::DrawFloor(AAfterHoursMode& G)
{
    using namespace DiceTable;
    using A=EFloorAction;
    using I=ECombatIcon;
    using P=FVector2D;
    using C=FLinearColor;
    auto& F=G.Floor;
    const auto& R=F.Route;
    if(!IconSheet) IconSheet=CombatIcons();
    FCombatPaint B(Canvas);
    if(B.L.S<=0) return;
    F.Hits.Reset();
    if(!G.bHelp && !F.bBag && R.IsMap()){DrawRoomMap(G);return;}
    if(!G.bHelp && F.View.Slot>=0){DrawDisplay(G);return;}
    if(!G.bHelp && F.Screen()!=EDesk::None){DrawDesk(G);return;}
    if(G.ResetHeld>.03f && G.ResetHeld<1.f){
        B.Bar({0,738},235,50,B.Ink,25);
        B.Ring({-91,738},13,G.ResetHeld,B.Gold,3);
        B.Label(TEXT("长按 R 重新开始"),{15,738},18,B.Paper);
    }
    if(!G.bHelp && !F.bBag && R.bCombat){DrawCombat(G);return;}

    const C Gold=B.Gold, Paper=B.Paper, Jade=B.Ice, Muted=B.Mist;
    const C Shade(.002f,.009f,.017f,.87f);
    const I Crest=F.Hero==2?I::Lens:F.Hero==1?I::Wave:I::Beacon;
    const C Accent=F.Hero==1?Gold:Jade;
    const bool Overlay=G.bHelp;
    const int32 Offset=F.Page*FFloorPlay::PageSize;
    const int32 Count=FMath::Clamp(R.Options.Num()-Offset,0,FFloorPlay::PageSize);
    const bool Paged=F.PageCount()>1;
    TArray<FString> Lines;
    if(!Overlay && !R.bEnded) R.Note.ParseIntoArrayLines(Lines);
    const FString Flavor=Overlay || R.bEnded?FString():FString(R.Flavor());
    if(!Flavor.IsEmpty()) Lines.Add(Flavor);
    const float Header=148.f+Lines.Num()*28.f;
    const float Footer=Paged?83.f:38.f;
    const float Height=Overlay?704.f:R.bEnded?526.f:FMath::Min(700.f,Header+Count*81.f+Footer);
    const float Width=Overlay?966.f:R.bEnded?676.f:Count>3?919.f:700.f;
    const float Top=450-Height*.5f, Bottom=450+Height*.5f, Left=-Width*.5f;
    auto Control=[&](P At,float W,float H,A Action,int32 Index=0){
        const FFloorHit Item{B.Pt(At),P(W,H)*(.5*B.L.S),Action,Index};
        F.Hits.Add(Item);
        return Item.Contains(G.Pointer);
    };
    auto Ref=[&](P At,I Mark,int32 Value,C Tone){
        B.Mark(Mark,At-P(26,0),24,Tone);
        B.Number(Value,At+P(10,0),23,Tone);
    };
    auto DrawPages=[&](){
        if(!Paged) return;
        const float Row=Bottom-43;
        for(int D:{-1,1}){
            if(F.Page+D<0 || F.Page+D>=F.PageCount()) continue;
            const P At(D*100,Row);
            const bool Over=Control(At,60,41,A::Page,D);
            B.FloatingMark(I::Back,At,Over?24:20,Over?Gold:Paper,D<0?0.f:180.f);
        }
        B.Label(FString::Printf(TEXT("%d / %d"),F.Page+1,F.PageCount()),{0,Row},17,Muted);
    };

    DrawRect(Shade,0,0,Canvas->SizeX,Canvas->SizeY);
    const float Head=Top+54;
    B.Mark(I::Heart,{Left+52,Head},25,B.Red);
    B.Label(FString::Printf(TEXT("%d / 90"),R.HP),{Left+119,Head},19,Paper,94);
    const P Right(-Left-(Overlay?96:62),Head);
    const bool Over=Control(Right,Overlay?122:70,48,Overlay?A::Back:A::Bag);
    B.FloatingMark(Overlay?I::Back:I::Die,Right-P(Overlay?30:13,Over?2:0),Over?27:24,Over?Gold:Paper);
    if(Overlay) B.FloatingLabel(TEXT("返回"),Right+P(14,Over?-2:0),19,Over?Gold:Paper,70);
    else{
        B.FloatingLabel(FString::FromInt(R.Bag.Num()),Right+P(7,Over?-2:0),20,Over?Gold:Paper,40,0);
        B.Coins(Right-P(98,0),21,Gold);
        B.FloatingLabel(FString::FromInt(R.Gold),Right-P(77,0),20,Gold,50,0);
    }
    const auto Heading=G.bHelp?FString(TEXT("对局规则")):R.Title;
    B.FloatingLabel(Heading,{0,Head},35,Paper,Width-363);
    if(G.bHelp){
        // The examples and the live table both look up a single role-specific payout.
        B.Mark(Crest,{-409,246},33,Accent);
        B.Label(FFloorHeroes::Name(F.Hero),{-377,246},22,Accent,160,0);
        B.Mark(I::Sword,{-119,246},26,Gold);
        B.Mark(I::Shield,{-46,246},26,Jade);
        for(int32 Line=0;Line<FFloorHeroes::ComboCount;Line++){
            const int32 Row=FFloorHeroes::Ranking[Line];
            const auto Example=FFloorHeroes::Example(Row);
            const float Y=292+Line*35;
            B.Label(FFloorHeroes::Label(Row),{-401,Y},19,Paper);
            for(int32 J=0;J<Example.Num();J++) B.Face(Example[J],{-342.+J*32.,Y},25,Paper);
            const auto Bonus=R.bCombat?F.Hand.ComboReward(R.Bag,F.Hero,Row,R.Gear):
                                       FFloorGear::ComboReward(F.Hero,Row,R.Gear);
            const int32 Attack=Bonus.Attack, Block=Bonus.Block;
            B.Label(Attack?FString::Printf(TEXT("+%d"),Attack):FString(TEXT("–")),{-119,Y},20,Attack?Gold:Muted);
            B.Label(Block?FString::Printf(TEXT("+%d"),Block):FString(TEXT("–")),{-46,Y},20,Block?Jade:Muted);
        }
        for(int32 Side:{0,1}){
            const float X=150.f+Side*176;
            B.Mark(Side?I::Shield:I::Sword,{X-52,246},34,Side?Jade:Gold);
            B.Label(Side?TEXT("防御骰"):TEXT("攻击骰"),{X+13,246},20,Paper,96);
        }
        B.Label(FString::Printf(TEXT("每轮从骰袋随机投 %d 颗，只计最高组合"),R.HandSize()),{238,290},20,Paper,400);
        B.Label(TEXT("五种点数带一对，散点和对子都算"),{238,320},17,Paper,400);
        B.Label(TEXT("击倒对手免受反击。改点在分数变高时触发"),{238,347},17,Muted,400);
        auto Binding=[&](const TCHAR* Name,const TCHAR* Key,float Y){
            B.Label(Name,{56,Y},18,Paper,183,0);
            B.Label(Key,{423,Y},18,Gold,185,1);
        };
        Binding(TEXT("投掷 / 重掷一次"),TEXT("Space"),387);
        Binding(TEXT("留住 / 放开"),TEXT("单击  ·  1–0"),429);
        Binding(TEXT("检视骰子"),TEXT("长按"),471);
        Binding(TEXT("出手"),TEXT("Enter"),513);
        Binding(TEXT("存档 / 读档"),TEXT("F5  /  F9"),555);
        if(R.bCombat){
            B.Label(R.EnemyName(),{-441,715},17,Muted,126,0);
            const auto Law=F.Law();
            if(Law!=ERivalLaw::None) B.Label(RivalLaw(Law).Rule,{76,715},16,Gold,350,0);
            else if(!R.bOldCast) B.Label(FRivalDie::Habit(R.Rival()),{76,715},16,Gold,350,0);
            // Identical dice share one print with a count, attack before guard.
            struct FPrint { FString Print; bool bGuard; int32 Count; };
            TArray<FPrint> Prints;
            for(int32 J=0;J<R.EnemyDice();J++){
                const FString Print=R.EnemyFaces(J);
                const bool bGuard=R.EnemyGuard(J);
                if(auto* Same=Prints.FindByPredicate([&](const FPrint& Old){return Old.Print==Print && Old.bGuard==bGuard;})) ++Same->Count;
                else Prints.Add({Print,bGuard,1});
            }
            const float Pitch=FMath::Min(196.f,776.f/FMath::Max(1,Prints.Num())), Tile=Pitch<180?18.f:21.f;
            for(int32 J=0;J<Prints.Num();J++){
                const auto& Shown=Prints[J];
                const P At(-296.+J*Pitch,715);
                const C Hue=Shown.bGuard?Jade:Gold;
                B.Label(FString::Printf(TEXT("%d×"),Shown.Count),At,17,Hue,30);
                for(int32 K=0;K<Shown.Print.Len();K++) B.Face(Shown.Print[K]-'0',At+P(24+K*(Tile+1.5),0),Tile,Hue);
            }
        }
        B.Label(TEXT("B   骰袋          G   装备          M   声音          H   界面          长按 R   重开          Esc   返回"),{0,Bottom-37},16,Muted,808);
        return;
    }
    if(R.bEnded){
        B.Mark(Crest,{0,Top+152},75,Accent);
        B.Label(FFloorHeroes::Name(F.Hero),{0,Top+219},24,Accent);
        const FString Result=FString::Printf(TEXT("第 %d 层    %d 站     ·     %d 胜"),R.Layer,R.TotalNodes(),R.Wins);
        B.Label(R.bWon?Result:Result+TEXT("     ·     ")+R.EnemyName(),{0,Top+266},19,Paper,Width-65);
        Ref({-132,Top+321},I::Sword,F.Damage,Gold);
        Ref({0,Top+321},I::Shield,F.Guarded,Jade);
        Ref({132,Top+321},I::Heart,F.Lost,B.Red);
        if(F.Claimed) B.Label(F.bSaveFailed?TEXT("无法写入收藏记录"):TEXT("已收藏   ")+FFloorDie(F.Claimed==1?35:20).Name(),
            {0,Top+372},18,Gold,Width-65);
        const P At(0,Bottom-96);
        const bool Again=Control(At,292,60,A::Restart);
        B.FloatingLabel(TEXT("再来一局"),At-P(0,Again?3:0),23,Again?Gold:Paper);
        B.Label(FString::Printf(TEXT("本局编号  %d"),F.Seed),{0,Bottom-35},16,Muted,Width-65);
        return;
    }

    B.Label(R.Progress(),{0,Top+100},17,Gold,Width-70);
    for(int32 J=0;J<Lines.Num();J++){
        const bool Aside=!Flavor.IsEmpty() && J==Lines.Num()-1;
        B.Label(Lines[J],{0,Top+139.+J*28.},Aside?16:19,Aside?Muted:Paper,Width-88);
    }
    const float Begin=Top+Header;
    const float End=Bottom-Footer;
    const float Step=FMath::Min((End-Begin)/FMath::Max(1,Count),81.f);
    const float First=.5f*(End+Begin)-.5f*(Count-1)*Step;
    const float Wide=Width-86;
    for(int32 J=0;J<Count;J++){
        const int32 Id=Offset+J;
        const float Y=First+J*Step;
        const float H=Step-8;
        const int32 Price=R.OptionPrice(Id);
        const bool Available=Price<=R.Gold;
        const bool Focus=Available && Control({0,Y},Wide,H,A::Choose,Id);
        const FString Detail=R.OptionInfo(Id);
        const C Tint=Focus?Gold:Available?Paper:Muted;
        if(Price || !Detail.IsEmpty()){
            const int32 Piece=R.OptionGear(Id);
            const double L=Left+(Piece<0?70:124)+(Focus?7:0);
            if(Piece>=0) GearArt::DrawItem(B,{Left+82.,Y},Focus?53:47,Piece);
            B.FloatingLabel(R.Options[Id],{L,Y-(Detail.IsEmpty()?0:12)},21,Tint,Wide-172,0);
            if(Price) B.FloatingLabel(FString::Printf(TEXT("%d 金币"),Price),{-Left-74,Y},20,
                Available?Gold:Muted,108,1);
            if(!Detail.IsEmpty()) B.Label(Detail,{L,Y+14},16,Muted,Wide-164,0);
        }else B.FloatingLabel(R.Options[Id],{Focus?7.:0.,Y},Count>4?20:23,Tint,Wide-36);
    }
    DrawPages();
}
