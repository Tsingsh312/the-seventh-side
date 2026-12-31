#pragma once
#include "Scenery.h"

namespace DiceTable
{
namespace SceneRivals
{
    void Hoop(FSet& S,FVector Center,double WidthRadius,double DepthRadius,double Wire,
        FRotator Turn=FRotator::ZeroRotator,int32 Steps=40);
    void Lantern(FSet& S,FVector Foot,double Scale);
    void Key(FSet& S,FVector Bow,FRotator Turn,double Scale);
    void Seat(FSet& S,FVector Back,double Side,const TCHAR* Pad);
}

namespace SceneRivals1
{
    void Gate(FSet& S);
    void Quay(FSet& S);
    void Sundial(FSet& S);
    void Gallery(FSet& S);
}

namespace SceneRivals2
{
    void Lodge(FSet& S);
    void Dispatch(FSet& S);
    void Press(FSet& S);
    void Tribunal(FSet& S);
}

namespace SceneRivals3
{
    void Darkroom(FSet& S);
    void StarWell(FSet& S);
    void Orrery(FSet& S);
    void Hall(FSet& S);
}
}
