// Клеточная симуляция партии без зависимостей от окна и рендера.
#pragma once
#include "CoreMinimal.h"
#include "Wall.h"

/// Хранит маршрут от головы к хвосту и буфер двух поворотов.
struct FSnakeMatch
{
    static constexpr int Radius = 7;
    static constexpr int StartLength = 4;
    static constexpr int GrowthCapacity = (Radius * 2 + 1) * (Radius * 2 + 1) - StartLength;
    static constexpr int HeartInterval = 10, Shrink = 2;
    // Каждые десять очков могут занять лишь восемь клеток при сборе всех сердец.
    static constexpr int MaxScore = GrowthCapacity + GrowthCapacity / (HeartInterval - Shrink) * Shrink;
    /// Временный предмет занимает клетку только до истечения игрового времени.
    struct FPickup
    {
        FIntPoint Cell = FIntPoint::ZeroValue;
        double Left = 0;
        bool At(FIntPoint P) const
        {
            return Left > 0 && Cell == P;
        }
    };
    static constexpr double ClockLifetime = 10.;
    FPickup Heart, Bomb, Extra, Clock;
    double FoodAge = 10, ExtraAge = 0;
    double FoodLeft = 29;
    /// Проверяет обе цели, включая дополнительную только во время её активности.
    bool HasFruit(FIntPoint P) const
    {
        return P == Food || Extra.At(P);
    }
    /// Масштаб появления и мягкого предупреждения перед сменой позиции.
    double FruitScale(bool Secondary) const;
    bool Exploded = false;
    double HeartAge = 10;
    /// Переключает бомбы без сброса действующего таймера при изменении других настроек.
    void EnableBombs(bool Enabled);
    /// Проверяет занятость клетки предметами для размещения фруктов и стен.
    bool HasPickup(FIntPoint P) const
    {
        return Heart.At(P) || Bomb.At(P) || Clock.At(P);
    }
    /// Возвращает силу захвата предмета во время движения головы к его клетке.
    double IntakeAt(FIntPoint P) const
    {
        return Cells[0] + Direction == P && (Phase == EPhase::Moving || Phase == EPhase::Pause)
                   ? FMath::SmoothStep(.18, 1., Fraction)
                   : 0.;
    }
    /// Продолжительность шага при нормальной скорости в секундах.
    double StepSeconds() const
    {
        return FMath::Max(.14, .255 - SpeedLevel() * .002);
    }
    static constexpr double Pitch = 50;
    enum class EPhase
    {
        Ready,
        Moving,
        Pause,
        Dead,
        Won
    };
    EPhase Phase = EPhase::Ready;
    TArray<FIntPoint> Cells = {{1, 0}, {0, 0}, {-1, 0}, {-2, 0}};
    TArray<FIntPoint> Buffer;
    FIntPoint Food{5, 0}, Direction{1, 0};
    int Score = 0;
    FSnakeWall Wall;
    double Elapsed = 0, DistanceTravelled = 0;
    double Fraction = 0, Rate = 1, BiteAge = 10, DefeatAge = 0;
    int QueueDepth = 2;
    /// Доля клетки за кадр с ограничением скачков при задержке рендера.
    double StepFraction(double Delta) const
    {
        return FMath::Min(Delta * Rate, .09) / StepSeconds();
    }
    /// Возвращает ближайшую цель по ходу движения для анимации челюстей.
    double Approach() const
    {
        if (Phase == EPhase::Moving || Phase == EPhase::Pause)
            for (int I = 1; I <= 3; ++I)
            {
                const auto P = Cells[0] + Direction * I;
                if (HasFruit(P) || HasPickup(P))
                    return 3 - I + Fraction;
            }
        return 0;
    }
    /// Доля захвата плода до прохождения центра клетки.
    double Catch() const
    {
        return HasFruit(Cells[0] + Direction) ? IntakeAt(Cells[0] + Direction) : 0.;
    }
    /// Ставит перпендикулярный поворот в очередь, запускает неподвижную змейку.
    void Turn(FIntPoint D);
    /// Продвигает время на Delta секунд, возвращает признак укуса.
    bool Advance(double Delta);
    /// Переводит клетку в сантиметры мира Unreal.
    static FVector Point(FIntPoint P)
    {
        return FVector(-P.Y * Pitch, P.X * Pitch, 0);
    }
    /// Возвращает ось тела в координатах маршрута без сдвига текущего шага.
    FVector Centerline(double Along) const;
    /// Сужение тела к кончику хвоста для модели и проверки контакта.
    static double Taper(double Tail, double S)
    {
        return FMath::Min(1., pow(FMath::Max(0., Tail - S) / FMath::Min(4., Tail * .68), .67));
    }
    /// Сглаживает путь по дробному номеру звена для обеих моделей.
    FVector Path(double S) const;
    /// Интерполирует звено на текущем отрезке маршрута.
    FVector Link(int Index) const;

private:
    static constexpr int AccelerationsPerClock = 12;
    static constexpr int ClockSlowdown = 2;
    // Последняя ступень укорочена из-за ограничения длительности шага.
    static constexpr int MaxSpeedLevel = 58;
    int SpeedDiscount = 0, Accelerations = 0;
    int SpeedLevel() const
    {
        return FMath::Min(Score - SpeedDiscount, MaxSpeedLevel);
    }
    void OfferClock();
    // Один запас времени на клетку, независимо от скорости и числа команд.
    static constexpr double ManeuverSeconds = .5;
    double BrakingTime = 0;
    bool Brake(double Delta);
    double ExtraDelay = 0;
    void UpdateFruit(double Delta);
    bool PlaceTimedFruit(bool Secondary);
    void ResetExtra();
    TMap<FIntPoint, FIntPoint> ReachableCells() const;
    double BombDelay = -1;
    void UpdatePickups(double Delta);
    bool PlacePickup(FPickup &Item, bool Hazard);
    bool Blocked(FIntPoint Next) const;
    bool StopAtContact();
};
