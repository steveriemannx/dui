#ifndef DUI_UTILS_DIALOG_H_
#define DUI_UTILS_DIALOG_H_

#include "dui/Utils/WinImplBase.h"

#include <functional>
#include <vector>

namespace ui
{

/** Generic modal dialog
*   Features:
*   1. The content area can hold arbitrary XML fragments (containers, control combinations), specified by the caller via SetContentXml
*   2. The bottom button area is customized by the caller (count, text, default button), not limited to MessageBoxWnd's fixed combinations
*   3. Displayed modally via Window::DoModal, blocking the parent window, and returns the index of the clicked button
*   4. Supports cancelling with the ESC key or the title bar close button; the default button initially receives focus and is triggered by Enter
*   5. Titles and button text support multilingual IDs (SetTextIdMode)
*   The window layout is assembled by this class at runtime (title bar + content area + button area) and requires no extra XML file.
*/
class DUI_API Dialog : public ui::WindowImplBase
{
    typedef ui::WindowImplBase BaseClass;

public:
    /** Return value for cancel/close (ESC, title bar close button)
    */
    static constexpr int32_t kResultCancel = -1;

    /** Return value for dialog creation failure (distinguished from the cancel semantics)
    */
    static constexpr int32_t kResultFailed = -2;

public:
    Dialog();
    virtual ~Dialog() override;

    /** Sets the window title
    * @param [in] title Title text; when SetTextIdMode(true), this is a multilingual ID
    */
    void SetTitle(const std::string& title);

    /** Sets whether text uses multilingual IDs (affects the title and button text; default false)
    * @param [in] bTextId true means treat as a multilingual ID, false means use the raw text directly
    */
    void SetTextIdMode(bool bTextId);

    /** Whether multilingual IDs are used
    */
    bool IsTextIdMode() const;

    /** Sets the resource directory (relative to the resource root), default public
    * @param [in] skinFolder Resource subdirectory; resource paths in the content XML should preferably be relative to the resource root
    */
    void SetSkinFolder(const std::string& skinFolder);

    /** Sets the window size (excluding shadow), default 480 x 360, minimum 160 x 120
    * @param [in] nWidth Width; values below 160 are treated as 160
    * @param [in] nHeight Height; values below 120 are treated as 120
    */
    void SetSize(int32_t nWidth, int32_t nHeight);

    /** Whether to show the title bar (default true); when hidden, the dialog can only be closed via ESC or a button
    * @param [in] bVisible true shows the title bar, false hides it
    */
    void SetTitleBarVisible(bool bVisible);

    /** Sets the XML fragment of the content area
    * @param [in] contentXml Can contain arbitrary controls/containers, e.g. "<VBox>...</VBox>";
    *                        when empty, the content area is left blank
    */
    void SetContentXml(const std::string& contentXml);

    /** Adds a bottom button (arranged from left to right in the order added)
    * @param [in] id Button ID; must be non-empty and unique; after DoModal returns it can be obtained via GetClickedButtonId
    * @param [in] text Button text; when SetTextIdMode(true) and this ID exists, it is treated as a multilingual ID
    * @param [in] bDefault Whether it is the default button (blue style; receives initial focus when the window opens)
    * @return true if added successfully; returns false when id is empty or duplicates an existing button (the button is not added)
    */
    bool AddButton(const std::string& id, const std::string& text, bool bDefault = false);

    /** Sets the callback after window initialization completes, used to dynamically populate data into the content area
    * @param [in] callback Parameter is the current Dialog object
    */
    void AttachInit(std::function<void(Dialog*)> callback);

    /** Button click callback: executed before closing the dialog, used to read content data or validate input
    * @param [in] callback Parameters are the current Dialog object and the index of the clicked button;
    *                      returning true closes the dialog, returning false keeps it open
    */
    void AttachButtonClick(std::function<bool(Dialog*, int32_t)> callback);

    /** Shows the dialog modally
    * @param [in] pParentWindow Parent window; may be nullptr
    * @return Index of the clicked button (including the default button triggered by Enter);
    *         returns kResultCancel on cancel/close and kResultFailed on creation failure
    */
    int32_t DoModal(ui::WindowBase* pParentWindow);

    /** Gets the index of the clicked button (-1 on cancel/close or creation failure)
    * @return Index of the clicked button (starting from 0); returns -1 when no button was clicked
    */
    int32_t GetClickedButtonIndex() const;

    /** Gets the ID of the clicked button (empty on cancel/close)
    * @return ID of the clicked button; returns an empty string when no button was clicked
    */
    std::string GetClickedButtonId() const;

public:
    /** Gets the resource directory (relative to the resource root, default "public")
    * @return Resource directory name
    */
    virtual std::string GetSkinFolder() override;

    /** Gets the window layout XML (dynamically generated by this class at runtime, no separate XML file needed)
    * @return XML string of the window layout
    */
    virtual std::string GetSkinFile() override;

protected:
    /** After window creation completes: sets title, binds button events and sets default focus
    */
    virtual void OnInitWindow() override;

    /** When the window is about to close, unregisters the Enter-key allow registration
    */
    virtual void OnPreCloseWindow() override;

    /** Key down: enables the button focus rectangle display during TAB navigation
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Modifier key state (Ctrl/Shift/Alt, etc.)
    * @param [in] nativeMsg Platform-native message
    * @param [out] bHandled Whether the message has been handled
    * @return Message handling result
    */
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

private:
    /** Base of the button result code passed to CloseWnd
    *   Avoids conflicts with framework close parameters (kWindowCloseNormal/OK/Cancel); this encoding is internal only
    */
    static constexpr int32_t kResultButtonBase = 100;

    /** Button configuration
    */
    struct ButtonItem
    {
        std::string id;         // Button ID
        std::string text;       // Button text or multilingual ID
        bool bDefault;      // Whether it is the default button
    };

    /** Assembles the window XML (title bar + content area + button area)
    * @return Assembled window XML string
    */
    std::string BuildWindowXml();

    /** Returns the index of the default button: prefers the button marked as default, otherwise returns the first button
    * @return Index of the default button; returns -1 when there are no buttons
    */
    int32_t GetDefaultButtonIndex() const;

    /** Escapes an XML attribute value
    * @param [in] text Raw text to escape
    * @return Escaped text (& < > " ' are converted to their corresponding XML entities)
    */
    static std::string XmlEscape(const std::string& text);

private:
    // Window title
    std::string m_title;

    // Content area XML fragment
    std::string m_contentXml;

    // Resource directory
    std::string m_skinFolder;

    // Button list
    std::vector<ButtonItem> m_buttons;

    // Window size
    int32_t m_nWidth;
    int32_t m_nHeight;

    // Whether text is a multilingual ID
    bool m_bTextId;

    // Whether to show the title bar
    bool m_bTitleBarVisible;

    // Initialization callback
    std::function<void(Dialog*)> m_initCallback;

    // Button click callback (returning false prevents closing)
    std::function<bool(Dialog*, int32_t)> m_buttonClickCallback;

    // Index of the clicked button
    int32_t m_nClickedIndex;
};

}//namespace ui

#endif //DUI_UTILS_DIALOG_H_
