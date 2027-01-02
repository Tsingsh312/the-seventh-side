#include "AfterHoursMode.h"
#include "StoryTales.h"
#include "CombatPaint.h"
#include "FloorGear.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

using namespace DiceTable;

namespace TalePaper
{
    using P=FVector2D;
    using C=FLinearColor;
    // How tall a page may stand, and the room each choice takes.
    constexpr double Tallest=852, Step=62;
    // Above the body, and between the body or the choices and the foot.
    constexpr double Head=112, Neck=16, Foot=30;

    // +1 sets the words to the right of a scene, -1 to the left, away from
    // what the scene is about. Encounters and room talk share the table.
    int32 TextSide(ESite Site)
    {
        switch(Site){
        case ESite::Calendar: case ESite::Convoy: return -1;
        default: return 1;
        }
    }

    // On the scene: no paper. The column, its margin from the screen edge, and
    // the warm white the words are set in.
    constexpr double SceneWide=560, Wider=620, Margin=64;
    // Warm is the line already read; Bright is the one being read.
    const C Warm(.94f,.87f,.72f), Bright(1,.96f,.86f), Grey(.62f,.60f,.54f), Gilt(1,.69f,.29f);

    // Solid for the first part, then gone: the scene's own dark gathering at
    // one edge. Flip runs it from the right; Up rises from the foot.
    void Wash(FCombatPaint& B,P At,P Size,C Tint,bool Flip=false,bool Up=false)
    {
        static TWeakObjectPtr<UTexture2D> Kept[2];
        UTexture2D* Ramp=Kept[Up].Get();
        if(!Ramp){
            constexpr int32 N=512;
            TArray64<uint8> Data;
            Data.Init(255,N*4);
            for(int32 I=0;I<N;++I){
                const double U=double(Up?N-1-I:I)/(N-1);
                Data[I*4+3]=uint8(FMath::RoundToInt(255*(1.-FMath::SmoothStep(.59,1.,U))));
            }
            Ramp=UTexture2D::CreateTransient(Up?1:N,Up?N:1,PF_B8G8R8A8,NAME_None,Data);
            Ramp->Filter=TF_Bilinear;
            Ramp->AddressX=Ramp->AddressY=TA_Clamp;
            Ramp->UpdateResource();
            Kept[Up]=Ramp;
        }
        Tint.A*=HudOpacity;
        B.C->K2_DrawTexture(Ramp,At,Size,{Flip?1.:0.,0},{Flip?-1.:1.,1},Tint,BLEND_Translucent);
    }
    // About 55 per cent of the screen, its tail running a little past.
    void Dusk(FCombatPaint& B,C Shade,int32 Side)
    {
        const double W=B.C->SizeX*.62;
        Shade.A=.86f;
        Wash(B,{Side<0?0:B.C->SizeX-W,0},{W,double(B.C->SizeY)},Shade,Side>0);
    }

    // -TaleBare leaves the words out, so the ground under them can be measured.
    bool Bare()
    {
        static const bool Out=FParse::Param(FCommandLine::Get(),TEXT("TaleBare"));
        return Out;
    }

    void Write(FCombatPaint& B,const FString& Text,P At,float Size,C Tint,float Align=0)
    {
        if(Bare()) return;
        const auto Pt=B.Pt(At);
        const double Drop=FMath::Max(1.,1.5*B.L.S);
        Tint.A*=HudOpacity;
        B.Pen.Title(Text,Pt.X,Pt.Y+Drop,Size*B.L.S,C(0,0,0,.75f*Tint.A),Align);
        B.Pen.Title(Text,Pt.X,Pt.Y,Size*B.L.S,Tint,Align);
    }

    // The warm white at a share of its brightness. Alpha is kept for fading in:
    // thinning the glyphs instead leaves them far darker than the share asked.
    C Dim(float Share,C Of=Warm){return C(Of.R*Share,Of.G*Share,Of.B*Share,1);}

    // Quoted speech stands at full strength, narration a step back.
    float Voice(const FString& Line)
    {
        return Line.StartsWith(TEXT("\x201C")) || Line.StartsWith(TEXT("\""))?1.f:.92f;
    }

    // How the lines on a scene are lit: those before From are already inked,
    // later ones are still coming in.
    struct FInked
    {
        int32 From; float Fresh;
        C Tint(const FString& Line,int32 I,int32 Visible,bool Fade) const
        {
            C Out=Fade && I+1<Visible?Dim(.62f):Dim(Voice(Line),Bright);
            if(I>=From) Out.A=Fresh;
            return Out;
        }
    };

    // Tracks what has just appeared so it can fade up over a quarter second.
    FInked Inked(FFloorPlay& F,double Time,int32 Key,int32 Visible)
    {
        if(F.InkKey!=Key || Visible<F.InkTo){F.InkKey=Key; F.InkFrom=F.InkTo=0; F.InkAt=Time;}
        if(Visible>F.InkTo){F.InkFrom=F.InkTo; F.InkTo=Visible; F.InkAt=Time;}
        return {F.InkFrom,float(FMath::Clamp((Time-F.InkAt)/.25,0.,1.))};
    }

