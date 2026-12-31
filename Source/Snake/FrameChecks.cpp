// Сравнение времени подготовки сцены и всего кадра без записи изображений, в режиме SnakePerf.
#include "SnakeMode.h"
void ASnakeHUD::VerifyPerformance(double FrameStart, double SceneMs)
{
#if !UE_BUILD_SHIPPING
    static int Frame = 0;
    static double Last = 0;
    static TArray<double> SceneCosts, FrameCosts;
    constexpr int Length = 300;
    const int World = Frame / Length, Tick = Frame % Length;
    if (World >= Biomes::Count)
        return;
    if (Tick == 0)
    {
        Profile = FSnakeProfile();
        Profile.Values[FSnakeProfile::World] = World;
        Profile.Values[FSnakeProfile::VSync] = 0;
        Profile.Values[FSnakeProfile::Limit] = 4;
        Apply();
        Open(Page::Home);
        SceneCosts.Reset();
        FrameCosts.Reset();
    }
    if (Tick >= 60)
    {
        SceneCosts.Add(SceneMs);
        FrameCosts.Add((FrameStart - Last) * 1000);
    }
    Last = FrameStart;
    if (Tick == Length - 1)
    {
        SceneCosts.Sort();
        FrameCosts.Sort();
        UE_LOG(LogTemp, Display, TEXT("PerfSample %d scene %.3f frame %.3f p95 %.3f"), World, SceneCosts[120],
               FrameCosts[120], FrameCosts[228]);
        if (World == Biomes::Count - 1)
            FPlatformMisc::RequestExit(false);
    }
    ++Frame;
#endif
}
