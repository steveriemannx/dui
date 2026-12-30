#include "dui/Control/RichEdit_Windows.h"
#include "dui/Control/RichEditHost_Windows.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Core/WindowMessage.h"
#include "dui/Core/ControlDropTarget.h"
#include "dui/Core/ScrollBar.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/BitmapHelper_Windows.h"
#include "dui/Utils/PerformanceUtil.h"
#include "dui/Render/IRender.h"
#include "dui/Render/AutoClip.h"
#include "dui/Animation/AnimationManager.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Control/Menu.h"
#include "dui/Box/VBox.h"
#include "dui/Control/Button.h"

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)

#include "dui/Core/ControlDropTargetImpl_Windows.h"
#include "dui/Core/ControlDropTargetUtils.h"

namespace ui {

/** Implementation of the drag-and-drop interface (drop-in operations only)
*/
class RichEditDropTarget : public ControlDropTarget_Windows
{
public:
    RichEditDropTarget(RichEdit* pRichEdit, ITextServices* pTextServices):
        m_pRichEdit(pRichEdit),
        m_pTextServices(pTextServices),
        m_nStartChar(0),
        m_nEndChar(0)
    {
    }

    //IDropTarget::DragEnter
    virtual int32_t DragEnter(void* pDataObj, uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect) override
    {
        HRESULT hr = S_FALSE;
        if (m_pTextServices == nullptr) {
            return hr;
        }
        m_dropTextList.clear();
        m_dropFileList.clear();

        //Record the selection and scroll bar position (restore the original state when the operation is canceled)
        if (m_pRichEdit != nullptr) {
            m_pRichEdit->GetSel(m_nStartChar, m_nEndChar);
            m_scrollPos = m_pRichEdit->GetScrollPos();
        }

        ControlDropTargetImpl_Windows::ParseWindowsDataObject(pDataObj, m_dropTextList, m_dropFileList);
        if ((m_pRichEdit != nullptr) && !m_dropFileList.empty()){
            if (!m_pRichEdit->IsEnableDropFile()) {
                //File drag-and-drop is not supported
                return hr;
            }
            //File drag-and-drop is supported; return directly
            return S_OK;
        }

        IDropTarget* pDropTarget = nullptr;
        HRESULT txResult = m_pTextServices->TxGetDropTarget(&pDropTarget);
        if (SUCCEEDED(txResult) && (pDropTarget != nullptr)) {
            DWORD dwEffect = DROPEFFECT_NONE;
            if (pdwEffect != nullptr) {
                dwEffect = *pdwEffect;
            }
            hr = pDropTarget->DragEnter((IDataObject*)pDataObj, grfKeyState, POINTL{ pt.x, pt.y }, &dwEffect);
            if (pdwEffect != nullptr) {
                *pdwEffect = dwEffect;
            }
            pDropTarget->Release();
        }
        return hr;
    }

    //IDropTarget::DragOver
    virtual int32_t DragOver(uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect) override
    {
        HRESULT hr = S_FALSE;
        if (m_pTextServices == nullptr) {
            return hr;
        }

        if ((m_pRichEdit != nullptr) && !m_dropFileList.empty()) {
            if (!m_pRichEdit->IsEnableDropFile()) {
                //File drag-and-drop is not supported
                return hr;
            }
            //File drag-and-drop is supported; check whether the filter conditions are met
            std::string fileTypes = m_pRichEdit->GetDropFileTypes();
            if (!ControlDropTargetUtils::IsFilteredFileTypes(fileTypes, m_dropFileList)) {
                //File type does not satisfy the filter conditions
                return hr;
            }
            //File drag-and-drop is supported; return directly
            return S_OK;
        }
        if ((m_pRichEdit != nullptr) && !m_dropTextList.empty()) {
            //Text drop operation: validate
            if (!m_pRichEdit->IsMultiLine()) {
                if (m_dropTextList.size() > 1) {
                    //Dropped text has multiple lines; invalid
                    return hr;
                }
            }
            if (m_pRichEdit->IsNumberOnly()) {
                //Numeric mode
                if (m_dropTextList.size() > 1) {
                    //Dropped text has multiple lines; invalid
                    return hr;
                }

                std::string dropText = m_dropTextList.front();
                if (!dropText.empty()) {
                    size_t count = dropText.size();
                    for (size_t index = 0; index < count; ++index) {
                        if (dropText[index] == L'\0') {
                            break;
                        }
                        if ((dropText[index] > L'9') || (dropText[index] < L'0')) {
                            //Contains non-digit characters; dropping is prohibited
                            return hr;
                        }
                    }
                }
            }
            std::string limitChars = m_pRichEdit->GetLimitChars();
            if (!limitChars.empty()) {
                //Restricted characters are configured
                for (const std::string& dropText: m_dropTextList) {
                    size_t count = dropText.size();
                    for (size_t index = 0; index < count; ++index) {
                        if (dropText[index] == L'\0') {
                            break;
                        }
                        bool bMatch = false;
                        for (const std::string::value_type ch : limitChars) {
                            if (ch == dropText[index]) {
                                bMatch = true;
                                break;
                            }
                        }
                        if (!bMatch) {
                            //Contains invalid characters; dropping is prohibited
                            return hr;
                        }
                    }
                }
            }
        }

        IDropTarget* pDropTarget = nullptr;
        HRESULT txResult = m_pTextServices->TxGetDropTarget(&pDropTarget);
        if (SUCCEEDED(txResult) && (pDropTarget != nullptr)) {
            //Forward to the text service
            DWORD dwEffect = DROPEFFECT_NONE;
            if (pdwEffect != nullptr) {
                dwEffect = *pdwEffect;
            }
            hr = pDropTarget->DragOver(grfKeyState, POINTL{ pt.x, pt.y }, &dwEffect);
            if (pdwEffect != nullptr) {
                *pdwEffect = dwEffect;
            }
            pDropTarget->Release();
            pDropTarget = nullptr;

            if ((hr == S_OK) && (dwEffect != DROPEFFECT_NONE)) {
                //On success, move the cursor of the current RichEdit control to the mouse position to make the drop target position visible
                if (m_pRichEdit != nullptr) {
                    UiPoint clientPt = pt;
                    m_pRichEdit->ScreenToClient(clientPt);
                    if (!m_pRichEdit->IsFocused()) {
                        //Must be set as the focused control, otherwise CharFromPos will fail
                        m_pRichEdit->SetFocus();
                    }                    
                    int32_t pos = m_pRichEdit->CharFromPos(clientPt);
                    if (pos >= 0) {
                        UiPoint charPt = m_pRichEdit->PosFromChar(pos);
                        m_pRichEdit->SetCaretPos(charPt.x, charPt.y);
                        m_pRichEdit->ShowCaret(true);
                    }
                }
            }
        }
        return hr;
    }

    //IDropTarget::DragLeave
    virtual int32_t DragLeave(void) override
    {
        m_dropTextList.clear();
        m_dropFileList.clear();

        HRESULT hr = S_FALSE;
        if (m_pTextServices == nullptr) {
            return hr;
        }
        IDropTarget* pDropTarget = nullptr;
        HRESULT txResult = m_pTextServices->TxGetDropTarget(&pDropTarget);
        if (SUCCEEDED(txResult) && (pDropTarget != nullptr)) {
            hr = pDropTarget->DragLeave();
            pDropTarget->Release();
        }

        //Restore the original state when dragging leaves
        if (m_pRichEdit != nullptr) {
            m_pRichEdit->SetSel(m_nStartChar, m_nEndChar);
            m_pRichEdit->SetScrollPos(m_scrollPos);
        }
        return hr;
    }

    //IDropTarget::Drop
    virtual int32_t Drop(void* pDataObj, uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect) override
    {
        m_dropTextList.clear();
        m_dropFileList.clear();

        HRESULT hr = S_FALSE;

        std::vector<std::string> dropTextList;
        std::vector<std::string> dropFileList;
        ControlDropTargetImpl_Windows::ParseWindowsDataObject(pDataObj, dropTextList, dropFileList);
        if (m_pRichEdit != nullptr) {
            if (!dropFileList.empty()) {
                //File drop operation
                if (!m_pRichEdit->IsEnableDropFile()) {
                    //File drag-and-drop is not supported
                    return hr;
                }
                //File drag-and-drop is supported; check whether the filter conditions are met
                std::string fileTypes = m_pRichEdit->GetDropFileTypes();
                if (!ControlDropTargetUtils::IsFilteredFileTypes(fileTypes, dropFileList)) {
                    //File type does not satisfy the filter conditions
                    return hr;
                }

                //Remove unsupported files
                ControlDropTargetUtils::RemoveUnsupportedFiles(dropFileList, fileTypes);
                if (dropFileList.empty()) {
                    return hr;
                }

                ControlDropData_Windows data;
                data.m_pDataObj = pDataObj;
                data.m_grfKeyState = grfKeyState;
                UiPoint ptClient(pt);
                m_pRichEdit->ScreenToClient(ptClient);
                data.m_ptClientX = ptClient.x;
                data.m_ptClientY = ptClient.y;
                data.m_dwEffect = (pdwEffect != nullptr) ? *pdwEffect : 0;
                data.m_hResult = S_OK;
                data.m_bHandled = false;

                data.m_fileList = dropFileList;

                EventArgs msg;
                msg.SetSender(m_pRichEdit);
                msg.eventType = EventType::kEventDropData;
                msg.vkCode = VirtualKeyCode::kVK_None;
                msg.wParam = kControlDropTypeWindows;
                msg.lParam = (LPARAM)&data;
                msg.ptMouse = pt;
                m_pRichEdit->ScreenToClient(msg.ptMouse);
                msg.modifierKey = 0;
                msg.eventData = 0;

                m_pRichEdit->SendEventMsg(msg);
                if (pdwEffect != nullptr) {
                    *pdwEffect = data.m_dwEffect;
                }
                return data.m_hResult;
            }
        }

        if (m_pTextServices == nullptr) {
            return hr;
        }
        IDropTarget* pDropTarget = nullptr;
        HRESULT txResult = m_pTextServices->TxGetDropTarget(&pDropTarget);
        if (SUCCEEDED(txResult) && (pDropTarget != nullptr)) {
            DWORD dwEffect = DROPEFFECT_NONE;
            if (pdwEffect != nullptr) {
                dwEffect = *pdwEffect;
            }
            hr = pDropTarget->Drop((IDataObject*)pDataObj, grfKeyState, POINTL{ pt.x, pt.y }, &dwEffect);
            if (pdwEffect != nullptr) {
                *pdwEffect = dwEffect;
            }
            pDropTarget->Release();
        }
        return hr;
    }

private:
    /** RichEdit interface
    */
    RichEdit* m_pRichEdit;

    /** Text service interface
    */
    ITextServices* m_pTextServices;

    /** Text data
    */
    std::vector<std::string> m_dropTextList;

    /** File path data
    */
    std::vector<std::string> m_dropFileList;

