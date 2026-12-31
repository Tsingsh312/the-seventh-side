#pragma once
#include "CoreMinimal.h"
#include "DiceGeometry.h"
#include "SceneKey.h"

namespace DiceTable
{
    // World centimetres. The play camera looks steeply down: +X is up the
    // screen, toward the opponent, +Y is right, and the felt is Z=0.
    // Table top Z=-1. Tray inside X +-13, Y +-19, rails to X +-14.2, Y +-20.2.
    struct FSet
    {
        using P=FVector;
        using P2=FVector2D;

        struct FPart
        {
            TMap<FString,Surface> Skin;
            P Pivot=P::ZeroVector, Axis=P::RightVector;
            float Degrees=0, Period=1, Phase=0;
            bool bSpin=false;
            FName Name;         // set by Moving, driven by a room act
        };
        // One place to stand in a room. The camera glides between them and
        // never cuts. Stop 0 is where the player comes in.
        struct FStop { P Eye, Look; };
        struct FLamp
        {
            P At;
            FLinearColor Color;
            float Candela=1, Radius=200, Size=2, Flicker=0, Haze=1, Cone=0;
            bool bShadow=false;
            P Aim=P::ZeroVector;
        };

        TArray<FPart> Parts;
        TArray<FLamp> Lamps;
        FString Cloth=TEXT("Felt");
        FLinearColor Haze=FLinearColor(.10f,.14f,.17f), Ambient=FLinearColor(.80f,.88f,1.f);
        float HazeDensity=.030f, Sky=.42f;
        // Opening shot. Eye is where the camera starts, Look what it faces.
        P Eye=P(-66,-10,24), Look=P(60,0,20);
        // Rooms with several places. Empty means the fixed play camera only.
        // Shop: 0 counter, 1 the pouring tray. Lounge: 0 the whole room,
        // 1 the desk with the tray, 2 sitting in the chair.
        TArray<FStop> Stops;
        // Shop: centres where three dice stand on the counter, then the gear.
        // Lounge: 0 hovers over the chair, 1 over the desk (label anchors).
        TArray<P> Goods;
        // Centre of the opening a discarded die drops into. Zero: no bin.
        P Bin=P::ZeroVector;
        bool bOutdoor=false;    // keeps the dusk sky of the level
        FRandomStream R;
        // Applied to everything added after it is set.
        FTransform Pose=FTransform::Identity;

        FSet();
        // Chooses a finish, the asset name without M_, for what follows.
        FSet& On(const TCHAR* Finish);
        // Starts a group that swings Degrees either way every Period seconds,
        // or turns steadily when bSpin. Still() goes back to the static group.
        FSet& Swing(P Pivot,P Axis,float Degrees,float Period,float Phase=0);
        FSet& Spin(P Pivot,P Axis,float Period);
        // A named group that rests until a room act moves it, like a bin lid.
        FSet& Moving(FName Name,P Pivot,P Axis);
        FSet& Still();