    // A last row of one or two characters, or of one English word, takes
    // company from the row above.
    void Mend(TArray<FString>& Out,bool Latin)
    {
        if(Out.Num()<2) return;
        FString& Last=Out.Last();
        FString& Above=Out[Out.Num()-2];
        if(Latin){
            int32 Space=INDEX_NONE;
            if(Last.Contains(TEXT(" ")) || !Above.FindLastChar(TEXT(' '),Space)) return;
            Last=Above.Mid(Space+1)+TEXT(" ")+Last;
            Above.LeftInline(Space);
            return;
        }
        if(Last.Len()>3) return;
        int32 N=Above.Len()-(4-Last.Len());
        while(N>1 && (FCString::Strchr(TEXT("，。：、？！；”」）"),Above[N]) || Above[N-1]==TEXT('“'))) --N;
        if(N<=1) return;
        Last=Above.Mid(N)+Last;
        Above.LeftInline(N);
    }

    void Type(FCombatPaint& B,const FString& Text,P At,float Size,C Tint,float Align=0)
    {
        const auto Pt=B.Pt(At);
        B.Pen.Title(Text,Pt.X,Pt.Y,Size*B.L.S,Tint,Align);
    }

    // Rows no wider than Column on the reference canvas. English breaks between
    // words; Chinese never opens a row on closing punctuation.
    TArray<FString> Rows(FCombatPaint& B,FString Text,float Size,double Column,double FirstPad=0)
    {
        TArray<FString> Out;
        const bool Latin=Story::IsLatin(Text);
        while(!Text.IsEmpty()){
            const double Room=(Column-(Out.IsEmpty()?FirstPad:0))*B.L.S;
            int32 N=Text.Len();
            while(N>1 && B.Pen.TitleWidth(Text.Left(N),Size*B.L.S)>Room) --N;
            if(N<Text.Len()){
                const int32 Full=N;
                if(Latin){
                    while(N>1 && Text[N]!=TEXT(' ') && Text[N-1]!=TEXT(' ')) --N;
                }else{
                    while(N>1 && (FCString::Strchr(TEXT("，。：、？！；”」）"),Text[N]) || Text[N-1]==TEXT('“'))) --N;
                }
                if(N<=1) N=Full;
            }
            Out.Add(Text.Left(N).TrimEnd());
            Text.RightChopInline(N);
            Text.TrimStartInline();
        }
        Mend(Out,Latin);
        return Out;
    }

    struct FPaper {float Size, Lead, Gap; double Column;};

    // Lays the first Visible paragraphs and returns the height of all of them.
    // Drawing nothing is how a setting is measured.
    double Body(FCombatPaint& B,const FTale& Page,const FPaper& Set,P At,int32 Visible,bool Fade,bool Draw,
                const FInked& Lit={MAX_int32,1.f})
    {
        const bool Log=Page.Page==EPage::Log, Ledger=Page.Page==EPage::Ledger, Letter=Page.Page==EPage::Letter;
        const double Top=At.Y, Indent=Log?44.:0.;
        for(int32 I=0;I<Page.Lines.Num();++I){
            const bool Show=Draw && I<Visible;
            const FString Line=Story::Say(Page.Lines[I]);
            const C Tint=Lit.Tint(Line,I,Visible,Fade);
            const C Under(Warm.R,Warm.G,Warm.B,.18f);
            auto Put=[&](const FString& Text,P Where,float Size,C Colour,float Align=0){
                Write(B,Text,Where,Size,Colour,Align);
            };
            FString Key,Value;
            if(Ledger && Line.Split(TEXT("|"),&Key,&Value)){
                if(Show){
                    Put(Key.TrimStartAndEnd(),At,Set.Size,Tint);
                    Put(Value.TrimStartAndEnd(),At+P(Set.Column,0),Set.Size,Tint,1);
                    B.Box(At+P(Set.Column*.5,Set.Lead*.55),Set.Column,1,Under);
                }
                At.Y+=Set.Lead+Set.Gap;
                continue;
            }
            const double Pad=Letter?2*Set.Size:0;
            const auto Wrapped=Rows(B,Line,Set.Size,Set.Column-Indent,Pad);
            if(Show && Log) Put(FString::Printf(TEXT("%02d"),I+1),At+P(18,0),17,Grey,1);
            for(int32 J=0;J<Wrapped.Num();++J){
                if(Show){
                    Put(Wrapped[J],At+P(Indent+(J?0:Pad),0),Set.Size,Tint);
                    if(Ledger) B.Box(At+P(Set.Column*.5,Set.Lead*.55),Set.Column,1,Under);
                }
                At.Y+=Set.Lead;
            }
            At.Y+=Set.Gap;
        }
        if(Draw && Log) B.Box(P(At.X+27,(Top+At.Y)*.5),1,At.Y-Top,C(Warm.R,Warm.G,Warm.B,.18f));
        return At.Y-Top-Set.Gap;
    }

    // Tighter lines first, then smaller type, a wider column only at the end.
    // Chinese stays at 20 or more and English at 18 or more; nothing scrolls.
    FPaper Fit(FCombatPaint& B,const FTale& Page,double Height,double Narrow,double Wide)
    {
        const bool Latin=Story::IsLatin(Story::Say(Page.Lines[0]));
        const FPaper Zh[]={{22,36,15,Narrow},{22,31,9,Narrow},{21,29,7,Narrow},{20,27,6,Narrow},{20,27,6,Wide}};
        const FPaper En[]={{20,31,13,Narrow},{20,26,8,Narrow},{19,24,6,Narrow},{18,23,5,Narrow},{18,23,5,Wide}};
        const FPaper* List=Latin?En:Zh;
        for(int32 I=0;I<5;++I)
            if(Body(B,Page,List[I],{},0,false,false)<=Height) return List[I];
        UE_LOG(LogTemp,Warning,TEXT("TALE: %s does not fit"),Page.Title.Zh);
        return List[4];
    }
}