    /** Original selection state
    */
    int32_t m_nStartChar;
    int32_t m_nEndChar;
    UiSize64 m_scrollPos;
};

RichEdit::RichEdit(Window* pWindow) :
    ScrollBox(pWindow, new Layout),
    m_pRichHost(nullptr), 
    m_bWantTab(false),
    m_bWantReturn(false),
    m_bWantCtrlReturn(false),
    m_bAllowPrompt(false),
    m_bSelAllEver(false),         
    m_bNoSelOnKillFocus(true), 
    m_bSelAllOnFocus(false),
    m_bHideSelection(false),
    m_bContextMenuShown(false),
    m_bNoCaretReadonly(false),
    m_bIsCaretVisible(false),
    m_bIsComposition(false),
    m_bFocusFromTab(false),
    m_iCaretPosX(0),
    m_iCaretPosY(0),
    m_iCaretWidth(0),
    m_iCaretHeight(0),
    m_sFontId(),
    m_sTextColor(),
    m_sDisabledTextColor(),
    m_sPromptColor(),
    m_sPromptText(),
    m_drawCaretFlag(),
    m_pFocusedImage(nullptr),
    m_bUseControlCursor(false),
    m_bEnableWheelZoom(false),
    m_bEnableDefaultContextMenu(false),
#ifdef DUI_RICHEDIT_SUPPORT_RICHTEXT
    m_pControlDropTarget(nullptr),
#endif
    m_bDisableTextChangeEvent(false),
    m_maxNumber(INT64_MAX),
    m_minNumber(INT64_MIN),
    m_pSpinBox(nullptr),
    m_nSpinStep(1),
    m_pClearButton(nullptr),
    m_bClearButtonEnabled(true),
    m_pShowPasswordButton(nullptr),
    m_nFocusBottomBorderSize(0),
    m_fRowSpacingMul(1.0f),
    m_bReplaceNewline(false)
{
    //Create the RichEditHost interface
    m_pRichHost = new RichEditHost(this);
    ASSERT(m_pRichHost->GetTextServices() != nullptr);
    m_richCtrl.SetTextServices(m_pRichHost->GetTextServices());

    //Initialize whether selected text is hidden
    m_bHideSelection = m_pRichHost->IsHideSelection();

    //Keyboard focus feedback for interactive controls: show the focus rectangle by default (drawn only after keyboard operations, not mouse operations)
    SetShowFocusedRect(true);

    //Interactive controls are included in the Tab key focus cycle by default
    SetTabStop(true);
}

RichEdit::~RichEdit()
{
#ifdef DUI_RICHEDIT_SUPPORT_RICHTEXT
    if (m_pControlDropTarget != nullptr) {
        delete m_pControlDropTarget;
        m_pControlDropTarget = nullptr;
    }
#endif
    if( m_pRichHost != nullptr) {
        m_richCtrl.SetTextServices(nullptr);
        m_pRichHost->ShutdownTextServices();
        m_pRichHost->Release();
        m_pRichHost = nullptr;
    }
    if (m_pFocusedImage != nullptr) {
        delete m_pFocusedImage;
        m_pFocusedImage = nullptr;
    }
    m_pLimitChars.reset();
}

void RichEdit::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "vscrollbar") {
        //Vertical scroll bar
        if (StringUtil::IsValueTrue(strValue)) {
            EnableScrollBar(true, GetHScrollBar() != nullptr);
            if (m_pRichHost != nullptr) {
                m_pRichHost->SetVScrollBar(true);
            }
        }
        else {
            EnableScrollBar(false, GetHScrollBar() != nullptr);
            if (m_pRichHost != nullptr) {
                m_pRichHost->SetVScrollBar(false);
            }
        }
    }
    else if (strName == "hscrollbar") {
        //Horizontal scroll bar
        if (StringUtil::IsValueTrue(strValue)) {
            EnableScrollBar(GetVScrollBar() != nullptr, true);
            if (m_pRichHost != nullptr) {
                m_pRichHost->SetHScrollBar(true);
            }
        }
        else {
            EnableScrollBar(GetVScrollBar() != nullptr, false);
            if (m_pRichHost != nullptr) {
                m_pRichHost->SetHScrollBar(false);
            }
        }
    }
    else if ((strName == "single_line") || (strName == "singleline")) {
        SetMultiLine(!StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "multi_line") || (strName == "multiline")) {
        SetMultiLine(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "readonly") {
        SetReadOnly(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "password") {
        SetPasswordMode(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "show_password") {
        SetShowPassword(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "password_char") {
        if (!strValue.empty()) {
            SetPasswordChar(strValue.front());
        }
    }
    else if (strName == "flash_password_char") {
        SetFlashPasswordChar(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "number_only") || (strName == "number")) {
        SetNumberOnly(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "max_number") {
        SetMaxNumber(StringUtil::StringToInt64(strValue));
    }
    else if (strName == "min_number") {
        SetMinNumber(StringUtil::StringToInt64(strValue));
    }
    else if (strName == "number_format") {
        SetNumberFormat64(strValue);
    }
    else if (strName == "text_align") {
        //Horizontal alignment
        if (strValue.find("left") != std::string::npos) {
            SetTextHAlignType(HorAlignType::kAlignLeft);
        }        
        else if (strValue.find("hcenter") != std::string::npos) {
            SetTextHAlignType(HorAlignType::kAlignCenter);
        }
        else if (strValue.find("right") != std::string::npos) {
            SetTextHAlignType(HorAlignType::kAlignRight);
        }

        //Vertical alignment
        if (strValue.find("top") != std::string::npos) {
            SetTextVAlignType(VerAlignType::kAlignTop);
        }        
        else if (strValue.find("vcenter") != std::string::npos) {
            SetTextVAlignType(VerAlignType::kAlignCenter);
        }
        else if (strValue.find("bottom") != std::string::npos) {
            SetTextVAlignType(VerAlignType::kAlignBottom);
        }
    }
    else if ((strName == "text_padding") || (strName == "textpadding")) {
        UiPadding rcTextPadding;
        AttributeUtil::ParsePaddingValue(strValue.c_str(), rcTextPadding);
        SetTextPadding(rcTextPadding, true);
    }
    else if ((strName == "text_color") || (strName == "normal_text_color") || (strName == "normaltextcolor")) {
        SetTextColor(strValue);
    }
    else if ((strName == "disabled_text_color") || (strName == "disabledtextcolor")) {
        SetDisabledTextColor(strValue);
    }
    else if ((strName == "caret_color") || (strName == "caretcolor")) {
        //Set the caret color
        SetCaretColor(strValue);
    }
    else if ((strName == "prompt_mode") || (strName == "promptmode")) {
        //Prompt mode
        m_bAllowPrompt = (StringUtil::IsValueTrue(strValue)) ? true : false;
    }
    else if ((strName == "prompt_color") || (strName == "promptcolor")) {
        //Prompt text color
        m_sPromptColor = strValue;
    }
    else if ((strName == "prompt_text") || (strName == "prompttext")) {
        //Prompt text
        SetPromptText(strValue);
    }
    else if ((strName == "prompt_text_id") || (strName == "prompt_textid") || (strName == "prompttextid")) {
        //Prompt text ID
        SetPromptTextId(strValue);
    }
    else if ((strName == "focused_image") || (strName == "focusedimage")) {
        SetFocusedImage(strValue);
    }
    else if (strName == "font") {
        SetFontId(strValue);
    }
    else if (strName == "text") {
        if (IsReplaceNewline()) {
            //Replace the two characters backslash + n with a newline character
            StringUtil::ReplaceAll("\\n", "\n", strValue);
        }
        SetText(strValue);
    }
    else if ((strName == "text_id") || (strName == "textid")) {
        std::string strText = GlobalManager::Instance().Lang().GetStringByID(strValue);
        if (IsReplaceNewline()) {
            //Replace the two characters backslash + n with a newline character
            StringUtil::ReplaceAll("\\n", "\n", strText);
        }
        SetText(strText);
    }
    else if ((strName == "want_tab") || (strName == "wanttab")) {
        SetWantTab(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "want_return") || (strName == "want_return_msg") || (strName == "wantreturnmsg")) {
        SetWantReturn(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "want_ctrl_return") || (strName == "return_msg_want_ctrl") || (strName == "returnmsgwantctrl")) {
        SetWantCtrlReturn(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "limit_text") || (strName == "max_char") || (strName == "maxchar")) {
        //Limit the maximum number of characters
        SetLimitText(StringUtil::StringToInt32(strValue));
    }
    else if (strName == "limit_chars") {
        //Restrict which characters may be entered
        SetLimitChars(strValue);
    }
    else if (strName == "word_wrap") {
        //Whether to wrap lines automatically
        SetWordWrap(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "no_caret_readonly") {
        //Read-only mode; do not show the caret
        SetNoCaretReadonly();
    }
    else if (strName == "default_context_menu") {
        //Whether to use the default context menu
        SetEnableDefaultContextMenu(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "spin_class") {
        SetSpinClass(strValue);
    }
    else if (strName == "clear_btn_class") {
        SetClearBtnClass(strValue);
    }
    else if (strName == "show_password_btn_class") {
        SetShowPasswordBtnClass(strValue);
    }
    else if (strName == "wheel_zoom") {
        //Set whether Ctrl + mouse wheel can adjust the zoom level
        SetEnableWheelZoom(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "hide_selection") {
        //Whether to hide selected content
        SetHideSelection(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "focused_bottom_border_size") || (strName == "focus_bottom_border_size")) {
        //Bottom border size in the focused state
        SetFocusedBottomBorderSize(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "focused_bottom_border_color") || (strName == "focus_bottom_border_color")) {
        //Bottom border color in the focused state
        SetFocusedBottomBorderColor(strValue);
    }
    else if ((strName == "select_all_on_focused") || (strName == "select_all_on_focus")) {
        //Whether to select all when receiving focus
        SetSelAllOnFocus(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "row_spacing_mul") {
        SetRowSpacingMul(StringUtil::StringToFloat(strValue.c_str(), nullptr));
    }
    else if (strName == "row_spacing_add") {
        //This attribute is not supported; ignore it
    }
    else if (strName == "enable_drag_out") {
        //This attribute is not supported; ignore it
    }
    else if (strName == "replace_newline") {
        // Set whether to replace newline escapes (replace the string "\\n" with a newline character "\n")
        SetReplaceNewline(StringUtil::IsValueTrue(strValue));
    }

#ifdef DUI_RICHEDIT_SUPPORT_RICHTEXT
    else if (strName == "zoom") {
        //Zoom level:
        //Set the zoom level: wParam is the zoom numerator, lParam is the zoom denominator,
        // "wParam,lParam" displays at the zoom ratio numerator/denominator; valid range: 1/64 < (wParam / lParam) < 64.
        // Example: "0,0" disables zoom, "2,1" zooms to 200%, and "1,2" zooms to 50%
        UiSize zoomValue;
        AttributeUtil::ParseSizeValue(strValue.c_str(), zoomValue);
        if ((zoomValue.cx >= 0) && (zoomValue.cx <= 64) &&
            (zoomValue.cy >= 0) && (zoomValue.cy <= 64)) {
            m_richCtrl.SetZoom(zoomValue.cx, zoomValue.cy);
        }
    }    
    else if ((strName == "auto_vscroll") || (strName == "autovscroll")) {
        //Scroll the text up by one page automatically when the user presses ENTER on the last line.
        if (m_pRichHost != nullptr) {
            m_pRichHost->SetAutoVScroll(StringUtil::IsValueTrue(strValue));
        }
    }
    else if ((strName == "auto_hscroll") || (strName == "autohscroll")) {
        //Scroll the text right by 10 characters automatically when the user types a character at the end of a line.
        //When the user presses Enter, the control scrolls all text back to position zero.
        if (m_pRichHost != nullptr) {
            m_pRichHost->SetAutoHScroll(StringUtil::IsValueTrue(strValue));
        }
    }
    else if ((strName == "rich_text") || (strName == "rich")) {
        //Whether rich text is enabled
        SetRichText(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "auto_detect_url") {
        //Whether to detect URLs automatically and display them as hyperlinks
        SetAutoURLDetect(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "allow_beep") {
        //Whether to allow beep sounds
        SetAllowBeep(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "save_selection") {
        //If TRUE, the selection boundaries are saved while the control is inactive.
        //If FALSE, the selection boundaries may be reset to start = 0, length = 0 when the control becomes active again.
        SetSaveSelection(StringUtil::IsValueTrue(strValue));
    }    
#else
    else if (strName == "zoom") {
        //Zoom level:
        //Set the zoom level: wParam is the zoom numerator, lParam is the zoom denominator,
        // "wParam,lParam" displays at the zoom ratio numerator/denominator; valid range: 1/64 < (wParam / lParam) < 64.
        // Example: "0,0" disables zoom, "2,1" zooms to 200%, and "1,2" zooms to 50%
        //UiSize zoomValue;
        //AttributeUtil::ParseSizeValue(strValue.c_str(), zoomValue);
        //if ((zoomValue.cx >= 0) && (zoomValue.cx <= 64) &&
        //    (zoomValue.cy >= 0) && (zoomValue.cy <= 64)) {
        //    m_richCtrl.SetZoom(zoomValue.cx, zoomValue.cy);
        //}
    }    
    else if ((strName == "auto_vscroll") || (strName == "autovscroll")) {
        //Scroll the text up by one page automatically when the user presses ENTER on the last line.
        //if (m_pRichHost != nullptr) {
        //    m_pRichHost->SetAutoVScroll(StringUtil::IsValueTrue(strValue));
        //}
    }
    else if ((strName == "auto_hscroll") || (strName == "autohscroll")) {
        //Scroll the text right by 10 characters automatically when the user types a character at the end of a line.
        //When the user presses Enter, the control scrolls all text back to position zero.
        //if (m_pRichHost != nullptr) {
        //    m_pRichHost->SetAutoHScroll(StringUtil::IsValueTrue(strValue));
        //}
    }
    else if ((strName == "rich_text") || (strName == "rich")) {
        //Whether rich text is enabled
        //SetRichText(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "auto_detect_url") {
        //Whether to detect URLs automatically and display them as hyperlinks
        //SetAutoURLDetect(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "allow_beep") {
        //Whether to allow beep sounds
        //SetAllowBeep(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "save_selection") {
        //If TRUE, the selection boundaries are saved while the control is inactive.
        //If FALSE, the selection boundaries may be reset to start = 0, length = 0 when the control becomes active again.
        //SetSaveSelection(StringUtil::IsValueTrue(strValue));
    }
#endif

    //Attributes supported by some SDL versions but not by this version; skip them
    else if (strName == "selection_bkcolor") {
    }
    else if (strName == "inactive_selection_bkcolor") {
    }
    else if (strName == "current_row_bkcolor") {
    }
    else if (strName == "inactive_current_row_bkcolor") {
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void RichEdit::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    UiPadding rcTextPadding = GetTextPadding();
    rcTextPadding = Dpi().GetScalePadding(rcTextPadding, nOldDpiScale);
    SetTextPadding(rcTextPadding, false);

    //Update font size
    CHARFORMAT2W cf;
    memset(&cf, 0, sizeof(CHARFORMAT2W));
    cf.cbSize = sizeof(CHARFORMAT2W);
    m_richCtrl.GetDefaultCharFormat(cf);
    cf.yHeight = Dpi().GetScaleInt((int32_t)cf.yHeight, nOldDpiScale);
    cf.dwMask |= CFM_SIZE;
    m_richCtrl.SetDefaultCharFormat(cf);

    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

bool RichEdit::IsWantTab() const
{
    return m_bWantTab;
}

void RichEdit::SetWantTab(bool bWantTab)
{
    m_bWantTab = bWantTab;
}

bool RichEdit::CanPlaceCaptionBar() const
{
    return true;
}

bool RichEdit::IsWantReturn() const
{
    return m_bWantReturn;
}

void RichEdit::SetWantReturn(bool bWantReturn)
{
    m_bWantReturn = bWantReturn;
}

bool RichEdit::IsWantCtrlReturn() const
{
    return m_bWantCtrlReturn;
}

void RichEdit::SetWantCtrlReturn(bool bWantCtrlReturn)
{
    m_bWantCtrlReturn = bWantCtrlReturn;
}

bool RichEdit::IsReadOnly() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsReadOnly();
    }
    return false;
}

void RichEdit::SetReadOnly(bool bReadOnly)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetReadOnly(bReadOnly);
    }
}

bool RichEdit::IsPasswordMode() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsPassword();
    }
    return false;
}

void RichEdit::SetPasswordMode(bool bPasswordMode)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetPassword(bPasswordMode);
    }
}

void RichEdit::SetShowPassword(bool bShow)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetShowPassword(bShow);
    }
}

bool RichEdit::IsShowPassword() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsShowPassword();
    }
    return false;
}

void RichEdit::SetPasswordChar(std::wstring::value_type ch)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetPasswordChar(ch);
    }
}

void RichEdit::SetFlashPasswordChar(bool bFlash)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetFlashPasswordChar(bFlash);
    }
}

bool RichEdit::IsFlashPasswordChar() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsFlashPasswordChar();
    }
    return false;
}

bool RichEdit::IsNumberOnly() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsNumberOnly();
    }
    return false;
}

void RichEdit::SetNumberOnly(bool bNumberOnly)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetNumberOnly(bNumberOnly);
    }
}

void RichEdit::SetMaxNumber(int64_t maxNumber)
{
    m_maxNumber = maxNumber;
}

int64_t RichEdit::GetMaxNumber() const
{
    return m_maxNumber;
}

void RichEdit::SetMinNumber(int64_t minNumber)
{
    m_minNumber = minNumber;
}

int64_t RichEdit::GetMinNumber() const
{
    return m_minNumber;
}

void RichEdit::SetNumberFormat64(const std::string& numberFormat)
{
    m_numberFormat = numberFormat;
}

std::string RichEdit::GetNumberFormat64() const
{
    return m_numberFormat.c_str();
}

bool RichEdit::IsWordWrap() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsWordWrap();
    }
    return false;
}

void RichEdit::SetWordWrap(bool bWordWrap)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetWordWrap(bWordWrap);
    }
}

bool RichEdit::IsMultiLine() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsMultiLine();
    }
    return false;
}

void RichEdit::SetMultiLine(bool bMultiLine)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetMultiLine(bMultiLine);
    }
}

std::string RichEdit::GetFontId() const
{
    return m_sFontId.c_str();
}

void RichEdit::SetFontId(const std::string& strFontId)
{
    if (m_sFontId != strFontId) {
        m_sFontId = strFontId;
        SetFontIdInternal(strFontId);
    }
}

UiFont RichEdit::GetFontInfo() const
{
    CHARFORMAT2W cf = { {0} };
    cf.cbSize = sizeof(CHARFORMAT2W);
    if (IsRichText()) {
        GetSelectionCharFormat(cf);
    }
    else {
        GetDefaultCharFormat(cf);
    }

    UiFont uiFont;
    if (cf.dwMask & CFM_SIZE) {
        HWND hWnd = GetWindowHWND();
        HDC hDC = ::GetDC(hWnd);
        constexpr const int32_t LY_PER_INCH = 1440;
        uiFont.m_fontSize = ::MulDiv(cf.yHeight, ::GetDeviceCaps(hDC, LOGPIXELSY), LY_PER_INCH);
        if (uiFont.m_fontSize < 0) {
            uiFont.m_fontSize = -uiFont.m_fontSize;
        }
        ::ReleaseDC(hWnd, hDC);
    }
    else {
        //In rich text mode, a mixed selection may not contain font size information
        uiFont.m_fontSize = 0;
    }
    if (cf.dwMask & CFM_BOLD) {
        uiFont.m_bBold = cf.dwEffects & CFE_BOLD ? true : false;
    }
    if (cf.dwMask & CFM_ITALIC) {
        uiFont.m_bItalic = cf.dwEffects & CFE_ITALIC ? true : false;
    }
    if (cf.dwMask & CFM_UNDERLINE) {
        uiFont.m_bUnderline = cf.dwEffects & CFE_UNDERLINE ? true : false;
    }
    if (cf.dwMask & CFM_STRIKEOUT) {
        uiFont.m_bStrikeOut = cf.dwEffects & CFE_STRIKEOUT ? true : false;
    }
    if (cf.dwMask & CFM_FACE) {
        uiFont.m_fontName = StringConvert::WStringToT(cf.szFaceName);
    }
    else {
        //In rich text mode, a mixed selection may not contain font name information
        uiFont.m_fontName.clear();
    }
    return uiFont;
}

bool RichEdit::SetFontInfo(const UiFont& fontInfo)
{
    UiFont oldFontInfo = GetFontInfo();
    if (fontInfo == oldFontInfo) {
        return false;
    }

    CHARFORMAT2W charFormat = { {0} };
    charFormat.cbSize = sizeof(CHARFORMAT2W);
    if (IsRichText()) {
        GetSelectionCharFormat(charFormat);
    }
    else {
        GetDefaultCharFormat(charFormat);
    }
    charFormat.dwMask = 0;
    if (!fontInfo.m_fontName.empty() && (oldFontInfo.m_fontName != fontInfo.m_fontName)) {
        charFormat.dwMask |= CFM_FACE;
        std::wstring fontName = StringConvert::TToWString(fontInfo.m_fontName.c_str());
        ui::StringUtil::StringCopy(charFormat.szFaceName, fontName.c_str());
    }
    if ((fontInfo.m_fontSize > 0) && (oldFontInfo.m_fontSize != fontInfo.m_fontSize)) {
        charFormat.dwMask |= CFM_SIZE;
        charFormat.yHeight = ConvertToFontHeight(fontInfo.m_fontSize);
    }
    if (oldFontInfo.m_bBold != fontInfo.m_bBold) {
        charFormat.dwMask |= CFM_BOLD;
        if (fontInfo.m_bBold) {
            charFormat.dwEffects |= CFE_BOLD;
        }
        else {
            charFormat.dwEffects &= ~CFE_BOLD;
        }
    }
    if (oldFontInfo.m_bItalic != fontInfo.m_bItalic) {
        charFormat.dwMask |= CFM_ITALIC;
        if (fontInfo.m_bItalic) {
            charFormat.dwEffects |= CFE_ITALIC;
        }
        else {
            charFormat.dwEffects &= ~CFE_ITALIC;
        }
    }
    if (oldFontInfo.m_bUnderline != fontInfo.m_bUnderline) {
        charFormat.dwMask |= CFM_UNDERLINE;
        if (fontInfo.m_bUnderline) {
            charFormat.dwEffects |= CFE_UNDERLINE;
        }
        else {
            charFormat.dwEffects &= ~CFE_UNDERLINE;
        }
    }
    if (oldFontInfo.m_bStrikeOut != fontInfo.m_bStrikeOut) {
        charFormat.dwMask |= CFM_STRIKEOUT;
        if (fontInfo.m_bStrikeOut) {
            charFormat.dwEffects |= CFE_STRIKEOUT;
        }
        else {
            charFormat.dwEffects &= ~CFE_STRIKEOUT;
        }
    }
    if (IsRichText()) {
        SetSelectionCharFormat(charFormat);
    }
    else {
        //In plain text mode, SCF_DEFAULT only sets the default format (affects subsequently entered text),
        //SCF_ALL must also be used so existing text in the control also receives the new format
        SetDefaultCharFormat(charFormat);
        m_richCtrl.SetCharFormat(charFormat, SCF_ALL);
    }
    ASSERT(GetFontInfo() == fontInfo);
    return true;
}

std::string RichEdit::GetCurrentFontId() const
{
    return GetFontId();
}

void RichEdit::SetTextColor(const std::string& dwTextColor)
{
    m_sTextColor = dwTextColor;
    if (IsEnabled()) {
        UiColor dwTextColor2 = GetUiColor(dwTextColor);
        SetTextColorInternal(dwTextColor2);
    }
}

std::string RichEdit::GetTextColor() const
{
    if (!m_sTextColor.empty()) {
        return m_sTextColor.c_str();
    }
    else {
        if (GetWindow() != nullptr) {
            return GetWindow()->GetDefaultTextColor();
        }
        else {
            return GlobalManager::Instance().Color().GetDefaultTextColor();
        }
    }
}

std::string RichEdit::GetSelectionTextColor() const
{
    CHARFORMAT2W cf;
    ZeroMemory(&cf, sizeof(CHARFORMAT2W));
    cf.cbSize = sizeof(CHARFORMAT2W);
    m_richCtrl.GetSelectionCharFormat(cf);
    UiColor dwTextColor;
    dwTextColor.SetFromCOLORREF(cf.crTextColor);
    return GetColorString(dwTextColor);
}

