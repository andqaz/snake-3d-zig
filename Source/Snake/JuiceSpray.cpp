// Форма летящей жидкости для глянцевой секции Habitat. Толстая головка
// тянет струйку по баллистической дуге, при падении шейка стягивается в каплю.
#include "Juice.h"
#include "Surface.h"

void FJuice::FDrop::Draw(FSurface &Gloss) const
{
    const FVector VelocityNow = Velocity - FVector::UpVector * (Gravity * Age);
    const FVector Tip = Origin + (Velocity + VelocityNow) * (.5 * Age);
    const double Phase = Age / Flight;
    const double Stretch = 1. + VelocityNow.Size() * .0019;
    const double Width = Radius / sqrt(Stretch);
    const bool Jet = Radius > 2.45;
    const auto Base = FLinearColor::FromSRGBColor(Tint);
    const auto Light = FMath::Lerp(Base, FLinearColor(1, .94, .81), .64f).ToFColor(true);
    const int Begin = Gloss.Points.Num();
    Gloss.Oval(Tip, {Radius * Stretch, Width, Width}, Tint, Jet ? 12 : 6, VelocityNow.Rotation());
    if (!Jet)
        return;
    // Светлый рефлекс и более плотный нижний край читаются и в тени пасти.
    const FVector Shine = FVector(-.32, -.42, .85).GetSafeNormal();
    for (int I = Begin; I < Gloss.Points.Num(); ++I)
    {
        const double Facing = FVector::DotProduct(Gloss.Normals[I], Shine);
        const float Highlight = float(FMath::SmoothStep(.84, .99, Facing));
        const auto Hue = Base * float(.83 + .33 * Facing);
        Gloss.Colors[I] = FMath::Lerp(Hue, FLinearColor::FromSRGBColor(Light), Highlight).ToFColor(false);
    }
    const double Flow = 1. - FMath::SmoothStep(.3, .82, Phase);
    if (Flow < .03)
        return;
    const double Duration = FMath::Min(Age, .124 * Flow);
    const FVector Across = FVector(-Velocity.Y, Velocity.X, 0).GetSafeNormal();
    constexpr int Sides = 8, Rows = 9;
    for (int Row = 0; Row <= Rows; ++Row)
    {
        const double T = double(Row) / Rows;
        const double Time = Age - Duration * (1. - T);
        const FVector V = Velocity - FVector::UpVector * (Gravity * Time);
        const FVector Center = Origin + (Velocity + V) * (.5 * Time);
        const FVector Axis = V.GetSafeNormal();
        const FVector Up = FVector::CrossProduct(Axis, Across);
        const double R = Width * Flow * sqrt(T) * (.64 + .17 * cos(9 * T + Age * 24));
        const int Start = Gloss.Points.Num();
        for (int I = 0; I <= Sides; ++I)
        {
            const double A = 2 * UE_DOUBLE_PI * I / Sides;
            const FVector N = Across * cos(A) + Up * sin(A);
            Gloss.Vertex(Center + N * R, N, {T, double(I) / Sides},
                         FVector::DotProduct(N, Shine) > .95 ? Light : Tint, Axis);
        }
        if (Row)
            Gloss.Strip(Start - Sides - 1, Sides + 1);
    }
}
