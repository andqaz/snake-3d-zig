// Атласы объёмного интерфейса Unreal Canvas. Привязывает значки к пунктам меню и сценам.
// Разметка текстур описана в Tools/hud_icons.py и Tools/title_snake.py.
#include "SnakeMode.h"
#include "Engine/Texture2D.h"
#include "Engine/Canvas.h"

void ASnakeHUD::LoadEmblems()
{
    Relief = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Relief.Relief"));
    if (!Relief)
        UE_LOG(LogTemp, Error, TEXT("Missing Snake interface atlas"));
    for (int I = 0; I < Biomes::Count; ++I)
    {
        const FString Path = FString::Printf(TEXT("/Game/UI/Coil%d.Coil%d"), I, I);
        auto *Sheet = LoadObject<UTexture2D>(nullptr, *Path);
        if (!Sheet)
            UE_LOG(LogTemp, Error, TEXT("Missing Snake title %s"), *Path);
        Coils.Add(Sheet);
    }
}

void ASnakeHUD::Wordmark(float X, float Y, float S)
{
    const int World = Scene.Biome;
    if (!Relief || !Coils.IsValidIndex(World) || !Coils[World])
    {
        Text(TEXT("SNAKE"), X, Y, 126 * S, FColor::White, true);
        return;
    }
    // Кадры идут по игровым часам, поэтому длительность цикла не зависит от частоты монитора.
    constexpr int Side = 8;
    const int Frame = int(FMath::Fmod(Clock, 2.) * 32);
    DrawTexture(Relief, X + 105 * S, Y - 64 * S, 384 * S, 132 * S, 0, .25f + .125f * World, .75f, .125f);
    DrawTexture(Coils[World], X - 9 * S, Y - 69 * S, 135 * S, 135 * S, (Frame % Side) / 8.f, (Frame / Side) / 8.f,
                .125f, .125f);
}

void ASnakeHUD::Badge(int Index, float X, float Y, float Size)
{
    if (Relief)
        DrawTexture(Relief, X - Size * .5f, Y - Size * .5f, Size, Size, (Index % 8) / 8.f, (Index / 8) / 16.f,
                    .125f, .0625f);
}

void ASnakeHUD::Icon(int Id, float X, float Y, float S)
{
    int Index = 0;
    switch (Id)
    {
    case ConfigureRound:
    case Start:
    case Resume:
        break;
    case FSnakeProfile::World:
        Index = Scene.Biome == Biomes::Steppe ? 25 : 1 + Scene.Biome;
        break;
    case FSnakeProfile::Weather:
        Index = 5 + Scene.Climate.Current();
        break;
    case FSnakeProfile::Speed:
        Index = 9;
        break;
    case FSnakeProfile::Bombs:
        Index = 26;
        break;
    case FSnakeProfile::WallFX:
    case FSnakeProfile::Obstacles:
        Index = 10;
        break;
    case FSnakeProfile::RecordFX:
    case Board:
        Index = 11;
        break;
    case Settings:
        Index = 12;
        break;
    case Exit:
        Index = 13;
        break;
    case Back:
        Index = 14;
        break;
    case Home:
        Index = 15;
        break;
    case DaySettings:
        Index = 5;
        break;
    case Video:
        Index = 16;
        break;
    case FSnakeProfile::FruitFX:
        Index = 21;
        break;
    case FSnakeProfile::Hiss: {
        const int World = Scene.Biome == Biomes::Dunes ? Biomes::Grove : Scene.Biome;
        if (Coils.IsValidIndex(World) && Coils[World])
        {
            const int Frame = int(FMath::Fmod(Clock, 2.) * 32);
            DrawTexture(Coils[World], X - 19 * S, Y - 19 * S, 38 * S, 38 * S, (Frame % 8) / 8.f, (Frame / 8) / 8.f,
                        .125f, .125f);
        }
        return;
    }
    case FSnakeProfile::MenuFX:
        Index = 19;
        break;
    case FSnakeProfile::DefeatFX:
        Index = 13;
        break;
    case FSnakeProfile::AllSound:
    case Sound:
        Index = 17;
        break;
    case FSnakeProfile::Effects:
        Index = 18;
        break;
    case Input:
        Index = 19;
        break;
    case Locale:
        Index = 20;
        break;
    case FSnakeProfile::Music:
        Index = 23;
        break;
    case FSnakeProfile::Ambience:
        Index = 24;
        break;
    case FSnakeProfile::Nature:
        Index = 1;
        break;
    default:
        return;
    }
    Badge(Index, X, Y, 35 * S);
}
