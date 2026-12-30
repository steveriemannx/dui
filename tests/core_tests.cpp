#include "dui/Core/Callback.h"
#include "dui/Control/ColorConvert.h"
#include "dui/Core/ColorConverter.h"
#include "dui/Core/DpiManager.h"
#include "dui/Core/FrameworkThread.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/ImageManager.h"
#include "dui/Core/MemoryResourceManager.h"
#include "dui/Core/TimerManager.h"
#include "dui/Core/ThemeGenerator.h"
#include "dui/Core/UiMargin.h"
#include "dui/Core/UiString.h"
#include "dui/Core/UiRect.h"
#include "dui/Core/UiSize.h"
#include "dui/Core/WindowBuilder.h"
#include "dui/Core/Window.h"
#include "dui/Core/Box.h"
#include "dui/Control/RichEdit2.h"
#include "dui/Core/SharePtr.h"
#include "dui/RenderSkia/SkUtils.h"
#include "dui/Image/ImageDecoder_PNG.h"
#include "dui/Image/ImageInfo.h"
#include "dui/Image/ImageLoadParam.h"
#include "dui/Image/ImageDecoder_JPEG.h"
#include "dui/Image/ImageDecoder_WEBP.h"
#include "dui/Image/ImageDecoder_SVG.h"
#include "dui/Image/FrameSequence_gif.h"
#include "dui/Image/ImageDecoder_GIF.h"
#include "dui/Image/ImageDecoder_ICO.h"
#include "dui/Image/ImageDecoder_Common.h"
#include "dui/Image/ImageDecoderFactory.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/SystemUtil.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/StringUtil.h"

#if defined(DUI_MVVM)
#include "dui/Binding/ObservableObject.h"
#endif

#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <span>
#include <thread>
#include <vector>

#if defined(DUI_BUILD_FOR_MACOS)
#include "dui/Core/MessageLoop_MacOS.h"
#endif

#define DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value) (value)
#define DUI_TEST_SOURCE_ROOT_TEXT(value) DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value)

namespace {

ui::ImageDecodeParam MemoryImage(const std::vector<uint8_t>& data)
{
    ui::ImageDecodeParam param;
    param.m_bAssertEnabled = false;
    param.m_pFileData = std::make_shared<std::vector<uint8_t>>(data);
    return param;
}

struct MemoryArchiveEntry
{
    std::string path;
    std::vector<uint8_t> data;
};

void AppendU32(std::vector<uint8_t>& out, uint32_t value)
{
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<uint8_t>(value >> (i * 8)));
    }
}

void AppendU64(std::vector<uint8_t>& out, uint64_t value)
{
    for (int i = 0; i < 8; ++i) {
        out.push_back(static_cast<uint8_t>(value >> (i * 8)));
    }
}

std::vector<uint8_t> BuildMemoryArchive(const std::vector<MemoryArchiveEntry>& entries)
{
    std::vector<uint8_t> blob;
    AppendU32(blob, 0x52495544); // "DUIR"
    AppendU32(blob, 1);
    AppendU32(blob, static_cast<uint32_t>(entries.size()));
    size_t dataOffset = 12;
    for (const MemoryArchiveEntry& entry : entries) {
        dataOffset += 4 + entry.path.size() + 16;
    }
    for (const MemoryArchiveEntry& entry : entries) {
        AppendU32(blob, static_cast<uint32_t>(entry.path.size()));
        blob.insert(blob.end(), entry.path.begin(), entry.path.end());
        AppendU64(blob, static_cast<uint64_t>(dataOffset));
        AppendU64(blob, static_cast<uint64_t>(entry.data.size()));
        dataOffset += entry.data.size();
    }
    for (const MemoryArchiveEntry& entry : entries) {
        blob.insert(blob.end(), entry.data.begin(), entry.data.end());
    }
    return blob;
}

bool ReadRepositoryFile(const std::string& relativePath, std::vector<uint8_t>& data)
{
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    const ui::FilePath path = ui::FilePathUtil::JoinFilePath(
        root, ui::FilePath(relativePath));
    return ui::FileUtil::ReadFileData(path, data);
}

void AddAllImageDecoders(ui::ImageDecoderFactory& factory)
{
    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_SVG>());
    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_PNG>());
    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_GIF>());
#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO
    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_JPEG>());
#endif
    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_WEBP>());
    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_ICO>());
    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_Common>());
}

std::vector<MemoryArchiveEntry> BuildEmbeddedResourceEntries()
{
    std::vector<MemoryArchiveEntry> entries;
    for (const std::string& file : {
        "themes/default/global.xml",
        "themes/color_light/global.xml",
        "themes/color_dark/global.xml",
        "fonts/RobotoMono-Regular.ttf",
        "fonts/RobotoMono-Bold.ttf",
        "fonts/RobotoMono-Italic.ttf",
        "fonts/RobotoMono-BoldItalic.ttf",
        "lang/en_US.txt",
        "lang/zh_CN.txt",
    }) {
        MemoryArchiveEntry entry;
        entry.path = file;
        REQUIRE(ReadRepositoryFile("resources/" + file, entry.data));
        entries.push_back(std::move(entry));
    }
    // Include one image in the embedded theme so resource lookup and decoding
    // run through the memory-archive path, not only the local filesystem.
    MemoryArchiveEntry image;
    image.path = "themes/default/render/embedded.png";
    REQUIRE(ReadRepositoryFile("resources/themes/default/render/autumn.png", image.data));
    entries.push_back(std::move(image));
    return entries;
}

class Counted final : public ui::RefCount {
public:
    explicit Counted(int* destructions) : m_destructions(destructions) {}

    ~Counted() override { ++*m_destructions; }

private:
    int* m_destructions;
};

void TestSharePtr()
{
    int destructions = 0;
    {
        ui::SharePtr<Counted> first(new Counted(&destructions));
        CHECK(first);
        CHECK(first->Unique());

        ui::SharePtr<Counted> second(first);
        CHECK(!first->Unique());
        second.reset(second.get()); // Self-reset must not release the object.
        first.reset();
        CHECK(second);
        second.reset();
    }
    CHECK(destructions == 1);
}

class CallbackOwner final : public ui::SupportWeakCallback {
};

void TestWeakCallback()
{
    int calls = 0;
    ui::WeakCallback<std::function<int(int)>> callback(
        std::weak_ptr<ui::WeakFlag>(),
        [](int value) { return value + 1; });
    CHECK(callback.Expired());
    CHECK(callback(4) == 0);

    {
        CallbackOwner owner;
        callback = owner.ToWeakCallback(std::function<int(int)>(
            [&calls](int value) {
                ++calls;
                return value + 1;
            }));
        CHECK(!callback.Expired());
        CHECK(callback(4) == 5);
    }
    CHECK(callback.Expired());
    CHECK(callback(4) == 0);
    CHECK(calls == 1);
}

class TestDecoder final : public ui::IImageDecoder {
public:
    std::string GetFormatName() const override { return "test"; }
    bool CanDecode(const std::string&) const override { return false; }
    bool CanDecode(const uint8_t*, size_t) const override { return false; }
    std::unique_ptr<ui::IImage> LoadImageData(
        const ui::ImageDecodeParam&) override { return nullptr; }
};