void AAfterHoursHUD::DrawTale(AAfterHoursMode& G)
{
    using namespace TalePaper;
    auto& F=G.Floor;
    const auto& R=F.Route;
    const auto& Page=Tale(R.Tale);
    FCombatPaint B(Canvas);
    if(B.L.S<=0) return;
    F.Hits.Reset();
    const int32 Side=TextSide(Page.Site);
    const double Half=Canvas->SizeX*.5/B.L.S;
    const double Left=Side<0?-Half+Margin:Half-Margin-SceneWide, Right=Left+SceneWide;
    Dusk(B,G.SceneShade,Side);
    // The words sit in the middle of the height, whatever their length.
    auto Open=[&](double Height){
        const double Top=(900.-Height)*.5;
        Write(B,Story::Say(Page.Title),{Left,Top+40},32,Warm);
        B.Box({Left+36,Top+73},72,2,Gilt);
        // Health and gold as the room page shows them.
        const double Y=Top+42;
        auto Wide=[&](const FString& Text){return B.Pen.Width(Text,18*B.L.S)/B.L.S;};
        const FString Gold=FString::FromInt(R.Gold), HP=FString::Printf(TEXT("%d / 90"),R.HP);
        const double Coin=Right-Wide(Gold)-18, Life=Coin-28, Heart=Life-Wide(HP)-16;
        if(!Bare()){
            B.FloatingLabel(Gold,{Right,Y},18,Gilt,80,1);
            B.FloatingLabel(HP,{Life,Y},18,Bright,100,1);
        }
        B.Coins({Coin,Y},20,Gilt);
        B.Mark(ECombatIcon::Heart,{Heart,Y},21,B.Red);
        return Top;
    };
    // A gold stroke and a little warmth mark what the mouse is on.
    auto Lit=[&](double Y,double Tall){
        B.Box({Left-20,Y},3,Tall,Gilt);
        Wash(B,B.Pt({Left-18,Y-Tall*.5}),P(SceneWide,Tall)*B.L.S,C(Gilt.R,Gilt.G,Gilt.B,.13f));
    };
    if(R.TaleStep==1){
        const auto& Pick=Page.Choices[R.TalePick];
        const auto Act=Rows(B,Story::Say(Pick.Act),20,SceneWide), After=Rows(B,Story::Say(Pick.After),22,SceneWide);
        const auto Gained=Rows(B,R.Note,22,SceneWide);
        const float Voiced=Voice(Story::Say(Pick.After));
        const double Top=Open(Head+30.*Act.Num()+24+36.*After.Num()+36+34.*Gained.Num()+30+56+Foot);
        double Y=Top+Head;
        for(const auto& Row:Act){Write(B,Row,{Left,Y},20,Grey);Y+=30;}
        Y+=24;
        for(const auto& Row:After){Write(B,Row,{Left,Y},22,Dim(Voiced,Bright));Y+=36;}
        Y+=36;
        for(const auto& Row:Gained){Write(B,Row,{Left,Y},22,Warm);Y+=34;}
        const P At(Left+150,Y+30+28-17);
        const FFloorHit Hit{B.Pt(At),P(170,28)*B.L.S,EFloorAction::Choose,R.FindOption(FFloorRoute::EAction::Close)};
        F.Hits.Add(Hit);
        const bool Hot=Hit.Contains(G.Pointer);
        if(Hot) Lit(At.Y,48);
        Write(B,R.Options[0],{Left,At.Y},22,Hot?Gilt:Warm);
        return;
    }

    const double Acts=Step*Page.Choices.Num();
    const FPaper Set=Fit(B,Page,Tallest-Head-Neck-Acts-Foot,SceneWide,Wider);
    // Room for every paragraph from the first, so nothing jumps as they come.
    const double Text=Body(B,Page,Set,{},0,false,false)+Set.Lead;
    const double Height=Head+Text+Neck+Acts+Foot;
    const double Top=Open(Height);
    const FInked Ink_=Inked(F,G.Time,R.Nodes*64+R.Tale,F.TaleLines);
    Body(B,Page,Set,{Left,Top+Head},F.TaleLines,true,true,Ink_);
    if(F.TaleLines<Page.Lines.Num()){
        Write(B,FString::Printf(TEXT("%d / %d"),F.TaleLines,Page.Lines.Num()),{Right,Top+Height-Foot},19,Grey,1);
        return;
    }
    for(int32 I=0;I<Page.Choices.Num();++I){
        const double Y=Top+Head+Text+Neck+Step*(I+.5);
        const bool Ready=R.CanTurn(I);
        const FFloorHit Hit{B.Pt({Left+SceneWide*.5,Y}),P(SceneWide*.5+24,Step*.5-2)*B.L.S,EFloorAction::Choose,I};
        if(Ready) F.Hits.Add(Hit);
        const bool Hot=Ready && Hit.Contains(G.Pointer);
        if(Hot) Lit(Y,Step-10);
        const C Faint(Grey.R,Grey.G,Grey.B,.72f);
        Write(B,FString::FromInt(I+1),{Left+4,Y-11},20,Ready?Gilt:Faint);
        // The rule leads and comes from the numbers; the act is the small line.
        Write(B,R.Options[I],{Left+46,Y-12},22,Ready?Warm:Faint);
        // Under the mouse the small line says what the promised piece does.
        const int32 Piece=Hot?R.SettledChoice(I).Piece:-1;
        const FString Small=Piece>=0?FString(FFloorGear::Info(Piece)):FString(Story::Say(Page.Choices[I].Act));
        float Size=18;
        while(Size>14 && B.Pen.TitleWidth(Small,Size*B.L.S)>(SceneWide-46)*B.L.S) --Size;
        Write(B,Small,{Left+46,Y+15},Size,Ready?Grey:Faint);
    }
}

