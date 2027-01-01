// Состояние фруктовых брызг одной партии. Habitat передаёт сюда движение и погоду,
// полёт рисуется в глянцевой секции, а следы смешиваются с материалом поля.
#pragma once
#include "CoreMinimal.h"
struct FSnakeMatch;
struct FSnakeWeather;
struct FSurface;
class UMaterialInstanceDynamic;
class UTexture2D;

struct FJuice
{
    /// Запускает выброс из текущего плода до смены его вида при начислении очка.
    void Splash(const FSnakeMatch &Match, int Biome, int FruitKind);
    /// Продвигает полёт и высыхание за игровые секунды, добавляет видимые капли в сетку.
    void Frame(const FSnakeMatch &Match, const FSnakeWeather &Weather, int Biome, double Dt, FSurface &Gloss);
    /// Убирает следы при смене мира и перед новой партией.
    void Reset();
    /// Привязывает карту к новому динамическому материалу, которым владеет поле.
    void Bind(UMaterialInstanceDynamic *Ground);

private:
    static constexpr double Gravity = 980.;
    struct FDrop
    {
        FVector Origin, Velocity;
        FColor Tint;
        double Radius, Flight, Age = 0;
        /// Добавляет каплю и сужающийся шлейф в глянцевую секцию.
        void Draw(FSurface &Gloss) const;
    };
    struct FSpot
    {
        FVector2D Center, Axis;
        FLinearColor Color;
        double Radius, Age = 0, Wash = 0, Drag = 0;
    };
    static constexpr double Lifetime = 25.;
    TArray<FDrop> Drops;
    TArray<FSpot> Spots;
    UMaterialInstanceDynamic *Material = nullptr;
    UTexture2D *Map = nullptr;
    double UpdateTime = 0;
    void Deposit(const FDrop &Drop);
    void Paint(int Biome);
    void Spread(const FSnakeMatch &Match, const FSnakeWeather &Weather, int Biome, double Dt);
};
