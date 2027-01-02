#include "TableSound.h"
#include "Async/Async.h"
#include "Math/RandomStream.h"

namespace DiceTable::Sound
{
namespace
{
// Two poles on top so that air stays soft, one below. No ringing.
struct FBand
{
    float A=0, B=0, First=0, Low=0, High=0;
    FBand(float From,float To,float Hz)
        :A(1.f-FMath::Exp(-2*PI*To/Hz)), B(1.f-FMath::Exp(-2*PI*From/Hz)) {}
    float operator()(float X)
    {
        First+=A*(X-First);
        Low+=A*(First-Low);
        High+=B*(Low-High);
        return Low-High;
    }
};

struct FSynth
{
    TArray<float> S;
    FRandomStream R;

    FSynth(float Seconds,int32 Seed):R(Seed) {S.SetNumZeroed(FMath::RoundToInt(Seconds*Rate));}

    // Slides from one pitch to the other. Glide is the time constant.
    void Tone(float At,float From,float To,float Gain,float Decay,float Attack=.002f,float Glide=.04f)
    {
        double Phase=0;
        for(int32 I=FMath::RoundToInt(At*Rate);I<S.Num();++I){
            const double T=double(I)/Rate-At;
            Phase+=2*UE_DOUBLE_PI*(To+(From-To)*FMath::Exp(-T/Glide))/Rate;
            S[I]+=Gain*FMath::Sin(Phase)*FMath::Min(1.,T/Attack)*FMath::Exp(-Decay*T);
        }
    }
    void Ring(float At,float Hz,float Gain,float Decay,float Attack=.002f) {Tone(At,Hz,Hz,Gain,Decay,Attack);}
    void Air(float At,float Gain,float From,float To,float Decay,float Attack=.001f)
    {
        FBand Band(From,To,Rate);
        for(int32 I=FMath::RoundToInt(At*Rate);I<S.Num();++I){
            const double T=double(I)/Rate-At;
            S[I]+=Gain*Band(R.FRandRange(-1.f,1.f))*FMath::Min(1.,T/Attack)*FMath::Exp(-Decay*T);
        }
    }
    // Air that swells and dies away again.
    void Gust(float At,float Span,float Gain,float From,float To,float Lean)
    {
        FBand Band(From,To,Rate);
        const int32 First=FMath::RoundToInt(At*Rate), Count=FMath::RoundToInt(Span*Rate);
        for(int32 I=0;I<Count && First+I<S.Num();++I)
            S[First+I]+=Gain*Band(R.FRandRange(-1.f,1.f))*FMath::Square(FMath::Sin(PI*FMath::Pow(float(I)/Count,Lean)));
    }
    // Drive folds the low notes into harmonics that small speakers can carry.
    TArray<int16> Print(float Drive=1.f,float Peak=.8f)
    {
        const float Slow=1.f-FMath::Exp(-2*PI*22.f/Rate);
        const int32 Fade=Rate/60;
        float Rest=0, Top=0;
        for(int32 I=0;I<S.Num();++I){
            const float X=FMath::Tanh(Drive*S[I]);
            Rest+=Slow*(X-Rest);
            S[I]=(X-Rest)*FMath::Min(1.f,float(S.Num()-1-I)/Fade);
            Top=FMath::Max(Top,FMath::Abs(S[I]));
        }
        TArray<int16> Out;
        Out.SetNumUninitialized(S.Num());
        const float Scale=32767.f*Peak/FMath::Max(Top,KINDA_SMALL_NUMBER);
        for(int32 I=0;I<S.Num();++I) Out[I]=int16(FMath::RoundToInt(S[I]*Scale));
        return Out;
    }
};

// D minor pentatonic from the D above middle C.
float NoteAt(int32 Step)
{
    static constexpr int32 Scale[]={0,3,5,7,10};
    return 293.665f*FMath::Pow(2.f,(12*(Step/5)+Scale[Step%5])/12.f);
}

// A small bar struck through felt. Later steps open up a little.
TArray<int16> Note(int32 Step)
{
    FSynth M(.52f,100+Step);
    const float Hz=NoteAt(Step), Open=float(Step)/(Steps-1);
    M.Ring(0,Hz,.62f,9.f-2.f*Open);
    M.Ring(0,Hz*.5f,.20f*(1-Open),12.f);
    M.Ring(0,Hz*2.01f,.17f+.10f*Open,15.f);
    M.Ring(0,Hz*3.98f,(.04f+.07f*Open)*FMath::Min(1.f,3200.f/(Hz*3.98f)),28.f);
    M.Air(0,.30f,500,3800,170.f);
    return M.Print();
}

TArray<int16> Knock(EMatter Matter,bool Felt,int32 Take)
{
    // Partials of the body, how fast they die, and the grit of the contact.
    struct FBody {float Hz, Ratio[3], Gain[3], Decay, Grit, Edge;};
    static constexpr FBody Bodies[]={
        {1480,{1,2.32f,3.71f},{.50f,.26f,.10f}, 88,.50f,6500}, // Ceramic
        { 540,{1,1.72f,2.58f},{.62f,.24f,.08f},120,.46f,2400}, // Wood
        {2050,{1,1.48f,2.76f},{.34f,.30f,.24f}, 27,.26f,8500}, // Metal
        {2720,{1,1.91f,2.93f},{.46f,.20f,.12f}, 44,.20f,9500}, // Glass
        { 930,{1,1.57f,2.21f},{.44f,.26f,.16f},150,.75f,4300}  // Stone
    };
    static_assert(UE_ARRAY_COUNT(Bodies)==Matters);
    const FBody& B=Bodies[int32(Matter)];
    FSynth M(Matter==EMatter::Metal?.24f:.15f,300+17*int32(Matter)+5*Take+int32(Felt));
    const float Hz=B.Hz*(1.f+.07f*(Take-1))*(Felt?.58f:1.f), Decay=B.Decay*(Felt?1.7f:1.f);
    for(int32 I=0;I<3;++I)
        M.Ring(0,Hz*B.Ratio[I]*M.R.FRandRange(.985f,1.015f),B.Gain[I]*(Felt && I?.4f:1.f),Decay*(1+.5f*I),.0004f);
    M.Air(0,B.Grit*(Felt?.7f:1.f),Felt?120:700,Felt?1900:B.Edge,Felt?210.f:400.f,.0003f);
    // The tray under the cloth answers every landing.
    if(Felt) M.Tone(0,210,118,.42f,62.f,.001f,.012f);
    return M.Print();
}

TArray<int16> Row(int32 Rank)
{
    static constexpr float Chord[]={293.665f,349.228f,440.f,587.330f,698.456f,880.f,1174.659f};
    const float Gap=.075f-.004f*Rank;
    FSynth M(.65f+.17f*Rank,500+Rank);
    for(int32 I=0;I<=Rank;++I){
        const float At=I*Gap, Hz=Chord[I];
        M.Ring(At,Hz,.44f,6.5f-.6f*Rank);
        M.Ring(At,Hz*2.005f,.12f,11.f);
        M.Ring(At,Hz*2.99f,.03f+.012f*Rank,17.f);
        M.Air(At,.14f,700,4200,190.f);
    }
    // From four of a kind up a low bell stands underneath.
    if(Rank>=4){
        const float At=Rank*Gap, Low=Rank==6?73.416f:Rank==5?97.999f:146.832f;
        for(const auto& P:{FVector2f(1,.55f),FVector2f(2.f,.34f),FVector2f(2.76f,.16f),FVector2f(4.07f,.08f)})
            M.Ring(At,Low*P.X,P.Y,2.4f+.9f*P.X,.004f);
    }
    if(Rank==6) for(int32 I=0;I<8;++I) M.Ring(.45f+.055f*I,Chord[2+I%5]*2,.075f,9.f);
    return M.Print(1.1f);
}

TArray<int16> Blow(EClip Clip)
{
    if(Clip==Light){
        FSynth M(.24f,701);
        M.Tone(0,190,104,.8f,24.f,.001f,.018f);
        M.Tone(0,520,265,.42f,34.f,.001f,.014f);
        M.Air(0,1.3f,250,1900,70.f);
        return M.Print(1.3f);
    }
    if(Clip==Solid){
        FSynth M(.42f,702);
        M.Tone(0,205,74,1.f,12.5f,.001f,.026f);
        M.Tone(0,480,232,.55f,19.f,.001f,.02f);
        M.Ring(0,331,.20f,16.f);
        M.Air(0,2.0f,220,2300,44.f);
        return M.Print(1.8f);
    }
    if(Clip==Heavy){
        FSynth M(.95f,703);
        M.Tone(0,230,47,1.15f,5.8f,.001f,.045f);
        M.Tone(0,560,214,.62f,10.f,.001f,.030f);
        M.Air(0,2.6f,200,3000,30.f);
        M.Air(.015f,1.6f,30,190,7.f,.012f);
        for(float P:{1.f,1.51f,2.27f,3.4f}) M.Ring(.01f,123.f*P,.17f/FMath::Sqrt(P),4.6f,.006f);
        return M.Print(2.3f);
    }
    // The last blow lands, then an open chord is left hanging in the room.
    FSynth M(2.1f,704);
    M.Tone(0,235,44,1.1f,6.2f,.001f,.05f);
    M.Tone(0,560,214,.55f,11.f,.001f,.030f);
    M.Air(0,2.4f,200,3000,30.f);
    M.Air(.02f,1.3f,30,210,6.f,.012f);
    const float Tones[]={146.832f,220.f,293.665f,440.f,587.330f};
    for(int32 I=0;I<5;++I){
        M.Ring(.10f+.05f*I,Tones[I],.23f-.028f*I,2.1f+.15f*I,.010f);
        M.Ring(.10f+.05f*I,Tones[I]*2.004f,.045f,4.2f,.010f);
    }
    return M.Print(1.7f);
}

TArray<int16> Special(int32 Clip)
{
    switch(Clip){
    case GateOpen:{
        // Time drawn backwards, then the slab closing.
        FSynth M(.86f,801);
        const int32 Turn=FMath::RoundToInt(.40f*Rate);
        FBand Band(260,2600,Rate);
        double Phase=0;
        for(int32 I=0;I<Turn;++I){
            const float T=float(I)/Turn, Swell=T*T*T;
            Phase+=2*UE_DOUBLE_PI*(98+130*T*T)/Rate;
            M.S[I]+=Swell*(.55f*Band(M.R.FRandRange(-1.f,1.f))+.34f*FMath::Sin(Phase)+.16f*FMath::Sin(2.76*Phase));
        }
        M.Tone(.40f,260,82,.95f,15.f,.001f,.022f);
        M.Air(.40f,.85f,140,1900,46.f);
        M.Ring(.40f,220,.18f,7.f);
        M.Ring(.40f,331,.10f,9.f);
        return M.Print(1.5f);
    }
    case Bubble:{
        // Two bubbles rise and the glass takes the last one.
        FSynth M(.30f,802);
        M.Tone(0,310,820,.60f,30.f,.004f,.045f);
        M.Tone(.075f,430,1240,.42f,36.f,.003f,.035f);
        M.Ring(.10f,2350,.10f,24.f);
        M.Air(0,.16f,300,1300,48.f,.006f);
        return M.Print();
    }
    case Chirp:{
        // A readout, two clean tones and a trace of frequency modulation.
        FSynth M(.40f,803);
        for(int32 K=0;K<2;++K){
            const double Hz=K?1318.51:880.;
            for(int32 I=FMath::RoundToInt(.085f*K*Rate);I<M.S.Num();++I){
                const double T=double(I)/Rate-.085*K, W=2*UE_DOUBLE_PI*Hz*T;
                M.S[I]+=.48*FMath::Sin(W+.9*FMath::Exp(-22*T)*FMath::Sin(2*W))*FMath::Min(1.,T/.002)*FMath::Exp(-(K?13:26)*T);
            }
        }
        M.Ring(.085f,440,.16f,16.f);
        return M.Print();
    }
    case Slide:{
        // A die drawn out of a cloth bag.
        FSynth M(.24f,804);
        M.Gust(0,.16f,.8f,420,2600,1.35f);
        M.Ring(.135f,610,.30f,95.f,.0006f);
        M.Air(.135f,.30f,300,2600,230.f);
        return M.Print();
    }
    case Stamp:{
        FSynth M(.30f,805);
        M.Gust(0,.07f,.34f,900,4800,1.2f);
        M.Tone(.055f,175,92,.85f,34.f,.001f,.012f);
        M.Air(.055f,2.0f,300,1900,80.f);
        return M.Print(1.3f);
    }
    case Cog:{
        FSynth M(.22f,806);
        for(int32 I=0;I<2;++I){
            M.Ring(.045f*I,1790.f+260*I,.34f,48.f,.0005f);
            M.Ring(.045f*I,2870.f+190*I,.20f,62.f,.0005f);
            M.Air(.045f*I,.24f,900,6500,420.f,.0003f);
        }
        return M.Print();
    }
    case Swing:{
        FSynth M(.40f,807);
        M.Gust(0,.38f,1.f,180,1150,1.5f);
        M.Gust(.06f,.30f,.35f,900,3000,1.6f);
        return M.Print();
    }
    case Hurt:{
        // Duller than anything the player lands.
        FSynth M(.50f,808);
        M.Tone(0,150,66,1.f,10.f,.002f,.03f);
        M.Tone(0,390,207,.42f,14.f,.002f,.03f);
        M.Ring(0,293.665f,.16f,10.f,.006f);
        M.Ring(0,311.127f,.13f,10.f,.006f);
        M.Air(0,1.6f,160,950,34.f);
        return M.Print(1.6f);
    }
    default:{
        // Guarded. Metal takes the blow and nothing gets through.
        FSynth M(.42f,809);
        M.Ring(0,742,.40f,15.f,.0007f);
        M.Ring(0,1187,.25f,19.f,.0007f);
        M.Ring(0,1930,.13f,27.f,.0007f);
        M.Tone(0,220,140,.40f,36.f,.001f,.014f);
        M.Air(0,.40f,500,4200,180.f,.0004f);
        return M.Print();
    }
    }
}

// Seconds. Every slow movement below fits a whole number of times.
constexpr int32 BedSpan=24, BedFrames=BedSpan*BedRate;

// Filtered noise whose end has been folded over its beginning.
TArray<float> Hush(FRandomStream& R,float From,float To,float Gain,int32 Poles=1)
{
    constexpr int32 Fold=BedRate;
    FBand Band(From,To,BedRate), Again(From,To,BedRate);
    TArray<float> Raw;
    Raw.SetNumUninitialized(BedFrames+Fold);
    for(int32 I=-BedRate/2;I<Raw.Num();++I){
        float X=Band(R.FRandRange(-1.f,1.f));
        if(Poles>1) X=Again(X);
        if(I>=0) Raw[I]=Gain*X;
    }
    for(int32 I=0;I<Fold;++I){
        const float A=.5f*PI*I/Fold;
        Raw[I]=Raw[I]*FMath::Sin(A)+Raw[BedFrames+I]*FMath::Cos(A);
    }
    Raw.SetNum(BedFrames);
    return Raw;
}
float Turn(int32 Frame,int32 Times,float Phase=0)
{
    return FMath::Sin(2*PI*(float(int64(Frame)*Times%BedFrames)/BedFrames+Phase));
}
}

TArray<int16> RenderBed(int32 Layer)
{
    FRandomStream R(9100+Layer);
    TArray<float> Ear[2];
    // Adds a short event that may run over the end of the loop.
    auto Drop=[&](float At,float Span,float Pan,TFunctionRef<float(float)> Shape){
        const int32 First=FMath::RoundToInt(At*BedRate), Count=FMath::RoundToInt(Span*BedRate);
        for(int32 I=0;I<Count;++I){
            const float X=Shape(float(I)/BedRate)*FMath::Min(1.f,8.f*(Count-I)/Count);
            Ear[0][(First+I)%BedFrames]+=X*FMath::Sqrt(1-Pan);
            Ear[1][(First+I)%BedFrames]+=X*FMath::Sqrt(Pan);
        }
    };
    float Level=.10f;
    for(int32 Side=0;Side<2;++Side){
        auto& E=Ear[Side];
        const float Phase=.03f*Side;
        if(Layer<=1){
            // Candles in a tiled room.
            E=Hush(R,35,170,2.6f);
            const auto Flame=Hush(R,180,620,.62f), Draught=Hush(R,.4f,4.f,42.f,2);
            for(int32 I=0;I<BedFrames;++I)
                E[I]=E[I]*(1.f+.20f*Turn(I,3,Phase))+Flame[I]*FMath::Min(1.6f,FMath::Abs(Draught[I]));
        }else if(Layer==2){
            // Water against a quay, some way off.
            E=Hush(R,40,240,2.8f);
            const auto Wash=Hush(R,220,1100,1.5f), Foam=Hush(R,1100,4200,.55f);
            for(int32 I=0;I<BedFrames;++I){
                const float Swell=FMath::Square(.5f+.34f*Turn(I,3,Phase)+.16f*Turn(I,5,.31f+Phase));
                const float Crest=FMath::Square(FMath::Square(.5f+.34f*Turn(I,3,Phase-.09f)+.16f*Turn(I,5,.22f+Phase)));
                E[I]=E[I]*(.38f+.75f*Swell)+Wash[I]*Swell+Foam[I]*Crest;
            }
        }else{
            // A darkroom with the fan running next door.
            E=Hush(R,40,150,2.2f);
            const auto Duct=Hush(R,240,700,.20f);
            for(int32 I=0;I<BedFrames;++I)
                E[I]+=Duct[I]+(1.f+.15f*Turn(I,2,Phase))*(.050f*Turn(I,58*BedSpan)+.040f*Turn(I,116*BedSpan,.2f)+.012f*Turn(I,174*BedSpan,.4f));
            Level=.075f;
        }
    }
    if(Layer<=1){
        for(int32 K=0;K<64;++K){
            const float Snap=FMath::Pow(R.FRand(),4.f), Hz=R.FRandRange(1400.f,4200.f), Decay=R.FRandRange(140.f,480.f);
            FBand Band(Hz*.6f,Hz*1.5f,BedRate);
            Drop(BedSpan*R.FRand(),.03f,R.FRandRange(.25f,.75f),[&](float T){
                return (.06f+.85f*Snap)*Band(R.FRandRange(-1.f,1.f))*FMath::Exp(-Decay*T);
            });
        }
    }else if(Layer>=3){
        for(float At:{1.7f,5.2f,9.9f,12.4f,17.1f,21.6f}){
            const float Hz=R.FRandRange(760.f,1180.f), Pan=R.FRandRange(.3f,.7f);
            float Gain=R.FRandRange(.16f,.30f), Wait=0;
            // The same drop comes back off the walls, softer each time.
            for(float Later:{0.f,.093f,.171f,.267f,.402f}){
                Wait=Later;
                double Angle=0;
                Drop(At+Wait,.22f,Later>0?1-Pan:Pan,[&](float T){
                    Angle+=2*UE_DOUBLE_PI*Hz*(1.45-.45*FMath::Exp(-T/.018))/BedRate;
                    return Gain*float(FMath::Sin(Angle))*FMath::Min(1.f,T/.002f)*FMath::Exp(-32*T);
                });
                Gain*=.42f;
            }
        }
    }
    double Power=0;
    for(const auto& E:Ear) for(float X:E) Power+=double(X)*X;
    const float Scale=Level/FMath::Max(1e-6f,float(FMath::Sqrt(Power/(2.*BedFrames))));
    TArray<int16> Out;
    Out.SetNumUninitialized(2*BedFrames);
    for(int32 I=0;I<BedFrames;++I) for(int32 Side=0;Side<2;++Side)
        Out[2*I+Side]=int16(FMath::RoundToInt(30000.f*FMath::Tanh(Scale*Ear[Side][I])));
    return Out;
}

TArray<int16> Render(int32 Clip)
{
    check(Clip>=0 && Clip<ClipCount);
    if(Clip<KnockDie) return Note(Clip);
    if(Clip<Combo){
        const bool Felt=Clip>=KnockFelt;
        const int32 I=Clip-(Felt?KnockFelt:KnockDie);
        return Knock(EMatter(I/Takes),Felt,I%Takes);
    }
    if(Clip<GateOpen) return Row(Clip-Combo+1);
    if(Clip>=Light && Clip<=Finish) return Blow(EClip(Clip));
    return Special(Clip);
}

namespace
{
struct FBank
{
    TArray<TArray<int16>> Clips;
    TFuture<TArray<TArray<int16>>> Work;
    TArray<int16> Beds[3];
    TFuture<TArray<int16>> BedWork[3];
};
FBank& Bank() {static FBank B; return B;}
}

void Warm()
{
    auto& B=Bank();
    if(!B.Clips.IsEmpty()) return;
    B.Clips.SetNum(ClipCount);
    B.Work=Async(EAsyncExecution::ThreadPool,[]{
        TArray<TArray<int16>> Out;
        for(int32 I=0;I<ClipCount;++I) Out.Add(Render(I));
        return Out;
    });
}

const TArray<int16>& Get(int32 Clip)
{
    Warm();
    auto& B=Bank();
    if(B.Work.IsValid() && B.Work.IsReady()){
        B.Clips=B.Work.Get();
        B.Work.Reset();
    }
    auto& Out=B.Clips[Clip];
    if(Out.IsEmpty()) Out=Render(Clip);
    return Out;
}

const TArray<int16>* GetBed(int32 Layer)
{
    const int32 I=FMath::Clamp(Layer,1,3)-1;
    auto& B=Bank();
    if(!B.Beds[I].IsEmpty()) return &B.Beds[I];
    if(!B.BedWork[I].IsValid()) B.BedWork[I]=Async(EAsyncExecution::ThreadPool,[I]{return RenderBed(I+1);});
    if(!B.BedWork[I].IsReady()) return nullptr;
    B.Beds[I]=B.BedWork[I].Get();
    B.BedWork[I].Reset();
    return &B.Beds[I];
}

EMatter MatterOf(const FString& Body)
{
    auto In=[&](std::initializer_list<const TCHAR*> Names){
        for(const TCHAR* Name:Names) if(Body==Name) return true;
        return false;
    };
    // Same families as the painted surfaces in Tools/die_surfaces.py.
    if(In({TEXT("Cast13"),TEXT("Cast15"),TEXT("Kit117")})) return EMatter::Wood;
    if(In({TEXT("Brass"),TEXT("Iron"),TEXT("Clockwork"),TEXT("Kit116"),TEXT("Cast09"),TEXT("Cast12"),
        TEXT("Cast20"),TEXT("Cast22"),TEXT("Cast26")})) return EMatter::Metal;
    if(In({TEXT("CastGlass"),TEXT("CastFoam"),TEXT("Pearl"),TEXT("Tide"),TEXT("Moon"),TEXT("Cast01"),TEXT("Cast05"),
        TEXT("Cast08"),TEXT("Cast14"),TEXT("Cast23"),TEXT("Cast24")})) return EMatter::Glass;
    if(In({TEXT("Night"),TEXT("CastInk"),TEXT("Sun"),TEXT("RelicStone"),TEXT("RelicBlack"),TEXT("Kit119"),TEXT("Cast25")}))
        return EMatter::Stone;
    return EMatter::Ceramic;
}

int32 RankOf(int32 ComboRow)
{
    static constexpr int32 Rank[]={0,1,2,3,3,3,4,5,2,4,4,6};
    return ComboRow>=0 && ComboRow<int32(UE_ARRAY_COUNT(Rank))?Rank[ComboRow]:0;
}

EWeight WeightOf(int32 Hit,int32 MaxHP,int32 Left)
{
    if(Hit<=0) return EWeight::None;
    if(Left<=0) return EWeight::Finish;
    if(Hit>=60 || 20*Hit>=9*MaxHP) return EWeight::Heavy;
    return Hit>=25 || 4*Hit>=MaxHP?EWeight::Solid:EWeight::Light;
}

bool FPreferences::Read(const FString& Line)
{
    if(Line.Len()!=3 && Line.Len()!=6 && Line.Len()!=7 && (Line.Len()!=8 || Line[7]!='1')) return false;
    for(TCHAR C:Line) if(C<'0' || C>'0'+Full) return false;
    bSound=Line[0]!='0';
    bTrails=Line[1]!='0';
    bExamples=Line[2]!='0';
    Music=Line.Len()>=7?Line[6]-'0':Full;
    bEnglish=Line.Len()==8;
    if(Line.Len()>=6){
        Volume=FMath::Max(1,Line[3]-'0');
        Ambience=Line[4]-'0';
        bShake=Line[5]!='0';
    }
    return true;
}
FString FPreferences::Print() const
{
    return FString::Printf(TEXT("%d%d%d%d%d%d%d"),int(bSound),int(bTrails),int(bExamples),Volume,Ambience,int(bShake),Music)+(bEnglish?TEXT("1"):TEXT(""));
}
float FPreferences::Gain(int32 Level)
{
    return FMath::Pow(FMath::Clamp(Level,0,Full)/float(Full),1.6f);
}
}
