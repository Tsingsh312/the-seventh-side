#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace DiceTable
{
    constexpr double Half=.9, Bevel=.16;
    const FVector Faces[]={FVector::UpVector,FVector::RightVector,FVector::ForwardVector,
                         -FVector::ForwardVector,-FVector::RightVector,-FVector::UpVector};

    // Each mesh keeps the same collision hull for its entire lifetime. Role is
    // independent of the die kind, so a substitute inherits the glaze of its slot.
    enum class EDieGlaze : uint8 { Neutral, Attack, Defense };
    bool DressDie(UProceduralMeshComponent* Mesh,const FString& Numbers,int32 Kind,
                  EDieGlaze Role,const FString& PreviousNumbers);
    // Name of the finish on the broad faces, rival dice included.
    FString DieBody(int32 Kind);

    // Dice wear their own copies of the finishes, with pores, scratches, glaze
    // and polished edges. The room keeps the plain ones. Clear and animated
    // materials have no worn copy.
    inline UMaterialInterface* DieFinish(const TCHAR* Finish,bool bGrain)
    {
        bool bPlain=!bGrain;
        for(const TCHAR* Clear:{TEXT("CastGlass"),TEXT("CastSea"),TEXT("CastSurface"),TEXT("RelicSpark"),
            TEXT("RelicFilm"),TEXT("RelicSystem"),TEXT("RelicFlood"),TEXT("RelicMeniscus")}) bPlain|=FCString::Strcmp(Finish,Clear)==0;
        const FString Name=FString(bPlain?TEXT("M_"):TEXT("M_Worn"))+Finish;
        return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Dream/%s.%s"),*Name,*Name));
    }

    struct Surface
    {
        TArray<FVector> V,N;
        TArray<FVector2D> UV;
        TArray<int32> Triangles;
        TArray<FProcMeshTangent> Tangents;
        int32 Add(FVector P,FVector Normal,FVector U,FVector2D St)
        {
            N.Add(Normal);
            UV.Add(St);
            Tangents.Emplace((U-Normal*U.Dot(Normal)).GetSafeNormal(),false);
            return V.Add(P);
        }
        void Tri(int32 A,int32 B,int32 C){Triangles.Append({A,C,B});}
        void Band(FVector Center,FVector U,FVector W,double R1,double R2,double Height,int Count=32)
        {
            const FVector Axis=U.Cross(W);
            int32 Base=V.Num();
            for(int i=0;i<=Count;i++)
            {
                double A=i*2.*PI/Count;
                FVector D=U*FMath::Cos(A)+W*FMath::Sin(A);
                FVector Position=Center+Axis*Height;
                Add(Position+R1*D,(Axis-.12*D).GetSafeNormal(),U,FVector2D(0.,double(i)/Count));
                Add(Position+R2*D,(Axis+.30*D).GetSafeNormal(),U,FVector2D(1.,double(i)/Count));
                if(i>0){
                    const int32 B=Base+(i-1)*2;
                    Tri(B,B+1,B+3);
                    if(R1>0.) Tri(B,B+3,B+2);
                }
            }
        }
        // A drilled pip. The disc is flat, its normals follow a shallow cup, so
        // light falls on the far wall as it does in a real one.
        void Bowl(FVector Center,FVector U,FVector W,double Radius,double Height,int Count=32)
        {
            const FVector Axis=U.Cross(W);
            const int32 Base=V.Num();
            for(int I=0;I<=Count;I++){
                const double A=I*2.*PI/Count;
                const FVector D=U*FMath::Cos(A)+W*FMath::Sin(A);
                Add(Center+Axis*Height,Axis,U,FVector2D(0.,double(I)/Count));
                Add(Center+Axis*Height+Radius*D,(Axis-.95*D).GetSafeNormal(),U,FVector2D(1.,double(I)/Count));
                if(I) Tri(Base+2*I-2,Base+2*I-1,Base+2*I+1);
            }
        }
        void Build(UProceduralMeshComponent* Mesh,int Index,const TCHAR* Finish,bool bLocalGrain=false)
        {
            // Store object-space coordinates for continuous grain across all
            // six sides, independent of physics pose and close-up scale.
            TArray<FLinearColor> Local;
            if(Index==0 || bLocalGrain){
                Local.Reserve(V.Num());
                for(const auto& P:V) Local.Emplace(.5+.5*P.X/Half,.5+.5*P.Y/Half,.5+.5*P.Z/Half,1.f);
            }
            Mesh->CreateMeshSection_LinearColor(Index,V,Triangles,N,UV,Local,Tangents,false);
            Mesh->SetMaterial(Index,DieFinish(Finish,Index==0 || bLocalGrain));
        }
    };

    namespace DieCraft
    {
        void Engrave(Surface& Pips,Surface* Rim,const FString& Numbers,double Pitch,double Radius,int32 Sides);
    }

    inline constexpr int32 PipLayout[6][6]={{4},{0,8},{0,4,8},{0,2,6,8},{0,2,4,6,8},{0,2,3,5,6,8}};

    // Repaint just the ink, keeping the original body and its Chaos hull intact.
    inline void PaintPips(UProceduralMeshComponent* Mesh,const FString& Numbers,bool Framed=false)
    {
        check(Numbers.Len()==6);
        Surface Ink;
        for(int Face=0;Face<6;Face++){
            const int Count=Numbers[Face]-'0';
            check(Count>=1 && Count<=6);
            const FVector Z=Faces[Face],X=FMath::Abs(Z.Z)>.5?FVector::ForwardVector:FVector::UpVector;
            const FVector Y=Z.Cross(X);
            for(int D=0;D<Count;D++){
                const int Slot=PipLayout[Count-1][D];
                const double Pitch=Framed?.396:.46;
                FVector P=Z*Half+(Pitch*(Slot%3-1))*X+(Pitch*(Slot/3-1))*Y;
                Ink.Bowl(P,X,Y,Count==1?.175:Framed?.134:.146,Framed?.016:.006);
            }
        }
        Ink.Build(Mesh,1,TEXT("Black"));
    }

    // The original rounded body is also used when a decorated die vacates its slot.
    // Only the first construction of the die needs to collect collision samples.
    inline void RoundedBody(Surface& Body,TArray<FVector>* Hull=nullptr)
    {
        constexpr int K=9;
        const double A=Half-Bevel;
        auto coord=[A](int I){return I<=4?-Half+I*Bevel/4.:A+(I-5)*Bevel/4.;};
        for(int Face=0;Face<6;Face++)
        {
            FVector Z=Faces[Face],X=FMath::Abs(Z.Z)>.5?FVector::ForwardVector:FVector::UpVector;
            FVector Y=Z.Cross(X);
            for(int J=0;J<=K;J++) for(int I=0;I<=K;I++)
            {
                const double x=coord(I),y=coord(J);
                FVector Flat=Z*Half+X*x+Y*y,Inner=Flat.BoundToCube(A);
                FVector Normal=(Flat-Inner).GetSafeNormal();
                FVector P=Inner+Normal*Bevel;
                int32 B=Body.Add(P,Normal,X,FVector2D(.5+.5*x/Half,.5+.5*y/Half));
                if(Hull && (I==0||I==K||I==4||I==5)&&(J==0||J==K||J==4||J==5))
                    Hull->AddUnique(P);
                if(I&&J){Body.Tri(B-K-2,B-K-1,B);Body.Tri(B-K-2,B,B-1);}
            }
        }
    }

    inline void Model(UProceduralMeshComponent* Mesh)
    {
        Surface Body;
        TArray<FVector> Hull;
        RoundedBody(Body,&Hull);
        Mesh->bUseComplexAsSimpleCollision=false;
        Body.Build(Mesh,0,TEXT("Enamel"));
        PaintPips(Mesh,TEXT("123456"));
        Mesh->AddCollisionConvexMesh(Hull);
    }

    inline int Up(const FQuat& Q,double& Confidence){
        int Face=0;Confidence=-1;
        for(int i=0;i<6;i++)
        {
            double D=Q.RotateVector(Faces[i]).Z;
            if(D>Confidence){Confidence=D;Face=i+1;}
        }
        return Face;
    }
}
