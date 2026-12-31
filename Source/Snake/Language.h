// Загрузка упакованного словаря для всех экранов Snake. Язык хранится в профиле по коду.
#pragma once
#include "CoreMinimal.h"
/// Переводит статические подписи и хранит названия языков в оригинальном написании.
struct FSnakeLanguage
{
    TArray<FString> Codes, Names;
    TMap<FString, TArray<FString>> Rows;
    int Current = 0;
    /// Возвращает false, если нужно подтвердить язык системы на первом экране.
    bool Load(const FString &Saved);
    /// Возвращает перевод либо исходную строку для чисел, кодов клавиш и названий.
    const FString &Translate(const FString &Source) const;
};
