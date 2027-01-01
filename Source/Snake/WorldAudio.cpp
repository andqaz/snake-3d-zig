// Плейлисты миров и петли природных звуков. Смена мира и громкости проходит независимо от дождя и игровых
// сигналов.
#include "SnakeMode.h"
#include "FruitCatalog.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

namespace
{
constexpr const TCHAR *SoundBanks[Biomes::Count] = {TEXT("Grove"), TEXT("Canyon"), TEXT("North"), TEXT("Dunes"),
                                                    TEXT("Steppe")};

USoundWave *WorldClip(int World, const FString &Suffix)
{
    const FString Key =
        World == Biomes::Dunes && Suffix == TEXT("Bite") ? Suffix : FString(SoundBanks[World]) + Suffix;
    auto *Clip = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Sounds/%s.%s"), *Key, *Key));
    if (!Clip)
        UE_LOG(LogTemp, Error, TEXT("Missing world sound %s"), *Key);
    return Clip;
}
} // namespace
void ASnakeHUD::PickupSound(const TCHAR *Suffix, bool Blast, float Pitch)
{
    const int Gain = Profile.Effect(Blast ? FSnakeProfile::DefeatFX : FSnakeProfile::FruitFX);
    if (Gain > 0)
        if (auto *Clip = WorldClip(Scene.Biome, Suffix))
            UGameplayStatics::PlaySound2D(this, Clip, Gain * .085f, Pitch);
}

void ASnakeHUD::WallSound(bool Rising)
{
    const float Gain = Profile.Effect(FSnakeProfile::WallFX) * .085f;
    if (Gain <= 0)
        return;
    if (auto *Clip = WorldClip(Scene.Biome, Rising ? TEXT("Rise") : TEXT("Sink")))
        WallChannel = UGameplayStatics::SpawnSound2D(this, Clip, Gain);
}
void ASnakeHUD::UpdateHiss(double Dt)
{
    if (!HissClip || Match.Phase != FSnakeMatch::EPhase::Moving)
        return;
    const float Volume = Profile.Effect(FSnakeProfile::Hiss) * .055f;
    if (Volume <= 0)
        return;
    HissDelay -= Dt;
    if (HissDelay > 0 || Match.Catch() > 0 || Match.BiteAge < 1.5 ||
        (IsValid(WallChannel) && WallChannel->IsPlaying()))
        return;
    HissChannel = UGameplayStatics::SpawnSound2D(this, HissClip, Volume, VoiceRandom.FRandRange(.94f, 1.06f));
    HissDelay = VoiceRandom.FRandRange(25, 55);
}
int ASnakeHUD::NextSong(int World)
{
    auto &Queue = Queues[World];
    if (Queue.IsEmpty())
    {
        Queue = {0, 1, 2};
        for (int I = Queue.Num() - 1; I > 0; --I)
            Queue.Swap(I, FMath::RandRange(0, I));
        if (Queue.Last() == LastSong[World])
            Queue.Swap(2, FMath::RandRange(0, 1));
    }
    return LastSong[World] = Queue.Pop();
}
void ASnakeHUD::SongFinished(UAudioComponent *Finished)
{
    if (Finished != Track || !GetWorld() || GetWorld()->bIsTearingDown)
        return;
    Track = nullptr;
    SyncWorldAudio();
}
void ASnakeHUD::SyncClimateAudio(bool NewRound)
{
    const float Fade =
        !NewRound && Profile.Values[FSnakeProfile::Weather] == FSnakeWeather::Automatic ? 4.f : .65f;
    if (RainLoop)
    {
        float Volume = Profile.Level(FSnakeProfile::Ambience) * .058f;
        if (!Scene.Climate.Raining() || !Volume)
        {
            if (RainLoop->IsPlaying())
                RainLoop->FadeOut(Fade, 0);
        }
        else if (!RainLoop->IsPlaying() ||
                 (NewRound && RainLoop->GetPlayState() == EAudioComponentPlayState::FadingOut))
            RainLoop->FadeIn(Fade, Volume);
        else
            RainLoop->AdjustVolume(.15f, Volume);
    }
    SyncWorldAudio();
}
void ASnakeHUD::SyncWorldAudio()
{
    const int World = Scene.Biome;
    const bool Changed = SoundWorld != World;
    SoundWorld = World;
    if (Changed)
        HissClip = World == Biomes::Dunes ? nullptr : WorldClip(World, TEXT("Hiss"));
    auto Sync = [&](TObjectPtr<UAudioComponent> &Channel, float Gain, bool Music) {
        if (Channel && (Changed || Gain <= 0))
        {
            // Завершение старой дорожки при затухании не должно запустить второй плейлист.
            Channel->OnAudioFinishedNative.RemoveAll(this);
            Channel->FadeOut(.42f, 0);
            Channel = nullptr;
        }
        if (Gain <= 0)
            return;
        if (Channel)
        {
            Channel->AdjustVolume(.18f, Gain);
            return;
        }
        FString Suffix = Music ? FString::FromInt(NextSong(World)) : FString(TEXT("Air"));
        if (auto *Clip = WorldClip(World, Suffix))
        {
            Channel = UGameplayStatics::CreateSound2D(this, Clip, 1, 1, 0, nullptr, false, true);
            if (!Channel)
                return;
            if (Music)
                Channel->OnAudioFinishedNative.AddUObject(this, &ASnakeHUD::SongFinished);
            float Seek = 0;
#if !UE_BUILD_SHIPPING
            if (Music && FParse::Param(FCommandLine::Get(), TEXT("SnakeAudioCheck")))
                Seek = Clip->Duration - 1.35f;
#endif
            Channel->FadeIn(.52f, Gain, Seek);
        }
    };
    Sync(Track, Profile.Level(FSnakeProfile::Music) * .055f, true);
    Sync(NatureLoop, Profile.Level(FSnakeProfile::Nature) * (Scene.Climate.Raining() ? .024f : .046f), false);
}

