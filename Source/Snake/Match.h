// Клеточная симуляция партии без зависимостей от окна и рендера.
#pragma once
#include "CoreMinimal.h"
#include "Wall.h"

/// Хранит маршрут от головы к хвосту и буфер двух поворотов.
struct FSnakeMatch
{
    static constexpr int Radius = 7;
    static constexpr int StartLength = 4;
    static constexpr int MaxScore = (Radius * 2 + 1) * (Radius * 2 + 1) - StartLength;
    /// Продолжительность шага при нормальной скорости в секундах.
    double StepSeconds() const
    {
        return FMath::Max(.14, .255 - Score * .002);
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
    /// Доля захвата плода до прохождения центра клетки.
    double Catch() const
    {
        return Cells[0] + Direction == Food && (Phase == EPhase::Moving || Phase == EPhase::Pause)
                   ? FMath::SmoothStep(.18, 1., Fraction)
                   : 0.;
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
    bool Blocked(FIntPoint Next) const;
    bool StopAtContact();
};
