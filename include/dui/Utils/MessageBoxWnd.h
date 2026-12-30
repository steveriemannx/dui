#ifndef DUI_UTILS_MESSAGE_BOX_WND_H_
#define DUI_UTILS_MESSAGE_BOX_WND_H_

#include "dui/Utils/WinImplBase.h"
#include "dui/Control/Label.h"
#include "dui/Control/Button.h"

namespace ui
{

/** Modal message box with custom-drawn skin
*   Features:
*   1. Supports 5 button combinations: OK / OK+Cancel / Yes+No / Yes+No+Cancel / Retry+Cancel
*   2. Supports 4 standard icons: information/warning/error/question, or no icon
*   3. Displayed modally via Window::DoModal, blocking the parent window and returning the button clicked by the user
*   4. Supports ESC key and title-bar close button for canceling; Enter triggers the default button
*   5. Message text supports multiple lines (automatic wrapping), and the window height adapts to the text
*   6. Button text can be customized by the caller (for multi-language scenarios)
*/
class DUI_API MessageBoxWnd : public ui::WindowImplBase
{
    typedef ui::WindowImplBase BaseClass;

public:
    /** Flag bits for individual buttons; can be combined bitwise
    */
    enum ButtonFlag : uint32_t
    {
        kButtonOK      = 0x01,  //"OK" button
        kButtonCancel  = 0x02,  //"Cancel" button
        kButtonYes     = 0x04,  //"Yes" button
        kButtonNo      = 0x08,  //"No" button
        kButtonRetry   = 0x10   //"Retry" button
    };

    /** Common button combinations (corresponding to Win32 MessageBox MB_* styles)
    */
    enum ButtonFlags : uint32_t
    {
        kButtonsOK            = kButtonOK,
        kButtonsOKCancel      = kButtonOK | kButtonCancel,
        kButtonsYesNo         = kButtonYes | kButtonNo,
        kButtonsYesNoCancel   = kButtonYes | kButtonNo | kButtonCancel,
        kButtonsRetryCancel   = kButtonRetry | kButtonCancel
    };

    /** Icon types
    */
    enum IconType : uint32_t
    {
        kIconNone      = 0,  //No icon
        kIconInfo      = 1,  //Information (blue i)
        kIconWarning   = 2,  //Warning (yellow !)
        kIconError     = 3,  //Error (red X)
        kIconQuestion  = 4   //Question (blue ?)
    };

    /** Modal return values, consistent with Win32 MessageBox ID* return values:
    *   IDOK=1 IDCANCEL=2 IDRETRY=4 IDYES=6 IDNO=7
    */
    enum Result : int32_t
    {
        kResultOK      = 1,
        kResultCancel  = 2,
        kResultRetry   = 4,
        kResultYes     = 6,
        kResultNo      = 7
    };

    /** Custom button text (uses default text when an entry is empty)
    */
    struct ButtonText
    {
        std::string ok;       //OK
        std::string cancel;   //Cancel
        std::string yes;      //Yes
        std::string no;       //No
        std::string retry;    //Retry
    };

public:
    /** Displays a message box modally
    * @param [in] pParentWindow Parent window (inoperable while modal); may be nullptr
    * @param [in] text Message content; supports '\n' line breaks and wraps long text automatically
    * @param [in] title Window title
    * @param [in] buttonFlags Button combination; see enum ButtonFlags
    * @param [in] iconType Icon type; see enum IconType
    * @param [in] pButtonText Custom button text; may be nullptr (use default text)
    * @param [in] bTextId All texts (text, title, pButtonText) are multi-language IDs, supporting language switching
    * @return Returns the button selected by the user (enum Result); returns -1 if window creation fails
    */
    static int32_t Show(ui::Window* pParentWindow,
                        const std::string& text,
                        const std::string& title,
                        uint32_t buttonFlags = kButtonsOK,
                        IconType iconType = kIconNone,
                        const ButtonText* pButtonText = nullptr,
                        bool bTextId = false);

private:
    MessageBoxWnd();
    virtual ~MessageBoxWnd() override;

    /** Gets the window skin directory
    * @return Returns the window skin directory (relative path; current implementation is public/messagebox)
    */
    virtual std::string GetSkinFolder() override;

    /** Gets the window skin XML description file
    * @return Returns the skin XML file name (relative to the GetSkinFolder() directory; current implementation is messagebox.xml)
    */
    virtual std::string GetSkinFile() override;

    /** After window creation completes, fills the text/icon and shows/hides buttons according to the parameters
    */
    virtual void OnInitWindow() override;

    /** Unregisters the Enter key pass-through when the window is about to close
    */
    virtual void OnPreCloseWindow() override;

    /** Key down: enables the focus rectangle display of function buttons on demand during TAB navigation (to avoid showing the focus ring immediately when first popped up)
    */
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

private:
    /** Initializes button visibility, text, styles and events according to the button combination
    */
    void InitButtons();

    /** Returns the return value of the default button: prefers "OK", then "Yes", and finally "Retry"
    */
    int32_t GetDefaultResult() const;

    /** Normalizes the DoModal return value:
    *   The Enter key returns kResultOK, but maps to the default button when the combination has no "OK";
    *   The ESC key, title-bar close button, and clicking the "Cancel" button uniformly return the cancel semantics (kResultCancel);
    *   even if the combination has no "Cancel" button, it must not map to the default button, preventing the user from triggering an affirmative action when abandoning the selection.
    */
    static int32_t NormalizeResult(int32_t nResult, uint32_t buttonFlags);

private:
    //Message content
    std::string m_text;

    //Window title
    std::string m_title;

    //Button combination flags
    uint32_t m_buttonFlags;

    //Icon type
    IconType m_iconType;

    //Button text
    ButtonText m_buttonText;

    //Message content control
    ControlPtrT<Label> m_pTextLabel;

    //Title bar text control
    ControlPtrT<Label> m_pTitleLabel;

    //Icon control
    ControlPtrT<Control> m_pIconControl;

    //All texts (text, title, pButtonText) are multi-language IDs, supporting language switching
    bool m_bTextId;
};

} //namespace ui

#endif // DUI_UTILS_MESSAGE_BOX_WND_H_
