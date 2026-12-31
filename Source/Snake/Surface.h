// Буфер процедурной геометрии с касательными для рельефных материалов Unreal.
#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

/// Накапливает одну секцию материала. Цвета задаются в sRGB.
struct FSurface
{
    TArray<FVector> Points, Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    /// Добавляет вершину и возвращает её индекс.
    int Vertex(FVector P, FVector N, FVector2D Tex, FColor C, FVector Tangent = FVector::ForwardVector);
    /// Соединяет соседние ряды сетки по начальному индексу и ширине.
    void Strip(int Start, int Width);
    /// Добавляет эллипсоид с заданными полуосями и ориентацией.
    void Oval(FVector Center, FVector Size, FColor C, int Steps = 12, FRotator R = FRotator::ZeroRotator);
    /// Загружает сетку на GPU с повторным использованием буферов одинаковой топологии.
    /// TrackDeformation передаёт смещение к предыдущему кадру через UV1 и UV2 материала кожи.
    void Upload(UProceduralMeshComponent *Target, bool Dynamic = false, bool TrackDeformation = false);
};
