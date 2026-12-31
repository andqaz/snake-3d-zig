// Анатомия головы змей. Ширина скул, щитки, глазницы и разрез пасти меняются вместе с видом.
#include "Models.h"
namespace SnakeArt
{
namespace
{
void Eye(FSurface &Details, FVector Center, FVector Axis, FColor Iris, double Size)
{
    FVector Right = (FVector::UpVector ^ Axis).GetSafeNormal(), Top = Axis ^ Right;
    // Единая выпуклая поверхность с радиальными волокнами радужки и вертикальным зрачком.
    constexpr int N = 48;
    for (int J = 0; J <= 18; J++)
    {
        int Start = Details.Points.Num();
        double R = J / 18.;
        for (int I = 0; I <= N; I++)
        {
            double A = -I * 2 * UE_DOUBLE_PI / N;
            FVector D = Right * cos(A) + Top * sin(A);
            FVector P = Center + Size * (D * R + Axis * (.52 - .82 * R * R));
            auto C = FLinearColor::FromSRGBColor(Iris) * float(.79 + .23 * cos(A * 29) + .16 * sin(9 * A));
            C.A = 1;
            FColor Pigment = C.ToFColor(true);
            if (R > .83)
                Pigment = FColor(36, 25, 16);
            if (R * (abs(cos(A)) * 4.7 + 1.1) < .82)
                Pigment = FColor(9, 8, 7);
            Details.Vertex(P, (Axis + D * R * 1.64).GetSafeNormal(), {R, A}, Pigment, Right);
        }
        if (J)
            Details.Strip(Start - N - 1, N + 1);
    }
    Details.Oval(Center + Size * (Axis * .414 + Top * .27 + Right * .21), {.36, .36, .36}, {239, 240, 217}, 10);
}
void Brow(FSurface &Skin, FVector Base, FVector Side, FVector Back, FColor Main)
{
    for (int I = 0; I <= 14; I++)
    {
        int Start = Skin.Points.Num();
        double T = I / 14., R = 3.22 * pow(1 - T, .78);
        FVector P = Base + Back * (T * 5) + Side * T * 2 + FVector::UpVector * (8.4 * T * T);
        for (int J = 0; J <= 16; J++)
        {
            double A = J * UE_DOUBLE_PI / 8 * (Side ^ (-Back)).Z;
            FVector N = Side * cos(A) + (-Back) * sin(A);
            Skin.Vertex(P + N * R, N, {.14 * T, J / 143.}, I > 11 ? FColor(77, 48, 29) : Main, Side);
        }
        if (I)
            Skin.Strip(Start - 17, 17);
    }
}
} // namespace
void SerpentHead(int Biome, const FFeedPose &Pose, double Tongue, FSurface &Skin, FSurface &Details)
{
    const FVector Center = Pose.Center, Back = Pose.Back;
    const double Jaw = Pose.Jaw;
    const bool Steppe = Biome == Biomes::Steppe;
    const bool Viper = Biome == Biomes::Canyon || Steppe, North = Biome == Biomes::North;
    const FColor Main = Steppe  ? FColor(172, 143, 104)
                        : Viper ? FColor(184, 107, 61)
                        : North ? FColor(137, 156, 166)
                                : FColor(76, 145, 64);
    const FColor Stripe = Steppe  ? FColor(48, 32, 28)
                          : Viper ? FColor(76, 37, 18)
                          : North ? FColor(29, 43, 51)
                                  : FColor(23, 48, 22);
    const FColor Lip = Steppe  ? FColor(223, 195, 141)
                       : Viper ? FColor(214, 173, 127)
                       : North ? FColor(201, 205, 193)
                               : FColor(199, 193, 107);
    const FVector Up = FVector::UpVector, Side = Up ^ Back;
    const double Length = Steppe ? 1.01 : Viper ? .94 : North ? 1. : 1.12;
    auto Local = [&](double X, double Y, double Z, bool Lower = false) {
        const double Reach = FMath::Max(0., X + 13);
        const double Angle = Jaw * (Lower ? -.36 : .54);
        return Center - Back * ((X + Reach * (cos(Angle) - 1)) * Length) + Side * Y +
               Up * (Z + Reach * sin(Angle));
    };
    auto Width = [&](double X) {
        double Cheek = exp(-FMath::Square((X + 5) / (Viper ? 12. : 13.5)));
        return (11.5 + 4.5 * Pose.Throat * exp(-FMath::Square((X + 14) / 11.)) +
                3 * Jaw * FMath::SmoothStep(-13., 6., X) +
                (Steppe  ? 7.4
                 : Viper ? 9.1
                 : North ? 5.7
                         : 4.9) *
                    Cheek -
                .11 * FMath::Max(0., X)) *
               sqrt(FMath::Clamp(1. - FMath::Square(FMath::Max(0., X - 16) / 10), 0., 1.));
    };
    if (Viper && !Steppe)
        for (int Sign : {-1, 1})
            Brow(Skin, Local(9, Sign * Width(9) * .72, 5.5), Side * Sign, Back, Main);
    constexpr int N = SerpentSides;
    for (int I = 0; I <= 104; I++)
    {
        int Base = Skin.Points.Num();
        double X = 26 - I * .5, W = Width(X);
        double H = (8.7 + 3.25 * exp(-FMath::Square((X + 4) / 14.)) - .075 * FMath::Max(0., X)) *
                   sqrt(FMath::Max(0., 1. - FMath::Square(FMath::Max(0., X - 16) / 10)));
        const double Split = .235 * FMath::SmoothStep(-18., -9., X);
        constexpr int Mid = N / 2;
        // У каждой челюсти свои вершины на обоих краях разреза.
        for (int J = 0; J <= N; J++)
        {
            const bool Lower = J >= Mid;
            const double A = Lower ? PI + Split + (J - Mid) * (PI - 2 * Split) / Mid
                                   : -Split + J * (PI + 2 * Split) / (Mid - 1);
            const double U = cos(A), V = sin(A);
            double Socket = exp(-FMath::Square((X - 8) / 3.65) - FMath::Square((V - .4) / .31));
            double Ridge = exp(-FMath::Square((X - 8) / 5.) - FMath::Square((V - .71) / .13));
            double Z = H * V + .62 * Ridge;
            double Y = W * FMath::Sign(U) * pow(abs(U), .8) * (1 - .084 * Socket + .071 * Ridge);
            if (Lower)
                Z -= 4 * Pose.Throat * FMath::Square(V) * FMath::SmoothStep(0., 9., W) *
                     (1 - FMath::SmoothStep(-6., 9., X));
            FColor C = Main;
            if (V < .025 && X > -18)
                C = Lip;
            if ((J == 0 || J == Mid - 1 || J == Mid || J == N) && X > -13)
                C = FColor(44, 19, 15);
            if (V < .41 - .012 * X && V > .035 - .014 * X && X < 10)
                C = Stripe;
            if (V > .53 && V < .66 && X < 7)
                C = Lip;
            if ((Viper || North) && V > .72 && fabs(fabs(U) - .31 + .024 * X) < .11 && X < 4)
                C = Stripe;
            if (V < .01 && V > -.19 && X > 0 && I % 7 == 0)
                C = Viper ? Stripe : Main;
            if (Socket > .37)
                C = Stripe;
            if (X < -19)
                C = V < -.3 ? Lip : Main;
            FVector Normal =
                (Side * U + Up * V - Back * ((Width(X - .2) - Width(X + .2)) * 2.5 * U * U + .07)).GetSafeNormal();
            Skin.Vertex(Local(X, Y, Z, Lower), Normal, {-X * .0112 * Length, J / double(N)}, C, Back);
        }
        if (I)
        {
            const int Prev = Base - N - 1;
            for (int J = 0; J < N; ++J)
                if (J != Mid - 1)
                    Skin.Indices.Append({Prev + J, Base + J, Prev + J + 1, Prev + J + 1, Base + J, Base + J + 1});
        }
        if (X >= -13 && Jaw > 0)
        {
            // Свод и дно пасти привязаны к кромкам губ и сходятся у сустава.
            for (bool Lower : {false, true})
            {
                constexpr int Samples = 21;
                const int Start = Details.Points.Num();
                const FVector Left = Skin.Points[Base + (Lower ? N : Mid - 1)];
                const FVector Right = Skin.Points[Base + (Lower ? Mid : 0)];
                for (int K = 0; K < Samples; ++K)
                {
                    const double U = K / double(Samples - 1), D = 2 * U - 1;
                    const double Arch =
                        (1 - D * D) * Jaw * FMath::Min(1., W / 7.) * FMath::SmoothStep(-13., 0., X);
                    const FVector P =
                        FMath::Lerp(Left, Right, U) + Up * ((Lower ? -1 : 1) * Arch * (1.8 + .25 * sin(X * 2)));
                    const FColor Tint = abs(D) > .85 ? FColor(174, 72, 68)
                                        : X < 0      ? FColor(65, 13, 21)
                                                     : FColor(133, 39, 52);
                    Details.Vertex(P, Lower ? Up : -Up, {U, X * .04}, Tint, Back);
                }
                if (I)
                {
                    // Между рядами слизистой расположена противоположная челюсть.
                    const int Prev = Start - 2 * Samples;
                    for (int K = 0; K < Samples - 1; ++K)
                        Details.Indices.Append(
                            {Prev + K, Start + K, Prev + K + 1, Prev + K + 1, Start + K, Start + K + 1});
                }
            }
        }
    }
    for (int Sign : {-1, 1})
    {
        FVector Out = (Side * Sign + .5 * Up - .27 * Back).GetSafeNormal();
        Eye(Details, Local(8, Sign * (Width(8) * .92), 3.88), Out,
            Steppe  ? FColor(221, 163, 49)
            : North ? FColor(168, 155, 112)
            : Viper ? FColor(198, 118, 47)
                    : FColor(232, 175, 60),
            Viper ? 3.1 : 2.88);

        Details.Oval(Local(20, Sign * Width(20) * .8, 3.4), {1.16, .91, .81}, Stripe, 16, Back.Rotation());
        for (int J = 0; J < 5; J++)
        {
            double X = 19 - J * 2.55;
            Details.Oval(Local(X, Sign * Width(X), -.38), {.61, .43, .47}, Stripe, 10, Back.Rotation());
        }
    }
    if (Jaw > .01)
    {
        for (int Sign : {-1, 1})
            for (int I = 0; I < 5; ++I)
            {
                const double X = 16 - I * 3.5;
                const double L = Jaw * (Viper && I == 0 ? 8. : 3.5);
                FVector Root = Local(X, Sign * Width(X) * .8, -1.4);
                for (int J = 0; J <= 8; ++J)
                {
                    const int Start = Details.Points.Num();
                    const double T = J / 8.;
                    const FVector P = Root + L * (Back * (.36 * T * T) - Up * T);
                    for (int K = 0; K <= 10; ++K)
                    {
                        const double A = K * UE_DOUBLE_PI / 5;
                        const FVector Nrm = Side * cos(A) + Back * sin(A);
                        Details.Vertex(P + Nrm * (L * .18 * (1 - T)), Nrm, {T, K * .1}, FColor(242, 226, 183), Up);
                    }
                    if (J)
                        Details.Strip(Start - 11, 11);
                }
            }
        return;
    }
    double L = 1 + 22 * Tongue;
    FRotator Rot = Back.Rotation();
    Details.Oval(Local(25 + L * .5, 0, -1.4), {L * Length * .55, .68, .48}, {107, 24, 35}, 12, Rot);
    for (int Sign : {-1, 1})
        Details.Oval(Local(25 + L * 1.16, Sign * .084 * L, -1.4), {L * Length * .21, .37, .31}, {143, 38, 43}, 12,
                     Rot + FRotator(0, -Sign * 24, 0));
}
} // namespace SnakeArt
