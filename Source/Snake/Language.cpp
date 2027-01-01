// Каталог переводов Snake и подбор шрифтов Slate с учётом направления письма.
#include "Language.h"
#include "SnakeMode.h"
#include "CanvasItem.h"
#include "EngineFontServices.h"
#include "Fonts/FontCache.h"
#include "Engine/Canvas.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"

#include "Misc/FileHelper.h"
#if defined(__EMSCRIPTEN__)
// В Wasm движок собирается без ICU и HarfBuzz. Статические подписи сложных
// письменностей подготовлены Tools/web/shape_labels.py, исходный словарь остаётся читаемым.
static void ShapeWebLabels(FSnakeLanguage &Language)
{
    TArray<FString> Lines;
    if (!FFileHelper::LoadFileToStringArray(Lines,
                                            *(FPaths::ProjectContentDir() / TEXT("Interface/ziglabels.tsv"))))
    {
        UE_LOG(LogTemp, Error, TEXT("Web label data unavailable"));
        return;
    }
    TMap<FString, FString> Labels;
    for (const FString &Line : Lines)
    {
        FString Original, Shaped;
        if (Line.Split(TEXT("\t"), &Original, &Shaped))
            Labels.Add(Original, Shaped);
    }
    auto Replace = [&](TArray<FString> &Values) {
        for (auto &Value : Values)
            if (const auto *Glyphs = Labels.Find(Value))
                Value = *Glyphs;
    };
    Replace(Language.Names);
    for (auto &Row : Language.Rows)
        Replace(Row.Value);
}
#endif
bool FSnakeLanguage::Load(const FString &saved)
{
    TArray<FString> lines;
    if (!FFileHelper::LoadFileToStringArray(lines,
                                            *(FPaths::ProjectContentDir() / TEXT("Interface/languages.tsv"))) ||
        lines.Num() < 3)
    {
        UE_LOG(LogTemp, Error, TEXT("Language catalog unavailable"));
        Codes.Add(TEXT("ru"));
        Names.Add(TEXT("Русский"));
        return true;
    }
    lines[0].ParseIntoArray(Codes, TEXT("\t"), false);
    lines[1].ParseIntoArray(Names, TEXT("\t"), false);
    const int key = Codes.IndexOfByKey(TEXT("ru"));
    if (key == INDEX_NONE || Codes.Num() != Names.Num())
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid language header"));
        Codes = {TEXT("ru")};
        Names = {TEXT("Русский")};
        return true;
    }
    for (int i = 2; i < lines.Num(); ++i)
    {
        TArray<FString> values;
        lines[i].ParseIntoArray(values, TEXT("\t"), false);
        if (values.Num() != Codes.Num() || !values.IsValidIndex(key))
            continue;
        FString source = values[key];
        Rows.Add(source, MoveTemp(values));
    }
#if defined(__EMSCRIPTEN__)
    ShapeWebLabels(*this);
#endif
    Current = Codes.IndexOfByKey(saved);
    if (Current >= 0)
        return true;
    Current = FMath::Max(0, Codes.IndexOfByKey(FPlatformMisc::GetDefaultLanguage().Left(2).ToLower()));
    return false;
}
const FString &FSnakeLanguage::Translate(const FString &source) const
{
    const auto *row = Rows.Find(source);
    return row ? (*row)[Current] : source;
}
namespace
{
enum class Script
{
    Latin,
    Arabic,
    Devanagari,
    Bengali,
    WebLabel,
    Cjk
};
Script Writing(const FString &value)
{
    for (TCHAR c : value)
    {
        if (c >= 0xe000 && c <= 0xf8ff)
            return Script::WebLabel;
        if (c >= 0x600 && c < 0x700)
            return Script::Arabic;
        if (c >= 0x900 && c < 0x980)
            return Script::Devanagari;
        if (c >= 0x980 && c < 0xa00)
            return Script::Bengali;
        if (c >= 0x3000 && c <= 0xd7af)
            return Script::Cjk;
    }
    return Script::Latin;
}
TSharedPtr<const FCompositeFont> Typeface(Script script)
{
    static TMap<Script, TSharedPtr<const FCompositeFont>> fonts;
    auto &font = fonts.FindOrAdd(script);
    if (!font)
    {
        FString path = FPaths::ProjectContentDir() / TEXT("Interface");
        FString file = TEXT("notosans.ttf");
        if (script == Script::WebLabel)
            file = TEXT("ziglabels.ttf");
        if (script == Script::Bengali)
            file = TEXT("notosansbengali.ttf");
        if (script == Script::Devanagari)
            file = TEXT("notosansdevanagari.ttf");
        if (script == Script::Arabic || script == Script::Cjk)
        {
            path = FPaths::EngineContentDir() / TEXT("Slate/Fonts");
            file =
                script == Script::Arabic ? TEXT("NotoNaskhArabicUI-Regular.ttf") : TEXT("DroidSansFallback.ttf");
        }
        auto family = MakeShared<FCompositeFont>(NAME_None, path / file, EFontHinting::Default,
                                                 EFontLoadingPolicy::LazyLoad);
        // Обозначения клавиш и 3D сохраняют латиницу внутри строки справа налево.
        if (script != Script::Latin)
            family->FallbackTypeface.Typeface.AppendFont(
                NAME_None, FPaths::ProjectContentDir() / TEXT("Interface/notosans.ttf"), EFontHinting::Default,
                EFontLoadingPolicy::LazyLoad);
        font = family;
    }
    return font;
}
} // namespace
void ASnakeHUD::Text(const FString &Source, float X, float Y, float Size, FColor Tint, bool Bold, bool Center,
                     float Limit, bool Right)
{
    const FString &Value = Languages.Translate(Source);
    const auto ScriptType = Writing(Value);
    const bool Arabic = ScriptType == Script::Arabic;
    static TSharedPtr<const FCompositeFont> Faces[2];
    const TCHAR *Paths[] = {TEXT("Roboto-Regular.ttf"), TEXT("Roboto-Bold.ttf")};
    int Index = Bold ? 1 : 0;
    if (!Faces[Index])
        Faces[Index] =
            MakeShared<FCompositeFont>(NAME_None, FPaths::EngineContentDir() / TEXT("Slate/Fonts") / Paths[Index],
                                       EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
    const auto Face = ScriptType == Script::Latin && Languages.Codes[Languages.Current] != TEXT("kk")
                          ? Faces[Index]
                          : Typeface(ScriptType);
    FSlateFontInfo Font(Face, FMath::Max(7.f, Size * (Arabic ? .88f : .75f)));
    auto Shaped = FEngineFontServices::Get().GetFontCache()->ShapeBidirectionalText(
        Value, Font, 1.f, Arabic ? TextBiDi::ETextDirection::RightToLeft : TextBiDi::ETextDirection::LeftToRight,
        ETextShapingMethod::FullShaping);
    FCanvasShapedTextItem Item(FVector2D(X, Y), Shaped, FLinearColor::FromSRGBColor(Tint));
    const float Span = FMath::Max(1, Shaped->GetMeasuredWidth());
    const float Ratio = Limit > 0 ? FMath::Min(1.f, Limit / Span) : 1.f;
    Item.Scale = FVector2D(Ratio, Ratio);
    if (Right)
    {
        Item.Position.X -= Span * Ratio;
        Item.bOutlined = true;
        Item.OutlineColor = FLinearColor(.012f, .008f, .006f, .85f);
    }
    Item.bCentreX = Center;
    Item.bCentreY = true;
    Canvas->DrawItem(Item);
}
