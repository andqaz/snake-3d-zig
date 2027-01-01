// Формирование динамических сеток живой змеи и плода для компонентов сцены.
#pragma once
#include "Match.h"
#include "Burrow.h"
#include "Biomes.h"
#include "Surface.h"
namespace SnakeArt
{
/// Добавляет активные предметы и искры фитиля в буферы сцены.
void Pickups(const FSnakeMatch &G, int World, FSurface &Details, FSurface &Light);
/// Заменяет тело разлетающимися фантиками при проглатывании бомбы.
void Wrappers(const FSnakeMatch &G, FSurface &M, FSurface &Glow);
/// Добавляет поднимающиеся плиты и осыпь в координатах выбранного мира.
void RockWall(FSurface &M, FSurface &Dust, const FSnakeWall &Wall, int Biome, FRotator Camera);
/// Формирует степное поле и передаёт растительность в ветровой материал.
void Steppe(FSurface &Ground, FSurface &Grass);
/// Строит рельеф песчаного мира.
void Desert(FSurface &M);
/// Строит невысокие валы вытесненного песка по обе стороны движущегося тела.
void SandWake(FSurface &M, const FSnakeMatch &Game, FVector Offset, double Time);
/// Переносит песок по ветру с учётом влажности и укуса.
void Spindrift(FSurface &Dust, double T, float Damp, const FSnakeMatch &Game, FVector Offset, FRotator Camera);
/// Деформирует жвалы вокруг оси пасти и добавляет внутренние ряды зубов.
void Maw(FSurface &Skin, FSurface &Teeth, FVector Center, FVector Axis, FVector Side, double Open);
/// Формирует непрерывную спину червя и раскрывающуюся пасть.
void Worm(const FSnakeMatch &G, double Time, const Burrow::FPose &Pose, FSurface &Skin, FSurface &Details);
/// Общая дискретизация по окружности обеспечивает непрерывность шеи.
inline constexpr int SerpentSides = 80;
/// Общие координаты головы и плода на фазах замаха, броска и глотка.
struct FFeedPose
{
    FVector Center, Back;
    double Jaw, Intake, Throat;
};
/// Вычисляет позу из прогресса шага и времени после укуса без изменения симуляции.
FFeedPose Feeding(int Biome, const FSnakeMatch &Game, double Time);
/// Добавляет голову в локальной системе шеи с раскрытием челюсти и движением языка от нуля до единицы.
void SerpentHead(int Biome, const FFeedPose &Pose, double Tongue, FSurface &Skin, FSurface &Details);
/// Подбирает форму и окраску змеи по миру.
void Reptile(int Biome, const FSnakeMatch &Game, double Time, const FFeedPose &Pose, FSurface &Skin,
             FSurface &Details);
/// Строит плод с черенком в локальных координатах компонента.
void Fruit(int Kind, int Biome, FSurface &Details);
/// Обновляет летающих насекомых и падающие частицы конкретного мира.
void Wildlife(int Biome, double Time, FSurface &Wings, FSurface &Lights);
/// Строит каменное поле и растительность выбранного биома.
void Landscape(int Biome, FSurface &Stone, FSurface &Green);
} // namespace SnakeArt
