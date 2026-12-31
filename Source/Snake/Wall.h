// Состояние одной временной стены. Симуляция партии и визуализация используют общие фазы движения.
#pragma once
#include "CoreMinimal.h"
struct FSnakeMatch;

/// Занимает клетки от начала подъёма до возвращения камня в землю.
struct FSnakeWall
{
    static constexpr double Warning = .55, Rise = .85, Sink = 1.05;
    TArray<FIntPoint> Cells;
    double Age = 0, LowerAt = 0, Delay = 0;
    bool Enabled = false;
    /// Включает редкие появления после начальной отсрочки для новой партии.
    void Enable();
    /// Обновляет таймеры только во время движения. При нехватке места откладывает попытку.
    void Advance(const FSnakeMatch &Game, double Delta);
    /// Доля подъёма отдельной плиты с небольшим сдвигом относительно соседних.
    double Height(int Index) const;
    /// Восстанавливает высоту в момент отрыва камня для расчёта независимой траектории.
    double HeightAt(int Index, double Time) const;
    /// Проверяет столкновение в клетке после фазы предупреждения.
    bool Blocks(FIntPoint Cell) const
    {
        const int Index = Cells.IndexOfByKey(Cell);
        return Index != INDEX_NONE && Age >= Warning && (Age < LowerAt || Height(Index) > .075);
    }
};