        // Solid with chamfered edges. Size is the full extent.
        void Box(P Center,P Size,FRotator Turn=FRotator::ZeroRotator,double Chamfer=-1);
        // Profile of (radius, height) from bottom to top, turned about Z.
        void Lathe(P Base,TConstArrayView<P2> Profile,int32 Sides=40,FRotator Turn=FRotator::ZeroRotator);
        void Disk(P Base,double Radius,double Height,int32 Sides=40,FRotator Turn=FRotator::ZeroRotator);
        void Ball(P Center,P Radii,FRotator Turn=FRotator::ZeroRotator,int32 Sides=24);
        void Tube(TConstArrayView<P> Path,double Radius,int32 Sides=10,bool bClosed=false);
        // Tube whose radius runs from A to B along the path: horns, ropes, fangs.
        void Taper(TConstArrayView<P> Path,double A,double B,int32 Sides=12);
        // Outline in X,Y around its own centre (star-shaped), raised by Height.
        void Slab(P Base,TConstArrayView<P2> Outline,double Height,FRotator Turn=FRotator::ZeroRotator,double Chamfer=.04);
        void Gear(P Base,double Radius,int32 Teeth,double Tooth,double Height,FRotator Turn=FRotator::ZeroRotator);
        // Cloth or paper over a W x D patch. Drop gives the height at (u,v) in -.5..+.5.
        void Sheet(P Center,double W,double D,TFunctionRef<double(double,double)> Drop,FRotator Turn=FRotator::ZeroRotator,int32 Cells=24);
        void Paper(P Center,double W,double D,double Yaw,double Curl=.12);
        void Coin(P Base,double Radius=1.3,double Yaw=0);
        void Candle(P Base,double Radius,double Height,bool bLit=true,float Candela=.22f);
        // An arch of blocks in the YZ plane, springing from Base on both sides.
        void Arch(P Base,double Width,double Height,double Thick,double Depth,int32 Stones=13);
        void Stairs(P Base,double Width,double Rise,double Run,int32 Steps,double Yaw=0);
        // Table top at Z=-1, W up the screen and D across it.
        void Table(const TCHAR* Finish,double W=60,double D=112,double Thick=4);
        // The rails exactly over their collision, a floor under the cloth and a
        // thin inlay. Corner is an optional finish for the four corner plates.
        void Tray(const TCHAR* Rail,const TCHAR* Inlay,const TCHAR* Corner=nullptr);

        void Lamp(P At,FLinearColor Color,float Candela,float Radius,float Size=2,bool bShadow=false,float Flicker=0,float Haze=1);
        void Beam(P At,P Aim,FLinearColor Color,float Candela,float Radius,float Cone,bool bShadow=true,float Haze=1);

        // Nothing may cross the line of sight from the play camera to the tray.
        static bool Clear(P Point);
        int32 Vertices() const;
    private:
        Surface* Skin=nullptr;
        int32 Group=0;
        FString Finish;
        Surface& Now();
        void Face(P A,P B,P C,P D,P Out);
        void Grid(int32 Rows,int32 Cols,TFunctionRef<P(int32,int32)> At,TFunctionRef<P(int32,int32)> Normal,bool Flip=false);
    };

    // One builder per site. Rivals read Key.Layer for their surroundings.
    void BuildBell(FSet& S,int32 Layer);
    void BuildSunBeast(FSet& S,int32 Layer);
    void BuildScales(FSet& S,int32 Layer);
    void BuildTax(FSet& S,int32 Layer);
    void BuildScribe(FSet& S,int32 Layer);
    void BuildHourglass(FSet& S,int32 Layer);
    void BuildWordless(FSet& S,int32 Layer);
    void BuildInverted(FSet& S,int32 Layer);
    void BuildEmpty(FSet& S,int32 Layer);
    void BuildWatch(FSet& S,int32 Layer);
    void BuildDiver(FSet& S,int32 Layer);
    void BuildCalendar(FSet& S,int32 Layer);
    void BuildTwins(FSet& S,int32 Layer);
    void BuildHatch(FSet& S,int32 Layer);
    void BuildMirror(FSet& S,int32 Layer);
    void BuildBench(FSet& S,int32 Layer);
    void BuildArtisan(FSet& S,int32 Layer);
    void BuildShop(FSet& S,int32 Layer);
    void BuildLounge(FSet& S,int32 Layer);
    void BuildSweeper(FSet& S,int32 Layer);
    void BuildNetter(FSet& S,int32 Layer);
    void BuildPawnshop(FSet& S,int32 Layer);
    void BuildTurnstile(FSet& S,int32 Layer);
    void BuildProofroom(FSet& S,int32 Layer);
    void BuildPaperer(FSet& S,int32 Layer);
    void BuildMooring(FSet& S,int32 Layer);
    void BuildConvoy(FSet& S,int32 Layer);
    void BuildCutout(FSet& S,int32 Layer);
    FSet BuildScene(const FSceneKey& Key);
}