#if !UE_BUILD_SHIPPING
/// Проверяет наличие всех дорожек в архиве и флаги цикла фоновых записей.
void VerifySoundBanks()
{
    extern void VerifyFruitAudio();
    VerifyFruitAudio();
    TSet<USoundWave *> Unique;
    for (int World = 0; World < Biomes::Count; ++World)
    {
        for (int Index = 0; Index < 3; Index++)
        {
            auto *Song = WorldClip(World, FString::FromInt(Index));
            check(Song && !Song->bLooping && Song->Duration > 40);
            Unique.Add(Song);
        }
        auto *Air = WorldClip(World, TEXT("Air"));
        check(Air && Air->bLooping);
        Unique.Add(Air);
        if (World != Biomes::Dunes)
        {
            auto *Voice = WorldClip(World, TEXT("Hiss"));
            check(Voice && !Voice->bLooping && Voice->Duration > .6f && Voice->Duration < 3.f);
            Unique.Add(Voice);
        }
        auto *Bite = WorldClip(World, TEXT("Bite"));
        check(Bite && !Bite->bLooping && Bite->Duration > .1f);
        Unique.Add(Bite);
        for (const TCHAR *Name : {TEXT("Rise"), TEXT("Sink")})
        {
            auto *Wall = WorldClip(World, Name);
            check(Wall && !Wall->bLooping && Wall->Duration > 1.4f);
            Unique.Add(Wall);
        }
    }
    check(Unique.Num() == Biomes::Count * 7 + Biomes::Count - 1);
    TSet<USoundWave *> Pickups;
    for (int World = 0; World < Biomes::Count; ++World)
        for (const TCHAR *Name : {TEXT("Pulse"), TEXT("Heart"), TEXT("Fuse"), TEXT("Paper")})
        {
            auto *Clip = WorldClip(World, Name);
            check(Clip && !Clip->bLooping && Clip->Duration > .5f && Clip->NumChannels == 2);
            Pickups.Add(Clip);
        }
    check(Pickups.Num() == Biomes::Count * 4);
    UE_LOG(LogTemp, Display, TEXT("Pickup audio passed"));
}
#endif

