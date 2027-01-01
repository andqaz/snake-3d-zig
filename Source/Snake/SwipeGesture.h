/**
 * Распознаёт повороты одного пальца в координатах игрового экрана.
 * HUD передаёт события касания, а допустимость направления проверяет матч.
 */
#pragma once
#include "CoreMinimal.h"

/// Отслеживает непрерывный жест до отпускания пальца или смены экрана.
struct FSwipeGesture
{
    /// Начинает жест в точке касания и задаёт порог по короткой стороне экрана.
    void Begin(FVector2D Point, int ShortSide)
    {
        Anchor = Point;
        Threshold = FMath::Max(12., ShortSide * .03);
        Last = FIntPoint::ZeroValue;
        Active = true;
    }

    /// Возвращает новое направление или нулевой вектор при дрожании и повторе.
    FIntPoint Move(FVector2D Point)
    {
        if (!Active)
            return FIntPoint::ZeroValue;
        const auto Delta = Point - Anchor;
        const double X = FMath::Abs(Delta.X), Y = FMath::Abs(Delta.Y);
        if (FMath::Max(X, Y) < Threshold)
            return FIntPoint::ZeroValue;
        // При диагональном движении ждём уверенного преобладания одной оси.
        if (FMath::Max(X, Y) < 1.15 * FMath::Min(X, Y))
            return FIntPoint::ZeroValue;
        const auto D = X > Y ? FIntPoint(Delta.X > 0 ? 1 : -1, 0) : FIntPoint(0, Delta.Y > 0 ? 1 : -1);
        Anchor = Point;
        if (Last == D)
            return FIntPoint::ZeroValue;
        Last = D;
        return D;
    }

    /// Завершает жест. Только короткое неподвижное касание считается нажатием паузы.
    bool End(FVector2D Point)
    {
        const bool Tap = Active && Last == FIntPoint::ZeroValue && (Point - Anchor).Size() < Threshold * .5;
        Active = false;
        return Tap;
    }

private:
    FVector2D Anchor = FVector2D::ZeroVector;
    FIntPoint Last = FIntPoint::ZeroValue;
    double Threshold = 0;
    bool Active = false;
};
