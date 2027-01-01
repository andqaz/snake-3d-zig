// Жизненный цикл игрового режима, переходы партии и регистрация достижений.
#include "SnakeMode.h"
#include "FruitCatalog.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Misc/ConfigCacheIni.h"
#if defined(__EMSCRIPTEN__)
#include <emscripten/emscripten.h>

/// Читает только код языка и номер мира из ссылки сайта в главном потоке браузера.
static void ApplyWebSelection(FSnakeProfile &Profile)
{
    const int World = MAIN_THREAD_EM_ASM_INT({
        const value = new URL(location.href).searchParams.get("world");
        return value && /^[0-9]$/.test(value) ? Number(value) : -1;
    });
    if (World >= 0 && World < Biomes::Count)
        Profile.Values[FSnakeProfile::World] = World;
    const int Code = MAIN_THREAD_EM_ASM_INT({
        const language = new URL(location.href).searchParams.get("lang");
        return language && /^[a-z]{2}$/.test(language) ? language.charCodeAt(0) * 256 + language.charCodeAt(1) : 0;
    });
    if (Code)
        Profile.Language = FString::Printf(TEXT("%c%c"), Code >> 8, Code & 255);
}
#endif

using Phase = FSnakeMatch::EPhase;
using Opt = FSnakeProfile;
ASnakeMode::ASnakeMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = ASnakeHUD::StaticClass();
}
void ASnakeHUD::BeginPlay()
{
    Super::BeginPlay();
    Profile.Load();
#if defined(__EMSCRIPTEN__)
    ApplyWebSelection(Profile);
#endif
    GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"),
                       ProjectVersion, GGameIni);
    LoadEmblems();
    FirstLanguage = !Languages.Load(Profile.Language);
    if (Profile.DetectGraphics())
        Profile.Save();
    VoiceRandom.GenerateNewSeed();
    Scene.Setup(PlayerOwner);
    PlayerOwner->SetInputMode(
        FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(
            EMouseLockMode::DoNotLock));
    if (auto *Ambience = LoadObject<USoundWave>(nullptr, TEXT("/Game/Sounds/Rain.Rain")))
        RainLoop = UGameplayStatics::CreateSound2D(this, Ambience, 1, 1, 0, nullptr, false, false);
    Apply();
    Open(FirstLanguage ? Page::Language : Page::Home);
}
void ASnakeHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Match.Elapsed > 0 && (Screen == Page::Play || Paused))
        Profile.Save();
    Super::EndPlay(Reason);
}
void ASnakeHUD::Cue(const TCHAR *Name, Opt::Option Category)
{
    const int Gain = Profile.Effect(Category);
    if (!Gain)
        return;
    FString Path = FString::Printf(TEXT("/Game/Sounds/%s.%s"), Name, Name);
    if (auto *Wave = LoadObject<USoundWave>(nullptr, *Path))
        UGameplayStatics::PlaySound2D(this, Wave, Gain * .09f);
}
void ASnakeHUD::Apply()
{
    const auto &V = Profile.Values;
    Profile.Graphics();
    if (IsValid(WallChannel))
        WallChannel->SetVolumeMultiplier(Profile.Effect(Opt::WallFX) * .085f);
    if (IsValid(HissChannel))
        HissChannel->SetVolumeMultiplier(Profile.Effect(Opt::Hiss) * .055f);
    for (auto &Voice : BiteChannels)
        if (IsValid(Voice.Get()))
            Voice->SetVolumeMultiplier(Profile.Effect(Opt::FruitFX) * .085f);
    Scene.Climate.Select(V[Opt::Weather]);
    Scene.Lighting.Configure(V[Opt::TimeOfDay], V[Opt::DayCycle] != 0, V[Opt::CycleLength]);
    if (Scene.Biome != V[Opt::World])
    {
        Scene.Change(V[Opt::World]);
        LoadFruitAudio();
    }
    else if (FruitClips.IsEmpty())
        LoadFruitAudio();
    Scene.Angle = V[Opt::Camera];
    Scene.Motion = V[Opt::Motion] != 0;
    Match.QueueDepth = V[Opt::Buffer] + 1;
    SyncClimateAudio();
}
void ASnakeHUD::StartRound()
{
    Paused = false;
    NewRecord = false;
    RecordTime = -10;
    HissDelay = VoiceRandom.FRandRange(16, 30);
    Scene.Juice.Reset();
    RoundBest = Profile.Record();
    Match = FSnakeMatch();
    if (Profile.Values[Opt::Obstacles])
        Match.Wall.Enable();
    Match.QueueDepth = Profile.Values[Opt::Buffer] + 1;
    Match.Rate = .76 + .24 * Profile.Values[Opt::Speed];
    Scene.FruitKind = Profile.Games % Fruits::Count;
    Open(Page::Play);
}
void ASnakeHUD::Simulate(double Dt)
{
    if (Screen != Page::Play)
        return;
    const bool Absent = Match.Wall.Cells.IsEmpty();
    const bool Raised = !Absent && Match.Wall.Age < Match.Wall.LowerAt;
    const double Before = Match.Elapsed;
    // Челюсти сжимаются до смены плода. Порог нельзя пропустить даже на длинном кадре.
    constexpr double Crush = .48;
    if (Match.Phase == Phase::Moving && Match.Cells[0] + Match.Direction == Match.Food)
    {
        const double Next = Match.Fraction + Match.StepFraction(Dt);
        if (Match.Fraction < Crush && Next >= Crush)
        {
            Scene.Juice.Splash(Match, Scene.Biome, Scene.FruitKind);
            BiteSound();
        }
    }
    const bool Ate = Match.Advance(Dt);
    const bool Checkpoint = Profile.TrackRound(Scene.Biome, Match.Score, Before, Match.Elapsed);
    if (Absent && !Match.Wall.Cells.IsEmpty())
        WallSound(true);
    if (Raised && !Match.Wall.Cells.IsEmpty() && Match.Wall.Age >= Match.Wall.LowerAt)
        WallSound(false);
    UpdateHiss(Dt);
    if (Ate)
    {
        Scene.FruitKind = (Scene.FruitKind + 1) % Fruits::Count;
        Profile.Fruits++;
        if (Match.Score > RoundBest && !NewRecord)
        {
            NewRecord = true;
            RecordTime = Clock;
            Cue(TEXT("Record"), Opt::RecordFX);
        }
    }
    if (Ate || Checkpoint)
        Profile.Save();
    if (Match.Phase == Phase::Dead || Match.Phase == Phase::Won)
    {
        if (Match.DefeatAge == 0)
            Cue(Match.Phase == Phase::Won ? TEXT("Record") : TEXT("Fall"),
                Match.Phase == Phase::Won ? Opt::RecordFX : Opt::DefeatFX);
        if (Match.DefeatAge > .98)
        {
            Profile.Games++;
            Profile.Save();
            Open(Page::Result);
        }
    }
}
void ASnakeHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !Canvas->SizeY || !Scene.View)
        return;
    double Dt = FMath::Min(.09, double(GetWorld()->GetDeltaSeconds()));
    Clock += Dt;
    Controls();
    Simulate(double(GetWorld()->GetDeltaSeconds()));
#if !UE_BUILD_SHIPPING
    const double StartFrame = FPlatformTime::Seconds();
#endif
    if (!Paused && Scene.Climate.Advance(GetWorld()->GetDeltaSeconds()))
        SyncClimateAudio();
    Scene.Frame(Match, Paused ? 0 : Dt, double(Canvas->SizeX) / Canvas->SizeY);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("SnakePerf")))
    {
        VerifyPerformance(StartFrame, (FPlatformTime::Seconds() - StartFrame) * 1000);
        return;
    }
#endif
    Overlay();
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("SnakeCheck")))
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("SnakeAudioCheck")))
            VerifyPlayback();
        else
            Verify();
    }
#endif
}