void TestImageDecoderFactory()
{
    ui::ImageDecoderFactory factory;
    auto decoder = std::make_shared<TestDecoder>();
    CHECK(factory.AddImageDecoder(decoder));
    CHECK(!factory.AddImageDecoder(decoder));
    CHECK(factory.RemoveImageDecoder(decoder));
    CHECK(!factory.RemoveImageDecoder(decoder));

    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_SVG>());
    ui::ImageDecodeParam svgParam;
    svgParam.m_bAssertEnabled = false;
    svgParam.m_pFileData = std::make_shared<std::vector<uint8_t>>(
        std::vector<uint8_t>{'<', 's', 'v', 'g', ' ', 'w', 'i', 'd', 't', 'h', '=', '"', '3', '"',
                             ' ', 'h', 'e', 'i', 'g', 'h', 't', '=', '"', '2', '"', '/', '>'});
    auto svg = factory.LoadImageData(svgParam);
    REQUIRE(svg);
    CHECK(svg->GetImageType() == ui::ImageType::kImageSvg);
    CHECK((svg->GetWidth() == 3 && svg->GetHeight() == 2));

    ui::ImageDecodeParam invalid;
    invalid.m_bAssertEnabled = false;
    invalid.m_pFileData = std::make_shared<std::vector<uint8_t>>(
        std::vector<uint8_t>{'n', 'o', 't', '-', 'a', 'n', '-', 'i', 'm', 'a', 'g', 'e'});
    CHECK(factory.LoadImageData(invalid) == nullptr);
}

void TestRealImageDecoding()
{
    ui::ImageDecoderFactory factory;
    CHECK(factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_PNG>()));
    CHECK(factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_WEBP>()));
#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO
    CHECK(factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_JPEG>()));
#endif

    for (const std::string& relativePath : {
        "resources/themes/default/render/autumn.png",
        "resources/themes/default/render/webp_test2.webp"
#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO
        , "resources/themes/default/render/jpg_test.jpg"
#endif
    }) {
        const ui::FilePath path = ui::FilePathUtil::JoinFilePath(
            ui::FilePath(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT)), ui::FilePath(relativePath));
        std::vector<uint8_t> fileData;
        CHECK(ui::FileUtil::ReadFileData(path, fileData));
        ui::ImageDecodeParam param = MemoryImage(fileData);
        auto image = factory.LoadImageData(param);
        CHECK((image && image->GetWidth() > 0 && image->GetHeight() > 0));
    }
}

void TestStringAndAttributes()
{
    // Trim has two overloads with different semantics: Trim(const char*) returns a
    // copy, Trim(std::string&) trims in place (it returns std::string&). Passing an
    // lvalue std::string picks the in-place one, so both are checked here.
    const std::string strPadded = "  AbC AbC  ";
    CHECK(ui::StringUtil::Trim("  AbC AbC  ") == "AbC AbC");   // by value
    std::string text = strPadded;
    CHECK(ui::StringUtil::Trim(text) == "AbC AbC");
    CHECK(text == "AbC AbC");                                   // in place
    CHECK(ui::StringUtil::ReplaceAll(std::string("AbC"), std::string("x"), text) == 2);
    CHECK(text == "x x");
    CHECK(ui::StringUtil::MakeLowerString("HeLLo") == "hello");
    CHECK(ui::StringUtil::IsEqualNoCase("abc", "ABC"));
    CHECK(ui::StringUtil::StringToInt32("42") == 42);
    CHECK(ui::StringUtil::StringToDouble("2.5") == 2.5);

    // C++20 made u8"" a char8_t array, which no longer converts to std::string.
    // This source file is UTF-8, so a plain literal carries the same bytes.
    const std::string utf8 = "hello 世界";
    auto wide = ui::StringConvert::UTF8ToWString(utf8);
    CHECK(ui::StringConvert::WStringToUTF8(wide) == utf8);
    CHECK(ui::StringConvert::UTF32ToUTF8(ui::StringConvert::UTF8ToUTF32(utf8)) == utf8);
    CHECK(ui::StringConvert::UTF8ToUTF16(utf8) == ui::StringConvert::UTF8ToUTF16("hello ", 6) +
        ui::StringConvert::UTF8ToUTF16("世界"));
    const std::string validUtf8 = "A\xC3\xA9\xE4\xB8\x96\xF0\x9F\x98\x80";
    CHECK(ui::StringConvert::IsValidUTF8(validUtf8.data(), validUtf8.size()));
    const std::string overlong = "\xC0\xAF";
    const std::string surrogateUtf8 = "\xED\xA0\x80";
    const std::string truncatedUtf8 = "\xE4\xB8";
    const std::string tooLargeUtf8 = "\xF4\x90\x80\x80";
    CHECK(!ui::StringConvert::IsValidUTF8(overlong.data(), overlong.size()));
    CHECK(!ui::StringConvert::IsValidUTF8(surrogateUtf8.data(), surrogateUtf8.size()));
    CHECK(!ui::StringConvert::IsValidUTF8(truncatedUtf8.data(), truncatedUtf8.size()));
    CHECK(!ui::StringConvert::IsValidUTF8(tooLargeUtf8.data(), tooLargeUtf8.size()));
    CHECK(!ui::StringConvert::IsValidUTF8(nullptr, 0));
    const DUTF16Char loneSurrogate[] = { 0xD83D };
    CHECK(!ui::StringConvert::IsValidUTF16(loneSurrogate, 1));
    const DUTF16Char pairSurrogate[] = { 0xD83D, 0xDE00 };
    CHECK(ui::StringConvert::IsValidUTF16(pairSurrogate, 2));
    const DUTF32Char invalidUtf32[] = { 0x110000 };
    CHECK(!ui::StringConvert::IsValidUTF32(invalidUtf32, 1));
    const DUTF32Char validUtf32[] = { 0x1F600, 0x4E16 };
    CHECK(ui::StringConvert::IsValidUTF32(validUtf32, 2));

    // UiString owns its null-terminated storage through RAII and preserves
    // copy, move and assignment semantics without leaking or double-freeing.
    {
        ui::UiString original("hello 世界");
        ui::UiString copied(original);
        CHECK(copied == original);
        CHECK(std::string(copied.c_str()) == "hello 世界");
        ui::UiString moved(std::move(copied));
        CHECK(moved == original);
        CHECK(copied.empty());
        moved = moved;
        CHECK(moved == original);
        ui::UiString assigned;
        assigned = original;
        CHECK(assigned == original);
        assigned = "hello";
        CHECK(std::string(assigned.c_str()) == "hello");
        assigned = std::string_view("view");
        CHECK(std::string(assigned.c_str()) == "view");
        assigned.clear();
        CHECK(assigned.empty());
    }

    ui::UiSize size;
    ui::AttributeUtil::ParseSizeValue("800,500", size);
    CHECK(size == ui::UiSize(800, 500));
    ui::UiRect rect;
    ui::AttributeUtil::ParseRectValue("1,2,30,40", rect);
    CHECK(rect == ui::UiRect(1, 2, 30, 40));
    ui::UiMargin margin;
    ui::AttributeUtil::ParseMarginValue("1,2,3,4", margin);
    CHECK(margin == ui::UiMargin(1, 2, 3, 4));
    std::vector<std::pair<std::string, std::string>> attributes;
    ui::AttributeUtil::ParseAttributeList("text='hello world' width='20'", '\'', attributes);
    CHECK(attributes.size() == 2);
    CHECK((attributes[0].first == "text" && attributes[0].second == "hello world"));
}

void TestGeometryAndDpi()
{
    ui::UiRect rect(0, 0, 10, 20);
    rect.Offset(2, 3);
    rect.Inflate(ui::UiMargin(1, 2, 3, 4));
    CHECK(rect == ui::UiRect(1, 1, 15, 27));
    CHECK((rect.ContainsPt(1, 1) && !rect.ContainsPt(15, 27)));
    CHECK((rect.Width() == 14 && rect.Height() == 26));
    ui::UiRect intersection;
    CHECK(ui::UiRect::Intersect(intersection, rect, ui::UiRect(5, 5, 20, 30)));
    CHECK(intersection == ui::UiRect(5, 5, 15, 27));

    ui::UiSize invalid(-1, 2);
    CHECK(!invalid.IsValid());
    invalid.Validate();
    CHECK(invalid == ui::UiSize(0, 2));
    ui::UiMargin negative(-1, 2, -3, 4);
    negative.Validate();
    CHECK(negative == ui::UiMargin(0, 2, 0, 4));

    ui::DpiManager dpi;
    dpi.SetDisplayScale(1.5f, 1.0f);
    CHECK(dpi.GetDisplayScaleFactor() == 150);
    CHECK(dpi.GetScaleInt(10) == 15);
    CHECK(dpi.GetUnscaleInt(15) == 10);
    CHECK(dpi.GetScaleSize(ui::UiSize(10, 20)) == ui::UiSize(15, 30));
    CHECK(dpi.GetScaleRect(ui::UiRect(2, 4, 12, 14), 100) == ui::UiRect(3, 6, 18, 21));
    CHECK(ui::DpiManager::MulDiv(10, 3, 2) == 15);
    CHECK(ui::DpiManager::MulDiv(10, 3, 0) == -1);
}

