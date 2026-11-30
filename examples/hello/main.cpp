#include "dui/dui.h"
#include "MainForm.h"
#include "dui/Utils/UiBuilder.h"

int main()
{
    //The theme comes from the build target: a PolluxOS build (DUI_OS_POLLUXOS)
    //runs every dui window on themes/polluxos, a plain FreeBSD build on the
    //framework's themes/freebsd.
    return ui::Run<MainForm>("Hello");
}