// The way into a room: whoever minds it speaks over the room itself, then the choice.
void AAfterHoursHUD::DrawRoomTalk(AAfterHoursMode& G)
{
    using namespace TalePaper;
    using A=EFloorAction;
    auto& F=G.Floor;
    const auto& R=F.Route;
    FCombatPaint B(Canvas);
    if(B.L.S<=0) return;
    F.Hits.Reset();
    const auto* Talk=Story::RoomTalk(R.TalkRoom());
    // Once answered, what was said stays a fifth of a second and goes.
    const bool Gone=F.TalkDrop>0;
    if(Gone){
        if(F.TalkDrop>=.2f) return;
        HudOpacity*=1.f-F.TalkDrop/.2f;
    }
    const auto Lines=Gone?F.PartLines:R.TalkLines();
    if(!Talk || Lines.IsEmpty()) return;
    const bool First=Gone?F.bPartFirst:R.Talking==1;
    const bool Answered=Gone?F.bPartAsked:F.bTalkAsked;
    const double Size=22, Lead=34, Gap=14, Row=56;
    // The shop's goods stand across the whole middle, so its words go under them.
    const bool Counter=G.Scene.Site==ESite::Shop;
    const double H=Canvas->SizeY, Half=Canvas->SizeX*.5/B.L.S;
    auto Floor_=[&](double From){
        C Shade=G.SceneShade;
        Shade.A=.86f;
        Wash(B,{0,From},{double(Canvas->SizeX),H-From},Shade,false,true);
    };
    // A second visit is one sentence, set like a chapter's subtitle.
    if(!First){
        const auto Said=Rows(B,Lines[0],24,900);
        const FInked Ink_=Inked(F,G.Time,R.Nodes*4+2,1);
        Floor_(H*.72);
        double Y=790.-36*(Said.Num()-1);
        for(const auto& Part:Said){
            Write(B,Part,{0,Y},24,Ink_.Tint(Part,0,1,false),.5f);
            Y+=36;
        }
        return;
    }
    const int32 Shown=FMath::Min(Gone?F.PartShown:F.TalkShown,Lines.Num());
    const double Wide=Counter?900.:SceneWide;
    const int32 Side=TextSide(G.Scene.Site);
    const double Left=Counter?-Wide*.5:Side<0?-Half+Margin:Half-Margin-Wide, Right=Left+Wide;
    TArray<TArray<FString>> Set;
    for(const TCHAR* Line:Lines) Set.Add(Rows(B,Line,Size,Wide));
    // Room for everything from the start, the answer included, so nothing moves.
    const auto Answer=Rows(B,Story::Say(Talk->Answer),Size,Wide);
    double Text=Answer.Num()*Lead+Gap;
    for(const auto& Rows_:Set) Text+=Rows_.Num()*Lead+Gap;
    // No way out under the watchman's gift: a stray press would give up the
    // first die. The page of dice that follows can still be passed by.
    const bool Out=R.TalkRoom()!=FFloorRoute::ERoom::Fight && R.FindOption(FFloorRoute::EAction::Skip)>=0;
    const double Acts=Row*(Counter?1:Out?3:2);
    const double Height=Head+Text+Neck+Acts+Foot;
    const double Top=Counter?900.-Height:(900.-Height)*.5;
    if(Counter) Floor_(B.Pt({0,Top-70}).Y);
    else Dusk(B,G.SceneShade,Side);
    Write(B,Story::Say({*R.Title,Story::RoomEnglish(R.TalkRoom())}),{Left,Top+40},32,Bright);
    B.Box({Left+36,Top+73},72,2,Gilt);
    const int32 Spoken=Shown+(Answered?1:0);
    const FInked Ink_=Inked(F,G.Time,R.Nodes*4+1,Spoken);
    double Y=Top+Head;
    for(int32 I=0;I<Shown;++I){
        const C Tint=Ink_.Tint(Lines[I],I,Spoken,true);
        for(const auto& Part:Set[I]){
            Write(B,Part,{Left,Y},Size,Tint);
            Y+=Lead;
        }
        Y+=Gap;
    }
    if(Shown<Lines.Num()){
        Write(B,FString::Printf(TEXT("%d / %d"),Shown,Lines.Num()),{Right,Top+Height-Foot},19,Grey,1);
        return;
    }
    if(Answered){
        const C Tint=Ink_.Tint(Story::Say(Talk->Answer),Shown,Spoken,true);
        for(const auto& Part:Answer){
            Write(B,Part,{Left,Y},Size,Tint);
            Y+=Lead;
        }
    }
    // Buttons wait for the head to settle; the ones fading out take no press.
    if(!Gone && !G.TalkReady()) return;
    struct FButton { FString Caption; A Action; C Tint; };
    TArray<FButton,TInlineAllocator<3>> Buttons;
    Buttons.Add({Story::Say(Talk->Do),A::TalkDo,Bright});
    if(!Answered) Buttons.Add({Story::Say(Talk->Ask),A::TalkAsk,Grey});
    if(Out) Buttons.Add({Story::Say({TEXT("离开"),TEXT("Leave")}),A::TalkLeave,Bright});
    // Down the column, or in one row under the counter.
    auto Span=[&](const FButton& It){return 46.+B.Pen.TitleWidth(It.Caption,22*B.L.S)/B.L.S;};
    double X=0;
    if(Counter){
        for(const auto& It:Buttons) X-=(Span(It)+64)*.5;
        X+=32;
    }
    for(int32 I=0;I<Buttons.Num();++I){
        const auto& It=Buttons[I];
        const double Wid=Counter?Span(It):Wide, L=Counter?X:Left;
        const double At=Top+Head+Text+Neck+Row*((Counter?0:I)+.5);
        const FFloorHit Hit{B.Pt({L+Wid*.5,At}),P(Wid*.5+24,Row*.5-2)*B.L.S,It.Action,0};
        if(!Gone) F.Hits.Add(Hit);
        if(!Gone && Hit.Contains(G.Pointer)){
            B.Box({L-20,At},3,Row-12,Gilt);
            Wash(B,B.Pt({L-18,At-(Row-12)*.5}),P(Wid+36,Row-12)*B.L.S,C(Gilt.R,Gilt.G,Gilt.B,.13f));
        }
        Write(B,FString::FromInt(I+1),{L+4,At},20,Gilt);
        Write(B,It.Caption,{L+46,At},22,It.Tint);
        X+=Wid+64;
    }
}

