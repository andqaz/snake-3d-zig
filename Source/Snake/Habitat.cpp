// Камера, освещение, процедурные компоненты и физические эффекты Chaos.
#include "Habitat.h"
#include "FruitCatalog.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"

void FHabitat::Setup(APlayerController *Player)
{
    UWorld *World = Player->GetWorld();
    Player->bAutoManageActiveCameraTarget = false;
    Player->bShowMouseCursor = false;
    View = World->SpawnActor<ACameraActor>();
    auto *Cam = View->GetCameraComponent();
    Cam->bConstrainAspectRatio = false;
    Cam->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    auto &Post = Cam->PostProcessSettings;
    Post.bOverride_AutoExposureMethod = true;
    Post.AutoExposureMethod = AEM_Manual;
    Post.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    Post.AutoExposureApplyPhysicalCameraExposure = false;
    Post.bOverride_AutoExposureBias = true;
    Post.AutoExposureBias = 0;
    Post.bOverride_VignetteIntensity = true;
    Post.VignetteIntensity = .55f;
    Player->SetViewTarget(View);
    auto Light = [&](FRotator R, float Power, FLinearColor Tint) {
        auto *Actor = World->SpawnActor<ADirectionalLight>();
        auto *Lamp = CastChecked<UDirectionalLightComponent>(Actor->GetLightComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Actor->SetActorRotation(R);
        Lamp->SetIntensity(Power);
        Lamp->SetLightColor(Tint);
        return Lamp;
    };
    Lighting.Sun = Light({-47, 38, 0}, 7, {1, .83f, .59f});
    Lighting.Sun->SetForwardShadingPriority(1);
    Lighting.Moon = Light({-45, 0, 0}, 0, {.4f, .62f, 1});
    Lighting.Moon->SetForwardShadingPriority(1);
    Lighting.Moon->SetVisibility(false);
    Lighting.Fill = Light({-51, -133, 0}, 1.62f, {.46f, .68f, 1});
    Lighting.Fill->SetCastShadows(false);
    auto Create = [&](const TCHAR *Path) {
        auto *M = NewObject<UProceduralMeshComponent>(View);
        M->RegisterComponent();
        M->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, Path));
        return M;
    };
    Stone = Create(TEXT("/Game/M_Slate.M_Slate"));
    Plants = Create(TEXT("/Game/M_Foliage.M_Foliage"));
    WindMaterial = Plants->CreateDynamicMaterialInstance(0);
    Plants->SetBoundsScale(1.05f);
    Body = Create(TEXT("/Game/M_MovingSkin.M_MovingSkin"));
    Eyes = Create(TEXT("/Game/M_Gloss.M_Gloss"));
    Glow = Create(TEXT("/Game/M_Glow.M_Glow"));
    Glow->SetCastShadow(false);
    auto *Floor = NewObject<UBoxComponent>(View);
    Floor->SetBoxExtent({380, 380, 10});
    Floor->SetWorldLocation({0, 0, -10});
    Floor->SetCollisionProfileName(TEXT("BlockAll"));
    Floor->RegisterComponent();
    Produce = Create(TEXT("/Game/M_Fruit.M_Fruit"));
    Produce->SetCastShadow(true);
    Produce->SetVisibleInRayTracing(true);
    Barrier = Create(TEXT("/Game/M_Slate.M_Slate"));
    Wake = Create(TEXT("/Game/M_Dune.M_Dune"));
    Dust = Create(TEXT("/Game/M_Drizzle.M_Drizzle"));
    Dust->SetCastShadow(false);
    Dust->SetVisibleInRayTracing(false);
    Climate.Setup(View);
    Change(0);
}
void FHabitat::Change(int Index)
{
    Biome = Index;
    FSurface Ground;
    FSurface Leaves;
    LoadedFruit = INDEX_NONE;
    MenuWake = false;
    bool Sandy = Index == Biomes::Dunes;
    Climate.Ground(Stone, Sandy);
    Body->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, Sandy ? TEXT("/Game/M_Hide.M_Hide")
                                                                       : TEXT("/Game/M_MovingSkin.M_MovingSkin")));
    Dust->ClearAllMeshSections();
    Wake->ClearAllMeshSections();
    Barrier->ClearAllMeshSections();
    Barrier->SetMaterial(0, Stone->GetMaterial(0));
    Wake->SetMaterial(0, Stone->GetMaterial(0));
    if (Sandy)
        SnakeArt::Desert(Ground);
    else if (Index == Biomes::Steppe)
        SnakeArt::Steppe(Ground, Leaves);
    else
        SnakeArt::Landscape(Index, Ground, Leaves);
    Ground.Upload(Stone);
    UploadPlants(Leaves);
}
void FHabitat::UploadPlants(FSurface &Leaves)
{
    if (Leaves.Points.IsEmpty())
    {
        Plants->ClearAllMeshSections();
        return;
    }
    // Параметры прежней волны кодируем один раз. Все ряды листа имеют общую фазу.
    constexpr int VerticesPerLeaf = 50;
    TArray<FVector2D> Vertical;
    Vertical.Reserve(Leaves.Points.Num());
    for (int I = 0; I < Leaves.Points.Num(); I += VerticesPerLeaf)
    {
        // Венчик мака целиком наследует фазу предыдущего стебля.
        const int Anchor =
            Biome == Biomes::Steppe && I >= VerticesPerLeaf && Leaves.UV[I].X == 1. ? I - VerticesPerLeaf : I;
        const FVector &Root = Leaves.Points[Anchor];
        for (int J = 0; J < VerticesPerLeaf; ++J)
        {
            auto &UV = Leaves.UV[I + J];
            UV = {UV.X * UV.X, Root.X * .022 + Root.Y * .017};
            Vertical.Emplace(fmod(Anchor * .02, 2 * UE_DOUBLE_PI), 0.);
        }
    }
    Plants->CreateMeshSection(0, Leaves.Points, Leaves.Indices, Leaves.Normals, Leaves.UV, Vertical, {}, {},
                              Leaves.Colors, Leaves.Tangents, false);
}
void FHabitat::Frame(const FSnakeMatch &Match, double Delta, double Aspect)
{
    Time += Delta;
    if (Biome != Biomes::Dunes)
    {
        WindMaterial->SetScalarParameterValue(TEXT("ClockWind"), float(Time));
        WindMaterial->SetScalarParameterValue(TEXT("Strength"), Motion ? 1 + .65f * Climate.RainAmount : 0);
    }
    const FVector Offset = FrameView(Match, Aspect);
    Climate.Frame(Delta, Time, Match, Offset);
    const FVector LightRay = Lighting.Update(Delta, Biome, Climate);
    FSurface Wind;
    if (!Match.Wall.Cells.IsEmpty() && !Showcase)
    {
        FSurface Rocks;
        SnakeArt::RockWall(Rocks, Wind, Match.Wall, Biome, View->GetActorRotation());
        Rocks.Upload(Barrier, true);
    }
    else if (Barrier->GetNumSections())
        Barrier->ClearAllMeshSections();
    Body->SetWorldLocation(Offset);
    Eyes->SetWorldLocation(Offset);
    FSurface Skin, Detail, Fireflies;
    bool Sandy = Biome == Biomes::Dunes;

    Burrow::FPose Pose{};
    SnakeArt::FFeedPose Feed{};
    if (Sandy)
    {
        Pose = Burrow::Pose(Match, Time, Showcase);
        SnakeArt::Worm(Match, Time, Pose, Skin, Detail);
        // В портрете маршрут постоянен, ветер и пасть двигаются независимо от валов.
        if (!MenuWake || !Showcase)
        {
            FSurface Heaps;
            SnakeArt::SandWake(Heaps, Match, Offset, Time);
            Heaps.Upload(Wake, true);
            MenuWake = Showcase;
        }
        if (Motion)
            SnakeArt::Spindrift(Wind, Time, Climate.Wetness, Match, Offset, View->GetActorRotation());
    }
    else
    {
        Feed = SnakeArt::Feeding(Biome, Match, Time);
        SnakeArt::Reptile(Biome, Match, Time, Feed, Skin, Detail);
    }
    Wind.Upload(Dust, true);
    const bool VisibleFruit = Match.Phase != FSnakeMatch::EPhase::Won;
    if (VisibleFruit)
    {
        FVector P = FSnakeMatch::Point(Match.Food);
        double Scale = 1.;
        if (Showcase)
            P = Sandy ? FVector(-6, 127, 0) : FVector(-65, 47, 0);
        else if (Sandy)
            P = Pose.Fruit(P);
        else
        {
            // Центр плода движется между челюстями, затем уходит за глотку.
            const double T = Feed.Intake;
            Scale = 1 - .49 * FMath::SmoothStep(0., .48, T) - .51 * FMath::SmoothStep(.48, 1., T);
            const FVector Target = Feed.Center - Feed.Back * (22 - 31 * T) - FVector::UpVector * (2 + 22 * Scale);
            P = FMath::Lerp(P, Target, FMath::SmoothStep(0., .51, T));
        }
        if (Sandy)
            Scale = (Showcase ? .59 : .8) * (1 - .97 * FMath::SmoothStep(.46, 1., Pose.Intake));
        Scale *= FMath::SmoothStep(0., .23, Match.BiteAge);
        // Геометрия и песчинки постоянны для данного вида. Перемещаем компонент целиком.
        if (LoadedFruit != FruitKind)
        {
            FSurface Mesh;
            SnakeArt::Fruit(FruitKind, Biome, Mesh);
            Fruits::Upload(Mesh, Produce, Fruits::Catalog[Biome][FruitKind], Sandy);
            LoadedFruit = FruitKind;
        }
        const FQuat Rotation = FRotator(6 * sin(Time * 2.6), Time * 31, 7 * cos(Time * 2)).Quaternion();
        const FVector Bob(0, 0, (4 + 3 * sin(Time * 3.8)) * Scale);
        Produce->SetWorldTransform(FTransform(Rotation, P + Offset + Bob, FVector(FMath::Max(.001, Scale))));
        Produce->SetVisibility(Scale > .001);
        // У кистей ягод центр смещён, а узкая ось не отражает размер всей грозди.
        // Поворачиваем основание вместе с плодом и сохраняем площадь его проекции.
        const FBox &Bounds = Produce->GetProcMeshSection(0)->SectionLocalBox;
        const FVector Extent = Bounds.GetExtent();
        const FVector Center = Bounds.GetCenter();
        const FVector Base =
            Produce->GetComponentTransform().TransformPosition({Center.X, Center.Y, Bounds.Min.Z});
        const double Radius = Scale * FMath::Sqrt(Extent.X * Extent.Y);
        Climate.FruitContact(Base, Radius, LightRay);
    }
    else
    {
        Produce->SetVisibility(false);
        Climate.FruitContact(FVector::ZeroVector, 0, FVector::ZeroVector);
    }
    const int FirstWing = Detail.Points.Num();
    if (!Sandy && Motion && !Climate.Raining())
        SnakeArt::Wildlife(Biome, Time, Detail, Fireflies);
    if (Showcase)
        for (int I = FirstWing; I < Detail.Points.Num(); I++)
            Detail.Points[I] -= Offset;
    Skin.Upload(Body, true, !Sandy);
    Detail.Upload(Eyes, true);
    Fireflies.Upload(Glow, true);
}
void FHabitat::Burst(FVector P)
{
    if (Biome == Biomes::Dunes)
        return;
    auto *Shape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (!Shape)
        return;
    for (int I = 0; I < 12; I++)
    {
        auto *Chip = View->GetWorld()->SpawnActor<AStaticMeshActor>();
        auto *M = Chip->GetStaticMeshComponent();
        M->SetMobility(EComponentMobility::Movable);
        M->SetStaticMesh(Shape);
        M->SetMaterial(0, Glow->GetMaterial(0));
        double A = 2 * PI * I / 12;
        FVector Out(cos(A), sin(A), 0);
        Chip->SetActorLocation(P + Out * 14 + FVector(0, 0, 18));
        Chip->SetActorScale3D(FVector(.027));
        M->SetCollisionProfileName(TEXT("PhysicsActor"));
        M->SetSimulatePhysics(true);
        M->SetPhysicsLinearVelocity(Out * FMath::RandRange(60, 145) + FVector(0, 0, FMath::RandRange(80, 255)));
        Chip->SetLifeSpan(.69f);
    }
}
