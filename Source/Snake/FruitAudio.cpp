// Звуки мякоти и разлёта сока. Заранее загружаем только сухие и мокрые
// варианты текущего мира, чтобы не читать файлы в момент укуса.
#include "SnakeMode.h"
#include "FruitCatalog.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

namespace
{
USoundWave *FruitClip(Fruits::Kind Kind, bool Wet)
{
    // Имена соответствуют Fruits::Kind и именам файлов из Tools/fruit_audio.py.
    static constexpr const TCHAR *Names[] = {
        TEXT("Apple"),      TEXT("Pear"),         TEXT("Strawberry"),  TEXT("Orange"),     TEXT("Plum"),
        TEXT("Grapes"),     TEXT("Cherry"),       TEXT("Raspberry"),   TEXT("Blackberry"), TEXT("PricklyPear"),
        TEXT("Pitaya"),     TEXT("Pomegranate"),  TEXT("Fig"),         TEXT("Apricot"),    TEXT("Barrel"),
        TEXT("Cloudberry"), TEXT("Bilberry"),     TEXT("Lingonberry"), TEXT("Cranberry"),  TEXT("Rowan"),
        TEXT("Buckthorn"),  TEXT("Crowberry"),    TEXT("Dates"),       TEXT("Melon"),      TEXT("Jujube"),
        TEXT("Watermelon"), TEXT("GoldenDates"),  TEXT("Kiwano"),      TEXT("Sievers"),    TEXT("Hawthorn"),
        TEXT("Barberry"),   TEXT("MeyerCurrant"), TEXT("WildApricot"), TEXT("WildRowan"),  TEXT("Nedzvetsky")};
    static_assert(UE_ARRAY_COUNT(Names) == int(Fruits::Kind::Nedzvetsky) + 1);
    const FString Key = FString(Names[int(Kind)]) + (Wet ? TEXT("Wet") : TEXT("Dry"));
    auto *Clip = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Sounds/Fruit/%s.%s"), *Key, *Key));
    if (!Clip)
        UE_LOG(LogTemp, Error, TEXT("Missing fruit clip %s"), *Key);
    return Clip;
}
} // namespace

void ASnakeHUD::LoadFruitAudio()
{
    FruitClips.Reset();
    for (auto Kind : Fruits::Catalog[Scene.Biome])
    {
        FruitClips.Add(FruitClip(Kind, false));
        FruitClips.Add(FruitClip(Kind, true));
    }
}

void ASnakeHUD::BiteSound()
{
    const float Gain = Profile.Effect(FSnakeProfile::FruitFX) * .085f;
    if (Gain <= 0)
        return;
    const int Index = (Match.Extra.At(Match.Cells[0] + Match.Direction) ? Scene.ExtraKind : Scene.FruitKind) * 2 +
                      (Scene.Climate.Wetness >= .5f ? 1 : 0);
    if (!FruitClips.IsValidIndex(Index) || !FruitClips[Index])
        return;
    BiteChannels.RemoveAll([](const TObjectPtr<UAudioComponent> &Voice) { return !IsValid(Voice.Get()); });
    if (auto *Voice = UGameplayStatics::SpawnSound2D(this, FruitClips[Index], Gain))
        BiteChannels.Add(Voice);
}

#if !UE_BUILD_SHIPPING
/// Проверяет наличие двух уникальных стереомиксов на каждый вид в упакованной игре.
void VerifyFruitAudio()
{
    TSet<USoundWave *> Clips;
    for (const auto &World : Fruits::Catalog)
        for (auto Kind : World)
            for (bool Wet : {false, true})
            {
                auto *Clip = FruitClip(Kind, Wet);
                check(Clip && !Clip->bLooping && Clip->NumChannels == 2 && Clip->Duration > .45 &&
                      Clip->Duration < 1.);
                Clips.Add(Clip);
            }
    check(Clips.Num() == 2 * Fruits::Count * Biomes::Count);
    UE_LOG(LogTemp, Display, TEXT("Fruit audio passed: %d stereo clips"), Clips.Num());
}
#endif
