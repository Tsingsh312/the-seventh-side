#include "Scenery.h"
#include "DieRelics.h"

namespace DiceTable
{
using P=FVector;
using P2=FVector2D;

FSet::FSet()
{
    Parts.AddDefaulted();
}

FSet& FSet::On(const TCHAR* Name)
{
    Finish=Name;
    Skin=nullptr;
    return *this;
}

FSet& FSet::Swing(P Pivot,P Axis,float Degrees,float Period,float Phase)
{
    auto& Part=Parts.AddDefaulted_GetRef();
    Part.Pivot=Pivot; Part.Axis=Axis.GetSafeNormal();
    Part.Degrees=Degrees; Part.Period=Period; Part.Phase=Phase;
    Group=Parts.Num()-1;
    Skin=nullptr;
    return *this;
}

FSet& FSet::Spin(P Pivot,P Axis,float Period)
{
    Swing(Pivot,Axis,360,Period);
    Parts.Last().bSpin=true;
    return *this;
}

FSet& FSet::Moving(FName Name,P Pivot,P Axis)
{
    Swing(Pivot,Axis,0,1);
    Parts.Last().Name=Name;
    return *this;
}

FSet& FSet::Still()
{
    Group=0;
    Skin=nullptr;
    return *this;
}

Surface& FSet::Now()
{
    if(!Skin) Skin=&Parts[Group].Skin.FindOrAdd(Finish.IsEmpty()?TEXT("Walnut"):Finish);
    return *Skin;
}

void FSet::Face(P A,P B,P C,P D,P Out)
{
    Relics::FModel::Quad(Now(),Pose.TransformPosition(A),Pose.TransformPosition(B),
        Pose.TransformPosition(C),Pose.TransformPosition(D),Pose.TransformVectorNoScale(Out));
}

// Smooth surface. Winding follows the normals, so callers cannot get it wrong.
void FSet::Grid(int32 Rows,int32 Cols,TFunctionRef<P(int32,int32)> At,TFunctionRef<P(int32,int32)> Normal,bool Flip)
{
    auto& S=Now();
    const int32 Base=S.V.Num();
    for(int32 I=0;I<=Rows;++I) for(int32 J=0;J<=Cols;++J){
        const P N=Pose.TransformVectorNoScale(Normal(I,J)).GetSafeNormal()*(Flip?-1.:1.);
        const P U=(FMath::Abs(N.Z)<.95?P::UpVector:P::ForwardVector);
        S.Add(Pose.TransformPosition(At(I,J)),N,U.Cross(N).GetSafeNormal(),{double(J)/Cols,double(I)/Rows});
    }
    for(int32 I=0;I<Rows;++I) for(int32 J=0;J<Cols;++J){
        const int32 A=Base+I*(Cols+1)+J,B=A+1,C=A+Cols+1,D=C+1;
        auto Put=[&](int32 X,int32 Y,int32 Z){
            const P Area=(S.V[Y]-S.V[X]).Cross(S.V[Z]-S.V[X]);
            if(Area.SizeSquared()<1e-14) return;
            if(Area.Dot(S.N[X]+S.N[Y]+S.N[Z])>0) S.Tri(X,Y,Z); else S.Tri(X,Z,Y);
        };
        Put(A,B,D); Put(A,D,C);
    }
}

void FSet::Box(P Center,P Size,FRotator Turn,double Chamfer)
{
    const FQuat Q=Turn.Quaternion();
    const P H=Size*.5;
    if(Chamfer<0) Chamfer=FMath::Min(.35,H.GetMin()*.22);
    Chamfer=FMath::Min(Chamfer,H.GetMin()*.95);
    const P Axis[]={Q.GetAxisX(),Q.GetAxisY(),Q.GetAxisZ()};
    const double E[]={H.X,H.Y,H.Z};
    auto At=[&](double X,double Y,double Z){return Center+Axis[0]*X+Axis[1]*Y+Axis[2]*Z;};
    for(int32 K=0;K<3;++K) for(double S:{-1.,1.}){
        const int32 A=(K+1)%3,B=(K+2)%3;
        const P M=Center+Axis[K]*(S*E[K]),U=Axis[A]*(E[A]-Chamfer),V=Axis[B]*(E[B]-Chamfer);
        Face(M-U-V,M+U-V,M+U+V,M-U+V,Axis[K]*S);
        if(Chamfer<=0) continue;
        // The chamfer shared with the next axis. Visiting K once covers all twelve.
        for(double T:{-1.,1.}){
            const P N=Axis[K]*S+Axis[A]*T;
            const P L=Axis[B]*(E[B]-Chamfer);
            const P X=Center+Axis[K]*(S*E[K])+Axis[A]*(T*(E[A]-Chamfer));
            const P Y=Center+Axis[K]*(S*(E[K]-Chamfer))+Axis[A]*(T*E[A]);
            Face(X-L,X+L,Y+L,Y-L,N);
        }
    }
    if(Chamfer>0) for(double X:{-1.,1.}) for(double Y:{-1.,1.}) for(double Z:{-1.,1.}){
        const P A=At(X*H.X,Y*(H.Y-Chamfer),Z*(H.Z-Chamfer)),B=At(X*(H.X-Chamfer),Y*H.Y,Z*(H.Z-Chamfer)),C=At(X*(H.X-Chamfer),Y*(H.Y-Chamfer),Z*H.Z);
        Relics::FModel::Facet(Now(),Pose.TransformPosition(A),Pose.TransformPosition(B),Pose.TransformPosition(C),
            Pose.TransformVectorNoScale(Axis[0]*X+Axis[1]*Y+Axis[2]*Z));
    }
}

void FSet::Lathe(P Base,TConstArrayView<P2> Profile,int32 Sides,FRotator Turn)
{
    const FQuat Q=Turn.Quaternion();
    for(int32 K=0;K+1<Profile.Num();++K){
        const P2 A=Profile[K],B=Profile[K+1];
        const P2 D=(B-A).GetSafeNormal();
        if(D.IsNearlyZero()) continue;
        // Soften the joint with a neighbour that turns only a little.
        auto Side=[&](int32 I){
            const P2 T=(Profile[I+1]-Profile[I]).GetSafeNormal();
            return P2(T.Y,-T.X);
        };
        const P2 Own=Side(K);
        P2 N[2]={Own,Own};
        if(K>0 && Side(K-1).Dot(Own)>.80) N[0]=(Own+Side(K-1)).GetSafeNormal();
        if(K+2<Profile.Num() && Side(K+1).Dot(Own)>.80) N[1]=(Own+Side(K+1)).GetSafeNormal();
        auto Dir=[&](int32 J){const double T=J*2*UE_DOUBLE_PI/Sides; return P(FMath::Cos(T),FMath::Sin(T),0);};
        Grid(1,Sides,[&](int32 I,int32 J){const P2 X=I?B:A; return Base+Q.RotateVector(Dir(J)*X.X+P(0,0,X.Y));},
            [&](int32 I,int32 J){return Q.RotateVector(Dir(J)*N[I].X+P(0,0,N[I].Y));});
    }
}

void FSet::Disk(P Base,double Radius,double Height,int32 Sides,FRotator Turn)
{
    const double E=FMath::Min3(.12,Radius*.08,Height*.25);
    const P2 Shape[]={{0,0},{Radius-E,0},{Radius,E},{Radius,Height-E},{Radius-E,Height},{0,Height}};
    Lathe(Base,Shape,Sides,Turn);
}

void FSet::Ball(P Center,P Radii,FRotator Turn,int32 Sides)
{
    const FQuat Q=Turn.Quaternion();
    const int32 Rows=FMath::Max(6,Sides/2);
    auto Dir=[&](int32 I,int32 J){
        const double A=-UE_DOUBLE_HALF_PI+I*UE_DOUBLE_PI/Rows,B=J*2*UE_DOUBLE_PI/Sides;
        return P(FMath::Cos(A)*FMath::Cos(B),FMath::Cos(A)*FMath::Sin(B),FMath::Sin(A));
    };
    Grid(Rows,Sides,[&](int32 I,int32 J){return Center+Q.RotateVector(Dir(I,J)*Radii);},
        [&](int32 I,int32 J){return Q.RotateVector(Dir(I,J)/Radii);});
}

void FSet::Tube(TConstArrayView<P> Path,double Radius,int32 Sides,bool bClosed)
{
    if(!bClosed){Taper(Path,Radius,Radius,Sides);return;}
    TArray<P> Loop(Path.GetData(),Path.Num());
    Loop.Add(Path[0]);
    Taper(Loop,Radius,Radius,Sides);
}

void FSet::Taper(TConstArrayView<P> Path,double A,double B,int32 Sides)
{
    const int32 N=Path.Num();
    if(N<2) return;
    const bool Loop=Path[0].Equals(Path[N-1],1e-6);
    TArray<P> X,Y,T;
    for(int32 I=0;I<N;++I){
        const P Prev=I?Path[I-1]:Loop?Path[N-2]:Path[0], Next=I+1<N?Path[I+1]:Loop?Path[1]:Path[N-1];
        T.Add((Next-Prev).GetSafeNormal());
        // Carry the frame along instead of rebuilding it, so the tube never twists.
        P U=I?X.Last():(FMath::Abs(T[0].Z)<.9?P::UpVector:P::ForwardVector);
        U=(U-T[I]*U.Dot(T[I])).GetSafeNormal();
        X.Add(U); Y.Add(T[I].Cross(U));
    }
    auto Dir=[&](int32 I,int32 J){const double R0=J*2*UE_DOUBLE_PI/Sides; return X[I]*FMath::Cos(R0)+Y[I]*FMath::Sin(R0);};
    auto Width=[&](int32 I){return FMath::Lerp(A,B,double(I)/(N-1));};
    Grid(N-1,Sides,[&](int32 I,int32 J){return Path[I]+Dir(I,J)*Width(I);},Dir);
    if(Loop) return;
    for(int32 End:{0,N-1}) if(Width(End)>.01)
        Grid(1,Sides,[&](int32 I,int32 J){return Path[End]+Dir(End,J)*(I*Width(End));},[&](int32,int32){return T[End]*(End?1.:-1.);});
}

void FSet::Slab(P Base,TConstArrayView<P2> Outline,double Height,FRotator Turn,double Chamfer)
{
    const FQuat Q=Turn.Quaternion();
    const int32 N=Outline.Num();
    Chamfer=FMath::Min(Chamfer,Height*.4);
    auto At=[&](int32 I,double Z,double In){
        const P2 V=Outline[I%N];
        return Base+Q.RotateVector(P(V-V.GetSafeNormal()*In,Z));
    };
    const P Up=Q.GetAxisZ();
    for(int32 I=0;I<N;++I){
        const P Mid=Q.RotateVector(P((Outline[I]+Outline[(I+1)%N])*.5,0));
        const P Edge=Q.RotateVector(P(Outline[(I+1)%N]-Outline[I],0));
        P Out=Edge.Cross(Up).GetSafeNormal();
        if(Out.Dot(Mid)<0) Out=-Out;
        Face(At(I,0,0),At(I+1,0,0),At(I+1,Height-Chamfer,0),At(I,Height-Chamfer,0),Out);
        if(Chamfer>0) Face(At(I,Height-Chamfer,0),At(I+1,Height-Chamfer,0),At(I+1,Height,Chamfer),At(I,Height,Chamfer),Out+Up);
        for(double Z:{0.,Height}){
            const double In=Z>0?Chamfer:0.;
            Relics::FModel::Facet(Now(),Pose.TransformPosition(Base+Up*Z),Pose.TransformPosition(At(I,Z,In)),
                Pose.TransformPosition(At(I+1,Z,In)),Pose.TransformVectorNoScale(Z>0?Up:-Up));
        }
    }
}

void FSet::Gear(P Base,double Radius,int32 Teeth,double Tooth,double Height,FRotator Turn)
{
    TArray<P2> Line;
    const double Step=2*UE_DOUBLE_PI/Teeth;
    for(int32 I=0;I<Teeth;++I) for(auto [T,Add]:{TPair<double,double>(-.32,0),{-.17,1},{.17,1},{.32,0}}){
        const double A=(I+T)*Step;
        Line.Add(P2(FMath::Cos(A),FMath::Sin(A))*(Radius+Add*Tooth));
    }
    Slab(Base,Line,Height,Turn);
}

void FSet::Sheet(P Center,double W,double D,TFunctionRef<double(double,double)> Drop,FRotator Turn,int32 Cells)
{
    const FQuat Q=Turn.Quaternion();
    auto At=[&](double U,double V){return Center+Q.RotateVector(P(U*W,V*D,Drop(U,V)));};
    auto Normal=[&](int32 I,int32 J){
        const double U=double(I)/Cells-.5,V=double(J)/Cells-.5,E=.5/Cells;
        return (At(U+E,V)-At(U-E,V)).Cross(At(U,V+E)-At(U,V-E)).GetSafeNormal();
    };
    for(bool Back:{false,true})
        Grid(Cells,Cells,[&](int32 I,int32 J){return At(double(I)/Cells-.5,double(J)/Cells-.5)-Q.GetAxisZ()*(Back?.02:0.);},Normal,Back);
}

void FSet::Paper(P Center,double W,double D,double Yaw,double Curl)
{
    const double Bias=R.FRandRange(-1.f,1.f);
    Sheet(Center,W,D,[&](double U,double V){return Curl*(4*V*V+Bias*U*V*2+.25*FMath::Sin(9*U+3*V));},FRotator(0,Yaw,0),8);
}

void FSet::Coin(P Base,double Radius,double Yaw)
{
    const P2 Shape[]={{0,0},{Radius*.96,0},{Radius,.04},{Radius,.17},{Radius*.90,.20},{Radius*.84,.15},{Radius*.30,.15},{Radius*.24,.19},{0,.19}};
    Lathe(Base,Shape,30,FRotator(R.FRandRange(-1.f,1.f),Yaw,0));
}

void FSet::Candle(P Base,double Radius,double Height,bool bLit,float Candela)
{
    const FString Old=Finish;
    On(TEXT("Wax"));
    const P2 Shape[]={{0,0},{Radius*1.12,0},{Radius*1.02,Height*.10},{Radius,Height*.5},{Radius*.97,Height*.93},{Radius*.90,Height},{Radius*.62,Height*.965},{0,Height*.94}};
    Lathe(Base,Shape,30);
    for(int32 I=0;I<9;++I){
        const double A=R.FRandRange(0.f,6.28f),L=Height*R.FRandRange(.08f,.42f);
        Ball(Base+P(Radius*.98*FMath::Cos(A),Radius*.98*FMath::Sin(A),Height-L*.55),P(Radius*.13,Radius*.13,L*.5),FRotator::ZeroRotator,10);
    }
    On(TEXT("Black"));
    Disk(Base+P(0,0,Height*.94),Radius*.045,Radius*.34,8);
    if(bLit){
        On(TEXT("Fire"));
        const P2 Flame[]={{0,0},{.20,.18},{.27,.45},{.21,.85},{.10,1.25},{0,1.6}};
        TArray<P2> Scaled;
        for(const P2& V:Flame) Scaled.Add(V*Radius*.95);
        Lathe(Base+P(0,0,Height*.94+Radius*.26),Scaled,16,FRotator(3,0,2));
        Lamp(Base+P(-.3,.3,Height+Radius*1.2),FLinearColor(1.f,.44f,.12f),Candela,82,1.1f,true,.12f);
    }
    On(*Old);
}

void FSet::Arch(P Base,double Width,double Height,double Thick,double Depth,int32 Stones)
{
    const double Rad=Width*.5+Thick*.5;
    const int32 Courses=FMath::Max(1,FMath::RoundToInt(Height/(Thick*.8)));
    for(double S:{-1.,1.}) for(int32 I=0;I<Courses;++I)
        Box(Base+P(0,S*Rad,(I+.5)*Height/Courses),P(Depth*R.FRandRange(.94f,1.04f),Thick*R.FRandRange(.94f,1.05f),Height/Courses*.97));
    for(int32 I=0;I<Stones;++I){
        const double A=(I+.5)*UE_DOUBLE_PI/Stones;
        Box(Base+P(0,-Rad*FMath::Cos(A),Height+Rad*FMath::Sin(A)),P(Depth,UE_DOUBLE_PI*(Rad+Thick*.5)/Stones*.95,Thick*(I==Stones/2?1.18:1.)),
            FRotator(0,0,FMath::RadiansToDegrees(A)-90));
    }
}

void FSet::Stairs(P Base,double Width,double Rise,double Run,int32 Steps,double Yaw)
{
    const FQuat Q(P::UpVector,FMath::DegreesToRadians(Yaw));
    for(int32 I=0;I<Steps;++I)
        Box(Base+Q.RotateVector(P((I+.5)*Run,0,(I+.5)*Rise)),P(Run*1.04,Width,Rise),FRotator(0,Yaw,0));
}

void FSet::Table(const TCHAR* Name,double W,double D,double Thick)
{
    On(Name);
    Box(P(0,0,-1-Thick*.5),P(W,D,Thick),FRotator::ZeroRotator,.5);
}

void FSet::Tray(const TCHAR* Rail,const TCHAR* Inlay,const TCHAR* Corner)
{
    On(Rail);
    Box(P(0,0,-.68),P(28.6,40.6,.92),FRotator::ZeroRotator,.12);
    for(double S:{-1.,1.}){
        Box(P(13.57*S,0,.59),P(1.14,40.28,1.97),FRotator::ZeroRotator,.14);
        Box(P(0,19.57*S,.59),P(26,1.14,1.97),FRotator::ZeroRotator,.14);
    }
    On(Inlay);
    for(double S:{-1.,1.}) for(double In:{.24,.90}){
        Box(P((13+In)*S,0,1.585),P(.05,40,.03),FRotator::ZeroRotator,0);
        Box(P(0,(19+In)*S,1.585),P(26,.05,.03),FRotator::ZeroRotator,0);
    }
    if(Corner){
        On(Corner);
        for(double X:{-1.,1.}) for(double Y:{-1.,1.}){
            Box(P(13.62*X,18.75*Y,1.62),P(1.18,2.86,.15),FRotator::ZeroRotator,.04);
            Box(P(12.36*X,19.62*Y,1.62),P(1.34,1.18,.15),FRotator::ZeroRotator,.04);
            Ball(P(13.57*X,19.57*Y,1.70),P(.22,.22,.13),FRotator::ZeroRotator,12);
        }
    }
}

void FSet::Lamp(P At,FLinearColor Color,float Candela,float Radius,float Size,bool bShadow,float Flicker,float Mist)
{
    FLamp L;
    L.At=Pose.TransformPosition(At); L.Color=Color; L.Candela=Candela; L.Radius=Radius;
    L.Size=Size; L.bShadow=bShadow; L.Flicker=Flicker; L.Haze=Mist;
    Lamps.Add(L);
}

void FSet::Beam(P At,P Aim,FLinearColor Color,float Candela,float Radius,float Cone,bool bShadow,float Mist)
{
    Lamp(At,Color,Candela,Radius,2,bShadow,0,Mist);
    Lamps.Last().Cone=Cone;
    Lamps.Last().Aim=Pose.TransformPosition(Aim);
}

bool FSet::Clear(P V)
{
    // The camera's fixed place in AfterHoursMode::BeginPlay.
    static const P Camera(-17.4,0,57.68);
    if(V.Z>=Camera.Z-2) return true;
    if(V.Z<=.02) return true;
    const double T=Camera.Z/(Camera.Z-V.Z);
    const P Hit=Camera+(V-Camera)*T;
    return FMath::Abs(Hit.X)>13.05 || FMath::Abs(Hit.Y)>19.05 || V.Z<1.75 && (FMath::Abs(V.X)>12.98 || FMath::Abs(V.Y)>18.98);
}

int32 FSet::Vertices() const
{
    int32 Sum=0;
    for(const auto& Part:Parts) for(const auto& It:Part.Skin) Sum+=It.Value.V.Num();
    return Sum;
}
}
