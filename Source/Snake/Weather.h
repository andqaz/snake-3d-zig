// Локальная модель осадков. Связывает состояние камня, освещение, туман и капли сцены.
#pragma once
#include "CoreMinimal.h"
class UProceduralMeshComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class ACameraActor;
struct FSnakeMatch;
/// Состояние погоды хранится отдельно от игровых правил.
struct FSnakeWeather
{
    enum Mode
    {
        Dry,
        Rain,
        Mist,
        Showers,
        Automatic
    };
    /// Выбирает режим. Повторное применение настроек сохраняет ход автоматического цикла.
    void Select(int Choice);
    /// Для нового раунда в автоматическом режиме выбирает другую погоду и перезапускает таймер.
    bool BeginRound();
    /// Продвигает цикл на заданное число секунд, возвращает признак смены погоды.
    bool Advance(double Seconds);
    /// Текущая погода для значка меню и звуков окружения.
    Mode Current() const
    {
        return Setting;
    }
    float Wetness = 0, RainAmount = 0, Haze = 0;
    /// Создаёт светлое облачное небо для отражений в сцене.
    void Setup(ACameraActor *Camera);
    /// Привязывает параметры осадков к материалу нового поля.
    void Ground(UProceduralMeshComponent *Stone, bool Sandy);
    /// Передаёт материалу поля положение и размер плода. Нулевой радиус убирает тень.
    void FruitContact(FVector Base, double Radius, FVector SunDirection, bool Secondary);
    /// Обновляет воду, частицы и видимость в сантиметрах сцены.
    void Frame(double Dt, double Time, const FSnakeMatch &Match, FVector Offset);
    /// Окрашивает облака для отражений и согласует с ними рассеяние тумана.
    void SkyColor(FLinearColor Color);
    /// Возвращает наличие осадков в выбранном режиме.
    bool Raining() const
    {
        return Setting == Rain || Setting == Showers;
    }

private:
    Mode Setting = Dry;
    bool Cycling = false;
    double CycleSeconds = 0, RoundBlend = 0;
    UMaterialInstanceDynamic *Wet = nullptr, *SkyMaterial = nullptr;
    UProceduralMeshComponent *Drops = nullptr, *Sky = nullptr;
    UExponentialHeightFogComponent *Fog = nullptr;
    bool Visible = false;
};
