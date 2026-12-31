/**
 * Часы локации и источники света для FHabitat.
 * Режим и длительность задаёт профиль, а облачность поступает из FSnakeWeather.
 */
#pragma once
#include "CoreMinimal.h"
class UDirectionalLightComponent;
struct FSnakeWeather;

/// Управляет солнечным, лунным и рассеянным светом всех пяти локаций.
struct FDaylight
{
    inline static constexpr int Minutes[] = {5, 10, 20, 30, 60};
    enum Phase
    {
        Morning,
        Noon,
        Evening,
        Night
    };
    UDirectionalLightComponent *Sun = nullptr, *Moon = nullptr, *Fill = nullptr;
    /// Устанавливает начальную фазу и период без сброса часов при смене графики.
    void Configure(int Start, bool Cycle, int Rate);
    /// Обновляет часы за Delta секунд и возвращает направление основного света для тени плода.
    FVector Update(double Delta, int World, FSnakeWeather &Weather);
    /// Возвращает текущее солнечное время в часах от полуночи.
    double Hour() const
    {
        return Hours;
    }

private:
    int Preset = Noon;
    double Hours = 12;
    double Speed = 0;
};
