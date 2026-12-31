// Общие детали плодов. Строит черенки, листья и остатки цветка для генераторов каталога.
// Передаёт локальные координаты и параметры отражения в материал M_Fruit при смене модели.
#include "FruitCatalog.h"
namespace Fruits
{
void Twig(FSurface &M, FVector A, FVector B, double Radius)
{
    const FVector D = B - A;
    if (D.IsNearlyZero())
        return;
    const FVector Bend = FVector(-D.Y, D.X, 0).GetSafeNormal() * D.Size() * .045 + FVector(Radius * .65, 0, 0);
    for (int J = 0; J <= 8; J++)
    {
        const double T = J / 8.;
        const FVector P = A + D * T + Bend * sin(T * UE_DOUBLE_PI);
        const FVector Along = (D + Bend * (UE_DOUBLE_PI * cos(T * UE_DOUBLE_PI))).GetSafeNormal();
        const FVector Side = (Along ^ FVector::RightVector).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
        const FVector Across = Along ^ Side;
        const int Base = M.Points.Num();
        for (int I = 0; I <= 10; I++)
        {
            double V = I * UE_DOUBLE_PI * .2;
            const FVector N = Side * cos(V) + Across * sin(V);
            FColor C = I % 5 == 1 ? FColor(118, 102, 45) : FColor(83, 74, 31);
            M.Vertex(P + N * Radius * (1. - .22 * T + .28 * pow(1. - T, 6)), N, {T, I * .1}, C, Along);
        }
        if (J)
            M.Strip(Base - 11, 11);
    }
    M.Oval(B, FVector(.79 * Radius), {109, 84, 37}, 8);
}

void Leaf(FSurface &M, FVector P, double Angle, double L, double Breadth, double Lift)
{
    const FVector Axis(cos(Angle), sin(Angle), 0), Side(-sin(Angle), cos(Angle), 0);
    const double Tilt = .42 * sin(2.7 * Angle + .43);
    constexpr int Columns = 13;
    for (int J = 0; J <= 28; J++)
    {
        const double T = J / 28., Arch = sin(T * UE_DOUBLE_PI);
        const double Width = L * Breadth * pow(FMath::Max(0., Arch), .85) * (1.14 - .35 * T);
        const int Base = M.Points.Num();
        for (int K = -6; K <= 6; K++)
        {
            const double U = -K / 6., V = abs(U), Tooth = abs(K) == 6 && (J % 2) ? .945 : 1.;
            const double Rib = pow(FMath::Max(0., cos(UE_DOUBLE_PI * 2 * (6 * T - 1.06 * V))), 6.);
            const double Fold = .19 * V + .045 * Rib + .045 * V * sin(T * 13 + U);
            const FVector Q = P + Axis * (L * T) + Side * (U * Width * Tooth) +
                              FVector::UpVector * (L * (T * Lift + .125 * Arch) + Width * (U * Tilt + Fold));
            const FVector Normal =
                (FVector::UpVector - Axis * (Lift + .39 * cos(UE_DOUBLE_PI * T)) - Side * (Tilt + .41 * U))
                    .GetSafeNormal();
            const double Vein = K == 0 ? .76 : .22 * Rib;
            auto C = FMath::Lerp(FLinearColor(.022f, .115f, .009f), FLinearColor(.27f, .48f, .046f), Vein);
            C *= .65 + .48 * T + .19 * V;
            M.Vertex(Q, Normal, {T, U}, C.ToFColor(true), Axis);
        }
        if (J)
            M.Strip(Base - Columns, Columns);
    }
}

void Calyx(FSurface &M, FVector Tip, FVector Out, double Radius, FColor Tone)
{
    FVector Side, Across;
    Out.FindBestAxisVectors(Side, Across);
    // Пять складок образуют чашу с тёмным дном и отогнутой кромкой.
    constexpr int Sides = 31;
    for (int J = 0; J <= 4; J++)
    {
        const int Start = M.Points.Num();
        for (int I = 0; I < Sides; I++)
        {
            const double A = I * UE_DOUBLE_PI / 15.;
            const FVector Dir = Side * cos(A) + Across * sin(A);
            const double Ridge = pow(.5 + .5 * cos(5 * A), 2.);
            const double R = J == 0   ? 0.
                             : J == 1 ? .29
                             : J == 2 ? .48
                             : J == 3 ? .63 + .29 * Ridge
                                      : .78 + .18 * Ridge;
            const double H = J == 0 ? .035 : J == 1 ? .064 : J == 2 ? .30 : J == 3 ? .21 + .25 * Ridge : -.21;
            const FVector N = (Out + Dir * (J < 3 ? -.66 : .75)).GetSafeNormal();
            auto Dye = FLinearColor::FromSRGBColor(Tone) * (J < 2 ? .3 : 1. + .44 * Ridge);
            if (Tone.B > Tone.R && J >= 2)
                Dye = FMath::Lerp(Dye, FLinearColor(.071f, .13f, .31f), .53);
            M.Vertex(Tip + Radius * (Dir * R + Out * H), N, {R, H}, Dye.ToFColor(true), Side);
        }
        if (J)
            M.Strip(Start - Sides, Sides);
    }
}

namespace
{
double Roughness(Kind K)
{
    switch (K)
    {
    case Kind::Apricot:
    case Kind::WildApricot:
        return .64;
    case Kind::Plum:
    case Kind::Bilberry:
    case Kind::Grapes:
    case Kind::Fig:
        return .46;
    case Kind::Cherry:
    case Kind::Cranberry:
    case Kind::MeyerCurrant:
    case Kind::Blackberry:
        return .235;
    case Kind::PricklyPear:
    case Kind::Barrel:
    case Kind::Melon:
    case Kind::Orange:
    case Kind::Raspberry:
        return .49;
    default:
        return .335;
    }
}
} // namespace
void Upload(const FSurface &M, UProceduralMeshComponent *Target, Kind Species, bool Sandy)
{
    const double Finish = Roughness(Species);
    TArray<FVector2D> XY, ZFinish;
    XY.Reserve(M.Points.Num());
    ZFinish.Reserve(M.Points.Num());
    for (int I = 0; I < M.Points.Num(); I++)
    {
        const auto &P = M.Points[I];
        const double Sand = Sandy ? FMath::Clamp(.49 - .014 * P.Z - .12 * M.Normals[I].Y, 0., .55) : 0.;
        XY.Emplace(P.X, P.Y);
        ZFinish.Emplace(P.Z, FMath::Lerp(Finish, .86, Sand));
    }
    Target->CreateMeshSection(0, M.Points, M.Indices, M.Normals, M.UV, XY, ZFinish, {}, M.Colors, M.Tangents,
                              false);
}
} // namespace Fruits
