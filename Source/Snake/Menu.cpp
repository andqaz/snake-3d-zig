// Состав страниц и действия меню. И клавиатура, и мышь используют одну таблицу строк.
#include "SnakeMode.h"
#include "FruitCatalog.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
using Opt = FSnakeProfile;
namespace
{
const TCHAR *Skies[] = {TEXT("Ясно"), TEXT("Дождь"), TEXT("Лёгкий туман"), TEXT("Дождь и туман"), TEXT("Авто")};

const TCHAR *Phases[] = {TEXT("Утро"), TEXT("День"), TEXT("Вечер"), TEXT("Ночь")};
const TCHAR *Quality[] = {TEXT("Низкое"), TEXT("Среднее"), TEXT("Высокое"), TEXT("Эпическое")};
const TCHAR *Toggle[] = {TEXT("Выкл."), TEXT("Вкл.")};
const TCHAR *Speed[] = {TEXT("Спокойно"), TEXT("Обычно"), TEXT("Быстро")};
const TCHAR *AA[] = {TEXT("Выкл."), TEXT("FXAA"), TEXT("TAA"), TEXT("TSR")};
const TCHAR *FPS[] = {TEXT("30"), TEXT("60"), TEXT("90"), TEXT("120"), TEXT("Без лимита")};
const TCHAR *Camera[] = {TEXT("Наклонная"), TEXT("Обычная"), TEXT("Сверху"), TEXT("Кинематографическая")};
const TCHAR *Schemes[] = {TEXT("Стрелки + WASD"), TEXT("Стрелки"), TEXT("WASD"), TEXT("Свои клавиши")};
const TCHAR *Directions[] = {TEXT("Вверх"), TEXT("Вниз"), TEXT("Влево"), TEXT("Вправо")};
} // namespace
void ASnakeHUD::BuildRows()
{
    Rows.Reset();
    auto Add = [&](const TCHAR *Name, int Id, FString Value = FString()) { Rows.Add(Row{Name, Id, Value}); };
    auto Option = [&](const TCHAR *Name, Opt::Option Id, const TCHAR *const *Labels) {
        Add(Name, Id, Labels[Profile.Values[Id]]);
    };
    auto Percent = [&](const TCHAR *Name, Opt::Option Id, int Offset = 0) {
        const auto Switch = Opt::AudioSwitch(Id);
        if (Switch != Opt::Count && (!Profile.Values[Switch] || Profile.Values[Id] == 0))
            Add(Name, Id, Toggle[0]);
        else
            Add(Name, Id, FString::Printf(TEXT("%d %%"), Offset + Profile.Values[Id] * 10));
    };
    switch (Screen)
    {
    case Page::Play:
        return;
    case Page::Home:
        Heading = TEXT("SNAKE");
        Add(TEXT("Новая игра"), ConfigureRound);
        Add(TEXT("Рекорды"), Board);
        Add(TEXT("Настройки"), Settings);
        Add(TEXT("Выйти"), Exit);
        return;
    case Page::NewGame:
        Heading = TEXT("Новая игра");
        Add(TEXT("Играть"), Start);
        Option(TEXT("Мир"), Opt::World, Biomes::Names);
        Option(TEXT("Погода"), Opt::Weather, Skies);
        Option(TEXT("Скорость"), Opt::Speed, Speed);
        Option(TEXT("Препятствия"), Opt::Obstacles, Toggle);
        Add(TEXT("Время суток"), DaySettings,
            Profile.Values[Opt::DayCycle] ? TEXT("Авто") : Phases[Profile.Values[Opt::TimeOfDay]]);
        Option(TEXT("Бомбы"), Opt::Bombs, Toggle);
        break;
    case Page::Pause:
        Heading = TEXT("Пауза");
        Add(TEXT("Продолжить"), Resume);
        Option(TEXT("Погода"), Opt::Weather, Skies);
        Add(TEXT("Заново"), Start);
        Add(TEXT("Настройки"), Settings);
        Add(TEXT("Главное меню"), Home);
        return;
    case Page::Result:
        Heading = Match.Phase == FSnakeMatch::EPhase::Won ? TEXT("Победа") : TEXT("Игра окончена");
        Add(TEXT("Ещё раз"), Start);
        Add(TEXT("Рекорды"), Board);
        Add(TEXT("Главное меню"), Home);
        return;
    case Page::Options:
        Heading = TEXT("Настройки");
        Add(TEXT("Графика"), Video);
        Add(TEXT("Звук"), Sound);
        Add(TEXT("Управление"), Input);
        Add(TEXT("Язык"), Locale, Languages.Names[Languages.Current]);
        break;
    case Page::Lighting:
        Heading = TEXT("Время суток");
        Option(TEXT("Смена суток"), Opt::DayCycle, Toggle);
        Option(Profile.Values[Opt::DayCycle] ? TEXT("Начало") : TEXT("Время суток"), Opt::TimeOfDay, Phases);
        Add(TEXT("Цикл, мин"), Opt::CycleLength,
            FString::FromInt(FDaylight::Minutes[Profile.Values[Opt::CycleLength]]));
        break;
    case Page::Graphics:
        Heading = TEXT("Графика");
        Option(TEXT("Авто"), Opt::AutoGraphics, Toggle);
        Option(TEXT("Тени"), Opt::Shadows, Quality);
        Option(TEXT("Отражения"), Opt::Reflections, Quality);
        Option(TEXT("Освещение"), Opt::Indirect, Quality);
        Percent(TEXT("Масштаб"), Opt::Resolution, 50);
        Option(TEXT("Сглаживание"), Opt::AntiAlias, AA);
        Option(TEXT("Вертик. синхр."), Opt::VSync, Toggle);
        Option(TEXT("Лимит кадров"), Opt::Limit, FPS);
        Option(TEXT("Камера"), Opt::Camera, Camera);
        Option(TEXT("Движение среды"), Opt::Motion, Toggle);
        break;
    case Page::Audio:
        Heading = TEXT("Звук");
        Option(TEXT("Все звуки"), Opt::AllSound, Toggle);
        Percent(TEXT("Музыка"), Opt::Music);
        Percent(TEXT("Эффекты"), Opt::Effects);
        Percent(TEXT("Окружение"), Opt::Nature);
        Percent(TEXT("Дождь"), Opt::Ambience);
        Option(TEXT("Шипение"), Opt::Hiss, Toggle);
        Option(TEXT("Укусы и брызги"), Opt::FruitFX, Toggle);
        Option(TEXT("Препятствия"), Opt::WallFX, Toggle);
        Option(TEXT("Кнопки"), Opt::MenuFX, Toggle);
        Option(TEXT("Рекорды"), Opt::RecordFX, Toggle);
        Option(TEXT("Игра окончена"), Opt::DefeatFX, Toggle);
        break;
    case Page::Keys:
        Heading = TEXT("Управление");
        Option(TEXT("Клавиатура"), Opt::Scheme, Schemes);
        for (int I = 0; I < 4; I++)
            Add(Directions[I], Rebind + I,
                Capture == I ? TEXT("Нажмите клавишу") : Profile.Custom[I].GetDisplayName().ToString());
        Add(TEXT("Очередь"), Opt::Buffer, Profile.Values[Opt::Buffer] ? TEXT("2 поворота") : TEXT("1 поворот"));
        break;
    case Page::Language:
        Heading = TEXT("Выберите язык");
        return;
    case Page::Records:
        Heading = TEXT("Рекорды");
        break;
    }
    Add(TEXT("Назад"), Back);
}
void ASnakeHUD::Open(Page Next)
{
    const bool Stop = Next == Page::Home || (Next == Page::Play && Match.Phase == FSnakeMatch::EPhase::Ready) ||
                      Next == Page::Result;
    auto SyncEffect = [Stop, Next](TObjectPtr<UAudioComponent> &Channel) {
        if (!IsValid(Channel.Get()))
            return;
        if (Stop)
        {
            Channel->Stop();
            Channel = nullptr;
        }
        else
            Channel->SetPaused(Next != Page::Play);
    };
    for (auto &Voice : SalvoChannels)
        if (IsValid(Voice.Get()) && Voice->IsPlaying())
            Voice->FadeOut(.08f, 0);
    SalvoChannels.Reset();
    PreviousSalvoTime = -1;
    SyncEffect(WallChannel);
    SyncEffect(HissChannel);
    for (auto &Voice : BiteChannels)
        SyncEffect(Voice);
    if (Stop)
        BiteChannels.Reset();
    Screen = Next;
    Held = -1;
    Focus.Reset();
    Opened = Clock;
    Selection = Next == Page::Language ? Languages.Current : 0;
    Capture = -1;
    TrackingSwipe = false;
    MenuHovered = false;
    PlayerOwner->bShowMouseCursor = true;
    if (Screen == Page::Home || (Screen == Page::Records && !Paused))
    {
        Scene.Juice.Reset();
        Match = FSnakeMatch();
        // В портретном ракурсе тело продолжается за краем кадра, не возвращаясь за головой.
        Match.Cells.SetNum(10);
        for (int I = 0; I < Match.Cells.Num(); I++)
            Match.Cells[I] = {1 - I, 0};
        Paused = false;
        Scene.FruitKind = Profile.Games % Fruits::Count;
    }
    Scene.Showcase = !Paused && Screen != Page::Play && Screen != Page::Result;
    BuildRows();
}
void ASnakeHUD::Return()
{
    Capture = -1;
    if (Screen == Page::Language && FirstLanguage)
    {
        SelectLanguage();
        return;
    }
    if (Screen == Page::Play)
    {
        if (Match.Phase == FSnakeMatch::EPhase::Dead || Match.Phase == FSnakeMatch::EPhase::Won)
            return;
        if (Match.Elapsed > 0)
            Profile.Save();
        Previous = Match.Phase;
        Match.Phase = FSnakeMatch::EPhase::Pause;
        Paused = true;
        Open(Page::Pause);
    }
    else if (Screen == Page::Pause)
    {
        Match.Phase = Previous;
        Paused = false;
        Open(Page::Play);
    }
    else if (Screen == Page::Lighting)
    {
        Open(Page::NewGame);
        Selection = Rows.IndexOfByPredicate([](const Row &Entry) { return Entry.Id == DaySettings; });
    }
    else if (Screen == Page::NewGame)
        Open(Page::Home);
    else if (Screen == Page::Options)
        Open(Paused ? Page::Pause : Page::Home);
    else if (Screen == Page::Records || Screen == Page::Result)
        Open(Page::Home);
    else if (Screen == Page::Home)
        Selection = Rows.Num() - 1;
    else
        Open(Page::Options);
}
void ASnakeHUD::Choose(int Step)
{
    if (!Rows.IsValidIndex(Selection))
        return;
    int Id = Rows[Selection].Id;
    if (Id < Opt::Count)
    {
        int N = Opt::Max[Id] + 1;
        int &V = Profile.Values[Id];
        const auto Switch = Opt::AudioSwitch(Id);
        if (Switch != Opt::Count)
        {
            // Нажатие выключает канал без потери уровня, стрелки возвращают регулировку.
            if (!Step)
            {
                Profile.Values[Switch] = !Profile.Values[Switch] || V == 0;
                if (V == 0)
                    V = FSnakeProfile().Values[Id];
            }
            else
            {
                V = FMath::Clamp(V + Step, 0, N - 1);
                Profile.Values[Switch] = 1;
            }
        }
        else if (Id == Opt::Resolution)
            V = FMath::Clamp(V + Step, 0, N - 1);
        else
            V = (V + Step + N) % N;
        if (Id == Opt::AutoGraphics && V)
        {
            Profile.GraphicsDevice.Reset();
            Profile.DetectGraphics();
        }
        if (Id >= Opt::Shadows && Id <= Opt::Resolution)
            Profile.Values[Opt::AutoGraphics] = 0;
        Apply();
        Profile.Save();
        BuildRows();
    }
    else if (Id >= Rebind)
    {
        Capture = Id - Rebind;
        BuildRows();
    }
    else
        switch (Id)
        {
        case ConfigureRound:
            Open(Page::NewGame);
            break;
        case Start:
            StartRound();
            break;
        case Home:
            Open(Page::Home);
            break;
        case Resume:
        case Back:
            Return();
            break;
        case Board:
            Open(Page::Records);
            break;
        case Settings:
            Open(Page::Options);
            break;
        case DaySettings:
            Open(Page::Lighting);
            break;
        case Video:
            Open(Page::Graphics);
            break;
        case Sound:
            Open(Page::Audio);
            break;
        case Input:
            Open(Page::Keys);
            break;
        case Locale:
            Open(Page::Language);
            break;
        case Exit:
            UKismetSystemLibrary::QuitGame(GetWorld(), PlayerOwner, EQuitPreference::Quit, false);
            break;
        }
    Cue(TEXT("Click"));
}