void RichEdit::SetSelectionTextColor(const std::string& textColor)
{
    if (!textColor.empty()) {
        UiColor dwTextColor = GetUiColor(textColor);
        CHARFORMAT2W cf;
        ZeroMemory(&cf, sizeof(CHARFORMAT2W));
        cf.cbSize = sizeof(CHARFORMAT2W);
        m_richCtrl.GetSelectionCharFormat(cf);
        cf.dwMask = CFM_COLOR;
        cf.crTextColor = dwTextColor.ToCOLORREF((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode());
        cf.dwEffects &= ~CFE_AUTOCOLOR;
        BOOL bRet = m_richCtrl.SetSelectionCharFormat(cf);
        ASSERT_UNUSED_VARIABLE(bRet);
    }
}

void RichEdit::SetDisabledTextColor(const std::string& dwTextColor)
{
    m_sDisabledTextColor = dwTextColor;
    if (!IsEnabled()) {
        UiColor dwTextColor2 = GetUiColor(dwTextColor);
        SetTextColorInternal(dwTextColor2);
    }
}

std::string RichEdit::GetDisabledTextColor() const
{
    if (!m_sDisabledTextColor.empty()) {
        return m_sDisabledTextColor.c_str();
    }
    else {
        if (GetWindow() != nullptr) {
            return GetWindow()->GetDefaultDisabledTextColor();
        }
        else {
            return GlobalManager::Instance().Color().GetDefaultDisabledTextColor();
        }        
    }
}

int32_t RichEdit::GetLimitText() const
{
    return m_richCtrl.GetLimitText();
}

void RichEdit::SetLimitText(int32_t iChars)
{
    if (iChars < 0) {
        iChars = 0;
    }
    m_richCtrl.SetLimitText(iChars);
}

std::string RichEdit::GetLimitChars() const
{
    if (m_pLimitChars != nullptr) {
        return StringConvert::WStringToT(m_pLimitChars.get());
    }
    else {
        return std::string();
    }
}

void RichEdit::SetLimitChars(const std::string& limitChars)
{
    m_pLimitChars.reset();
    std::wstring limitCharsW = StringConvert::TToWString(limitChars);
    if (!limitCharsW.empty()) {
        size_t nLen = limitCharsW.size() + 1;
        m_pLimitChars.reset(new std::wstring::value_type[nLen]);
        memset(m_pLimitChars.get(), 0, nLen * sizeof(std::wstring::value_type));
        StringUtil::StringCopy(m_pLimitChars.get(), nLen, limitCharsW.c_str());
    }
}

int32_t RichEdit::GetTextLength() const
{
    return m_richCtrl.GetTextLengthEx(GTL_DEFAULT, 1200);
}

std::string RichEdit::GetText() const
{
    if ((m_pRichHost != nullptr) && m_pRichHost->IsPassword()) {
        //Password mode: obtain text directly through the underlying interface
        return m_pRichHost->GetPasswordText();
    }

    UINT uCodePage = 1200;
    int32_t nTextLen = m_richCtrl.GetTextLengthEx(GTL_DEFAULT, uCodePage);
    if (nTextLen < 1) {
        return std::string();
    }
    nTextLen += 1;
    std::wstring::value_type* pText = new std::wstring::value_type[nTextLen];
    memset(pText, 0, sizeof(std::wstring::value_type) * nTextLen);
    m_richCtrl.GetTextEx(pText, nTextLen, GTL_DEFAULT, uCodePage);
    std::wstring sText(pText);
    delete[] pText;
    pText = nullptr;
#ifdef DUI_UNICODE
    return sText;
#else
    return StringConvert::WStringToT(sText);
#endif
}

void RichEdit::SetText(const std::wstring& strText)
{
    m_bDisableTextChangeEvent = false;
    SetSel(0, -1);

#ifdef DUI_UNICODE
    ReplaceSel(strText, FALSE);
#else
    std::string text = StringConvert::WStringToT(strText);
    ReplaceSel(text, FALSE);
#endif
}

void RichEdit::SetText(const std::string& strText)
{
    m_bDisableTextChangeEvent = false;
    SetSel(0, -1);
#ifdef DUI_UNICODE
    std::string text = StringConvert::UTF8ToT(strText);
    ReplaceSel(text, FALSE);
#else
    ReplaceSel(strText, FALSE);
#endif
}

void RichEdit::SetTextNoEvent(const std::string& strText)
{
    m_bDisableTextChangeEvent = true;
    SetSel(0, -1);
    ReplaceSel(strText, FALSE);
    m_bDisableTextChangeEvent = false;
}

void RichEdit::SetTextId(const std::string& strTextId)
{
    std::string strText = GlobalManager::Instance().Lang().GetStringByID(strTextId);
    SetText(strText);
}

bool RichEdit::GetModify() const
{ 
    return m_richCtrl.GetModify();
}

void RichEdit::SetModify(bool bModified)
{ 
    m_richCtrl.SetModify(bModified);
}

void RichEdit::GetSel(int32_t& nStartChar, int32_t& nEndChar) const
{
    LONG nStart = 0;
    LONG nEnd = 0;
    m_richCtrl.GetSel(nStart, nEnd);
    nStartChar = nStart;
    nEndChar = nEnd;
}

int32_t RichEdit::SetSel(int32_t nStartChar, int32_t nEndChar)
{
    return m_richCtrl.SetSel(nStartChar, nEndChar);
}

void RichEdit::ReplaceSel(const std::string& lpszNewText, bool bCanUndo)
{
#ifdef DUI_UNICODE
    m_richCtrl.ReplaceSel(lpszNewText.c_str(), bCanUndo);
#else
    std::wstring newText = StringConvert::TToWString(lpszNewText);
    m_richCtrl.ReplaceSel(newText.c_str(), bCanUndo);
#endif
}

std::string RichEdit::GetSelText() const
{
    std::string text;
#ifdef DUI_UNICODE    
    m_richCtrl.GetSelText(text);
#else
    std::wstring textW;
    m_richCtrl.GetSelText(textW);
    text = StringConvert::WStringToUTF8(textW);
#endif
    return text;
}

int32_t RichEdit::SetSelAll()
{
    return m_richCtrl.SetSelAll();
}

void RichEdit::SetSelNone()
{
    m_richCtrl.SetSelNone();
}

std::string RichEdit::GetTextRange(int32_t nStartChar, int32_t nEndChar) const
{
    TEXTRANGEW tr = { {0, 0}, nullptr };
    tr.chrg.cpMin = nStartChar;
    tr.chrg.cpMax = nEndChar;
    LPWSTR lpText = nullptr;
    const int32_t nLen = nEndChar - nStartChar + 1;
    if (nLen < 1) {
        return std::string();
    }
    lpText = new WCHAR[nLen];
    if (lpText == nullptr) {
        return std::string();
    }
    ::ZeroMemory(lpText, nLen * sizeof(WCHAR));
    tr.lpstrText = lpText;
    m_richCtrl.GetTextRange(&tr);
    std::wstring sText = (LPCWSTR)lpText;
    delete[] lpText;
#ifdef DUI_UNICODE
    return sText;
#else
    return StringConvert::WStringToT(sText);
#endif
}

void RichEdit::HideSelection(bool bHide, bool bChangeStyle)
{
    m_richCtrl.HideSelection(bHide, bChangeStyle);
}

bool RichEdit::CanRedo() const
{
    return m_richCtrl.CanRedo();
}

bool RichEdit::Redo()
{
    return m_richCtrl.Redo();
}

bool RichEdit::CanUndo() const
{
    return m_richCtrl.CanUndo();
}

bool RichEdit::Undo()
{
    return m_richCtrl.Undo();
}

void RichEdit::Clear()
{
    m_richCtrl.Clear();
}

void RichEdit::Copy()
{
    m_richCtrl.Copy();
}

void RichEdit::Cut()
{
    m_richCtrl.Cut();
}

void RichEdit::Paste()
{
    if (IsPasteLimited()) {
        return;
    }
    m_richCtrl.Paste();
}

bool RichEdit::CanPaste() const
{
    if (IsPasteLimited()) {
        return false;
    }
    return m_richCtrl.CanPaste(0);
}

int32_t RichEdit::GetLineCount() const
{
    return m_richCtrl.GetLineCount();
}

std::string RichEdit::GetLine(int32_t nIndex, int32_t nMaxLength) const
{
    LPWSTR lpText = nullptr;
    if (nMaxLength < 1) {
        return std::string();
    }
    lpText = new WCHAR[nMaxLength + 1];
    if (lpText == nullptr) {
        return std::string();
    }
    ::ZeroMemory(lpText, (nMaxLength + 1) * sizeof(WCHAR));
    *(LPWORD)lpText = (WORD)nMaxLength;
    m_richCtrl.GetLine(nIndex, lpText);
    std::wstring sText = lpText;
    delete[] lpText;
#ifdef DUI_UNICODE
    return sText;
#else
    return StringConvert::WStringToUTF8(sText);
#endif
}

int32_t RichEdit::LineIndex(int32_t nLine) const
{
    return m_richCtrl.LineIndex(nLine);
}

int32_t RichEdit::LineLength(int32_t nLine) const
{
    return m_richCtrl.LineLength(nLine);
}

bool RichEdit::LineScroll(int32_t nLines)
{
    return m_richCtrl.LineScroll(nLines);
}

int32_t RichEdit::LineFromChar(int32_t nIndex) const
{
    return m_richCtrl.LineFromChar((LONG)nIndex);
}

UiPoint RichEdit::PosFromChar(int32_t lChar) const
{ 
    POINT pt = m_richCtrl.PosFromChar(lChar);
    return UiPoint(pt.x, pt.y);
}

int32_t RichEdit::CharFromPos(UiPoint pt) const
{
    POINT ptValue = { pt.x, pt.y };
    return m_richCtrl.CharFromPos(ptValue);
}

void RichEdit::EmptyUndoBuffer()
{
    m_richCtrl.EmptyUndoBuffer();
}

uint32_t RichEdit::SetUndoLimit(uint32_t nLimit)
{
    return m_richCtrl.SetUndoLimit(nLimit);
}

void RichEdit::OnTxNotify(DWORD iNotify, void *pv)
{
    switch(iNotify)
    { 
    case EN_LINK:   
        {
#ifdef DUI_RICHEDIT_SUPPORT_RICHTEXT
            NMHDR* hdr = (NMHDR*) pv;
            ENLINK* link = (ENLINK*)hdr;

            if((link != nullptr) && (link->msg == WM_LBUTTONUP)) {
                CHARRANGE oldSel = {0, 0};
                GetSel(oldSel);
                SetSel(link->chrg);
                std::string url = GetSelText();
                const std::string prefix = "HYPERLINK ";
                size_t pos = url.find(prefix);
                if (pos == 0) {
                    url = url.substr(prefix.size());
                    if (!url.empty() && url.front() == '\"') {
                        url.erase(url.begin());
                        pos = url.find('\"');
                        if (pos != std::string::npos) {
                            url.resize(pos);
                        }
                    }
                }
                SetSel(oldSel);
                if (!url.empty()) {
                    this->SendEvent(kEventLinkClick, (WPARAM)url.c_str());
                }
            }
#endif
        }
        break;
    case EN_CHANGE:
        //Text content changed; send event
        OnTextChanged();            
        break;
    case EN_SELCHANGE:
        //Selection changed
        SendEvent(kEventSelChanged);
        break;
    case EN_DROPFILES:   
    case EN_MSGFILTER:   
    case EN_OLEOPFAILED:    
    case EN_PROTECTED:
    case EN_SAVECLIPBOARD:     
    case EN_STOPNOUNDO:   
    case EN_OBJECTPOSITIONS:   
    case EN_DRAGDROPDONE:   
        {
            if (pv) {   // Fill out NMHDR portion of pv   
                LONG nId =  ::GetWindowLong(GetWindowHWND(), GWL_ID);
                NMHDR  *phdr = (NMHDR *)pv;   
                phdr->hwndFrom = GetWindowHWND();
                phdr->idFrom = nId;   
                phdr->code = iNotify;  

                ::SendMessage(GetWindowHWND(), WM_NOTIFY, (WPARAM)nId, (LPARAM)pv);
            }    
        }
        break;
    default:
        break;
    }
}

HWND RichEdit::GetWindowHWND() const
{
    auto window = GetWindow();
    return window ? window->NativeWnd()->GetHWND() : nullptr;
}

HDC RichEdit::GetDrawDC() const
{
    auto window = GetWindow();
    return window ? window->NativeWnd()->GetPaintDC() : nullptr;
}

UiSize RichEdit::GetNaturalSize(LONG width, LONG height)
{
    if (width < 0) {
        width = 0;
    }
    if (height < 0) {
        height = 0;
    }    
    UiSize sz(0,0);
    LONG lWidth = width;
    LONG lHeight = height;
    SIZEL szExtent = { -1, -1 };

    ITextServices* pTextServices = nullptr;
    if (m_pRichHost) {
        pTextServices = m_pRichHost->GetTextServices();
    }
    if (pTextServices != nullptr) {
        pTextServices->TxGetNaturalSize(DVASPECT_CONTENT,
                                        GetDrawDC(),
                                        nullptr,
                                        nullptr,
                                        TXTNS_FITTOCONTENT,
                                        &szExtent,
                                        &lWidth,
                                        &lHeight);
    }
    sz.cx = (int)lWidth;
    sz.cy = (int)lHeight;
    return sz;
}

void RichEdit::SetTimer(UINT idTimer, UINT uTimeout)
{
    auto timeFlag = m_timerFlagMap.find(idTimer);
    if (timeFlag != m_timerFlagMap.end()) {
        timeFlag->second.Cancel();
    }

    auto callback = [this, idTimer]() {
        m_richCtrl.TxSendMessage(WM_TIMER, idTimer, 0);
    };
    GlobalManager::Instance().Timer().AddTimer(m_timerFlagMap[idTimer].GetWeakFlag(), callback, uTimeout);
}

void RichEdit::KillTimer(UINT idTimer)
{
    auto timeFlag = m_timerFlagMap.find(idTimer);
    if (timeFlag != m_timerFlagMap.end()) {
        timeFlag->second.Cancel();
        m_timerFlagMap.erase(timeFlag);
    }
}

bool RichEdit::ScreenToClient(UiPoint& pt)
{
    bool bRet = false;
    if (m_pRichHost != nullptr) {
        POINT point = {pt.x, pt.y};
        bRet = m_pRichHost->TxScreenToClient(&point);
        pt.x = point.x;
        pt.y = point.y;
    }
    if (!bRet) {
        bRet = BaseClass::ScreenToClient(pt);
    }
    return bRet;
}

bool RichEdit::ClientToScreen(UiPoint& pt)
{
    bool bRet = false;
    if (m_pRichHost != nullptr) {
        POINT point = { pt.x, pt.y };
        bRet = m_pRichHost->TxClientToScreen(&point);
        pt.x = point.x;
        pt.y = point.y;
    }
    if (!bRet) {
        bRet = BaseClass::ClientToScreen(pt);
    }
    return bRet;
}

// Multi-line non-rich richedit has a scroll bar bug: when the last line is empty, LineDown and SetScrollPos cannot scroll to the end
// iPos was introduced to fix this bug
void RichEdit::SetScrollPos(UiSize64 szPos)
{
#ifdef DUI_RICHEDIT_SUPPORT_RICHTEXT
    bool bRichText = IsRichText();
#else
    bool bRichText = false;
#endif
    int64_t cx = 0;
    int64_t cy = 0;
    ScrollBar* pVScrollBar = GetVScrollBar();
    ScrollBar* pHScrollBar = GetHScrollBar();
    if ((pVScrollBar != nullptr) && pVScrollBar->IsValid() ) {
        int64_t iLastScrollPos = pVScrollBar->GetScrollPos();
        pVScrollBar->SetScrollPos(szPos.cy);
        cy = pVScrollBar->GetScrollPos() - iLastScrollPos;
    }
    if ((pHScrollBar != nullptr) && pHScrollBar->IsValid() ) {
        int64_t iLastScrollPos = pHScrollBar->GetScrollPos();
        pHScrollBar->SetScrollPos(szPos.cx);
        cx = pHScrollBar->GetScrollPos() - iLastScrollPos;
    }
    if( cy != 0 ) {
        int64_t iPos = 0;
        if (!bRichText && (pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
            iPos = pVScrollBar->GetScrollPos();
        }
        WPARAM wParam = MAKEWPARAM(SB_THUMBPOSITION, (pVScrollBar != nullptr) ? pVScrollBar->GetScrollPos() : 0);
        m_richCtrl.TxSendMessage(WM_VSCROLL, wParam, 0L);
        if(!bRichText && (pVScrollBar != nullptr) && pVScrollBar->IsValid() ) {
            if (cy > 0 && pVScrollBar->GetScrollPos() <= iPos) {
                pVScrollBar->SetScrollPos(iPos);
            }
        }
    }
    if( cx != 0 ) {
        WPARAM wParam = MAKEWPARAM(SB_THUMBPOSITION, (pHScrollBar != nullptr) ? pHScrollBar->GetScrollPos() : 0);
        m_richCtrl.TxSendMessage(WM_HSCROLL, wParam, 0L);
    }
}

void RichEdit::LineUp(int32_t /*deltaValue*/)
{
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_LINEUP, 0L);
}

void RichEdit::LineDown(int32_t /*deltaValue*/)
{
#ifdef DUI_RICHEDIT_SUPPORT_RICHTEXT
    bool bRichText = IsRichText();
#else
    bool bRichText = false;
#endif

    int64_t iPos = 0;
    ScrollBar* pVScrollBar = GetVScrollBar();
    if (!bRichText && (pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
        iPos = pVScrollBar->GetScrollPos();
    }
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_LINEDOWN, 0L);
    if(!bRichText && (pVScrollBar != nullptr) && pVScrollBar->IsValid() ) {
        if (pVScrollBar->GetScrollPos() <= iPos) {
            pVScrollBar->SetScrollPos(pVScrollBar->GetScrollRange());
        }
    }
}

void RichEdit::PageUp()
{
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_PAGEUP, 0L);
}

void RichEdit::PageDown()
{
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_PAGEDOWN, 0L);
}

void RichEdit::HomeUp()
{
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_TOP, 0L);
}

void RichEdit::EndDown(bool /*arrange*/)
{
    m_richCtrl.TxSendMessage(WM_VSCROLL, SB_BOTTOM, 0L);
}

void RichEdit::LineLeft(int32_t /*deltaValue*/)
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_LINELEFT, 0L);
}

void RichEdit::LineRight(int32_t /*deltaValue*/)
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_LINERIGHT, 0L);
}

void RichEdit::PageLeft()
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_PAGELEFT, 0L);
}

void RichEdit::PageRight()
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_PAGERIGHT, 0L);
}

void RichEdit::HomeLeft()
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_LEFT, 0L);
}

void RichEdit::EndRight()
{
    m_richCtrl.TxSendMessage(WM_HSCROLL, SB_RIGHT, 0L);
}

std::string RichEdit::GetType() const { return DUI_CTR_RICHEDIT; }

void RichEdit::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    //Set font and font color
    std::string fontId = GetFontId();
    if (fontId.empty()) {
        fontId = GlobalManager::Instance().Font().GetDefaultFontId();
        SetFontIdInternal(fontId);
    }

    if (IsEnabled()) {
        UiColor dwTextColor = GetUiColor(GetTextColor());
        SetTextColorInternal(dwTextColor);
    }
    else {
        UiColor dwTextColor = GetUiColor(GetDisabledTextColor());
        SetTextColorInternal(dwTextColor);
    }

    ASSERT(m_pRichHost != nullptr);
    ScrollBar* pHScrollBar = GetHScrollBar();
    if (pHScrollBar != nullptr) {
        pHScrollBar->SetScrollRange(0);
    }
    ScrollBar* pVScrollBar = GetVScrollBar();
    if (pVScrollBar != nullptr) {
        pVScrollBar->SetScrollRange(0);
    }
}

void RichEdit::OnThemeChanged(bool bRedraw)
{
    BaseClass::OnThemeChanged(bRedraw);
    //Update text color
    if (IsEnabled()) {
        UiColor dwTextColor = GetUiColor(GetTextColor());
        SetTextColorInternal(dwTextColor);
    }
    else {
        UiColor dwTextColor = GetUiColor(GetDisabledTextColor());
        SetTextColorInternal(dwTextColor);
    }
}

void RichEdit::OnSetEnabled(bool bChanged)
{
    BaseClass::OnSetEnabled(bChanged);
    if (IsEnabled()) {
        SetState(kControlStateNormal);
        UiColor dwTextColor = GetUiColor(GetTextColor());
        SetTextColorInternal(dwTextColor);
    }
    else {
        SetState(kControlStateDisabled);
        UiColor dwTextColor = GetUiColor(GetDisabledTextColor());
        SetTextColorInternal(dwTextColor);
    }
}

UiEstSize RichEdit::EstimateSize(UiSize /*szAvailable*/)
{
    UiFixedSize fixexSize = GetFixedSize();
    UiSize size(fixexSize.cx.GetInt32(), fixexSize.cy.GetInt32());
    if (fixexSize.cx.IsAuto() || fixexSize.cy.IsAuto()) {
        UiSize szNaturalSize = GetNaturalSize(size.cx, size.cy);
        //Returned size must include padding
        UiPadding rcPadding = GetControlPadding();
        UiPadding rcTextPadding = GetTextPadding();
        if (fixexSize.cy.IsAuto()) {
            size.cy = szNaturalSize.cy + (rcPadding.top + rcPadding.bottom) + (rcTextPadding.top + rcTextPadding.bottom);
            fixexSize.cy.SetInt32(size.cy);
        }
        if (fixexSize.cx.IsAuto()) {
            size.cx = szNaturalSize.cx + (rcPadding.left + rcPadding.right) + (rcTextPadding.left + rcTextPadding.right);
            fixexSize.cx.SetInt32(size.cx);
        }
    }
    return MakeEstSize(fixexSize);
}

