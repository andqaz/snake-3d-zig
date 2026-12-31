// Фазы охоты синхронизированы с прохождением клеток. Подъём и захват не меняют скорость симуляции.
#include "Burrow.h"
namespace Burrow
{
FVector Spine(const FSnakeMatch &Game, double S)
{
    // Кубический B-сплайн сохраняет непрерывную кривизну между клетками.
    // Продление крайних касательных удерживает голову и хвост в точках маршрута.
    const int End = Game.Cells.Num() - 1;
    const int I = FMath::Clamp(int(S), 0, End - 1);
    const double T = S - I, U = 1 - T;
    const FVector B = Game.Link(I), C = Game.Link(I + 1);
    const FVector A = I ? Game.Link(I - 1) : 2 * B - C;
    const FVector D = I + 1 < End ? Game.Link(I + 2) : 2 * C - B;
    return (A * (U * U * U) + B * (4 - 6 * T * T + 3 * T * T * T) + C * (4 - 6 * U * U + 3 * U * U * U) +
            D * (T * T * T)) /
           6.;
}
FPose Pose(const FSnakeMatch &G, double Time, bool Showcase)
{
    const auto Up = FVector::UpVector;
    const FVector Forward = (G.Link(0) - G.Link(1)).GetSafeNormal();
    const double Fall = G.Phase == FSnakeMatch::EPhase::Dead ? FMath::SmoothStep(0., .88, G.DefeatAge) : 0;
    double Approach = 0;
    if (G.Phase == FSnakeMatch::EPhase::Moving || G.Phase == FSnakeMatch::EPhase::Pause)
    {
        for (int I = 1; I <= 3; I++)
            if (G.Cells[0] + G.Direction * I == G.Food)
            {
                Approach = 3 - I + G.Fraction;
                break;
            }
    }
    // Плод остаётся на клетке до контакта. В конце броска он уже внутри пасти.
    const double Intake = FMath::SmoothStep(2.63, 3., Approach);
    const double Lift =
        FMath::SmoothStep(.36, 1.69, Approach) * (1 - FMath::SmoothStep(1.86, 2.57, Approach)) * (1 - Fall);
    const double Lunge = FMath::SmoothStep(1.78, 2.38, Approach) * (1 - FMath::SmoothStep(2.48, 3., Approach));
    double Spread = FMath::SmoothStep(.85, 1.84, Approach) * (1 - FMath::SmoothStep(2.54, 3., Approach));
    double Close = FMath::Max(Intake, 1 - FMath::SmoothStep(.03, .28, G.BiteAge));
    double Open =
        (Showcase ? .84 + .13 * sin(Time * 1.63) : .63 + .36 * Spread - .49 * Close + .019 * sin(Time * 2)) *
        (1 - Fall);
    double Elevation = Showcase ? .18 : .29 + .23 * Lift - .36 * Lunge - .38 * Fall;
    FVector Axis = (Forward + Up * Elevation).GetSafeNormal();
    double Height = Showcase ? 18 : 15 + 21 * Lift - 4 * Lunge - 12 * Fall;
    FVector Origin =
        G.Link(0) + Up * (Height + .8 * sin(Time * 2)) + Forward * (Showcase ? 5 : -7 * Lift + 6 * Lunge);
    return {Origin, Axis, Forward ^ Up, Open, Lift, Intake, Fall};
}
} // namespace Burrow
