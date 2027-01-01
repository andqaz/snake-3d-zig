// Проверки правил без рендера для диагностического запуска SnakeCheck.
#include "Match.h"
#include "SwipeGesture.h"
#if !UE_BUILD_SHIPPING
namespace
{
void CheckManeuvers()
{
    using Phase = FSnakeMatch::EPhase;
    FSwipeGesture Swipe;
    Swipe.Begin({100, 100}, 1000);
    check(Swipe.Move({104, 99}) == FIntPoint::ZeroValue);
    check(Swipe.Move({141, 100}) == FIntPoint(1, 0));
    check(Swipe.Move({184, 104}) == FIntPoint::ZeroValue);
    check(Swipe.Move({186, 60}) == FIntPoint(0, -1));
    check(Swipe.Move({130, 60}) == FIntPoint(-1, 0));
    check(Swipe.Move({130, 110}) == FIntPoint(0, 1));
    check(!Swipe.End({130, 110}));
    Swipe.Begin({42, 42}, 600);
    check(Swipe.End({42, 43}));
    for (double Rate : {.76, 1., 1.24})
    {
        FSnakeMatch Game;
        Game.Cells = {{7, 0}, {6, 0}, {5, 0}, {4, 0}};
        Game.Food = {-5, 4};
        Game.Rate = Rate;
        Game.Score = 60;
        Game.Turn({1, 0});
        for (int I = 0; I < 19; ++I)
            Game.Advance(.025);
        check(Game.Phase == Phase::Moving && Game.Fraction < .12);
        Game.Phase = Phase::Pause;
        Game.Advance(10.);
        Game.Phase = Phase::Moving;
        Game.Advance(.025);
        check(Game.Phase == Phase::Moving);
        auto Hit = Game;
        Hit.Advance(.05);
        check(Hit.Phase == Phase::Dead);
        Game.Turn({-1, 0});
        check(Game.Direction == FIntPoint(1, 0));
        Game.Turn({0, 1});
        for (int I = 0; I < 8; ++I)
            Game.Advance(.025);
        check(Game.Phase == Phase::Moving && Game.Cells[0].Y > 0);
    }
    FSnakeMatch Corner;
    Corner.Cells = {{6, 0}, {5, 0}, {4, 0}, {3, 0}};
    Corner.Fraction = .96;
    Corner.Turn({1, 0});
    Corner.Advance(.09);
    check(Corner.Cells[0] == FIntPoint(7, 0) && Corner.Phase == Phase::Moving);
    UE_LOG(LogTemp, Display, TEXT("Swipe and maneuver checks passed"));
}

void CheckFruitTiming()
{
    using Phase = FSnakeMatch::EPhase;
    FSnakeMatch G;
    G.Food = {-7, -7};
    const auto First = G.Food;
    G.Advance(25);
    check(G.FoodLeft == 29 && !G.Extra.Left);
    G.Turn({1, 0});
    G.Advance(11);
    check(!G.Extra.Left);
    G.Advance(6);
    check(G.Extra.Left >= 18 && G.Extra.Left <= 22 && G.Extra.Cell != First && !G.Cells.Contains(G.Extra.Cell));
    const auto Active = G.Extra;
    G.Phase = Phase::Pause;
    G.Advance(80);
    check(G.Extra.Left == Active.Left && G.FoodLeft == 12);
    G.Phase = Phase::Moving;
    G.FoodLeft = .01;
    G.Advance(.02);
    check(G.Food != First && G.Food != Active.Cell && G.Score == 0 && G.Extra.Cell == Active.Cell);
    G.Extra.Cell = {-6, 6};
    G.Extra.Left = .01;
    G.Advance(.02);
    check(!G.Extra.Left);
    FSnakeMatch Bite;
    Bite.Turn({1, 0});
    Bite.Extra = {{2, 0}, .01};
    Bite.FoodLeft = .01;
    const auto Main = Bite.Food;
    for (int I = 0; I < 11; ++I)
        Bite.Advance(.025);
    check(Bite.Score == 1 && !Bite.Extra.Left && Bite.Food == Main && Bite.FoodLeft > 2 && Bite.Cells.Num() == 5);
    UE_LOG(LogTemp, Display, TEXT("Fruit timing passed"));
}

void CheckClock()
{
    FSnakeMatch G;
    G.Turn({1, 0});
    auto Move = [&]() {
        G.Fraction = .99;
        return G.Advance(.01);
    };
    auto EatTwelve = [&](bool TurnAtCorner) {
        for (int I = 1; I <= 12; ++I)
        {
            if (TurnAtCorner && I == 7)
                G.Direction = {0, 1};
            // Оставляем заданный маршрут свободным от случайных сердец.
            G.Heart.Left = 0;
            G.Food = G.Cells[0] + G.Direction;
            check(Move());
            check((G.Clock.Left > 0) == (I == 12));
        }
    };
    EatTwelve(true);
    check(!G.HasFruit(G.Clock.Cell) && !G.Cells.Contains(G.Clock.Cell) && G.HasPickup(G.Clock.Cell));
    auto Expire = G;
    Expire.Phase = FSnakeMatch::EPhase::Pause;
    Expire.Advance(12.);
    check(Expire.Clock.Left == FSnakeMatch::ClockLifetime);
    Expire.Phase = FSnakeMatch::EPhase::Moving;
    Expire.Advance(11.);
    check(!Expire.Clock.Left && Expire.StepSeconds() == G.StepSeconds());
    G.Food = {-4, 3};
    G.Clock.Cell = G.Cells[0] + G.Direction;
    const int Length = G.Cells.Num();
    check(!Move() && !G.Clock.Left && G.Score == 12 && G.Cells.Num() == Length);
    check(FMath::IsNearlyEqual(G.StepSeconds(), .235));
    G.Direction = {-1, 0};
    EatTwelve(false);
    check(FMath::IsNearlyEqual(G.StepSeconds(), .211));
    G.Score = 65;
    G.Food = {-5, 3};
    G.Clock.Cell = G.Cells[0] + G.Direction;
    check(!Move() && FMath::IsNearlyEqual(G.StepSeconds(), .143));
    UE_LOG(LogTemp, Display, TEXT("Clock rules passed"));
}

void CheckPickups()
{
    using EPhase = FSnakeMatch::EPhase;
    FSnakeMatch G;
    G.Score = 9;
    G.Food = {2, 0};
    G.Turn({1, 0});
    for (int I = 0; I < 10; ++I)
        G.Advance(.025);
    check(G.Score == 10 && G.Heart.Left > 9 && G.Heart.Cell != G.Food && !G.Cells.Contains(G.Heart.Cell));
    G.Phase = EPhase::Pause;
    const double Left = G.Heart.Left;
    G.Advance(50);
    check(G.Heart.Left == Left);
    G.Phase = EPhase::Moving;
    G.Cells.Append({{-3, 0}, {-4, 0}, {-5, 0}});
    const int Size = G.Cells.Num();
    G.Food = {6, 6};
    G.Heart.Cell = {3, 0};
    for (int I = 0; I < 10; ++I)
        G.Advance(.025);
    check(G.Score == 10 && G.Cells.Num() == Size - 2 && !G.Heart.Left && G.Phase == EPhase::Moving);
    G.EnableBombs(true);
    G.Advance(39);
    check(G.Bomb.Left == 8 && G.Bomb.Cell != G.Food && !G.Cells.Contains(G.Bomb.Cell));
    FSnakeMatch Expire = G;
    Expire.Advance(9);
    check(!Expire.Bomb.Left);
    Expire.EnableBombs(false);
    Expire.Advance(50);
    check(!Expire.Bomb.Left);
    G.Bomb.Cell = G.Cells[0] + G.Direction;
    for (int I = 0; I < 10; ++I)
        G.Advance(.025);
    check(G.Phase == EPhase::Dead && G.Exploded && G.Score == 10);
    UE_LOG(LogTemp, Display, TEXT("Pickup rules passed"));
}

void CheckWalls()
{
    FSnakeMatch G;
    G.Wall.Advance(G, 60);
    check(G.Wall.Cells.IsEmpty());
    G.Wall.Enable();
    check(G.Wall.Delay >= 25 && G.Wall.Delay <= 40);
    G.Phase = FSnakeMatch::EPhase::Pause;
    G.Advance(45);
    check(G.Wall.Delay >= 25);
    G.Cells = {{5, 0}, {4, 0}, {3, 0}, {2, 0}};
    G.Food = {-2, 1};
    int Placed = 0;
    for (int Trial = 0; Trial < 100; ++Trial)
    {
        G.Wall.Advance(G, 45);
        if (G.Wall.Cells.IsEmpty())
            continue;
        ++Placed;
        const auto Points = G.Wall.Cells;
        check(Points.Num() >= 3 && Points.Num() <= 5);
        for (auto P : Points)
        {
            check(P.X < 0 && !G.Cells.Contains(P) && P != G.Food);
            check(abs(P.X - 5) + abs(P.Y) >= 8);
        }
        check(!G.Wall.Blocks(Points[0]));
        G.Wall.Advance(G, 2);
        check(G.Wall.Height(0) == 1 && G.Wall.Blocks(Points[0]) && G.Wall.Cells == Points);
        G.Wall.Advance(G, G.Wall.LowerAt - G.Wall.Age + .5);
        check(G.Wall.Height(0) > 0 && G.Wall.Height(0) < 1);
        G.Wall.Advance(G, 1);
        check(G.Wall.Cells.IsEmpty() && G.Wall.Delay >= 26 && G.Wall.Delay <= 44);
    }
    check(Placed > 0);
    // Голова окружена телом с четырёх сторон. Подъём откладывается.
    G.Cells = {{0, 0}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}};
    G.Wall.Advance(G, 50);
    check(G.Wall.Cells.IsEmpty());
    G = FSnakeMatch();
    G.Wall.Enable();
    G.Wall.Cells = {{2, 0}, {3, 0}, {4, 0}};
    G.Wall.Age = FSnakeWall::Warning;
    G.Wall.LowerAt = 10;
    check(!G.Wall.Blocks({2, 0}));
    G.Wall.Age = 2;
    G.Wall.LowerAt = 10;
    G.Turn({1, 0});
    for (int I = 0; I < 10; ++I)
        G.Advance(.05);
    check(G.Phase == FSnakeMatch::EPhase::Moving);
    G.Advance(.05);
    G.Advance(.05);
    check(G.Phase == FSnakeMatch::EPhase::Dead);
    G = FSnakeMatch();
    G.Wall.Enable();
    G.Wall.Cells = {{3, 2}, {4, 2}, {5, 2}};
    G.Wall.LowerAt = 10;
    G.Food = {2, 0};
    G.Turn({1, 0});
    for (int I = 0; I < 11; ++I)
        G.Advance(.025);
    check(G.Score == 1 && !G.Wall.Cells.Contains(G.Food));
    UE_LOG(LogTemp, Display, TEXT("Wall rules passed"));
}
} // namespace
/// Задаёт одинаковый подход к поперечному участку тела для теста правил и контрольного кадра.
void PrepareSelfContact(FSnakeMatch &Match)
{
    Match.Cells = {{0, 0},   {1, 0},  {2, 0},  {2, -1}, {2, -2}, {1, -2}, {0, -2}, {-1, -2},
                   {-1, -1}, {-1, 0}, {-1, 1}, {-1, 2}, {-1, 3}, {-1, 4}, {-1, 5}, {-1, 6}};
    Match.Direction = {-1, 0};
    Match.Turn({-1, 0});
    Match.Food = {5, 4};
}

