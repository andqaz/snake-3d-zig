// Экран статистики Unreal Canvas. Собирает результаты миров и последние партии из профиля.
// Даты выводятся по местному времени игрока на момент первого хода.
#include "SnakeMode.h"
#include "SceneTheme.h"
#include "Engine/Canvas.h"

namespace
{
FString Duration(double Seconds)
{
    const int64 Whole = int64(Seconds);
    return FString::Printf(TEXT("%02lld:%02lld:%02lld"), Whole / 3600, Whole / 60 % 60, Whole % 60);
}
} // namespace

void ASnakeHUD::RecordsPanel(float S)
{
    const auto &T = FSceneTheme::For(Scene.Biome);
    const float X = Canvas->SizeX * .5f - 390 * S, Y = Canvas->SizeY * .5f - 408 * S;
    DrawRect(FSceneTheme::Alpha(T.Ink, .55f), 0, 0, Canvas->SizeX, Canvas->SizeY);
    auto Box = [&](float Left, float Top, float Width, float Height, FColor Color, float Alpha = 1.f) {
        Tile(X + Left * S, Y + Top * S, Width * S, Height * S, 12 * S, FSceneTheme::Alpha(Color, Alpha));
    };
    auto Label = [&](const FString &Value, float Left, float Top, float Size, float Limit, FColor Color,
                     bool Bold = false) {
        Text(Value, X + Left * S, Y + Top * S, Size * S, Color, Bold, false, Limit * S);
    };
    Box(-1, -1, 782, 818, T.Edge);
    Box(0, 0, 780, 816, T.Ink);
    Badge(11, X + 57 * S, Y + 47 * S, 48 * S);
    Label(Heading, 96, 46, 38, 640, T.Paper, true);
    auto Metric = [&](float Left, int IconId, const TCHAR *Name, const FString &Value) {
        Box(Left, 88, 232, 78, T.Panel);
        Badge(IconId, X + (Left + 31) * S, Y + 127 * S, 36 * S);
        Label(Name, Left + 61, 110, 16, 157, T.Muted);
        Label(Value, Left + 61, 140, 25, 157, T.Accent, true);
    };
    Metric(30, 22, TEXT("Время в игре"), Duration(Profile.PlayedSeconds));
    Metric(274, 0, TEXT("Партий"), FString::FromInt(Profile.Games));
    Metric(518, 21, TEXT("Плодов"), FString::FromInt(Profile.Fruits));
    auto Header = [&](float Top, const TCHAR *Title) {
        Label(Title, 42, Top, 20, 255, T.Accent, true);
        Label(TEXT("Счёт"), 314, Top, 16, 86, T.Muted, true);
        Label(TEXT("Длительность"), 410, Top, 16, 132, T.Muted, true);
        Label(TEXT("Начало партии"), 560, Top, 16, 175, T.Muted, true);
    };
    auto Entry = [&](float Top, int World, int Score, const FSnakeRun &Run, bool Best) {
        Box(30, Top - 19, 720, 38, T.Panel, .77f);
        Badge(World == Biomes::Steppe ? 25 : World + 1, X + 57 * S, Y + Top * S, 26 * S);
        Label(Biomes::Names[World], 84, Top, 18, 217, T.Paper);
        Label(FString::Printf(TEXT("%03d"), Score), 314, Top, 20, 84, Best ? T.Highlight : T.Paper, true);
        const bool Known = Run.Seconds > 0;
        Label(Known ? Duration(Run.Seconds) : FString(TEXT("—")), 410, Top, 18, 130, T.Paper);
        Label(Known ? Run.Started.ToString(TEXT("%d.%m.%Y  %H:%M")) : FString(TEXT("—")), 560, Top, 18, 178,
              T.Muted);
    };
    Header(198, TEXT("По мирам"));
    for (int I = 0; I < Biomes::Count; I++)
        Entry(240 + 43 * I, I, Profile.Best[I], Profile.BestRun[I], true);
    Header(467, TEXT("Последние партии"));
    if (Profile.Recent.IsEmpty())
        Text(TEXT("Пока нет новых партий"), X + 390 * S, Y + 595 * S, 20 * S, T.Muted, false, true, 650 * S);
    for (int I = 0; I < Profile.Recent.Num(); I++)
    {
        const auto &Run = Profile.Recent[I];
        Entry(509 + 43 * I, Run.World, Run.Score, Run, false);
    }
}