UiSize RichEdit::EstimateText(UiSize szAvailable)
{
    UiPadding rcPadding = GetControlPadding();
    UiPadding rcTextPadding = GetTextPadding();
    szAvailable.cx -= (rcPadding.left + rcPadding.right);
    szAvailable.cy -= (rcPadding.top + rcPadding.bottom);
    szAvailable.cx -= (rcTextPadding.left + rcTextPadding.right);
    szAvailable.cy -= (rcTextPadding.top + rcTextPadding.bottom);

    szAvailable.Validate();
    LONG iWidth = szAvailable.cx;
    if (iWidth < 0) {
        iWidth = 0;
    }
    LONG iHeight = 0;
    UiSize szNaturalSize = GetNaturalSize(iWidth, iHeight);
    iWidth = szNaturalSize.cx;
    iHeight = szNaturalSize.cy;

    iWidth = std::max((int32_t)iWidth, 0);
    iHeight = std::max((int32_t)iHeight, 0);

    if (iWidth > 0) {
        iWidth += (rcPadding.left + rcPadding.right);
        iWidth += (rcTextPadding.left + rcTextPadding.right);
    }

    if (iHeight > 0) {
        iHeight += (rcPadding.top + rcPadding.bottom);
        iHeight += (rcTextPadding.top + rcTextPadding.bottom);
    }

    szAvailable.cx = std::max((int32_t)iWidth, 0);
    szAvailable.cy = std::max((int32_t)iHeight, 0);
    return szAvailable;
}

void RichEdit::SetPos(UiRect rc)
{
    Control::SetPos(rc);
    rc = GetRectWithoutPadding();
    ScrollBar* pVScrollBar = GetVScrollBar();
    if ((pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
        if (!GetScrollBarFloat()) {
            rc.right -= pVScrollBar->GetFixedWidth().GetInt32();
        }
    }
    ScrollBar* pHScrollBar = GetHScrollBar();
    if ((pHScrollBar != nullptr) && pHScrollBar->IsValid()) {
        if (!GetScrollBarFloat()) {
            rc.bottom -= pHScrollBar->GetFixedHeight().GetInt32();
        }
    }
    if ((pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
        int32_t nHScrollbarHeight = 0; //Height of the horizontal scroll bar
        UiRect rcVScrollBarPos(rc.right, rc.top, rc.right + pVScrollBar->GetFixedWidth().GetInt32(), rc.bottom);
        if ((pHScrollBar != nullptr) && pHScrollBar->IsValid()) {
            //The bottom of the vertical scroll bar must reach the bottom of the container
            nHScrollbarHeight = pHScrollBar->GetFixedHeight().GetInt32();
            rcVScrollBarPos.bottom += nHScrollbarHeight;
        }
        pVScrollBar->SetHScrollbarHeight(nHScrollbarHeight);
        if (GetScrollBarFloat()) {
            rcVScrollBarPos.left = rc.right - pVScrollBar->GetFixedWidth().GetInt32();
            rcVScrollBarPos.right = rc.right;
        }
        pVScrollBar->SetPos(rcVScrollBarPos);
    }
    if (pHScrollBar != nullptr && pHScrollBar->IsValid()) {
        UiRect rcHScrollBarPos(rc.left, rc.bottom, rc.right, rc.bottom + pHScrollBar->GetFixedHeight().GetInt32());
        if (GetScrollBarFloat()) {
            rcHScrollBarPos.top = rc.bottom - pHScrollBar->GetFixedHeight().GetInt32();
            rcHScrollBarPos.bottom = rc.bottom;
        }
        pHScrollBar->SetPos(rcHScrollBarPos);
    }

    //Arrange child controls
    ArrangeChildren(m_items);

    if (m_pRichHost != nullptr) {
        //Adjust the position of the edit box, subtracting text padding
        UiRect textRect = rc;
        UiPadding rcTextPadding = GetTextPadding();
        textRect.Deflate(rcTextPadding);
        m_pRichHost->SetClientRect(textRect);
    }
}

void RichEdit::ArrangeChildren(const std::vector<Control*>& items) const
{
    //Use the default layout arrangement
    GetLayout()->ArrangeChildren(items, GetPos());
}

uint32_t RichEdit::GetControlFlags() const
{
    return IsEnabled() && IsAllowTabStop() ? UIFLAG_TABSTOP : UIFLAG_DEFAULT;
}

void RichEdit::HandleEvent(const EventArgs& msg)
{
    std::weak_ptr<WeakFlag> richEditFlag = GetWeakFlag();
    if (IsDisabledEvents(msg)) {
        //If it is a mouse/keyboard message and the control is disabled, forward it to the parent control
        Box* pParent = GetParent();
        if (pParent != nullptr) {
            pParent->SendEventMsg(msg);
        }
        else {
            BaseClass::HandleEvent(msg);
        }
        return;
    }
    if (msg.eventType == kEventMouseMove) {
        OnMouseMessage(WM_MOUSEMOVE, msg);
        return;
    }
    if (msg.eventType == kEventMouseWheel) {
        if (IsKeyDown(msg, ModifierKey::kControl) && IsEnableWheelZoom()) {
            //Ctrl + mouse wheel: zoom feature
            OnMouseMessage(WM_MOUSEWHEEL, msg);
            int32_t nNum = 0;
            int32_t nDen = 0;
            m_richCtrl.GetZoom(nNum, nDen);
            uint32_t nZoomPercent = 100;
            if ((nNum > 0) && (nDen > 0)) {
                nZoomPercent = nNum * 100 / nDen;
            }
            SendEvent(kEventZoom, (WPARAM)nZoomPercent, 0);
        }
        else {
            ScrollBox::HandleEvent(msg);
        }
        return;
    }

    if (msg.eventType == kEventMouseButtonDown) {
        OnMouseMessage(WM_LBUTTONDOWN, msg);
        CheckSelAllOnFocus();
        return;
    }
    if (msg.eventType == kEventMouseButtonUp) {        
        OnMouseMessage(WM_LBUTTONUP, msg);
        return;
    }
    if (msg.eventType == kEventMouseDoubleClick) {
        if (IsReadOnly()) {
            SetSelAll();
            return;
        }

        OnMouseMessage(WM_LBUTTONDBLCLK, msg);
        return;
    }
    if (msg.eventType == kEventMouseRButtonDown) {
        OnMouseMessage(WM_RBUTTONDOWN, msg);
        CheckSelAllOnFocus();
        return;
    }
    if (msg.eventType == kEventMouseRButtonUp) {
        OnMouseMessage(WM_RBUTTONUP, msg);
        return;
    }
    else if (msg.eventType == kEventKeyDown) {
        OnKeyDown(msg);
        return;
    }
    if (!richEditFlag.expired()) {
        ScrollBox::HandleEvent(msg);
    }
}

bool RichEdit::OnSetCursor(const EventArgs& msg)
{
    if (m_bUseControlCursor) {
        //Use the cursor set by the Control
        return BaseClass::OnSetCursor(msg);
    }

    if (!IsEnabled()) {
        //When disabled, use the default cursor
        return BaseClass::OnSetCursor(msg);
    }

    if (m_pRichHost && m_pRichHost->SetCursor(nullptr, &msg.ptMouse)) {
        return true;
    }
    else {
        SetCursor(IsReadOnly() ? CursorType::kCursorArrow : CursorType::kCursorIBeam);
        return true;
    }
}

bool RichEdit::ShouldPaintFocusRect() const
{
    //The edit box focus rectangle only indicates focus obtained via Tab key navigation and is hidden once text editing begins
    if (!m_bFocusFromTab) {
        return false;
    }
    return BaseClass::ShouldPaintFocusRect();
}

void RichEdit::ClearFocusFromTab()
{
    if (m_bFocusFromTab) {
        m_bFocusFromTab = false;
        Invalidate();
    }
}

bool RichEdit::OnSetFocus(const EventArgs& /*msg*/)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->OnTxInPlaceActivate(nullptr);
        m_richCtrl.TxSendMessage(WM_SETFOCUS, 0, 0);
        ShowCaret(true);
    }

    //Open the IME when receiving focus
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        bool bEnableIME = IsVisible() && !IsReadOnly() && IsEnabled();
        pWindow->NativeWnd()->SetImeOpenStatus(bEnableIME);
    }

    //Record focus source: show the focus rectangle only for focus obtained via Tab key navigation
    m_bFocusFromTab = (pWindow != nullptr) && pWindow->IsTabFocusChange();

    if (m_bClearButtonEnabled && (m_pClearButton != nullptr) && !IsReadOnly()) {
        m_pClearButton->SetFadeVisible(true);
    }
    if ((m_pShowPasswordButton != nullptr) && IsPasswordMode() && !IsShowPassword()) {
        m_pShowPasswordButton->SetFadeVisible(true);
    }

    //Do not call the base class method
    //Focus visuals are expressed by the focus rectangle rather than the Hovered state

    //Ensure selection is visible when focused; otherwise selected text cannot be seen properly
    if (!IsReadOnly() && IsEnabled()) {
        if (IsHideSelection()) {
            if (m_pRichHost != nullptr) {
                m_pRichHost->SetHideSelection(false);
            }
        }
    }
    Invalidate();
    return true;
}

bool RichEdit::OnKillFocus(const EventArgs& msg)
{
    m_bFocusFromTab = false;

    if (m_pRichHost) {
        m_pRichHost->OnTxInPlaceDeactivate();
        m_richCtrl.TxSendMessage(WM_KILLFOCUS, 0, 0);
        ShowCaret(false);
    }

    m_bSelAllEver = false;
    if (m_bNoSelOnKillFocus && IsReadOnly() && IsEnabled()) {
        SetSelNone();
    }

    if (m_pClearButton != nullptr) {
        m_pClearButton->SetFadeVisible(false);
    }
    if (m_pShowPasswordButton != nullptr) {
        m_pShowPasswordButton->SetFadeVisible(false);
    }

    if (!m_bContextMenuShown) {
        //Synchronize selected text state on loss of focus
        if ((m_pRichHost != nullptr) && (m_bHideSelection != m_pRichHost->IsHideSelection())) {
            m_pRichHost->SetHideSelection(m_bHideSelection);
        }
    }
    return BaseClass::OnKillFocus(msg);
}

void RichEdit::CheckSelAllOnFocus()
{
    if (IsEnabled() && !m_bSelAllEver) {
        m_bSelAllEver = true;
        if (m_bSelAllOnFocus) {
            SetSelAll();
            if (IsMultiLine()) {
                HomeUp();
            }
            else {
                HomeLeft();
            }
        }
    }
}

bool RichEdit::IsInvalidInputChar(std::wstring::value_type charValue) const
{
    //Number
    if (IsNumberOnly()) {
        if (charValue < L'0' || charValue > L'9') {
            if (charValue == L'-') {
                if (GetTextLength() > 0) {
                    //Not the first character; minus sign input is prohibited
                    return true;
                }
                else if (GetMinNumber() >= 0) {
                    //Minimum number is 0 or positive; sign input is prohibited
                    return true;
                }
            }
            else {
                return true;
            }
        }
    }

    //Restrict characters allowed for input
    if (m_pLimitChars != nullptr) {
        if (!IsInLimitChars(charValue)) {
            //Character is not in the list; input is prohibited
            return true;
        }
    }
    return false;
}

bool RichEdit::OnChar(const EventArgs& msg)
{
    ASSERT((msg.eventData == WM_CHAR) || (msg.eventData == WM_SYSCHAR) || (msg.eventData == WM_UNICHAR));
    if ((msg.eventData != WM_CHAR) && (msg.eventData != WM_SYSCHAR) && (msg.eventData != WM_UNICHAR)) {
        return true;
    }
    //After text input begins, stop showing the focus rectangle
    ClearFocusFromTab();
    if (msg.eventData == WM_SYSCHAR) {
        m_richCtrl.TxSendMessage(WM_SYSCHAR, msg.wParam, msg.lParam);
        return true;
    }
    //TAB
    if (::GetKeyState(VK_TAB) < 0 && !m_bWantTab) {
        SendEvent(kEventTab);
        return true;
    }

    // Filter: all other 0~31 control characters + DEL
    if (msg.wParam <= 0x1F || msg.wParam == 0x7F) {
        return true;
    }
    
#ifdef DUI_UNICODE
    if (IsInvalidInputChar((std::wstring::value_type)msg.wParam)) {
        return true;
    }
    WPARAM wParam = msg.wParam;
    WPARAM lParam = msg.lParam;
    if (msg.eventData == WM_UNICHAR) {
        m_richCtrl.TxSendMessage(WM_UNICHAR, wParam, lParam);
    }
    else {
        m_richCtrl.TxSendMessage(WM_CHAR, wParam, lParam);
    }    
#else
    //MBCS mode: only 1-byte and 2-byte text input is supported, not 4-byte text input
    if ((::GetTickCount() - m_dwLastCharTime) > 5000) {
        m_pendingChars.clear();
    }
    bool bHandled = false;
    if (m_pendingChars.empty()) {
        if (IsDBCSLeadByte((BYTE)msg.wParam)) {
            m_pendingChars.push_back((BYTE)msg.wParam);
            bHandled = true;
        }
    }
    else {
        if (m_pendingChars.size() == 1) {
            BYTE chMBCS[8] = {m_pendingChars.front(), (BYTE)msg.wParam, 0, };
            std::wstring::value_type chWideChar[4] = {0, };
            ::MultiByteToWideChar(CP_ACP, 0, (const char*)chMBCS, 2, chWideChar, 4);
            if (chWideChar[0] != 0) {
                WPARAM wParam = chWideChar[0];
                if (!IsInvalidInputChar((std::wstring::value_type)wParam)) {
                    m_richCtrl.TxSendMessage(WM_CHAR, wParam, msg.lParam);
                }
                bHandled = true;
            }
            m_pendingChars.clear();
        }
        else {
            ASSERT(false);
            m_pendingChars.clear();
        }
    }
    m_dwLastCharTime = ::GetTickCount();
    if (!bHandled && !IsInvalidInputChar((std::wstring::value_type)msg.wParam)) {
        m_richCtrl.TxSendMessage(WM_CHAR, msg.wParam, msg.lParam);
    }    
#endif    
    return true;
}

bool RichEdit::IsInLimitChars(std::wstring::value_type charValue) const
{
    //When returning false: prohibit input
    if (m_pLimitChars == nullptr) {
        return true;
    }
    const std::wstring::value_type* ch = m_pLimitChars.get();
    if ((ch == nullptr) || (*ch == L'\0')) {
        return true;
    }
    bool bInLimitChars = false;
    while (*ch != L'\0') {
        if (*ch == charValue) {
            bInLimitChars = true;
            break;
        }
        ++ch;
    }
    return bInLimitChars;
}

bool RichEdit::IsPasteLimited() const
{
    if (m_pLimitChars != nullptr) {
        //Restricted characters are configured
        std::wstring strClipText;
        GetClipboardText(strClipText);
        if (!strClipText.empty()) {
            size_t count = strClipText.size();
            for (size_t index = 0; index < count; ++index) {
                if (strClipText[index] == L'\0') {
                    break;
                }
                if (!IsInLimitChars(strClipText[index])) {
                    //Some characters are not in the list; pasting is prohibited
                    return true;
                }
            }
        }
    }
    else if (IsNumberOnly()) {
        //Numeric mode
        std::wstring strClipText;
        GetClipboardText(strClipText);
        if (!strClipText.empty()) {
            size_t count = strClipText.size();
            for (size_t index = 0; index < count; ++index) {
                if (strClipText[index] == L'\0') {
                    break;
                }
                if (strClipText[index] == L'-') {
                    if ((index == 0) && (strClipText.size() > 1)) {
                        //Allow the first character to be a minus sign
                        continue;
                    }
                }
                if ((strClipText[index] > L'9') || (strClipText[index] < L'0')) {
                    //Contains non-digit characters; pasting is prohibited
                    return true;
                }
            }
        }
    }
    return false;
}

bool RichEdit::OnKeyDown(const EventArgs& msg)
{
    //After text editing begins, stop showing the focus rectangle
    ClearFocusFromTab();

    if (msg.vkCode == kVK_RETURN && ::GetKeyState(VK_SHIFT) >= 0) {
        bool bCtrlDown = (::GetKeyState(VK_CONTROL) < 0);
        if (bCtrlDown && !m_bWantCtrlReturn) {
            //Ctrl + Enter was pressed
            SendEvent(kEventReturn);
            return true;
        }
        else if (!m_bWantReturn) {
            //Enter was pressed
            SendEvent(kEventReturn);
            return true;
        }
    }
    else if ((msg.vkCode == 'V') && (::GetKeyState(VK_CONTROL) < 0)) {
        if (IsPasteLimited()) {
            return true;
        }
    }

    WPARAM wParam = msg.wParam;
    LPARAM lParam = msg.lParam;
    m_richCtrl.TxSendMessage(WM_KEYDOWN, wParam, lParam);
    if (msg.vkCode == kVK_ESCAPE) {
        //ESC was pressed
        SendEvent(kEventEsc);
    }
    return true;
}

bool RichEdit::OnImeStartComposition(const EventArgs& /*msg*/)
{
    //After IME text input begins, stop showing the focus rectangle
    ClearFocusFromTab();

    HWND hWnd = GetWindowHWND();
    if (hWnd == nullptr) {
        return true;
    }

    HIMC hImc = ::ImmGetContext(hWnd);
    if (hImc == nullptr) {
        return true;
    }

    COMPOSITIONFORM    cfs = { 0, };
    UiPoint ptScrollOffset = GetScrollOffsetInScrollBox();
    POINT pt;
    pt.x = m_iCaretPosX - ptScrollOffset.x;
    pt.y = m_iCaretPosY - ptScrollOffset.y;

    //pt.y += (m_iCaretHeight + lf.lfHeight) / 4;
    cfs.dwStyle = CFS_POINT;
    if (pt.x < 1) {
        pt.x = 1;
    }
    if (pt.y < 1) {
        pt.y = 1;
    }
    cfs.ptCurrentPos = pt;
    ::ImmSetCompositionWindow(hImc, &cfs);
    ::ImmReleaseContext(hWnd, hImc);
    m_bIsComposition = true;
    return true;
}

bool RichEdit::OnImeEndComposition(const EventArgs& /*msg*/)
{
    m_bIsComposition = false;
    return true;
}

void RichEdit::OnMouseMessage(uint32_t uMsg, const EventArgs& msg)
{
    UiPoint pt = msg.ptMouse;
    pt.Offset(GetScrollOffsetInScrollBox());
    WPARAM wParam = msg.wParam;
    m_richCtrl.TxSendMessage(uMsg, wParam, MAKELPARAM(pt.x, pt.y));
}

