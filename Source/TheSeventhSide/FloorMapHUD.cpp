#include "AfterHoursMode.h"
#include "StoryTales.h"
#include "CombatPaint.h"
#include "Misc/App.h"

void AAfterHoursHUD::DrawRoomMap(AAfterHoursMode& G)
{
    using namespace DiceTable;
    using Action=EFloorAction;
    using Room=FFloorRoute::ERoom;
    using Icon=ECombatIcon;
    using P=FVector2D;
    using C=FLinearColor;
    auto& F=G.Floor;
    const auto& R=F.Route;
    FCombatPaint B(Canvas);
    if(!R.IsMap() || B.L.S<=0) return;
    const C Ink(.004f,.019f,.025f), Veil(.002f,.012f,.022f,.84f),
        Dark(.004f,.023f,.031f), Ash(.057f,.121f,.139f), Fog(.24f,.435f,.436f),
        Brass(.78f,.485f,.154f);
    const double W=FMath::Min(793.,B.L.X/B.L.S-33.);
    const int32 Last=R.Map.Last().Rank;
    const double Gap=(2*W-195.)/Last;
    // Fewer rooms leave space for larger stamps.
    const float Grow=R.bOldRoads?1.f:1.17f;
    const int32 Bandage=R.FindOption(FFloorRoute::EAction::UseBandage);
    const P Mouse=B.Local(G.Pointer);
    auto Position=[&](int32 Id){
        const auto& N=R.Map[Id];
        const double X=N.Type==Room::Boss ? W-83. : -W+83.+Gap*N.Rank;
        const P At(X,453.+(N.Row-3)*67.);
        if(R.bOldRoads || N.Type==Room::Boss || !Id) return At;
        // Stamped by hand, a little off the grid. The same run always looks the same.
        FRandomStream Hand(int32(HashCombine(uint32(R.MapStamp()),uint32(Id)*0x9e3779b1u)));
        Hand.GetUnsignedInt();
        const double Side=Hand.FRandRange(-.15f,.15f)*Gap;
        return At+P(Side,Hand.FRandRange(-17.f,17.f));
    };
    auto Button=[&](P Pos,float Width,float Height,Action Act,int32 Arg=0){
        const FFloorHit Item{B.Pt(Pos),P(Width,Height)*(.5*B.L.S),Act,Arg};
        F.Hits.Add(Item);
        return Item.Contains(G.Pointer);
    };
    auto Dot=[&](P At,float Size,C Color){B.Bar(At,Size,Size,Color,Size*.5f);};
    auto Tone=[&](Room Type){
        switch(Type){
        case Room::Boss:
        case Room::Elite:return B.Red;
        case Room::Recycle:
        case Room::Rest:return B.Ice;
        case Room::Shop:
        case Room::Cache:return B.Gold;
        default:return B.Paper;
        }
    };
    auto Stamp=[&](Room Type,P At,float Size,C Color){
        Icon Mark;
        switch(Type){
        case Room::Fight: Mark=Icon::Sword; break;
        case Room::Elite: Mark=Icon::Flame; break;
        case Room::Rest: Mark=Icon::Heart; break;
        case Room::Recycle:{
            // A dustbin: handle, lid, ribbed can.
            const float U=Size/24.f;
            B.Bar(At-P(0,10.2*U),8*U,4*U,Color,1.6f*U);
            B.Bar(At-P(0,7.2*U),21*U,3.4f*U,Color,1.6f*U);
            B.Bar(At+P(0,3.4*U),16.4f*U,15.6f*U,Color,2.6f*U);
            for(int32 K=-1;K<=1;++K) B.Bar(At+P(K*4.4*U,3.3*U),1.9f*U,9.6f*U,Ink,.9f*U);
            return;
        }
        case Room::Shop: B.Label(TEXT("¥"),At,Size*1.2f,Color); return;
        case Room::Cache:{
            const float U=Size/24.f;
            B.Bar(At,21*U,16*U,Color,3*U);
            B.Box(At-P(0,2*U),21*U,2*U,Ink);
            B.Bar(At-P(0,U),7*U,8*U,Ink,1.5*U);
            B.Bar(At-P(0,U),3*U,4*U,Color,U);
            return;
        }
        case Room::Boss: Mark=Icon::Skull; break;
        case Room::Tale:{
            const float U=Size/24.f;
            B.Box(At+P(0,3*U),17*U,16*U,Color);
            B.Box(At-P(3*U,8*U),11*U,6*U,Color);
            B.Line(At+P(3*U,-11*U),At+P(8*U,-6*U),Color,1.5f*U);
            B.Box(At+P(0,1*U),11*U,1.5f*U,Ink);
            B.Box(At+P(-2*U,5*U),7*U,1.5f*U,Ink);
            return;
        }
        case Room::Unknown: B.Label(TEXT("?"),At,Size,Color);return;
        default: Mark=Icon::Check;break;
        }
        B.Mark(Mark,At,Size,Color);
    };

    int32 Hover=INDEX_NONE;
    for(int32 Id=0;Id<R.Map.Num();++Id){
        const int32 Key=R.Destinations.Find(Id);
        const P At=Position(Id);
        if(Key>=0){
            if(Button(At,66*Grow,66*Grow,Action::Choose,Key)) Hover=Id;
        }else if((Mouse-At).SizeSquared()<FMath::Square(Id==R.Map.Num()-1?37.:25.)) Hover=Id;
    }
    // Animate only the stamp under the mouse. The hit regions and lanes
    // stay fixed while the pointer moves between nearby rooms.
    F.RoomHover.SetNumZeroed(R.Map.Num());
    const float HoverStep=FMath::Min(1.f,float(FApp::GetDeltaTime())*9.f);

    DrawRect(Veil,0,0,Canvas->SizeX,Canvas->SizeY);
    for(int32 I=0;I<3;++I){
        int32 Front=Last, Back=0;
        for(const auto& N:R.Map) if(N.Zone==I){Front=FMath::Min(Front,N.Rank);Back=FMath::Max(Back,N.Rank);}
        const double Left=-W+83.+Gap*(Front-.5);
        const double Right=-W+83.+Gap*(Back+.5);
        const double Mid=(Left+Right)*.5;
        const C Hue=I==R.Stage?B.Gold:B.Mist;
        B.FloatingLabel(FFloorRoute::AreaName(I),{Mid,190},22,Hue);
    }

    // Draw all lane curves in one batch, with a one-pixel feather on each
    // edge. A continuous normal at the joins keeps diagonals smooth at 720p.
    TArray<FCanvasUVTri> Lanes;
    Lanes.Reserve(7000);
    auto Stroke=[&](P A,P Z,C Color,float Width){
        const P D=Z-A;
        const int32 Segments=D.Y==0?1:16;
        P Prev[4];
        const double Rim=.66/B.L.S;
        const double Half=FMath::Max(double(Width)*.5,Rim);
        const double Offset[]={-Half-Rim,-Half+Rim,Half-Rim,Half+Rim};
        const C Shade[]={Ink,Color,Color,Ink};
        for(int32 K=0;K<=Segments;++K){
            const double T=double(K)/Segments;
            const P Tip(A.X+D.X*T,A.Y+D.Y*T*T*(3-2*T));
            const P N=P(-D.Y*6*T*(1-T),D.X).GetSafeNormal();
            P Now[4];
            for(int32 J=0;J<4;++J) Now[J]=B.Pt(Tip+N*Offset[J]);
            if(K) for(int32 J=0;J<3;++J){
                auto& Left=Lanes.AddDefaulted_GetRef();
                Left.V0_Pos=Prev[J]; Left.V1_Pos=Now[J]; Left.V2_Pos=Now[J+1];
                Left.V0_Color=Left.V1_Color=Shade[J]; Left.V2_Color=Shade[J+1];
                auto& Right=Lanes.AddDefaulted_GetRef();
                Right.V0_Pos=Prev[J]; Right.V1_Pos=Now[J+1]; Right.V2_Pos=Prev[J+1];
                Right.V0_Color=Shade[J]; Right.V1_Color=Right.V2_Color=Shade[J+1];
            }
            for(int32 J=0;J<4;++J) Prev[J]=Now[J];
        }
    };
    for(int32 Id=0;Id<R.Map.Num();++Id){
        const int32 Step=R.Trail.Find(Id);
        for(int32 To:R.Map[Id].Next){
            const bool Used=Step>=0 && R.Trail.IsValidIndex(Step+1) && R.Trail[Step+1]==To;
            const bool Available=R.CanReach(R.Current,Id);
            const C Tint=Used?Brass:Available?Fog:Ash;
            const float Width=Used?3.4f:Available?2.4f:1.5f;
            const P A=Position(Id), Z=Position(To);
            Stroke(A,Z,Tint,Width);
            if(Z.X-A.X>Gap*2){
                const P Mid=(A+Z)*.5;
                B.Line(Mid-P(6,6),Mid+P(2,0),Tint,Width);
                B.Line(Mid-P(6,-6),Mid+P(2,0),Tint,Width);
            }
        }
    }

    Canvas->K2_DrawTriangle(nullptr,MoveTemp(Lanes));
    for(int32 Id=0;Id<R.Map.Num();++Id){
        const Room Type=R.VisibleRoom(Id);
        const P At=Position(Id);
        const bool Boss=Type==Room::Boss;
        const int32 Key=R.Destinations.Find(Id);
        const bool Here=R.Current==Id, Done=R.Trail.Contains(Id);
        const bool Open=R.CanReach(R.Current,Id);
        const bool Dim=!Open && !Done;
        const C Hue=Key>=0?B.Gold:Here?B.Ice:Done?Brass:Dim?Ash:Tone(Type);
        float& Amount=F.RoomHover[Id];
        Amount=FMath::Clamp(Amount+(Id==Hover?HoverStep:-HoverStep),0.f,1.f);
        const float Scale=1.f+.12f*FMath::SmoothStep(0.f,1.f,Amount);
        const float Size=Scale*(Boss?71.f:Grow*(Key>=0?58.f:Here?51.f:Done?39.f:42.f));
        if(Here || Boss){
            Dot(At,Size+12,Hue);
            Dot(At,Size+8,Ink);
        }
        Dot(At,Size+3,Ink);
        Dot(At,Size,Key>=0 || Here || Done || Boss?Hue:Dim?Ash:Fog);
        const bool Solid=Here && Type!=Room::Cache && Type!=Room::Recycle && Type!=Room::Tale;
        if(!Solid) Dot(At,Size-(Boss || Key>=0?5:3),Dim?Dark:Ink);
        Stamp(Type,At,Scale*(Boss?44:Grow*(Key>=0?33:Here?30:24)),Solid?Ink:Key>=0?Tone(Type):Hue);
        if(Done && !Here && (Type<=Room::Recycle || Type==Room::Cache || Type==Room::Shop || Type==Room::Tale)){
            const P Badge=At+P(-13,14)*(Scale*Grow);
            Dot(Badge,18*Scale,Brass);
            B.Mark(Icon::Check,Badge,14*Scale,Ink);
        }
    }

    B.FloatingLabel(R.LayerName(),{-W+64,110},29,B.Paper,194,0);
    B.FloatingLabel(R.Progress(),{-W+64,146},17,B.Mist,202,0);
    if(R.CanReturn()){
        const P ReturnAt(-86.,110);
        const bool Hot=Button(ReturnAt,216,46,Action::Choose,R.FindOption(FFloorRoute::EAction::Back));
        B.FloatingLabel(TEXT("返回当前节点"),ReturnAt,21,Hot?B.Paper:B.Gold,216);
    }else if(R.Note.StartsWith(TEXT("残页入档  "))){
        // The receipt names the page in the chosen language; the numbers sit below.
        FString Head,Delta;
        if(!R.Note.Split(TEXT("    "),&Head,&Delta)) Head=R.Note;
        for(int32 Id=0;Id<TaleCount;++Id)
            if(Head==FString(TEXT("残页入档  "))+Tale(Id).Title.Zh){Head=FString(TEXT("残页入档  "))+Story::Say(Tale(Id).Title);break;}
        B.FloatingLabel(Head,{-86.,105},21,B.Paper,540);
        B.FloatingLabel(Delta,{-86.,137},18,B.Mist,540);
    }else if(!R.Note.IsEmpty()) B.FloatingLabel(R.Note,{-86.,110},20,B.Mist,260);

    B.FloatingMark(Icon::Heart,{W-430,110},25,B.Red);
    B.FloatingLabel(FString::Printf(TEXT("%d / 90"),R.HP),{W-374,110},20,B.Paper,82);
    B.Coins({W-106,110},22,B.Gold);
    B.FloatingLabel(FString::FromInt(R.Gold),{W-84,110},21,B.Gold,60,0);
    {
        const P At(W-262,110);
        const bool Hot=Button(At,103,44,Action::Gear);
        const P Up(0,Hot?2:0);
        const C Tint=Hot?B.Gold:B.Paper;
        B.FloatingLabel(TEXT("装备"),At-P(17,0)-Up,20,Tint,44,.5f,Hot?.8f:0.f);
        B.FloatingLabel(FString::FromInt(R.Gear.Num()),At+P(24,0)-Up,20,Tint,37,.5f,Hot?.8f:0.f);
    }
    {
        const P At(W-170,110);
        const bool Hot=Button(At,72,48,Action::Bag);
        B.FloatingMark(Icon::Die,At-P(13,Hot?2:0),Hot?28:25,Hot?B.Gold:B.Paper);
        B.FloatingLabel(FString::FromInt(G.Floor.Route.Bag.Num()),At+P(7,Hot?-2:0),21,Hot?B.Gold:B.Paper,40,0);
    }
    const Room Legend[]={Room::Fight,Room::Elite,Room::Unknown,Room::Rest,Room::Recycle,Room::Cache,Room::Shop};
    const double Space=FMath::Min(153.,(2*W-70.-(Bandage>=0?208.:0.))/7.);
    if(G.ResetHeld>.03f && G.ResetHeld<1.f){
        B.Ring({-96,775},13,G.ResetHeld,B.Gold,3);
        B.FloatingLabel(TEXT("长按 R 重新开始"),{15,775},20,B.Paper);
    }else for(int32 I=0;I<7;++I){
        const P At((I-3.)*Space-(Bandage>=0?106.:0.),779);
        const Room Kind=Legend[I];
        Stamp(Kind,At-P(36,0),25,Tone(Kind));
        B.FloatingLabel(FFloorRoute::RoomName(Kind),At+P(14,0),20,B.Paper);
    }
    if(Bandage>=0){
        const P At(W-145,779);
        const bool Hot=Button(At,190,46,Action::Choose,Bandage);
        B.FloatingMark(Icon::Heart,At-P(62,0),22,B.Ice);
        B.FloatingLabel(TEXT("绷带  +8"),At+P(16,Hot?-2:0),20,Hot?B.Gold:B.Paper,145,.5f,Hot?.8f:0.f);
    }
}
