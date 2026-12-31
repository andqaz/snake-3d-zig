// Единая поверхность хищника без поперечных колец. Подъём шеи плавно затухает вдоль позвоночника.
#include "Models.h"

namespace SnakeArt
{
void Worm(const FSnakeMatch &G, double Time, const Burrow::FPose &Pose, FSurface &Skin, FSurface &Details)
{
    const double End = G.Cells.Num() - 1;
    const auto Up = FVector::UpVector;
    Maw(Skin, Details, Pose.Origin, Pose.Axis, Pose.Side, Pose.Open);
    constexpr int N = Burrow::Sides;
    const int Steps = End > 60 ? 10 : 18;

    for (int K = 0; K <= End * Steps; K++)
    {
        double S = K / double(Steps), T = FMath::SmoothStep(0., 1.85, S);
        FVector P = Burrow::Spine(G, S);
        FVector Back = (Burrow::Spine(G, FMath::Min(End, S + .01)) - Burrow::Spine(G, FMath::Max(0., S - .01)))
                           .GetSafeNormal();
        double Wave = sin(1.33 * S - Time * 2.45);
        P.Z = T * (4 + Wave * 3 - 4 * Pose.Fall);
        P += (Up ^ Back) *
             (T * (1.65 + 1.45 * FMath::SmoothStep(0., 3., S)) * sin(2.05 * S - Time * 3.25) * (1 - Pose.Fall));
        P += (Pose.Origin - G.Link(0)) * (1 - T);

        P -= Pose.Axis * Burrow::CollarDepth * (1 - FMath::SmoothStep(0., 1.25, S));
        // У основания головы направление позвоночника совпадает с наклоном пасти.
        P -= (Pose.Axis + Back) * (FSnakeMatch::Pitch * S * (1 - FMath::SmoothStep(0., .68, S)));
        FVector Y = FMath::Lerp(Pose.Side, Up ^ Back, T).GetSafeNormal();
        FVector Z = FMath::Lerp(Pose.Side ^ Pose.Axis, Up, T).GetSafeNormal();
        const double Swallow =
            9 * exp(-FMath::Square((S - .26 - G.BiteAge * 5) * 1.25)) * FMath::Max(0., 1. - G.BiteAge * .64);
        const double Radius = Burrow::Radius(S, End) + Swallow * FMath::SmoothStep(0., .53, S);
        int Start = Skin.Points.Num();
        for (int I = 0; I <= N; I++)
        {
            double A = 2 * UE_DOUBLE_PI * I / N;
            FVector R = Y * cos(A) + Z * sin(A);
            double Fold = cos(7 * A + .6 * sin(S * 1.85)) + .36 * cos(13 * A + S);
            FVector Normal =
                (R + (Z * cos(A) - Y * sin(A)) * .069 * T * sin(7 * A + .6 * sin(S * 1.85))).GetSafeNormal();
            FVector V = P + Radius * (1 + .015 * Fold * T) * R;
            FColor C = Burrow::Hide(A, S);
            Skin.Vertex(V, Normal, {S * .29, I * 2. / N}, C, Y ^ Z);
        }
        if (K)
            Skin.Strip(Start - N - 1, N + 1);
    }
}
} // namespace SnakeArt