void TestFilePathAndXml()
{
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    CHECK((root.IsAbsolutePath() && root.IsExistsDirectory()));
    ui::FilePath global = ui::FilePathUtil::JoinFilePath(
        root, ui::FilePath("resources/themes/default/global.xml"));
    // FilePath::GetFileExtension() keeps the dot -- std::filesystem semantics, and
    // NativeWindow_Windows.cpp compares its result against ".ico". The static
    // FilePathUtil::GetFileExtension() strips it, and the image decoders rely on
    // that. The two are correct as-is but are not interchangeable.
    CHECK((global.IsExistsFile() && global.GetFileExtension() == ".xml"));
    CHECK(global.GetFileName() == "global.xml");
    CHECK(global.GetParentPath().IsExistsDirectory());
    // Normalized, in the platform's own separator spelling: lexically_normal() returns
    // native(), which is "a/c" on POSIX and "a\c" on Windows. FilePath stores native
    // paths on Windows (that is why NativeWindow_Windows.cpp compares against "A:\\"),
    // so the backslash form is the contract there, not a POSIX spelling with separators
    // swapped.
#ifdef DUI_BUILD_FOR_WIN
    CHECK(ui::FilePathUtil::NormalizeFilePath("a/./b/../c") == "a\\c");
#else
    CHECK(ui::FilePathUtil::NormalizeFilePath("a/./b/../c") == "a/c");
#endif
    CHECK(ui::FilePathUtil::GetFileExtension("icon.PNG") == "PNG");

    ui::WindowBuilder builder;
    CHECK(builder.ParseXmlData("<Window caption='Title' width='100' height='50'><Label text='Hello'/></Window>"));
    std::map<std::string, std::string> windowAttributes;
    CHECK(builder.ParseWindowAttributes(windowAttributes));
    CHECK(windowAttributes["caption"] == "Title");
    CHECK(windowAttributes["width"] == "100");
    CHECK(!builder.ParseXmlData("<Window>"));

    // XML attributes and text remain UTF-8 end-to-end.
    ui::WindowBuilder utf8Builder;
    CHECK(utf8Builder.ParseXmlData(
        "<Window caption='标题 😀'><Label text='你好，世界'/></Window>"));
    CHECK(utf8Builder.ParseWindowAttributes(windowAttributes));
    CHECK(windowAttributes["caption"] == "标题 😀");
}

void TestResourceFileDecode()
{
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::ImageDecoderFactory factory;
    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_PNG>());
    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_WEBP>());
#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO
    factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_JPEG>());
#endif

    for (const std::string& relativePath : {
        "resources/themes/default/render/autumn.png",
        "resources/themes/default/render/webp_test2.webp"
#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO
        , "resources/themes/default/render/jpg_test.jpg"
#endif
    }) {
        const ui::FilePath imagePath = ui::FilePathUtil::JoinFilePath(root, ui::FilePath(relativePath));
        std::vector<uint8_t> fileData;
        CHECK(ui::FileUtil::ReadFileData(imagePath, fileData));
        CHECK(fileData.size() > 16);
        ui::ImageDecodeParam param = MemoryImage(fileData);
        auto image = factory.LoadImageData(param);
        CHECK((image && image->GetWidth() > 0 && image->GetHeight() > 0));
    }
}

class TestThread final : public ui::FrameworkThread {
public:
    TestThread() : FrameworkThread("core-test", ui::kThreadNone) {}
};

void TestFrameworkThread()
{
    ui::GlobalManager::Instance().Timer().Initialize(nullptr);
    TestThread thread;
    CHECK(!thread.IsRunning());
    int calls = 0;
    const size_t canceled = thread.PostTask([&calls]() { ++calls; });
    CHECK((canceled > 0 && thread.CancelTask(canceled)));
    CHECK(!thread.CancelTask(canceled));
    CHECK((thread.Start() && thread.IsRunning()));
    CHECK(!thread.Start());
    const size_t task = thread.PostTask([&calls]() { ++calls; });
    CHECK(task > canceled);
    for (int i = 0; i < 100 && calls == 0; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(calls == 1);
    CHECK((thread.Stop() && !thread.IsRunning()));
    CHECK(thread.Stop());
    const size_t repeated = thread.PostRepeatedTask([]() {}, 100, 2);
    CHECK((repeated > 0 && thread.CancelTask(repeated)));
    ui::GlobalManager::Instance().Timer().Clear();
}

class TimerOwner final : public ui::SupportWeakCallback {};

void TestTimerManager()
{
    ui::TimerManager timers;
    timers.Initialize(nullptr);
    TimerOwner owner;
    int calls = 0;
    auto weak = owner.GetWeakFlag();
    const size_t one = timers.AddTimer(weak, [&calls]() { ++calls; }, 10, 1);
    const size_t repeated = timers.AddTimer(weak, [&calls]() { ++calls; }, 10, 3);
    CHECK((one > 0 && repeated > one));
    timers.RemoveTimer(one);
    timers.RemoveTimer(one);
    timers.Clear();
    CHECK(calls == 0);
    CHECK(timers.AddTimer(weak, [&calls]() { ++calls; }, 10, 2) > 0);
    timers.Clear();
    owner.GetWeakFlag().reset();
}

void TestGlobalManager(bool failure)
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    if (!failure) {
        const ui::FilePath sourceRoot(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
        ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(
            sourceRoot, ui::FilePath("resources")));
        REQUIRE(global.Startup(resources));
        CHECK(global.GetRenderFactory() != nullptr);
        CHECK(global.GetResourcePath().IsExistsDirectory());
        CHECK(!global.Theme().GetThemeRootPath().IsEmpty());
        CHECK(global.Theme().GetDefaultThemeInfo().m_bSelectedTheme);

        CHECK(global.Theme().SwitchColorTheme(ui::FilePath("color_dark")));
        CHECK(global.Color().IsColorThemeDarkMode());
        CHECK(global.Theme().GetCurrentColorThemeInfo().m_themeStyle == ui::ThemeStyle::kDark);
        std::vector<ui::ThemeInfo> themeList;
        CHECK(global.Theme().GetAllThemes({ ui::FilePath("color_dark"), ui::FilePath("color_light") }, themeList));
        CHECK(themeList.size() == 2);
        CHECK(global.Theme().SwitchColorTheme(ui::FilePath("color_light")));
        CHECK(!global.Color().IsColorThemeDarkMode());

        ui::Window colorWindow;
        colorWindow.SetResourcePath(global.GetResourcePath());
        CHECK(colorWindow.OpenColorTheme(ui::FilePath("color_dark")));
        CHECK(colorWindow.IsColorThemeDarkMode());

        {
            ui::Window editWindow;
            ui::RichEdit2 edit(&editWindow);
            CHECK(edit.GetType() == DUI_CTR_RICHEDIT2);
            edit.SetText("RichEdit2 smoke");
            CHECK(edit.GetText() == "RichEdit2 smoke");
        }

        ui::Window window;
        window.SetResourcePath(global.GetResourcePath());
        const ui::FilePath layout = ui::FilePathUtil::JoinFilePath(
            sourceRoot, ui::FilePath("resources/themes/default/move_control/app_item.xml"));
        ui::Box* box = global.CreateBox(&window, layout);
        CHECK((box != nullptr && box->GetItemCount() == 2));
        delete box;

        CHECK(!global.Startup(resources));
        global.Shutdown();
        REQUIRE(global.Startup(resources));
    }
    else {
        uint8_t badData[16] = {};
        ui::MemoryResParam bad(std::span<const uint8_t>(badData, sizeof(badData)));
        CHECK(!global.Startup(bad));
        CHECK(global.GetRenderFactory() == nullptr);
    }
    global.Shutdown();
    CHECK(global.GetRenderFactory() == nullptr);
    CHECK(global.GetResourcePath().IsEmpty());
}