// Three boons over the painted sky, low enough to leave the die clear.
void AAfterHoursHUD::DrawBoon(AAfterHoursMode& G)
{
    using namespace TalePaper;
    using A=EFloorAction;
    auto& F=G.Floor;
    const auto& R=F.Route;
    FCombatPaint B(Canvas);
    if(B.L.S<=0) return;
    F.Hits.Reset();
    // The cards drop a little into place and fall out of frame when chosen.
    const bool Leaving=G.Flow.Moving();
    const double Fall=Leaving ? 420.*FMath::Square(FMath::Clamp(G.Flow.Age/FOpeningFlow::Stow,0.f,1.f))
        : G.Flow.Busy() ? -30.*(1.-FMath::SmoothStep(0.f,1.f,G.Flow.Still/.35f)) : 0.;
    const double Top=668+Fall, Tall=180, Low=874+Fall;
    const C Pale=B.Paper, Soft=B.Mist, Shade(.004f,.008f,.014f,.74f), Lit(.10f,.07f,.035f,.86f);
    auto Card=[&](P At,double W,double H,A Action,int32 Arg){
        const FFloorHit Hit{B.Pt(At),P(W,H)*(.5*B.L.S),Action,Arg};
        F.Hits.Add(Hit);
        const bool Hot=Hit.Contains(G.Pointer);
        B.Bar(At,W,H,Hot?Lit:Shade,10);
        return Hot;
    };
    // Wrapped and centred, returning where the next block starts.
    auto Block=[&](const FString& Text,double X,double Y,float Size,double Column,C Tint){
        for(const auto& Part:Rows(B,Text,Size,Column)){
            Type(B,Part,{X,Y},Size,Tint,.5f);
            Y+=Size*1.4;
        }
        return Y;
    };
    auto Below=[&](const FString& Caption,A Action){
        Card({0,Low},230,38,Action,0);
        Type(B,Caption,{0,Low},20,Pale,.5f);
    };
    auto Name=[&](const FFloorDie& Die,P At,double Max){
        if(Die.bCursedLocked) Type(B,Die.Name(),At,22,B.Red,.5f);
        else B.DieName(Die.Name(),FFloorDie::TierOf(Die.Kind),At,21,Max);
    };
    auto Pips=[&](const FString& Faces,P At){
        for(int32 I=0;I<6;++I) B.Face(Faces[I]-TEXT('0'),At+P((I-2.5)*32,0),27,Pale);
    };

    if(Leaving || F.BoonPick<0){
        TArray<int32> Offer=G.Flow.Cards;
        if(!Leaving){ Offer.Reset(); for(const int32 Id:R.BoonOffer()) Offer.Add(Id); }
        for(int32 I=0;I<Offer.Num();++I){
            const int32 Id=Offer[I];
            const auto& Text=Story::BoonText(Id);
            const double X=390.*(I-.5*(Offer.Num()-1));
            const bool Hot=Card({X,Top+Tall*.5},370,Tall,A::BoonCard,Id);
            // Boons that hand over a better die wear its rarity.
            if(Id==R.BoonWager || Id==R.BoonTrade)
                B.DieName(Story::Say(Text.Name),Id==R.BoonWager?2:1,{X,Top+30},25,340);
            else Type(B,Story::Say(Text.Name),{X,Top+30},25,Hot?B.Gold:Pale,.5f);
            const double Y=Block(Story::Say(Text.Rule),X,Top+68,19,338,Pale);
            Block(Story::Say(Text.Flavor),X,FMath::Max(Y+8,Top+126),16,338,Soft);
        }
        Below(Story::Say({TEXT("什么都不要"),TEXT("Take nothing")}),A::BoonSkip);
        return;
    }
    Below(Story::Say({TEXT("返回"),TEXT("Back")}),A::BoonBack);
    const int32 Id=F.BoonPick;
    if(Id==R.BoonKnife && F.BoonDie>=0){
        const auto& Die=R.Bag[F.BoonDie];
        B.Bar({0,Top+Tall*.5},640,Tall,Shade,10);
        Name(Die,{0,Top+30},360);
        Pips(Die.Faces,{0,Top+70});
        // First the face to cut, then what it becomes.
        int32 Shown=0, Count=0;
        TArray<int32,TInlineAllocator<6>> Args;
        for(int32 I=0;I<6;++I){
            if(F.BoonSide<0){if(!I || Die.Faces[I]!=Die.Faces[I-1]) Args.Add(I);}
            else if(Die.Faces[F.BoonSide]-TEXT('0')!=I+1) Args.Add(I+1);
        }
        if(F.BoonSide>=0){
            B.Face(Die.Faces[F.BoonSide]-TEXT('0'),{-255,Top+135},44,B.Gold);
            Type(B,TEXT("→"),{-210,Top+135},26,Soft,.5f);
        }
        for(int32 Arg:Args){
            const P At((Shown++-.5*(Args.Num()-1))*66+(F.BoonSide>=0?25:0),Top+135);
            const bool Hot=Card(At,56,56,A::BoonSub,Arg);
            B.Face(F.BoonSide<0?Die.Faces[Arg]-TEXT('0'):Arg,At,42,Hot?B.Gold:Pale);
        }
        return;
    }
    TArray<FFloorDie> Dice;
    TArray<int32> Args;
    if(Id==R.BoonExtra || Id==R.BoonWager){
        for(int32 Kind:R.BoonDice(Id)){Args.Add(Dice.Num()); Dice.Emplace(Kind);}
    }else{
        // Twins in the bag show once.
        TSet<FString> Listed;
        for(int32 I=0;I<R.Bag.Num();++I){
            if(Id==R.BoonKnife?!R.BoonCarvable(I):!R.BoonTradeable(I)) continue;
            bool bSeen=false;
            Listed.Add(R.Bag[I].Label(),&bSeen);
            if(bSeen) continue;
            Args.Add(I);
            Dice.Add(R.Bag[I]);
        }
    }
    const double Wide=FMath::Min(370.,1180./FMath::Max(1,Dice.Num())-12);
    for(int32 I=0;I<Dice.Num();++I){
        const double X=(Wide+12)*(I-.5*(Dice.Num()-1));
        Card({X,Top+Tall*.5},Wide,Tall,A::BoonSub,Args[I]);
        Name(Dice[I],{X,Top+28},Wide-20);
        Pips(Dice[I].Faces,{X,Top+66});
        Block(Dice[I].Info(),X,Top+106,16,Wide-26,Pale);
    }
}

