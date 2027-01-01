/**
 * Смена плодов по времени активной партии. Использует доступные клетки матча
 * и передаёт сцене масштаб появления и затухания каждой цели.
 */
#include "Match.h"

namespace
{
constexpr int SafeSteps = 4;
constexpr double RetrySeconds = 3.;
int Steps(FIntPoint A, FIntPoint B)
{
    return FMath::Abs(A.X - B.X) + FMath::Abs(A.Y - B.Y);
}
} // namespace

void FSnakeMatch::ResetExtra()
{
    Extra.Left = 0;
    ExtraDelay = FMath::FRandRange(12., 16.);
}

bool FSnakeMatch::PlaceTimedFruit(bool Secondary)
{
    TArray<FIntPoint> Options;
    for (const auto &Pair : ReachableCells())
    {
        const auto P = Pair.Key;
        if (Steps(P, Cells[0]) <= SafeSteps || Steps(P, Food) < 4 || HasPickup(P) ||
            (Extra.Left > 0 && Steps(P, Extra.Cell) < 4) || (Bomb.Left > 0 && Steps(P, Bomb.Cell) < 3))
            continue;
        Options.Add(P);
    }
    if (Options.IsEmpty())
        return false;
    const auto Target = Options[FMath::RandHelper(Options.Num())];
    if (Secondary)
    {
        Extra = {Target, FMath::FRandRange(18., 22.)};
        ExtraAge = 0;
    }
    else
    {
        Food = Target;
        FoodAge = 0;
        FoodLeft = FMath::FRandRange(26., 32.);
    }
    return true;
}

void FSnakeMatch::UpdateFruit(double Delta)
{
    FoodAge += Delta;
    FoodLeft -= Delta;
    // При сближении продлеваем видимость, чтобы цель не пропала даже на повороте.
    if (Steps(Cells[0], Food) <= SafeSteps || (Extra.Left > 0 && Extra.Left < 3.))
        FoodLeft = FMath::Max(FoodLeft, RetrySeconds);
    if (FoodLeft <= 0 && !PlaceTimedFruit(false))
        FoodLeft = RetrySeconds;

    if (Extra.Left > 0)
    {
        ExtraAge += Delta;
        Extra.Left -= Delta;
        if (Steps(Cells[0], Extra.Cell) <= SafeSteps)
            Extra.Left = FMath::Max(Extra.Left, RetrySeconds);
        if (Extra.Left <= 0)
            ResetExtra();
        return;
    }
    if (ExtraDelay == 0)
        ResetExtra();
    ExtraDelay -= Delta;
    if (ExtraDelay <= 0 && (FoodLeft < 3. || !PlaceTimedFruit(true)))
        ExtraDelay = RetrySeconds;
}

double FSnakeMatch::FruitScale(bool Secondary) const
{
    const double Age = Secondary ? ExtraAge : FoodAge;
    const double Left = Secondary ? Extra.Left : FoodLeft;
    const double Warning = 1. - FMath::SmoothStep(.4, 2.5, Left);
    return FMath::SmoothStep(0., .23, Age) * FMath::SmoothStep(0., .38, Left) *
           (1. - .045 * Warning * (1. - cos(Left * 6.)));
}
