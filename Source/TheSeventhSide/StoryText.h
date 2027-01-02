#pragma once
#include "FloorRoute.h"
#include "SceneKey.h"

namespace DiceTable
{
    struct FFloorPlay;
    struct FSet;
    enum class EShot : uint8 { None, Prologue, Entrance, Half, Fall, Ending, World, Chapter };

    // One shot of the story. Sentences advance on their own or on a press; the
    // camera holds in the room until both the words and the action are over.
    struct FStageShot
    {
        EShot Kind=EShot::None;
        // Out is when the camera starts home, negative until then.
        float Age=0, LineAge=0, Out=-1, Lead=0, Action=0, Tail=0;
        int32 Line=0;
        bool bPressed=false, bHurry=false;
        TArray<FString> Lines;

        static FStageShot Make(EShot Kind,TArray<FString> Words);
        bool On() const {return Kind!=EShot::None;}
        bool Done() const {return Out>=0 && Age>=Out+Tail;}
        bool Speaking() const {return Line<Lines.Num() && Age>=Lead;}
        // How long it runs when nobody touches anything.
        float Planned() const;
        void Advance(float Dt,bool Press,bool Skip);
    };

    namespace Story
    {
        // Every story sentence lives in StoryText.cpp as a Chinese and English
        // pair. Screens ask for the text and never look at the language.
        constexpr int32 MaxSentences=6, MaxChars=60, MaxEnglish=130;
        struct FLine { const TCHAR* Zh; const TCHAR* En; };
        void SetEnglish(bool bEnglish);
        // The one place a language is chosen. Missing English reads as Chinese.
        const TCHAR* Say(const FLine& Line);
        // Prologue and Ending go by hero, Entrance and Fall by boss.
        TArray<FString> Words(EShot Kind,int32 Hero,int32 Boss);
        // The story that comes with a batch of dice, 1..FChapters::Count.
        TArray<FString> Chapter(int32 Id);
        // What has to happen for a chapter's dice to join the pool.
        FString Condition(int32 Id);
        const TCHAR* Arrival(int32 Enemy); // ordinary opponents
        const TCHAR* Defeat(int32 Hero,int32 Layer);
        const TCHAR* Room(FFloorRoute::ERoom Type);
        // A few sentences on the way in, then the buttons. Again is all a
        // second visit hears. Fight stands for the watchman's gift.
        struct FRoomTalk { TArray<FLine> First; FLine Do{}; FLine Ask{}, Answer{}; FLine Again{}; };
        const FRoomTalk* RoomTalk(FFloorRoute::ERoom Type); // none: straight in
        // The English heading of a talk page. Fight is the watchman's gift.
        const TCHAR* RoomEnglish(FFloorRoute::ERoom Type);
        // The opening boons, FFloorRoute::Boons of them. Rule is the main line.
        struct FBoonText { FLine Name, Rule, Flavor; };
        const FBoonText& BoonText(int32 Id);
        const TCHAR* BossEntrance(int32 Boss); // its first sentence
        const TCHAR* BossTitle(int32 Boss);
        // Chinese text is told by its characters, so timing and wrapping need
        // no language passed in.
        bool IsLatin(const FString& Sentence);
        float Seconds(const FString& Sentence);
        // One or two lines, never opening a line on punctuation.
        TArray<FString> Wrap(const FString& Sentence);
        // The archive page.
        const TCHAR* OpponentTitle(int32 Enemy);
        const TCHAR* HeroTitle(int32 Hero);
        const TCHAR* VictoryLine(); // the card's subtitle after a win
        const TCHAR* LossTitle();
        const TCHAR* ArchiveIntro();
        const TCHAR* Ruin(int32 Side);
        const TCHAR* Relic(int32 Side);
        const TCHAR* RelicNote(int32 Side);
        const TCHAR* Unfiled();
        FString Archive(int32 Side);
        // The introduction plays until some hero has finished a prologue.
        bool WorldDue(int32 Folio);
        FSceneKey Origin(int32 Hero);

        int32 SeenBit(EShot Kind,int32 Hero);
        void ReadFolio(int32 Bits,FFloorPlay& Floor);
        int32 VictoryFolio(int32 Previous,const FFloorPlay& Floor);
        int32 NewSide(int32 Before,int32 After);

        struct FHalf
        {
            bool bPending=false, bPlayed=false;
            void Observe(int32 Before,int32 After,int32 MaxHP);
            bool Take(bool Follow,bool Alive);
        };
    }

    // Kept by the mode, never in FRunSnapshot. A loss has no moving camera.
    struct FStoryStage
    {
        FStageShot Shot;
        // Gallery only. Replaces the card's closing sentence when set.
        FString Closing;
        Story::FHalf Half;
        int32 Side=INDEX_NONE, Fresh=0, Page=0;
        bool bCard=false, bLost=false, bRoom=false;
        // The chapter being told after a run, then the page with its new dice.
        int32 Chapter=0, Pick=0, Sky=INDEX_NONE;
        bool bReveal=false, bReplay=false;
        float RevealAge=0, PickAt=0;
        bool bSkipNext=false, bRushNext=false, bApproach=false;
        float LossAge=0, CardAge=0, Fade=-1, Guard=0;
        FSceneKey Target;
        EShot Next=EShot::None;
        bool Busy() const {return Shot.On() || bLost || Fade>=0 || bReveal;}
        float Black() const {return Fade<0?0.f:1.f-FMath::SmoothStep(0.f,.25f,FMath::Abs(Fade-.25f));}
    };
}
