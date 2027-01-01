// Проверка границ, столкновений, роста и заполнения поля.
#include "Match.h"
// Сглаживаем неподвижные углы маршрута, затем сдвигаем кольца по нему.
// При интерполяции уже движущихся звеньев изгиб менял длину дважды за клетку.
FVector FSnakeMatch::Centerline(double Along) const
{
    const int I = FMath::Clamp(FMath::RoundToInt(Along), 0, Cells.Num() - 1);
    const FIntPoint Center = Cells[I];
    const FVector In = FSnakeMatch::Point(I ? Center - Cells[I - 1] : Direction * -1);
    const FVector Out = Cells.IsValidIndex(I + 1) ? FSnakeMatch::Point(Cells[I + 1] - Center) : In;
    const double U = Along - I;
    const double Blend = .5 * FMath::Square(FMath::Max(0., U + .5));
    return FSnakeMatch::Point(Center) + In * U + (Out - In) * Blend;
}

bool FSnakeMatch::Blocked(FIntPoint Next) const
{
    const int Hit = Cells.Find(Next);
    return Wall.Blocks(Next) || FMath::Abs(Next.X) > Radius || FMath::Abs(Next.Y) > Radius ||
           (Hit >= 0 && Hit < Cells.Num() - 1);
}

bool FSnakeMatch::StopAtContact()
{
    const auto Next = Cells[0] + Direction;
    if (!Blocked(Next))
        return false;

    // Для края и стены нос уже у границы клетки. У тела есть свободное
    // пространство до чешуи, особенно на изгибе и возле кончика хвоста.
    double Contact = .12;
    const int Hit = Cells.Find(Next);
    if (Hit > 0 && Hit < Cells.Num() - 1)
    {
        constexpr double NoseOffset = 16., NoseRadius = 10., BodyRadius = 12.;
        constexpr int Samples = 64;
        const FVector Origin = Point(Cells[0]);
        const FVector Forward = Point(Direction);
        const FVector Neck = Point(Cells[1]);
        const double Tail = Cells.Num() - 1;
        // Одинаковая сетка отсчётов при любом FPS, включая кадр после поворота.
        Contact = 1.;
        const int LastSample = FMath::Min(Samples, int(Fraction * Samples));
        for (int I = 0; I <= LastSample; ++I)
        {
            const double T = double(I) / Samples;
            const FVector Head = Origin + T * Forward;
            const FVector Nose = Head + NoseOffset * (Head - FMath::Lerp(Neck, Origin, T)).GetSafeNormal();
            for (int J = -6; J <= 6; ++J)
            {
                const double Along = Hit + J / 8.;
                if (Along + T > Tail)
                    break;
                // Над низким хвостом проходит верхняя часть морды.
                // В контакт вступает только узкая нижняя часть челюсти.
                const double RadiusAtLink = BodyRadius * Taper(Tail, Along + T);
                constexpr double JawRadius = 2.;
                const double Reach = RadiusAtLink + FMath::Lerp(JawRadius, NoseRadius,
                                                                FMath::SmoothStep(3., BodyRadius, RadiusAtLink));
                if (FVector::DistSquared2D(Nose, Centerline(Along)) <= Reach * Reach)
                {
                    Contact = T;
                    break;
                }
            }
            if (Contact == T)
                break;
        }
    }
    if (Fraction >= Contact)
    {
        DistanceTravelled -= Fraction - Contact;
        Fraction = Contact;
        Phase = EPhase::Dead;
    }
    return true;
}

// Тормозим до границы контакта. На повороте смещение носа остаётся меньше
// четырёх сантиметров, поэтому при спасении голова не отскакивает от стены.
bool FSnakeMatch::Brake(double Delta)
{
    if (BrakingTime >= ManeuverSeconds || !Blocked(Cells[0] + Direction))
        return false;
    BrakingTime = FMath::Min(ManeuverSeconds, BrakingTime + FMath::Min(Delta, .09));
    const double T = BrakingTime / ManeuverSeconds;
    const double Target = .08 * T * (2. - T);
    DistanceTravelled += Target - Fraction;
    Fraction = Target;
    return true;
}

void FSnakeMatch::Turn(FIntPoint D)
{
    if (Phase == EPhase::Moving && Blocked(Cells[0] + Direction))
    {
        // Свободный выход важнее накопленных команд. Запрещаем разворот в шею.
        if (D != Direction * -1 && Cells[0] + D != Cells[1] && !Blocked(Cells[0] + D))
        {
            Buffer.Reset();
            Direction = D;
        }
        return;
    }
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
        if (Buffer.IsEmpty() && Cells[0] + D != Cells[1] && Fraction < .095)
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
    UpdatePickups(Delta);
    UpdateFruit(Delta);
    if (Brake(Delta))
        return false;
    const double Step = StepFraction(Delta);
    Fraction += Step;
    DistanceTravelled += Step;
    auto Next = Cells[0] + Direction;
    const bool Eat = HasFruit(Next);
    if (StopAtContact())
        return false;
    if (Fraction < 1)
        return false;
    Fraction -= 1;
    if (!Eat)
        Cells.Pop();
    Cells.Insert(Next, 0);
    if (Bomb.At(Next))
    {
        Bomb.Left = Heart.Left = Clock.Left = 0;
        Exploded = true;
        Phase = EPhase::Dead;
        DistanceTravelled -= Fraction;
        Fraction = 0;
        return false;
    }
    if (Clock.At(Next))
    {
        Clock.Left = 0;
        // Очки сверх предела не должны поглощать эффект часов.
        SpeedDiscount = Score - FMath::Max(0, SpeedLevel() - ClockSlowdown);
    }
    if (Heart.At(Next))
    {
        Heart.Left = HeartAge = 0;
        Cells.SetNum(FMath::Max(StartLength, Cells.Num() - Shrink), EAllowShrinking::No);
    }
    if (Buffer.Num())
    {
        Direction = Buffer[0];
        Buffer.RemoveAt(0);
    }
    BrakingTime = 0;
    // Даже при большом остатке шага даём игроку время на следующей клетке.
    if (Blocked(Cells[0] + Direction))
    {
        if (!Buffer.IsEmpty())
            Turn(Buffer[0]);
        Brake(0);
    }
    if (!Eat)
        return false;
    const int PreviousSpeed = SpeedLevel();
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
    {
        // На почти заполненном поле последний свободный квадрат нужен плоду.
        auto Available = Empty.FilterByPredicate([&](FIntPoint P) { return !HasPickup(P); });
        if (Available.IsEmpty())
        {
            Heart.Left = Bomb.Left = Clock.Left = 0;
            Available = MoveTemp(Empty);
        }
        if (Extra.At(Next))
            ResetExtra();
        else
        {
            if (Extra.Left > 0)
            {
                if (Available.Num() == 1)
                    ResetExtra();
                else
                    Available.RemoveSingleSwap(Extra.Cell);
            }
            // На тесном поле допускаем близкий плод вместо остановки партии.
            if (!PlaceTimedFruit(false))
            {
                Food = Available[FMath::RandHelper(Available.Num())];
                FoodAge = 0;
                FoodLeft = FMath::FRandRange(26., 32.);
            }
        }
        if (Score % HeartInterval == 0)
        {
            Heart.Left = 0;
            PlacePickup(Heart, false);
        }
        if (SpeedLevel() > PreviousSpeed && ++Accelerations == AccelerationsPerClock)
        {
            Accelerations = 0;
            OfferClock();
        }
    }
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
