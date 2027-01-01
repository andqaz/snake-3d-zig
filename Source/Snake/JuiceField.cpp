// Накопление, перенос и смывание пигмента. Карта для Juice.hlsl общая для всего поля,
// обновляется только при наличии следов. Текстуру удерживает динамический материал.
#include "Juice.h"
#include "Biomes.h"
#include "Match.h"
#include "Weather.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr int JuiceResolution = 512;
constexpr double Extent = FSnakeMatch::Pitch * (2 * FSnakeMatch::Radius + 1);
constexpr double Density = JuiceResolution / Extent;

// Та же низкочастотная часть рельефа, что в Rain.hlsl. Точный край задаёт шейдер.
double Basin(FVector2D P, double Wet)
{
    const double X = P.X + 11 * sin(P.Y * .054), Y = P.Y + 11 * cos(P.X * .042);
    const double Depth =
        .43 + .17 * sin(X * .043 + Y * .016) + .19 * cos(Y * .052 - X * .012) + .1 * cos(X * .08 + Y * .04);
    return Wet * FMath::SmoothStep(.50, .64, Depth - (1 - Wet) * .49);
}
} // namespace

void FJuice::Reset()
{
    Drops.Reset();
    Spots.Reset();
    UpdateTime = 0;
    if (Material)
        Material->SetScalarParameterValue(TEXT("JuiceActive"), 0);
}

void FJuice::Bind(UMaterialInstanceDynamic *Ground)
{
    Reset();
    Material = Ground;
    if (Map)
        Material->SetTextureParameterValue(TEXT("JuiceMap"), Map);
}

void FJuice::Spread(const FSnakeMatch &Match, const FSnakeWeather &Weather, int Biome, double Dt)
{
    const bool Sand = Biome == Biomes::Dunes;
    for (auto &Spot : Spots)
    {
        if (Weather.RainAmount > 0 || Weather.Wetness > 0)
        {
            const double Pool = Basin(Spot.Center, Weather.Wetness);
            Spot.Wash += Dt * (.24 * Weather.RainAmount + Pool * (.25 + Weather.RainAmount));
            Spot.Center += FVector2D(.68, .43) * (Pool * Dt * 1.8);
        }
    }
    if (Match.Phase != FSnakeMatch::EPhase::Moving)
        return;
    // Контакт с брюхом вытягивает влажный сок. На песке вал червя засыпает пятно.
    for (int I = 1; I < Match.Cells.Num(); ++I)
    {
        const FVector2D A(Match.Link(I)), Segment = FVector2D(Match.Link(I - 1)) - A;
        const double Length = Segment.Size();
        if (Length < .01)
            continue;
        const FVector2D Dir = Segment / Length;
        for (auto &Spot : Spots)
        {
            if (Spot.Drag >= 1 || Spot.Age > 12)
                continue;
            const FVector2D Gap = Spot.Center - A;
            const double Along = FVector2D::DotProduct(Gap, Dir);
            if (Along < 0 || Along >= Length)
                continue;
            const double Distance = (Gap - Dir * Along).Size();
            const double Width = (Sand ? 22. : 10.) + Spot.Radius;
            if (Distance >= Width)
                continue;
            const double Contact =
                FMath::Min(1. - Spot.Drag, Dt * 3.8 * (1. - Distance / Width) * (1. - Spot.Age / 12));
            Spot.Drag += Contact;
            Spot.Center += (Sand ? (Gap - Dir * Along).GetSafeNormal() : Dir) * (Contact * 7);
            Spot.Axis = Dir;
        }
    }
}

