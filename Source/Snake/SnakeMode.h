// Режим одиночной игры без стандартной пешки. HUD управляет локальной партией.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Habitat.h"
#include "Profile.h"
#include "Language.h"
#include "SwipeGesture.h"
#include "SnakeMode.generated.h"

/// Создаёт режим с собственной камерой и интерфейсом.
UCLASS()
class ASnakeMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    /// Подключает игровой HUD и отключает создание пешки.
    ASnakeMode();
};

/// Связывает клавиатуру, симуляцию и сцену.
UCLASS()
class ASnakeHUD : public AHUD
{
    GENERATED_BODY()
public:
    /// Создаёт террариум после загрузки мира.
    virtual void BeginPlay() override;
    /// Сохраняет неполную партию при штатном закрытии окна.
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    /// Рисует счёт и меню при остановленной партии.
    virtual void DrawHUD() override;

private:
    FHabitat Scene;
    FSnakeMatch Match;
    FSnakeMatch::EPhase Previous = FSnakeMatch::EPhase::Ready;
    enum class Page
    {
        Home,
        NewGame,
        Play,
        Pause,
        Options,
        Graphics,
        Lighting,
        Audio,
        Keys,
        Language,
        Records,
        Result
    };
    enum Action
    {
        Start = 100,
        ConfigureRound,
        Resume,
        Board,
        Settings,
        Video,
        DaySettings,
        Sound,
        Input,
        Locale,
        Back,
        Home,
        Exit,
        Rebind
    };
    struct Row
    {
        FString Label;
        int Id;
        FString Value;
    };
    FSnakeProfile Profile;
    FString ProjectVersion;
    FSnakeLanguage Languages;
    bool FirstLanguage = false;
    void LanguagePanel();
    void SelectLanguage();
    /** Воспроизводит звук предмета текущего мира через переключатели эффектов и поражения. */
    void PickupSound(const TCHAR *Suffix, bool Blast = false, float Pitch = 1.f);
    void WallSound(bool Rising);
    UPROPERTY()
    TObjectPtr<class UAudioComponent> WallChannel;
    Page Screen = Page::Home;
    TArray<Row> Rows;
    FString Heading;
    int Selection = 0, Capture = -1, RoundBest = 0;
    bool Paused = false, NewRecord = false;
    double Clock = 0, Opened = 0, RecordTime = -10;
    // Жест начинается только при новом касании на игровом поле.
    FSwipeGesture Gesture;
    bool MenuHovered = false;
    /** Возвращает общие границы отрисовки и обработки нажатия в координатах Canvas. */
    FBox2D PauseBounds() const;
    /** Рисует кнопку открытия меню в палитре мира только во время партии. */
    void DrawPauseButton();
    FVector2D Cursor{-1, -1};
    UPROPERTY()
    TObjectPtr<class UAudioComponent> Track;
    UPROPERTY()
    TObjectPtr<class UAudioComponent> RainLoop;
    UPROPERTY()
    TObjectPtr<class UAudioComponent> NatureLoop;
    int SoundWorld = INDEX_NONE;
    TArray<int32> Queues[Biomes::Count];
    int LastSong[Biomes::Count] = {-1, -1, -1, -1, -1};
    UPROPERTY()
    TArray<TObjectPtr<class USoundWave>> FruitClips;
    UPROPERTY()
    TArray<TObjectPtr<UAudioComponent>> BiteChannels;
    /// Подготавливает пары звуков для сухой и мокрой поверхности при входе в мир.
    void LoadFruitAudio();
    /// Запускает стереомикс сжатия мякоти и разлёта капель текущего плода.
    void BiteSound();
    void SyncWorldAudio();
    /// Согласует громкость дождя и звуков локации с текущей погодой.
    /// Согласует фон с осадками. При перезапуске используется короткий переход.
    void SyncClimateAudio(bool NewRound = false);
    void SongFinished(UAudioComponent *Finished);
    int NextSong(int World);
    void Cue(const TCHAR *Name, FSnakeProfile::Option Category = FSnakeProfile::MenuFX);
    UPROPERTY()
    TObjectPtr<USoundWave> HissClip;
    UPROPERTY()
    TObjectPtr<UAudioComponent> HissChannel;
    FRandomStream VoiceRandom;
    double HissDelay = 0;
    /// Отсчитывает игровой интервал и запускает шипение вдали от укуса или подъёма стены.
    void UpdateHiss(double Dt);
    void Apply();
    void Open(Page Next);
    void Choose(int Step);
    void Return();
    void BuildRows();
    void StartRound();
    void Simulate(double Dt);
    void Verify();
    /// Проверяет свет и деформацию модели по номеру кадра тестовой серии.
    void VerifyLighting(int Tick);
    /// Проверяет брызги и высыхание на заданном кадре тестовой серии.
    void VerifyJuice(int Frame);
    void VerifyPlayback();
    void VerifyPerformance(double FrameStart, double SceneMs);
    void Text(const FString &Value, float X, float Y, float Size, FColor Tint, bool Bold = false,
              bool Center = false, float Limit = 0, bool Right = false);
    TArray<float> Focus;
    int Held = -1;
    void Tile(float X, float Y, float W, float H, float Radius, FLinearColor Color);
    UPROPERTY()
    TObjectPtr<class UTexture2D> Relief;
    UPROPERTY()
    TArray<TObjectPtr<class UTexture2D>> Coils;
    void LoadEmblems();
    void Badge(int Index, float X, float Y, float Size);
    void Icon(int Id, float X, float Y, float S);
    void Wordmark(float X, float Y, float S);
    void Buttons(float X, float Y, float Width, float Height, float Scale);
    void ScoreBar(float X, float Y, float Scale);
    void RecordsPanel(float Scale);
    void ResultFX(float Scale);
    UPROPERTY()
    TObjectPtr<class UTexture2D> SparkTexture;
    UPROPERTY()
    TArray<TObjectPtr<USoundWave>> SalvoClips;
    UPROPERTY()
    TArray<TObjectPtr<UAudioComponent>> SalvoChannels;
    double PreviousSalvoTime = -1;
    /** Загружает свист и три типа залпов до первой партии. */
    void LoadSalvoAudio();
    /** Запускает пересечённые за кадр звуковые события однократно. */
    void UpdateSalvoAudio(double Age);
    /** Проверяет причину завершения раунда и длительность салюта. */
    bool Celebrating() const;
    /** Рисует залпы справа от границы панели в экранных координатах. */
    void Fireworks(float PanelRight);
    /** Число строк на колонку для общей геометрии отрисовки и касаний. */
    int MenuRows() const;
    /** Горизонтальный отступ от выреза экрана телефона в единицах Canvas. */
    float SideInset(float Scale) const;
    void Layout(float &X, float &Y, float &W, float &H, float &S) const;
    /** Читает общий указатель для меню и панели языков, включая отпускание пальца. */
    bool ReadPointer(float &X, float &Y, bool &Pressed, bool &Released);
    /** Преобразует свайп в очередной поворот, короткое касание ставит игру на паузу. */
    void Swipe();
    void Controls();
    void Overlay();
};
