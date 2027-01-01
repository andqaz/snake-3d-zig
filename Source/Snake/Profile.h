// Локальный профиль игрока. Диапазоны настроек общие для меню и загрузки с диска.
#pragma once
#include "CoreMinimal.h"
#include "Biomes.h"
#include "InputCoreTypes.h"

/// Локальная дата первого хода и активное время одной партии без пауз.
struct FSnakeRun
{
    FDateTime Started;
    double Seconds = 0;
    int World = 0;
    int Score = 0;
};

/// Состояние параметров и статистики, сохраняемое отдельно от симуляции.
struct FSnakeProfile
{
    enum Option
    {
        World,
        Speed,
        Shadows,
        Reflections,
        Indirect,
        Resolution,
        AntiAlias,
        VSync,
        Limit,
        Camera,
        Motion,
        Music,
        Effects,
        Scheme,
        Buffer,
        Weather,
        Ambience,
        Nature,
        Obstacles,
        AutoGraphics,
        TimeOfDay,
        DayCycle,
        CycleLength,
        AllSound,
        Hiss,
        FruitFX,
        WallFX,
        MenuFX,
        RecordFX,
        DefeatFX,
        MusicOn,
        EffectsOn,
        NatureOn,
        RainOn,
        Bombs,
        Count
    };
    int Values[Count] = {0, 1, 3, 3, 3, 5, 1, 1, 2, 3, 1, 4, 7, 0, 1, 4, 5, 5,
                         0, 1, 1, 0, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0};
    static constexpr int Max[Count] = {Biomes::Count - 1,
                                       2,
                                       3,
                                       3,
                                       3,
                                       5,
                                       3,
                                       1,
                                       4,
                                       3,
                                       1,
                                       10,
                                       10,
                                       3,
                                       1,
                                       4,
                                       10,
                                       10,
                                       1,
                                       1,
                                       3,
                                       1,
                                       4,
                                       1,
                                       1,
                                       1,
                                       1,
                                       1,
                                       1,
                                       1,
                                       1,
                                       1,
                                       1,
                                       1,
                                       1};
    /// Возвращает выключатель для регулятора громкости либо Count для остальных строк.
    static Option AudioSwitch(int Id)
    {
        switch (Id)
        {
        case Music:
            return MusicOn;
        case Effects:
            return EffectsOn;
        case Nature:
            return NatureOn;
        case Ambience:
            return RainOn;
        default:
            return Count;
        }
    }
    /// Уровень канала от 0 до 10 с учётом общего выключателя, не меняет сохранённое значение.
    int Level(Option Volume) const
    {
        const Option Switch = AudioSwitch(Volume);
        return Switch != Count && Values[AllSound] && Values[Switch] ? Values[Volume] : 0;
    }
    /// Уровень игрового эффекта с учётом его индивидуального переключателя.
    int Effect(Option Group) const
    {
        return Values[Group] ? Level(Effects) : 0;
    }
    FString Language, GraphicsDevice;
    /// Измеряет производительность на новом устройстве. Возвращает признак изменения профиля.
    bool DetectGraphics();
    int Best[Biomes::Count] = {}, Games = 0, Fruits = 0;
    static constexpr int HistorySize = 5;
    double PlayedSeconds = 0;
    FSnakeRun BestRun[Biomes::Count];
    TArray<FSnakeRun> Recent;
    /// Учитывает шаг игрового таймера. Возвращает необходимость записи контрольной точки.
    bool TrackRound(int Biome, int Score, double Before, double Elapsed);
    FKey Custom[4] = {EKeys::W, EKeys::S, EKeys::A, EKeys::D};
    /// Загружает и проверяет профиль из пользовательского каталога Unreal.
    void Load();
    /// Сбрасывает текущие значения и статистику на диск.
    void Save() const;
    /// Применяет параметры рендера и ограничения кадров в игровом потоке.
    void Graphics() const;
    /// Возвращает наибольший результат всех миров.
    int Record() const
    {
        int Highest = 0;
        for (int Value : Best)
            Highest = FMath::Max(Highest, Value);
        return Highest;
    }

private:
    bool OwnsBest = false;
};