void FJuice::Paint(int Biome)
{
    if (Spots.IsEmpty())
    {
        Material->SetScalarParameterValue(TEXT("JuiceActive"), 0);
        return;
    }
    if (!Map)
    {
        Map = UTexture2D::CreateTransient(JuiceResolution, JuiceResolution, PF_B8G8R8A8);
        if (!ensure(Map))
            return;
        Map->SRGB = true;
        Map->AddressX = Map->AddressY = TA_Clamp;
        Map->Filter = TF_Bilinear;
        Map->NeverStream = true;
        Map->UpdateResource();
        Material->SetTextureParameterValue(TEXT("JuiceMap"), Map);
    }
    auto *Pixels = new FColor[JuiceResolution * JuiceResolution];
    FMemory::Memzero(Pixels, JuiceResolution * JuiceResolution * sizeof(FColor));
    const bool Sand = Biome == Biomes::Dunes;
    for (const auto &S : Spots)
    {
        const double Soak = Sand                      ? .84 * (1 - exp(-S.Age * 1.85))
                            : Biome == Biomes::Steppe ? .49 * (1 - exp(-S.Age * .47))
                                                      : 0.;
        const double Fade = 1. - FMath::SmoothStep(.4, Lifetime, S.Age);
        const double Wash = 1. - exp(-S.Wash * .48);
        const double Strength = Fade * (1. - Soak) * (1. - S.Drag * (Sand ? .84 : .45)) / (1. + S.Wash * .46);
        if (Strength < .004)
            continue;
        const double SpreadFactor = .58 + .42 * FMath::SmoothStep(0., .16, S.Age);
        const double R = Density * S.Radius * SpreadFactor * (1. + Wash * 2.45 - Soak * .28);
        const double Long = R * (1.34 + S.Drag * 1.85 - .27 * Wash);
        const FVector2D C = S.Center * Density + FVector2D(JuiceResolution * .5, JuiceResolution * .5);
        // Вода расширяет полупрозрачную кайму, сухой песок темнеет от впитывания.
        const double Water = FMath::Min(1., S.Wash);
        const double Fringe = 1. + Water * 1.34;
        const double Bound = Long * Fringe + 1;
        const int Left = FMath::Max(0, int(C.X - Bound)),
                  Right = FMath::Min(JuiceResolution - 1, int(C.X + Bound));
        const int Top = FMath::Max(0, int(C.Y - Bound)),
                  Bottom = FMath::Min(JuiceResolution - 1, int(C.Y + Bound));
        const auto Pigment = S.Color.Desaturate(float(Wash * .54 + Soak * .26));
        const FColor Tint = (Pigment * float(.65 - Soak * .42)).ToFColor(true);
        for (int Y = Top; Y <= Bottom; ++Y)
            for (int X = Left; X <= Right; ++X)
            {
                const FVector2D D = FVector2D(X + .5, Y + .5) - C;
                const double U = FVector2D::DotProduct(D, S.Axis) / Long;
                const double V = FVector2D::CrossProduct(D, S.Axis) / R;
                const double Grain = ((X * 13 + Y * 31 + X * Y * 7) & 15) * .017;
                const double Q = (U * U + V * V * FMath::Max(.5, 1. + .51 * U)) * (.88 + Grain);
                if (Q >= Fringe * Fringe)
                    continue;
                const double Core = 1. - FMath::SmoothStep(.42 - .4 * Wash, 1., Q);
                const double Halo = 1. - FMath::SmoothStep(0., Fringe * Fringe, Q);
                const double Alpha = Strength * FMath::Lerp(Core, Halo, .34 * Water);
                auto &Pixel = Pixels[Y * JuiceResolution + X];
                const double Prev = (1 - Alpha) * Pixel.A / 255.;
                if (Alpha + Prev < .002)
                    continue;
                auto Blend = [&](uint8 A, uint8 B) { return uint8((Alpha * A + Prev * B) / (Alpha + Prev) + .5); };
                Pixel = FColor(Blend(Tint.R, Pixel.R), Blend(Tint.G, Pixel.G), Blend(Tint.B, Pixel.B),
                               uint8((Alpha + Prev) * 255 + .5));
            }
    }
    // Рендер-поток освобождает отдельный снимок после завершения копирования.
    auto *Region = new FUpdateTextureRegion2D(0, 0, 0, 0, JuiceResolution, JuiceResolution);
    Map->UpdateTextureRegions(0, 1, Region, JuiceResolution * sizeof(FColor), sizeof(FColor),
                              reinterpret_cast<uint8 *>(Pixels),
                              [](uint8 *Data, const FUpdateTextureRegion2D *Area) {
                                  delete[] reinterpret_cast<FColor *>(Data);
                                  delete Area;
                              });
    Material->SetScalarParameterValue(TEXT("JuiceActive"), 1);
}