void ASnakeHUD::VerifyPlayback()
{
#if !UE_BUILD_SHIPPING
    // Отдельный тест без benchmark. Проверяет переход после естественного окончания клипа.
    static double Deadline = 0;
    static int World = 0, Initial = INDEX_NONE;
    if (Deadline == 0)
    {
        Profile.Values[FSnakeProfile::World] = World;
        Profile.Values[FSnakeProfile::Music] = 1;
        Profile.Values[FSnakeProfile::Nature] = 1;
        Apply();
        if (!Track || !NatureLoop)
        {
            UE_LOG(LogTemp, Error, TEXT("Test requires active audio device"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        Profile.Values[FSnakeProfile::Effects] = 5;
        if (World == 0)
        {
            check(SalvoClips.Num() == 4);
            for (const auto &Clip : SalvoClips)
                check(Clip && Clip->Duration > .5f);
            Profile.Values[FSnakeProfile::RecordFX] = 0;
            UpdateSalvoAudio(.17);
            check(SalvoChannels.IsEmpty());
            Profile.Values[FSnakeProfile::RecordFX] = 1;
            PreviousSalvoTime = -1;
            UpdateSalvoAudio(0);
            check(SalvoChannels.Num() == 1 && SalvoChannels[0]->IsPlaying());
            UpdateSalvoAudio(.17);
            UpdateSalvoAudio(.17);
            check(SalvoChannels.Num() == 3 && SalvoChannels.Last()->IsPlaying());
            for (int I = 2; I <= 23; ++I)
                UpdateSalvoAudio(I * .1);
            check(SalvoChannels.Num() == 10);
            for (auto &Voice : SalvoChannels)
                Voice->Stop();
            SalvoChannels.Reset();
            PreviousSalvoTime = -1;
            UE_LOG(LogTemp, Display, TEXT("Firework audio passed"));
        }
        Scene.FruitKind = World % Fruits::Count;
        BiteSound();
        check(!BiteChannels.IsEmpty() && BiteChannels.Last()->IsPlaying());
        if (IsValid(WallChannel))
        {
            WallChannel->Stop();
            WallChannel = nullptr;
        }
        Match.Phase = FSnakeMatch::EPhase::Moving;
        Match.BiteAge = 5;
        HissDelay = 1.;
        UpdateHiss(.25);
        if (World != Biomes::Dunes)
        {
            check(HissDelay == .75);
            Profile.Values[FSnakeProfile::Hiss] = 0;
            UpdateHiss(1.);
            check(HissDelay == .75);
            Profile.Values[FSnakeProfile::Hiss] = 1;
            UpdateHiss(1.);
            check(HissChannel && HissChannel->IsPlaying() && HissDelay >= 25 && HissDelay <= 55);
            HissChannel->Stop();
            HissChannel = nullptr;
        }
        else
            check(!HissClip && !HissChannel);
        Match.Phase = FSnakeMatch::EPhase::Ready;
        UE_LOG(LogTemp, Display, TEXT("Snake voice passed world %d"), World);
        WallSound(true);
        check(WallChannel && WallChannel->IsPlaying());
        Initial = LastSong[World];
        Deadline = FPlatformTime::Seconds() + 6.;
    }
    if (LastSong[World] != Initial && Track && Track->IsPlaying() && NatureLoop && NatureLoop->IsPlaying())
    {
        WallSound(false);
        check(WallChannel && WallChannel->IsPlaying());
        UE_LOG(LogTemp, Display, TEXT("Audio transition passed world %d"), World);
        Deadline = 0;
        if (++World == Biomes::Count)
        {
            World = 0;
            UE_LOG(LogTemp, Display, TEXT("Playback passed"));
            FPlatformMisc::RequestExit(false);
        }
    }
    else if (FPlatformTime::Seconds() > Deadline)
    {
        UE_LOG(LogTemp, Error, TEXT("No audio transition in world %d"), World);
        FPlatformMisc::RequestExit(false);
    }
#endif
}
