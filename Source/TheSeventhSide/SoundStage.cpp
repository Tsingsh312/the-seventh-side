#include "AfterHoursMode.h"
#include "TableSound.h"
#include "Misc/App.h"
#include "DiceGeometry.h"
#include "FloorGear.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"

using namespace DiceTable;

float AAfterHoursMode::Loudness() const
{
    return bQuiet || !GetWorld()->AllowAudioPlayback()?0.f:Sound::FPreferences::Gain(Volume);
}

void AAfterHoursMode::PlayPCM(TConstArrayView<int16> PCM,int32 Hz,float Gain,float Pitch)
{
    Gain*=Loudness();
    if(Gain<=0 || PCM.IsEmpty()) return;
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Hz);
    Wave->NumChannels=1;
    Wave->Duration=float(PCM.Num())/Hz;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    if(auto* Audio=UGameplayStatics::SpawnSound2D(this,Wave,Gain,Pitch)) Audio->StopDelayed(Wave->Duration/Pitch+.05f);
}

void AAfterHoursMode::PlayClip(int32 Clip,float Gain,float Pitch)
{
    if(bFloorCheck) UE_LOG(LogTemp,Display,TEXT("SOUND: clip=%d gain=%.3f pitch=%.2f at=%.2f"),Clip,Gain,Pitch,Time);
    if(Loudness()>0) PlayPCM(Sound::Get(Clip),Sound::Rate,Gain,Pitch);
}

// The finish tag is written by whoever last dressed the mesh, so the sound
// always belongs to the die that can be seen.
void AAfterHoursMode::Knock(const UPrimitiveComponent* Die,bool Felt,float Gain)
{
    static const FName Finish(TEXT("DreamDieFinish"));
    int32 Kind=0;
    if(Die) for(const FName Tag:Die->ComponentTags)
        if(Finish.IsEqual(Tag,ENameCase::IgnoreCase,false)) Kind=(Tag.GetNumber()-1)/3;
    const int32 Matter=int32(Sound::MatterOf(DieBody(Kind)));
    PlayClip((Felt?Sound::KnockFelt:Sound::KnockDie)+Matter*Sound::Takes+FMath::RandRange(0,Sound::Takes-1),
        Gain,FMath::FRandRange(.93f,1.08f));
}

// One more step up the scale for every effect in a row.
void AAfterHoursMode::SoundCue(const FProcCue& Cue)
{
    const int32 Step=FMath::Min(ClimbStep++,Sound::Steps-1);
    const float Gain=Sound::ClimbGain(Step);
    const bool Edit=!Cue.After.IsEmpty();
    if(Cue.Gear>=0){
        if(Cue.Gear==FFloorGear::Debt) PlayClip(Sound::Stamp,.20f);
        else PlayClip(Sound::Cog,.085f);
    }else if(Cue.Kind==14 && !Edit){
        PlayClip(Sound::GateOpen,.30f);
        return;
    }else if(bDrawing) PlayClip(Sound::Slide,.13f);
    PlayClip(Sound::Climb+Step,Gain);
}

void AAfterHoursMode::SoundRow()
{
    const int32 Rank=Sound::RankOf(Floor.Result.ComboRow);
    // A reroll that keeps the same pair stays silent. Only progress rings.
    if(Rank<=RankHeard) return;
    RankHeard=Rank;
    static constexpr float Gains[]={0,.055f,.075f,.10f,.17f,.23f,.30f};
    PlayClip(Sound::Combo+Rank-1,Gains[Rank]);
}

void AAfterHoursMode::SoundBlow()
{
    using W=Sound::EWeight;
    const auto& R=Floor.Route;
    const W Weight=Sound::WeightOf(Floor.Hit,R.MaxEnemyHP,R.EnemyHP);
    bAnswerHeard=false;
    switch(Weight){
    case W::None:
        if(Floor.Strike.Absorbed>0) PlayClip(Sound::Guarded,.15f);
        break;
    case W::Light: PlayClip(Sound::Light,.20f); break;
    case W::Solid: PlayClip(Sound::Solid,.32f); Jolt(.05f,0); break;
    case W::Heavy: PlayClip(Sound::Heavy,.50f); Jolt(.21f,.075f); break;
    case W::Finish: PlayClip(Sound::Finish,.52f); Jolt(.25f,.12f); break;
    }
}

// The reply lands when its trail reaches the player's life bar.
void AAfterHoursMode::SoundAnswer(float Age)
{
    if(bAnswerHeard || Age<.54f) return;
    bAnswerHeard=true;
    const auto& S=Floor.Strike;
    if(!S.bAnswered) return;
    if(S.HpLoss>0){
        const float Weight=FMath::Clamp(S.HpLoss/20.f,0.f,1.f);
        PlayClip(Sound::Hurt,.20f+.22f*Weight);
        if(S.HpLoss>=12) Jolt(.13f*Weight,0);
    }else if(S.Blocked>0) PlayClip(Sound::Guarded,.15f);
}

void AAfterHoursMode::Jolt(float Size,float Pause)
{
    if(!bShake) return;
    JoltSize=Size;
    JoltAge=0;
    HitStop=Pause;
}

// Only the lens moves. The camera actor keeps the pose everything else reads.
void AAfterHoursMode::TickJolt(float Dt)
{
    if(JoltSize<=0) return;
    JoltAge+=Dt;
    const float Left=JoltSize*FMath::Exp(-9.5f*JoltAge);
    FVector Offset=FVector::ZeroVector;
    if(Left<.004f || !bShake) JoltSize=0;
    else Offset=FVector(0,Left*FMath::Sin(107.f*JoltAge+.6f),Left*.8f*FMath::Cos(83.f*JoltAge));
    Cam->GetCameraComponent()->SetRelativeLocation(Offset);
}

