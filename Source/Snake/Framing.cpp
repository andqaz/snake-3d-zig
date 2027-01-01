// Выбирает единственный ракурс за кадр для игрового поля, портрета и плавного приближения при поражении.
#include "Habitat.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
namespace
{
// Проецируем границы поля в пространство объектива. Оставляем запас для плодов, табло и подсказки.
double BoardSpan(const FRotator &Aim, const FVector &Focus, double Distance, double Aspect, bool Phone = false)
{
    constexpr double Edge = (FSnakeMatch::Radius + .5) * FSnakeMatch::Pitch;
    double Required = 0;
    const FQuat Rotation = Aim.Quaternion();
    for (double X : {-Edge, Edge})
        for (double Y : {-Edge, Edge})
            for (double Z : {0., 55.})
            {
                const FVector Local = Rotation.UnrotateVector(FVector(X, Y, Z) - Focus);
                const double Margin = Phone ? .956 : (Local.Z > 0 ? .835 : .92);
                const double HalfWidth =
                    FMath::Max(FMath::Abs(Local.Y) / (Phone ? .61 : .94), Aspect * FMath::Abs(Local.Z) / Margin);
                Required = FMath::Max(Required, HalfWidth * Distance / (Distance + Local.X));
            }
    return Required;
}
} // namespace

FVector FHabitat::FrameView(const FSnakeMatch &Match, double Aspect)
{
    const bool Film = Angle == Cinematic;
    FRotator Aim(Film ? -62 : -62 + (1 - Angle) * 9, 0, 0);
    FVector Offset = FVector::ZeroVector, Focus(-53, 0, 0);
    double Distance = 1600, Span = FMath::Max(465., (452. - 40 * FMath::SmoothStep(1.53, 1.76, Aspect)) * Aspect);
    if (Showcase)
    {
        Offset = Biome == Biomes::Dunes ? FVector(45, -60, 0) : FVector(256, 0, 0);
        Aim = Biome == Biomes::Dunes ? FRotator(-22, -155, 0) : FRotator(-24, -40, 0);
        Span = FMath::Max(121., Aspect * 83.);
        Distance = 300;
        if (Film)
        {
            Aim.Yaw += 10 * sin(.21 * Time);
            Aim.Pitch += 3.5 * sin(.31 * Time);
            Span *= 1 + .058 * sin(.28 * Time);
            Distance += 32 * sin(.18 * Time);
        }
        Focus =
            Offset + FVector(0, 50, 23) - Aim.RotateVector({0, Span * (Biome == Biomes::Dunes ? .63 : .42), 0});
    }
    else if (Film)
    {
        // Медленный проезд с малым углом поворота сохраняет направления управления.
        const double Sweep = sin(.29 * Time);
        const double Lift = sin(.21 * Time);
        const double Bite = FMath::Square(sin(UE_DOUBLE_PI * FMath::Clamp(Match.BiteAge / 1.25, 0., 1.)));
        Aim = FRotator(-60 - 6 * Lift, 4.5 * Sweep, 0);
        Distance = 1460 + 185 * sin(.24 * Time) - 54 * Bite;
        Focus = FVector(-34 + 7 * Lift, 13 * sin(.23 * Time), 7);
        const double Desired = FMath::Max(497., Aspect * (463 + 19 * Lift)) * (1.025 - .025 * Bite);
        Span = FMath::Max(Desired, BoardSpan(Aim, Focus, Distance, Aspect));
    }
    if (Phone && !Showcase)
    {
        // На широком дисплее табло уходит в боковой запас, а верх и низ занимает поле.
        // Уменьшаем перспективное сокращение и сохраняем лёгкое движение камеры.
        if (Film)
        {
            Aim.Pitch = -55 - 2 * sin(.21 * Time);
            Aim.Yaw *= .32;
        }
        Distance = Film ? 2020 + 85 * sin(.24 * Time) : 2020;
        constexpr double Edge = (FSnakeMatch::Radius + .5) * FSnakeMatch::Pitch;
        Focus = FVector(-Edge * Edge * Aim.Vector().X / Distance, 0, 16);
        Span = BoardSpan(Aim, Focus, Distance, Aspect, true);
    }
    if (!Showcase && !Match.Exploded && Match.Phase == FSnakeMatch::EPhase::Dead)
    {
        const double T = FMath::SmoothStep(0., .96, Match.DefeatAge);
        Span = FMath::Lerp(Span, FMath::Max(128., 112 * Aspect), T);
        const double Arc = Film ? 10 * sin(T * UE_DOUBLE_PI) : 0;
        Aim = FMath::Lerp(Aim, FRotator(-37, 12 + Arc, 0), T);
        Focus = FMath::Lerp(Focus, Match.Link(0) + FVector(0, 0, 12) - Aim.RotateVector({0, Span * .36, 0}), T);
        Distance = FMath::Lerp(Distance, 450., T);
    }
    const FVector Eye = Focus - Aim.Vector() * Distance;
    if (!View->GetActorLocation().Equals(Eye) || !View->GetActorRotation().Equals(Aim))
        View->SetActorLocationAndRotation(Eye, Aim);
    auto *Lens = View->GetCameraComponent();
    // В мобильном браузере адресная строка может изменять высоту после запуска.
    if (Phone && !FMath::IsNearlyEqual(Lens->AspectRatio, float(Aspect)))
        Lens->SetAspectRatio(float(Aspect));
    float Fov = FMath::RadiansToDegrees(2 * atan(Span / Distance));
    if (!FMath::IsNearlyEqual(Lens->FieldOfView, Fov))
        Lens->SetFieldOfView(Fov);
    return Offset;
}
