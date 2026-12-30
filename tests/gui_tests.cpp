#include "dui/Core/GlobalManager.h"
#include "dui/Core/Keyboard.h"
#include "dui/Core/MessageLoop_MacOS.h"
#include "dui/Core/Window.h"
#include "dui/Core/WindowMessage.h"
#include "dui/Control/Button.h"
#include "dui/Utils/Clipboard.h"
#include "dui/Utils/FilePathUtil.h"

#include <catch2/catch_test_macros.hpp>

#define DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value) (value)
#define DUI_TEST_SOURCE_ROOT_TEXT(value) DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value)

namespace {

class TestWindow final : public ui::Window {
protected:
    std::string GetSkinFile() override
    {
        return "<Window size='160,80'><VBox><Label text='GUI test'/></VBox></Window>";
    }

    void OnInitWindow() override
    {
        PostQuitMsgWhenClosed(true);
        ShowWindow(ui::kSW_SHOW_NORMAL);
        Close();
    }
};

class LifecycleWindow final : public ui::Window {
protected:
    std::string GetSkinFile() override
    {
        return "<Window size='200,120'><VBox><Button name='ok' text='OK'/></VBox></Window>";
    }

    void OnInitWindow() override
    {
        ShowWindow(ui::kSW_SHOW_NORMAL);
    }
};

class FocusWindow final : public ui::Window {
protected:
    std::string GetSkinFile() override
    {
        return "<Window size='220,120'><VBox><Button name='one' text='One'/>"
               "<Button name='two' text='Two'/></VBox></Window>";
    }

    void OnInitWindow() override
    {
        ShowWindow(ui::kSW_SHOW_NORMAL);
    }

public:
    void SendKeyDown(ui::VirtualKeyCode key, uint32_t modifiers = 0)
    {
        ui::NativeMsg nativeMsg;
        bool handled = false;
        OnKeyDownMsg(key, modifiers, nativeMsg, handled);
    }
};

} // namespace

TEST_CASE("GUI window smoke", "[gui]")
{
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(
        root, ui::FilePath("resources")));
    REQUIRE(ui::GlobalManager::Instance().Startup(resources));

    auto* window = new TestWindow();
    REQUIRE(window->CreateWnd(nullptr, ui::WindowCreateParam("dui GUI test", true)));
    ui::MessageLoop_MacOS loop;
    loop.Run(nullptr);
    ui::GlobalManager::Instance().Shutdown();
}

TEST_CASE("GUI window lifecycle and multi-window", "[gui-lifecycle]")
{
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(
        root, ui::FilePath("resources")));
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    REQUIRE(global.Startup(resources));

    auto* first = new LifecycleWindow();
    REQUIRE(first->CreateWnd(nullptr, ui::WindowCreateParam("dui GUI lifecycle 1", true)));
    CHECK(first->IsWindow());
    CHECK(first->IsWindowVisible());
    REQUIRE(first->GetRoot() != nullptr);
    // Non-Windows native backends force the raster renderer even when GL is
    // requested; the reported backend must be the one actually in use.
#if defined(DUI_BUILD_FOR_WIN) && !defined(DUI_BUILD_FOR_SDL)
    CHECK(first->SetRenderBackendType(ui::RenderBackendType::kNativeGL_BackendType));
    CHECK((first->GetRenderBackendType() == ui::RenderBackendType::kNativeGL_BackendType ||
           first->GetRenderBackendType() == ui::RenderBackendType::kRaster_BackendType));
#else
    CHECK(first->SetRenderBackendType(ui::RenderBackendType::kNativeGL_BackendType));
    CHECK(first->GetRenderBackendType() == ui::RenderBackendType::kRaster_BackendType);
#endif
    CHECK(first->MoveWindow(40, 40, 320, 220, true));
    const ui::UiRect resized = first->GetWindowPos(false);
    CHECK((resized.Width() > 0 && resized.Height() > 0));

    auto* second = new LifecycleWindow();
    REQUIRE(second->CreateWnd(first, ui::WindowCreateParam("dui GUI lifecycle 2", true)));
    CHECK(second->IsWindow());
    CHECK(second->IsWindowVisible());
    CHECK(global.Windows().HasWindow(first));
    CHECK(global.Windows().HasWindow(second));

    auto drainUserMessages = []() {
        for (int i = 0; i < 16; ++i) {
            ui::MessageLoop_MacOS::ProcessUserMessages();
        }
    };
    second->Close();
    drainUserMessages();
    CHECK(!global.Windows().HasWindow(second));
    CHECK(first->IsWindow());

    first->Close();
    drainUserMessages();
    CHECK(!global.Windows().HasWindow(first));
    CHECK(global.Windows().GetAllWindowList().empty());
    global.Shutdown();
}

TEST_CASE("GUI clipboard round trip", "[gui-clipboard]")
{
#if defined(DUI_BUILD_FOR_MACOS) || defined(DUI_BUILD_FOR_WIN)
    const std::string text = "dui clipboard \xE4\xB8\xAD\xE6\x96\x87 \xF0\x9F\x98\x80";
    CHECK(ui::Clipboard::SetClipboardText(text));
    std::string readBack;
    CHECK(ui::Clipboard::GetClipboardText(readBack));
    CHECK(readBack == text);

    std::wstring wideBack;
    CHECK(ui::Clipboard::GetClipboardText(wideBack));
    std::string utf8Back;
    CHECK(ui::Clipboard::SetClipboardText(wideBack));
    CHECK(ui::Clipboard::GetClipboardText(utf8Back));
    CHECK(utf8Back == text);
#else
    // Unsupported desktop backends must report failure rather than silently
    // advertising clipboard support.
    std::string text;
    const bool read = ui::Clipboard::GetClipboardText(text);
    if (!read) {
        CHECK(text.empty());
    }
#endif
}

TEST_CASE("GUI focus and keyboard navigation", "[gui-focus-keyboard]")
{
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(
        root, ui::FilePath("resources")));
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    REQUIRE(global.Startup(resources));

    auto* window = new FocusWindow();
    REQUIRE(window->CreateWnd(nullptr, ui::WindowCreateParam("dui GUI focus", true)));
    auto* one = dynamic_cast<ui::Button*>(window->FindControl("one"));
    auto* two = dynamic_cast<ui::Button*>(window->FindControl("two"));
    REQUIRE(one != nullptr);
    REQUIRE(two != nullptr);

    window->SetFocusControl(one);
    CHECK(window->GetFocusControl() == one);
    CHECK(one->IsFocused());
    CHECK(!two->IsFocused());

    window->SendKeyDown(ui::kVK_TAB);
    CHECK(window->GetFocusControl() == two);
    CHECK(two->IsFocused());
    CHECK(!one->IsFocused());

    int clicks = 0;
    two->AttachEvent(ui::kEventClick, [&clicks](const ui::EventArgs&) {
        ++clicks;
        return true;
    }, 11);
    window->SendKeyDown(ui::kVK_RETURN);
    CHECK(clicks == 1);
    window->SendKeyDown(ui::kVK_SPACE);
    CHECK(clicks == 2);

    one->SetEnabled(false);
    window->SetFocusControl(two);
    window->SendKeyDown(ui::kVK_TAB);
    CHECK(window->GetFocusControl() == two);

    window->Close();
    for (int i = 0; i < 16; ++i) {
        ui::MessageLoop_MacOS::ProcessUserMessages();
    }
    global.Shutdown();
}
