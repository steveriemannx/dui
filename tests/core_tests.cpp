#include "dui/Core/Callback.h"
#include "dui/Core/ColorConverter.h"
#include "dui/Core/DpiManager.h"
#include "dui/Core/FrameworkThread.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/TimerManager.h"
#include "dui/Core/ThemeGenerator.h"
#include "dui/Core/UiMargin.h"
#include "dui/Core/UiRect.h"
#include "dui/Core/UiSize.h"
#include "dui/Core/WindowBuilder.h"
#include "dui/Core/Window.h"
#include "dui/Core/Box.h"
#include "dui/Control/RichEdit2.h"
#include "dui/Core/SharePtr.h"
#include "dui/RenderSkia/SkUtils.h"
#include "dui/Image/ImageDecoder_PNG.h"
#include "dui/Image/ImageDecoder_JPEG.h"
#include "dui/Image/ImageDecoder_WEBP.h"
#include "dui/Image/ImageDecoder_SVG.h"
#include "dui/Image/ImageDecoderFactory.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/FileUtil.h"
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
    const std::string root = std::string(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT)) + "/resources/";
    const std::vector<std::string> files = {
        "themes/macos26/global.xml",
        "themes/color_light/global.xml",
        "themes/color_dark/global.xml",
        "fonts/RobotoMono-Regular.ttf",
        "fonts/RobotoMono-Bold.ttf",
        "fonts/RobotoMono-Italic.ttf",
        "fonts/RobotoMono-BoldItalic.ttf",
        "lang/zh_CN.txt",
    };

    struct Entry {
        std::string path;
        std::vector<uint8_t> data;
    };
    std::vector<Entry> entries;
    for (const std::string& file : files) {
        Entry entry;
        entry.path = file;
        CHECK(ui::FileUtil::ReadFileData(ui::FilePath(root + file), entry.data));
        entries.push_back(std::move(entry));
    }

    // Build the DUI memory-resource blob: [magic, version, count] and
    // [path length, path, data offset, data length] followed by the data blocks.
    auto appendU32 = [](std::vector<uint8_t>& out, uint32_t value) {
        for (int i = 0; i < 4; ++i) {
            out.push_back((uint8_t)(value >> (i * 8)));
        }
    };
    auto appendU64 = [](std::vector<uint8_t>& out, uint64_t value) {
        for (int i = 0; i < 8; ++i) {
            out.push_back((uint8_t)(value >> (i * 8)));
        }
    };
    std::vector<uint8_t> blob;
    appendU32(blob, 0x52495544); // "DUIR"
    appendU32(blob, 1);
    appendU32(blob, (uint32_t)entries.size());
    size_t dataOffset = 12;
    for (const Entry& entry : entries) {
        dataOffset += 4 + entry.path.size() + 8 + 8;
    }
    for (const Entry& entry : entries) {
        appendU32(blob, (uint32_t)entry.path.size());
        blob.insert(blob.end(), entry.path.begin(), entry.path.end());
        appendU64(blob, (uint64_t)dataOffset);
        appendU64(blob, (uint64_t)entry.data.size());
        dataOffset += entry.data.size();
    }
    for (const Entry& entry : entries) {
        blob.insert(blob.end(), entry.data.begin(), entry.data.end());
    }

    ui::GlobalManager& global = ui::GlobalManager::Instance();
    ui::MemoryResParam memory(std::span<const uint8_t>(blob.data(), blob.size()));
    REQUIRE(global.Startup(memory));
    CHECK(!global.Theme().GetThemeRootPath().IsEmpty());
    CHECK(global.Theme().SwitchColorTheme(ui::FilePath("color_dark")));
    CHECK(global.Color().IsColorThemeDarkMode());

    ui::Window window;
    window.SetResourcePath(global.GetResourcePath());
    CHECK(window.OpenColorTheme(ui::FilePath("color_light")));
    CHECK(!window.IsColorThemeDarkMode());
    global.Shutdown();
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
TEST_CASE("Global manager startup", "[global-startup]") { TestGlobalManager(false); }
TEST_CASE("Global manager failure rollback", "[global-failure]") { TestGlobalManager(true); }
#if defined(DUI_BUILD_FOR_MACOS)
TEST_CASE("Timer message loop", "[timer-loop]") { TestTimerMessageLoop(); }
#endif