void AAfterHoursHUD::DrawArchives(AAfterHoursMode& G)
{
    using namespace TalePaper;
    using A=EFloorAction;
    auto& F=G.Floor;
    FCombatPaint B(Canvas);
    const int32 Side=F.ArchiveSide;
    auto Hit=[&](P At,P Half,int32 Arg){
        const int32 I=F.Hits.Add(FFloorHit{B.Pt(At),Half*B.L.S,A::Archives,Arg});
        return F.MenuIndex>=0?F.MenuIndex==I:F.Hits[I].Contains(G.Pointer);
    };
    for(int32 I=0;I<TaleGroups;++I){
        const P At(-540,250+I*60+(I>=6?16:0));
        const bool Hot=Hit(At,{170,26},I);
        if(Side==I) B.Box(At-P(156,0),3,32,B.Gold);
        const FString Name=I<6?FString(Story::Ruin(I)):I<9?FString(Story::HeroTitle(I-6)):
            FString(Story::Say({TEXT("路上"),TEXT("On the Road")}));
        const float Size=Story::IsLatin(Name)?19:23;
        Type(B,Name,At-P(140,0),Hot?Size+2:Size,Hot || Side==I?B.Gold:B.Paper);
    }
    const bool Road=Side==9;
    const int32 First=Side<6?2*Side:Road?RoadFirst:12+3*(Side-6);
    const int32 Count=Side<6?2:Road?TaleCount-RoadFirst:3;
    const bool Known=Side<6 && (F.Records&(1<<Side));
    const int32 Id=F.ArchiveId;
    if(Id>=First && Id<First+Count && (F.Pages&(1<<Id))){
        const auto& Page=Tale(Id);
        const double Left=-205;
        Write(B,Story::Say(Page.Title),{Left,244},28,Bright);
        B.Box({Left+36,270},72,2,Gilt);
        const double Acts=866-34*Page.Choices.Num();
        const bool Latin=Story::IsLatin(Story::Say(Page.Lines[0]));
        const FPaper Set=Fit(B,Page,Acts-300-22,Latin?700:600,780);
        Body(B,Page,Set,{Left,304},Page.Lines.Num(),false,true);
        for(int32 I=0;I<Page.Choices.Num();++I)
            Write(B,Story::Say(Page.Choices[I].Act),{Left,Acts+20+34.*I},18,Grey);
        return;
    }
    if(Side<6){
        Type(B,Known?Story::Relic(Side):Story::Unfiled(),{-230,250},26,Known?B.Gold:B.Mist);
        if(Known){
            const auto Note=Rows(B,Story::RelicNote(Side),21,820);
            for(int32 J=0;J<Note.Num();++J) Type(B,Note[J],{-230,300.+32*J},21,B.Paper);
        }
    }
    for(int32 I=0;I<Count;++I){
        const int32 Index=First+I;
        const bool Read=(F.Pages&(1<<Index))!=0;
        // Nine pages from the road stand closer than two or three.
        const P At(180,Road?250.+I*69:(Side<6?431:331)+I*112.);
        const bool Hot=Read && Hit(At,{410,Road?31.:48.},TaleGroups+Index);
        // No strip behind an entry: only the one pointed at is marked.
        const double Tall=Road?52:76;
        if(Hot){
            B.Box(At-P(410,0),3,Tall,Gilt);
            Wash(B,B.Pt(At-P(408,Tall*.5)),P(700,Tall)*B.L.S,C(Gilt.R,Gilt.G,Gilt.B,.13f));
        }
        Write(B,FString::Printf(TEXT("%02d"),Index+1),At-P(374,0),20,Read?Gilt:Grey);
        if(Read) Write(B,Story::Say(Tale(Index).Title),At-P(284,0),Hot?26:24,Hot?Bright:Warm);
    }
    const auto Mark=Rows(B,Reconcile(Side,F.Records,F.Pages),21,820);
    for(int32 J=0;J<Mark.Num();++J) Type(B,Mark[J],{180,690.+32*J},21,B.Gold,.5f);
}