void TestGlobalManagerVariablesAndAliases()
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    global.ClearVars();
    global.ClearAlias();

    global.AddVar("SIZE", "16");
    global.AddVar("PADDING", "${SIZE}px");
    CHECK(global.GetVarValue("SIZE") == "16");
    CHECK(global.GetVarValue("missing").empty());

    std::string value = "padding='${PADDING}' size='${SIZE}' unknown='${MISSING}'";
    CHECK(global.ExpandVarStrings(value) ==
           "padding='16px' size='16' unknown='${MISSING}'");
    CHECK(global.GetExpandVarStrings("${SIZE}") == "16");

    //Self references must terminate and leave the remaining placeholder intact.
    global.AddVar("LOOP", "${LOOP}");
    std::string loop = "prefix-${LOOP}-suffix";
    CHECK(global.ExpandVarStrings(loop) == "prefix-${LOOP}-suffix");

    global.RemoveVar("PADDING");
    CHECK(global.GetVarValue("PADDING").empty());
    global.ClearVars();
    CHECK(global.GetVarValue("SIZE").empty());

    global.AddAlias("old_class", "new_class");
    CHECK(global.HasAliasValue("old_class"));
    CHECK(global.GetAliasValue("old_class") == "new_class");
    global.RemoveAlias("old_class");
    CHECK(!global.HasAliasValue("old_class"));
    global.ClearAlias();
}

void TestMemoryThemeStartup()
{
    const std::vector<uint8_t> blob = BuildMemoryArchive(BuildEmbeddedResourceEntries());
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    ui::MemoryResParam memory(std::span<const uint8_t>(blob.data(), blob.size()));
    // Use the cross-platform default theme instead of the host platform's
    // native theme so the embedded archive contract is identical everywhere.
    memory.themePath = ui::FilePath("themes/default");
    REQUIRE(global.Startup(memory));
    CHECK(!global.Theme().GetThemeRootPath().IsEmpty());
    CHECK(global.Theme().GetDefaultThemeInfo().m_bSelectedTheme);
    CHECK(global.Theme().SwitchColorTheme(ui::FilePath("color_dark")));
    CHECK(global.Color().IsColorThemeDarkMode());

    ui::Window window;
    window.SetResourcePath(global.GetResourcePath());
    CHECK(window.OpenColorTheme(ui::FilePath("color_light")));
    CHECK(!window.IsColorThemeDarkMode());
    global.Shutdown();
}

void TestImageManagerCacheOwnership()
{
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(
        root, ui::FilePath("resources")));
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    REQUIRE(global.Startup(resources));
    struct ShutdownGuard {
        ~ShutdownGuard() { ui::GlobalManager::Instance().Shutdown(); }
    } guard;

    ui::ImageManager& imageManager = global.Image();
    // Keep the test synchronous: do not leave deferred release timers pending
    // while exercising cache ownership.
    imageManager.SetReleaseImageCallback(
        [](const std::shared_ptr<ui::IImage>&, const std::string&) { return false; });

    ui::ImageLoadParam loadParam;
    ui::ImageLoadPath loadPath;
    loadPath.m_imageFullPath = ui::FilePathUtil::JoinFilePath(
        root, ui::FilePath("resources/themes/default/render/autumn.png"));
    loadPath.m_pathType = ui::ImageLoadPathType::kLocalPath;
    loadParam.SetImageLoadPath(loadPath);
    loadParam.SetImageDpiScaleEnabled(false);
    loadParam.SetLoadDpiScale(100);

    bool fromCache = true;
    std::shared_ptr<ui::ImageInfo> first = imageManager.GetImage(
        loadParam, ui::SvgReplaceColorCallbackFunction(), fromCache);
    REQUIRE(first != nullptr);
    CHECK(!fromCache);
    CHECK(first->GetWidth() > 0);

    // A second lookup observes the cached shared owner.
    fromCache = false;
    std::shared_ptr<ui::ImageInfo> cached = imageManager.GetImage(
        loadParam, ui::SvgReplaceColorCallbackFunction(), fromCache);
    CHECK(cached == first);
    CHECK(fromCache);

    // Evict all cache entries. A retained owner survives eviction, while a fresh
    // lookup reports a cache miss and creates a new owner.
    imageManager.RemoveAllImages();
    CHECK(first->GetWidth() > 0);
    fromCache = true;
    std::shared_ptr<ui::ImageInfo> second = imageManager.GetImage(
        loadParam, ui::SvgReplaceColorCallbackFunction(), fromCache);
    REQUIRE(second != nullptr);
    CHECK(second != first);
    CHECK(!fromCache);

    // Destroying the stale evicted owner must not erase the replacement cache
    // entry for the same load key.
    first.reset();
    fromCache = false;
    std::shared_ptr<ui::ImageInfo> third = imageManager.GetImage(
        loadParam, ui::SvgReplaceColorCallbackFunction(), fromCache);
    CHECK(third == second);
    CHECK(fromCache);

    // After the last owner expires and the cache is cleared, lookup is absent
    // again and decodes a fresh image.
    second.reset();
    third.reset();
    imageManager.RemoveAllImages();
    fromCache = true;
    std::shared_ptr<ui::ImageInfo> fourth = imageManager.GetImage(
        loadParam, ui::SvgReplaceColorCallbackFunction(), fromCache);
    REQUIRE(fourth != nullptr);
    CHECK(!fromCache);
    fourth.reset();
    imageManager.RemoveAllImages();
    imageManager.SetReleaseImageCallback(ui::ReleaseImageCallback());
}

void TestImageFormats()
{
    ui::ImageDecoderFactory factory;
    AddAllImageDecoders(factory);
    std::vector<std::string> paths = {
        "resources/themes/default/render/autumn.png",
        "resources/themes/default/render/apng_test.png",
        "resources/themes/default/render/webp_test2.webp",
        "resources/themes/default/render/gif_test.gif",
        "resources/themes/default/render/icon_test.ico",
        "resources/themes/default/public/color/dropcur.cur",
        "resources/themes/default/render/bmp_test_24.bmp",
        "resources/themes/default/MultiLang/language.svg",
    };
#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO
    paths.push_back("resources/themes/default/render/jpg_test.jpg");
#endif
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    for (const std::string& relativePath : paths) {
        INFO(relativePath);
        std::vector<uint8_t> fileData;
        REQUIRE(ReadRepositoryFile(relativePath, fileData));
        ui::ImageDecodeParam memoryParam = MemoryImage(fileData);
        memoryParam.m_nIconSize = 256;
        auto memoryImage = factory.LoadImageData(memoryParam);
        REQUIRE(memoryImage != nullptr);
        CHECK((memoryImage->GetWidth() > 0 && memoryImage->GetHeight() > 0));

        ui::ImageDecodeParam pathParam;
        pathParam.m_bAssertEnabled = false;
        pathParam.m_nIconSize = 256;
        pathParam.m_imageFilePath = ui::FilePathUtil::JoinFilePath(root, ui::FilePath(relativePath));
        auto pathImage = factory.LoadImageData(pathParam);
        CHECK(pathImage != nullptr);
    }
}