void RichEdit::Paint(IRender* pRender, const UiRect& rcPaint)
{
#if DUI_PERFORMANCE_STAT_ENABLED
    //Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "PaintWindow, RichEdit::Paint";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    if (pRender == nullptr) {
        return;
    }

    bool bNeedPaint = true;
    if (pRender->IsClipEmpty()) {
        bNeedPaint = false;
    }
    UiRect rcTemp; //Dirty region within this control, the area to draw this time
    if (!UiRect::Intersect(rcTemp, rcPaint, GetBoxShadowExpandedRect(GetRect()))) {//If the box-shadow-expanded area intersects the dirty region, painting is required
        bNeedPaint = false;
    }

    if (bNeedPaint) {
        Control::Paint(pRender, rcPaint);
    }

    ITextServices* pTextServices = nullptr;
    if (m_pRichHost != nullptr) {
        pTextServices = m_pRichHost->GetTextServices();
    }
    if ((pTextServices == nullptr) || (m_pRichHost == nullptr)) {
        return;
    }

    UiRect rc;
    m_pRichHost->GetControlRect(&rc);

    if (bNeedPaint) {
#if !defined (DUI_RICH_EDIT_DRAW_OPT) 
        //Get the window render interface for the current render object (offscreen render objects lack this interface and use bitmap drawing instead)
        IRenderWindow* pRenderWindow = dynamic_cast<IRenderWindow*>(pRender);
        HDC hdc = nullptr;
        if (pRenderWindow != nullptr) {
            hdc = pRenderWindow->GetRenderDC(GetWindow()->NativeWnd()->GetHWND());
        }
#else
        IRenderWindow* pRenderWindow = nullptr;
        HDC hdc = nullptr;
#endif
        if(hdc != nullptr){
            RECT paintRect = { rcPaint.left, rcPaint.top, rcPaint.right, rcPaint.bottom };
            pTextServices->TxDraw(DVASPECT_CONTENT,     // Draw Aspect
                                  /*-1*/0,              // Lindex
                                  nullptr,              // Info for drawing optimazation
                                  nullptr,              // target device information
                                  hdc,                  // Draw device HDC
                                  nullptr,              // Target device HDC
                                  (RECTL*)&rc,          // Bounding client rectangle
                                  nullptr,              // Clipping rectangle for metafiles
                                  &paintRect,           // Update rectangle
                                  nullptr,              // Call back function
                                  0,                    // Call back parameter
                                  0);                   // What view of the object

            if (pRenderWindow != nullptr) {
                pRenderWindow->ReleaseRenderDC(hdc);
            }
            //Mark as done after painting to avoid duplicate painting
            bNeedPaint = false;
        }
    }
    if (bNeedPaint) {
        PaintRichEdit(pRender, rcPaint);
    }
}

RichEdit::TxDrawData::TxDrawData():
    m_hDrawDC(nullptr),
    m_hOldBitmap(nullptr),
    m_hBitmap(nullptr),
    m_pBitmapBits(nullptr)
{

}

RichEdit::TxDrawData::~TxDrawData()
{
    Clear();
}

void RichEdit::TxDrawData::Clear()
{
    if ((m_hDrawDC != nullptr) && (m_hOldBitmap != nullptr)) {
        ::SelectObject(m_hDrawDC, m_hOldBitmap);
    }
    m_hOldBitmap = nullptr;
    if (m_hDrawDC != nullptr) {
        ::DeleteDC(m_hDrawDC);
        m_hDrawDC = nullptr;
    }
    if (m_hBitmap != nullptr) {
        ::DeleteObject(m_hBitmap);
        m_hBitmap = nullptr;
    }
    m_pBitmapBits = nullptr;
    m_szBitmap.Clear();
}

bool RichEdit::TxDrawData::CheckCreateBitmap(HDC hWindowDC, int32_t nWidth, int32_t nHeight)
{
    ASSERT((nWidth > 0) && (nHeight > 0));
    if ((nWidth <= 0) || (nHeight <= 0)) {
        return false;
    }
    if ((m_szBitmap.cx != nWidth) || (m_szBitmap.cy != nHeight)) {
        if (m_hBitmap != nullptr) {
            ::DeleteObject(m_hBitmap);
            m_hBitmap = nullptr;
        }
        m_pBitmapBits = nullptr;
    }
    if (m_hBitmap == nullptr) {
        m_pBitmapBits = nullptr;
        m_hBitmap = BitmapHelper::CreateGDIBitmap(nWidth, nHeight, true, &m_pBitmapBits);
        if ((m_hBitmap != nullptr) && (m_pBitmapBits != nullptr)) {
            m_szBitmap.cx = nWidth;
            m_szBitmap.cy = nHeight;

            if (m_hDrawDC == nullptr) {
                m_hDrawDC = ::CreateCompatibleDC(hWindowDC);
                ASSERT(m_hDrawDC != nullptr);
                if (m_hDrawDC != nullptr) {
                    m_hOldBitmap = ::SelectObject(m_hDrawDC, m_hBitmap);
                }
            }
            else {
                ::SelectObject(m_hDrawDC, m_hBitmap);
            }
        }
        else {
            if (m_hBitmap != nullptr) {
                ::DeleteObject(m_hBitmap);
                m_hBitmap = nullptr;
            }
            m_pBitmapBits = nullptr;
        }        
    }
    return (m_hBitmap != nullptr) && (m_pBitmapBits != nullptr) && (m_hDrawDC != nullptr);
}

// Ultra-high-performance uint8_t-specific container replacing std::vector<uint8_t>
// Reason: under C++17/VS2017, std::vector<uint8_t> has very poor performance
class RichEdit::FastBytes
{
public:
    // Default constructor: empty container, no memory allocation
    FastBytes() noexcept
        : m_data(nullptr), m_size(0), m_capacity(0)
    {}

    // Destructor: free memory
    ~FastBytes() noexcept
    {
        // Using free is faster than delete[] and has no destructor overhead
        if (m_data != nullptr) {
            std::free(m_data);
        }
    }

    // Copying is disabled (disabled for maximum speed; implement it yourself if copying is needed)
    FastBytes(const FastBytes&) = delete;
    FastBytes& operator=(const FastBytes&) = delete;

    // reserve: preallocate memory without changing size or initializing (fastest)
    void reserve(size_t new_capacity) noexcept
    {
        if (new_capacity <= m_capacity) {
            return;
        }

        // Raw malloc allocation is much faster than vector allocators
        uint8_t* new_data = static_cast<uint8_t*>(std::malloc(new_capacity));
        if (!new_data) {
            return; // Allocation failure is not handled (for maximum performance)
        }

        // Copy existing data (only valid data, no redundancy)
        if (m_data != nullptr) {
            if (m_size > 0) {
                std::memcpy(new_data, m_data, m_size);
            }
            std::free(m_data);
        }
        m_data = new_data;
        m_capacity = new_capacity;
    }

    // push_back: append an element at the end, no exceptions, no redundant checks
    inline void push_back(uint8_t value) noexcept
    {
        // Automatically grow when capacity is insufficient (1.5x growth, more memory-efficient than 2x with similar speed)
        if (m_size >= m_capacity) {
            const size_t new_cap = (m_capacity == 0) ? 16 : m_capacity * 3 / 2;
            reserve(new_cap);
        }
        m_data[m_size++] = value;
    }

    // size: return the current element count (inline, direct read)
    inline size_t size() const noexcept
    {
        return m_size;
    }

    // size: return the current capacity (inline, direct read)
    inline size_t capacity() const noexcept
    {
        return m_capacity;
    }

    // Fast direct access (faster than at, no checks, for internal use)
    inline uint8_t operator[](size_t index) const noexcept
    {
        return m_data[index];
    }

    //Set count to zero
    inline void clear() noexcept
    {
        // Only set size to 0; keep memory without freeing, copying or initializing
        // Speed = 1 instruction, much faster than vector
        m_size = 0;
    }

    //Set count to zero and release resources
    inline void clear_release() noexcept
    {
        m_size = 0;
        m_capacity = 0;
        if (m_data != nullptr) {
            std::free(m_data);
            m_data = nullptr;
        }
    }

    //Return internal buffer pointer directly (fastest access, no checks)
    inline uint8_t* data() noexcept
    {
        return m_data;
    }

    //Return internal buffer pointer directly (const version)
    inline const uint8_t* data() const noexcept
    {
        return m_data;
    }

    //Set element count directly (for quick updates after batch writes, no checks)
    //Caller must ensure new_size <= m_capacity
    inline void set_size(size_t new_size) noexcept
    {
        m_size = new_size;
    }

private:
    uint8_t* m_data;    // Raw data pointer (no wrapper, fastest access)
    size_t   m_size;    // Current element count
    size_t   m_capacity;// Allocated memory capacity
};

void RichEdit::PaintRichEdit(IRender* pRender, const UiRect& rcPaint)
{
    if (pRender == nullptr) {
        return;
    }

    UiRect rcTemp;
    if (!UiRect::Intersect(rcTemp, rcPaint, GetRect())) {
        return;
    }

    ITextServices* pTextServices = nullptr;
    if (m_pRichHost != nullptr) {
        pTextServices = m_pRichHost->GetTextServices();
    }
    if ((pTextServices == nullptr) || (m_pRichHost == nullptr)) {
        return;
    }

    const UiRect rc = m_pRichHost->GetControlRect();
    if (rc.IsEmpty()) {
        return;
    }

    std::vector<UiRect> clipRects;
    RenderClipType clipType = pRender->GetClipInfo(clipRects);
    if (clipType == RenderClipType::kEmpty) {
        //If the clip region is empty, no painting is needed
        return;
    }

    //Get the intersection with this control's paint area
    const UiRect& rcDirty = GetPaintRect();
    ASSERT(!rcDirty.IsEmpty());
    if (rcDirty.IsEmpty()) {
        return;
    }

    UiRect rcUpdate = rc;
    rcUpdate.Intersect(rcDirty);
    if (rcUpdate.IsEmpty()) {
        return;
    }

    if (!clipRects.empty()) {
        //clipRects are multiple rectangles split from the clip region (for example, a rounded rectangle is split into multiple rows),
        //only the intersection with this control's update region is needed here, computed from the bounding box of all rectangles;
        //do not intersect them one by one, otherwise the update region is clipped to empty and text cannot be drawn
        UiRect rcClipBound;
        for (const UiRect& clipRect : clipRects) {
            if (clipRect.IsEmpty()) {
                continue;
            }
            rcClipBound.Union(clipRect);
        }
        if (!rcUpdate.Intersect(rcClipBound)) {
            //The dirty region rectangle does not intersect the clip region; no painting is needed
            return;
        }
    }

    //Create the DC and bitmap required for drawing
    bool bRet = m_txDrawData.CheckCreateBitmap(GetDrawDC(), rc.Width(), rc.Height());
    ASSERT(bRet);
    if (!bRet) {
        return;
    }

    HDC hDrawDC = m_txDrawData.m_hDrawDC;
    LPVOID pBitmapBits = m_txDrawData.m_pBitmapBits;
    ASSERT((pBitmapBits != nullptr) && (hDrawDC != nullptr));
    if ((pBitmapBits == nullptr) || (hDrawDC == nullptr)) {
        return;
    }

    //Update region (relative to the bitmap top-left coordinates)
    rcUpdate.Offset(-rc.left, -rc.top);

    const int32_t nTop = std::max(rcUpdate.top, 0);
    const int32_t nBottom = std::min(rcUpdate.bottom, rc.Height());
    const int32_t nLeft = std::max(rcUpdate.left, 0);
    const int32_t nRight = std::min(rcUpdate.right, rc.Width());
    const int32_t nWidth = rc.Width();

    //Copy render engine source bitmap data
    //Optimization: read back only the update region to avoid a full GPU->CPU readback triggered by small dirty regions such as caret blinking (a significant cost for large text)
    bRet = true;
    if ((nLeft == 0) && (nTop == 0) && (nRight == nWidth) && (nBottom == rc.Height())) {
        //The update region covers the entire control; read back the whole block directly
        bRet = pRender->ReadPixels(rc, pBitmapBits, (size_t)nWidth * (size_t)rc.Height() * sizeof(uint32_t));
    }
    else {
        const int32_t nUpdateWidth = nRight - nLeft;
        const int32_t nUpdateHeight = nBottom - nTop;
        if ((nUpdateWidth > 0) && (nUpdateHeight > 0)) {
            const size_t nUpdateBytes = (size_t)nUpdateWidth * (size_t)nUpdateHeight * sizeof(uint32_t);
            if (m_pReadBackPixels == nullptr) {
                m_pReadBackPixels = std::make_unique<FastBytes>();
            }
            FastBytes& readBackPixels = *m_pReadBackPixels;
            if ((size_t)readBackPixels.capacity() > 2 * nUpdateBytes) {
                //When the cache is too large, release memory and reallocate an appropriate size to avoid excessive memory usage
                readBackPixels.clear_release();
            }
            readBackPixels.reserve(nUpdateBytes);
            if ((size_t)readBackPixels.capacity() < nUpdateBytes) {
                return; //Memory allocation failed
            }
            UiRect rcRead = rc;
            rcRead.left = rc.left + nLeft;
            rcRead.top = rc.top + nTop;
            rcRead.right = rc.left + nRight;
            rcRead.bottom = rc.top + nBottom;
            bRet = pRender->ReadPixels(rcRead, readBackPixels.data(), nUpdateBytes);
            if (bRet) {
                //Copy the read-back partial data row by row to the corresponding bitmap positions (the rest of the bitmap is neither drawn nor written back)
                const uint8_t* pSrc = readBackPixels.data();
                uint8_t* pDst = (uint8_t*)pBitmapBits + ((size_t)nTop * (size_t)nWidth + (size_t)nLeft) * sizeof(uint32_t);
                const size_t nRowBytes = (size_t)nUpdateWidth * sizeof(uint32_t);
                const size_t nDstRowBytes = (size_t)nWidth * sizeof(uint32_t);
                for (int32_t nRow = 0; nRow < nUpdateHeight; ++nRow) {
                    std::memcpy(pDst, pSrc, nRowBytes);
                    pSrc += nRowBytes;
                    pDst += nDstRowBytes;
                }
            }
        }
    }
    ASSERT(bRet);
    if (!bRet) {
        return;
    }

    //Clear the Alpha channel (mark as fully transparent)
    const uint32_t alphaMask = 0xFF000000u; //Alpha channel mask
    const uint32_t alphaClear = ~alphaMask; //Pixel mask after clearing Alpha

    if (m_pAlphaValues == nullptr) {
        m_pAlphaValues = std::make_unique<FastBytes>();
    }
    FastBytes& alphaValues = *m_pAlphaValues; //Remember the original Alpha values in this region
    int32_t nEstSize = (nBottom - nTop) * (nRight - nLeft);
    if (nEstSize > 0) {
        if ((int32_t)alphaValues.capacity() > 2 * nEstSize) {
            //When the cache is too large, release memory and reallocate an appropriate size to avoid excessive memory usage
            alphaValues.clear_release();
        }
        alphaValues.reserve(nEstSize);
    }
    //Reset size while keeping allocated capacity (prevent stale data from affecting later restoration)
    alphaValues.clear();

    bool bHasBkClolor = false; //Marks whether a background color is set
    bool bUseBkColorAlpha = false; //Marks whether the second stage uses bkColor's Alpha constant when restoring Alpha
    uint8_t bkColorAlphaValue = 0; //Alpha value of bkColor (used only when bUseBkColorAlpha=true)

    //First pass: save original Alpha values and clear the Alpha channel
    //Optimization: use uint32_t pixel operations + __restrict to let the compiler auto-vectorize (SSE2 handles 4 pixels at a time, AVX2 handles 8)
    if (nEstSize > 0) {
        uint8_t* __restrict pDst = alphaValues.data();
        uint32_t* __restrict pBits32 = (uint32_t*)pBitmapBits;
        uint32_t alphaOr = 0; //Accumulate any pixel's Alpha channel with bitwise OR to avoid per-pixel branches breaking vectorization
        for (int32_t i = nTop; i < nBottom; ++i) {
            uint32_t* pRow = pBits32 + (size_t)i * nWidth + nLeft;
            uint32_t* pEnd = pBits32 + (size_t)i * nWidth + nRight;
            while (pRow < pEnd) {
                const uint32_t pixel = *pRow;
                *pDst++ = (uint8_t)(pixel >> 24); //Save the original Alpha byte
                alphaOr |= pixel; //Accumulate (any pixel with nonzero Alpha is reflected in alphaOr's high byte)
                *pRow = pixel & alphaClear; //Clear the Alpha channel
                ++pRow;
            }
        }
        //Check for nonzero Alpha uniformly after the loop (avoid branches inside the loop breaking auto-vectorization)
        bHasBkClolor = ((alphaOr & alphaMask) != 0);
        //Keep size in sync to maintain invariants (stage two actually uses data() + known nEstSize, not size())
        alphaValues.set_size((size_t)nEstSize);
    }
    if (!bHasBkClolor && IsAlpha()) {
        //If the control has transparency and no background, drawing text directly would not display properly; handle the background color automatically
        std::string bkColor = GetBkColor();
        if (bkColor.empty()) {
            Control* pParent = GetParent();
            while ((pParent != nullptr) && bkColor.empty()) {
                bkColor = pParent->GetBkColor();
                pParent = pParent->GetParent();
            }
        }
        UiColor bkColorValue;
        if (!bkColor.empty()) {
            bkColorValue = GetUiColor(bkColor);
        }
        if (!bkColorValue.IsEmpty()) {
            //Use bkColor's Alpha constant as the restore value, avoiding unnecessary per-pixel fills of alphaValues
            bUseBkColorAlpha = true;
            bkColorAlphaValue = bkColorValue.GetA();
            //Optimization: precombine BGR into a single uint32_t literal (alpha=0) and write the whole pixel at once
            //     the inner loop has only 1 store + 1 pointer increment, so the hot loop can be fully vectorized
            const uint32_t bkColorPixel = ((uint32_t)bkColorValue.GetR() << 16) |
                                          ((uint32_t)bkColorValue.GetG() << 8) |
                                          (uint32_t)bkColorValue.GetB();
            uint32_t* __restrict pBits32 = (uint32_t*)pBitmapBits;
            for (int32_t i = nTop; i < nBottom; ++i) {
                uint32_t* pRow = pBits32 + (size_t)i * nWidth + nLeft;
                uint32_t* pEnd = pBits32 + (size_t)i * nWidth + nRight;
                while (pRow < pEnd) {
                    *pRow = bkColorPixel;
                    ++pRow;
                }
            }
        }
    }

    //Rectangle area of the bitmap
    RECTL rcBitmap = { 0, };
    rcBitmap.left = 0;
    rcBitmap.top = 0;
    rcBitmap.right = rcBitmap.left + rc.Width();
    rcBitmap.bottom = rcBitmap.top + rc.Height();

    //Set clip information to avoid drawing outside the update region
    bool bSetClipRect = false;
    if (!clipRects.empty()) {
        size_t nCount = clipRects.size() + 1;
        size_t nSize = sizeof(RGNDATAHEADER) + nCount * sizeof(RECT);
        RGNDATA* rgnData = (RGNDATA*)::malloc(nSize);
        ASSERT(rgnData != nullptr);
        if (rgnData != nullptr) {
            memset(rgnData, 0, nSize);
            rgnData->rdh.dwSize = sizeof(RGNDATAHEADER);
            rgnData->rdh.iType = RDH_RECTANGLES;
            rgnData->rdh.nCount = (DWORD)nCount;
            rgnData->rdh.rcBound.left = 0;
            rgnData->rdh.rcBound.top = 0;
            rgnData->rdh.rcBound.right = rc.Width();
            rgnData->rdh.rcBound.bottom = rc.Height();

            nCount = 0;
            LPRECT pRc = (LPRECT)rgnData->Buffer;
            for (UiRect clipRect : clipRects) {
                clipRect.Offset(-rc.left, -rc.top);
                RECT rcClip = { clipRect.left, clipRect.top, clipRect.right, clipRect.bottom };
                pRc[nCount++] = rcClip;
            }

            RECT rcClip = { rcUpdate.left, rcUpdate.top, rcUpdate.right, rcUpdate.bottom };
            pRc[nCount++] = rcClip;

            HRGN hRgn = ::ExtCreateRegion(nullptr, (DWORD)nSize, rgnData);
            ::free(rgnData);
            if (hRgn != nullptr) {
                bSetClipRect = true;
                ::SelectClipRgn(hDrawDC, hRgn);
                ::DeleteObject(hRgn);
            }
        }
    }
    if (!bSetClipRect) {
        ::IntersectClipRect(hDrawDC, rcUpdate.left, rcUpdate.top, rcUpdate.right, rcUpdate.bottom);
    }
    
    RECT rectUpdate = { rcUpdate.left, rcUpdate.top, rcUpdate.right, rcUpdate.bottom };
    pTextServices->TxDraw(DVASPECT_CONTENT,     // Draw Aspect
                            /*-1*/0,            // Lindex
                            nullptr,            // Info for drawing optimazation
                            nullptr,            // target device information
                            hDrawDC,            // Draw device HDC
                            nullptr,            // Target device HDC
                            &rcBitmap,          // Bounding client rectangle
                            nullptr,            // Clipping rectangle for metafiles
                            &rectUpdate,        // Update rectangle
                            nullptr,            // Call back function
                            0,                  // Call back parameter
                            0);                 // What view of the object

    //Restore Alpha (during drawing, the Alpha channel in the painted area may become abnormal)
    //Optimization: use uint32_t pixel operations + branchless bitwise blending for compiler auto-vectorization
    //      Key trick: mask = (pixel & alphaMask) == 0 ? alphaMask : 0 is implemented with CMOV, branchless
    //      Executed only when bHasBkClolor or bUseBkColorAlpha is true (avoiding a pointless full-bitmap scan):
    //        - bHasBkClolor==true: the first pass saved original Alpha, which must be restored from alphaValues
    //        - bUseBkColorAlpha==true: the bkColor path filled the bitmap and must be restored with bkColorAlpha
    //        - both false: the bitmap is already fully transparent (alpha=0 as read from the renderer),
    //                        after TxDraw the text has alpha>0 and the background alpha=0, exactly the desired final state,
    //                        so skip stage two entirely (saving a full bitmap scan)
    if (bHasBkClolor || bUseBkColorAlpha) {
        uint32_t* __restrict pBits32 = (uint32_t*)pBitmapBits;
        if (bUseBkColorAlpha) {
            //Restore using bkColor's Alpha constant without reading alphaValues pixel by pixel
            const uint32_t bkAlphaShifted = (uint32_t)bkColorAlphaValue << 24;
            for (int32_t i = nTop; i < nBottom; ++i) {
                uint32_t* pRow = pBits32 + (size_t)i * nWidth + nLeft;
                uint32_t* pEnd = pBits32 + (size_t)i * nWidth + nRight;
                while (pRow < pEnd) {
                    const uint32_t pixel = *pRow;
                    //Branchless: use bkAlphaShifted if current Alpha is 0, otherwise keep the original value
                    const uint32_t mask = ((pixel & alphaMask) == 0) ? alphaMask : 0;
                    *pRow = (pixel & alphaClear) | (bkAlphaShifted & mask);
                    ++pRow;
                }
            }
        }
        else {
            //Restore using the original Alpha values saved in the first pass
            const uint8_t* __restrict pSrc = alphaValues.data();
            for (int32_t i = nTop; i < nBottom; ++i) {
                uint32_t* pRow = pBits32 + (size_t)i * nWidth + nLeft;
                uint32_t* pEnd = pBits32 + (size_t)i * nWidth + nRight;
                while (pRow < pEnd) {
                    const uint32_t pixel = *pRow;
                    const uint32_t savedShifted = (uint32_t)(*pSrc) << 24;
                    //Branchless: use savedShifted if current Alpha is 0, otherwise keep the original value
                    const uint32_t mask = ((pixel & alphaMask) == 0) ? alphaMask : 0;
                    *pRow = (pixel & alphaClear) | (savedShifted & mask);
                    ++pSrc;
                    ++pRow;
                }
            }
        }
    }

    //Write the completed drawing data back to the render engine bitmap
    rcUpdate.Offset(rc.left, rc.top);
    bRet = pRender->WritePixels(pBitmapBits, rc.Width() * rc.Height() * sizeof(uint32_t), rc, rcUpdate);
    ASSERT(bRet);
}

