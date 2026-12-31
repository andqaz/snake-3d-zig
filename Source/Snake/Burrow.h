// Геометрия подземного хищника. Согласует положение головы, плода и вытесняемого песка с маршрутом партии.
#pragma once
#include "Match.h"
namespace Burrow
{
/// Положение пасти в координатах поля и фазы атаки от нуля до единицы.
struct FPose
{
    FVector Origin, Axis, Side;
    double Open, Lift, Intake, Fall;
    /// Возвращает положение основания плода при втягивании в глотку с учётом высоты мякоти.
    FVector Fruit(FVector Start) const
    {
        return FMath::Lerp(Start, Origin - Axis * 8, Intake);
    }
};
/// Вычисляет позу по расстоянию до цели и времени с последнего укуса.
FPose Pose(const FSnakeMatch &Game, double Time, bool Showcase);
/// Общая граница головы и туловища исключает просветы при наклоне пасти.
inline constexpr int Sides = 88;
inline constexpr double Collar = 32;
inline constexpr double CollarDepth = 11;
/// Единое окрашивание туловища и внешней стороны головы на границе сеток.
inline FColor Hide(double A, double S)
{
    double Fold = cos(7 * A + .6 * sin(S * 1.85)) + .36 * cos(13 * A + S);
    float Shade = float(.8 + .14 * sin(A) + .048 * Fold + .045 * cos(S * 2.4 + A));
    return (FLinearColor(.425f, .182f, .076f) * Shade).ToFColor(true);
}
/// Сглаживает резкие изгибы пути для объёмной спины и песчаного следа.
FVector Spine(const FSnakeMatch &Game, double S);
/// Полуширина спины в сантиметрах. К хвосту тело постепенно сужается.
inline double Radius(double S, double End)
{
    return (24.1 + (Collar - 24.1) * exp(-S * S * .19)) *
           FMath::SmoothStep(0., 1., sqrt(FMath::Max(0., End - S) / FMath::Min(4.75, End * .67)));
}
} // namespace Burrow
