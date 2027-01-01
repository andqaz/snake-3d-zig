// Сериализация пользовательских настроек и применение качества средствами Unreal.
#include "Profile.h"
#include "Match.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/IConsoleManager.h"
namespace
{
const TCHAR *Group = TEXT("Snake.Profile");
const TCHAR *Names[] = {
    TEXT("World"),     TEXT("Speed"),     TEXT("Shadows"),     TEXT("Reflections"), TEXT("Indirect"),
    TEXT("Scale"),     TEXT("AA"),        TEXT("Sync"),        TEXT("Limit"),       TEXT("Camera"),
    TEXT("Motion"),    TEXT("Music"),     TEXT("Effects"),     TEXT("Keys"),        TEXT("Buffer"),
    TEXT("Weather"),   TEXT("Ambience"),  TEXT("Nature"),      TEXT("Obstacles"),   TEXT("AutoGraphics"),
    TEXT("TimeOfDay"), TEXT("DayCycle"),  TEXT("CycleLength"), TEXT("AllSound"),    TEXT("Hiss"),
    TEXT("FruitFX"),   TEXT("WallFX"),    TEXT("MenuFX"),      TEXT("RecordFX"),    TEXT("DefeatFX"),
    TEXT("MusicOn"),   TEXT("EffectsOn"), TEXT("NatureOn"),    TEXT("RainOn"),      TEXT("Bombs")};
static_assert(UE_ARRAY_COUNT(Names) == FSnakeProfile::Count);
FString File()
{
    return FPaths::ConvertRelativePathToFull(
        FPaths::ProjectSavedDir() /
        (FParse::Param(FCommandLine::Get(), TEXT("SnakeCheck")) ? TEXT("TestPlayer.ini") : TEXT("Player.ini")));
}
} // namespace
void FSnakeProfile::Load()
{
    FConfigFile Config;
    if (!FPaths::FileExists(File()))
        return;
    Config.Read(File());
    // Существующие установки сохраняют выбранные игроком параметры.
    Values[AutoGraphics] = 0;
    Config.GetString(Group, TEXT("Language"), Language);
    Config.GetString(Group, TEXT("GraphicsDevice"), GraphicsDevice);
    auto Read = [&](const FString &Key, int &V, int High = MAX_int32) {
        Config.GetInt(Group, *Key, V);
        V = FMath::Clamp(V, 0, High);
    };
    for (int I = 0; I < Count; I++)
        Read(Names[I], Values[I], Max[I]);
    for (int I = 0; I < Biomes::Count; I++)
        Read(FString::Printf(TEXT("Best%d"), I), Best[I], FSnakeMatch::MaxScore);
    auto Seconds = [&](const TCHAR *Key) {
        double Value = 0;
        Config.GetDouble(Group, Key, Value);
        return FMath::IsFinite(Value) && Value >= 0 && Value < 1.e11 ? Value : 0.;
    };
    auto LoadRun = [&](const FString &Prefix, FSnakeRun &Run) {
        FString Date;
        if (!Config.GetString(Group, *(Prefix + TEXT("Start")), Date) || !FDateTime::Parse(Date, Run.Started))
            return false;
        Run.Seconds = Seconds(*(Prefix + TEXT("Duration")));
        return Run.Seconds > 0;
    };
    PlayedSeconds = Seconds(TEXT("PlayedSeconds"));
    for (int I = 0; I < Biomes::Count; ++I)
    {
        FSnakeRun Run;
        BestRun[I] = {};
        if (Best[I] > 0 && LoadRun(FString::Printf(TEXT("Best%d"), I), Run))
        {
            Run.Score = Best[I];
            Run.World = I;
            BestRun[I] = Run;
        }
    }
    OwnsBest = false;
    Recent.Reset();
    for (int I = 0; I < HistorySize; ++I)
    {
        const FString Key = FString::Printf(TEXT("Recent%d"), I);
        FSnakeRun Run;
        if (LoadRun(Key, Run) && Config.GetInt(Group, *(Key + TEXT("World")), Run.World) &&
            Config.GetInt(Group, *(Key + TEXT("Score")), Run.Score) && Run.World >= 0 &&
            Run.World < Biomes::Count && Run.Score >= 0 && Run.Score <= FSnakeMatch::MaxScore)
            Recent.Add(Run);
    }
    Read(TEXT("Games"), Games);
    Read(TEXT("Fruits"), Fruits);
    for (int I = 0; I < 4; I++)
    {
        FString Name;
        if (Config.GetString(Group, *FString::Printf(TEXT("Key%d"), I), Name))
        {
            FKey K{FName(*Name)};
            if (K.IsValid() && !K.IsGamepadKey())
                Custom[I] = K;
        }
    }
}
void FSnakeProfile::Save() const
{
    FConfigFile Config;
    auto Write = [&](const FString &Key, int V) { Config.SetString(Group, *Key, *FString::FromInt(V)); };
    for (int I = 0; I < Count; I++)
        Write(Names[I], Values[I]);
    for (int I = 0; I < Biomes::Count; I++)
        Write(FString::Printf(TEXT("Best%d"), I), Best[I]);
    Config.SetString(Group, TEXT("Language"), *Language);
    Config.SetString(Group, TEXT("GraphicsDevice"), *GraphicsDevice);
    auto SaveRun = [&](const FString &Prefix, const FSnakeRun &Run) {
        Config.SetString(Group, *(Prefix + TEXT("Start")), *Run.Started.ToString());
        Config.SetString(Group, *(Prefix + TEXT("Duration")), *FString::SanitizeFloat(Run.Seconds));
    };
    Config.SetString(Group, TEXT("PlayedSeconds"), *FString::SanitizeFloat(PlayedSeconds));
    for (int I = 0; I < Biomes::Count; ++I)
        if (BestRun[I].Seconds > 0)
            SaveRun(FString::Printf(TEXT("Best%d"), I), BestRun[I]);
    for (int I = 0; I < Recent.Num(); ++I)
    {
        const FString Key = FString::Printf(TEXT("Recent%d"), I);
        SaveRun(Key, Recent[I]);
        Write(Key + TEXT("World"), Recent[I].World);
        Write(Key + TEXT("Score"), Recent[I].Score);
    }
    Write(TEXT("Games"), Games);
    Write(TEXT("Fruits"), Fruits);
    for (int I = 0; I < 4; I++)
        Config.SetString(Group, *FString::Printf(TEXT("Key%d"), I), *Custom[I].ToString());
    if (!Config.Write(File()))
        UE_LOG(LogTemp, Error, TEXT("Cannot save profile: %s"), *File());
}
bool FSnakeProfile::TrackRound(int Biome, int Score, double Before, double Elapsed)
{
    if (Elapsed <= Before)
        return false;
    if (Before == 0 || Recent.IsEmpty())
    {
        Recent.Insert(FSnakeRun{FDateTime::Now(), 0., Biome, Score}, 0);
        if (Recent.Num() > HistorySize)
            Recent.Pop();
        OwnsBest = false;
    }
    PlayedSeconds += Elapsed - Before;
    Recent[0].Seconds = Elapsed;
    Recent[0].Score = Score;
    // Равный счёт другой партии не заменяет дату рекорда. Владелец рекорда
    // продолжает накапливать время и после последнего съеденного плода.
    if (Score > Best[Biome])
    {
        Best[Biome] = Score;
        OwnsBest = true;
    }
    if (OwnsBest)
        BestRun[Biome] = Recent[0];
    return Before == 0 || int64(Before / 15.) != int64(Elapsed / 15.);
}
void FSnakeProfile::Graphics() const
{
    auto Set = [](const TCHAR *Key, int V) {
        if (auto *Var = IConsoleManager::Get().FindConsoleVariable(Key))
            Var->Set(V, ECVF_SetByConsole);
    };
    const int Rates[] = {30, 60, 90, 120, 0}, Methods[] = {0, 1, 2, 4};
    Set(TEXT("sg.ShadowQuality"), Values[Shadows]);
    Set(TEXT("sg.ReflectionQuality"), Values[Reflections]);
    Set(TEXT("sg.GlobalIlluminationQuality"), Values[Indirect]);
    Set(TEXT("r.ScreenPercentage"), 50 + 10 * Values[Resolution]);
    Set(TEXT("r.AntiAliasingMethod"), Methods[Values[AntiAlias]]);
    Set(TEXT("r.VSync"), Values[VSync]);
    Set(TEXT("t.MaxFPS"), Rates[Values[Limit]]);
    Set(TEXT("r.RayTracing.Shadows"), Values[Shadows] >= 2 ? 1 : 0);
    Set(TEXT("r.Lumen.HardwareRayTracing"), Values[Indirect] >= 2 || Values[Reflections] >= 2 ? 1 : 0);
}
