// Каталог миров для выбора окружения, моделей и хранения рекордов с постоянными индексами.
#pragma once
#include "CoreMinimal.h"
namespace Biomes
{
enum Id
{
    Grove,
    Canyon,
    North,
    Dunes,
    Steppe,
    Count
};
inline constexpr const TCHAR *Names[Count] = {TEXT("Папоротниковая роща"), TEXT("Красный каньон"),
                                              TEXT("Северный сланец"), TEXT("Поющие барханы"),
                                              TEXT("Ковыльная степь")};
} // namespace Biomes
