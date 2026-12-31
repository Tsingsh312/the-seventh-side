#pragma once
#include "CoreMinimal.h"

// The one numeral set for faces above six. A cell is 1 wide and 1.6 high with
// the origin at its top left. Two opposite corners are cut and closed shapes
// keep a small break, like lettering on an instrument. The HUD draws these
// lines, the die extrudes them in the finish of its pips.
namespace DiceTable::SystemDigits
{
    using P=FVector2D;
    constexpr double Tall=1.6, Gap=.36;

    inline void Digit(int32 D,TFunctionRef<void(P,P)> Stroke)
    {
        auto Path=[&](std::initializer_list<P> Points){
            const P* Last=nullptr;
            for(const P& Next:Points){
                if(Last) Stroke(*Last,Next);
                Last=&Next;
            }
        };
        switch(D){
        case 0: Path({{.3,0},{1,0},{1,1.3},{.7,1.6},{0,1.6},{0,.3},{.3,0}});break;
        case 1: Path({{.2,.3},{.5,0},{.5,1.6}});Path({{.2,1.6},{.8,1.6}});break;
        case 2: Path({{0,0},{1,0},{1,.52},{.72,.8},{.28,.8},{0,1.08},{0,1.6},{1,1.6}});break;
        case 3: Path({{0,0},{1,0},{1,1.3},{.7,1.6},{0,1.6}});Path({{.34,.8},{1,.8}});break;
        case 4: Path({{0,0},{0,.62},{.2,.82},{1,.82}});Path({{1,0},{1,1.6}});break;
        case 5: Path({{1,0},{0,0},{0,.72},{.7,.72},{1,1.02},{1,1.3},{.7,1.6},{0,1.6}});break;
        case 6: Path({{1,0},{.3,0},{0,.3},{0,1.6},{.7,1.6},{1,1.3},{1,.76},{.26,.76}});break;
        case 7: Path({{0,0},{1,0},{1,.32},{.44,.94},{.44,1.6}});break;
        case 8: Path({{.3,0},{1,0},{1,1.3},{.7,1.6},{0,1.6},{0,.3},{.3,0}});Path({{.26,.8},{.74,.8}});break;
        case 9: Path({{0,1.6},{.7,1.6},{1,1.3},{1,0},{.3,0},{0,.3},{0,.84},{.74,.84}});break;
        default:break;
        }
    }

    // Lines come out centred on the origin, X to the right and Y down.
    inline void Number(int32 N,double Height,TFunctionRef<void(P,P)> Stroke)
    {
        const FString Text=FString::FromInt(N);
        const double S=Height/Tall;
        const double Width=Text.Len()+Gap*(Text.Len()-1);
        for(int32 I=0;I<Text.Len();++I){
            const P Origin(-.5*Width+I*(1+Gap),-.5*Tall);
            Digit(Text[I]-'0',[&](P A,P B){Stroke((A+Origin)*S,(B+Origin)*S);});
        }
    }
}
