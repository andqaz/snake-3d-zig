// Выброс сока при смыкании челюстей. Движение в сантиметрах мира Unreal,
// точное место падения не зависит от частоты кадров и передаётся в JuiceField.
#include "Juice.h"
#include "FruitCatalog.h"
#include "Match.h"
#include "Weather.h"

namespace
{
// Цвет мякоти и сока в порядке Fruits::Kind, включая красную мякоть арбуза.
const FColor JuiceColors[] = {
    {245, 99, 36},  {221, 220, 81}, {242, 18, 46},  {255, 123, 9},  {142, 28, 92},  {130, 34, 128}, {188, 6, 43},
    {241, 16, 79},  {105, 14, 97},  {235, 35, 105}, {243, 61, 151}, {193, 4, 34},   {202, 54, 79},  {255, 139, 23},
    {184, 219, 77}, {255, 157, 16}, {94, 34, 157},  {217, 16, 40},  {173, 10, 45},  {245, 62, 19},  {244, 147, 40},
    {80, 22, 125},  {171, 77, 23},  {253, 213, 80}, {191, 71, 32},  {252, 38, 56},  {236, 162, 45}, {137, 206, 44},
    {255, 145, 44}, {191, 31, 28},  {207, 12, 36},  {108, 23, 96},  {255, 134, 20}, {240, 74, 12},  {213, 21, 82}};
static_assert(UE_ARRAY_COUNT(JuiceColors) == int(Fruits::Kind::Nedzvetsky) + 1);
} // namespace

void FJuice::Splash(const FSnakeMatch &Match, int Biome, int FruitKind)
{
    const auto Kind = Fruits::Catalog[Biome][FruitKind];
    const auto Target = Match.Cells[0] + Match.Direction;
    const FVector P = FSnakeMatch::Point(Target);
    const FVector Forward = FSnakeMatch::Point(Match.Direction).GetSafeNormal();
    const FVector Side(-Forward.Y, Forward.X, 0);
    const bool Sand = Biome == Biomes::Dunes;
    FRandomStream Rand(313 * int(Kind) + Match.Score * 37 + Target.X + Target.Y * 17);
    for (int I = 0; I < 46; ++I)
    {
        const bool Jet = I < 10;
        const double Angle =
            Jet ? -.98 + .48 * (I / 2) + Rand.FRandRange(-.16, .16) : Rand.FRandRange(-1.42, 1.52);
        const FVector Out = Forward * sin(Angle) + Side * ((I % 2 ? 1 : -1) * cos(Angle));
        const double Radius = Jet ? Rand.FRandRange(2.9, 4.32) : Rand.FRandRange(.82, 2.14);
        const double Speed = (Jet ? Rand.FRandRange(109, 164) : Rand.FRandRange(51, 195)) * (Sand ? 1.17 : 1.);
        const double Up = Jet ? Rand.FRandRange(108, 192) : Rand.FRandRange(20, 188);
        const FVector Origin = P + Out * Rand.FRandRange(3, 10) + FVector::UpVector * (Sand ? 32 : 19);
        const double Flight = (Up + sqrt(Up * Up + 2 * Gravity * Origin.Z)) / Gravity;
        const auto Color = FLinearColor::FromSRGBColor(JuiceColors[int(Kind)]) * Rand.FRandRange(.94, 1.52);
        Drops.Add({Origin, Out * Speed + FVector::UpVector * Up, Color.ToFColor(true), Radius, Flight});
    }
}

void FJuice::Deposit(const FDrop &D)
{
    const FVector2D Impact(D.Origin + D.Velocity * D.Flight);
    if (Impact.GetAbsMax() >= FSnakeMatch::Pitch * (FSnakeMatch::Radius + .5))
        return;
    const FVector2D Axis = FVector2D(D.Velocity).GetSafeNormal();
    const auto Color = FLinearColor::FromSRGBColor(D.Tint);
    const double Age = D.Age - D.Flight;
    Spots.Add({Impact, Axis, Color, D.Radius * 1.55, Age});
    // На переднем крае крупных капель при ударе отрывается мелкий веер сока.
    if (D.Radius > 2.45)
    {
        const FVector2D Side(-Axis.Y, Axis.X);
        for (double Sign : {-1., 1.})
        {
            const double Up = 65 + Sign * 17;
            const FVector2D Out = Axis * 62 + Side * (Sign * 47);
            // При ударе часть жидкости отскакивает. Новая капля меньше порога повторного отскока.
            Drops.Add({FVector(Impact, 0), FVector(Out, Up), D.Tint, D.Radius * .42, 2 * Up / Gravity, Age});
        }
    }
}

void FJuice::Frame(const FSnakeMatch &Match, const FSnakeWeather &Weather, int Biome, double Dt, FSurface &Gloss)
{
    if (Drops.IsEmpty() && Spots.IsEmpty())
        return;
    UpdateTime += Dt;
    for (auto &Spot : Spots)
        Spot.Age += Dt;
    const int Expired = Spots.RemoveAll([](const FSpot &Spot) { return Spot.Age >= Lifetime; });
    for (int I = Drops.Num() - 1; I >= 0; --I)
    {
        auto &Drop = Drops[I];
        const double T = Drop.Age += Dt;
        if (T >= Drop.Flight)
        {
            // Deposit может перевыделить массив при добавлении вторичных брызг.
            const FDrop Landed = Drop;
            Drops.RemoveAtSwap(I);
            Deposit(Landed);
            continue;
        }
        Drop.Draw(Gloss);
    }
    if (Expired || (UpdateTime >= 1. / 20 && !Spots.IsEmpty()))
    {
        Spread(Match, Weather, Biome, UpdateTime);
        Paint(Biome);
        UpdateTime = 0;
    }
}