void AAfterHoursMode::MusicBeat(Sound::EBeat Beat)
{
    if(!bFloor || !GetWorld()->AllowAudioPlayback()) return;
    if(!MusicStream) MusicStream=MakeShared<Sound::FMusicStream,ESPMode::ThreadSafe>();
    MusicStream->Accent(Beat);
    UE_LOG(LogTemp,Display,TEXT("MUSIC: beat=%d"),int32(Beat));
}

void AAfterHoursMode::StopMusicBeat()
{
    if(MusicStream) MusicStream->CancelAccent();
}

void AAfterHoursMode::TickMusic()
{
    if(!bFloor || !GetWorld()->AllowAudioPlayback()){
        if(IsValid(MusicVoice)) MusicVoice->SetPaused(true);
        return;
    }
    if(!MusicStream) MusicStream=MakeShared<Sound::FMusicStream,ESPMode::ThreadSafe>();
    const auto& R=Floor.Route;
    const auto TargetMix=Sound::MusicScene(R.Layer,Floor.bSelecting,R.bCombat && !R.bEnded,
        R.Enemy==FFloorRoute::BossClass,R.EnemyHP,R.MaxEnemyHP);
    const bool Chain=TargetMix.bCombat && (Floor.Cue()!=nullptr ||
        (Floor.CueIndex==INDEX_NONE && !Floor.Queue.IsEmpty()));
    MusicStream->Update(TargetMix,Loudness()*Sound::FPreferences::Gain(Music),Chain);

    const bool Hold=Floor.bPaused || (!bFloorCheck && !FApp::HasFocus());
    if(Hold){
        if(IsValid(MusicVoice)) MusicVoice->SetPaused(true);
        return;
    }
    if(!MusicWave){
        MusicWave=NewObject<USoundWaveProcedural>(this);
        MusicWave->SetSampleRate(Sound::MusicRate);
        MusicWave->NumChannels=2;
        MusicWave->Duration=INDEFINITELY_LOOPING_DURATION;
        MusicWave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
        MusicWave->OnSoundWaveProceduralUnderflow.BindLambda(
            [Stream=MusicStream,Buffer=TArray<int16>()](USoundWaveProcedural* Wave,int32 Samples) mutable {
                Stream->Fill(Buffer,(Samples+1)/2);
                Wave->QueueAudio(reinterpret_cast<const uint8*>(Buffer.GetData()),Buffer.Num()*sizeof(int16));
            });
    }
    if(!IsValid(MusicVoice)){
        MusicVoice=UGameplayStatics::CreateSound2D(this,MusicWave,1.f,1.f,0.f,nullptr,false,false);
        if(!MusicVoice) return;
    }
    MusicVoice->SetPaused(false);
    if(!MusicVoice->IsPlaying()){
        MusicVoice->Play();
        UE_LOG(LogTemp,Display,TEXT("MUSIC: play voice=%s"),*MusicVoice->GetName());
    }
}

void AAfterHoursMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(IsValid(MusicVoice)){
        MusicVoice->Stop();
        MusicVoice->DestroyComponent();
    }
    MusicVoice=nullptr;
    MusicWave=nullptr;
    MusicStream.Reset();
    Super::EndPlay(EndPlayReason);
}

void AAfterHoursMode::TickBed()
{
    if(!GetWorld()->AllowAudioPlayback()) return;
    const float Gain=bFloor && !bQuiet?Sound::BedMix*Sound::FPreferences::Gain(Volume)*Sound::FPreferences::Gain(Ambience):0.f;
    const int32 Layer=Floor.bSelecting?1:FMath::Clamp(Floor.Route.Layer,1,3);
    auto Leave=[&](float Seconds){
        if(BedVoice) BedVoice->FadeOut(Seconds,0);
        BedVoice=nullptr;
        BedWave=nullptr;
        BedLayer=0;
    };
    if(Gain<=0){
        if(BedVoice) Leave(.5f);
        return;
    }
    const auto* PCM=Sound::GetBed(Layer);
    if(!PCM) return;
    if(BedLayer!=Layer){
        Leave(3.f);
        BedWave=NewObject<USoundWaveProcedural>(this);
        BedWave->SetSampleRate(Sound::BedRate);
        BedWave->NumChannels=2;
        BedWave->Duration=INDEFINITELY_LOOPING_DURATION;
        BedWave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
        BedWave->QueueAudio(reinterpret_cast<const uint8*>(PCM->GetData()),PCM->Num()*sizeof(int16));
        BedVoice=UGameplayStatics::CreateSound2D(this,BedWave,1.f,1.f,0.f,nullptr,false,true);
        // No voice to be had right now. The next tick asks again.
        if(!BedVoice){BedWave=nullptr;return;}
        BedLayer=Layer;
        BedGain=Gain;
        BedVoice->FadeIn(3.f,Gain);
        UE_LOG(LogTemp,Display,TEXT("SOUND: bed %d"),Layer);
        return;
    }
    if(!BedVoice) return;
    // Half a loop in hand is far more than any loading stall.
    if(BedWave->GetAvailableAudioByteCount()<PCM->Num())
        BedWave->QueueAudio(reinterpret_cast<const uint8*>(PCM->GetData()),PCM->Num()*sizeof(int16));
    if(BedGain!=Gain){
        BedGain=Gain;
        BedVoice->AdjustVolume(.3f,Gain);
    }
}
