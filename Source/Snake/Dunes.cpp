// Ветровая рябь барханов и низкие полупрозрачные струи позёмки над песком.
#include "Models.h"
namespace SnakeArt
{
namespace
{
double Crest(double X, double Y)
{
    double Phase = .018 * Y + .008 * X + 1.35 * sin(.016 * X + .003 * Y) + .42 * sin(.029 * X);
    return pow(.5 + .5 * sin(Phase), 1.6) * (73 + 38 * cos(.009 * X)) + 35 * sin(.015 * X - .008 * Y);
}
double Sand(double X, double Y)
{
    double D = FMath::Max(abs(X), abs(Y)) - 375;
    double Ripples = sin(.34 * Y + 1.67 * sin(.061 * X) + .05 * X) + .45 * cos(.13 * X + .26 * Y);
    double Edge = FMath::SmoothStep(3., 167., D);
    return .085 * Ripples + Edge * FMath::Max(-6., Crest(X, Y)) - 3 * exp(-D * D * .028);
}
double Grid(double V)
{
    return exp(-FMath::Square((V - 25 - 50 * round((V - 25) / 50)) / 1.35));
}
constexpr double SandStep = 2.5, EdgeStretch = .155;
constexpr int FieldEdge = 151;
double SandAxis(int I)
{
    return I * SandStep + FMath::Sign(I) * EdgeStretch * FMath::Square(FMath::Max(0, abs(I) - FieldEdge));
}
// В основании вала рельеф, оттенок, нормаль и координаты текстуры совпадают с полем.
int SandVertex(FSurface &M, double X, double Y, double Lift = 0, FVector Slope = FVector::ZeroVector)
{
    double D = FMath::Max(abs(X), abs(Y)) - 375;
    double Groove = (Grid(X) + Grid(Y)) * (1 - FMath::SmoothStep(0., 3., D));
    double Z = Sand(X, Y) - Groove * .21;
    FVector Normal(Sand(X - 1, Y) - Sand(X + 1, Y), Sand(X, Y - 1) - Sand(X, Y + 1), 2);
    float Shade = float(1 - .089 * Groove - .27 * exp(-.06 * D * D) + .127 * sin(.02 * Y - .047 * X) +
                        .105 * cos(.051 * Y + .014 * X) + .056 * sin(.102 * Y + .072 * X));
    FColor Pigment = (FLinearColor(.54f, .193f, .048f) * Shade).ToFColor(true);
    const double Blend = FMath::SmoothStep(.5, 4., Lift);
    if (Blend > 0)
    {
        Normal += Slope * (2 * Blend);
        Pigment = FMath::Lerp(FLinearColor::FromSRGBColor(Pigment),
                              FLinearColor::FromSRGBColor(FColor(195, 123, 61)), float(Blend))
                      .ToFColor(true);
    }
    return M.Vertex({X, Y, Z + Lift}, Normal.GetSafeNormal(),
                    {X / 111, (Y + 9 * sin(.027 * X + .011 * Y) + 6 * cos(.026 * Y)) / 111}, Pigment);
}
} // namespace
void Desert(FSurface &M)
{
    constexpr int N = 246, W = 2 * N + 1;
    for (int J = -N; J <= N; J++)
    {
        double Y = SandAxis(J);
        int Base = M.Points.Num();
        for (int I = -N; I <= N; I++)
        {
            SandVertex(M, SandAxis(I), Y);
        }
        if (J > -N)
            M.Strip(Base - W, W);
    }
}
void SandWake(FSurface &M, const FSnakeMatch &Game, FVector Offset, double Time)
{
    const double End = Game.Cells.Num() - 1;
    // Единая сетка исключает самопересечения на внутреннем радиусе поворота.
    constexpr int Half = 178, W = 2 * Half + 1;
    TArray<float> Heights;
    Heights.SetNumZeroed(W * W);
    auto Nearest = [](double V) {
        const double D = FMath::Max(0., abs(V) - SandStep * FieldEdge);
        const double Index = D > 0
                                 ? FieldEdge + 2 * D / (SandStep + sqrt(SandStep * SandStep + 4 * EdgeStretch * D))
                                 : abs(V) / SandStep;
        return FMath::RoundToInt(FMath::Sign(V) * Index) + Half;
    };
    for (int Sign : {-1, 1})
    {
        for (int K = 0; K <= End * 10; K++)
        {
            double S = K * .1;
            FVector P = Burrow::Spine(Game, S) + Offset;
            FVector Back =
                (Burrow::Spine(Game, FMath::Min(End, S + .02)) - Burrow::Spine(Game, FMath::Max(0., S - .02)))
                    .GetSafeNormal();
            FVector Side = FVector::UpVector ^ Back;
            const double Moving =
                FMath::SmoothStep(0., .22, Game.Elapsed) * (1 - FMath::SmoothStep(0., .36, Game.DefeatAge));
            double Surge = .5 + .5 * sin(S * 4.2 - Time * 6.7 + Sign * .36);
            double Width = Burrow::Radius(S, End);
            double Strength = FMath::SmoothStep(.0, .45, S) * FMath::SmoothStep(0., 2.8, End - S);
            double Peak = (4.2 + Moving * (4.2 + 5.3 * Surge) + 1.6 * cos(S * 3 + Sign)) * Strength;
            // На внутренней стороне резкого поворота встречные валы осыпаются.
            const FVector Bend = Burrow::Spine(Game, FMath::Max(0., S - .45)) +
                                 Burrow::Spine(Game, FMath::Min(End, S + .45)) - 2 * (P - Offset);
            Peak *= 1 - FMath::SmoothStep(2., 10., Sign * FVector::DotProduct(Bend, Side));
            if (Peak <= 0)
                continue;
            const FVector Center = P + Side * (Sign * (Width + Moving * (2 + 6 * Surge) + 1.5 * sin(S * 3.4)));
            const double Radius = 18 + Moving * 12;
            const int MaxX = FMath::Min(W - 2, Nearest(Center.X + Radius));
            const int MaxY = FMath::Min(W - 2, Nearest(Center.Y + Radius));
            for (int J = FMath::Max(1, Nearest(Center.Y - Radius)); J <= MaxY; ++J)
            {
                double Dy = SandAxis(J - Half) - Center.Y;
                for (int I = FMath::Max(1, Nearest(Center.X - Radius)); I <= MaxX; ++I)
                {
                    double Dx = SandAxis(I - Half) - Center.X;
                    double Weight = 1 - (Dx * Dx + Dy * Dy) / (Radius * Radius);
                    float &Height = Heights[J * W + I];
                    Height = FMath::Max(Height, float(Peak * Weight * Weight * Weight));
                }
            }
        }
    }
    TArray<int32> Vertices;
    Vertices.Init(INDEX_NONE, W * W);
    auto Vertex = [&](int Index) {
        int32 &Id = Vertices[Index];
        if (Id == INDEX_NONE)
        {
            const int I = Index % W - Half, J = Index / W - Half;
            const double X = SandAxis(I), Y = SandAxis(J);
            const double Noise = sin(X * .51 + Y * .37) * cos(Y * .6);
            const FVector Slope((Heights[Index - 1] - Heights[Index + 1]) / (SandAxis(I + 1) - SandAxis(I - 1)),
                                (Heights[Index - W] - Heights[Index + W]) / (SandAxis(J + 1) - SandAxis(J - 1)),
                                0);
            Id = SandVertex(M, X, Y, Heights[Index] * (1 + .095 * Noise) - .75, Slope);
        }
        return Id;
    };
    for (int J = 1; J < W - 2; J++)
        for (int I = 1; I < W - 2; I++)
        {
            const int A = J * W + I;
            if (Heights[A] < .5f && Heights[A + 1] < .5f && Heights[A + W] < .5f && Heights[A + W + 1] < .5f)
                continue;
            const int TL = Vertex(A), TR = Vertex(A + 1), BL = Vertex(A + W), BR = Vertex(A + W + 1);
            M.Indices.Append({TL, BL, TR, TR, BL, BR});
        }
}
void Spindrift(FSurface &Dust, double T, float Damp, const FSnakeMatch &Game, FVector Offset, FRotator Camera)
{
    // Низкие облачка пыли отрываются от движущихся боков и рассеиваются с порывом.
    FVector Across = Camera.RotateVector(FVector::RightVector);
    FVector Rise = Camera.RotateVector(FVector::UpVector);
    for (int I = 0; I < 124; I++)
    {
        double Age = fmod(I * .618034 + T * (.74 + .12 * cos(I)), 1.);
        double S = (I % 31) * .084 + .04;
        FVector Back = (Burrow::Spine(Game, S + .01) - Burrow::Spine(Game, S)).GetSafeNormal();
        FVector P = Burrow::Spine(Game, S) + Offset +
                    (FVector::UpVector ^ Back) *
                        ((I % 2 ? 1 : -1) * (Burrow::Radius(S, Game.Cells.Num() - 1) + 22 * Age + 2 * sin(I)));
        P += FVector(0, 6 * Age, 4 + Age * (14 + 6 * sin(I)));
        double R = (7. + 11 * Age) * (1 + .43 * cos(I));
        const double Alpha = sin(UE_DOUBLE_PI * Age) * (1 - Damp) * (1 - .27 * S) * (.82 + .18 * cos(I * 4.2));
        for (int J = -2; J <= 2; J++)
        {
            int Base = Dust.Points.Num();
            for (int K = -2; K <= 2; K++)
            {
                double Weight = FMath::Square(FMath::Max(0., 1. - .25 * (K * K + J * J)));
                FVector V = P + R * (Across * (K * .66) + Rise * (J * .48));
                Dust.Vertex(V, FVector::UpVector, {0, 0}, FColor(232, 173, 110, uint8(Alpha * Weight * 136)));
            }
            if (J > -2)
                Dust.Strip(Base - 5, 5);
        }
    }
    // Переменный порыв струится вдоль земли. Концы и края каждой ленты сходят на нет.
    FRandomStream Random(34912);
    double Gust = T * 104 + 29 * sin(T * 1.7);
    for (int I = 0; I < 119; I++)
    {
        double X = Random.FRandRange(-580, 580),
               Y = fmod(Random.FRandRange(0, 1900) + Gust * (1 + .12 * sin(I)), 1900.) - 950;
        double Length = Random.FRandRange(74, 270), Width = Random.FRandRange(3, 18);
        for (int J = 0; J <= 18; J++)
        {
            double U = J / 18., V = Y + Length * (U - .5);
            double A = X + sin(.018 * V + I + .64 * T) * 7 + 13 * U;
            int Base = Dust.Points.Num();
            for (int K = -1; K <= 1; K++)
            {
                double Px = A + Width * K;
                double Height = Sand(Px, V) + 1.9 + 2.9 * U + 1.1 * cos(.03 * V + I);
                double Alpha = (1 - Damp) * sin(U * UE_DOUBLE_PI) * (57 + 32 * sin(.074 * V - T * 4 + I));
                Dust.Vertex({Px, V, Height}, FVector::UpVector, {U, double(K)},
                            FColor(248, 187, 107, K ? 0 : uint8(Alpha)));
            }
            if (J)
                Dust.Strip(Base - 3, 3);
        }
    }
    // Отдельные песчинки совершают короткие скачки. После укуса червь выбрасывает песок наружу.
    for (int I = 0; I < 620; I++)
    {
        double X = Random.FRandRange(-477, 477),
               Y = fmod(1372 + Gust * 1.54 + Random.FRandRange(0, 1350), 1350.) - 675;
        double H = abs(sin(I + T * 6.2)) * 6 + .6;
        FVector P(X, Y, Sand(X, Y) + H);
        float Strength = 1 - Damp;
        if (I < 94)
        {
            double Age = Game.BiteAge * 2.5;
            Strength *= FMath::Clamp(1. - Age, 0., 1.);
            if (!Strength)
                continue;
            P = Game.Link(0) + FVector(cos(I * 2.4), sin(I * 2.4), 0) * (15 + Age * (28 + I % 30)) +
                FVector(0, 0, Age * (1 - Age) * (53 + I % 55));
        }
        const double Size = I < 94 ? 1.85 : .65 + .36 * sin(I);
        FVector Axis(0, 1.18 * Size, .16), Side(.32 * Size, 0, .32 * Size);
        FColor Grain(255, 220, 143, uint8(Strength * 146));
        int B = Dust.Points.Num();
        // Полупрозрачные края сохраняют форму песчинки при приближении камеры.
        for (int J = -1; J <= 1; ++J)
        {
            for (int K = -1; K <= 1; ++K)
            {
                FColor Color = Grain;
                if (J || K)
                    Color.A = 0;
                Dust.Vertex(P + Axis * J + Side * K, FVector::UpVector, {0, 0}, Color);
            }
            if (J > -1)
                Dust.Strip(B + J * 3, 3);
        }
    }
}
} // namespace SnakeArt
