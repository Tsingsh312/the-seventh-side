#include "Chapters.h"
#include "FloorDice.h"

namespace DiceTable
{
int32 FChapters::Upto(int32 Layer)
{
    int32 Mask=0;
    for(int32 L=1;L<=FMath::Min(Layer,3);++L){
        for(int32 Hero=0;Hero<3;++Hero) Mask|=Bit(Hero*3+L);
        for(int32 Boss=3*(L-1);Boss<3*L;++Boss) Mask|=Bit(Role+1+Boss);
    }
    return Mask;
}

TArray<int32> FChapters::Dice(int32 Id)
{
    TArray<int32> Out;
    if(Id>0) for(int32 K=1;K<FFloorDie::Count;++K) if(FFloorDie::ChapterOf(K)==Id) Out.Add(K);
    return Out;
}

void FChapters::Reach(int32 Hero,int32 Layer,int32 BossId)
{
    if(Hero>=0 && Hero<3 && Layer>=1 && Layer<=3) Reached|=Bit(Hero*3+Layer);
    if(BossId>=0 && BossId<Count-Role) Reached|=Bit(Role+1+BossId);
}

int32 FChapters::Next(int32 Hero) const
{
    const int32 Waiting=Reached&~Shown;
    // The hero's own first, by layer. Another hero's story waits for that hero.
    for(int32 L=1;L<=3;++L) if(Waiting&Bit(Hero*3+L)) return Hero*3+L;
    for(int32 Id=Role+1;Id<=Count;++Id) if(Waiting&Bit(Id)) return Id;
    return 0;
}

void FChapters::Show(int32 Id)
{
    if(Id<1 || Id>Count) return;
    Reached|=Bit(Id);
    if(Shown&Bit(Id)) return;
    Shown|=Bit(Id);
    for(int32 K:Dice(Id)) if(!Kept.Contains(K)) Unseen.AddUnique(K);
}

bool FChapters::Has(int32 Kind) const
{
    const int32 Id=FFloorDie::ChapterOf(Kind);
    return !Id || (Shown&Bit(Id)) || Kept.Contains(Kind);
}

FChapters FChapters::Inherit(int32 Records,const int32 (&Depth)[3])
{
    FChapters Out;
    for(int32 Hero=0;Hero<3;++Hero)
        for(int32 L=1;L<=FMath::Min(Depth[Hero],3);++L) Out.Reached|=Bit(Hero*3+L);
    // Records bits 6..14 are the bosses beaten.
    for(int32 Boss=0;Boss<Count-Role;++Boss) if(Records&(1<<(6+Boss))) Out.Reached|=Bit(Role+1+Boss);
    Out.Shown=Out.Reached;
    // The chapters do not cover everything the layered pool had opened.
    // Whatever that save could already draw stays with it.
    const int32 Deepest=FMath::Max3(Depth[0],Depth[1],Depth[2]);
    for(int32 K=1;K<FFloorDie::Count;++K){
        const int32 Owner=FFloorDie::OwnerOf(K), Open=Owner<0?Deepest:Depth[Owner];
        if(FFloorDie::Active(K) && Open>0 && FFloorDie::LayerOf(K)<=Open && !Out.Has(K)) Out.Kept.Add(K);
    }
    return Out;
}

static FString List(const TArray<int32>& Ids)
{
    FString Out;
    for(int32 K:Ids) Out+=(Out.IsEmpty()?TEXT(""):TEXT(","))+FString::FromInt(K);
    return Out.IsEmpty()?FString(TEXT("-")):Out;
}

FString FChapters::Print() const
{
    return FString::Printf(TEXT("1 %d %d %s %s"),Reached,Shown,*List(Kept),*List(Unseen));
}

bool FChapters::Read(const FString& Line)
{
    TArray<FString> Words;
    Line.ParseIntoArrayWS(Words);
    if(Words.Num()<3 || Words[0]!=TEXT("1") || !Words[1].IsNumeric() || !Words[2].IsNumeric()) return false;
    FChapters Out;
    Out.Reached=FCString::Atoi(*Words[1]);
    Out.Shown=FCString::Atoi(*Words[2]);
    if(!Valid(Out.Reached) || !Valid(Out.Shown)) return false;
    Out.Reached|=Out.Shown;
    for(int32 Field=3;Field<FMath::Min(5,Words.Num());++Field){
        TArray<FString> Ids;
        Words[Field].ParseIntoArray(Ids,TEXT(","));
        for(const auto& Id:Ids){
            const int32 K=FCString::Atoi(*Id);
            if(K>0 && K<FFloorDie::Count) (Field==3?Out.Kept:Out.Unseen).AddUnique(K);
        }
    }
    *this=MoveTemp(Out);
    return true;
}
}