void RichEdit::PaintChild(IRender* pRender, const UiRect& rcPaint)
{
    UiRect rcTemp;
    if (!UiRect::Intersect(rcTemp, rcPaint, GetRect())) {
        return;
    }

    PaintCaret(pRender, rcPaint);

    ScrollBar* pVScrollBar = GetVScrollBar();
    ScrollBar* pHScrollBar = GetHScrollBar();
    if (m_items.size() > 0) {
        UiRect rc = GetRectWithoutPadding();
        if (!!GetScrollBarFloat()) {
            if ((pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
                rc.right -= pVScrollBar->GetFixedWidth().GetInt32();
            }
            if ((pHScrollBar != nullptr) && pHScrollBar->IsValid()) {
                rc.bottom -= pHScrollBar->GetFixedHeight().GetInt32();
            }
        }
        if (!UiRect::Intersect(rcTemp, rcPaint, rc)) {
            for (auto it = m_items.begin(); it != m_items.end(); ++it) {
                auto pControl = *it;
                if ((pControl == nullptr) || !pControl->IsVisible()) {
                    continue;
                }
                UiRect controlPos = pControl->GetPos();
                if (!UiRect::Intersect(rcTemp, rcPaint, controlPos)) {
                    continue;
                }
                if (pControl->IsFloat()) {
                    if (!UiRect::Intersect(rcTemp, GetRect(), controlPos)) {
                        continue;
                    }
                    pControl->AlphaPaint(pRender, rcPaint);
                }
            }
        }
        else {
            AutoClip childClip(pRender, rcTemp);
            for (auto it = m_items.begin(); it != m_items.end(); ++it) {
                auto pControl = *it;
                if ((pControl == nullptr) || !pControl->IsVisible()) {
                    continue;
                }
                UiRect controlPos = pControl->GetPos();
                if (!UiRect::Intersect(rcTemp, rcPaint, controlPos)) {
                    continue;
                }
                if (pControl->IsFloat()) {
                    if (!UiRect::Intersect(rcTemp, GetRect(), controlPos)) {
                        continue;
                    }
                    pControl->AlphaPaint(pRender, rcPaint);
                }
                else {
                    if (!UiRect::Intersect(rcTemp, rc, controlPos)) {
                        continue;
                    }
                    pControl->AlphaPaint(pRender, rcPaint);
                }
            }
        }
    }

    if ((pVScrollBar != nullptr) && pVScrollBar->IsVisible()) {
        UiRect verBarPos = pVScrollBar->GetPos();
        if (UiRect::Intersect(rcTemp, rcPaint, verBarPos)) {
            pVScrollBar->AlphaPaint(pRender, rcPaint);
        }
    }

    if ((pHScrollBar != nullptr) && pHScrollBar->IsVisible()) {
        UiRect horBarPos = pHScrollBar->GetPos();
        if (UiRect::Intersect(rcTemp, rcPaint, horBarPos)) {
            pHScrollBar->AlphaPaint(pRender, rcPaint);
        }
    }
}

void RichEdit::PaintBorder(IRender* pRender)
{
    BaseClass::PaintBorder(pRender);
    if (!IsFocused() || IsReadOnly() || !IsEnabled()) {
        return;
    }
    //Draw the bottom border line
    std::string borderColor = GetFocusedBottomBorderColor();
    int32_t borderSize = GetFocusedBottomBorderSize();
    if ((borderSize > 0) && !borderColor.empty()) {
        UiColor dwBorderColor = GetUiColor(borderColor);
        UiRect rcBorder = GetRect();
        float fRoundWidth = 0;
        float fRoundHeight = 0;
        GetBorderRound(fRoundWidth, fRoundHeight);

        float fBottomBorderWidth = Dpi().GetScaleFloat(borderSize);
        rcBorder.right -= int32_t(fRoundWidth + 0.5f);
        rcBorder.left -= int32_t(fRoundWidth + 0.5f);
        UiPointF pt1((float)rcBorder.left, (float)rcBorder.bottom - fBottomBorderWidth / 2);
        UiPointF pt2((float)rcBorder.right, (float)rcBorder.bottom - fBottomBorderWidth / 2);
        DrawBorderLine(pRender, pt1, pt2, fBottomBorderWidth, dwBorderColor, GetBorderDashStyle());
    }
}

void RichEdit::CreateCaret(int32_t xWidth, int32_t yHeight)
{
    m_iCaretWidth = xWidth;
    m_iCaretHeight = yHeight;
    if (m_iCaretWidth < 0) {
        m_iCaretWidth = 0;
    }
    if (m_iCaretHeight < 0) {
        m_iCaretHeight = 0;
    }
}

void RichEdit::GetCaretSize(int32_t& xWidth, int32_t& yHeight) const
{
    xWidth = m_iCaretWidth;
    yHeight = m_iCaretHeight;
}

void RichEdit::ShowCaret(bool fShow)
{
    if (fShow) {
        m_bIsCaretVisible = true;
        m_drawCaretFlag.Cancel();
        std::function<void()> closure = UiBind(&RichEdit::ChangeCaretVisible, this);
        GlobalManager::Instance().Timer().AddTimer(m_drawCaretFlag.GetWeakFlag(), closure, 500);
    }
    else {
        m_bIsCaretVisible = false;
        m_drawCaretFlag.Cancel();
    }

    Invalidate();
}

void RichEdit::SetCaretColor(const std::string& dwColor)
{
    m_sCaretColor = dwColor;
}

std::string RichEdit::GetCaretColor() const
{
    return m_sCaretColor.c_str();
}

UiRect RichEdit::GetCaretRect() const
{
    UiRect rc = { m_iCaretPosX, m_iCaretPosY, m_iCaretPosX + m_iCaretWidth, m_iCaretPosY + m_iCaretHeight };
    return rc;
}

void RichEdit::SetCaretPos(int32_t xPos, int32_t yPos)
{
    m_iCaretPosX = xPos;
    m_iCaretPosY = yPos;
    ShowCaret(!m_richCtrl.HasSelText());
}

void RichEdit::GetCaretPos(int32_t& xPos, int32_t& yPos) const
{
    xPos = m_iCaretPosX;
    yPos = m_iCaretPosY;
}

void RichEdit::ChangeCaretVisible()
{
    m_bIsCaretVisible = !m_bIsCaretVisible;
    Invalidate();
}

void RichEdit::PaintCaret(IRender* pRender, const UiRect& /*rcPaint*/)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    if (IsReadOnly() && m_bNoCaretReadonly) {
        return;
    }

    if (m_bIsCaretVisible && !m_bIsComposition) {
        UiColor dwClrColor;
        if (!m_sCaretColor.empty()) {
            dwClrColor = this->GetUiColor(m_sCaretColor.c_str());
        }
        if (dwClrColor.IsEmpty()) {
            //Default caret color
            if ((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode()) {
                //Dark theme
                dwClrColor = UiColor(UiColors::White);
            }
            else {
                //Light theme
                dwClrColor = UiColor(UiColors::Black);
            }
        }
        //The insertion point is the left boundary of the caret rectangle; the pen aligns to line-width center, so the drawing point is the insertion point plus half the line width,
        //making the caret occupy [m_iCaretPosX, m_iCaretPosX + m_iCaretWidth) (consistent with the RichEdit2 implementation)
        const float fCaretCenterX = (float)m_iCaretPosX + (float)m_iCaretWidth / 2.0f;
        pRender->DrawLine(UiPointF(fCaretCenterX, (float)m_iCaretPosY), UiPointF(fCaretCenterX, (float)(m_iCaretPosY + m_iCaretHeight)), dwClrColor, (float)m_iCaretWidth);
    }
}

void RichEdit::SetPromptMode(bool bPrompt)
{
    if(bPrompt == m_bAllowPrompt)
        return;
    m_bAllowPrompt = bPrompt;
    Invalidate();
}

std::string RichEdit::GetPromptText() const
{
    std::string strText = m_sPromptText.c_str();
    if (strText.empty() && !m_sPromptTextId.empty()) {
        strText = GlobalManager::Instance().Lang().GetStringByID(m_sPromptTextId.c_str());
    }

    return strText;
}

std::string RichEdit::GetUTF8PromptText() const
{
    std::string strOut = StringConvert::TToUTF8(GetPromptText());
    return strOut;
}

void RichEdit::SetPromptText(const std::string& strText)
{
    if (m_sPromptText != strText) {
        m_sPromptText = strText;
        Invalidate();
    }
}

void RichEdit::SetUTF8PromptText(const std::string& strText)
{
    std::string strOut = StringConvert::UTF8ToT(strText);
    SetPromptText(strOut);
}

void RichEdit::SetPromptTextId(const std::string& strTextId)
{
    if (m_sPromptTextId != strTextId) {
        m_sPromptTextId = strTextId;
        Invalidate();
    }
}

void RichEdit::SetUTF8PromptTextId(const std::string& strTextId)
{
    std::string strOut = StringConvert::UTF8ToT(strTextId);
    SetPromptTextId(strOut);
}

void RichEdit::PaintPromptText(IRender* pRender)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    if (!m_bAllowPrompt) {
        return;
    }
    if (GetTextLength() != 0) {
        return;
    }

    if (m_pRichHost == nullptr) {
        return;
    }

    std::string strPrompt = GetPromptText();
    if (strPrompt.empty() || m_sPromptColor.empty()) {
        return;
    }

    UiRect rc;
    m_pRichHost->GetControlRect(&rc);

    //Prompt text uses the same alignment as normal text (GetControlRect already removes text padding)
    uint32_t uTextStyle = TEXT_NOCLIP;
    HorAlignType hAlignType = m_pRichHost->GetTextHAlignType();
    if (hAlignType == HorAlignType::kAlignCenter) {
        uTextStyle |= TEXT_HCENTER;
    }
    else if (hAlignType == HorAlignType::kAlignRight) {
        uTextStyle |= TEXT_RIGHT;
    }
    else {
        uTextStyle |= TEXT_LEFT;
    }

    DrawStringParam drawParam;
    drawParam.pFont = GetIFontById(m_sFontId.c_str());
    drawParam.uFormat = uTextStyle;
    drawParam.textRect = rc;
    drawParam.dwTextColor = GetUiColor(m_sPromptColor.c_str());

    pRender->DrawString(strPrompt, drawParam);
}

std::string RichEdit::GetFocusedImage()
{
    if (m_pFocusedImage != nullptr) {
        return m_pFocusedImage->GetImageString();
    }
    return std::string();
}

void RichEdit::SetFocusedImage( const std::string& strImage )
{
    if (m_pFocusedImage == nullptr) {
        m_pFocusedImage = new Image;
    }
    m_pFocusedImage->SetImageString(strImage, Dpi());
    Invalidate();
}

void RichEdit::PaintStateImages(IRender* pRender)
{
    if (IsReadOnly()) {
        return;
    }

    if (IsFocused()) {
        if (m_pFocusedImage != nullptr) {
            PaintImage(pRender, m_pFocusedImage);
        }        
        PaintPromptText(pRender);
    }
    else {
        BaseClass::PaintStateImages(pRender);
        PaintPromptText(pRender);
    }
}

void RichEdit::SetNoSelOnKillFocus(bool bNoSel)
{
    m_bNoSelOnKillFocus = bNoSel;
}

void RichEdit::SetSelAllOnFocus(bool bSelAll)
{
    m_bSelAllOnFocus = bSelAll;
}

void RichEdit::SetNoCaretReadonly()
{
    m_bNoCaretReadonly = true;
}

float RichEdit::GetRowSpacingMul() const
{
    return m_fRowSpacingMul;
}

void RichEdit::SetRowSpacingMul(float fRowSpacingMul)
{
    if (m_fRowSpacingMul != fRowSpacingMul) {
        m_fRowSpacingMul = fRowSpacingMul;
        if (m_fRowSpacingMul <= 0.01f) {
            m_fRowSpacingMul = 1.0f;
        }
        DoSetRowSpacingMul(m_fRowSpacingMul);
    }
}

void RichEdit::DoSetRowSpacingMul(float fRowSpacingMul)
{
    PARAFORMAT2 pf2;
    GetParaFormat(pf2);
    pf2.cbSize = sizeof(PARAFORMAT2);
    pf2.dwMask = PFM_LINESPACING;            // This mask must be set to enable line spacing
    pf2.bLineSpacingRule = 5;                // Multiple line spacing mode
    pf2.dyLineSpacing = (LONG)(fRowSpacingMul * 20); // fRowSpacingMul times line spacing (fRowSpacingMul * 20)
    SetParaFormat(pf2);
}

void RichEdit::ClearImageCache()
{
    BaseClass::ClearImageCache();
    if (m_pFocusedImage != nullptr) {
        m_pFocusedImage->ClearImageCache();
    }    
}

void RichEdit::SetTextPadding(UiPadding padding, bool bNeedDpiScale)
{
    ASSERT((padding.left >= 0) && (padding.top >= 0) && (padding.right >= 0) && (padding.bottom >= 0));
    if ((padding.left < 0) || (padding.top < 0) ||
        (padding.right < 0) || (padding.bottom < 0)) {
        return;
    }
    if (bNeedDpiScale) {
        Dpi().ScalePadding(padding);
    }
    if (!GetTextPadding().Equals(padding)) {
        m_rcTextPadding.left = TruncateToUInt16(padding.left);
        m_rcTextPadding.top = TruncateToUInt16(padding.top);
        m_rcTextPadding.right = TruncateToUInt16(padding.right);
        m_rcTextPadding.bottom = TruncateToUInt16(padding.bottom);
        RelayoutOrRedraw();
    }
}

UiPadding RichEdit::GetTextPadding() const
{
    return UiPadding(m_rcTextPadding.left, m_rcTextPadding.top, m_rcTextPadding.right, m_rcTextPadding.bottom);
}

void RichEdit::SetUseControlCursor(bool bUseControlCursor)
{
    m_bUseControlCursor = bUseControlCursor;
}

void RichEdit::GetClipboardText(std::wstring& out )
{
    out.clear();
    BOOL ret = ::OpenClipboard(nullptr);
    if(ret) {
        if(::IsClipboardFormatAvailable(CF_UNICODETEXT)) {
            HANDLE h = ::GetClipboardData(CF_UNICODETEXT);
            if(h != INVALID_HANDLE_VALUE) {
                std::wstring::value_type* buf = (std::wstring::value_type*)::GlobalLock(h);
                if(buf != nullptr)    {
                    std::wstring str(buf, GlobalSize(h)/sizeof(std::wstring::value_type));
                    out = str;
                    ::GlobalUnlock(h);
                }
            }
        }
        else if(::IsClipboardFormatAvailable(CF_TEXT)) {
            HANDLE h = ::GetClipboardData(CF_TEXT);
            if(h != INVALID_HANDLE_VALUE) {
                char* buf = (char*)::GlobalLock(h);
                if(buf != nullptr)    {
                    std::string str(buf, GlobalSize(h));
                    out = StringConvert::MBCSToUnicode(str);
                    ::GlobalUnlock(h);
                }
            }
        }
        ::CloseClipboard();
    }
}

