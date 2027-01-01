// Владение компонентами сцены и эффектами через зарегистрировавшего их актора.
#pragma once
#include "Models.h"
#include "Juice.h"
#include "Weather.h"
#include "Daylight.h"
class ACameraActor;
/// Визуальная сцена, не изменяющая правила партии.
struct FHabitat
{
    ACameraActor *View = nullptr;
    FDaylight Lighting;
    UProceduralMeshComponent *Stone = nullptr, *Plants = nullptr, *Body = nullptr, *Eyes = nullptr,
                             *Barrier = nullptr, *Wake = nullptr, *Dust = nullptr, *Produce = nullptr,
                             *ExtraProduce = nullptr, *Glow = nullptr;
    FSnakeWeather Climate;
    FJuice Juice;
    int Biome = 0;
    double Time = 0;
    // Только браузер на телефоне. Настольные окна сохраняют обычную проекцию.
    bool Phone = false;
    bool Showcase = true, Motion = true;
    static constexpr int Cinematic = 3;
    int Angle = 1, FruitKind = 0, ExtraKind = 0;
    UMaterialInstanceDynamic *WindMaterial = nullptr;
    bool MenuWake = false;
    int LoadedFruit = INDEX_NONE, LoadedExtra = INDEX_NONE;

private:
    void UploadPlants(FSurface &Leaves);
    FVector FrameView(const FSnakeMatch &Match, double Aspect);

public:
    /// Устанавливает камеру и физический пол в мире игрока.
    void Setup(APlayerController *Player);
    /// Перестраивает окружение и солнечный свет для выбранного мира.
    void Change(int Index);
    /// Обновляет позу, эффекты и кадрирование под текущее окно.
    void Frame(const FSnakeMatch &Match, double Delta, double Aspect);
};