void TestGifFrameSequenceOwnership()
{
    const std::string path = std::string(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT)) +
        "/resources/themes/default/render/gif_test.gif";
    struct GifCloser {
        void operator()(GifFileType* gif) const noexcept
        {
            if (gif != nullptr) {
                int errorCode = 0;
                DGifCloseFile(gif, &errorCode);
            }
        }
    };

    int errorCode = 0;
    GifFileType* rawGif = DGifOpenFileName(path.c_str(), &errorCode);
    REQUIRE(rawGif != nullptr);
    std::unique_ptr<GifFileType, GifCloser> gif(rawGif);

    ui::FrameSequence_gif sequence;
    REQUIRE(sequence.Init(gif.get()));
    const int width = sequence.GetWidth();
    const int height = sequence.GetHeight();
    const int frameCount = sequence.GetFrameCount();
    REQUIRE(width > 0);
    REQUIRE(height > 0);
    REQUIRE(frameCount > 0);

    std::vector<ui::Color8888> pixels(static_cast<size_t>(width) * static_cast<size_t>(height), 0);
    int previousFrame = -1;
    for (int frame = 0; frame < frameCount; ++frame) {
        INFO("frame " << frame);
        CHECK(sequence.DrawFrame(frame, pixels.data(), width, previousFrame));
        previousFrame = frame;
    }
    // Re-draw from the start to exercise repeated preserve-buffer use.
    CHECK(sequence.DrawFrame(0, pixels.data(), width, -1));

    // Clear is idempotent, releases owned frame arrays/buffer, and permits
    // initializing the sequence again from a fresh decoder.
    sequence.Clear();
    sequence.Clear();
    int secondError = 0;
    GifFileType* secondRaw = DGifOpenFileName(path.c_str(), &secondError);
    REQUIRE(secondRaw != nullptr);
    gif.reset(secondRaw);
    REQUIRE(sequence.Init(gif.get()));
    CHECK(sequence.GetFrameCount() == frameCount);
    sequence.Clear();
}

void TestCorruptAndMissingImages()
{
    ui::ImageDecoderFactory factory;
    AddAllImageDecoders(factory);
    std::vector<std::string> paths = {
        "resources/themes/default/render/autumn.png",
        "resources/themes/default/render/webp_test2.webp",
        "resources/themes/default/render/gif_test.gif",
        "resources/themes/default/render/icon_test.ico",
        "resources/themes/default/render/bmp_test_24.bmp",
        "resources/themes/default/MultiLang/language.svg",
    };
#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO
    paths.push_back("resources/themes/default/render/jpg_test.jpg");
#endif
    for (const std::string& relativePath : paths) {
        INFO(relativePath);
        std::vector<uint8_t> fileData;
        REQUIRE(ReadRepositoryFile(relativePath, fileData));
        const size_t truncatedSize = std::min<size_t>(16, fileData.size());
        std::vector<uint8_t> truncated(fileData.begin(), fileData.begin() + truncatedSize);
        ui::ImageDecodeParam truncatedParam = MemoryImage(truncated);
        CHECK(factory.LoadImageData(truncatedParam) == nullptr);

        std::vector<uint8_t> garbage = { 'n', 'o', 't', '-', 'a', 'n', '-', 'i', 'm', 'a', 'g', 'e' };
        ui::ImageDecodeParam garbageParam = MemoryImage(garbage);
        garbageParam.m_imageFilePath = ui::FilePath("garbage" + relativePath.substr(relativePath.find_last_of('.')));
        CHECK(factory.LoadImageData(garbageParam) == nullptr);
    }

    ui::ImageDecodeParam missing;
    missing.m_bAssertEnabled = false;
    missing.m_imageFilePath = ui::FilePathUtil::JoinFilePath(
        ui::FilePath(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT)),
        ui::FilePath("resources/themes/default/render/does-not-exist.png"));
    CHECK(factory.LoadImageData(missing) == nullptr);

    std::vector<uint8_t> pngData;
    REQUIRE(ReadRepositoryFile("resources/themes/default/render/autumn.png", pngData));
    ui::ImageDecodeParam limited = MemoryImage(pngData);
    limited.m_loadLimits.m_nMaxWidth = 2;
    CHECK(factory.LoadImageData(limited) == nullptr);
    CHECK(limited.m_bLoadLimitExceeded);
}

void TestParserRobustness()
{
    // Truncated and corrupted XML input must be rejected without throwing or
    // crashing, including through the attribute parser used for `${var}` values.
    const std::string validXml =
        "<Window caption='Title' width='100' height='50'>"
        "<VBox padding='4'><Label text='Hello ${NAME}'/></VBox></Window>";
    ui::WindowBuilder builder;
    for (size_t length = 0; length < validXml.size(); ++length) {
        ui::WindowBuilder truncated;
        CHECK((!truncated.ParseXmlData(validXml.substr(0, length)) ||
               length == validXml.size()));
    }
    for (size_t index = 0; index < validXml.size(); index += 7) {
        std::string mutated = validXml;
        mutated[index] = (mutated[index] == '<') ? '>' : '<';
        ui::WindowBuilder malformed;
        (void)malformed.ParseXmlData(mutated);
        (void)malformed.ParseXmlData(std::string(4096, '<'));
        (void)malformed.ParseXmlData(std::string(4096, '\0'));
    }

    // Deterministic mutation pass over the resource archive index; every rejected
    // or accepted archive must leave the manager either cleanly closed or open and
    // queryable.
    std::vector<uint8_t> archive = BuildMemoryArchive({
        { "a/hello.txt", { 'h', 'e', 'l', 'l', 'o' } },
        { "b/nested/data.bin", { 1, 2, 3, 4, 5, 6, 7, 8 } },
    });
    ui::MemoryResourceManager manager;
    for (size_t index = 0; index < archive.size(); ++index) {
        std::vector<uint8_t> mutated = archive;
        mutated[index] ^= 0xFF;
        ui::MemoryResourceManager candidate;
        const bool opened = candidate.Open(mutated.data(), mutated.size());
        if (opened) {
            CHECK(candidate.IsOpen());
            std::vector<unsigned char> output;
            (void)candidate.GetData(ui::FilePath("a/hello.txt"), output);
            candidate.Close();
        }
        CHECK(!candidate.IsOpen());
    }

    // Truncate and corrupt representative image files; the decoder factory must
    // return failure rather than crashing on malformed headers or payloads.
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(root, ui::FilePath("resources")));
    auto& global = ui::GlobalManager::Instance();
    REQUIRE(global.Startup(resources));
    struct ShutdownGuard {
        ~ShutdownGuard() { ui::GlobalManager::Instance().Shutdown(); }
    } guard;
    ui::ImageDecoderFactory factory;
    AddAllImageDecoders(factory);
    std::vector<uint8_t> pngData;
    REQUIRE(ReadRepositoryFile("resources/themes/default/render/autumn.png", pngData));
    for (size_t length = 0; length < pngData.size(); length += 13) {
        std::vector<uint8_t> truncated(pngData.begin(), pngData.begin() + length);
        ui::ImageDecodeParam param = MemoryImage(truncated);
        (void)factory.LoadImageData(param);
    }
    for (size_t index = 0; index < pngData.size(); index += 17) {
        std::vector<uint8_t> mutated = pngData;
        mutated[index] ^= 0xFF;
        ui::ImageDecodeParam param = MemoryImage(mutated);
        (void)factory.LoadImageData(param);
    }
}

