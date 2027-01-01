// Детерминированный проход меню, сбора плода, гибели и всех миров для отдельного профиля SnakeCheck.
#include "SnakeMode.h"
#include "FruitCatalog.h"
#include "UnrealClient.h"
void ASnakeHUD::Verify()
{
#if !UE_BUILD_SHIPPING
    static int Frame = FParse::Param(FCommandLine::Get(), TEXT("SnakeLightCheck")) ? 3531 : 0;
    if (FParse::Param(FCommandLine::Get(), TEXT("SnakeJuiceCheck")))
    {
        VerifyJuice(Frame++);
        return;
    }
    ++Frame;
    if (Frame >= 3532)
    {
        VerifyLighting(Frame - 3532);
        return;
    }
    if (Frame == 1)
    {
        extern void VerifySnakeRules();
        VerifySnakeRules();
        FSnakeWeather TestWeather;
        TestWeather.Select(FSnakeWeather::Automatic);
        for (const auto Expected :
             {FSnakeWeather::Mist, FSnakeWeather::Showers, FSnakeWeather::Rain, FSnakeWeather::Dry})
        {
            check(!TestWeather.Advance(299.75));
            TestWeather.Select(FSnakeWeather::Automatic);
            check(TestWeather.Advance(.25) && TestWeather.Current() == Expected);
        }
        for (int Round = 0; Round < 32; ++Round)
        {
            const auto Before = TestWeather.Current();
            check(TestWeather.BeginRound() && TestWeather.Current() != Before);
            check(!TestWeather.Advance(299.9));
        }
        for (int Fixed = FSnakeWeather::Dry; Fixed < FSnakeWeather::Automatic; ++Fixed)
        {
            TestWeather.Select(Fixed);
            check(!TestWeather.BeginRound() && TestWeather.Current() == Fixed);
        }
        TestWeather.Select(FSnakeWeather::Rain);
        check(!TestWeather.Advance(900) && TestWeather.Current() == FSnakeWeather::Rain);
        UE_LOG(LogTemp, Display, TEXT("Automatic weather passed"));
        check(Relief && Coils.Num() == Biomes::Count);
        for (const auto &Sheet : Coils)
            check(Sheet);
        UE_LOG(LogTemp, Display, TEXT("HUD atlases passed"));
        // В прямом коридоре проверяем фактическую ширину движущейся сетки.
        for (int Biome = Biomes::Grove; Biome < Biomes::Count; ++Biome)
        {
            if (Biome == Biomes::Dunes)
                continue;
            FSnakeMatch Run;
            Run.Cells = {{0, 0}, {-1, 0}, {-2, 0}, {-3, 0}, {-4, 0}, {-5, 0}, {-6, 0}};
            Run.Food = {6, 4};
            Run.Turn({1, 0});
            for (int Step = 0; Step < 30; ++Step)
            {
                Run.Advance(.04);
                const auto Pose = SnakeArt::Feeding(Biome, Run, Run.Elapsed);
                FSurface Skin, Detail;
                SnakeArt::Reptile(Biome, Run, Run.Elapsed, Pose, Skin, Detail);
                for (auto P : Skin.Points)
                    check(abs(P.X) < FSnakeMatch::Pitch * .5);
            }
        }
        TSet<Fruits::Kind> Seen;
        for (int World = 0; World < Biomes::Count; ++World)
        {
            int Slot = 0;
            for (auto Fruit : Fruits::Catalog[World])
            {
                check(!Seen.Contains(Fruit));
                Seen.Add(Fruit);
                FSurface Mesh;
                SnakeArt::Fruit(Slot++, World, Mesh);
                const int Size = Mesh.Points.Num();
                check(Size > 0 && Mesh.Colors.Num() == Size && Mesh.UV.Num() == Size &&
                      Mesh.Tangents.Num() == Size && Mesh.Normals.Num() == Size);
                check(!Mesh.Indices.IsEmpty() && Mesh.Indices.Num() % 3 == 0);
                for (int Index : Mesh.Indices)
                    check(Mesh.Points.IsValidIndex(Index));
                for (int V = 0; V < Size; ++V)
                {
                    check(!Mesh.Points[V].ContainsNaN() && Mesh.Normals[V].IsNormalized());
                    const FVector P = Mesh.Points[V];
                    check(P.Size2D() + .161 * abs(P.Z) < FSnakeMatch::Pitch * .5);
                }
                UE_LOG(LogTemp, Display, TEXT("Fruit mesh %d/%d checked: %d vertices"), World, Slot, Size);
            }
            if (World == Biomes::Dunes)
                continue;
            for (FIntPoint Direction : {FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1)})
            {
                FSnakeMatch Trial;
                Trial.Direction = Direction;
                for (int I = 0; I < Trial.Cells.Num(); ++I)
                    Trial.Cells[I] = Direction * (-I);
                Trial.Food = Direction;
                Trial.Turn(Direction);
                Trial.Fraction = .28;
                const auto OpenJaw = SnakeArt::Feeding(World, Trial, 0);
                check(OpenJaw.Jaw > .99 && OpenJaw.Back.Equals(-FSnakeMatch::Point(Direction).GetSafeNormal()));
                Trial.Fraction = .98;
                const auto Closed = SnakeArt::Feeding(World, Trial, 0);
                check(Closed.Intake > .99 && Closed.Throat > .99 && Closed.Jaw < .01);
                Trial.Phase = FSnakeMatch::EPhase::Pause;
                Trial.Advance(.3);
                check(SnakeArt::Feeding(World, Trial, 0).Center.Equals(Closed.Center));
            }
        }
        UE_LOG(LogTemp, Display, TEXT("Feeding and fruit catalog passed"));
        extern void VerifySoundBanks();
        VerifySoundBanks();
        for (int World = 0; World < Biomes::Count; World++)
        {
            Queues[World].Reset();
            int PreviousSong = -1;
            for (int Cycle = 0; Cycle < 6; Cycle++)
            {
                int Mask = 0;
                for (int I = 0; I < 3; I++)
                {
                    int Song = NextSong(World);
                    check(Song != PreviousSong);
                    PreviousSong = Song;
                    Mask |= 1 << Song;
                }
                check(Mask == 7);
            }
        }
        UE_LOG(LogTemp, Display, TEXT("World audio passed"));
        check(Languages.Codes.Num() == 21);
        Profile = FSnakeProfile();
        FirstLanguage = true;
        Open(Page::Language);
        Selection = Languages.Codes.IndexOfByKey(FString(TEXT("ru")));
        SelectLanguage();
        check(!FirstLanguage && Screen == Page::Home);
        FSnakeProfile LanguageSaved;
        LanguageSaved.Load();
        check(LanguageSaved.Language == TEXT("ru"));
        UE_LOG(LogTemp, Display, TEXT("First language selection passed"));
        Apply();
        Open(Page::Home);
    }
    auto Shot = [](const TCHAR *Name) {
        FScreenshotRequest::RequestScreenshot(FString(Name) + TEXT(".png"), true, false);
    };
    if (FParse::Param(FCommandLine::Get(), TEXT("SnakePickupCheck")))
    {
        const int Part = (Frame - 2) % 112;
        const int World = (Frame - 2) / 112;
        if (World >= Biomes::Count)
        {
            UE_LOG(LogTemp, Display, TEXT("Pickup scenes passed"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (Part == 0)
        {
            Profile.Values[FSnakeProfile::World] = World;
            Profile.Values[FSnakeProfile::Weather] = FSnakeWeather::Dry;
            Apply();
            StartRound();
            Match.EnableBombs(true);
            Match.Food = {4, 3};
            Match.Heart = {{-2, -2}, 8.};
            Match.Clock = {{2, -2}, 8.};
            Match.Bomb = {{2, 0}, 6.};
        }
        if (Part == 106)
            Shot(*FString::Printf(TEXT("Settled%d"), World));
        if (Part == 20)
            Shot(*FString::Printf(TEXT("Items%d"), World));
        if (Part == 28)
            Match.Turn({1, 0});
        if (Part == 49)
        {
            check(Match.Exploded);
            Shot(*FString::Printf(TEXT("Wrappers%d"), World));
        }
        return;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("SnakeContactCheck")))
    {
        if (Frame == 2)
        {
            Profile.Values[FSnakeProfile::World] = Biomes::Steppe;
            Apply();
            StartRound();
            extern void PrepareSelfContact(FSnakeMatch & Match);
            PrepareSelfContact(Match);
            if (FParse::Param(FCommandLine::Get(), TEXT("SnakeTailCheck")))
            {
                Match.Cells = {{1, 1}, {2, 1}, {2, 2}, {1, 2}, {0, 2}};
                Match.Direction = {0, 1};
            }
        }
        if (Frame == 80)
        {
            check(Match.Phase == FSnakeMatch::EPhase::Dead && Match.Fraction > .2);
            Shot(Match.Cells.Num() == 5 ? TEXT("TailContact") : TEXT("SelfContact"));
        }
        if (Frame == 86)
        {
            UE_LOG(LogTemp, Display, TEXT("Self contact passed"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("SnakeStability")))
    {
        if ((Frame >= 44 && Frame < 60) || (Frame >= 190 && Frame < 201))
            Shot(*FString::Printf(TEXT("Series%03d"), Frame));
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("SnakeSequence")) && Frame >= 1008 && Frame < 1068)
    {
        Shot(*FString::Printf(TEXT("Hunt%03d"), Frame - 1008));
        return;
    }
    switch (Frame)
    {
    case 12:
        Choose(1);
        break;
    case 34:
        Shot(TEXT("NewGame"));
        break;
    case 36: {
        using Opt = FSnakeProfile;
        const auto Initial = Profile;
        const int Expected[] = {Opt::World, Opt::Weather, Opt::Speed, Opt::Obstacles, Opt::Bombs};
        for (const auto Id : Expected)
        {
            Selection = Rows.IndexOfByPredicate([Id](const Row &Entry) { return Entry.Id == Id; });
            check(Selection > 0);
            Choose(1);
        }
        Selection = 5;
        Choose(1);
        check(Screen == Page::Lighting);
        Selection = 1;
        Choose(1);
        Return();
        check(Screen == Page::NewGame && Rows[Selection].Id == DaySettings);
        Return();
        check(Screen == Page::Home);
        Opt Saved;
        Saved.Load();
        for (const auto Id : Expected)
            check(Saved.Values[Id] == Profile.Values[Id] && Saved.Values[Id] != Initial.Values[Id]);
        check(Saved.Values[Opt::TimeOfDay] == Profile.Values[Opt::TimeOfDay] &&
              Saved.Values[Opt::TimeOfDay] != Initial.Values[Opt::TimeOfDay]);
        Profile = Initial;
        Profile.Save();
        Apply();
        BuildRows();
        UE_LOG(LogTemp, Display, TEXT("New game preferences passed"));
        break;
    }
    case 64:
        Shot(TEXT("Snake64"));
        break;
    case 66:
        Open(Page::Graphics);
        break;
    case 83:
        Shot(TEXT("Graphics"));
        break;
    case 85:
        Open(Page::Home);
        Choose(1);
        break;
    case 87:
        Choose(1);
        check(Screen == Page::Play);
        Match.Turn({1, 0});
        break;
    case 110:
        Shot(TEXT("Snake110"));
        break;
    case 125:
        Shot(TEXT("Bite"));
        break;
    case 136:
        Shot(TEXT("Record"));
        break;
    case 184:
        Shot(TEXT("Fall"));
        break;
    case 211:
        check(Celebrating());
        Shot(TEXT("Result"));
        break;
    case 212: {
        FSnakeProfile Read;
        Read.Load();
        check(Read.Record() >= 1 && Read.Games == 1);
        check(Read.Recent.Num() == 1 && Read.Recent[0].Score == Match.Score);
        check(Read.Recent[0].Started.GetYear() >= 2020 && Read.BestRun[0].Started == Read.Recent[0].Started);
        check(FMath::IsNearlyEqual(Read.PlayedSeconds, Match.Elapsed, .001));
        check(FMath::IsNearlyEqual(Read.BestRun[0].Seconds, Match.Elapsed, .001));
        const double Played = Read.PlayedSeconds;
        Read.TrackRound(0, 0, 0, 12.);
        Read.TrackRound(0, 0, 12., 12.);
        check(Read.PlayedSeconds == Played + 12. && Read.Recent.Num() == 2);
        for (int I = 0; I < 7; ++I)
            Read.TrackRound(1, 0, 0, 1. + I);
        check(Read.Recent.Num() == FSnakeProfile::HistorySize && Read.Recent[0].Seconds == 7.);
        UE_LOG(LogTemp, Display, TEXT("Round history passed"));
        Open(Page::Records);
        break;
    }
    case 219:
        Shot(TEXT("Records"));
        break;
    case 220:
        Profile.Values[FSnakeProfile::World] = 1;
        Apply();
        StartRound();
        break;
    case 244:
        Shot(TEXT("Snake165"));
        break;
    case 247:
        Profile.Values[FSnakeProfile::World] = 2;
        Apply();
        break;
    case 273:
        Shot(TEXT("Snake213"));
        break;
    case 276:
        Return();
        break;
    case 290:
        Shot(TEXT("Menu"));
        break;
    case 292:
        Open(Page::Home);
        break;
    case 434:
        Open(Page::Home);
        Choose(1);
        check(Screen == Page::NewGame && Selection == 0 && Rows.Num() == 8 && Rows[0].Id == Start);
        check(Profile.Values[FSnakeProfile::Bombs] == 0);
        Selection = Rows.IndexOfByPredicate([](const Row &Entry) { return Entry.Id == FSnakeProfile::Bombs; });
        check(Selection != INDEX_NONE);
        Choose(1);
        break;
    case 439: {
        FSnakeProfile LoadedBombs;
        LoadedBombs.Load();
        check(LoadedBombs.Values[FSnakeProfile::Bombs] == 1);
        Shot(TEXT("BombSetting"));
        Choose(1);
        check(Profile.Values[FSnakeProfile::Bombs] == 0);
        break;
    }
    case 440:
        Open(Page::Options);
        Selection = 1;
        Choose(1);
        check(Screen == Page::Audio);
        check(Profile.Values[FSnakeProfile::Camera] == FHabitat::Cinematic);
        for (int I = FSnakeProfile::AllSound; I <= FSnakeProfile::RainOn; ++I)
            check(Profile.Values[I] == 1);
        Selection = 0;
        Choose(1);
        check(!Profile.Level(FSnakeProfile::Music) && !Profile.Effect(FSnakeProfile::Hiss) &&
              !Profile.Level(FSnakeProfile::Nature) && !Profile.Level(FSnakeProfile::Ambience));
        Choose(1);
        Selection = 1;
        Choose(0);
        check(!Profile.Level(FSnakeProfile::Music));
        Choose(0);
        check(Profile.Level(FSnakeProfile::Music) == 4);
        Choose(1);
        break;
    case 457:
        Shot(TEXT("Audio"));
        break;
    case 460:
        Return();
        Selection = 2;
        Choose(1);
        check(Screen == Page::Keys);
        break;
    case 473:
        Shot(TEXT("Controls"));
        break;
    case 475:
        Return();
        Selection = 3;
        Choose(1);
        check(Screen == Page::Language);
        break;
    case 489:
        Shot(TEXT("Language"));
        break;
    case 655:
        Shot(TEXT("RainHome"));
        break;
    case 664:
        StartRound();
        break;
    case 690:
        check(Scene.Climate.Wetness > .95f && Scene.Climate.RainAmount > .95f && Scene.Climate.Haze > .9f);
        Shot(TEXT("RainField"));
        break;
    case 704:
        Shot(TEXT("RainLater"));
        break;
    case 705:
        Profile.Values[FSnakeProfile::Weather] = 1;
        Apply();
        break;
    case 763:
        Shot(TEXT("RainOnly"));
        break;
    case 769:
        Profile.Values[FSnakeProfile::Weather] = 2;
        Apply();
        break;
    case 858:
        check(Scene.Climate.RainAmount == 0 && Scene.Climate.Wetness > .45f && Scene.Climate.Haze > .9f);
        UE_LOG(LogTemp, Display, TEXT("Weather transitions passed"));
        Shot(TEXT("Fog"));
        break;
    case 864:
        Profile.Values[FSnakeProfile::Weather] = 0;
        Profile.Values[FSnakeProfile::World] = Biomes::Canyon;
        Apply();
        Open(Page::Home);
        break;
    case 910:
        Shot(TEXT("Viper"));
        break;
    case 915:
        Choose(1);
        check(Screen == Page::NewGame);
        Selection = 1;
        Choose(1);
        check(Scene.Biome == Biomes::North);
        break;
    case 950:
        Shot(TEXT("Adder"));
        break;
    case 953:
        Selection = 1;
        Choose(1);
        check(Scene.Biome == Biomes::Dunes);
        if (FParse::Param(FCommandLine::Get(), TEXT("SnakeSequence")))
        {
            Profile.Values[FSnakeProfile::Camera] = 0;
            Profile.Values[FSnakeProfile::Weather] = 2;
            Apply();
            BuildRows();
        }
        Scene.FruitKind = 0;
        break;
    case 1000:
        Shot(TEXT("Worm"));
        break;
    case 1005:
        StartRound();
        Match.Turn({1, 0});
        break;
    case 1020:
        Shot(TEXT("Dunes"));
        break;
    case 1033:
        check(Burrow::Pose(Match, Clock, false).Lift > .9);
        Shot(TEXT("Rise"));
        break;
    case 1041:
        Shot(TEXT("Attack"));
        break;
    case 1044:
        Shot(TEXT("Intake"));
        break;
    case 1051:
        Shot(TEXT("Swallow"));
        break;
    case 1134: {
        FSnakeProfile Loaded;
        Loaded.Load();
        check(Loaded.Best[Biomes::Dunes] >= 1 && Match.Elapsed > 2. && Match.Elapsed < 2.2);
        UE_LOG(LogTemp, Display, TEXT("Dune and timer passed"));
        Shot(TEXT("DuneResult"));
        break;
    }
    case 1135:
        Open(Page::Home);
        Open(Page::Audio);
        break;
    case 1142:
        Shot(TEXT("DuneAudio"));
        break;
    case 1145:
    case 1187:
    case 1229: {
        const FIntPoint D = Frame == 1145 ? FIntPoint(0, 1) : Frame == 1187 ? FIntPoint(0, -1) : FIntPoint(-1, 0);
        StartRound();
        for (int I = 0; I < Match.Cells.Num(); I++)
            Match.Cells[I] = D * (-I);
        Match.Direction = D;
        Match.Food = D * 3;
        Match.Turn(D);
        break;
    }
    case 1163:
        Shot(TEXT("RiseDown"));
        break;
    case 1205:
        Shot(TEXT("RiseUp"));
        break;
    case 1247:
        Shot(TEXT("RiseLeft"));
        break;
    case 1178:
    case 1220:
    case 1262:
        check(Match.Score == 1);
        break;
    case 1265:
        StartRound();
        Match.Cells = {{-1, 0}, {0, 0}, {1, 0}, {2, 0}, {3, 0}, {3, 1}, {3, 2}, {3, 3}, {3, 4}};
        Match.Direction = {-1, 0};
        Match.Food = {0, 5};
        Match.Turn(Match.Direction);
        break;
    case 1282:
        Shot(TEXT("SandBend"));
        break;
    case 1390:
        check(Match.Phase == FSnakeMatch::EPhase::Dead);
        Shot(TEXT("MawSeam"));
        break;
    case 1844: {
        Open(Page::NewGame);
        Selection = 4;
        Choose(1);
        FSnakeProfile Loaded;
        Loaded.Load();
        check(Loaded.Values[FSnakeProfile::Obstacles] == 1);
        break;
    }
    case 1862:
        Shot(TEXT("WallOption"));
        break;
    case 2366:
        Open(Page::Language);
        break;
    case 2724:
        UE_LOG(LogTemp, Display, TEXT("All languages passed"));
        break;
    case 2935:
        Selection = Languages.Codes.IndexOfByKey(FString(TEXT("ru")));
        Languages.Current = Selection;
        Open(Page::Records);
        break;
    case 2952:
        Shot(TEXT("History"));
        break;
    case 2956:
        StartRound();
        Match.Score = RoundBest;
        Match.Phase = FSnakeMatch::EPhase::Dead;
        Match.DefeatAge = 1.1;
        break;
    case 2968:
        check(Screen == Page::Result && !Celebrating());
        Shot(TEXT("TiedResult"));
        break;
    case 2970:
        StartRound();
        Match.Score = RoundBest + 1;
        NewRecord = true;
        Match.Phase = FSnakeMatch::EPhase::Won;
        Match.DefeatAge = 1.1;
        break;
    case 2972:
        check(Screen == Page::Result && !Celebrating());
        StartRound();
        Match.Score = RoundBest + 1;
        NewRecord = true;
        Match.Phase = FSnakeMatch::EPhase::Dead;
        Match.DefeatAge = 1.1;
        break;
    case 3009:
        check(Celebrating());
        Shot(TEXT("Salute"));
        break;
    case 3076:
        check(Celebrating());
        Shot(TEXT("Finale"));
        break;
    case 3135:
        check(Screen == Page::Result && !Celebrating());
        Shot(TEXT("AfterSalute"));
        UE_LOG(LogTemp, Display, TEXT("Fireworks passed"));
        break;
    case 3137:
        Profile.Values[FSnakeProfile::Weather] = FSnakeWeather::Automatic;
        Profile.Values[FSnakeProfile::Camera] = FHabitat::Cinematic;
        Apply();
        StartRound();
        {
            const auto PreviousWeather = Scene.Climate.Current();
            StartRound();
            check(Scene.Climate.Current() != PreviousWeather);
        }
        // Начальная точка для детерминированных снимков пятиминутного цикла.
        Scene.Climate.Select(FSnakeWeather::Dry);
        Apply();
        check(!Scene.Climate.Advance(299.9));
        Return();
        break;
    case 3150:
        check(Paused && Scene.Climate.Current() == FSnakeWeather::Dry);
        Return();
        break;
    case 3160:
        check(!Paused && Scene.Climate.Current() == FSnakeWeather::Mist);
        Shot(TEXT("CameraStart"));
        break;
    case 3330:
        check(Scene.Climate.Haze > .6f);
        Shot(TEXT("CameraMist"));
        break;
    case 3332:
        check(!Scene.Climate.Advance(295));
        break;
    case 3530:
        check(Scene.Climate.Raining() && Scene.Climate.RainAmount > .9f);
        Shot(TEXT("CameraRain"));
        UE_LOG(LogTemp, Display, TEXT("Cinematic weather passed"));
        break;
    case 492: {
        FSnakeProfile Loaded;
        Loaded.Load();
        check(Loaded.Values[FSnakeProfile::Music] == 5 && Loaded.Games == 1);
        UE_LOG(LogTemp, Display, TEXT("Snake menu and profile passed"));
        Profile.Values[FSnakeProfile::World] = 0;
        Profile.Values[FSnakeProfile::Weather] = 3;
        Apply();
        Open(Page::Home);
    }
    break;
    }
    // Сначала портреты всех плодов, затем захват на обычной скорости в игровом ракурсе.
    if (Frame >= 1394 && Frame < 1844)
    {
        const int World = (Frame - 1394) / 90, Tick = (Frame - 1394) % 90;
        if (!Tick)
        {
            Profile.Values[FSnakeProfile::World] = World;
            Apply();
            Open(Page::Home);
        }
        if (Tick == 36 && World == Biomes::Steppe)
            Shot(TEXT("SteppeMenu"));
        if (Tick < Fruits::Count * 6)
        {
            Scene.FruitKind = Tick / 6;
            if (Tick % 6 == 5)
                Shot(*FString::Printf(TEXT("Harvest%d_%d"), World, Scene.FruitKind));
        }
        else if (Tick == 42)
        {
            StartRound();
            Scene.FruitKind = 0;
            Match.Turn({1, 0});
        }
        else if (Tick == 73 || Tick == 77 || Tick == 81 || Tick == 88)
        {
            if (Tick == 73 && World != Biomes::Dunes)
                check(SnakeArt::Feeding(World, Match, Clock).Jaw > .9);
            if (Tick == 88)
                check(Match.Score == 1);
            Shot(*FString::Printf(TEXT("Feeding%d_%d"), World, Tick));
        }
    }
    if (Frame >= 1865 && Frame < 2365)
    {
        const int World = (Frame - 1865) / 100, Tick = (Frame - 1865) % 100;
        if (!Tick)
        {
            Profile.Values[FSnakeProfile::World] = World;
            Apply();
            StartRound();
            check(Match.Wall.Enabled);
            Match.Cells = {{0, 2}, {-1, 2}, {-2, 2}, {-3, 2}, {-4, 2}, {-5, 2}, {-6, 2}, {-7, 2}};
            Match.Food = {5, -4};
            Match.Turn({1, 0});
            Match.Rate = .55;
            Match.Wall.Cells = {{-1, -3}, {0, -3}, {1, -3}, {2, -3}, {3, -3}};
            if (World % 2)
            {
                Match.Wall.Cells[3] = {1, -2};
                Match.Wall.Cells[4] = {1, -1};
            }
            Match.Wall.LowerAt = 1.54;
        }
        if (Tick == 18 || Tick == 43 || Tick == 60 || Tick == 86)
            Shot(*FString::Printf(TEXT("Wall%d_%d"), World, Tick));
    }
    if (Frame >= 2380 && Frame < 2716)
    {
        const int Index = (Frame - 2380) / 16;
        if ((Frame - 2380) % 16 == 0)
        {
            Open(Page::Language);
            Selection = Index;
            SelectLanguage();
            FSnakeProfile Loaded;
            Loaded.Load();
            check(Loaded.Language == Languages.Codes[Index]);
            Open(Page::Home);
        }
        if ((Frame - 2380) % 16 == 15)
            Shot(*FString::Printf(TEXT("Locale_%s"), *Languages.Codes[Index]));
    }
    // Проверяем все плоды с отключёнными динамическими тенями в игровом ракурсе.
    if (Frame >= 2725 && Frame < 2935)
    {
        const int World = (Frame - 2725) / 42, Tick = (Frame - 2725) % 42;
        if (!Tick)
        {
            Profile.Values[FSnakeProfile::Shadows] = 0;
            Profile.Values[FSnakeProfile::World] = World;
            Profile.Values[FSnakeProfile::Weather] = 0;
            Apply();
            StartRound();
        }
        Scene.FruitKind = Tick / 6;
        if (Tick % 6 == 5)
            Shot(*FString::Printf(TEXT("Contact%d_%d"), World, Scene.FruitKind));
    }
    if (Frame >= 295 && Frame < 435)
    {
        int I = (Frame - 295) / 20;
        Scene.FruitKind = I;
        if ((Frame - 295) % 20 == 17)
            Shot(*FString::Printf(TEXT("Fruit%d"), I));
    }
#endif
}
