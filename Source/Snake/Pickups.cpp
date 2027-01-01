/**
 * Управляет временными предметами партии. Использует свободные клетки маршрута
 * и стены, не зависит от частоты кадров, отрисовки и звукового устройства.
 */
#include "Match.h"

void FSnakeMatch::OfferClock()
{
    // При быстром сборе продлеваем время, сохраняя цель на её клетке.
    if (Clock.Left > 0 || PlacePickup(Clock, false))
        Clock.Left = ClockLifetime;
}

void FSnakeMatch::EnableBombs(bool Enabled)
{
    if (!Enabled)
    {
        Bomb.Left = 0;
        BombDelay = -1;
    }
    else if (BombDelay < 0)
        BombDelay = FMath::FRandRange(24., 38.);
}

void FSnakeMatch::UpdatePickups(double Delta)
{
    Clock.Left = FMath::Max(0., Clock.Left - Delta);
    HeartAge += Delta;
    Heart.Left = FMath::Max(0., Heart.Left - Delta);
    if (BombDelay < 0)
        return;
    if (Bomb.Left > 0)
    {
        Bomb.Left = FMath::Max(0., Bomb.Left - Delta);
        return;
    }
    BombDelay -= Delta;
    if (BombDelay <= 0)
        BombDelay = PlacePickup(Bomb, true) ? FMath::FRandRange(24., 38.) : 5.;
}

TMap<FIntPoint, FIntPoint> FSnakeMatch::ReachableCells() const
{
    TArray<FIntPoint> Queue{Cells[0]};
    TMap<FIntPoint, FIntPoint> Parents;
    Parents.Add(Cells[0], Cells[0]);
    for (int I = 0; I < Queue.Num(); ++I)
    {
        const auto P = Queue[I];
        for (auto D : {FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1)})
        {
            const auto Q = P + D;
            if (FMath::Abs(Q.X) > Radius || FMath::Abs(Q.Y) > Radius || Parents.Contains(Q) || Cells.Contains(Q) ||
                Wall.Cells.Contains(Q) || Bomb.At(Q))
                continue;
            Parents.Add(Q, P);
            Queue.Add(Q);
        }
    }
    return Parents;
}

bool FSnakeMatch::PlacePickup(FPickup &Item, bool Hazard)
{
    const auto Parents = ReachableCells();
    TArray<FIntPoint> Options;
    for (const auto &Pair : Parents)
    {
        const auto Q = Pair.Key;
        if (Q == Cells[0] || HasFruit(Q) || HasPickup(Q))
            continue;
        auto Distance = [Q](FIntPoint P) { return FMath::Abs(Q.X - P.X) + FMath::Abs(Q.Y - P.Y); };
        if (!Hazard ||
            (Distance(Cells[0]) >= 6 && Distance(Food) >= 3 && (!Extra.Left || Distance(Extra.Cell) >= 3)))
            Options.Add(Q);
    }
    if (Hazard)
    {
        // Сохраняем хотя бы один маршрут к каждой активной цели.
        TArray<FIntPoint> Targets{Food};
        for (const auto *Goal : {&Extra, &Heart, &Clock})
            if (Goal->Left > 0)
                Targets.Add(Goal->Cell);
        for (auto Target : Targets)
        {
            if (!Parents.Contains(Target))
                return false;
            for (auto P = Target; P != Cells[0]; P = Parents.FindChecked(P))
                Options.RemoveSingleSwap(P);
        }
    }
    if (Options.IsEmpty())
        return false;
    Item = {Options[FMath::RandHelper(Options.Num())], Hazard ? 8. : 10.};
    return true;
}