void TestMemoryResourceManagerArchive()
{
    std::vector<uint8_t> pngData;
    REQUIRE(ReadRepositoryFile("resources/themes/default/render/autumn.png", pngData));
    std::vector<MemoryArchiveEntry> entries = {
        { "themes/default/render/autumn.png", pngData },
        { "README.txt", { 'h', 'e', 'l', 'l', 'o' } },
    };
    const std::vector<uint8_t> blob = BuildMemoryArchive(entries);
    const ui::FilePath imagePath("themes/default/render/autumn.png");
    const ui::FilePath missingPath("themes/default/render/missing.png");

    ui::MemoryResourceManager manager;
    CHECK(!manager.IsOpen());
    CHECK(!manager.IsDataExist(imagePath));
    std::vector<unsigned char> output = { 9 };
    CHECK(!manager.GetData(imagePath, output));
    CHECK(output.empty());

    REQUIRE(manager.Open(blob.data(), blob.size()));
    CHECK(manager.IsOpen());
    CHECK(manager.IsDataExist(imagePath));
    CHECK(manager.IsDataExist(ui::FilePath("THEMES\\DEFAULT\\RENDER\\AUTUMN.PNG")));
    CHECK(!manager.IsDataExist(missingPath));
    CHECK(manager.GetData(imagePath, output));
    CHECK(output == pngData);
    output = { 9 };
    CHECK(!manager.GetData(missingPath, output));
    CHECK(output.empty());
    std::vector<std::string> fileList;
    CHECK(manager.GetFileList(ui::FilePath("themes/default/render"), fileList));
    REQUIRE(fileList.size() == 1);
    CHECK(fileList[0] == "autumn.png");
    CHECK(manager.GetFileList(ui::FilePath("missing"), fileList));
    CHECK(fileList.empty());
    manager.Close();
    manager.Close();
    CHECK(!manager.IsOpen());
    CHECK(!manager.IsDataExist(imagePath));
    CHECK(!manager.GetData(imagePath, output));

    CHECK(!manager.Open(nullptr, 0));
    std::vector<uint8_t> badMagic = blob;
    badMagic[0] = 'X';
    CHECK(!manager.Open(badMagic.data(), badMagic.size()));
    std::vector<uint8_t> badVersion = blob;
    badVersion[4] = 2;
    CHECK(!manager.Open(badVersion.data(), badVersion.size()));
    CHECK(!manager.Open(blob.data(), 12));

    std::vector<uint8_t> truncatedIndex;
    AppendU32(truncatedIndex, 0x52495544);
    AppendU32(truncatedIndex, 1);
    AppendU32(truncatedIndex, 1);
    AppendU32(truncatedIndex, std::numeric_limits<uint32_t>::max());
    CHECK(!manager.Open(truncatedIndex.data(), truncatedIndex.size()));

    auto makeSingleEntryArchive = [](const std::string& path, uint64_t offset, uint64_t length) {
        std::vector<uint8_t> archive;
        AppendU32(archive, 0x52495544);
        AppendU32(archive, 1);
        AppendU32(archive, 1);
        AppendU32(archive, static_cast<uint32_t>(path.size()));
        archive.insert(archive.end(), path.begin(), path.end());
        AppendU64(archive, offset);
        AppendU64(archive, length);
        return archive;
    };

    const uint64_t indexEnd = 12 + 4 + std::string("a").size() + 16;
    std::vector<uint8_t> overflow = makeSingleEntryArchive(
        "a", std::numeric_limits<uint64_t>::max() - 1, 16);
    CHECK(!manager.Open(overflow.data(), overflow.size()));
    std::vector<uint8_t> overlapsHeader = makeSingleEntryArchive("a", 0, 4);
    CHECK(!manager.Open(overlapsHeader.data(), overlapsHeader.size()));
    std::vector<uint8_t> pastEnd = makeSingleEntryArchive("a", indexEnd, 4);
    CHECK(!manager.Open(pastEnd.data(), pastEnd.size()));
    std::vector<uint8_t> emptyData = makeSingleEntryArchive("a", indexEnd, 0);
    CHECK(manager.Open(emptyData.data(), emptyData.size()));
    CHECK(manager.IsDataExist(ui::FilePath("a")));
    CHECK(manager.GetData(ui::FilePath("a"), output));
    CHECK(output.empty());
    manager.Close();
}

void TestEmbeddedResourceImageLoading()
{
    const std::vector<uint8_t> blob = BuildMemoryArchive(BuildEmbeddedResourceEntries());
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    ui::MemoryResParam memory(std::span<const uint8_t>(blob.data(), blob.size()));
    memory.themePath = ui::FilePath("themes/default");
    REQUIRE(global.Startup(memory));

    ui::FilePath fullPath;
    std::vector<uint8_t> imageData;
    CHECK(global.Theme().GetResFile(ui::FilePath("render/embedded.png"), ui::FilePath(),
                                    fullPath, imageData));
    CHECK(!fullPath.IsEmpty());
    CHECK(!imageData.empty());
    CHECK(global.Theme().IsResFileExists(ui::FilePath("render/embedded.png"), ui::FilePath()));
    std::vector<uint8_t> missingData = { 9 };
    ui::FilePath missingFullPath;
    CHECK(!global.Theme().GetResFile(ui::FilePath("render/missing.png"), ui::FilePath(),
                                     missingFullPath, missingData));
    CHECK(missingFullPath.IsEmpty());
    CHECK(missingData.empty());

    ui::ImageDecodeParam param = MemoryImage(imageData);
    auto image = global.ImageDecoders().LoadImageData(param);
    REQUIRE(image != nullptr);
    CHECK((image->GetWidth() > 0 && image->GetHeight() > 0));
    global.Shutdown();
}

void TestThemeSwitchingContract()
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    const ui::FilePath sourceRoot(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(
        sourceRoot, ui::FilePath("resources")));
    REQUIRE(global.Startup(resources));

    int calls = 0;
    std::vector<ui::ThemeStyle> styles;
    auto callback = [&calls, &styles](const ui::ThemeInfo& info) {
        ++calls;
        styles.push_back(info.m_themeStyle);
    };
    global.Theme().AddThemeChangeCallback(callback, 77);
    global.Theme().AddThemeChangeCallback(callback, 77);
    CHECK(global.Theme().SwitchColorTheme(ui::FilePath("color_dark")));
    CHECK(calls == 1);
    CHECK((styles.size() == 1 && styles[0] == ui::ThemeStyle::kDark));
    CHECK(global.Color().IsColorThemeDarkMode());
    CHECK(!global.Theme().SwitchColorTheme(ui::FilePath("does_not_exist")));
    CHECK(calls == 1);
    CHECK(global.Theme().GetCurrentColorThemeInfo().m_themePath == ui::FilePath("color_dark"));
    CHECK(global.Color().IsColorThemeDarkMode());
    CHECK(global.Theme().SwitchColorTheme(ui::FilePath("color_light")));
    CHECK(calls == 2);
    CHECK((styles.size() == 2 && styles[1] == ui::ThemeStyle::kLight));
    CHECK(!global.Color().IsColorThemeDarkMode());

    // System appearance queries must resolve to one of the configured system paths.
    const ui::FilePath systemPath = global.Theme().GetSystemColorThemePath();
    CHECK((systemPath == ui::FilePath("color_dark") || systemPath == ui::FilePath("color_light")));
    CHECK(systemPath == (ui::SystemUtil::IsSystemThemeDarkMode()
        ? ui::FilePath("color_dark")
        : ui::FilePath("color_light")));
    // Following either system path lets SyncWithSystemColorTheme update the theme.
    CHECK(global.Theme().SyncWithSystemColorTheme());
    CHECK(global.Theme().GetCurrentColorThemeInfo().m_themePath == systemPath);
    CHECK(global.Color().IsColorThemeDarkMode() == ui::SystemUtil::IsSystemThemeDarkMode());

    const int callsBeforeRemove = calls;
    global.Theme().RemoveThemeChangeCallback(callback, 77);
    CHECK(global.Theme().SwitchColorTheme(ui::FilePath("color_dark")));
    CHECK(calls == callsBeforeRemove);
    global.Shutdown();
}

