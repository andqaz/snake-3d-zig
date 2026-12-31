// Радиальная мускулатура рта подземного хищника. Три мясистые лопасти переходят в складки глотки.
#include "Models.h"
namespace SnakeArt
{
namespace
{
void Fang(FSurface &M, FVector Root, FVector Axis, FVector Radial, double L)
{
    FVector Lateral = Axis ^ Radial;
    for (int K = 0; K <= 7; K++)
    {
        double T = K / 7., Radius = L * .135 * pow(1 - T, 1.36);
        FVector P = Root + L * (Axis * (T - .89 * T * T) - Radial * T);
        FVector Across = (Axis + Radial * (1 - 1.78 * T)).GetSafeNormal();
        int Base = M.Points.Num();
        for (int I = 0; I <= 8; I++)
        {
            double A = I * UE_DOUBLE_PI / 4;
            FVector N = Lateral * cos(A) + Across * sin(A);
            M.Vertex(P + N * Radius, N, {T, I / 8.},
                     K > 2 ? FColor(232, 207, 157)
                     : K   ? FColor(172, 125, 72)
                           : FColor(89, 54, 32),
                     Radial);
        }
        if (K)
            M.Strip(Base - 9, 9);
    }
}
} // namespace
void Maw(FSurface &Skin, FSurface &Teeth, FVector Center, FVector Axis, FVector Side, double Open)
{
    const FVector Vertical = Side ^ Axis;
    auto Ray = [&](double A) { return Side * cos(A) + Vertical * sin(A); };
    // Общий край рта исключает щели при раскрытии. Верхняя лопасть нависает над двумя боковыми.
    auto Lobe = [](double A) { return pow(FMath::Max(0., .5 - .5 * sin(3 * A)), 1.48); };
    const double Spread = FMath::SmoothStep(0., .42, Open);
    auto Rim = [&](double A) {
        double Tip = 1 - pow(1 - Lobe(A), .59);
        double X = 11 + Tip * (15 + (10 + 6 * sin(A)) * Open) + 2 * cos(2 * A + .3);
        double R = 12 + 9 * Open + Tip * ((23 + 3 * sin(A)) * Open - 3) + 1.2 * sin(6 * A + .5);
        X = FMath::Lerp(19. + 3 * Tip, X, Spread);
        R = FMath::Lerp(.55 + .52 * Tip, R, Spread);
        return Center + Axis * X + Ray(A) * R;
    };
    // Для всей продольной линии и её производных контур пасти одинаков.
    struct FColumn
    {
        double Angle, LobeHeight;
        FVector Radial, Target;
    };
    auto Column = [&](double A) { return FColumn{A, Lobe(A), Ray(A), Rim(A)}; };
    auto Surface = [&](double T, const FColumn &Line, bool Inner) {
        const FVector &R = Line.Radial;
        const double A = Line.Angle;
        FVector Base = Center - Axis * (Inner ? 18 : Burrow::CollarDepth) + R * (Inner ? 0 : Burrow::Collar);
        double Arch = sin(T * UE_DOUBLE_PI);
        double Ripple = Inner ? 0 : sin(7 * A + T * 4) + .55 * cos(13 * A - 3 * T);
        double Thickness =
            Inner ? -3.4 + 1.3 * sin(24 * T) + .8 * sin(31 * A + T) : 2.6 + 1.1 * Ripple + 1.4 * Line.LobeHeight;
        const FVector &Target = Line.Target;
        if (Inner)
            return FMath::Lerp(Base, Target, T) + R * Arch * T * Thickness * Spread;
        // Общая касательная у шеи, затем плавное сужение к кончикам лопастей.
        const FVector Offset = Target - Base;
        const FVector Along = Axis * FVector::DotProduct(Offset, Axis);
        return Base + Along * T + (Offset - Along) * (T * T * T * (3 - 2 * T)) + R * Arch * T * T * Thickness;
    };
    constexpr int Segments = Burrow::Sides, Rows = 36;
    for (bool Inner : {false, true})
    {
        FColumn Lines[Segments + 1][3];
        for (int I = 0; I <= Segments; ++I)
        {
            const double A = (Inner ? 1 : -1) * I * 2 * UE_DOUBLE_PI / Segments;
            for (int D = -1; D <= 1; ++D)
                Lines[I][D + 1] = Column(A + D * .002);
        }
        for (int J = 0; J <= Rows; J++)
        {
            int Base = Skin.Points.Num();
            double T = J / double(Rows);
            for (int I = 0; I <= Segments; I++)
            {
                const auto &Line = Lines[I][1];
                const double A = Line.Angle;
                FVector P = Surface(T, Line, Inner);
                FVector Tangent =
                    (Surface(T + .002, Line, Inner) - Surface(T - .002, Line, Inner)).GetSafeNormal();
                FVector Around = Surface(T, Lines[I][2], Inner) - Surface(T, Lines[I][0], Inner);
                FVector Normal = (Tangent ^ Around).GetSafeNormal() * (Inner ? -1 : 1);
                FColor C = Inner     ? (T < .51   ? FColor(52, 12, 8)
                                        : T < .83 ? FColor(125, 35, 22)
                                                  : FColor(164, 63, 41))
                           : T > .95 ? FColor(146, 80, 48)
                                     : FColor(182, 128, 87);
                if (!Inner)
                {
                    const double S = -T * .84;
                    if (T < .95)
                        C = Burrow::Hide(A, S);
                    if (J == 0)
                    {
                        Normal = Ray(A);
                        Tangent = Axis;
                    }
                    Skin.Vertex(P, Normal, {S * .29, -2. * I / Segments}, C, -Tangent);
                }
                else
                    Skin.Vertex(P, Normal, {T * .52, 2. * I / Segments}, C, Tangent);
            }
            if (J)
                Skin.Strip(Base - Segments - 1, Segments + 1);
        }
    }
    // В закрытой пасти зубы скрыты складками слизистой.
    const double Exposure = FMath::SmoothStep(.12, .53, Open);
    if (Exposure <= 0)
        return;
    for (int Row = 0; Row < 2; Row++)
    {
        int Count = Row ? 44 : 33;
        for (int I = 0; I < Count; I++)
        {
            double A = 2 * UE_DOUBLE_PI * (I + .45 * Row) / Count;
            // Оба ряда остаются за самой короткой кромкой даже между длинными лопастями.
            const double Depth = (Row ? 1. : -4.) + 5.4 * Spread;
            const double T = (18 + Depth) / (18 + FVector::DotProduct(Rim(A) - Center, Axis));
            const FVector Root = Surface(T, Column(A), true);
            const double Clearance = FVector::DotProduct(Root - Center, Ray(A));
            const double Length = (Row ? 5.4 : 3.2) * (1 + .26 * cos(4.6 * I + Row));
            Fang(Teeth, Root + Ray(A) * .18, Axis, Ray(A), Exposure * FMath::Min(Length, .75 * Clearance));
        }
    }
}
} // namespace SnakeArt