// Reuse B's room dissolve. If the camera stays in the same set, interpolate
// both pose components through the black frame, including the return to play.
void AAfterHoursMode::TravelTale()
{
    Floor.TaleLines=1;
    Floor.TaleAge=0;
    Floor.TaleGuard=Time+.20;
    FSceneKey Target=Scene;
    SceneFor(Floor.Route,Target);
    if(Floor.Route.ReadingTale()) StowRack();
    if(StoryEnabled()){
        Floor.bTaleGlide=Target==Scene;
        Floor.TaleFrom=Cam->GetActorTransform();
        TravelStory(Target,EShot::None,true);
    }else{
        SetScene(Target);
        if(Floor.Route.ReadingTale()) PoseTale(0);
        else PoseCamera();
    }
}

void AAfterHoursMode::GlideTale(float Fade)
{
    if(!Floor.bTaleGlide) return;
    if(Floor.Route.ReadingTale()) PoseTale(0);
    else PoseCamera();
    const auto& From=Floor.TaleFrom;
    const double T=FMath::SmoothStep(0.f,.5f,Fade);
    Cam->SetActorLocationAndRotation(FMath::Lerp(From.GetLocation(),Cam->GetActorLocation(),T),
        FQuat::Slerp(From.GetRotation(),Cam->GetActorQuat(),T));
    if(Fade>=.5f) Floor.bTaleGlide=false;
}

void AAfterHoursMode::PoseTale(float Dt)
{
    if(!Floor.Route.ReadingTale() || Floor.bPaused || Floor.bSelecting) return;
    Floor.TaleAge+=Dt;
    const FVector Ahead=(SceneLook-SceneEye).GetSafeNormal()
        .RotateAngleAxis(9.*TalePaper::TextSide(Tale(Floor.Route.Tale).Site),FVector::UpVector);
    const double Push=4.*(1.-FMath::Exp(-.12*Floor.TaleAge));
    Cam->SetActorLocationAndRotation(SceneEye+Push*Ahead,Ahead.ToOrientationQuat());
}

// A room is first seen level, from where its rival would be met. The head
// lifts into the talk, and lowers to the table once the words have faded.
void AAfterHoursMode::PoseTalk(float Dt)
{
    const auto& R=Floor.Route;
    const bool In=!Floor.bSelecting && !R.bCombat && !R.bEnded && !R.IsMap() && R.Map.IsValidIndex(R.Current);
    const bool Talking=In && R.Talking && (!bFloorCheck || bTalkCheck);
    if(!Talking && Floor.TalkDrop<0) return;
    const bool Counter=In && ((Scene.Site==ESite::Shop && R.InShopRoom()) ||
        (Scene.Site==ESite::Lounge && R.Map[R.Current].Type==FFloorRoute::ERoom::Rest));
    // The shop and the lounge already have a view to begin from.
    const bool Own=RoomView.Eyes.Num()>0;
    const FVector Eye=Own?RoomView.Eyes[0]:SceneEye;
    const FQuat Level=Own?RoomView.Angles[0].Quaternion():(SceneLook-SceneEye).GetSafeNormal()
        .RotateAngleAxis(9.*TalePaper::TextSide(Scene.Site),FVector::UpVector).ToOrientationQuat();
    auto Soft=[](double T){T=FMath::Clamp(T,0.,1.); return T*T*T*(T*(T*6-15)+10);};
    if(Talking){
        if(Floor.TalkDrop!=0){
            // Behind black, or back from a save half way through, it is just there.
            Floor.TalkRise=StoryView.Busy() || Floor.TalkShown>1?.7f:0.f;
            Floor.TalkFrom=Cam->GetActorTransform();
        }
        Floor.TalkDrop=0;
        Floor.TalkRise=FMath::Min(.7f,Floor.TalkRise+Dt);
        const double E=Soft(Floor.TalkRise/.7);
        Cam->SetActorLocationAndRotation(FMath::Lerp(Floor.TalkFrom.GetLocation(),Eye,E),
            FQuat::Slerp(Floor.TalkFrom.GetRotation(),Level,E));
        RoomView.Velocity=FVector::ZeroVector;
        RoomView.Speed=FRotator::ZeroRotator;
        return;
    }
    // Leaving for the map does not bow first.
    if(!In){
        Floor.TalkDrop=-1;
        PoseCamera();
        return;
    }
    Floor.TalkDrop+=Dt;
    const double E=Soft((Floor.TalkDrop-.2)/.7);
    if(!Counter) Cam->SetActorLocationAndRotation(FMath::Lerp(Eye,FVector(-17.4,0,57.68),E),
        FQuat::Slerp(Level,FRotator(-74,0,0).Quaternion(),E));
    if(Floor.TalkDrop>=.9f) Floor.TalkDrop=-1;
}