void TestRepeatedStartupShutdown()
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    const ui::FilePath sourceRoot(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(
        sourceRoot, ui::FilePath("resources")));
    std::vector<uint8_t> pngData;
    REQUIRE(ReadRepositoryFile("resources/themes/default/render/autumn.png", pngData));
    const ui::FilePath layout = ui::FilePathUtil::JoinFilePath(
        sourceRoot, ui::FilePath("resources/themes/default/move_control/app_item.xml"));
    for (int cycle = 0; cycle < 3; ++cycle) {
        INFO("cycle " << cycle);
        REQUIRE(global.Startup(resources));
        CHECK(global.GetRenderFactory() != nullptr);
        CHECK(global.Theme().GetDefaultThemeInfo().m_bSelectedTheme);
        ui::ImageDecodeParam param = MemoryImage(pngData);
        auto image = global.ImageDecoders().LoadImageData(param);
        CHECK(image != nullptr);
        ui::Window window;
        window.SetResourcePath(global.GetResourcePath());
        ui::Box* box = global.CreateBox(&window, layout);
        REQUIRE(box != nullptr);
        CHECK(box->GetItemCount() == 2);
        delete box;
        global.Shutdown();
        CHECK(global.GetRenderFactory() == nullptr);
        CHECK(global.GetResourcePath().IsEmpty());
    }
}

void TestTimerMessageLoop()
{
#if defined(DUI_BUILD_FOR_MACOS)
    ui::TimerManager timers;
    timers.Initialize(nullptr);
    TimerOwner owner;
    int calls = 0;
    bool terminate = false;
    timers.AddTimer(owner.GetWeakFlag(), [&]() {
        ++calls;
        terminate = true;
        ui::MessageLoop_MacOS::PostNoneEvent();
    }, 5, 1);
    ui::MessageLoop_MacOS loop;
    loop.RunUserLoop(terminate);
    CHECK(calls == 1);
    timers.Clear();
#endif
}

#if defined(DUI_MVVM)

/** Minimal observable used to exercise the binding substrate; needs no GUI. */
class TestObservable : public ui::binding::ObservableObject
{
public:
    TestObservable()
    {
        RegisterProperty("name", m_sName);
        RegisterProperty("title", m_sTitle);
    }

    void SetName(const std::string& strName)
    {
        if (m_sName == strName) {
            return; // an unchanged value must not raise, or every binding re-pulls
        }
        m_sName = strName;
        RaisePropertyChanged("name");
    }

    void RaiseEverything()
    {
        RaiseAllPropertiesChanged();
    }

    /** Re-point "name" at other storage, to cover the re-register path. */
    void RebindName(std::string& refValue)
    {
        RegisterProperty("name", refValue);
    }

private:
    std::string m_sName;
    std::string m_sTitle;
};

void TestBindingObservable()
{
    TestObservable observable;
    std::string strValue;

    // Registered properties are readable and writable by name.
    CHECK(observable.GetProperty("name", strValue));
    CHECK(strValue.empty());
    CHECK(observable.SetProperty("name", "hello"));
    CHECK(observable.GetProperty("name", strValue));
    CHECK(strValue == "hello");

    // Unknown names are rejected outright. This is what lets Bind() turn a typo
    // into a false return instead of a silent no-op.
    CHECK(!observable.GetProperty("nope", strValue));
    CHECK(!observable.SetProperty("nope", "x"));

    // Notifications carry the property name.
    std::vector<std::string> changedNames;
    const size_t nCallbackID = observable.AttachPropertyChanged(
        [&changedNames](const std::string& strName) { changedNames.push_back(strName); });
    CHECK(nCallbackID != 0);

    observable.SetName("first");
    CHECK(changedNames.size() == 1);
    CHECK(changedNames[0] == "name");

    // An unchanged value raises nothing (the guard lives in the subclass).
    observable.SetName("first");
    CHECK(changedNames.size() == 1);

    // Bulk invalidation reports an empty name, meaning "everything changed".
    observable.RaiseEverything();
    CHECK(changedNames.size() == 2);
    CHECK(changedNames[1].empty());

    // Detaching stops delivery.
    observable.DetachPropertyChanged(nCallbackID);
    observable.SetName("second");
    CHECK(changedNames.size() == 2);

    // A callback may detach itself while the notification is being delivered;
    // the engine iterates a copy for exactly this reason.
    size_t nSelfDetachID = 0;
    int nSelfDetachCalls = 0;
    nSelfDetachID = observable.AttachPropertyChanged([&](const std::string&) {
        ++nSelfDetachCalls;
        observable.DetachPropertyChanged(nSelfDetachID);
    });
    observable.SetName("third");
    CHECK(nSelfDetachCalls == 1);
    observable.SetName("fourth");
    CHECK(nSelfDetachCalls == 1);

    // Re-registering a name re-points it at the new storage.
    std::string strRebound;
    observable.RebindName(strRebound);
    CHECK(observable.SetProperty("name", "moved"));
    CHECK(strRebound == "moved");
}

#endif // DUI_MVVM

} // namespace

/** The render path walks text one code point at a time, in whatever encoding the
*   platform's std::string uses. These are the helpers it uses to do that.
*
*   The UTF-16 branch matters most here: on macOS std::string is UTF-8, so nothing else
*   in the suite ever exercises it. It is driven with explicit UTF-16 input instead,
*   which is also how a Windows build would reach it.
*/
void TestTextEncodingHelpers()
{
    //The encoding is a compile-time property of the character type's width.
    static_assert(ui::GetTextEncodingForCharType<char>() == SkTextEncoding::kUTF8);
    static_assert(ui::GetTextEncodingForCharType<char16_t>() == SkTextEncoding::kUTF16);
    static_assert(ui::GetTextEncodingForCharType<char32_t>() == SkTextEncoding::kUTF32);
    CHECK(ui::GetDStringTextEncoding() == ui::GetTextEncodingForCharType<std::string::value_type>());

    //A surrogate pair is ONE code point spanning 4 bytes, not two separate ones.
    //Getting this wrong is what used to split an emoji in half.
    {
        const char16_t text[] = { 0xD83D, 0xDE00, 0x0041 };//U+1F600, then 'A'
        const char* pCur = reinterpret_cast<const char*>(text);
        const char* pEnd = pCur + sizeof(text);

        ui::SkUnicharExtent cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF16);
        CHECK(cp.unichar == 0x1F600);
        CHECK(cp.nBytes == 4);

        cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF16);
        CHECK(cp.unichar == 0x0041);
        CHECK(cp.nBytes == 2);

        cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF16);
        CHECK(cp.nBytes == 0);//Nothing left to decode
        CHECK(pCur == pEnd);
    }

    //A lone high surrogate must not assert, must not read past the end, and must
    //still advance. A Windows std::string can legitimately hold one, and this is the
    //case that used to abort inside Skia's glyph lookup.
    {
        const char16_t text[] = { 0x0041, 0xD83D };//'A', then an unpaired high surrogate
        const char* pCur = reinterpret_cast<const char*>(text);
        const char* pEnd = pCur + sizeof(text);

        ui::SkUnicharExtent cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF16);
        CHECK(cp.unichar == 0x0041);

        cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF16);
        CHECK(cp.nBytes == 2);//Consumed the lone surrogate as a single unit
        CHECK(pCur == pEnd);  //Stopped exactly at the end, never past it
    }

    //UTF-8: a 4-byte sequence is one code point.
    {
        const char text[] = "\xF0\x9F\x98\x80" "A";//U+1F600, then 'A'
        const char* pCur = text;
        const char* pEnd = text + sizeof(text) - 1;//Exclude the terminator

        ui::SkUnicharExtent cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF8);
        CHECK(cp.unichar == 0x1F600);
        CHECK(cp.nBytes == 4);

        cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF8);
        CHECK(cp.unichar == 'A');
        CHECK(cp.nBytes == 1);
        CHECK(pCur == pEnd);
    }

    //UTF-8: a truncated sequence substitutes U+FFFD and still advances, so a caller
    //looping until the end terminates instead of over-reading.
    {
        const char text[] = "\xF0\x9F";//A 4-byte lead with only one continuation byte
        const char* pCur = text;
        const char* pEnd = text + sizeof(text) - 1;

        ui::SkUnicharExtent cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF8);
        CHECK(cp.unichar == 0xFFFD);
        CHECK(cp.nBytes == 1);
        CHECK(pCur <= pEnd);

        cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF8);
        CHECK(pCur == pEnd);
    }

    //UTF-32: one code point per 4 bytes.
    {
        const char32_t text[] = { 0x1F600, 0x0041 };
        const char* pCur = reinterpret_cast<const char*>(text);
        const char* pEnd = pCur + sizeof(text);

        ui::SkUnicharExtent cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF32);
        CHECK(cp.unichar == 0x1F600);
        CHECK(cp.nBytes == 4);

        cp = ui::SkUTF_NextUnicharExtent(&pCur, pEnd, SkTextEncoding::kUTF32);
        CHECK(cp.unichar == 0x0041);
        CHECK(pCur == pEnd);
    }
}

