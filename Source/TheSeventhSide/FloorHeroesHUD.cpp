#include "AfterHoursMode.h"
#include "TableSound.h"
#include "FloorHeroes.h"
#include "StoryText.h"
#include "CombatPaint.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Misc/App.h"

void AAfterHoursHUD::DrawHeroes(AAfterHoursMode& G)
{
    using namespace DiceTable;
    using Menu=FFloorPlay::EMenu;
    using V=FVector2D;
    using C=FLinearColor;
    using A=EFloorAction;
    using Rules=FFloorHeroes;
    const C Ivory(1.f,.917f,.752f),Gold(1.f,.715f,.343f),Pearl(.72f,.805f,.772f);
    FCombatPaint B(Canvas);
    auto& F=G.Floor;
    F.Hits.Reset();
    if(F.Menu==Menu::Atlas){DrawAtlas(G);return;}
    if(F.bSelecting && Posters.IsEmpty()){
        for(const TCHAR* Name:{TEXT("Priest.png"),TEXT("Captain.png"),TEXT("Witch.png"),TEXT("Home.png")}){
            const FString Path=FPaths::ProjectContentDir()/TEXT("Posters")/Name;
            UTexture2D* Texture=FImageUtils::ImportFileAsTexture2D(Path);
            if(!Texture) UE_LOG(LogTemp,Error,TEXT("Poster not found %s"),*Path);
            Posters.Add(Texture);
        }
    }

    const V Screen(Canvas->SizeX,Canvas->SizeY);
    const double Half=B.L.X/B.L.S;
    const float Dt=FMath::Min(.05f,float(FApp::GetDeltaTime()));
    // A vertical falloff in screen pixels, from the first opacity to the second.
    auto Shade=[&](double Top,double Bottom,float From,float To){
        constexpr int32 Steps=64;
        for(int32 I=0;I<Steps;++I){
            const double A=FMath::RoundToDouble(FMath::Lerp(Top,Bottom,double(I)/Steps));
            const double Z=FMath::RoundToDouble(FMath::Lerp(Top,Bottom,double(I+1)/Steps));
            const float T=FMath::SmoothStep(0.f,1.f,(I+.5f)/Steps);
            DrawRect(C(.004f,.004f,.006f,FMath::Lerp(From,To,T)),0,A,Screen.X,Z-A);
        }
    };
    if(F.bSelecting && F.Menu!=Menu::Heroes && Posters[3]){
        // The empty hall leans a little with the pointer and its lamp wavers.
        const V Image(Posters[3]->GetSizeX(),Posters[3]->GetSizeY());
        const V Size=Image*(1.035*FMath::Max(Screen.X/Image.X,Screen.Y/Image.Y));
        const V Lean=G.Pointer.IsZero()?V::ZeroVector:V(G.Pointer.X/Screen.X-.5,G.Pointer.Y/Screen.Y-.5);
        HomeLean+=(Lean-HomeLean)*FMath::Min(1.,Dt*2.4);
        // Keep the lamp and table in view when the window is narrow.
        V Corner(FMath::Clamp(Screen.X*.70-Size.X*.70,Screen.X-Size.X,0.),(Screen.Y-Size.Y)*.5);
        if(Screen.X/Screen.Y>1.7) Corner.X=(Screen.X-Size.X)*.5;
        Corner-=HomeLean*V(.022*Screen.X,.018*Screen.Y);
        Corner.X=FMath::Clamp(Corner.X,Screen.X-Size.X,0.);
        Corner.Y=FMath::Clamp(Corner.Y,Screen.Y-Size.Y,0.);
        Canvas->K2_DrawTexture(Posters[3],Corner,Size,V(0,0),V(1,1),C::White);
        const float Waver=.05f+.022f*FMath::Sin(G.Time*2.1f)+.016f*FMath::Sin(G.Time*5.3f+1.f)+.01f*FMath::Sin(G.Time*11.7f);
        Canvas->K2_DrawTexture(Posters[3],Corner,Size,V(0,0),V(1,1),C(Waver,Waver*.8f,Waver*.55f),BLEND_Additive);
    }
    if(F.bPaused || F.Menu==Menu::Archives)
        DrawRect(C(.004f,.004f,.006f,F.bPaused?.76f:.80f),0,0,Screen.X,Screen.Y);

    auto Hit=[&](V At,float W,float H,A Action,int Arg=0){
        const FFloorHit Item{B.Pt(At),V(W,H)*(.5*B.L.S),Action,Arg};
        F.Hits.Add(Item);
        return Item.Contains(G.Pointer);
    };
    auto Type=[&](const FString& Text,V At,float Size,C Tint,float Align=0,int32 Spacing=0,bool Slant=false){
        const V Pt=B.Pt(At);
        B.Pen.Display(Text,Pt.X,Pt.Y,Size*B.L.S,Tint,Align,Spacing,Slant);
    };
    auto Serif=[&](const FString& Text,V At,float Size,C Tint,float Align=0,int32 Spacing=0){
        const V Pt=B.Pt(At);
        const double Drop=FMath::Max(1.,1.8*B.L.S);
        B.Pen.Title(Text,Pt.X,Pt.Y+Drop,Size*B.L.S,C(0,0,0,.7f*Tint.A),Align,Spacing);
        B.Pen.Title(Text,Pt.X,Pt.Y,Size*B.L.S,Tint,Align,Spacing);
    };
    auto MenuText=[&](const FString& Text,V At,float Size,float Amount,float Align=0){
        Type(Text,At+V(0,2),Size,C(0,0,0,.63f),Align,24);
        Type(Text,At,Size,FMath::Lerp(Pearl*C(.66f,.66f,.66f),C(1.f,.79f,.45f),Amount),Align,24);
    };
    if(LastMenu!=int32(F.Menu)){
        FMemory::Memzero(RowFocus);
        LastMenu=int32(F.Menu);
    }
    if(F.Menu==Menu::Archives){
        const bool Hot=Hit({-482,85},132,60,A::Home);
        Type(TEXT("Back"),{-482,85},24,F.MenuIndex==0 || (F.MenuIndex<0 && Hot)?Gold:Pearl,.5f,12,true);
        Type(TEXT("Archives"),{0,82},46,Ivory,.5f,-8);
        const auto Intro=Story::Wrap(Story::ArchiveIntro());
        for(int32 I=0;I<Intro.Num();++I) B.Label(Intro[I],{0,148.+I*27},19,Pearl,1050);
        DrawArchives(G);
        const bool Again=Hit({-500,850},320,46,A::ReplayWorld);
        const V Pt=B.Pt({-500,850});
        B.Pen.Title(TEXT("重看开场"),Pt.X,Pt.Y,24*B.L.S,Again?Gold:Ivory,.5f);
        return;
    }
    if(F.Menu!=Menu::Heroes){
        const bool Home=F.Menu==Menu::Home, Options=F.Menu==Menu::Settings;
        const double X=-FMath::Min(601.,Half-100.);
        const double TitleY=211.;
        if(Home){
            Serif(TEXT("第七面"),{X-4,TitleY-34},124,Ivory,0,60);
            Type(TEXT("The Seventh Side"),{X+6,TitleY+61},27,Gold,0,150,true);
        }else{
            const FString Heading=Options?TEXT("Settings"):F.Menu==Menu::Pause?TEXT("Paused"):TEXT("Leave this run?");
            Type(TEXT("T H E   S E V E N T H   S I D E"),{X+4,TitleY-60},16,Gold);
            Type(Heading,{X,TitleY+9},F.Menu==Menu::Leave?58:72,Ivory,0,-18,true);
        }

        int32 Index=0;
        auto Row=[&](const TCHAR* Label,A Action,bool Enabled=true,int32 Arg=0,const TCHAR* Value=nullptr){
            const double Y=Options?322.+Index*56.:(Home?370.:361.)+Index*65.;
            const double W=Value?402:296;
            const V At(X+6,Y);
            if(Enabled) Hit(At+V(W*.5-15,0),W+30,Options?52.:60.,Action,Arg);
            const bool Hot=Enabled && (F.MenuIndex>=0?F.MenuIndex==F.Hits.Num()-1:F.Hits.Last().Contains(G.Pointer));
            float& Focus=RowFocus[Index++];
            Focus=FMath::FInterpTo(Focus,Hot?1.f:0.f,Dt,15.f);
            if(!Enabled){
                Type(Label,At,31,Pearl.CopyWithNewOpacity(.35f),0,24);
                return;
            }
            MenuText(Label,At+V(10.*Focus,0.),31,Focus);
            if(Value) Type(Value,At+V(W-10.,0),25,Hot?Gold:Pearl,1,18,true);
        };
        if(Home){
            Row(TEXT("New Game"),A::Heroes);
            Row(TEXT("Load Game"),A::LoadRun,F.bHasSave);
            Row(TEXT("Dice Atlas"),A::Atlas);
            Row(TEXT("Archives"),A::Archives);
            Row(TEXT("Settings"),A::Settings);
            Row(TEXT("Quit"),A::Quit);
        }else if(Options){
            static const TCHAR* const Levels[]={TEXT("Off"),TEXT("25%"),TEXT("50%"),TEXT("75%"),TEXT("100%")};
            Row(TEXT("Sound"),A::SetOption,true,0,Levels[G.bQuiet?0:G.Volume]);
            Row(TEXT("Ambience"),A::SetOption,true,3,Levels[G.Ambience]);
            Row(TEXT("Music"),A::SetOption,true,5,Levels[G.Music]);
            Row(TEXT("Hit Shake"),A::SetOption,true,4,G.bShake?TEXT("On"):TEXT("Off"));
            Row(TEXT("Attack Trails"),A::SetOption,true,1,G.bTrails?TEXT("On"):TEXT("Off"));
            Row(TEXT("Combo Examples"),A::SetOption,true,2,G.bExamples?TEXT("On"):TEXT("Off"));
            {
                // The one row with Chinese on it, so it uses the Chinese face.
                const double Y=322.+Index*56.;
                Hit({X+246,Y},520,52,A::SetOption,6);
                const bool Hot=F.MenuIndex>=0?F.MenuIndex==F.Hits.Num()-1:F.Hits.Last().Contains(G.Pointer);
                float& Focus=RowFocus[Index++];
                Focus=FMath::FInterpTo(Focus,Hot?1.f:0.f,Dt,15.f);
                Serif(TEXT("剧情语言 / Story"),{X+6+10.*Focus,Y},27,FMath::Lerp(Pearl*C(.66f,.66f,.66f),C(1.f,.79f,.45f),Focus));
                Serif(TEXT("中文"),{X+300,Y},25,G.bEnglish?Pearl*C(.6f,.6f,.6f):Gold);
                Serif(TEXT("·"),{X+366,Y},25,Pearl);
                Serif(TEXT("English"),{X+390,Y},25,G.bEnglish?Gold:Pearl*C(.6f,.6f,.6f));
            }
            Row(TEXT("Back"),A::Home);
        }else if(F.Menu==Menu::Pause){
            Row(TEXT("Resume"),A::Resume);
            Row(TEXT("Save Game"),A::SaveRun,G.CanSaveRun());
            Row(TEXT("Load Game"),A::LoadRun,F.bHasSave);
            Row(TEXT("Settings"),A::Settings);
            Row(TEXT("Main Menu"),A::LeaveRun);
        }else{
            Row(TEXT("Back"),A::Home);
            Row(TEXT("Save & Leave"),A::SaveAndLeave,G.CanSaveRun());
            Row(TEXT("Leave Without Saving"),A::ConfirmLeave);
        }
        if(G.Time<F.NoticeUntil) Type(F.Notice,{X+6,736},23,Gold,0,12,true);
        return;
    }

    static_assert(UE_ARRAY_COUNT(PortraitFocus)==Rules::HeroCount);
    // Three paintings share the whole screen. The chosen one takes more room
    // and full light; the others stay readable while they wait.
    double Share[Rules::HeroCount],Total=0;
    for(int32 K=0;K<Rules::HeroCount;K++){
        PortraitFocus[K]=FMath::FInterpTo(PortraitFocus[K],F.Hero==K?1.f:0.f,Dt,9.f);
        Total+=Share[K]=1.+.30*FMath::SmoothStep(0.f,1.f,PortraitFocus[K]);
    }
    // Narrow crops keep the lantern, the raven and the seventh negative.
    static constexpr double Hold[]={.62,.45,.40};
    static_assert(UE_ARRAY_COUNT(Hold)==Rules::HeroCount);
    double Left=0,Middle[Rules::HeroCount];
    for(int32 K=0;K<Rules::HeroCount;K++){
        const double Right=K==Rules::HeroCount-1?Screen.X:FMath::RoundToDouble(Left+Screen.X*Share[K]/Total);
        const double Wide=Right-Left;
        Middle[K]=B.Local({(Left+Right)*.5,0}).X;
        const bool Hot=Hit({Middle[K],355},Wide/B.L.S-2,470,A::SelectHero,K);
        const float Light=FMath::Lerp(Hot?.86f:.70f,1.f,PortraitFocus[K]);
        if(Posters[K]){
            const V Image(Posters[K]->GetSizeX(),Posters[K]->GetSizeY());
            // Sample a centred crop with the panel's own proportions.
            const double Zoom=FMath::Max(Wide/Image.X,Screen.Y/Image.Y);
            const V Crop(Wide/(Image.X*Zoom),Screen.Y/(Image.Y*Zoom));
            Canvas->K2_DrawTexture(Posters[K],V(Left,0),V(Wide,Screen.Y),V((1-Crop.X)*Hold[K],(1-Crop.Y)*.25),Crop,C(Light,Light,Light),BLEND_Opaque);
        }
        Left=Right;
    }
    Shade(0,Screen.Y*.13,.60f,0.f);
    Shade(Screen.Y*.62,Screen.Y*.83,0.f,.88f);
    Shade(Screen.Y*.83,Screen.Y,.88f,.96f);
    const V Back(-FMath::Min(Half-70.,730.),52);
    const bool GoBack=Hit(Back,125,56,A::Home);
    Type(TEXT("Back"),Back,24,GoBack?Gold:Pearl,.5f,12,true);
    for(int32 K=0;K<Rules::HeroCount;K++)
        Serif(Story::HeroTitle(K),{Middle[K],662},FMath::Lerp(27.f,43.f,PortraitFocus[K]),
            FMath::Lerp(Pearl*C(.8f,.8f,.8f),Ivory,PortraitFocus[K]),.5f,60);
    TArray<FString> Lines;
    FString(Rules::Story(F.Hero)).ParseIntoArrayLines(Lines);
    for(int32 I=0;I<Lines.Num();++I)
        B.Label(Lines[I],{0,720.+I*30},20,Pearl,1050);
    static const TCHAR* const Levels[]={TEXT("初行"),TEXT("一周目  ·  开局额外加入 1 颗空白诅咒骰"),TEXT("二周目  ·  诅咒、敌盾 +1"),TEXT("三周目  ·  诅咒、敌盾 +1、敌攻 +1、换货 15 金")};
    const bool CanChange=F.Unlocked>0 && Hit({0,793},550,38,A::Difficulty,1);
    if(F.Unlocked>0) B.Label(FString::Printf(TEXT("‹    %s    ›"),Levels[F.Level]), {0,793},17,CanChange?Gold:Pearl,690);
    for(int32 K=0;K<2;K++){
        const V At(K?112.:-115.,846);
        const bool Hot=Hit(At,198,58,K?A::StartRun:A::Teach);
        RowFocus[K]=FMath::FInterpTo(RowFocus[K],Hot?1.f:0.f,Dt,16.f);
        MenuText(K?TEXT("Begin Run"):TEXT("Tutorial"),At-V(0,4*RowFocus[K]),30,RowFocus[K],.5f);
    }
}