void RichEdit::AttachSelChanged(const EventCallback& callback, EventCallbackID callbackID)
{ 
    AttachEvent(kEventSelChanged, callback, callbackID);
    uint32_t oldEventMask = m_richCtrl.GetEventMask();
    if (!(oldEventMask & ENM_SELCHANGE)) {
        m_richCtrl.SetEventMask(oldEventMask | ENM_SELCHANGE);
        ASSERT(m_richCtrl.GetEventMask() & ENM_SELCHANGE);
        ASSERT(m_richCtrl.GetEventMask() & ENM_CHANGE);
        ASSERT(m_richCtrl.GetEventMask() & ENM_LINK);
    }    
}

void RichEdit::SetEnableWheelZoom(bool bEnable)
{
    m_bEnableWheelZoom = bEnable;
}

bool RichEdit::IsEnableWheelZoom(void) const
{
    return m_bEnableWheelZoom;
}

void RichEdit::SetEnableDefaultContextMenu(bool bEnable)
{
    if (m_bEnableDefaultContextMenu != bEnable) {
        m_bEnableDefaultContextMenu = bEnable;
        if (bEnable) {
            AttachContextMenu([this](const ui::EventArgs& args) {
                if (args.eventType == ui::kEventContextMenu) {
                    ui::UiPoint pt = args.ptMouse;
                    if ((pt.x != -1) && (pt.y != -1)) {
                        //Context menu from right-click: move the caret to the click position
                        ShowPopupMenu(pt, true);
                    }
                    else {
                        //Shift + F10 context menu generated by the system: keep the caret position unchanged and pop up the menu at the caret
                        int32_t nSelStart = 0;
                        int32_t nSelEnd = 0;
                        GetSel(nSelStart, nSelEnd);
                        //When the caret is outside the visible area, scroll it into view first to ensure the menu pops up at the correct position
                        ScrollCaret();
                        //The system control's character coordinates are layout coordinates; subtract the outer scroll container's offset to convert to window client coordinates
                        UiPoint caretPt = PosFromChar(nSelEnd);
                        const UiPoint scrollOffset = GetScrollOffsetInScrollBox();
                        caretPt.Offset(-scrollOffset.x, -scrollOffset.y);
                        ShowPopupMenu(caretPt, false);
                    }
                }
                return true;
                });
        }
        else {
            DetachEvent(kEventContextMenu);
        }
    }
}

bool RichEdit::IsEnableDefaultContextMenu() const
{
    return m_bEnableDefaultContextMenu;
}

void RichEdit::ShowPopupMenu(const ui::UiPoint& point, bool bUpdateCaretPos)
{
    RichEdit* pRichEdit = this;
    if ((pRichEdit == nullptr) || !pRichEdit->IsEnabled() || pRichEdit->IsPasswordMode()) {
        return;
    }

    //If no text is selected, move the caret to the clicked position (menus from keyboard shortcuts do not change caret position)
    int32_t nStartChar = 0; 
    int32_t nEndChar = 0;
    pRichEdit->GetSel(nStartChar, nEndChar);
    if (bUpdateCaretPos && (nStartChar == nEndChar)) {
        //point is in window client coordinates; add the outer scroll container's offset to convert to the system control's layout coordinates
        UiPoint ptLayout = point;
        const UiPoint scrollOffset = GetScrollOffsetInScrollBox();
        ptLayout.Offset(scrollOffset.x, scrollOffset.y);
        int32_t pos = pRichEdit->m_richCtrl.CharFromPos(POINT{ ptLayout.x, ptLayout.y });
        if (pos >= 0) {
            pRichEdit->SetSel(pos, pos);
            pRichEdit->GetSel(nStartChar, nEndChar);
        }
    }
    
    std::string skinFolder = std::string(DUI_PUBLIC_RES_DIR) + "/menu/";
    Menu* menu = new Menu(GetWindow());//The parent window must be set; otherwise the program status bar becomes inactive while the menu is shown
    menu->SetSkinFolder(skinFolder);
    std::string xml("rich_edit_menu.xml");

    //Do not hide the currently selected text while the menu is shown
    m_bContextMenuShown = true;
    if ((m_pRichHost != nullptr) && m_pRichHost->IsHideSelection()) {
        m_pRichHost->SetHideSelection(false);
    }
    //Menu close event
    std::weak_ptr<WeakFlag> richEditFlag = GetWeakFlag();
    menu->AttachWindowCloseMsg([this, richEditFlag](const ui::EventArgs&) {
        if (!richEditFlag.expired()) {
            m_bContextMenuShown = false;
            //Restore the HideSelection property
            if((m_pRichHost != nullptr) && (m_pRichHost->IsHideSelection() != m_bHideSelection) && !IsFocused()) {
                m_pRichHost->SetHideSelection(m_bHideSelection);
            }
        }
        return true;
        });

    //The menu popup position must be in screen coordinates
    UiPoint pt = point;
    ClientToScreen(pt);
    menu->ShowMenu(xml, pt);

    ui::MenuItem* menu_item = nullptr;
    //Update command states and add menu command handlers
    bool hasSelText = nEndChar > nStartChar ? true : false;
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl("edit_menu_copy"));
    if (menu_item != nullptr) {
        if (!hasSelText) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Copy();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl("edit_menu_cut"));
    if (menu_item != nullptr) {
        if (!hasSelText) {
            menu_item->SetEnabled(false);
        }
        else if (pRichEdit->IsReadOnly()) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Cut();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl("edit_menu_paste"));
    if (menu_item != nullptr) {
        if (!pRichEdit->CanPaste()) {
            menu_item->SetEnabled(false);
        }
        else if (pRichEdit->IsReadOnly()) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Paste();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl("edit_menu_del"));
    if (menu_item != nullptr) {
        if (!hasSelText) {
            menu_item->SetEnabled(false);
        }
        else if (pRichEdit->IsReadOnly()) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Clear();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl("edit_menu_sel_all"));
    if (menu_item != nullptr) {
        if ((nStartChar == 0) && (nEndChar == pRichEdit->GetTextLength())) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->SetSelAll();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl("edit_menu_undo"));
    if (menu_item != nullptr) {
        if (!pRichEdit->CanUndo()) {
            menu_item->SetEnabled(false);
        }
        else if (pRichEdit->IsReadOnly()) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Undo();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl("edit_menu_redo"));
    if (menu_item != nullptr) {
        if (!pRichEdit->CanRedo()) {
            menu_item->SetEnabled(false);
        }
        else if (pRichEdit->IsReadOnly()) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Redo();
            return true;
            });
    }
}

void RichEdit::OnTextChanged()
{
    if (IsNumberOnly() && ((GetMinNumber() != INT64_MIN) || (GetMaxNumber() != INT64_MAX))) {
        //Numeric mode: check whether the number represented by the text is within range
        std::string text = GetText();
        if (!text.empty()) {
            int64_t n = StringUtil::StringToInt64(text);
            if (n < GetMinNumber()) {
                //Below the minimum number; correct it
                int64_t newValue = GetMinNumber();
                SetTextNoEvent(StringUtil::Int64ToString(newValue));
                if (!m_bDisableTextChangeEvent) {
                    SendEvent(kEventTextChanged);
                }
                return;
            }
            else if (n > GetMaxNumber()) {
                //Above the maximum number; correct it
                int64_t newValue = GetMaxNumber();
                SetTextNoEvent(StringUtil::Int64ToString(newValue));
                if (!m_bDisableTextChangeEvent) {
                    SendEvent(kEventTextChanged);
                }
                return;
            }
        }
    }
    if (!m_bDisableTextChangeEvent) {
        SendEvent(kEventTextChanged);
    }
}

bool RichEdit::SetSpinClass(const std::string& spinClass)
{
    std::string spinBoxClass;
    std::string spinBtnUpClass;
    std::string spinBtnDownClass;
    std::vector<std::string> classNames = StringUtil::Split(spinClass, ",");
    if (classNames.size() == 3) {
        auto iter = classNames.begin();
        spinBoxClass = *iter++;
        spinBtnUpClass = *iter++;
        spinBtnDownClass = *iter++;
    }
    if (!spinClass.empty()) {
        ASSERT(!spinBoxClass.empty() && !spinBtnUpClass.empty() && !spinBtnDownClass.empty());
    }
    if (!spinBoxClass.empty() && !spinBtnUpClass.empty() && !spinBtnDownClass.empty()) {        
        Button* pUpButton = nullptr;
        Button* pDownButton = nullptr;
        if (m_pSpinBox == nullptr) {
            m_pSpinBox = new VBox(GetWindow());
            AddItem(m_pSpinBox);

            pUpButton = new Button(GetWindow());
            //Spin buttons do not participate in Tab focus switching and do not take focus (clicking them does not interrupt edit-box input)
            pUpButton->SetTabStop(false);
            pUpButton->SetNoFocus();
            m_pSpinBox->AddItem(pUpButton);

            pDownButton = new Button(GetWindow());
            pDownButton->SetTabStop(false);
            pDownButton->SetNoFocus();
            m_pSpinBox->AddItem(pDownButton);
        }
        else {
            pUpButton = dynamic_cast<Button*>(m_pSpinBox->GetItemAt(0));
            pDownButton = dynamic_cast<Button*>(m_pSpinBox->GetItemAt(1));            
        }

        ASSERT((pUpButton != nullptr) && (pDownButton != nullptr));
        if ((pUpButton == nullptr) || (pDownButton == nullptr)) {
            RemoveItem(m_pSpinBox);
            m_pSpinBox = nullptr;
            return false;
        }
        m_pSpinBox->SetClass(spinBoxClass);
        pUpButton->SetClass(spinBtnUpClass);
        pDownButton->SetClass(spinBtnDownClass);
        
        //Attach event handlers
        pUpButton->DetachEvent(kEventClick);
        pUpButton->AttachClick([this](const EventArgs& /*args*/){
            AdjustTextNumber(GetSpinStep());
            return true;
            });

        pUpButton->DetachEvent(kEventMouseButtonDown);
        pUpButton->AttachButtonDown([this](const EventArgs& /*args*/) {
            StartAutoAdjustTextNumberTimer(GetSpinStep());
            return true;
            });

        pUpButton->DetachEvent(kEventMouseButtonUp);
        pUpButton->AttachButtonUp([this](const EventArgs& /*args*/) {
            StopAutoAdjustTextNumber();
            return true;
            });

        pUpButton->DetachEvent(kEventMouseLeave);
        pUpButton->AttachMouseLeave([this](const EventArgs& /*args*/) {
            StopAutoAdjustTextNumber();
            return true;
            });

        pDownButton->DetachEvent(kEventClick);
        pDownButton->AttachClick([this](const EventArgs& /*args*/) {
            StopAutoAdjustTextNumber();
            AdjustTextNumber(-GetSpinStep());
            return true;
            });

        pDownButton->DetachEvent(kEventMouseButtonDown);
        pDownButton->AttachButtonDown([this](const EventArgs& /*args*/) {
            StartAutoAdjustTextNumberTimer(-GetSpinStep());
            return true;
            });

        pDownButton->DetachEvent(kEventMouseButtonUp);
        pDownButton->AttachButtonUp([this](const EventArgs& /*args*/) {
            StopAutoAdjustTextNumber();
            return true;
            });

        pDownButton->DetachEvent(kEventMouseLeave);
        pDownButton->AttachMouseLeave([this](const EventArgs& /*args*/) {
            StopAutoAdjustTextNumber();
            return true;
            });
        return true;
    }
    else {
        if (m_pSpinBox != nullptr) {
            RemoveItem(m_pSpinBox);
            m_pSpinBox = nullptr;
        }    
    }
    return false;
}

bool RichEdit::SetEnableSpin(bool bEnable, const std::string& spinClass, int64_t nMin, int64_t nMax)
{
    bool bRet = false;
    if (bEnable) {
        ASSERT(!spinClass.empty());
        if (spinClass.empty()) {
            return false;
        }
        bRet = SetSpinClass(spinClass);
        if (bRet) {
            SetNumberOnly(true);
            if ((nMin != 0) || (nMax != 0)) {
                SetMaxNumber(nMax);
                SetMinNumber(nMin);
            }            
        }
    }
    else {
        bool hasSpin = m_pSpinBox != nullptr;
        SetSpinClass("");
        bRet = true;
        if (hasSpin) {
            SetNumberOnly(false);
            SetMaxNumber(INT64_MAX);
            SetMinNumber(INT64_MIN);
        }        
    }
    return bRet;
}

int64_t RichEdit::GetTextNumber() const
{
    std::string text = GetText();
    if (text.empty()) {
        return 0;
    }
    int64_t n = StringUtil::StringToInt64(text);
    return n;
}

void RichEdit::SetTextNumber(int64_t nValue)
{
    int32_t nSelStartChar = -1;
    int32_t nSelEndChar = -1;
    GetSel(nSelStartChar, nSelEndChar);
    if (!m_numberFormat.empty()) {
        SetText(StringUtil::Printf(m_numberFormat.c_str(), nValue));
    }
    else {
        SetText(StringUtil::Int64ToString(nValue));
    }
    if ((nSelStartChar == nSelEndChar) && (nSelStartChar >= 0) && (nSelStartChar <= GetTextLength())) {
        SetSel(nSelStartChar, nSelStartChar);
    }
}

void RichEdit::AdjustTextNumber(int32_t nDelta)
{
    ASSERT(IsNumberOnly());
    if (IsNumberOnly()) {
        const int64_t nOldValue = GetTextNumber();
        int64_t nNewValue = nOldValue + nDelta;
        if (((GetMinNumber() != INT64_MIN) || (GetMaxNumber() != INT64_MAX))) {
            if (nNewValue > GetMaxNumber()) {
                //Above the maximum number; correct it
                nNewValue = GetMaxNumber();
            }
            else if (nNewValue < GetMinNumber()) {
                //Less than the minimum number; correct it
                nNewValue = GetMinNumber();
            }
        }
        if (nNewValue != nOldValue) {
            SetTextNumber(nNewValue);
        }
    }
}

void RichEdit::StartAutoAdjustTextNumberTimer(int32_t nDelta)
{
    if (nDelta != 0) {
        //Start timer
        m_flagAdjustTextNumber.Cancel();
        std::function<void()> closure = UiBind(&RichEdit::StartAutoAdjustTextNumber, this, nDelta);
        GlobalManager::Instance().Timer().AddTimer(m_flagAdjustTextNumber.GetWeakFlag(), closure, 1000, 1);
    }
}

void RichEdit::StartAutoAdjustTextNumber(int32_t nDelta)
{
    if (nDelta != 0) {
        //Start timer
        m_flagAdjustTextNumber.Cancel();
        std::function<void()> closure = UiBind(&RichEdit::AdjustTextNumber, this, nDelta);
        GlobalManager::Instance().Timer().AddTimer(m_flagAdjustTextNumber.GetWeakFlag(), closure, 120);
    }
}

void RichEdit::StopAutoAdjustTextNumber()
{
    m_flagAdjustTextNumber.Cancel();
}

void RichEdit::SetSpinStep(int32_t nStep)
{
    ASSERT(nStep > 0);
    if (nStep > 0) {
        m_nSpinStep = nStep;
    }
}

int32_t RichEdit::GetSpinStep() const
{
    return m_nSpinStep;
}

void RichEdit::SetReplaceNewline(bool bReplaceNewline)
{
    m_bReplaceNewline = bReplaceNewline;
}

bool RichEdit::IsReplaceNewline() const
{
    return m_bReplaceNewline;
}

void RichEdit::SetClearBtnClass(const std::string& btnClass)
{
    if (!btnClass.empty()) {
        ASSERT(m_pClearButton == nullptr);
        if (m_pClearButton != nullptr) {
            return;
        }
        Button* pClearButton = new Button(GetWindow());
        pClearButton->SetClass(btnClass);
        pClearButton->SetNoFocus();
        pClearButton->SetVisible(false);
        AddItem(pClearButton);
        m_pClearButton = pClearButton;

        //Handle button click event
        pClearButton->AttachClick([this](const EventArgs& /*args*/) {
            SetText("");
            return true;
            });
    }
}

void RichEdit::SetClearButtonEnabled(bool bEnabled)
{
    m_bClearButtonEnabled = bEnabled;
    if (m_pClearButton != nullptr) {
        if (!bEnabled) {
            m_pClearButton->SetFadeVisible(false);
        }
        else if (IsFocused() && !IsReadOnly()) {
            m_pClearButton->SetFadeVisible(true);
        }
    }
}

void RichEdit::SetShowPasswordBtnClass(const std::string& btnClass)
{
    if (!btnClass.empty()) {
        ASSERT(m_pShowPasswordButton == nullptr);
        if (m_pShowPasswordButton != nullptr) {
            return;
        }
        Button* pButton = new Button(GetWindow());
        pButton->SetClass(btnClass);
        pButton->SetNoFocus();
        pButton->SetVisible(false);
        AddItem(pButton);
        m_pShowPasswordButton = pButton;

        //Handle button click event
        pButton->AttachClick([this](const EventArgs& /*args*/) {
            SetShowPassword(false);
            return true;
            });
        pButton->AttachButtonDown([this](const EventArgs& /*args*/) {
            SetShowPassword(true);
            return true;
            });
        pButton->AttachButtonUp([this](const EventArgs& /*args*/) {
            SetShowPassword(false);
            return true;
            });
        pButton->AttachMouseLeave([this](const EventArgs& /*args*/) {
            SetShowPassword(false);
            return true;
            });
    }
    else {
        if (m_pShowPasswordButton != nullptr) {
            RemoveItem(m_pShowPasswordButton);
            m_pShowPasswordButton = nullptr;
        }
    }
}