void TestColorConverterAndThemeGenerator()
{
    uint8_t a = 0, r = 0, g = 0, b = 0;
    CHECK(ui::ColorConverter::ParseHexColor("#FF112233", a, r, g, b));
    CHECK(((a == 0xFF) && (r == 0x11) && (g == 0x22) && (b == 0x33)));
    CHECK(!ui::ColorConverter::ParseHexColor("#FF11223", a, r, g, b));
    CHECK(ui::ColorConverter::RGBToHex(0xFF, 0x11, 0x22, 0x33) == "#FF112233");

    double h = 0.0, s = 0.0, l = 0.0;
    ui::ColorConverter::RGBToHSL(255, 0, 0, h, s, l);
    CHECK(std::fabs(h) < 0.01);
    CHECK(std::fabs(s - 1.0) < 0.01);
    CHECK(std::fabs(l - 0.5) < 0.01);
    uint8_t roundR = 0, roundG = 0, roundB = 0;
    ui::ColorConverter::HSLToRGB(h, s, l, roundR, roundG, roundB);
    CHECK(((roundR == 255) && (roundG == 0) && (roundB == 0)));

    CHECK(std::fabs(ui::ColorConverter::CalculateContrastRatio("#FF000000", "#FFFFFFFF") - 21.0) < 0.01);

    double L = 0.0, C = 0.0, H = 0.0;
    CHECK(ui::ColorConverter::RGBToOKLCH(255, 0, 0, L, C, H));
    CHECK(ui::ColorConverter::OKLCHToRGB(L, C, H, roundR, roundG, roundB) == 0);

    // Gradient generators cover every HSV sector and preserve exact sample
    // values after replacing the legacy macro-based loop bodies.
    std::vector<uint32_t> buffer(6, 0);
    ui::ColorConvert::HSV_HUE(buffer.data(), 6, 1.0, 1.0);
    CHECK(buffer == std::vector<uint32_t>({
        0x00ff0000u, 0x00ffff00u, 0x0000ff00u,
        0x0000ffffu, 0x000000ffu, 0x00ff00ffu }));
    ui::ColorConvert::HSV_SAT(buffer.data(), 6, 123.4, 0.8);
    CHECK(buffer == std::vector<uint32_t>({
        0x00ccccccu, 0x00aaccabu, 0x0088cc8bu,
        0x0066cc6bu, 0x0044cc4bu, 0x0022cc2bu }));
    ui::ColorConvert::HSV_VAL(buffer.data(), 6, 270.0, 0.6);
    CHECK(buffer == std::vector<uint32_t>({
        0x00000000u, 0x001d112au, 0x003b2255u,
        0x0059337fu, 0x007744aau, 0x009455d4u }));
    uint32_t untouched = 0xDEADBEEFu;
    ui::ColorConvert::HSV_HUE(&untouched, 0, 1.0, 1.0);
    CHECK(untouched == 0xDEADBEEFu);
    CHECK(((roundR >= 254) && (roundG <= 1) && (roundB <= 1)));

    const std::string themePath = std::string(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT)) +
                                  "/resources/themes/color_light/global.xml";
    ui::ThemeGenerator generator;
    CHECK(generator.LoadConfigFromXml(themePath));
    const std::string generatedXml = generator.GenerateTheme(220.0, 0.05, false);
    CHECK(!generatedXml.empty());
    CHECK(generatedXml.find("ThemeColor") != std::string::npos);
    CHECK(!generator.GetGeneratedColor("color_blue").empty());
}

TEST_CASE("SharePtr", "[core]") { TestSharePtr(); }
TEST_CASE("WeakCallback", "[core]") { TestWeakCallback(); }
TEST_CASE("ImageDecoderFactory", "[core]") { TestImageDecoderFactory(); }
TEST_CASE("Real image decoding", "[core]") { TestRealImageDecoding(); }
TEST_CASE("String and attributes", "[core]") { TestStringAndAttributes(); }
TEST_CASE("Geometry and DPI", "[core]") { TestGeometryAndDpi(); }
TEST_CASE("File path and XML", "[core]") { TestFilePathAndXml(); }
TEST_CASE("Resource file decode", "[core]") { TestResourceFileDecode(); }
TEST_CASE("FrameworkThread", "[core]") { TestFrameworkThread(); }
TEST_CASE("TimerManager", "[core]") { TestTimerManager(); }
TEST_CASE("Text encoding helpers", "[core]") { TestTextEncodingHelpers(); }
TEST_CASE("Color converter and theme generator", "[core]") { TestColorConverterAndThemeGenerator(); }
TEST_CASE("GlobalManager variables and aliases", "[core]") { TestGlobalManagerVariablesAndAliases(); }
TEST_CASE("Memory theme startup", "[core]") { TestMemoryThemeStartup(); }
#if defined(DUI_MVVM)
TEST_CASE("Binding observable", "[core]") { TestBindingObservable(); }
#endif
TEST_CASE("Image manager cache ownership", "[image-cache]")
{
    TestImageManagerCacheOwnership();
}
TEST_CASE("Image formats and corruption", "[image-formats]")
{
    // ICO and CUR materialize native bitmaps through the active render factory.
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(root, ui::FilePath("resources")));
    auto& global = ui::GlobalManager::Instance();
    REQUIRE(global.Startup(resources));
    struct ShutdownGuard {
        ~ShutdownGuard() { ui::GlobalManager::Instance().Shutdown(); }
    } guard;
    REQUIRE(global.GetRenderFactory() != nullptr);
    TestImageFormats();
    TestCorruptAndMissingImages();
}
TEST_CASE("GIF frame sequence ownership", "[gif-ownership]")
{
    TestGifFrameSequenceOwnership();
}
TEST_CASE("Memory resource archive", "[resource-archive]") { TestMemoryResourceManagerArchive(); }
TEST_CASE("Parser robustness", "[parser-robustness]") { TestParserRobustness(); }
TEST_CASE("Embedded resource image loading", "[embedded-resource-image]")
{
    TestEmbeddedResourceImageLoading();
}
TEST_CASE("Theme switching contract", "[theme-switching]") { TestThemeSwitchingContract(); }
TEST_CASE("Repeated startup and shutdown", "[repeated-teardown]") { TestRepeatedStartupShutdown(); }

TEST_CASE("Global manager startup", "[global-startup]") { TestGlobalManager(false); }
TEST_CASE("Global manager failure rollback", "[global-failure]") { TestGlobalManager(true); }
#if defined(DUI_BUILD_FOR_MACOS)
TEST_CASE("Timer message loop", "[timer-loop]") { TestTimerMessageLoop(); }
#endif
