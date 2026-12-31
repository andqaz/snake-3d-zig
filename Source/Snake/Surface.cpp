// Параметрические поверхности и динамическая загрузка буферов в Unreal.
#include "Surface.h"
int FSurface::Vertex(FVector P, FVector N, FVector2D Tex, FColor C, FVector Tangent)
{
    Normals.Add(N);
    UV.Add(Tex);
    Tangents.Emplace(Tangent, false);
    Colors.Add(FLinearColor::FromSRGBColor(C).ToFColor(false));
    return Points.Add(P);
}
void FSurface::Strip(int Start, int Width)
{
    for (int I = Start; I < Start + Width - 1; I++)
        Indices.Append({I, I + Width, I + 1, I + 1, I + Width, I + Width + 1});
}
void FSurface::Oval(FVector Center, FVector Size, FColor C, int Steps, FRotator R)
{
    const FQuat Rotation = R.Quaternion();
    for (int J = 0; J <= Steps / 2; J++)
    {
        int Start = Points.Num();
        double V = 2. * J / Steps, B = PI * (V - .5);
        for (int I = 0; I <= Steps; I++)
        {
            double U = double(I) / Steps, A = 2 * PI * U;
            FVector D(cos(B) * cos(A), cos(B) * sin(A), sin(B));
            Vertex(Center + Rotation.RotateVector(D * Size), Rotation.RotateVector((D / Size).GetSafeNormal()),
                   {U, V}, C, Rotation.RotateVector({-sin(A), cos(A), 0}));
        }
        if (J)
            Strip(Start - Steps - 1, Steps + 1);
    }
}
void FSurface::Upload(UProceduralMeshComponent *Target, bool Dynamic, bool TrackDeformation)
{
    if (!Points.Num())
    {
        if (Target->GetNumSections())
            Target->ClearAllMeshSections();
        return;
    }
    auto *Section = Target->GetProcMeshSection(0);
    const bool Reuse =
        Dynamic && Section && Section->ProcVertexBuffer.Num() == Points.Num() &&
        Section->ProcIndexBuffer.Num() == Indices.Num() &&
        FMemory::Memcmp(Section->ProcIndexBuffer.GetData(), Indices.GetData(), Indices.Num() * sizeof(int32)) == 0;
    TArray<FVector2D> PreviousXY, PreviousZ;
    if (TrackDeformation && Section)
    {
        // Нумерация колец идёт от головы. При росте новые вершины появляются только в хвосте.
        const auto &Old = Section->ProcVertexBuffer;
        PreviousXY.SetNumZeroed(Points.Num());
        PreviousZ.SetNumZeroed(Points.Num());
        for (int I = 0; I < FMath::Min(Points.Num(), Old.Num()); ++I)
        {
            if (!UV[I].Equals(Old[I].UV0, .0001))
                continue;
            const FVector Delta = Old[I].Position - Points[I];
            if (Delta.SizeSquared() > FMath::Square(45.))
                continue;
            PreviousXY[I] = {Delta.X, Delta.Y};
            PreviousZ[I].X = Delta.Z;
        }
    }
    if (Reuse)
        Target->UpdateMeshSection(0, Points, Normals, UV, PreviousXY, PreviousZ, {}, Colors, Tangents);
    else
        Target->CreateMeshSection(0, Points, Indices, Normals, UV, PreviousXY, PreviousZ, {}, Colors, Tangents,
                                  false);
}