void AAfterHoursMode::TaleInput(APlayerController* PC,bool Left,bool Right)
{
    auto& R=Floor.Route;
    const int32 Count=Tale(R.Tale).Lines.Num();
    auto Down=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    const bool Esc=Down(EKeys::Escape);
    if(Down(EKeys::F5)){FloorAction(EFloorAction::SaveRun);return;}
    if(Down(EKeys::F9) && Floor.bHasSave){FloorAction(EFloorAction::LoadRun);return;}
    const bool Next=Left || Down(EKeys::Enter) || Down(EKeys::SpaceBar);
    if(!R.TaleStep && Floor.TaleLines<Count){
        if(Esc || Right) Floor.TaleLines=Count;
        else if(Next) ++Floor.TaleLines;
        Floor.Hits.Reset();
        return;
    }
    if(Esc){FloorAction(EFloorAction::Pause);return;}
    if(Time<Floor.TaleGuard) return;
    if(R.TaleStep==1){
        if(Next) FloorAction(EFloorAction::Choose,R.FindOption(FFloorRoute::EAction::Close));
        return;
    }
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three};
    for(int32 I=0;I<3;++I)
        if(Down(Keys[I]) && R.CanTurn(I)){FloorAction(EFloorAction::Choose,I);return;}
    if(!Left) return;
    for(const auto Hit:Floor.Hits)
        if(Hit.Action==EFloorAction::Choose && R.CanTurn(Hit.Arg) && Hit.Contains(Pointer)){
            FloorAction(Hit.Action,Hit.Arg);
            return;
        }
}

// -FloorCheck -TaleCheck [-StoryEnglish]. No file-backed profile and no combat.
void AAfterHoursMode::TaleCheck(APlayerController* PC)
{
    if(!bFloorCheck || Time<PhaseAt || FScreenshotRequest::IsScreenshotRequested()) return;
    auto& F=Floor;
    auto& R=F.Route;
    const TCHAR* Names[]={TEXT("Prose"),TEXT("Letter"),TEXT("Ledger"),TEXT("Log"),TEXT("Longest"),
        TEXT("Disabled"),TEXT("After"),TEXT("Empty"),TEXT("Partial"),TEXT("Complete"),TEXT("Open")};
    // -TaleAll photographs every page in full, to check the fit of each.
    const bool All=FParse::Param(FCommandLine::Get(),TEXT("TaleAll"));
    const int32 Count=All?TaleCount:int32(UE_ARRAY_COUNT(Names));
    if(TestPhase>=2*Count){
        UE_LOG(LogTemp,Display,TEXT("TALE: shots complete"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const int32 Step=TestPhase/2;
    const bool English=FParse::Param(FCommandLine::Get(),TEXT("StoryEnglish"));
    if(TestPhase%2){
        int32 W,H;
        PC->GetViewportSize(W,H);
        const FString Name=All?FString::Printf(TEXT("Page%02d"),Step):FString(Names[Step]);
        UE_LOG(LogTemp,Display,TEXT("TALE: shot %s %dx%d page %d"),*Name,W,H,R.Tale);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Tale_%s_%s_%dx%d.png"),English?TEXT("en"):TEXT("zh"),*Name,W,H),true,false);
        ++TestPhase;
        PhaseAt=Time+.2f;
        return;
    }
    if(All || Step<6){
        int32 Longest=0, Most=0;
        for(int32 Id=0;Id<TaleCount;++Id){
            int32 Size=0;
            for(const auto& Line:Tale(Id).Lines) Size+=FCString::Strlen(Story::Say(Line));
            if(Size>Most){Most=Size;Longest=Id;}
        }
        const int32 Ids[]={1,2,0,4,Longest,16};
        const int32 Id=All?Step:Ids[Step];
        StowRack();
        R.Start(74,Id<12 || Id>=RoadFirst?0:(Id-12)/3,0,Id<12?Id/4+1:Id<RoadFirst?1:1+(Id-RoadFirst)/3);
        R.Gold=30;
        // The sixth shot is at one health with nothing to spare.
        if(!All && Step==5) R.HP=1;
        R.Rehearse(FFloorRoute::ERoom::Tale,Id);
        F.Hero=R.Hero;
        F.TaleLines=Tale(R.Tale).Lines.Num();
        F.TaleAge=1.f;
        SyncScene();
        PoseTale(0);
    }else if(Step==6){
        R.Start(74,0);
        R.Gold=30;
        R.Rehearse(FFloorRoute::ERoom::Tale,0);
        F.TaleLines=Tale(0).Lines.Num();
        FloorAction(EFloorAction::Choose,1);
        if(!R.ReadingTale() || R.TaleStep!=1){
            UE_LOG(LogTemp,Error,TEXT("TALE: shot setup failed"));
            FPlatformMisc::RequestExit(false);
            return;
        }
    }else{
        F.bSelecting=true;
        F.Menu=FFloorPlay::EMenu::Archives;
        F.MenuIndex=INDEX_NONE;
        F.ArchiveSide=0;
        F.ArchiveId=Step==10?1:INDEX_NONE;
        F.Pages=Step==7?0:Step==8?1:3;
        F.Records=Step>=9?1:0;
    }
    ++TestPhase;
    PhaseAt=Time+1.2f;
}
