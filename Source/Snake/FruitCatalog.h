// Сопоставляет семь позиций игрового цикла с плодами каждого биома и их генераторами сетки.
#pragma once
#include "Biomes.h"
#include "Surface.h"
namespace Fruits
{
/// Виды плодов для отрисовки в меню и на поле. Первые пять индексов соответствуют палитре Pome.
enum class Kind
{
    Apple,
    Pear,
    Strawberry,
    Orange,
    Plum,
    Grapes,
    Cherry,
    Raspberry,
    Blackberry,
    PricklyPear,
    Pitaya,
    Pomegranate,
    Fig,
    Apricot,
    Barrel,
    Cloudberry,
    Bilberry,
    Lingonberry,
    Cranberry,
    Rowan,
    Buckthorn,
    Crowberry,
    Dates,
    Melon,
    Jujube,
    Watermelon,
    GoldenDates,
    Kiwano,
    Sievers,
    Hawthorn,
    Barberry,
    MeyerCurrant,
    WildApricot,
    WildRowan,
    Nedzvetsky
};
inline constexpr int Count = 7;
inline constexpr Kind Catalog[Biomes::Count][Count] = {
    {Kind::Strawberry, Kind::Apple, Kind::Blackberry, Kind::Pear, Kind::Cherry, Kind::Raspberry, Kind::Plum},
    {Kind::PricklyPear, Kind::Pomegranate, Kind::Pitaya, Kind::Fig, Kind::Grapes, Kind::Apricot, Kind::Barrel},
    {Kind::Cloudberry, Kind::Bilberry, Kind::Lingonberry, Kind::Buckthorn, Kind::Cranberry, Kind::Crowberry,
     Kind::Rowan},
    {Kind::Dates, Kind::Watermelon, Kind::Orange, Kind::Melon, Kind::Jujube, Kind::GoldenDates, Kind::Kiwano},
    {Kind::Sievers, Kind::Barberry, Kind::WildApricot, Kind::MeyerCurrant, Kind::Hawthorn, Kind::Nedzvetsky,
     Kind::WildRowan}};
/// Собирает плоды предгорий Жетысу в локальной системе координат.
void SteppeFruit(FSurface &M, Kind Species);
/// Добавляет выгнутый лист с жилкой к черенку в локальных координатах плода.
void Leaf(FSurface &M, FVector P, double Angle, double Length, double Breadth = .29, double Lift = .32);
/// Соединяет точки изогнутой плодоножкой с радиусом у основания в сантиметрах.
void Twig(FSurface &M, FVector A, FVector B, double Radius = .68);
/// Формирует звёздчатую чашечку по направлению наружной нормали.
void Calyx(FSurface &M, FVector Tip, FVector Out, double Radius, FColor Tone);
/// Передаёт в материал локальные координаты поверхности и шероховатость конкретного вида.
void Upload(const FSurface &M, UProceduralMeshComponent *Target, Kind Species, bool Sandy);
/// Формирует кисти ягод и сборные плоды из отдельных костянок.
void Berries(FSurface &M, Kind K);
/// Создаёт плоды засушливых областей с кожурой, чашечками и колючками.
void DryFruit(FSurface &M, Kind K);
} // namespace Fruits