void RichEdit::GetCharFormat(const std::string& fontId, CHARFORMAT2W& cf) const
{
    ZeroMemory(&cf, sizeof(CHARFORMAT2W));
    cf.cbSize = sizeof(CHARFORMAT2W);
    m_richCtrl.GetDefaultCharFormat(cf);
    IFont* pFont = GlobalManager::Instance().Font().GetIFont(fontId, Dpi());
    if (pFont != nullptr) {
        wcscpy_s(cf.szFaceName, StringConvert::TToWString(pFont->FontName()).c_str());
        cf.dwMask |= CFM_FACE;

        cf.yHeight = ConvertToFontHeight(pFont->FontSize());
        cf.dwMask |= CFM_SIZE;

        LOGFONTW lf = { 0, };
        ::GetObjectW(::GetStockObject(DEFAULT_GUI_FONT), sizeof(LOGFONTW), &lf);

        cf.bCharSet = lf.lfCharSet;
        cf.dwMask |= CFM_CHARSET;

        cf.bPitchAndFamily = lf.lfPitchAndFamily;

        if (pFont->IsUnderline()) {
            cf.dwEffects |= CFE_UNDERLINE;
        }
        else {
            cf.dwEffects &= ~CFE_UNDERLINE;
        }
        cf.dwMask |= CFM_UNDERLINE;

        if (pFont->IsStrikeOut()) {
            cf.dwEffects |= CFE_STRIKEOUT;
        }
        else {
            cf.dwEffects &= ~CFE_STRIKEOUT;
        }
        cf.dwMask |= CFM_STRIKEOUT;

        if (pFont->IsItalic()) {
            cf.dwEffects |= CFE_ITALIC;
        }
        else {
            cf.dwEffects &= ~CFE_ITALIC;
        }
        cf.dwMask |= CFM_ITALIC;

        if (pFont->IsBold()) {
            cf.dwEffects |= CFE_BOLD;
        }
        else {
            cf.dwEffects &= ~CFE_BOLD;
        }
        cf.dwMask |= CFM_BOLD;
    }
}

void RichEdit::SetFontIdInternal(const std::string& fontId)
{
    CHARFORMAT2W cf;
    GetCharFormat(fontId, cf);
    BOOL bRet = m_richCtrl.SetDefaultCharFormat(cf);
    ASSERT_UNUSED_VARIABLE(bRet);
}

void RichEdit::SetTextColorInternal(const UiColor& textColor)
{
    if (!textColor.IsEmpty()) {
        CHARFORMAT2W cf;
        ZeroMemory(&cf, sizeof(CHARFORMAT2W));
        cf.cbSize = sizeof(CHARFORMAT2W);
        m_richCtrl.GetDefaultCharFormat(cf);
        cf.dwMask = CFM_COLOR;
        cf.crTextColor = textColor.ToCOLORREF((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode());
        cf.dwEffects &= ~CFE_AUTOCOLOR;
        BOOL bRet = m_richCtrl.SetDefaultCharFormat(cf);
        ASSERT_UNUSED_VARIABLE(bRet);
    }
}

void RichEdit::SetTextHAlignType(HorAlignType alignType)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetTextHAlignType(alignType);
    }
    PARAFORMAT pf;
    ZeroMemory(&pf, sizeof(PARAFORMAT));
    pf.cbSize = sizeof(PARAFORMAT);
    m_richCtrl.GetParaFormat(pf);
    pf.dwMask |= PFM_ALIGNMENT;
    if (alignType == HorAlignType::kAlignCenter) {
        pf.wAlignment = PFA_CENTER;
    }        
    else if (alignType == HorAlignType::kAlignRight) {
        pf.wAlignment = PFA_RIGHT;
    }
    else {
        pf.wAlignment = PFA_LEFT;
    }
    BOOL bRet = m_richCtrl.SetParaFormat(pf);
    ASSERT_UNUSED_VARIABLE(bRet);
}

void RichEdit::SetTextVAlignType(VerAlignType alignType)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetTextVAlignType(alignType);
    }
}

int32_t RichEdit::ConvertToFontHeight(int32_t fontSize) const
{
    bool bGetDC = false;
    HDC hDC = GetDrawDC();
    if (hDC == nullptr) {
        hDC = ::GetDC(nullptr);
        bGetDC = true;
    }
    LONG yPixPerInch = ::GetDeviceCaps(hDC, LOGPIXELSY);
    if (bGetDC && (hDC != nullptr)) {
        ::ReleaseDC(nullptr, hDC);
        hDC = nullptr;
    }
    if (yPixPerInch == 0) {
        yPixPerInch = 96;
    }
    constexpr const int32_t LY_PER_INCH = 1440;
    int32_t lfHeight = fontSize * LY_PER_INCH / yPixPerInch;
    return lfHeight;
}

bool RichEdit::FindRichText(const FindTextParam& findParam, TextCharRange& chrgText) const
{
    DWORD dwFlags = findParam.bMatchCase ? FR_MATCHCASE : 0;
    dwFlags |= findParam.bMatchWholeWord ? FR_WHOLEWORD : 0;
    dwFlags |= findParam.bFindDown ? FR_DOWN : 0;
    FINDTEXTEXW ft;
    ZeroMemory(&ft, sizeof(ft));
    ft.chrg.cpMin = findParam.chrg.cpMin;
    ft.chrg.cpMax = findParam.chrg.cpMax;
    std::wstring findText = StringConvert::TToWString(findParam.findText);
    ft.lpstrText = findText.c_str();
    LONG nIndex = FindRichText(dwFlags, ft);
    if (nIndex != -1) {
        //Content found; select the found content
        chrgText.cpMin = ft.chrgText.cpMin;
        chrgText.cpMax = ft.chrgText.cpMax;
        return true;
    }
    return false;
}

void RichEdit::SetHideSelection(bool fHideSelection)
{
    m_bHideSelection = fHideSelection;//Record state
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetHideSelection(fHideSelection);
    }
}

bool RichEdit::IsHideSelection() const
{
    bool bRet = false;
    if (m_pRichHost != nullptr) {
        bRet = m_pRichHost->IsHideSelection();
    }
    return bRet;
}

void RichEdit::SetFocusedBottomBorderSize(int32_t nBottomBorderSize)
{
    ASSERT(nBottomBorderSize > 0);
    if (nBottomBorderSize < 0) {
        nBottomBorderSize = 0;
    }
    m_nFocusBottomBorderSize = ui::TruncateToUInt8(nBottomBorderSize);
}

int32_t RichEdit::GetFocusedBottomBorderSize() const
{
    return (int32_t)(uint32_t)m_nFocusBottomBorderSize;
}

void RichEdit::SetFocusedBottomBorderColor(const std::string& bottomBorderColor)
{
    m_sFocusBottomBorderColor = bottomBorderColor;
}

std::string RichEdit::GetFocusedBottomBorderColor() const
{
    return m_sFocusBottomBorderColor.c_str();
}

void RichEdit::SetEnableDragDrop(bool bEnable)
{
    BaseClass::SetEnableDragDrop(bEnable);
    ASSERT(m_pRichHost != nullptr);
    if (m_pRichHost == nullptr) {
        return;
    }
    if (bEnable) {
        m_pControlDropTarget = new RichEditDropTarget(this, m_pRichHost->GetTextServices());
    }
    else {
        if (m_pControlDropTarget != nullptr) {
            delete m_pControlDropTarget;
            m_pControlDropTarget = nullptr;
        }
    }
}

bool RichEdit::IsEnableDragDrop() const
{
    return m_pControlDropTarget != nullptr;
}

ControlDropTarget_Windows* RichEdit::GetControlDropTarget()
{
    if (IsReadOnly() || IsPasswordMode() || !IsEnabled()) {
        //Read-only, password, and disabled modes disable drag-and-drop
        return nullptr;
    }
    return m_pControlDropTarget;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifdef DUI_RICHEDIT_SUPPORT_RICHTEXT
void RichEdit::SetSaveSelection(bool fSaveSelection)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetSaveSelection(fSaveSelection);
    }
}

void RichEdit::AddColorText(const std::string& str, const std::string& color)
{
    if (!IsRichText() || str.empty() || color.empty()) {
        ASSERT(FALSE);
        return;
    }
    UiColor dwColor = GetUiColor(color);

    CHARFORMAT2W cf;
    ZeroMemory(&cf, sizeof(cf));
    cf.cbSize = sizeof(CHARFORMAT2W);
    cf.dwMask = CFM_COLOR;
    cf.dwEffects = 0;
    cf.crTextColor = dwColor.ToCOLORREF((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode());

    ReplaceSel(str, FALSE);
    int len = GetTextLength();
    SetSel(len - (int)str.size(), len);
    SetSelectionCharFormat(cf);

    SetSelNone();
    GetDefaultCharFormat(cf);
    SetSelectionCharFormat(cf);
}

void RichEdit::AddLinkColorTextEx(const std::string& str, const std::string& color, const std::string& linkInfo, const std::string& strFontId)
{
    if (!IsRichText() || str.empty() || color.empty()) {
        ASSERT(FALSE);
        return;
    }

    //Note: the EM_SETTEXTEX text buffer is always parsed as UTF-16 and may contain non-ASCII characters (link text),
    //so RTF text must be built with wide characters and passed in; do not build an Ansi string and cast it to LPCTSTR,
    //otherwise non-Unicode builds produce garbled text (and Unicode builds treat the char buffer as UTF-16, which is undefined behavior)
    std::wstring link = StringConvert::TToWString(linkInfo);
    std::wstring text = StringConvert::TToWString(str);

    CHARFORMAT2W cf;
    GetCharFormat(strFontId, cf);
    std::wstring font_face = cf.szFaceName;
    UiColor dwTextColor = GetUiColor(color);
    static const wchar_t* font_format = L"{\\fonttbl{\\f0\\fnil\\fcharset%d %s;}}";
    static const wchar_t* color_format = L"{\\colortbl ;\\red%d\\green%d\\blue%d;}";
    static const wchar_t* link_format = L"{\\rtf1%s%s\\f0\\fs%d{\\field{\\*\\fldinst{HYPERLINK \"%s\"}}{\\fldrslt{\\cf1 %s}}}}";
    wchar_t sfont[255] = { 0 };
    _snwprintf_s(sfont, _countof(sfont), _TRUNCATE, font_format, cf.bCharSet, font_face.c_str());
    wchar_t scolor[255] = { 0 };
    _snwprintf_s(scolor, _countof(scolor), _TRUNCATE, color_format, dwTextColor.GetR(), dwTextColor.GetG(), dwTextColor.GetB());
    wchar_t slinke[1024] = { 0 };
    _snwprintf_s(slinke, _countof(slinke), _TRUNCATE, link_format, sfont, scolor, ((int)(cf.yHeight * 1.5)) / 2 * 2, link.c_str(), text.c_str());

    SETTEXTEX st = { 0 };
    st.codepage = 1200; //CP_UNICODE: the text buffer is a UTF-16 encoded Unicode string
    st.flags = ST_SELECTION | ST_KEEPUNDO;
    m_richCtrl.TxSendMessage(EM_SETTEXTEX, (WPARAM)&st, (LPARAM)slinke);
    return;
}

bool RichEdit::IsRichText() const
{
    TEXTMODE newTextMode = m_richCtrl.GetTextMode();
    return (newTextMode & TM_RICHTEXT) ? true : false;
}

void RichEdit::SetRichText(bool bRichText)
{
    if (IsRichText() == bRichText) {
        return;
    }
    uint32_t textMode = m_richCtrl.GetTextMode();
    if (bRichText) {
        textMode &= ~TM_PLAINTEXT;
        textMode |= TM_RICHTEXT;
    }
    else {
        textMode &= ~TM_RICHTEXT;
        textMode |= TM_PLAINTEXT;
    }

    //When switching text mode, the RichEdit text content must be empty
    std::string text = GetText();
    if (!text.empty()) {
        SetTextNoEvent("");
        m_richCtrl.EmptyUndoBuffer();
    }
    m_richCtrl.SetTextMode((TEXTMODE)textMode);

    if (!text.empty()) {
        SetTextNoEvent(text);
        SetSel(0, 0);
    }
#ifdef _DEBUG
    TEXTMODE newTextMode2 = m_richCtrl.GetTextMode();
    ASSERT((uint32_t)textMode & (uint32_t)newTextMode2);
#endif

    if (IsRichText() && std::fabs(GetRowSpacingMul() - 1.0f) > 0.0001f) {
        //Initialize line spacing
        DoSetRowSpacingMul(GetRowSpacingMul());
    }
}

bool RichEdit::GetAllowBeep() const
{
    if (m_pRichHost != nullptr) {
        return m_pRichHost->IsAllowBeep();
    }
    return false;
}

void RichEdit::SetAllowBeep(bool bAllowBeep)
{
    if (m_pRichHost != nullptr) {
        m_pRichHost->SetAllowBeep(bAllowBeep);
    }
}

int32_t RichEdit::SetSel(CHARRANGE& cr)
{
    return m_richCtrl.SetSel(cr);
}
void RichEdit::GetSel(CHARRANGE& cr) const
{
    m_richCtrl.GetSel(cr);
}

bool RichEdit::GetZoom(int& nNum, int& nDen) const
{
    return m_richCtrl.GetZoom(nNum, nDen);
}

bool RichEdit::SetZoom(int nNum, int nDen)
{
    return m_richCtrl.SetZoom(nNum, nDen);
}

bool RichEdit::SetZoomOff()
{
    return m_richCtrl.SetZoomOff();
}

void RichEdit::SetZoomPercent(uint32_t nZoomPercent)
{
    bool bZoomIn = nZoomPercent > GetZoomPercent();
    //Maximum zoom percentage
    const uint32_t MAX_ZOOM_PERCENT = 800;
    if (nZoomPercent > MAX_ZOOM_PERCENT) {
        nZoomPercent = MAX_ZOOM_PERCENT;
    }
    if ((nZoomPercent == 0) || (nZoomPercent == 100)) {
        m_richCtrl.SetZoomOff();
    }
    else {
        for (int32_t nNum = 1; nNum < 64; ++nNum) {
            for (int32_t nDen = 1; nDen < 64; ++nDen) {
                if ((nNum * 100 / nDen) == (int32_t)nZoomPercent) {
                    m_richCtrl.SetZoom(nNum, nDen);
                    return;
                }
            }
        }
        //When an exact match is impossible, estimate a value
        int32_t nDen = 63;
        int32_t nNum = (int32_t)(bZoomIn ? ui::CEILF(nZoomPercent * nDen / 100.0f) : (nZoomPercent * nDen / 100.0f));
        while (nNum > 63) {
            --nDen;            
            if (nDen < 1) {
                nDen = 1;
                nNum = (int32_t)(bZoomIn ? ui::CEILF(nZoomPercent * nDen / 100.0f) : (nZoomPercent * nDen / 100.0f));
                break;
            }
            else {
                nNum = (int32_t)(bZoomIn ? ui::CEILF(nZoomPercent * nDen / 100.0f) : (nZoomPercent * nDen / 100.0f));
            }
        }
        m_richCtrl.SetZoom(nNum, nDen);
    }
}

uint32_t RichEdit::GetZoomPercent() const
{
    uint32_t nZoomPercent = 100;
    int32_t nNum = 0;
    int32_t nDen = 0;
    GetZoom(nNum, nDen);
    if ((nNum > 0) && (nDen > 0)) {
        nZoomPercent = nNum * 100 / nDen;
    }
    return nZoomPercent;
}

WORD RichEdit::GetSelectionType() const
{
    return m_richCtrl.GetSelectionType();
}

int32_t RichEdit::FindRichText(DWORD dwFlags, FINDTEXTW& ft) const
{
    return (int32_t)m_richCtrl.FindTextW(dwFlags, ft);
}

int32_t RichEdit::FindRichText(DWORD dwFlags, FINDTEXTEXW& ft) const
{
    return (int32_t)m_richCtrl.FindTextW(dwFlags, ft);
}

bool RichEdit::GetAutoURLDetect() const
{
    return m_richCtrl.GetAutoURLDetect();
}

bool RichEdit::SetAutoURLDetect(bool bAutoDetect)
{
    if (bAutoDetect) {
        ASSERT(m_richCtrl.GetEventMask() & ENM_LINK);
    }
    return m_richCtrl.SetAutoURLDetect(bAutoDetect ? TRUE : FALSE);
}

DWORD RichEdit::GetEventMask() const
{
    return m_richCtrl.GetEventMask();
}

DWORD RichEdit::SetEventMask(DWORD dwEventMask)
{
    return m_richCtrl.SetEventMask(dwEventMask);
}

void RichEdit::ScrollCaret()
{
    m_richCtrl.ScrollCaret();
}

int32_t RichEdit::InsertText(int32_t nInsertAfterChar, const std::string& text, bool bCanUndo)
{
#ifdef DUI_UNICODE
    return m_richCtrl.InsertText(nInsertAfterChar, text.c_str(), bCanUndo);
#else
    return m_richCtrl.InsertText(nInsertAfterChar, StringConvert::TToWString(text).c_str(), bCanUndo);
#endif
}

int32_t RichEdit::AppendText(const std::string& text, bool bCanUndo, bool bScrollBottom)
{
    int32_t nRet = -1;
#ifdef DUI_UNICODE
    nRet = m_richCtrl.AppendText(text.c_str(), bCanUndo);
#else
    nRet = m_richCtrl.AppendText(StringConvert::TToWString(text).c_str(), bCanUndo);
#endif
    if (bScrollBottom) {
        int64_t nScrollRangeY = GetScrollRange().cy;
        if (nScrollRangeY > 0) {
            SetScrollPosY(nScrollRangeY);
        }
    }
    return nRet;
}

DWORD RichEdit::GetDefaultCharFormat(CHARFORMAT2W& cf) const
{
    return m_richCtrl.GetDefaultCharFormat(cf);
}

bool RichEdit::SetDefaultCharFormat(CHARFORMAT2W& cf)
{
    if (m_richCtrl.SetDefaultCharFormat(cf)) {
        if (cf.dwMask & CFM_COLOR) {
            //Synchronize text color
            UiColor textColor;
            textColor.SetFromCOLORREF(cf.crTextColor);
            m_sTextColor = ui::StringUtil::Printf("#%02X%02X%02X%02X", textColor.GetA(), textColor.GetR(), textColor.GetG(), textColor.GetB());
        }
        return true;
    }
    return false;
}

DWORD RichEdit::GetSelectionCharFormat(CHARFORMAT2W& cf) const
{
    return m_richCtrl.GetSelectionCharFormat(cf);
}

bool RichEdit::SetSelectionCharFormat(CHARFORMAT2W& cf)
{
    return m_richCtrl.SetSelectionCharFormat(cf);
}

bool RichEdit::SetWordCharFormat(CHARFORMAT2W& cf)
{
    return m_richCtrl.SetWordCharFormat(cf);
}

DWORD RichEdit::GetParaFormat(PARAFORMAT2& pf) const
{
    return m_richCtrl.GetParaFormat(pf);
}

bool RichEdit::SetParaFormat(PARAFORMAT2& pf)
{
    if (m_richCtrl.SetParaFormat(pf)) {
        return true;
    }
    return false;
}

long RichEdit::StreamIn(UINT nFormat, EDITSTREAM& es)
{
    return m_richCtrl.StreamIn(nFormat, es);
}

long RichEdit::StreamOut(UINT nFormat, EDITSTREAM& es)
{
    return m_richCtrl.StreamOut(nFormat, es);
}

BOOL RichEdit::CanPaste(UINT nFormat/* = 0*/)
{
    if (nFormat == 0) {
        if (IsPasteLimited()) {
            return false;
        }
    }
    return m_richCtrl.CanPaste(nFormat);
}

void RichEdit::PasteSpecial(UINT uClipFormat, DWORD dwAspect/* = 0*/, HMETAFILE hMF/* = 0*/)
{
    if (IsPasteLimited()) {
        return;
    }
    return m_richCtrl.PasteSpecial(uClipFormat, dwAspect, hMF);
}

#endif //DUI_RICHEDIT_SUPPORT_RICHTEXT

} // namespace ui

#endif //DUI_BUILD_FOR_WIN