/// Останавливает тестовую сборку при регрессии симуляции.
void VerifySnakeRules()
{
    CheckWalls();
    CheckManeuvers();
    CheckFruitTiming();
    CheckClock();
    CheckPickups();
    using EPhase = FSnakeMatch::EPhase;
    FSnakeMatch Match;
    check(Match.Cells.Num() == FSnakeMatch::StartLength && Match.StepSeconds() == .255);
    check(FSnakeMatch::GrowthCapacity == 221 && FSnakeMatch::MaxScore == 275);
    Match.Score = 25;
    check(FMath::IsNearlyEqual(Match.StepSeconds(), .205));
    Match.Score = FSnakeMatch::MaxScore;
    check(Match.StepSeconds() == .14);
    Match.Score = 0;
    Match.Turn({-1, 0});
    check(Match.Phase == EPhase::Ready);
    Match.Turn({1, 0});
    FSnakeMatch Timer = Match;
    Timer.Advance(.05);
    Timer.Phase = EPhase::Pause;
    Timer.Advance(1);
    check(Timer.Elapsed == .05);
    Timer.Phase = EPhase::Dead;
    Timer.Advance(1);
    check(Timer.Elapsed == .05);
    FSnakeMatch Bite = Match;
    Bite.Food = {2, 0};
    Bite.Advance(.08);
    Bite.Advance(.08);
    check(Bite.Catch() > .25 && Bite.Catch() < 1.);
    Bite.Advance(.08);
    Bite.Advance(.04);
    check(Bite.BiteAge == 0 && Bite.Score == 1);
    Bite.QueueDepth = 1;
    Bite.Turn({0, 1});
    Bite.Turn({-1, 0});
    check(Bite.Buffer.Num() == 1);
    int Initial = Match.Cells.Num();
    for (int I = 0; I < 41; I++)
        Match.Advance(.025);
    check(Match.Cells.Num() == Initial + 1 && Match.Score == 1 && !Match.Cells.Contains(Match.Food));
    Match.Phase = EPhase::Pause;
    double Before = Match.Fraction;
    Match.Advance(.05);
    check(Match.Fraction == Before);
    Match.Phase = EPhase::Moving;
    Match.Advance(.04);
    Match.Turn({0, -1});
    Match.Turn({0, 1});
    Match.Turn({-1, 0});
    check(Match.Buffer.Num() == 2 && Match.Buffer.Last() == FIntPoint(-1, 0));
    Match = FSnakeMatch();
    Match.Turn({1, 0});
    for (int I = 0; I < 90; I++)
        Match.Advance(.025);
    check(Match.Phase == EPhase::Dead);
    Match = FSnakeMatch();
    Match.Cells = {{1, 1}, {1, 2}, {2, 2}, {2, 1}, {2, 0}};
    Match.Turn({1, 0});
    Match.Advance(.05);
    check(Match.Phase == EPhase::Moving);
    FSnakeMatch Escape = Match;
    Escape.Turn({0, -1});
    check(Escape.Direction == FIntPoint(0, -1));
    for (int I = 0; I < 11; ++I)
        Escape.Advance(.025);
    check(Escape.Phase == EPhase::Moving && Escape.Cells[0] == FIntPoint(1, 0));
    for (int I = 0; I < 32; ++I)
        Match.Advance(.025);
    check(Match.Phase == EPhase::Dead && Match.Fraction > .54 && Match.Fraction < .7);
    Match = FSnakeMatch();
    Match.Cells = {{1, 1}, {1, 2}, {2, 2}, {2, 1}};
    Match.Turn({1, 0});
    for (int I = 0; I < 11; ++I)
        Match.Advance(.025);
    check(Match.Phase == EPhase::Moving && Match.Cells[0] == FIntPoint(2, 1));
    double Contact = 0;
    for (double Delta : {.09, .025, .007})
    {
        Match = FSnakeMatch();
        PrepareSelfContact(Match);
        for (int I = 0; I < 130; ++I)
            Match.Advance(Delta);
        check(Match.Phase == EPhase::Dead && Match.Fraction > .2 && Match.Fraction < .3);
        check(Contact == 0 || Contact == Match.Fraction);
        Contact = Match.Fraction;
        check(FMath::IsNearlyEqual(Match.DistanceTravelled, Contact));
    }
    Match = FSnakeMatch();
    Match.Cells.Reset();
    for (int Y = -7; Y <= 7; Y++)
        for (int X = -7; X <= 7; X++)
            if (Y != -7 || X != -6)
                Match.Cells.Emplace(X, Y);
    Match.Food = {-6, -7};
    Match.Turn({1, 0});
    for (int I = 0; I < 11; I++)
        Match.Advance(.025);
    check(Match.Phase == EPhase::Won);
    UE_LOG(LogTemp, Display, TEXT("Snake rules passed"));
}
#endif
