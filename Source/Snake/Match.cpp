// Проверка границ, столкновений, роста и заполнения поля.
#include "Match.h"
void FSnakeMatch::Turn(FIntPoint D)
{
    const auto Last = Buffer.IsEmpty() ? Direction : Buffer.Last();
    if (D == Last * -1)
        return;
    if (Phase == EPhase::Ready)
    {
        Phase = EPhase::Moving;
        Direction = D;
    }
    else if (Phase == EPhase::Moving && Buffer.Num() < QueueDepth && D != Last)
    {
        // В первые миллисекунды шага ещё можно свернуть на текущей клетке.
        if (Fraction < .095 && Buffer.IsEmpty())
            Direction = D;
        else
            Buffer.Add(D);
    }
}
FVector FSnakeMatch::Link(int Index) const
{
    const auto From = Cells[Index];
    return FMath::Lerp(Point(From), Point(Index ? Cells[Index - 1] : From + Direction), Fraction);
}
bool FSnakeMatch::Advance(double Delta)
{
    if (Phase == EPhase::Dead || Phase == EPhase::Won)
        DefeatAge += Delta;
    if (Phase != EPhase::Pause)
        BiteAge += Delta;
    if (Phase != EPhase::Moving)
        return false;
    Elapsed += Delta;
    Wall.Advance(*this, Delta);
    const double Step = FMath::Min(Delta * Rate, .09) / StepSeconds();
    Fraction += Step;
    DistanceTravelled += Step;
    auto Next = Cells[0] + Direction;
    const bool Eat = Next == Food;
    const int Hit = Cells.Find(Next);
    if (Wall.Blocks(Next) || FMath::Abs(Next.X) > Radius || FMath::Abs(Next.Y) > Radius ||
        (Hit >= 0 && Hit < Cells.Num() - 1))
    {
        if (Fraction > .12)
        {
            Fraction = 0;
            Phase = EPhase::Dead;
        }
        return false;
    }
    if (Fraction < 1)
        return false;
    Fraction -= 1;
    if (!Eat)
        Cells.Pop();
    Cells.Insert(Next, 0);
    if (Buffer.Num())
    {
        Direction = Buffer[0];
        Buffer.RemoveAt(0);
    }
    if (!Eat)
        return false;
    Score++;
    BiteAge = 0;
    TArray<FIntPoint> Empty;
    for (int X = -Radius; X <= Radius; X++)
        for (int Y = -Radius; Y <= Radius; Y++)
            if (!Cells.Contains(FIntPoint(X, Y)) && !Wall.Cells.Contains(FIntPoint(X, Y)))
                Empty.Emplace(X, Y);
    // Освобождаем последние клетки заранее, чтобы стена не подменяла победу.
    if (!Wall.Cells.IsEmpty() && Empty.Num() < 12)
    {
        Wall.LowerAt = FMath::Min(Wall.LowerAt, Wall.Age);
        if (Empty.IsEmpty())
        {
            Empty = MoveTemp(Wall.Cells);
            Wall.Delay = 30;
        }
    }
    if (Empty.IsEmpty())
    {
        Phase = EPhase::Won;
        Fraction = 0;
    }
    else
        Food = Empty[FMath::RandHelper(Empty.Num())];
    return true;
}

FVector FSnakeMatch::Path(double S) const
{
    const double End = Cells.Num() - 1;
    int I = FMath::Clamp(int(S), 0, int(End) - 1);
    FVector A = Link(I), B = Link(I + 1);
    FVector M = I ? (B - Link(I - 1)) * .5 : B - A;
    FVector N = I + 2 < Cells.Num() ? (Link(I + 2) - A) * .5 : B - A;
    FVector P = FMath::CubicInterp(A, M, B, N, S - I);
    return P;
}
