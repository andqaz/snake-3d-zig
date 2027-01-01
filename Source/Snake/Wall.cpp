// Расставляет временные препятствия вдали от змеи и проверяет доступность плода до подъёма.
#include "Wall.h"
#include "Match.h"
namespace
{
int Distance(FIntPoint A, FIntPoint B)
{
    return FMath::Abs(A.X - B.X) + FMath::Abs(A.Y - B.Y);
}
bool Reachable(const FSnakeMatch &Game, const TArray<FIntPoint> &Wall)
{
    constexpr int R = FSnakeMatch::Radius, W = 2 * R + 1;
    auto Index = [](FIntPoint P) { return P.X + R + (P.Y + R) * W; };
    bool Seen[W * W] = {};
    for (auto P : Wall)
        Seen[Index(P)] = true;
    for (auto P : Game.Cells)
        Seen[Index(P)] = true;
    TArray<FIntPoint, TInlineAllocator<W * W>> Queue;
    Queue.Add(Game.Cells[0]);
    for (int I = 0; I < Queue.Num(); ++I)
        for (auto D : {FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1)})
        {
            const FIntPoint P = Queue[I] + D;
            if (abs(P.X) > R || abs(P.Y) > R || Seen[Index(P)])
                continue;
            if (Game.Bomb.At(P))
                continue;
            Seen[Index(P)] = true;
            Queue.Add(P);
        }
    return Seen[Index(Game.Food)] && (!Game.Extra.Left || Seen[Index(Game.Extra.Cell)]);
}
bool Place(const FSnakeMatch &G, TArray<FIntPoint> &Out)
{
    const FIntPoint Head = G.Cells[0];
    // Даже на максимальной скорости до стены остаётся время на реакцию.
    const FIntPoint Away = Head == FIntPoint::ZeroValue ? G.Direction * (-1)
                           : abs(Head.X) >= abs(Head.Y) ? FIntPoint(Head.X < 0 ? 1 : -1, 0)
                                                        : FIntPoint(0, Head.Y < 0 ? 1 : -1);
    constexpr int Limit = FSnakeMatch::Radius - 1;
    const bool Corner = FMath::RandBool();
    const int Length = Corner ? 3 : FMath::RandRange(3, 5);
    const int Leg = Corner ? FMath::RandRange(1, 2) : 0;
    for (int Attempt = 0; Attempt < 128; ++Attempt)
    {
        const FIntPoint Start(FMath::RandRange(-Limit, Limit), FMath::RandRange(-Limit, Limit));
        const int Sign = FMath::RandBool() ? 1 : -1;
        const FIntPoint Along = FMath::RandBool() ? FIntPoint(Sign, 0) : FIntPoint(0, Sign);
        const FIntPoint Across = FIntPoint(-Along.Y, Along.X) * (FMath::RandBool() ? 1 : -1);
        TArray<FIntPoint> Candidate;
        for (int I = 0; I < Length + Leg; ++I)
        {
            const FIntPoint P = Start + Along * FMath::Min(I, Length - 1) + Across * FMath::Max(0, I - Length + 1);
            if (abs(P.X) > Limit || abs(P.Y) > Limit || P.X * Away.X + P.Y * Away.Y < 1 || Distance(P, Head) < 8 ||
                Distance(P, G.Food) < 3 || (G.Extra.Left > 0 && Distance(P, G.Extra.Cell) < 3) || G.HasPickup(P) ||
                G.Cells.ContainsByPredicate([&](FIntPoint Cell) { return Distance(Cell, P) < 3; }))
                break;
            Candidate.Add(P);
        }
        if (Candidate.Num() == Length + Leg && Reachable(G, Candidate))
        {
            Out = MoveTemp(Candidate);
            return true;
        }
    }
    return false;
}
} // namespace
void FSnakeWall::Enable()
{
    Enabled = true;
    Delay = FMath::FRandRange(25., 40.);
}
void FSnakeWall::Advance(const FSnakeMatch &Game, double Delta)
{
    if (!Enabled)
        return;
    if (Cells.IsEmpty())
    {
        Delay -= Delta;
        if (Delay > 0)
            return;
        if (Game.Cells.Num() > FSnakeMatch::GrowthCapacity - 16 || !Place(Game, Cells))
        {
            Delay = 6;
            return;
        }
        Age = 0;
        LowerAt = Warning + Rise + FMath::FRandRange(7., 11.);
        return;
    }
    Age += Delta;
    if (Age >= LowerAt + Sink)
    {
        Cells.Reset();
        Delay = FMath::FRandRange(26., 44.);
    }
}
double FSnakeWall::Height(int Index) const
{
    return HeightAt(Index, Age);
}
double FSnakeWall::HeightAt(int Index, double Time) const
{
    const double Offset = .045 * Index;
    return FMath::SmoothStep(Warning + Offset, Warning + Rise, Time) *
           (1 - FMath::SmoothStep(LowerAt + Offset, LowerAt + Sink, Time));
}
