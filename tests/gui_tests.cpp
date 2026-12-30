#include "dui/Core/GlobalManager.h"
#include "dui/Core/MessageLoop_MacOS.h"
#include "dui/Core/Window.h"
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
