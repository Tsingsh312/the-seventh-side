#include "AfterHoursMode.h"
#include "CombatIcons.h"
#include "Engine/Texture2D.h"
#include "DiceText.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

void AAfterHoursHUD::DrawHUD()
{
    Super::DrawHUD();
    using namespace DiceTable;
    auto* G=GetWorld()->GetAuthGameMode<AAfterHoursMode>();
    if(!Canvas || !G || G->bHide || G->Dice.Num()!=(G->bFloor?AAfterHoursMode::RackSize:5)) return;
    if(G->bFloor){
        if(!IconSheet) IconSheet=CombatIcons();
        auto& F=G->Floor;
        if(F.bSelecting || F.bPaused){
            DrawHeroes(*G);
            return;
        }
        if(G->Opening>=0){
            if(FParse::Param(FCommandLine::Get(),TEXT("SceneShots"))) return;
            // Only the opponent's name, over the opening shot.
            const float T=G->Opening;
            const float Fade=FMath::SmoothStep(.10f,.45f,T)*(1-FMath::SmoothStep(AAfterHoursMode::OpeningHold+.25f,AAfterHoursMode::OpeningHold+.75f,T));
            FDiceText Pen(Canvas);
            const FLayout L(Canvas->SizeX,Canvas->SizeY);
            const FString Name=F.Route.EnemyName();
#if PLATFORM_MAC
            // Use the same fallback-capable HUD font as the combat health bar.
            Pen.Draw(Name,L.X,L.Y+252*L.S+2,52*L.S,FLinearColor(0,0,0,.8f*Fade),.5f);
            Pen.Draw(Name,L.X,L.Y+252*L.S,52*L.S,FLinearColor(1,.90f,.70f,Fade),.5f);
#else
            Pen.Title(Name,L.X,L.Y+252*L.S+2,52*L.S,FLinearColor(0,0,0,.8f*Fade),.5f,12);
            Pen.Title(Name,L.X,L.Y+252*L.S,52*L.S,FLinearColor(1,.90f,.70f,Fade),.5f,12);
#endif
            return;
        }
        if(F.bGear || F.Route.PendingGear>=0) DrawGear(*G);
        else DrawFloor(*G);
        if(G->Time<F.NoticeUntil){
            FDiceText Pen(Canvas);
            const FLayout L(Canvas->SizeX,Canvas->SizeY);
            const bool OnTable=F.Route.bCombat && !F.bBag && !G->bHelp && !F.bGear;
            const float Y=L.Y+(OnTable?270.f:F.Screen()!=EDesk::None?338.f:-404.f)*L.S;
            const float Opacity=FMath::Clamp((F.NoticeUntil-G->Time)*3.f,0.f,1.f);
            Pen.Display(F.Notice,L.X,Y+2,25*L.S,FLinearColor(0,0,0,Opacity),.5f,16);
            Pen.Display(F.Notice,L.X,Y,25*L.S,FLinearColor(1,.85f,.51f,Opacity),.5f,16);
        }
        if(F.bGear || F.Route.PendingGear>=0) return;
        if(F.Route.IsMap()) return;
        if(!G->bHelp && !F.bBag && !F.Act.On() && !F.Route.bEnded){
            if(F.Route.bCombat && F.View.Slot<0) DrawReference(*G);
            if(F.Route.Gear.Num() && F.View.Slot<0) DrawGear(*G);
            if(F.Lesson.Active()) DrawLesson(*G);
            else MaskCue=FFloorLesson::ECue::None;
        }
        return;
    }
    FDiceText Pen(Canvas);
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const DiceTable::FLayout L(W,H);
    const float S=L.S,X=L.X,Y=L.Y,F=L.Foot,T=L.Top;
    const FDuel& D=G->Duel;
    const bool Game=G->bDuel, Busy=G->bRolling || G->bHold, Ready=G->Sum && !Busy;
    const auto Mouse=G->Pointer;
    const FLinearColor Gold(1,.68f,.27f),Paper(1,.924f,.76f),Mist(.61f,.71f,.67f),
        Ink(.005f,.012f,.014f,.94f),Brass(.45f,.29f,.12f);
    auto Text=[&](const FString& Str,float A,float B,float Pt,FLinearColor C,float Anchor=.5f){
        Pen.Draw(Str,A,B,FMath::Max(11.f,Pt*S),C,Anchor);
    };
    auto Bar=[&](float A,float B,float Width,float Height,FLinearColor Color){
        DrawRect(Color,A-Width*S*.5f,B-Height*S*.5f,Width*S,Height*S);
    };
    auto Line=[&](FVector2D A,FVector2D B,FLinearColor C,float Weight=1.5f){
        DrawLine(A.X,A.Y,B.X,B.Y,C,FMath::Max(1.f,Weight*S));
    };
    auto Diamond=[&](float A,float B,float D,FLinearColor C){
        const float U=D*S;
        Line({A-U,B},{A,B-U},C); Line({A,B-U},{A+U,B},C);
        Line({A+U,B},{A,B+U},C); Line({A,B+U},{A-U,B},C);
    };
    auto Button=[&](float A,float B,const FString& Name,float Width,bool Primary){
        const bool Over=L.Contains(Mouse,A,B,Width,48);
        const auto C=Primary?Gold:Paper;
        Bar(A,B,Width,41,Over?C:Ink);
        Bar(A,B+20*S,Width,1.5f,C);
        Text(Name,A,B,19,Over?Ink:C);
    };
    auto HandLine=[](const TArray<int32>& Rolls){
        const FHand A(Rolls);
        return FString::Printf(TEXT("%s    %d + %d  =  %d 伤害"), A.Name(),A.Sum,A.Bonus(),A.Damage());
    };
    auto Life=[&](float A,float B,const TCHAR* Who,int Hp,int Incoming){
        Bar(A,B,204,42,Ink);
        Text(Who,A-85*S,B,19,Paper,0);
        Text(FString::Printf(TEXT("%d / %d"),Hp,D.Life),A+84*S,B,19,Paper,1);
        Bar(A,B+20*S,204,3,Ink);
        // Dim only the part of the life bar about to be lost.
        auto Fill=[&](int Value,FLinearColor Tint){
            if(Value<=0) return;
            const float Fraction=float(Value)/D.Life;
            Bar(A-102*S*(1-Fraction),B+20*S,204*Fraction,3,Tint);
        };
        Fill(Hp,Brass);
        Fill(Hp-Incoming,Gold);
    };
    if(G->bHelp){
        DrawRect(FLinearColor(.002f,.005f,.006f,.53f),0,0,W,H);
        Bar(X,Y,735,482,Ink); Bar(X,Y-241*S,735,1.5f,Gold);
        Text(TEXT("对  局  规  则"),X,Y-193*S,27,Gold);
        Text(TEXT("值夜人先掷，双方各能重掷一次。伤害等于五颗点数之和加一项奖励。"),X,Y-137*S,19,Paper);
        const TCHAR* Pairs[]={TEXT("散点   +0"),TEXT("对子   +2"),TEXT("两对   +8"),TEXT("三条   +12"),
            TEXT("葫芦   +16"),TEXT("顺子   +20"),TEXT("四条   +24"),TEXT("五条   +30")};
        for(int i=0;i<8;i++) Text(Pairs[i],X+(i%4-1.5f)*153*S,Y+(-78+i/4*42)*S,19,Gold);
        Text(TEXT("顺子需要五个连续点数。葫芦是三颗同点加另一对。"),X,Y+14*S,17,Mist);
        Text(TEXT("双方同时扣血。若同时归零，累计伤害高者胜，相同则平局。"),X,Y+54*S,17,Paper);
        Text(TEXT("空格投掷    点击或按 1–5 从左到右留骰    右键全放开    回车出手"),X,Y+114*S,17,Mist);
        Text(TEXT("长按 R 重开    T 切换对战、自由试掷、三掷挑战    H 隐藏    M 声音"),X,Y+152*S,17,Mist);
        Text(TEXT("点按返回"),X,Y+204*S,18,Gold);
        return;
    }
    Text(TEXT("?"),W-35*S,T,22,Gold);
    if(Game && D.Step==EStep::End){
        DrawRect(FLinearColor(.002f,.005f,.006f,.48f),0,0,W,H);
        Bar(X,Y,568,286,Ink); Bar(X,Y-143*S,568,1.5f,Gold);
        const TCHAR* Outcome=D.PlayerTotal>D.NpcTotal?TEXT("你 赢 了"):D.PlayerTotal==D.NpcTotal?TEXT("平 局"):TEXT("值 夜 人 赢 了");
        Text(Outcome,X,Y-90*S,29,Gold);
        Text(FString::Printf(TEXT("累计伤害    你  %d     /     值夜人  %d"),D.PlayerTotal,D.NpcTotal),X,Y-29*S,21,Paper);
        Text(FString::Printf(TEXT("%d 回合    ·    %s"),D.Round,
            !D.PlayerHp() && !D.NpcHp()?TEXT("双方同时归零，比较累计伤害"):TEXT("对局结束")),X,Y+18*S,17,Mist);
        Button(X,Y+90*S,TEXT("再来一局"),230,true);
        return;
    }
    if(Game){
        const bool Player=D.Step==EStep::Player;
        const bool Score=D.Step==EStep::Score;
        const float A=X-354*S;
        const bool OwnReady=Player && Ready;
        const int Incoming=!Score && !D.NpcHand.IsEmpty()?FHand(D.NpcHand).Damage():0;
        const int Outgoing=OwnReady?FHand(G->Values).Damage():
            D.Step==EStep::Reveal?FHand(D.PlayerHand).Damage():0;
        Life(A,T,TEXT("值夜人"),D.NpcHp(),Outgoing);
        Life(A,F,TEXT("你"),D.PlayerHp(),Incoming);
        Bar(X-64*S,T,353,42,Ink);
        if(!D.NpcHand.IsEmpty()){
            Text(HandLine(D.NpcHand),X-64*S,T,19,Paper);
        }else{
            const FString Action=D.Step==EStep::Decide?
                FString::Printf(TEXT("%s    ·    保留 %d 颗"),*G->Status,G->Keeps.Num()):
                D.Rolls?TEXT("值夜人重掷中"):TEXT("值夜人先掷");
            Text(Action,X-64*S,T,19,Gold);
        }
        const int Target=Player?D.Target():0;
        const bool Threat=Target>0 && Target<=60;
        Bar(X+298*S,T,322,42,Ink);
        const FString Info=Threat?FString::Printf(TEXT("第 %d 回合   ·   取胜需 ≥ %d 伤害"),D.Round,Target):
            FString::Printf(TEXT("第 %d 回合"),D.Round);
        Text(Info,X+298*S,T,18,Threat?Gold:Mist);
        if(!D.PlayerHand.IsEmpty() || OwnReady){
            Bar(X-64*S,F,353,42,Ink);
            Text(HandLine(OwnReady?G->Values:D.PlayerHand),X-64*S,F,19,Gold);
        }
        if(Score){
            const float Rise=FMath::Min(1.f,(G->NextStep-G->Time)*.8f);
            Text(FString::Printf(TEXT("−%d"),FHand(D.PlayerHand).Damage()),A+142*S,T+(38+Rise*17)*S,23,Gold);
            Text(FString::Printf(TEXT("−%d"),FHand(D.NpcHand).Damage()),A+142*S,F-(38+Rise*17)*S,23,Gold);
        }
        if(Player && !Busy){
            if(D.CanThrow() && G->Keeps.Num()<5)
                Button(Ready?L.RollX():X-64*S,F,Ready?FString::Printf(TEXT("重掷 %d 颗"),5-G->Keeps.Num()):
                    FString(TEXT("投掷")),Ready?155:353,!Ready);
            if(Ready) Button(L.CastX(),F,TEXT("出手"),150,true);
        }
        if(G->ResetHeld>.08f && G->ResetHeld<1.f) Text(TEXT("即将重新开始"),X,Y,24,Gold);
    }else{
        const auto& Trial=G->Trial;
        if(Trial.Stage) Text(FString::Printf(TEXT("%s     %d / 3"),Trial.Goal(),Trial.Rolls),X,T,21,Paper);
        if(!Busy){
            if(Trial.Outcome!=EOutcome::Playing){
                Button(X,F,Trial.Outcome==EOutcome::Missed?TEXT("重试"):Trial.Stage==3?TEXT("通关  ·  再来"):TEXT("下一关"),180,true);
            }else if(Ready){
                Text(FString::Printf(TEXT("%s   ·   %d 点"),*G->Status,G->Sum),X,F,20,Paper);
            }else Button(X,F,Trial.Stage?TEXT("投掷"):TEXT("自由试掷"),155,true);
        }
    }
    if(G->bHold && !G->bRelease){
        const float A=Game?X+225*S:X;
        Bar(A,F,284,32,Ink);Bar(A,F,250,2,Brass);
        Bar(A+(G->Power-1)*125*S,F,250*G->Power,4,Gold);
        Diamond(A+122*G->Aim*S,F,8,Paper);
    }
    if(G->bRolling && G->Status.Contains(TEXT("补掷"))) Text(TEXT("补掷"),X+223*S,F,18,Gold);
}
