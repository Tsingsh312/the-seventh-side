#include "AfterHoursMode.h"
#include "CombatPaint.h"
#include "Engine/Texture2D.h"
#include "ProceduralMeshComponent.h"

namespace DiceTable::LessonArt
{
    // The zero-alpha interior preserves both the 3D lighting and the UI
    // underneath. Overlapping apertures share a single falloff.
    struct FWindow
    {
        FVector2D Center, Half;
        double Corner, Feather;
        double Opacity(FVector2D P) const
        {
            const FVector2D D=(P-Center).GetAbs()-Half+FVector2D(Corner,Corner);
            if(D.X>=Corner+Feather || D.Y>=Corner+Feather) return 1.;
            const double A=FMath::Max(0.,D.X), B=FMath::Max(0.,D.Y);
            return FMath::SmoothStep(Corner,Corner+Feather,FMath::Sqrt(A*A+B*B));
        }
    };
    static UTexture2D* MakeMask(const FCombatPaint& Brush,TConstArrayView<FWindow> Windows)
    {
        const int32 W=FMath::Clamp(Brush.C->SizeX/3,320,800);
        const int32 H=FMath::Clamp(Brush.C->SizeY/3,180,512);
        TArray64<uint8> Pixels;
        Pixels.Init(255,W*H*4);
        for(int32 Y=0;Y<H;++Y) for(int32 X=0;X<W;++X){
            const auto P=Brush.Local({(X+.5)*Brush.C->SizeX/W,(Y+.5)*Brush.C->SizeY/H});
            double Alpha=1;
            for(const auto& Window:Windows) Alpha=FMath::Min(Alpha,Window.Opacity(P));
            Pixels[4*(Y*W+X)+3]=uint8(Alpha*255+.5);
        }
        auto* Mask=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Pixels);
        Mask->Filter=TF_Bilinear;
        Mask->AddressX=Mask->AddressY=TA_Clamp;
        Mask->UpdateResource();
        return Mask;
    }
}

void AAfterHoursHUD::DrawLesson(AAfterHoursMode& G)
{
    using namespace DiceTable;
    using Cue=FFloorLesson::ECue;
    using Icon=ECombatIcon;
    using P=FVector2D;
    using C=FLinearColor;
    auto& F=G.Floor;
    const auto& L=F.Lesson;
    const Cue Step=L.Cue;
    F.Hits.Reset();
    FCombatPaint B(Canvas);
    if(B.L.S<=0) return;
    const FIntPoint Size(Canvas->SizeX,Canvas->SizeY);
    // Bodies have stopped moving. Rebuild only at a new cue or a resize.
    if(MaskCue!=Step || FocusSize!=Size || !FocusMask){
        MaskCue=Step;
        FocusSize=Size;
        TArray<LessonArt::FWindow> Spots;
        FocusCaption={0,431};
        if(Step==Cue::Resolve){
            Spots.Add({{186,36},{92,21},14,15});
            Spots.Add({{-376,868},{196,30},18,20});
            Spots.Add({{176,864},{42,21},14,15});
            Spots.Add({{484,864},{79,28},26,28});
        }else{
            for(int32 I=0;I<G.TableCount();++I){
                const P At=B.Local(P(Project(G.Dice[I]->GetComponentLocation())));
                Spots.Add({At,{44,44},29,56});
                Spots.Add({BadgeCenters[I],{24,18},17,36});
            }
            if(Step==Cue::Throw){
                Spots.Add({{-9,864},{80,28},27,26});
            }else{
                Spots.Add({{311,864},{83,28},27,18});
            }
        }
        if(Step!=Cue::Throw){
            // The score view dims the dice, but its caption should still avoid them.
            TArray<LessonArt::FWindow> Avoid;
            for(int32 I=0;I<G.TableCount();++I){
                Avoid.Add({B.Local(P(Project(G.Dice[I]->GetComponentLocation()))),{43,43},0,0});
                Avoid.Add({BadgeCenters[I],{23,18},0,0});
            }
            // Find space for the one-line prompt in this actual throw.
            double Best=-1.e9;
            for(int32 X:{0,-195,195}) for(int32 Y=152;Y<=737;Y+=39){
                const P Candidate(X,Y);
                double Space=250;
                for(const auto& Spot:Avoid){
                    const P D=(Candidate-Spot.Center).GetAbs()-Spot.Half;
                    Space=FMath::Min(Space,FMath::Max(D.X-185.,D.Y-54.));
                }
                const double Score=FMath::Min(90.,Space)-.065*FMath::Abs(Y-420)-.12*FMath::Abs(X);
                if(Score>Best){FocusCaption=Candidate;Best=Score;}
            }
        }
        FocusMask=LessonArt::MakeMask(B,Spots);
    }
    const float Alpha=L.Opacity();
    if(!FocusMask || Alpha<=0) return;
    Canvas->K2_DrawTexture(FocusMask,P::ZeroVector,P(Size.X,Size.Y),P::ZeroVector,{1,1},
        C(.001f,.005f,.009f,.87f*Alpha),BLEND_Translucent);
    const auto At=FocusCaption+P(0,8*(1.-Alpha));
    const auto Gold=B.Gold.CopyWithNewOpacity(Alpha), White=B.Paper.CopyWithNewOpacity(Alpha);
    const auto Mint=B.Ice.CopyWithNewOpacity(Alpha);
    if(Step==Cue::Throw){
        B.Mark(Icon::Sword,At-P(151,0),33,Gold);
        // Name the two dice this hero starts with. Their colours differ.
        const int32 First=FFloorDie::FirstStarter+2*F.Hero;
        B.Label(FFloorDie(First).Name()+TEXT("进攻"),At-P(73,0),26,White,124);
        B.Mark(Icon::Shield,At+P(34,0),33,Mint);
        B.Label(FFloorDie(First+1).Name()+TEXT("防守"),At+P(119,0),26,White,136);
    }else if(Step==Cue::Keep){
        B.Mark(Icon::Hold,At-P(173,0),29,Gold);
        B.Label(TEXT("单击留骰，其余可重掷一次"),At+P(16,0),25,White,325);
    }else{
        const bool Finisher=F.Result.Attack>=F.Route.EnemyHP;
        const auto Text=Finisher?FString(TEXT("击倒对手，免受反击")):
            FString(TEXT("蓝条是护盾，先替生命挡伤害"));
        B.Mark(Finisher?Icon::Sword:Icon::Shield,At-P(141,0),32,Finisher?Gold:Mint);
        B.Label(Text,At+P(19,0),26,White,295);
    }
    const C Soft=B.Mist.CopyWithNewOpacity(Alpha*.9f);
    B.Mark(Icon::MouseLeft,At+P(-43,48),18,Soft);
    B.Label(TEXT("轻点继续"),At+P(11,48),16,Soft);
}
