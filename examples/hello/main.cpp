#include "dui/dui.h"
#include "MainForm.h"
#include "dui/Utils/UiBuilder.h"

int main()
{
    //Hello is the example that shows the PolluxOS look, so it loads the theme
    //the desktop components use (themes/polluxos) instead of the platform's
    //example theme (themes/freebsd on FreeBSD).
    return ui::RunWithTheme<MainForm>("Hello", ui::FilePath("themes/polluxos"));
}
