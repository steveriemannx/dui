#include "dui/Control/RichEdit2.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Core/WindowMessage.h"
#include "dui/Core/ScrollBar.h"
#include "dui/Core/DpiManager.h"
#include "dui/Core/ControlDropTarget.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/PerformanceUtil.h"
#include "dui/Utils/Clipboard.h"
#include "dui/Render/IRender.h"
#include "dui/Render/AutoClip.h"
#include "dui/Animation/AnimationManager.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Control/Menu.h"
#include "dui/Control/Button.h"
#include "dui/Box/VBox.h"
#include <chrono>

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    #include "dui/Control/RichEditDropTarget_Windows.h"
    #include "dui/Control/RichEditDragSource_Windows.h"
#elif defined (DUI_BUILD_FOR_WIN)
    #include "dui/Control/RichEditDragSource_Windows.h"
#endif

#ifdef DUI_BUILD_FOR_SDL
    #include "RichEditDropTarget_SDL.h"
    #include "dui/Core/MessageLoop_SDL.h"
    #include <SDL3/SDL.h>
#endif //DUI_BUILD_FOR_SDL

// Maximum zoom percentage
#define MAX_ZOOM_PERCENT 800

namespace {
    /** Gets the current timestamp (milliseconds), used to detect mouse triple-clicks
    */
    uint64_t GetCurrentTimeMilliSeconds()
    {
        return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    /** Multiplies a color by the control opacity so solid fills are affected by control opacity like text
    */
    ui::UiColor ApplyControlAlpha(const ui::UiColor& color, uint8_t nAlpha)
    {
        if ((nAlpha >= 255) || color.IsEmpty()) {
            return color;
        }
        return ui::UiColor((uint8_t)((uint32_t)color.GetA() * nAlpha / 255),
                           color.GetR(), color.GetG(), color.GetB());
    }
}

namespace ui {

RichEdit2::RichEdit2(Window* pWindow) :
    ScrollBox(pWindow, new Layout),
    m_bWantTab(false),
    m_bWantReturn(false),
    m_bWantCtrlReturn(false),
    m_bSelAllEver(false),
    m_bNoSelOnKillFocus(true),
    m_bSelAllOnFocus(false),
    m_bIsComposition(false),
    m_strCompositionText(),
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    #ifdef DUI_UNICODE
        m_chHighSurrogate(L'\0'),
    #else
        m_dwLastCharTime(0),
    #endif
#endif
    m_bReadOnly(false),
    m_bPasswordMode(false),
    m_bShowPassword(false),
    m_chPasswordChar(L'*'),
    m_bFlashPasswordChar(false),
    m_bInputPasswordChar(false),
    m_bPasswordTextCacheValid(false),
    m_passwordTextCache(),
    m_bNumberOnly(false),
    m_bWordWrap(false),
    m_nLimitText(0),
    m_bModified(false),
    m_bNoCaretReadonly(false),
    m_bIsCaretVisible(false),
    m_iCaretPosX(0),
    m_iCaretPosY(0),
    m_iCaretWidth(0),
    m_iCaretHeight(0),
    m_nRowHeight(0),
    m_sFontId(),
    m_sTextColor(),
    m_sDisabledTextColor(),
    m_sCurrentRowBkColor(("")),
    m_sInactiveCurrentRowBkColor(("")),
    m_sSelectionBkColor(("CornflowerBlue")),
    m_sInactiveSelectionBkColor(),
    m_sPromptColor(),
    m_sPromptText(),
    m_bAllowPrompt(false),
    m_nFocusBottomBorderSize(0),
    m_fRowSpacingMul(1.0f),
    m_fRowSpacingAdd(0.0f),
    m_bUseControlCursor(false),
    m_nZoomPercent(100),
    m_bEnableWheelZoom(false),
    m_bEnableDefaultContextMenu(false),
    m_bDisableTextChangeEvent(false),
    m_bReplaceNewline(false),
    m_maxNumber(INT64_MAX),
    m_minNumber(INT64_MIN),
    m_pSpinBox(nullptr),
    m_nSpinStep(1),
    m_pFocusedImage(nullptr),
    m_pClearButton(nullptr),
    m_bClearButtonEnabled(true),
    m_pShowPasswordButton(nullptr),
    m_bHideSelection(true),
    m_bActive(false),
    m_bFocusFromTab(false),
    m_bTextInputMode(false),
    m_pTextData(nullptr),
    m_nSelStartIndex(0),
    m_nSelEndCharIndex(0),
    m_nShiftStartIndex(-1),
    m_nCtrlStartIndex(-1),
    m_bSelForward(true),
    m_nSelXPos(-1),
    m_nCaretRowEndIndex(-1),
    m_nLastDoubleClickTime(0),
    m_ptLastDoubleClick(),
    m_bMouseDownInView(false),
    m_bMouseDown(false),
    m_bRMouseDown(false),
    m_bInMouseMove(false),
    m_pMouseSender(nullptr),
    m_pControlDropTarget(nullptr),
    m_bEnableDragOut(true),
    m_bDraggingOutMouseDown(false),
    m_bDraggingOut(false),
    m_nDropTextPos(-1)
{
    m_pTextData = new RichEditData(this);

    // Keyboard focus feedback for interactive controls: shows a focus frame by default (drawn only after keyboard interaction, not on mouse interaction)
    SetShowFocusedRect(true);

    // Interactive controls are included in the TAB focus cycle by default
    SetTabStop(true);
}

RichEdit2::~RichEdit2()
{
    if (m_pFocusedImage != nullptr) {
        delete m_pFocusedImage;
        m_pFocusedImage = nullptr;
    }
    m_pLimitChars.reset();
    if (m_pTextData != nullptr) {
        delete m_pTextData;
        m_pTextData = nullptr;
    }
    if (m_pControlDropTarget != nullptr) {
        delete m_pControlDropTarget;
        m_pControlDropTarget = nullptr;
    }
    std::string internalFontId = GetInternalFontId();
    if (GlobalManager::Instance().Font().HasFontId(internalFontId)) {
        GlobalManager::Instance().Font().RemoveFontId(internalFontId);
    }
}

std::string RichEdit2::GetType() const { return DUI_CTR_RICHEDIT2; }

void RichEdit2::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if ((strName == ("single_line")) || (strName == ("singleline"))) {
        SetMultiLine(!StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == ("multi_line")) || (strName == ("multiline"))) {
        SetMultiLine(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("readonly")) {
        SetReadOnly(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("password")) {
        SetPasswordMode(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("show_password")) {
        SetShowPassword(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("password_char")) {
        if (!strValue.empty()) {
            SetPasswordChar(strValue.front());
        }
    }
    else if (strName == ("flash_password_char")) {
        SetFlashPasswordChar(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == ("number_only")) || (strName == ("number"))) {
        SetNumberOnly(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("max_number")) {
        SetMaxNumber(StringUtil::StringToInt64(strValue));
    }
    else if (strName == ("min_number")) {
        SetMinNumber(StringUtil::StringToInt64(strValue));
    }
    else if (strName == ("number_format")) {
        SetNumberFormat64(strValue);
    }
    else if (strName == ("text_align")) {
        // Horizontal alignment
        if (strValue.find(("left")) != std::string::npos) {
            SetTextHAlignType(HorAlignType::kAlignLeft);
        }
        else if (strValue.find(("hcenter")) != std::string::npos) {
            SetTextHAlignType(HorAlignType::kAlignCenter);
        }
        else if (strValue.find(("right")) != std::string::npos) {
            SetTextHAlignType(HorAlignType::kAlignRight);
        }

        // Vertical alignment
        if (strValue.find(("top")) != std::string::npos) {
            SetTextVAlignType(VerAlignType::kAlignTop);
        }
        else if (strValue.find(("vcenter")) != std::string::npos) {
            SetTextVAlignType(VerAlignType::kAlignCenter);
        }
        else if (strValue.find(("bottom")) != std::string::npos) {
            SetTextVAlignType(VerAlignType::kAlignBottom);
        }
    }
    else if ((strName == ("text_padding")) || (strName == ("textpadding"))) {
        UiPadding rcTextPadding;
        AttributeUtil::ParsePaddingValue(strValue.c_str(), rcTextPadding);
        SetTextPadding(rcTextPadding, true);
    }
    else if ((strName == ("text_color")) || (strName == ("normal_text_color")) || (strName == ("normaltextcolor"))) {
        SetTextColor(strValue);
    }
    else if ((strName == ("disabled_text_color")) || (strName == ("disabledtextcolor"))) {
        SetDisabledTextColor(strValue);
    }
    else if ((strName == ("caret_color")) || (strName == ("caretcolor"))) {
        // Sets the cursor color
        SetCaretColor(strValue);
    }
    else if ((strName == ("prompt_mode")) || (strName == ("promptmode"))) {
        // Prompt mode
        SetPromptMode(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == ("prompt_color")) || (strName == ("promptcolor"))) {
        // Prompt text color
        SetPromptTextColor(strValue);
    }
    else if ((strName == ("prompt_text")) || (strName == ("prompttext"))) {
        // Prompt text
        SetPromptText(strValue);
    }
    else if ((strName == ("prompt_text_id")) || (strName == ("prompt_textid")) || (strName == ("prompttextid"))) {
        // Prompt text ID
        SetPromptTextId(strValue);
    }
    else if ((strName == ("focused_image")) || (strName == ("focusedimage"))) {
        SetFocusedImage(strValue);
    }
    else if (strName == ("font")) {
        SetFontId(strValue);
    }
    else if (strName == ("text")) {
        if (IsReplaceNewline()) {
            // Replaces the two characters backslash+n with a newline
            StringUtil::ReplaceAll(("\\n"), ("\n"), strValue);
        }
        SetText(strValue);
    }
    else if ((strName == ("text_id")) || (strName == ("textid"))) {
        std::string strText = GlobalManager::Instance().Lang().GetStringByID(strValue);
        if (IsReplaceNewline()) {
            // Replaces the two characters backslash+n with a newline
            StringUtil::ReplaceAll(("\\n"), ("\n"), strText);
        }
        SetText(strText);
    }
    else if ((strName == ("want_tab")) || (strName == ("wanttab"))) {
        SetWantTab(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == ("want_return")) || (strName == ("want_return_msg")) || (strName == ("wantreturnmsg"))) {
        SetWantReturn(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == ("want_ctrl_return")) || (strName == ("return_msg_want_ctrl")) || (strName == ("returnmsgwantctrl"))) {
        SetWantCtrlReturn(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == ("limit_text")) || (strName == ("max_char")) || (strName == ("maxchar"))) {
        // Limit the maximum number of characters
        SetLimitText(StringUtil::StringToInt32(strValue));
    }
    else if (strName == ("limit_chars")) {
        // Limit which characters are allowed for input
        SetLimitChars(strValue);
    }
    else if (strName == ("word_wrap")) {
        // Whether to wrap text automatically
        SetWordWrap(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("no_caret_readonly")) {
        // Read-only mode: do not show the cursor
        SetNoCaretReadonly();
    }
    else if (strName == ("default_context_menu")) {
        // Whether to use the default context menu
        SetEnableDefaultContextMenu(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("spin_class")) {
        SetSpinClass(strValue);
    }
    else if (strName == ("clear_btn_class")) {
        SetClearBtnClass(strValue);
    }
    else if (strName == ("show_password_btn_class")) {
        SetShowPasswordBtnClass(strValue);
    }
    else if (strName == ("wheel_zoom")) {
        // Whether Ctrl + mouse wheel is allowed to adjust the zoom ratio
        SetEnableWheelZoom(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("hide_selection")) {
        // Whether to hide selection content when the control is inactive
        SetHideSelection(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == ("focused_bottom_border_size")) || (strName == ("focus_bottom_border_size"))) {
        // Bottom border size in the focused state
        SetFocusedBottomBorderSize(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == ("focused_bottom_border_color")) || (strName == ("focus_bottom_border_color"))) {
        // Bottom border color in the focused state
        SetFocusedBottomBorderColor(strValue);
    }
    else if (strName == ("zoom")) {
        // Zoom ratio: two formats are supported, e.g. "2,1" means 200%, and "200%" also means 200%.
        // The "2,1" format sets the zoom ratio (compatible with Microsoft RichEdit control format): wParam is the zoom numerator, lParam is the zoom denominator;
        //                         "wParam,lParam" displays the zoom as numerator/denominator, valid range: 1/64 < (wParam / lParam) < 64.
        //                         Examples: "0,0" disables zooming, "2,1" zooms to 200%, "1,2" shrinks to 50%
        float fZoomRatio = 1.0f;
        if (strValue.find(L',') != std::string::npos) {
            UiSize zoomValue;
            AttributeUtil::ParseSizeValue(strValue.c_str(), zoomValue);
            if ((zoomValue.cx > 0) && (zoomValue.cx <= 64) &&
                (zoomValue.cy > 0) && (zoomValue.cy <= 64)) {
                fZoomRatio = (float)zoomValue.cx / (float)zoomValue.cy;
            }
        }
        else if (strValue.find(L'%') != std::string::npos) {
            std::string zoomValue = strValue.substr(0, strValue.find(L'%'));
            int32_t nZoomValue = StringUtil::StringToInt32(zoomValue.c_str());
            ASSERT(nZoomValue > 0);
            if (nZoomValue > 0) {
                fZoomRatio = (float)nZoomValue / 100.0f;
            }
        }
        else {
            ASSERT(0);
        }
        uint32_t nZoomPercent = (uint32_t)(fZoomRatio * 100.0f);
        SetZoomPercent(nZoomPercent);
    }

    // These attributes are not supported
    else if ((strName == ("auto_vscroll")) || (strName == ("autovscroll"))) {
        // When the user presses ENTER on the last line, automatically scroll the text up by one page.
    }
    else if ((strName == ("auto_hscroll")) || (strName == ("autohscroll"))) {
        // When the user types a character at the end of a line, automatically scroll the text right by 10 characters.
        // When the user presses Enter, the control scrolls all text back to position zero.
    }
    else if ((strName == ("rich_text")) || (strName == ("rich"))) {
        // Whether it is a rich-text attribute
    }
    else if (strName == ("auto_detect_url")) {
        // Whether to automatically detect URLs and display them as hyperlinks
    }
    else if (strName == ("allow_beep")) {
        // Whether to allow playing a Beep sound
    }
    else if (strName == ("save_selection")) {
        // If TRUE, the selection boundaries should be saved when the control is inactive.
        // If FALSE, the selection boundaries may be reset to start = 0, length = 0 when the control becomes active again.
    }
    else if ((strName == ("select_all_on_focused")) || (strName == ("select_all_on_focus"))) {
        // Whether to select all text when the control receives focus
        SetSelAllOnFocus(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("selection_bkcolor")) {
        // Background color of selected text (focused state); if empty, it is not displayed
        SetSelectionBkColor(strValue);
    }
    else if (strName == ("inactive_selection_bkcolor")) {
        // Background color of selected text (unfocused state); if empty, it is not displayed
        SetInactiveSelectionBkColor(strValue);
    }
    else if (strName == ("current_row_bkcolor")) {
        // Background color of the current line (focused state); if empty, the current-line background is not displayed in focused state
        SetCurrentRowBkColor(strValue);
    }
    else if (strName == ("inactive_current_row_bkcolor")) {
        // Background color of the current line (unfocused state); if empty, the current-line background is not displayed in unfocused state
        SetInactiveCurrentRowBkColor(strValue);
    }
    else if (strName == ("row_spacing_mul")) {
        SetRowSpacingMul(StringUtil::StringToFloat(strValue.c_str(), nullptr));
    }
    else if (strName == ("row_spacing_add")) {
        SetRowSpacingAdd(StringUtil::StringToFloat(strValue.c_str(), nullptr));
    }
    else if (strName == ("enable_drag_out")) {
        // Whether drag-out (as a drag source) is allowed
        SetEnableDragOut(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("replace_newline")) {
        // Sets whether to replace line breaks (replaces the string "\\n" with the newline character "\n"
        SetReplaceNewline(StringUtil::IsValueTrue(strValue));
    }
    else {
        ScrollBox::SetAttribute(strName, strValue);
    }
}

void RichEdit2::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    // Sets the font and font color
    std::string fontId = GetCurrentFontId();
    if (fontId.empty()) {
        fontId = GlobalManager::Instance().Font().GetDefaultFontId();
        SetFontId(fontId);
    }

    ScrollBar* pHScrollBar = GetHScrollBar();
    if (pHScrollBar != nullptr) {
        pHScrollBar->SetScrollRange(0);
    }
    ScrollBar* pVScrollBar = GetVScrollBar();
    if (pVScrollBar != nullptr) {
        pVScrollBar->SetScrollRange(0);
    }

    // In single-line mode, normalize text set during initialization:
    // XML attributes may be set in any order; text may be set before single_line/multi_line,
    // so it cannot be normalized immediately in SetText; it must wait until all attributes are set and then be handled uniformly
    if (!IsMultiLine()) {
        std::wstring text = m_pTextData->GetText();
        std::wstring newText = text;
        NormalizeSingleLineText(newText);
        if (newText != text) {
            // Only the text data needs to be updated here; cursor position and scroll range are recalculated during later layout
            m_pTextData->SetText(newText);
            ClearCacheAndRedraw();
        }
    }
}

void RichEdit2::OnSetVisible(bool bChanged)
{
    BaseClass::OnSetVisible(bChanged);
    if (!IsVisible()) {
        // When the control is hidden, return drawing cache and drawing data; rebuild on demand when shown again
        ReleaseDrawData();
    }
}

void RichEdit2::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    UiPadding rcTextPadding = GetTextPadding();
    rcTextPadding = Dpi().GetScalePadding(rcTextPadding, nOldDpiScale);
    SetTextPadding(rcTextPadding, false);

    // Update the font size
    SetFontIdInternal(GetCurrentFontId());

    // Clear the drawing cache and redraw
    ClearCacheAndRedraw();

    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

bool RichEdit2::IsWantTab() const
{
    return m_bWantTab;
}

void RichEdit2::SetWantTab(bool bWantTab)
{
    m_bWantTab = bWantTab;
}

bool RichEdit2::CanPlaceCaptionBar() const
{
    return true;
}

bool RichEdit2::IsWantReturn() const
{
    return m_bWantReturn;
}

void RichEdit2::SetWantReturn(bool bWantReturn)
{
    m_bWantReturn = bWantReturn;
}

bool RichEdit2::IsWantCtrlReturn() const
{
    return m_bWantCtrlReturn;
}

void RichEdit2::SetWantCtrlReturn(bool bWantCtrlReturn)
{
    m_bWantCtrlReturn = bWantCtrlReturn;
}

bool RichEdit2::IsReadOnly() const
{
    return m_bReadOnly;
}

void RichEdit2::SetReadOnly(bool bReadOnly)
{
    if (m_bReadOnly != bReadOnly) {
        m_bReadOnly = bReadOnly;
        Redraw();
    }
}

bool RichEdit2::RemoveInvalidPasswordChar(std::string& text)
{
    bool bRet = false;
    if (!text.empty()) {
        std::string oldText = text;
        StringUtil::ReplaceAll("\r", "", text);
        StringUtil::ReplaceAll("\n", "", text);
        StringUtil::ReplaceAll("\t", "", text);
        if (oldText != text) {
            bRet = true;
        }
    }
    return bRet;
}

bool RichEdit2::RemoveInvalidPasswordChar(std::wstring& text)
{
    bool bRet = false;
    if (!text.empty()) {
        std::wstring oldText = text;
        StringUtil::ReplaceAll(L"\r", L"", text);
        StringUtil::ReplaceAll(L"\n", L"", text);
        StringUtil::ReplaceAll(L"\t", L"", text);
        if (oldText != text) {
            bRet = true;
        }
    }
    return bRet;
}

void RichEdit2::ReplacePasswordChar(std::wstring& text) const
{
    const size_t nTextLen = text.size();
    if (!IsShowPassword() && (nTextLen > 0)) {
        std::wstring oldText = text;
        text.clear();
        text.resize(nTextLen, m_chPasswordChar);
        if (IsFlashPasswordChar() && m_bInputPasswordChar) {
            // Last character: flash
            text[nTextLen - 1] = oldText[nTextLen - 1];
        }
    }
}

int32_t RichEdit2::GetTextLimitLength() const
{
    return GetLimitText();
}

void RichEdit2::OnTextLimitExceeded()
{
    // Text exceeds the limit_text limit and this modification is discarded: fire the text-limit event so upper layers can show a prompt
    if (!m_bDisableTextChangeEvent) {
        SendEvent(kEventTextLimit);
    }
}

bool RichEdit2::IsTextReadOnlyMode() const
{
    return IsReadOnly();
}

bool RichEdit2::IsTextDisabledMode() const
{
    return !IsEnabled();
}

void RichEdit2::StopFlashPasswordChar()
{
    if (m_bInputPasswordChar) {
        m_bInputPasswordChar = false;
        InvalidatePasswordTextCache();
        Invalidate();
    }
}

const std::wstring& RichEdit2::GetPasswordTextForDraw()
{
    if (!m_bPasswordTextCacheValid) {
        m_passwordTextCache = m_pTextData->GetText();
        ReplacePasswordChar(m_passwordTextCache);
        m_bPasswordTextCacheValid = true;
    }
    return m_passwordTextCache;
}

void RichEdit2::InvalidatePasswordTextCache()
{
    m_bPasswordTextCacheValid = false;
}

bool RichEdit2::IsPasswordMode() const
{
    return m_bPasswordMode;
}

void RichEdit2::SetPasswordMode(bool bPasswordMode)
{
    if (m_bPasswordMode != bPasswordMode) {
        m_bPasswordMode = bPasswordMode;
        InvalidatePasswordTextCache();
        bool bUpdated = false;
        if (bPasswordMode) {
            // In password mode, remove carriage returns, line feeds, and TAB keys from the text
            std::string text = GetText();
            if (RemoveInvalidPasswordChar(text)) {
                SetText(text);
                bUpdated = true;
            }
        }
        if (!bUpdated) {
            m_pTextData->SetCacheDirty(true);
            Redraw();
        }
    }
}

void RichEdit2::SetShowPassword(bool bShow)
{
    if (m_bShowPassword != bShow) {
        m_bShowPassword = bShow;
        InvalidatePasswordTextCache();
        m_pTextData->SetCacheDirty(true);
        Redraw();
    }
}

bool RichEdit2::IsShowPassword() const
{
    return m_bShowPassword;
}

void RichEdit2::SetPasswordChar(std::wstring::value_type ch)
{
    if (m_chPasswordChar != ch) {
        m_chPasswordChar = ch;
        InvalidatePasswordTextCache();
        if (IsPasswordMode()) {
            m_pTextData->SetCacheDirty(true);
            Redraw();
        }
    }
}

std::wstring::value_type RichEdit2::GetPasswordChar() const
{
    return m_chPasswordChar;
}

void RichEdit2::SetFlashPasswordChar(bool bFlash)
{
    if (m_bFlashPasswordChar != bFlash) {
        m_bFlashPasswordChar = bFlash;
        InvalidatePasswordTextCache();
    }
}

bool RichEdit2::IsFlashPasswordChar() const
{
    return m_bFlashPasswordChar;
}

bool RichEdit2::IsNumberOnly() const
{
    return m_bNumberOnly;
}

void RichEdit2::SetNumberOnly(bool bNumberOnly)
{
    // Only affects input, not other methods (such as SetText)
    m_bNumberOnly = bNumberOnly;
}

void RichEdit2::SetMaxNumber(int64_t maxNumber)
{
    m_maxNumber = maxNumber;
}

int64_t RichEdit2::GetMaxNumber() const
{
    return m_maxNumber;
}

void RichEdit2::SetMinNumber(int64_t minNumber)
{
    m_minNumber = minNumber;
}

int64_t RichEdit2::GetMinNumber() const
{
    return m_minNumber;
}

void RichEdit2::SetNumberFormat64(const std::string& numberFormat)
{
    std::string format = numberFormat;
#if defined (DUI_BUILD_FOR_WIN)
    StringUtil::ReplaceAll(("lld"), ("I64d"), format);
#else
    StringUtil::ReplaceAll(("I64d"), ("lld"), format);
#endif
    m_numberFormat = format;
}

std::string RichEdit2::GetNumberFormat64() const
{
    return m_numberFormat.c_str();
}

bool RichEdit2::IsWordWrap() const
{
    return m_bWordWrap;
}

void RichEdit2::SetWordWrap(bool bWordWrap)
{
    if (m_bWordWrap != bWordWrap) {
        m_bWordWrap = bWordWrap;
        // Clear the drawing cache and redraw
        ClearCacheAndRedraw();
    }
}

bool RichEdit2::IsMultiLine() const
{
    return !m_pTextData->IsSingleLineMode();
}

void RichEdit2::SetMultiLine(bool bMultiLine)
{
    bool bSingleLineMode = !bMultiLine;
    if (m_pTextData->IsSingleLineMode() != bSingleLineMode) {
        m_pTextData->SetSingleLineMode(bSingleLineMode);
        if (bSingleLineMode) {
            // When switching to single-line mode, normalize line breaks in existing text to spaces
            // (During XML attribute parsing, text may be set before single_line)
            std::wstring text = m_pTextData->GetText();
            std::wstring newText = text;
            NormalizeSingleLineText(newText);
            if (newText != text) {
                m_pTextData->SetText(newText);
            }
        }
        // Clear the drawing cache and redraw
        ClearCacheAndRedraw();
    }
}

void RichEdit2::SetFontId(const std::string& strFontId)
{
    if (m_sFontId != strFontId) {
        m_sFontId = strFontId;
        // If external font information is set (via SetFontInfo), remove it
        std::string internalFontId = GetInternalFontId();
        if (GlobalManager::Instance().Font().HasFontId(internalFontId)) {
            GlobalManager::Instance().Font().RemoveFontId(internalFontId);
        }
        OnFontChanged(strFontId);
    }
}

std::string RichEdit2::GetFontId() const
{
    return m_sFontId.c_str();
}

std::string RichEdit2::GetInternalFontId() const
{
    return StringUtil::Printf(("RichEdit_SDL(0x%p)"), this);
}

std::string RichEdit2::GetCurrentFontId() const
{
    std::string fontId = GetInternalFontId();
    if (!GlobalManager::Instance().Font().HasFontId(fontId)) {
        fontId = GetFontId();
    }
    return fontId;
}

void RichEdit2::SetFontIdInternal(const std::string& fontId)
{
    // Create the caret
    IFont* pFont = GetIFontInternal(fontId);
    ASSERT(pFont != nullptr);
    if (pFont == nullptr) {
        return;
    }
    IRender* pRender = nullptr;
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        pRender = pWindow->GetRender();
    }
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }

    // Set the caret height according to the font height
    MeasureStringParam measureParam;
    measureParam.pFont = pFont;
    UiRect fontRect = pRender->MeasureString(("T"), measureParam);
    m_nRowHeight = fontRect.Height();
    ASSERT(m_nRowHeight > 0);
    int32_t nCaretHeight = fontRect.Height();
    int32_t nCaretWidth = Dpi().GetScaleInt(1);
    CreateCaret(nCaretWidth, nCaretHeight);

    // Set the base unit for scrolling one line with the scroll bar
    SetVerScrollUnitPixels(m_nRowHeight, false);

    m_nSelXPos = -1;
}

IFont* RichEdit2::GetIFontInternal(const std::string& fontId) const
{
    ASSERT(!fontId.empty());
    const DpiManager& dpi = Dpi();
    uint32_t nZoomPercent = GetZoomPercent();
    ASSERT(nZoomPercent != 0);
    dpi.ScaleInt(nZoomPercent);
    IFont* pFont = GlobalManager::Instance().Font().GetIFont(fontId, nZoomPercent);
    ASSERT(pFont != nullptr);
    return pFont;
}

UiFont RichEdit2::GetFontInfo() const
{
    UiFont uiFont;
    IFont* pFont = GlobalManager::Instance().Font().GetIFont(GetCurrentFontId(), Dpi());
    if (pFont != nullptr) {
        uiFont.m_fontName = pFont->FontName();
        uiFont.m_fontSize = pFont->FontSize();
        uiFont.m_bBold = pFont->IsBold();
        uiFont.m_bUnderline = pFont->IsUnderline();
        uiFont.m_bItalic = pFont->IsItalic();
        uiFont.m_bStrikeOut = pFont->IsStrikeOut();
    }
    return uiFont;
}

bool RichEdit2::SetFontInfo(const UiFont& fontInfo)
{
    ASSERT(fontInfo.m_fontSize > 0);
    if (fontInfo.m_fontSize <= 0) {
        return false;
    }
    ASSERT(!fontInfo.m_fontName.empty());
    if (fontInfo.m_fontName.empty()) {
        return false;
    }
    // Remove old font information
    std::string internalFontId = GetInternalFontId();
    if (GlobalManager::Instance().Font().HasFontId(internalFontId)) {
        GlobalManager::Instance().Font().RemoveFontId(internalFontId);
    }
    // Add font information (without DPI scaling)
    UiFont orgFontInfo = fontInfo;
    const DpiManager& dpi = Dpi();
    if (dpi.GetDisplayScaleFactor() > 0) {
        dpi.UnscaleInt(orgFontInfo.m_fontSize);
        if (dpi.GetScaleInt(orgFontInfo.m_fontSize) != fontInfo.m_fontSize) {
            // Compute the original font size
            int32_t nFontSizeMax = fontInfo.m_fontSize;
            if (dpi.GetDisplayScaleFactor() < 100) {
                nFontSizeMax = dpi.GetUnscaleInt(fontInfo.m_fontSize) + 1;
            }
            for (int32_t nFontSize = 1; nFontSize <= nFontSizeMax; ++nFontSize) {
                int32_t nScaledFontSize = dpi.GetScaleInt(nFontSize);
                if (nScaledFontSize == fontInfo.m_fontSize) {
                    orgFontInfo.m_fontSize = nFontSize;
                    break;
                }
            }
        }
    }
    GlobalManager::Instance().Font().AddFont(internalFontId, orgFontInfo, false);

    OnFontChanged(internalFontId);
    return true;
}

void RichEdit2::OnFontChanged(const std::string& fontId)
{
    SetFontIdInternal(fontId);
    // Clear the drawing cache and redraw
    ClearCacheAndRedraw();
}

void RichEdit2::OnZoomPercentChanged(uint32_t nOldZoomPercent, uint32_t nNewZoomPercent)
{
    // Remove the old font cache to free memory
    if (nOldZoomPercent != 100) {
        uint32_t nZoomPercent = Dpi().GetScaleInt(nOldZoomPercent);
        std::string internalFontId = GetInternalFontId();
        if (GlobalManager::Instance().Font().HasFontId(internalFontId)) {
            GlobalManager::Instance().Font().RemoveIFont(internalFontId, nZoomPercent);
        }
        std::string fontId = GetFontId();
        if (GlobalManager::Instance().Font().HasFontId(fontId)) {
            GlobalManager::Instance().Font().RemoveIFont(fontId, nZoomPercent);
        }
    }

    SetFontIdInternal(GetCurrentFontId());

    // Clear the drawing cache and redraw
    ClearCacheAndRedraw();

    // Raise the kEventZoom event
    SendEvent(kEventZoom, (WPARAM)nNewZoomPercent, 0);
}

void RichEdit2::SetTextColor(const std::string& dwTextColor)
{
    if (m_sTextColor != dwTextColor) {
        m_sTextColor = dwTextColor;
        if (IsEnabled()) {
            Redraw();
        }
    }
}

std::string RichEdit2::GetTextColor() const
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

void RichEdit2::SetDisabledTextColor(const std::string& dwTextColor)
{
    if (m_sDisabledTextColor != dwTextColor) {
        m_sDisabledTextColor = dwTextColor;
        if (!IsEnabled()) {
            Redraw();
        }
    }
}

std::string RichEdit2::GetDisabledTextColor() const
{
    if (!m_sDisabledTextColor.empty()) {
        return m_sDisabledTextColor.c_str();
    }
    else if (!m_sTextColor.empty()) {
        return m_sTextColor.c_str();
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

void RichEdit2::SetSelectionBkColor(const std::string& selectionBkColor)
{
    if (m_sSelectionBkColor != selectionBkColor) {
        m_sSelectionBkColor = selectionBkColor;
        Invalidate();
    }
}

std::string RichEdit2::GetSelectionBkColor() const
{
    return m_sSelectionBkColor.c_str();
}

void RichEdit2::SetInactiveSelectionBkColor(const std::string& selectionBkColor)
{
    if (m_sInactiveSelectionBkColor != selectionBkColor) {
        m_sInactiveSelectionBkColor = selectionBkColor;
        Invalidate();
    }
}

std::string RichEdit2::GetInactiveSelectionBkColor() const
{
    return m_sInactiveSelectionBkColor.c_str();
}

void RichEdit2::SetCurrentRowBkColor(const std::string& currentRowBkColor)
{
    m_sCurrentRowBkColor = currentRowBkColor;
}

std::string RichEdit2::GetCurrentRowBkColor() const
{
    return m_sCurrentRowBkColor.c_str();
}

void RichEdit2::SetInactiveCurrentRowBkColor(const std::string& currentRowBkColor)
{
    m_sInactiveCurrentRowBkColor = currentRowBkColor;
}

std::string RichEdit2::GetInactiveCurrentRowBkColor() const
{
    return m_sInactiveCurrentRowBkColor.c_str();
}

float RichEdit2::GetRowSpacingMul() const
{
    return m_fRowSpacingMul;
}

void RichEdit2::SetRowSpacingMul(float fRowSpacingMul)
{
    if (m_fRowSpacingMul != fRowSpacingMul) {
        m_fRowSpacingMul = fRowSpacingMul;
        if (m_fRowSpacingMul <= 0.01f) {
            m_fRowSpacingMul = 1.0f;
        }
        // Clear the drawing cache and redraw
        ClearCacheAndRedraw();
    }
}

float RichEdit2::GetRowSpacingAdd() const
{
    return m_fRowSpacingAdd;
}

void RichEdit2::SetRowSpacingAdd(float fRowSpacingAdd)
{
    if (m_fRowSpacingAdd != fRowSpacingAdd) {
        m_fRowSpacingAdd = fRowSpacingAdd;
        if (m_fRowSpacingAdd <= 0.0001f) {
            m_fRowSpacingAdd = 0.0f;
        }
        // Clear the drawing cache and redraw
        ClearCacheAndRedraw();
    }
}

int32_t RichEdit2::GetLimitText() const
{
    return m_nLimitText;
}

void RichEdit2::SetLimitText(int32_t iChars)
{
    if (iChars < 0) {
        iChars = 0;
    }
    m_nLimitText = iChars;
    if (m_nLimitText > 0) {
        // Has a limit
        int32_t nTextLen = GetTextLength();
        if (nTextLen > m_nLimitText) {
            // Truncate the current text
            std::wstring text = m_pTextData->GetText();
            m_pTextData->TruncateLimitText(text, m_nLimitText);
            SetText(text);
        }
    }
}

std::string RichEdit2::GetLimitChars() const
{
    if (m_pLimitChars != nullptr) {
        return StringConvert::WStringToT(m_pLimitChars.get());
    }
    else {
        return std::string();
    }
}

void RichEdit2::SetLimitChars(const std::string& limitChars)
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

int32_t RichEdit2::GetTextLength() const
{
    return (int32_t)m_pTextData->GetTextLength();
}

int32_t RichEdit2::InsertText(int32_t nInsertAfterChar, const std::string& text, bool bCanUndo)
{
    SetSel(nInsertAfterChar, nInsertAfterChar);
    ReplaceSel(text, bCanUndo);
    // Return the text position after insertion
    return nInsertAfterChar + (int32_t)StringConvert::TToWString(text).size();
}

int32_t RichEdit2::AppendText(const std::string& text, bool bCanUndo, bool bScrollBottom)
{
    SetSel(-1, -1);
    ReplaceSel(text, bCanUndo);
    if (bScrollBottom) {
        int64_t nScrollRangeY = GetScrollRange().cy;
        if (nScrollRangeY > 0) {
            SetScrollPosY(nScrollRangeY);
        }
    }
    // Return the text position after appending
    return GetTextLength();
}

bool RichEdit2::IsEmpty() const
{
    return m_pTextData->IsEmpty();
}

std::string RichEdit2::GetText() const
{

#ifdef DUI_UNICODE
    return m_pTextData->GetText();
#else
    return StringConvert::WStringToUTF8(m_pTextData->GetText());
#endif
}

std::string RichEdit2::GetTextA() const
{
    return StringConvert::WStringToUTF8(m_pTextData->GetText());
}

std::wstring RichEdit2::GetTextW() const
{
    return m_pTextData->GetText();
}

void RichEdit2::SetText(const std::wstring& strText)
{
    // Current memory usage: a 2MB UTF-16 text uses about 23MB in Debug and about 12MB in Release.
    // In single-line mode, line breaks must be normalized to spaces to avoid "swallowed characters" when stored line breaks are displayed
    // Note: do not normalize during XML parsing (text may be set before multi_line/single_line),
    //      to avoid losing line breaks when a multi-line control sets text before multi_line; normalize uniformly after initialization completes
    // Note: only copy the text when normalization is needed (single-line mode, password mode);
    //      in multi-line mode pass the original text directly to avoid a temporary copy of large text
    bool bChanged = false;
    if (IsPasswordMode()) {
        // Password mode
        std::wstring passwordText = strText;
        if (IsInited()) {
            NormalizeSingleLineText(passwordText);
        }
        RemoveInvalidPasswordChar(passwordText);
        bChanged = m_pTextData->SetText(passwordText);
    }
    else if (IsInited() && !IsMultiLine()) {
        // Single-line mode: normalize line breaks to spaces
        std::wstring text = strText;
        NormalizeSingleLineText(text);
        bChanged = m_pTextData->SetText(text);
    }
    else {
        // Multi-line mode: no normalization needed; set the text directly
        bChanged = m_pTextData->SetText(strText);
    }
    if (strText.empty()) {
        ReleaseDrawData();
    }
    if (bChanged && IsInited()) {
        // Recalculate the character area
        Redraw();

        // When text changes, move the selection anchor to the end of the text
        int32_t nTextLen = (int32_t)m_pTextData->GetTextLength();
        InternalSetSel(nTextLen, nTextLen);

        UpdateScrollRange();
        OnTextChanged();
    }
}

void RichEdit2::SetText(const std::string& strText)
{
    std::wstring text = StringConvert::UTF8ToWString(strText);
    SetText(text);
}

void RichEdit2::SetTextNoEvent(const std::string& strText)
{
    bool bOldValue = m_bDisableTextChangeEvent;
    m_bDisableTextChangeEvent = true;
    SetText(strText);
    m_bDisableTextChangeEvent = bOldValue;
}

void RichEdit2::SetTextId(const std::string& strTextId)
{
    std::string strText = GlobalManager::Instance().Lang().GetStringByID(strTextId);
    SetText(strText);
}

bool RichEdit2::GetModify() const
{
    return m_bModified;
}

void RichEdit2::SetModify(bool bModified)
{
    m_bModified = bModified;
}

void RichEdit2::GetSel(int32_t& nStartChar, int32_t& nEndChar) const
{
    const int32_t nTextLen = GetTextLength();
    nStartChar = m_nSelStartIndex;
    nEndChar = m_nSelEndCharIndex;

    ASSERT((nStartChar <= nTextLen) && (nStartChar >= 0));
    ASSERT((nEndChar <= nTextLen) && (nEndChar >= 0));
    if ((nStartChar < 0) || (nStartChar > nTextLen) || (nEndChar < 0) || (nEndChar > nTextLen)) {
        nStartChar = nTextLen;
        nEndChar = nTextLen;
    }
}

int32_t RichEdit2::SetSel(int32_t nStartChar, int32_t nEndChar)
{
    m_nSelXPos = -1;
    int32_t nSelStartChar = InternalSetSel(nStartChar, nEndChar);
    // Ensure the character at the end of the selection is visible
    EnsureCharVisible(nEndChar);
    return nSelStartChar;
}

int32_t RichEdit2::InternalSetSel(int32_t nStartChar, int32_t nEndChar)
{
    // Restore the caret display position to the default method (the caller reconfigures as needed)
    m_nCaretRowEndIndex = -1;

    if (nStartChar < 0) {
        nStartChar = -1;
    }
    if (nEndChar < 0) {
        nEndChar = -1;
    }

    const int32_t nTextLen = GetTextLength();
    if (nTextLen <= 0) {
        // No selected text
        nStartChar = 0;
        nEndChar = 0;
    }
    else if ((nStartChar == -1) && (nEndChar == 0)) {
        // No selected text; get the original caret position
        nStartChar = m_nSelEndCharIndex;
        nEndChar = m_nSelEndCharIndex;
        if (nStartChar >= nTextLen) {
            nStartChar = nTextLen;
            nEndChar = nTextLen;
        }
    }
    else {
        if (nStartChar < 0) {
            nStartChar = nTextLen;
        }
        if (nEndChar < 0) {
            nEndChar = nTextLen;
        }
        if (nStartChar > nEndChar) {
            std::swap(nStartChar, nEndChar);
        }
        ASSERT(nEndChar >= nStartChar);
        if (nStartChar >= nTextLen) {
            nStartChar = nTextLen;
        }
        if (nEndChar >= nTextLen) {
            nEndChar = nTextLen;
        }
        if (nStartChar == nEndChar) {
            // No selected text
        }
        else if (nStartChar >= nTextLen) {
            // No selected text
            nStartChar = nTextLen;
            nEndChar = nTextLen;
        }
        else {
            // Selected text exists; select the text range and hide the caret
            ASSERT(nEndChar > nStartChar);
        }
    }

    ASSERT((nStartChar <= nTextLen) && (nStartChar >= 0));
    ASSERT((nEndChar <= nTextLen) && (nEndChar >= 0));

    bool bChanged = (m_nSelStartIndex != nStartChar) || (m_nSelEndCharIndex != nEndChar);
    m_nSelStartIndex = nStartChar;
    m_nSelEndCharIndex = nEndChar;

    // Adjust the caret position based on the selected text and control caret visibility
    SetCaretPos(nEndChar);

    if (bChanged) {
        // Redraw (do not call Redraw(), to avoid clearing the drawing cache)
        Invalidate();

        // Fire the text selection change event
        SendEvent(kEventSelChanged);
    }
    return nStartChar;
}

void RichEdit2::EnsureCharVisible(int32_t nCharIndex)
{
    UiRect rcDrawRect = GetTextDrawRect(GetRect());
    if (rcDrawRect.IsEmpty()) {
        return;
    }
    UiPoint pt;
    if ((m_nCaretRowEndIndex == nCharIndex) && (nCharIndex > 0) &&
        m_pTextData->IsSoftWrapRowStartCharIndex(nCharIndex)) {
        // Caret is displayed at the end of the previous visual line
        pt = m_pTextData->CaretPosFromVisualRowEnd(nCharIndex);
    }
    else if (nCharIndex >= GetTextLength()) {
        // End of text: PosFromChar returns the left boundary of the last character; the caret here sits to the right of the last character
        pt = m_pTextData->CaretPosFromChar(nCharIndex);
    }
    else {
        pt = PosFromChar(nCharIndex);
    }
    if (!rcDrawRect.ContainsPt(pt)) {
        if (pt.y < rcDrawRect.top) {
            // Scroll up
            UiSize64 scrollPos = GetScrollPos();
            scrollPos.cy -= (rcDrawRect.top - pt.y);
            SetScrollPos(scrollPos);
        }
        else if (pt.y >= rcDrawRect.bottom) {
            // Scroll down
            UiSize64 scrollPos = GetScrollPos();
            scrollPos.cy += (pt.y - rcDrawRect.bottom);
            scrollPos.cy += m_nRowHeight;
            SetScrollPos(scrollPos);
        }

        if (pt.x < rcDrawRect.left) {
            // Scroll left
            UiSize64 scrollPos = GetScrollPos();
            scrollPos.cx -= (rcDrawRect.left - pt.x);
            SetScrollPos(scrollPos);
        }
        else if (pt.x >= rcDrawRect.right) {
            // Scroll right
            int32_t nCaretWidth = m_pTextData->GetCharWidthValue(nCharIndex);
            if (nCaretWidth <= 0) {
                // At the end of the text (index equal to text length) there is no character width; reserve display space based on the caret width
                int32_t nWidth = 0;
                int32_t nHeight = 0;
                GetCaretSize(nWidth, nHeight);
                nCaretWidth = nWidth;
            }
            UiSize64 scrollPos = GetScrollPos();
            scrollPos.cx += (pt.x - rcDrawRect.right);
            scrollPos.cx += nCaretWidth;
            SetScrollPos(scrollPos);
        }
    }
}

bool RichEdit2::FindRichText(const FindTextParam& findParam, TextCharRange& chrgText) const
{
    std::wstring findText = StringConvert::TToWString(findParam.findText);
    if (findText.empty()) {
        return false;
    }
    int32_t nFoundStartChar = -1;
    int32_t nFoundEndChar = -1;
    bool bRet = m_pTextData->FindRichText(findParam.bMatchCase, findParam.bMatchWholeWord, findParam.bFindDown,
                                          findParam.chrg.cpMin, findParam.chrg.cpMax, findText,
                                          nFoundStartChar, nFoundEndChar);
    chrgText.cpMin = nFoundStartChar;
    chrgText.cpMax = nFoundEndChar;
    return bRet;
}

bool RichEdit2::IsRichText() const
{
    return false;
}

std::string RichEdit2::GetSelectionTextColor() const
{
    ASSERT(0);
    return std::string();
}

void RichEdit2::SetSelectionTextColor(const std::string& /*textColor*/)
{
    ASSERT(0);
}

bool RichEdit2::ReplaceSel(const std::string& newText, bool bCanUndo)
{
    if (IsReadOnly() || !IsEnabled()) {
        // Read-only or Disabled: editing is forbidden
        return false;
    }
    int32_t nStartChar = -1;
    int32_t nEndChar = -1;
    GetSel(nStartChar, nEndChar);
    bool bRet = false;
    std::wstring text = StringConvert::TToWString(newText);
    // In single-line mode, normalize line breaks to spaces
    NormalizeSingleLineText(text);
    if (IsPasswordMode()) {
        RemoveInvalidPasswordChar(text);
        bRet = m_pTextData->ReplaceText(nStartChar, nEndChar, text, false);
    }
    else {
        bRet = m_pTextData->ReplaceText(nStartChar, nEndChar, text, bCanUndo);
    }
    if (bRet) {
        // After replacement, the caret is at the end of the inserted text (consistent with Win32 EM_REPLACESEL behavior)
        nEndChar = nStartChar + (int32_t)text.size();
        SetSel(nEndChar, nEndChar);
        UpdateScrollRange();
        OnTextChanged();
    }
    return bRet;
}

std::string RichEdit2::GetSelText() const
{
    int32_t nStartChar = -1;
    int32_t nEndChar = -1;
    GetSel(nStartChar, nEndChar);
    std::wstring text = m_pTextData->GetTextRange(nStartChar, nEndChar);
#ifdef DUI_UNICODE
    return text;
#else
    return StringConvert::WStringToUTF8(text);
#endif
}

bool RichEdit2::HasSelText() const
{
    ASSERT((int32_t)m_pTextData->GetText().size() == GetTextLength());

    int32_t nSelStartChar = -1;
    int32_t nSelEndChar = -1;
    GetSel(nSelStartChar, nSelEndChar);
    return (nSelEndChar - nSelStartChar) > 0 ? true : false;
}

int32_t RichEdit2::SetSelAll()
{
    return SetSel(0, -1);
}

void RichEdit2::SetSelNone()
{
    SetSel(-1, 0);
}

std::string RichEdit2::GetTextRange(int32_t nStartChar, int32_t nEndChar) const
{
    return StringConvert::WStringToT(m_pTextData->GetTextRange(nStartChar, nEndChar));
}

void RichEdit2::HideSelection(bool bHideSelection)
{
    SetHideSelection(bHideSelection);
}

void RichEdit2::SetHideSelection(bool bHideSelection)
{
    if (m_bHideSelection != bHideSelection) {
        m_bHideSelection = bHideSelection;
        Invalidate();
    }
}

bool RichEdit2::IsHideSelection() const
{
    return m_bHideSelection;
}

void RichEdit2::SetFocusedBottomBorderSize(int32_t nBottomBorderSize)
{
    // This value may be 0, meaning no bottom line is drawn in the focused state
    ASSERT(nBottomBorderSize >= 0);
    if (nBottomBorderSize < 0) {
        nBottomBorderSize = 0;
    }
    m_nFocusBottomBorderSize = ui::TruncateToUInt8(nBottomBorderSize);
}

int32_t RichEdit2::GetFocusedBottomBorderSize() const
{
    return (int32_t)(uint32_t)m_nFocusBottomBorderSize;
}

void RichEdit2::SetFocusedBottomBorderColor(const std::string& bottomBorderColor)
{
    m_sFocusBottomBorderColor = bottomBorderColor;
}

std::string RichEdit2::GetFocusedBottomBorderColor() const
{
    return m_sFocusBottomBorderColor.c_str();
}

bool RichEdit2::CanRedo() const
{
    if (IsReadOnly() || !IsEnabled()) {
        return false;
    }
    return m_pTextData->CanRedo();
}

bool RichEdit2::Redo()
{
    if (!CanRedo()) {
        return false;
    }
    m_nSelXPos = -1;
    int32_t nEndCharIndex = 0;
    bool bRet = m_pTextData->Redo(nEndCharIndex);
    if (bRet) {
        SetSel(nEndCharIndex, nEndCharIndex);
        OnTextChanged();
    }
    return bRet;
}

bool RichEdit2::CanUndo() const
{
    if (IsReadOnly() || !IsEnabled()) {
        return false;
    }
    return m_pTextData->CanUndo();
}

bool RichEdit2::Undo()
{
    if (!CanUndo()) {
        return false;
    }
    m_nSelXPos = -1;
    int32_t nEndCharIndex = 0;
    bool bRet = m_pTextData->Undo(nEndCharIndex);
    if (bRet) {
        SetSel(nEndCharIndex, nEndCharIndex);
        OnTextChanged();
    }
    return bRet;
}

void RichEdit2::Clear()
{
    if (IsReadOnly() || !IsEnabled() || !HasSelText()) {
        return;
    }

    int32_t nStartChar = -1;
    int32_t nEndChar = -1;
    GetSel(nStartChar, nEndChar);
    if (nEndChar > nStartChar) {
        bool bCanUndo = !IsPasswordMode();
        bool bRet = m_pTextData->ReplaceText(nStartChar, nEndChar, L"", bCanUndo);
        if (bRet) {
            SetSel(nStartChar, nStartChar);
            m_nSelXPos = -1;
            Invalidate();
            UpdateScrollRange();
            OnTextChanged();
        }
    }
}

void RichEdit2::Copy()
{
    if (IsPasswordMode()) {
        // Copy is not supported in password mode
        return;
    }
    int32_t nStartChar = -1;
    int32_t nEndChar = -1;
    GetSel(nStartChar, nEndChar);
    std::wstring text = m_pTextData->GetTextRange(nStartChar, nEndChar);
    if (text.empty()) {
        // When there is no selected text, do not copy or modify clipboard contents (consistent with system edit control behavior)
        return;
    }
    Clipboard::SetClipboardText(text);
}

void RichEdit2::Cut()
{
    if (IsReadOnly() || !IsEnabled() || IsPasswordMode()) {
        // Cut is not supported in read-only, password, or Disabled states
        return;
    }

    int32_t nStartChar = -1;
    int32_t nEndChar = -1;
    GetSel(nStartChar, nEndChar);
    std::wstring text = m_pTextData->GetTextRange(nStartChar, nEndChar);
    if (!text.empty()) {
        Clipboard::SetClipboardText(text);
        bool bCanUndo = !IsPasswordMode();
        bool bRet = m_pTextData->ReplaceText(nStartChar, nEndChar, L"", bCanUndo);
        if (bRet) {
            SetSel(nStartChar, nStartChar);
            m_nSelXPos = -1;
            Invalidate();
            UpdateScrollRange();
            OnTextChanged();
        }
    }
}

void RichEdit2::Paste()
{
    if (IsReadOnly() || !IsEnabled()) {
        return;
    }
    // Read the clipboard once and reuse it, avoiding inconsistent behavior from CanPaste() and Paste() each reading it separately
    std::wstring text;
    Clipboard::GetClipboardText(text);
    if (IsPasteLimited(text)) {
        return;
    }
    if (IsPasswordMode()) {
        RemoveInvalidPasswordChar(text);
    }
    // In single-line mode, normalize line breaks from the clipboard to spaces
    NormalizeSingleLineText(text);
    if (!text.empty()) {
        int32_t nStartChar = -1;
        int32_t nEndChar = -1;
        GetSel(nStartChar, nEndChar);
        bool bCanUndo = !IsPasswordMode();
        bool bRet = m_pTextData->ReplaceText(nStartChar, nEndChar, text, bCanUndo);
        if (bRet) {
            int32_t nNewSel = nStartChar + (int32_t)text.size();
            SetSel(nNewSel, nNewSel);
            m_nSelXPos = -1;
            Invalidate();
            UpdateScrollRange();
            OnTextChanged();
        }
    }
}

bool RichEdit2::CanPaste() const
{
    if (IsReadOnly() || !IsEnabled()) {
        return false;
    }
    std::wstring text;
    Clipboard::GetClipboardText(text);
    // Cannot paste when the clipboard contains no text
    return !text.empty() && !IsPasteLimited(text);
}

int32_t RichEdit2::GetLineCount() const
{
    return m_pTextData->GetRowCount();
}

std::string RichEdit2::GetLine(int32_t nIndex, int32_t nMaxLength) const
{
    if (nMaxLength < 1) {
        return std::string();
    }
    std::wstring rowText = m_pTextData->GetRowText(nIndex);
    if ((int32_t)rowText.size() > nMaxLength) {
        rowText.resize((size_t)nMaxLength);
    }
    return StringConvert::WStringToT(rowText);
}

int32_t RichEdit2::LineIndex(int32_t nLine) const
{
    return m_pTextData->RowIndex(nLine);
}

int32_t RichEdit2::LineLength(int32_t nLine) const
{
    return m_pTextData->RowLength(nLine);
}

bool RichEdit2::LineScroll(int32_t nLines)
{
    int32_t nCharIndex = m_pTextData->RowIndex(nLines);
    if (nCharIndex < 0) {
        return false;
    }
    UiPoint pt = PosFromChar(nCharIndex);
    UiRect rcDrawRect = GetTextDrawRect(GetRect());
    if (!rcDrawRect.ContainsPt(pt)) {
        if (pt.y < rcDrawRect.top) {
            // Scroll up
            UiSize64 scrollPos = GetScrollPos();
            scrollPos.cy -= (rcDrawRect.top - pt.y);
            SetScrollPos(scrollPos);
        }
        else if (pt.y >= rcDrawRect.bottom) {
            // Scroll down
            UiSize64 scrollPos = GetScrollPos();
            scrollPos.cy += (pt.y - rcDrawRect.bottom);
            scrollPos.cy += m_nRowHeight;
            SetScrollPos(scrollPos);
        }
    }
    return true;
}

int32_t RichEdit2::LineFromChar(int32_t nIndex) const
{
    return m_pTextData->RowFromChar(nIndex);
}

void RichEdit2::EmptyUndoBuffer()
{
    m_pTextData->EmptyUndoBuffer();
}

void RichEdit2::SetUndoLimit(uint32_t nLimit)
{
    m_pTextData->SetUndoLimit(nLimit);
}

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
HWND RichEdit2::GetWindowHWND() const
{
    auto window = GetWindow();
    return window ? window->NativeWnd()->GetHWND() : nullptr;
}

#endif

void RichEdit2::OnScrollOffsetChanged(const UiSize& /*oldScrollOffset*/, const UiSize& newScrollOffset)
{
    // After the scroll bar position changes, redraw without recalculating, to avoid hurting draw speed
    Invalidate();

    m_pTextData->SetScrollOffset(newScrollOffset);
}

void RichEdit2::SetWindow(Window* pWindow)
{
    BaseClass::SetWindow(pWindow);
    if (pWindow != nullptr) {
        IRender* pRender = pWindow->GetRender();
        ASSERT(pRender != nullptr);
        m_pTextData->SetRender(pRender);
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        ASSERT(pRenderFactory != nullptr);
        m_pTextData->SetRenderFactory(pRenderFactory);
    }
    else {
        m_pTextData->SetRender(nullptr);
        m_pTextData->SetRenderFactory(nullptr);
    }
}

void RichEdit2::SetPos(UiRect rc)
{
    const bool bSizeChanged = (GetRect().Width() != rc.Width()) || (GetRect().Height() != rc.Height());
    BaseClass::SetPos(rc);
    if (bSizeChanged && IsInited()) {
        // Complete text layout early when the size changes (width changes require recalculating the text area),
        // to avoid deferring layout cost until the first frame is drawn
        m_pTextData->CheckCalcTextRects();
    }
}

void RichEdit2::LineUp(int32_t deltaValue)
{
    BaseClass::LineUp(deltaValue);
}

void RichEdit2::LineDown(int32_t deltaValue)
{
    BaseClass::LineDown(deltaValue);
}

void RichEdit2::PageUp()
{
    UiSize64 sz = GetScrollPos();
    int32_t iOffset = GetPageScrollDeltaValue(false);
    sz.cy -= iOffset;
    SetScrollPos(sz);
}

void RichEdit2::PageDown()
{
    UiSize64 sz = GetScrollPos();
    int32_t iOffset = GetPageScrollDeltaValue(true);
    sz.cy += iOffset;
    SetScrollPos(sz);
}

void RichEdit2::HomeUp()
{
    BaseClass::HomeUp();
}

void RichEdit2::EndDown(bool arrange)
{
    BaseClass::EndDown(arrange);
}

void RichEdit2::LineLeft(int32_t deltaValue)
{
    BaseClass::LineLeft(deltaValue);
}

void RichEdit2::LineRight(int32_t deltaValue)
{
    BaseClass::LineRight(deltaValue);
}

void RichEdit2::PageLeft()
{
    BaseClass::PageLeft();
}

void RichEdit2::PageRight()
{
    BaseClass::PageRight();
}

void RichEdit2::HomeLeft()
{
    BaseClass::HomeLeft();
}

void RichEdit2::EndRight()
{
    BaseClass::EndRight();
}

void RichEdit2::OnSetEnabled(bool bChanged)
{
    BaseClass::OnSetEnabled(bChanged);
    if (IsEnabled()) {
        SetState(kControlStateNormal);
    }
    else {
        SetState(kControlStateDisabled);
    }
    if (bChanged) {
        Redraw();
    }
}

bool RichEdit2::IsScrollBoxLayoutByActualAreaSize() const
{
    // When inside a ScrollBox, whether to precompute the actual area size and then lay out child controls according to it
    // Return false to avoid calling CalcRequiredSize twice in every ScrollBox::SetPosInternally call, reducing performance impact
    return false;
}

uint32_t RichEdit2::GetControlFlags() const
{
    return IsEnabled() && IsAllowTabStop() ? UIFLAG_TABSTOP : UIFLAG_DEFAULT;
}

bool RichEdit2::IsInLimitChars(std::wstring::value_type charValue) const
{
    // When returning false: input is disabled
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

bool RichEdit2::IsPasteLimited(const std::wstring& strClipText) const
{
    if (m_pLimitChars != nullptr) {
        // limited characters are configured
        if (!strClipText.empty()) {
            size_t count = strClipText.size();
            for (size_t index = 0; index < count; ++index) {
                if (strClipText[index] == L'\0') {
                    break;
                }
                if (!IsInLimitChars(strClipText[index])) {
                    // A character is not in the list; paste is forbidden
                    return true;
                }
            }
        }
    }
    else if (IsNumberOnly()) {
        // Numeric mode
        if (!strClipText.empty()) {
            size_t count = strClipText.size();
            for (size_t index = 0; index < count; ++index) {
                if (strClipText[index] == L'\0') {
                    break;
                }
                if (strClipText[index] == L'-') {
                    if ((index == 0) && (strClipText.size() > 1)) {
                        // The first character may be a minus sign
                        continue;
                    }
                }
                if ((strClipText[index] > L'9') || (strClipText[index] < L'0')) {
                    // Contains a non-digit character; paste is forbidden
                    return true;
                }
            }
        }
    }
    return false;
}

void RichEdit2::Paint(IRender* pRender, const UiRect& rcPaint)
{
#if DUI_PERFORMANCE_STAT_ENABLED
    // Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = ("PaintWindow, RichEdit2::Paint");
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
    UiRect rcTemp; // Dirty region within this control, the area to draw this time
    if (!UiRect::Intersect(rcTemp, rcPaint, GetBoxShadowExpandedRect(GetRect()))) {// If the area including box-shadow contains dirty pixels, drawing is needed
        bNeedPaint = false;
    }

    if (!bNeedPaint) {
        return;
    }

    Control::Paint(pRender, rcPaint);

    UiRect rcDrawText = GetTextDrawRect(GetRect());
    if (rcDrawText.IsEmpty()) {
        // Drawing area is empty; do not draw
        return;
    }

    // Check and recalculate the text area as needed
    m_pTextData->CheckCalcTextRects();

    // Draw the background of the current edit line (also drawn when read-only, distinguished by focused/unfocused colors)
    if (IsEnabled()) {
        if (IsEmpty()) {
            // Text is empty; draw only when focused
            if (m_bActive) {
                PaintCurrentRowBkColor(pRender, rcPaint);
            }
        }
        else {
            // Text is not empty; always draw
            PaintCurrentRowBkColor(pRender, rcPaint);
        }
    }

    // Draw the selection background
    PaintSelectionColor(pRender, rcPaint);

    // Draw text
    if (!IsPasswordMode()) {
        // Non-password mode uses the drawing cache: the cache covers only lines near the visible area (one screen prefetched above and below),
        // avoiding building drawing data for the whole document (greatly reducing memory use and fragments traversed per frame for large text)
        const UiSize szScrollOffset = GetScrollOffset();
        RichTextVisibleRange visibleRange;
        const bool bHasVisibleRange = m_pTextData->GetVisibleLineRange(rcDrawText, szScrollOffset, visibleRange);

        size_t nFirstLine = 0;
        // Number of physical lines covered by the window (used to verify cache coverage; empty lines generate no drawing data, so actual count may be smaller)
        size_t nCoveredLineCount = 0;
        // Reuse member containers to avoid allocating text fragment arrays each frame (no memory churn in steady state)
        RichTextDataList& richTextDataList = m_richTextDrawData;
        if (bHasVisibleRange) {
            nFirstLine = visibleRange.m_nFirstLine;
            nCoveredLineCount = visibleRange.m_nLastLine + 1 - visibleRange.m_nFirstLine;
            GetRichTextForDraw(richTextDataList, nFirstLine, nCoveredLineCount);
        }
        else {
            // Line data is not ready yet (e.g. first layout not complete): fall back to full build
            GetRichTextForDraw(richTextDataList);
        }
        if (!richTextDataList.IsEmpty()) {
            std::shared_ptr<DrawRichTextCache> spDrawRichTextCache = m_pTextData->GetDrawRichTextCache();
            if (spDrawRichTextCache != nullptr) {
                // Verify whether the line range and content covered by the cache are still valid
                bool bCacheValid = bHasVisibleRange ? m_pTextData->IsDrawRichTextCacheRangeMatched(nFirstLine, nCoveredLineCount) : true;
                if (bCacheValid) {
                    bCacheValid = pRender->IsValidDrawRichTextCache(rcDrawText, richTextDataList, spDrawRichTextCache);
                }
                if (!bCacheValid) {
                    spDrawRichTextCache.reset();
                    m_pTextData->ClearDrawRichTextCache();
                }
            }
            if (spDrawRichTextCache == nullptr) {
                if (bHasVisibleRange) {
                    // Build cache for the visible area
                    RichTextDrawWindow drawWindow;
                    drawWindow.m_nFirstLineNumber = (uint32_t)nFirstLine;
                    drawWindow.m_nFirstRowIndex = visibleRange.m_nFirstRowIndex;
                    drawWindow.m_nFirstRowTop = visibleRange.m_nFirstLineTop;
                    drawWindow.m_nBottom = visibleRange.m_nBottom;
                    drawWindow.m_nTotalRowCount = visibleRange.m_nTotalRowCount;
                    pRender->CreateDrawRichTextCacheInRange(rcDrawText, szScrollOffset, richTextDataList, drawWindow, spDrawRichTextCache);
                }
                else {
                    pRender->CreateDrawRichTextCache(rcDrawText, szScrollOffset, richTextDataList, spDrawRichTextCache);
                }
                ASSERT(spDrawRichTextCache != nullptr);
                if (spDrawRichTextCache != nullptr) {
                    m_pTextData->SetDrawRichTextCache(spDrawRichTextCache);
                    if (bHasVisibleRange) {
                        m_pTextData->SetDrawRichTextCacheRange(nFirstLine, nCoveredLineCount);
                    }
                    else {
                        // Full cache: covers the entire text; any incremental modification requires rebuilding the cache
                        m_pTextData->SetDrawRichTextCacheRange(0, (size_t)-1);
                    }
                }
            }
            if (spDrawRichTextCache != nullptr) {
                // Draw through the cache
                rcDrawText.Offset(0, m_pTextData->GetTextRectOfssetY());
                pRender->DrawRichTextCacheData(spDrawRichTextCache, rcDrawText, szScrollOffset, m_pTextData->GetTextRowXOffset(), GetAlpha());
            }
        }
    }
    else {
        // Password mode: run formatted-text drawing with masked text,
        // to support horizontal scroll offset and text clipping (the old implementation called DrawString at unscrolled coordinates,
        // so with over-wide password input the text did not move while the caret and selection area ran outside the visible area)
        // Use a cache for masked text to avoid a full GetText() + ReplacePasswordChar() copy every frame
        const std::wstring& passwordText = GetPasswordTextForDraw();
        if (!passwordText.empty()) {
            // Generate drawing data (password-mode text layout is also computed from masked text)
            std::vector<std::wstring_view> textViewList;
            textViewList.emplace_back(passwordText.c_str(), passwordText.size());
            RichTextDataList richTextDataList;
            if (GetRichTextForDraw(textViewList, richTextDataList)) {
                // Match normal text drawing by applying vertical alignment offset (e.g. center alignment),
                // otherwise masked characters are drawn top-aligned, inconsistent with the vertical position of text on the same line
                int32_t nOffsetY = m_pTextData->GetTextRectOfssetY();
                if (nOffsetY > 0) {
                    // The ink of the password mask character ("*") sits in the upper part of the line box; even after vertical centering it still looks high;
                    // shift it down by about one sixth of the line height here so the mask character looks vertically centered in the box (without exceeding available space below)
                    int32_t nExtraOffsetY = m_pTextData->GetTextRect().Height() / 6;
                    if (nExtraOffsetY > nOffsetY) {
                        nExtraOffsetY = nOffsetY;
                    }
                    nOffsetY += nExtraOffsetY;
                }
                rcDrawText.Offset(0, nOffsetY);
                pRender->DrawRichText(rcDrawText, GetScrollOffset(), richTextDataList, GetAlpha());
            }
        }
    }

    // Draw IME composition text (the caret is hidden during composition; the composed content is shown inline here)
    PaintCompositionText(pRender);

    // Draw the caret
    PaintCaret(pRender, rcPaint);
}

void RichEdit2::PaintChild(IRender* pRender, const UiRect& rcPaint)
{
    UiRect rcTemp;
    if (!UiRect::Intersect(rcTemp, rcPaint, GetRect())) {
        return;
    }

    ScrollBar* pVScrollBar = GetVScrollBar();
    ScrollBar* pHScrollBar = GetHScrollBar();
    if (m_items.size() > 0) {
        UiRect rc = GetRectWithoutPadding();
        if ((pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
            rc.right -= pVScrollBar->GetFixedWidth().GetInt32();
        }
        if ((pHScrollBar != nullptr) && pHScrollBar->IsValid()) {
            rc.bottom -= pHScrollBar->GetFixedHeight().GetInt32();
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

void RichEdit2::PaintBorder(IRender* pRender)
{
    BaseClass::PaintBorder(pRender);
    if (!IsFocused() || !IsEnabled()) {
        return;
    }
    // Draw the bottom line
    std::string borderColor = GetFocusedBottomBorderColor();
    int32_t borderSize = GetFocusedBottomBorderSize();
    if ((borderSize > 0) && !borderColor.empty()) {
        // Apply control opacity, consistent with text and selection background
        UiColor dwBorderColor = ApplyControlAlpha(GetUiColor(borderColor), GetAlpha());
        UiRect rcBorder = GetRect();
        float fRoundWidth = 0;
        float fRoundHeight = 0;
        GetBorderRound(fRoundWidth, fRoundHeight);

        float fBottomBorderWidth = Dpi().GetScaleFloat(borderSize);
        // Inset both ends by the corner radius so the bottom line is tangent to the rounded corners and left-right symmetric
        rcBorder.right -= int32_t(fRoundWidth + 0.5f);
        rcBorder.left += int32_t(fRoundWidth + 0.5f);
        UiPointF pt1((float)rcBorder.left, (float)rcBorder.bottom - fBottomBorderWidth / 2);
        UiPointF pt2((float)rcBorder.right, (float)rcBorder.bottom - fBottomBorderWidth / 2);
        DrawBorderLine(pRender, pt1, pt2, fBottomBorderWidth, dwBorderColor, GetBorderDashStyle());
    }
}

void RichEdit2::CreateCaret(int32_t xWidth, int32_t yHeight)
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

void RichEdit2::GetCaretSize(int32_t& xWidth, int32_t& yHeight) const
{
    xWidth = m_iCaretWidth;
    yHeight = m_iCaretHeight;
}

void RichEdit2::ShowCaret(bool fShow)
{
    if (fShow) {
        m_bIsCaretVisible = true;
        m_drawCaretFlag.Cancel();
        std::function<void()> closure = UiBind(&RichEdit2::ChangeCaretVisible, this);
        GlobalManager::Instance().Timer().AddTimer(m_drawCaretFlag.GetWeakFlag(), closure, 500);
    }
    else {
        m_bIsCaretVisible = false;
        m_drawCaretFlag.Cancel();
    }

    if (m_bTextInputMode) {
        // Set the input box position
        int32_t xPos = 0;
        int32_t yPos = 0;
        GetCaretPos(xPos, yPos);

        int32_t xWidth = 0;
        int32_t yHeight = 0;
        GetCaretSize(xWidth, yHeight);

        // GetCaretPos returns layout coordinates (already including the control's own position and excluding the control's internal scroll offset),
        // so converting to window client coordinates only requires subtracting the outer scroll container's scroll offset, not adding the control position again
        UiRect rc = GetRect();
        UiPoint scrollOffset = GetScrollOffsetInScrollBox();

        UiRect inputRect;
        inputRect.left = xPos - scrollOffset.x;
        inputRect.top = yPos - scrollOffset.y;
        inputRect.right = rc.right - scrollOffset.x;
        if (inputRect.right <= inputRect.left) {
            inputRect.right = inputRect.left + 2;
        }
        inputRect.bottom = inputRect.top + m_nRowHeight; // Height set the same as the row height
        ASSERT(m_nRowHeight > 0);

        // Set the input area
        int32_t nCursorOffset = xWidth + Dpi().GetScaleInt(1); // Horizontal distance between the IME candidate box and the current caret position, to avoid covering the caret
        Window* pWindow = GetWindow();
        if (pWindow != nullptr) {
            pWindow->NativeWnd()->SetTextInputArea(&inputRect, nCursorOffset);
        }
    }

    Invalidate();
}

void RichEdit2::SetCaretColor(const std::string& dwColor)
{
    m_sCaretColor = dwColor;
}

std::string RichEdit2::GetCaretColor() const
{
    return m_sCaretColor.c_str();
}

UiRect RichEdit2::GetCaretRect() const
{
    int32_t xPos = 0;
    int32_t yPos = 0;
    GetCaretPos(xPos, yPos);

    int32_t xWidth = 0;
    int32_t yHeight = 0;
    GetCaretSize(xWidth, yHeight);

    UiRect rc = { xPos, yPos, xPos + xWidth, yPos + yHeight };
    return rc;
}

void RichEdit2::ScrollCaret()
{
    // Scroll the caret position (the end of the current selection) into the visible area
    EnsureCharVisible(m_nSelEndCharIndex);
}

void RichEdit2::SetCaretPos(int32_t xPos, int32_t yPos)
{
    SetCaretPos(UiPoint(xPos, yPos));
}

void RichEdit2::SetCaretPos(const UiPoint& pt)
{
    bool bAtRowEnd = false;
    int32_t nCharPosIndex = CharFromPos(pt, bAtRowEnd);
    m_nCaretRowEndIndex = -1;
    SetCaretPos(nCharPosIndex);
    UpdateCaretRowEndAffinity(nCharPosIndex, bAtRowEnd);
}

void RichEdit2::SetCaretPos(int32_t nCharPosIndex)
{
    UiPoint cursorPos;
    if ((m_nCaretRowEndIndex == nCharPosIndex) && (nCharPosIndex > 0) &&
        m_pTextData->IsSoftWrapRowStartCharIndex(nCharPosIndex)) {
        // Caret is shown at the end of the previous visual line (start of the continuation line produced by soft wrap)
        cursorPos = m_pTextData->CaretPosFromVisualRowEnd(nCharPosIndex);
    }
    else {
        cursorPos = m_pTextData->CaretPosFromChar(nCharPosIndex);
    }
    SetCaretPosInternal(cursorPos.x, cursorPos.y);
}

void RichEdit2::UpdateCaretRowEndAffinity(int32_t nCharIndex, bool bAtRowEnd)
{
    if (bAtRowEnd && (nCharIndex > 0) && m_pTextData->IsSoftWrapRowStartCharIndex(nCharIndex)) {
        // This index is the start of the continuation line produced by soft wrap; the caret is shown at the end of the previous visual line
        m_nCaretRowEndIndex = nCharIndex;
        SetCaretPos(nCharIndex);
    }
    else {
        m_nCaretRowEndIndex = -1;
    }
}

void RichEdit2::SetCaretPosInternal(int32_t xPos, int32_t yPos)
{
    // Caret coordinates are relative to the top-left of the current control
    UiSize szScrollOffset = GetScrollOffset();
    xPos += szScrollOffset.cx;
    yPos += szScrollOffset.cy;

    m_iCaretPosX = xPos;
    m_iCaretPosY = yPos;
    ShowCaret(m_bActive && !HasSelText());
}

void RichEdit2::GetCaretPos(int32_t& xPos, int32_t& yPos) const
{
    xPos = m_iCaretPosX;
    yPos = m_iCaretPosY;

    UiSize szScrollOffset = GetScrollOffset();
    xPos -= szScrollOffset.cx;
    yPos -= szScrollOffset.cy;
}

void RichEdit2::ChangeCaretVisible()
{
    m_bIsCaretVisible = !m_bIsCaretVisible;
    Invalidate();
}

void RichEdit2::PaintCompositionText(IRender* pRender)
{
    if ((pRender == nullptr) || !m_bIsComposition || m_strCompositionText.empty() || !IsEnabled()) {
        return;
    }
    int32_t xPos = 0;
    int32_t yPos = 0;
    GetCaretPos(xPos, yPos);
    int32_t xWidth = 0;
    int32_t yHeight = 0;
    GetCaretSize(xWidth, yHeight);
    if (yHeight <= 0) {
        yHeight = m_nRowHeight;
    }
    if (yHeight <= 0) {
        return;
    }
    std::string fontId = GetCurrentFontId();
    if (fontId.empty()) {
        return;
    }
    IFont* pFont = GetIFontInternal(fontId);
    if (pFont == nullptr) {
        return;
    }
    std::string compositionText = StringConvert::WStringToT(m_strCompositionText);
    if (compositionText.empty()) {
        return;
    }

    // Compute the display area of composition text (starting at the insertion point, single line)
    MeasureStringParam measureParam;
    measureParam.pFont = pFont;
    const UiRect rcMeasure = pRender->MeasureString(compositionText, measureParam);
    UiRect rcComposition(xPos, yPos, xPos + rcMeasure.Width(), yPos + yHeight);
    UiRect rcDrawText = GetTextDrawRect(GetRect());
    if (!rcComposition.Intersect(rcDrawText)) {
        return;
    }

    UiColor textColor = GetUiColor(GetTextColor());
    if (textColor.IsEmpty()) {
        // Use the current theme foreground color by default
        if ((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode()) {
            textColor = UiColor(UiColors::White);
        }
        else {
            textColor = UiColor(UiColors::Black);
        }
    }

    // Clamp to the text drawing area to avoid composition text overflowing outside the border
    const int32_t nClipState = pRender->ClipRect(rcDrawText);
    DrawStringParam drawParam;
    drawParam.pFont = pFont;
    drawParam.uFormat = 0;
    drawParam.textRect = rcComposition;
    drawParam.dwTextColor = textColor;
    drawParam.uFade = GetAlpha();
    pRender->DrawString(compositionText, drawParam);
    // Underline for composition text (color applies control opacity)
    const UiColor underlineColor = ApplyControlAlpha(textColor, GetAlpha());
    pRender->DrawLine(UiPointF((float)rcComposition.left, (float)(rcComposition.bottom - 1)),
                      UiPointF((float)rcComposition.right, (float)(rcComposition.bottom - 1)),
                      underlineColor, 1.0f);
    pRender->RestoreClip(nClipState);

    // During composition, draw a 1px thin caret at the end of the composition text instead of hiding the caret completely
    if (m_bIsCaretVisible && (rcComposition.right >= rcDrawText.left) && (rcComposition.right <= rcDrawText.right)) {
        UiColor caretColor;
        if (!m_sCaretColor.empty()) {
            caretColor = GetUiColor(m_sCaretColor.c_str());
        }
        if (caretColor.IsEmpty()) {
            if ((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode()) {
                caretColor = UiColor(UiColors::White);
            }
            else {
                caretColor = UiColor(UiColors::Black);
            }
        }
        caretColor = ApplyControlAlpha(caretColor, GetAlpha());
        const float fCaretWidth = Dpi().GetScaleFloat(1);
        const float fCaretCenterX = (float)rcComposition.right + fCaretWidth / 2.0f;
        pRender->DrawLine(UiPointF(fCaretCenterX, (float)yPos), UiPointF(fCaretCenterX, (float)(yPos + yHeight)),
                          caretColor, fCaretWidth);
    }
}

void RichEdit2::PaintCaret(IRender* pRender, const UiRect& /*rcPaint*/)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    if (IsReadOnly() && m_bNoCaretReadonly) {
        return;
    }
    // Do not draw the text caret during composition, to avoid overlapping the IME candidate window text.
    // Behavior is the same on all four platforms (on SDL, this flag is maintained by kEventImeStartComposition / kEventImeEndComposition).
    if (m_bIsCaretVisible && !m_bIsComposition) {
        int32_t xPos = 0;
        int32_t yPos = 0;
        GetCaretPos(xPos, yPos);

        int32_t xWidth = 0;
        int32_t yHeight = 0;
        GetCaretSize(xWidth, yHeight);

        UiRect rcDrawText = GetTextDrawRect(GetRect());
        if (!rcDrawText.IsEmpty() && (xPos >= rcDrawText.right) && (xPos < (rcDrawText.right + xWidth))) {
            // When scrolled to the far right, the caret at the end of the text is exactly at the right boundary of the drawing area,
            // so the caret rectangle does not intersect the drawing area (not drawn); move it left by 1 pixel to keep the caret visible.
            // (Only handles the caret immediately adjacent to the right boundary; do not draw when the caret is far outside the visible area)
            xPos = rcDrawText.right - 1;
        }
        UiRect rcCaret(xPos, yPos, xPos + xWidth, yPos + yHeight);
        if(rcCaret.Intersect(rcDrawText)) {
            // Draw the caret when it lies within the text display area
            UiColor dwClrColor;
            if (!m_sCaretColor.empty()) {
                dwClrColor = this->GetUiColor(m_sCaretColor.c_str());
            }
            if (dwClrColor.IsEmpty()) {
                // Default caret color
                if ((GetWindow() != nullptr) && GetWindow()->IsColorThemeDarkMode()) {
                    // Dark theme
                    dwClrColor = UiColor(UiColors::White);
                }
                else {
                    // Light theme
                    dwClrColor = UiColor(UiColors::Black);
                }
            }
            // Apply control opacity to solid fills too, avoiding "text fades but background doesn't" during control fade
            dwClrColor = ApplyControlAlpha(dwClrColor, GetAlpha());
            // Insertion point is the left boundary of the caret rectangle; the pen aligns to line width center, so draw at insertion point plus half the line width,
            // making the caret occupy [xPos, xPos + xWidth) (consistent with native Windows implementation and independent of DPI)
            float fCaretCenterX = (float)xPos + (float)xWidth / 2.0f;
            pRender->DrawLine(UiPointF(fCaretCenterX, (float)yPos), UiPointF(fCaretCenterX, (float)(yPos + yHeight)), dwClrColor, (float)xWidth);
        }
    }
}

void RichEdit2::PaintCurrentRowBkColor(IRender* pRender, const UiRect& /*rcPaint*/)
{
    if (pRender == nullptr) {
        return;
    }
    // The current-line background is controlled only by color configuration, unaffected by "hide selection when inactive",
    // otherwise hide_selection (default true) would make the unfocused color (inactive_current_row_bkcolor) never take effect
    UiColor currentRowBkColor;
    std::string strCurrentRowBkColor;
    if (!m_bActive) {
        // Unfocused state
        strCurrentRowBkColor = GetInactiveCurrentRowBkColor();
    }
    else {
        // Focused state
        strCurrentRowBkColor = GetCurrentRowBkColor();
    }
    if (!strCurrentRowBkColor.empty()) {
        currentRowBkColor = GetUiColor(strCurrentRowBkColor);
    }
    if (currentRowBkColor.IsEmpty()) {
        return;
    }
    // Apply control opacity, consistent with text drawing
    currentRowBkColor = ApplyControlAlpha(currentRowBkColor, GetAlpha());

    // Clip to control rounded corners to avoid current-line background overflowing rounded corners with rounded skins
    float fRoundWidth = 0;
    float fRoundHeight = 0;
    GetBorderRound(fRoundWidth, fRoundHeight);
    AutoClip autoClip(pRender, GetRect(), fRoundWidth, fRoundHeight, (fRoundWidth > 0) || (fRoundHeight > 0));

    int32_t nStartChar = 0;
    int32_t nEndChar = 0;
    GetSel(nStartChar, nEndChar);
    UiRect rowRect = m_pTextData->GetCharRowRect(nEndChar);
    if (!rowRect.IsEmpty()) {
        pRender->FillRect(UiRectF::MakeFromRect(rowRect), currentRowBkColor);
    }
}

void RichEdit2::PaintSelectionColor(IRender* pRender, const UiRect& /*rcPaint*/)
{
    if (pRender == nullptr) {
        // No need to draw selection background
        return;
    }
    if (IsHideSelection() && !m_bActive) {
        // Hide selection content when the control is inactive
        return;
    }

    int32_t nSelStartChar = -1;
    int32_t nSelEndChar = -1;
    GetSel(nSelStartChar, nSelEndChar);
    if (nSelStartChar >= nSelEndChar) {
        // No selected text
        return;
    }

    // Selected rectangle range per line
    std::map<int32_t, UiRectF> rowTextRectFs;
    m_pTextData->GetCharRangeRects(nSelStartChar, nSelEndChar, rowTextRectFs);
    if(rowTextRectFs.empty()) {
        // No need to draw (no selected text)
        return;
    }

    UiColor selectionColor;
    std::string selectionBkColor;
    if (m_bActive) {
        // Focused state
        selectionBkColor = GetSelectionBkColor();
    }
    else {
        // Unfocused state
        selectionBkColor = GetInactiveSelectionBkColor();
    }
    if (!selectionBkColor.empty()) {
        selectionColor = GetUiColor(selectionBkColor);
    }
    else if (!m_bActive) {
        // When no unfocused-state color is configured, derive it from the focused-state color with reduced opacity,
        // avoiding the low contrast of a fixed gray (DarkGray) in dark themes
        std::string activeBkColor = GetSelectionBkColor();
        if (!activeBkColor.empty()) {
            UiColor activeColor = GetUiColor(activeBkColor);
            if (!activeColor.IsEmpty()) {
                selectionColor = UiColor((uint8_t)((uint32_t)activeColor.GetA() / 2),
                                         activeColor.GetR(), activeColor.GetG(), activeColor.GetB());
            }
        }
    }
    if (selectionColor.IsEmpty()) {
        selectionColor = UiColor(UiColors::SkyBlue);
    }
    // Apply control opacity, consistent with text drawing
    selectionColor = ApplyControlAlpha(selectionColor, GetAlpha());

    // Clip to control rounded corners to avoid selection background overflowing rounded corners with rounded skins
    float fRoundWidth = 0;
    float fRoundHeight = 0;
    GetBorderRound(fRoundWidth, fRoundHeight);
    AutoClip autoClip(pRender, GetRect(), fRoundWidth, fRoundHeight, (fRoundWidth > 0) || (fRoundHeight > 0));

    UiRect rcTemp;
    const UiRect rcDrawText = GetTextDrawRect(GetRect());

    // Draw each line's background line by line
    UiRect rowRect;
    for (auto iter = rowTextRectFs.begin(); iter != rowTextRectFs.end(); ++iter) {
        const UiRectF& rectF = iter->second;
        if (rectF.IsEmpty()) {
            // Empty line: draw a line
            rowRect.left = (int32_t)rectF.left;
            rowRect.right = (int32_t)ui::CEILF(rectF.right);
            rowRect.top = (int32_t)rectF.top;
            rowRect.bottom = (int32_t)ui::CEILF(rectF.bottom);
            if (rowRect.left == rowRect.right) {
                rowRect.right = rowRect.left + Dpi().GetScaleInt(2);
            }
        }
        else {
            rowRect.left = (int32_t)rectF.left;
            rowRect.right = (int32_t)ui::CEILF(rectF.right);
            rowRect.top = (int32_t)rectF.top;
            rowRect.bottom = (int32_t)ui::CEILF(rectF.bottom);
        }
        if (UiRect::Intersect(rcTemp, rcDrawText, rowRect)) {
            pRender->FillRect(UiRectF::MakeFromRect(rowRect), selectionColor);
        }
    }
}

void RichEdit2::SetPromptMode(bool bPrompt)
{
    if (bPrompt != m_bAllowPrompt) {
        m_bAllowPrompt = bPrompt;
        Invalidate();
    }
}

bool RichEdit2::AllowPromptMode() const
{
    return m_bAllowPrompt;
}

std::string RichEdit2::GetPromptText() const
{
    std::string strText = m_sPromptText.c_str();
    if (strText.empty() && !m_sPromptTextId.empty()) {
        strText = GlobalManager::Instance().Lang().GetStringByID(m_sPromptTextId.c_str());
    }
    return strText;
}

void RichEdit2::SetPromptText(const std::string& strText)
{
    if (m_sPromptText != strText) {
        m_sPromptText = strText;
        Invalidate();
    }
}

void RichEdit2::SetPromptTextId(const std::string& strTextId)
{
    if (m_sPromptTextId != strTextId) {
        m_sPromptTextId = strTextId;
        Invalidate();
    }
}

void RichEdit2::SetPromptTextColor(const std::string& promptColor)
{
    if (m_sPromptColor != promptColor) {
        m_sPromptColor = promptColor;
        Invalidate();
    }
}

std::string RichEdit2::GetPromptTextColor() const
{
    if (!m_sPromptColor.empty()) {
        return m_sPromptColor.c_str();
    }
    else if (!m_sDisabledTextColor.empty()) {
        return m_sDisabledTextColor.c_str();
    }
    else if (!m_sTextColor.empty()) {
        return m_sTextColor.c_str();
    }
    return std::string();
}

void RichEdit2::PaintPromptText(IRender* pRender)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    if (!AllowPromptMode()) {
        return;
    }
    std::string promptText = GetPromptText();
    if (promptText.empty()) {
        return;
    }
    std::string promptTextColor = GetPromptTextColor();
    if (promptTextColor.empty()) {
        return;
    }
    std::string fontId = GetCurrentFontId();
    if (fontId.empty()) {
        return;
    }
    if (GetTextLength() != 0) {
        return;
    }

    DrawStringParam drawParam;
    drawParam.pFont = GetIFontInternal(fontId);
    // Truncate in single-line mode with an ellipsis to avoid hard-clipping overly long prompt text
    drawParam.uFormat = GetTextStyle() | TEXT_SINGLELINE | TEXT_END_ELLIPSIS;
    drawParam.textRect = GetRichTextDrawRect();
    drawParam.dwTextColor = GetUiColor(promptTextColor);
    drawParam.uFade = GetAlpha();
    pRender->DrawString(promptText, drawParam);
}

std::string RichEdit2::GetFocusedImage()
{
    if (m_pFocusedImage != nullptr) {
        return m_pFocusedImage->GetImageString();
    }
    return std::string();
}

void RichEdit2::SetFocusedImage( const std::string& strImage )
{
    if (m_pFocusedImage == nullptr) {
        m_pFocusedImage = new Image;
    }
    m_pFocusedImage->SetImageString(strImage, Dpi());
    Invalidate();
}

void RichEdit2::PaintStateImages(IRender* pRender)
{
    if (IsReadOnly()) {
        // In read-only state, still show prompt text for empty content so an empty read-only box isn't promptless
        PaintPromptText(pRender);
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

void RichEdit2::SetNoSelOnKillFocus(bool bNoSel)
{
    m_bNoSelOnKillFocus = bNoSel;
}

void RichEdit2::SetSelAllOnFocus(bool bSelAll)
{
    m_bSelAllOnFocus = bSelAll;
}

void RichEdit2::SetNoCaretReadonly()
{
    m_bNoCaretReadonly = true;
}

void RichEdit2::ClearImageCache()
{
    BaseClass::ClearImageCache();
    if (m_pFocusedImage != nullptr) {
        m_pFocusedImage->ClearImageCache();
    }
}

void RichEdit2::SetTextPadding(UiPadding padding, bool bNeedDpiScale)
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

UiPadding RichEdit2::GetTextPadding() const
{
    return UiPadding(m_rcTextPadding.left, m_rcTextPadding.top, m_rcTextPadding.right, m_rcTextPadding.bottom);
}

void RichEdit2::SetUseControlCursor(bool bUseControlCursor)
{
    m_bUseControlCursor = bUseControlCursor;
}

void RichEdit2::AttachSelChanged(const EventCallback& callback, EventCallbackID callbackID)
{
    AttachEvent(kEventSelChanged, callback, callbackID);
}

void RichEdit2::SetZoomPercent(uint32_t nZoomPercent)
{
    ASSERT(nZoomPercent != 0);
    if (nZoomPercent == 0) {
        return;
    }
    if (nZoomPercent > MAX_ZOOM_PERCENT) {
        // Limit: zoom in up to 8x
        nZoomPercent = MAX_ZOOM_PERCENT;
    }
    if (m_nZoomPercent != nZoomPercent) {
        uint32_t nOldZoomPercent = m_nZoomPercent;
        m_nZoomPercent = TruncateToInt16(nZoomPercent);
        uint32_t nNewZoomPercent = m_nZoomPercent;
        OnZoomPercentChanged(nOldZoomPercent, nNewZoomPercent);
    }
}

uint32_t RichEdit2::GetZoomPercent() const
{
    return m_nZoomPercent;
}

void RichEdit2::SetEnableWheelZoom(bool bEnable)
{
    m_bEnableWheelZoom = bEnable;
}

bool RichEdit2::IsEnableWheelZoom(void) const
{
    return m_bEnableWheelZoom;
}

void RichEdit2::SetEnableDefaultContextMenu(bool bEnable)
{
    if (m_bEnableDefaultContextMenu != bEnable) {
        m_bEnableDefaultContextMenu = bEnable;
        if (bEnable) {
            AttachContextMenu([this](const ui::EventArgs& args) {
                if (args.eventType == ui::kEventContextMenu) {
                    ui::UiPoint pt = args.ptMouse;
                    if ((pt.x != -1) && (pt.y != -1)) {
                        // Context menu produced by right-click: move the caret to the click position
                        ShowPopupMenu(pt, true);
                    }
                    else {
                        // Context menu produced by Shift + F10: keep caret position unchanged; menu pops up at the caret position
                        int32_t nSelStart = 0;
                        int32_t nSelEnd = 0;
                        GetSel(nSelStart, nSelEnd);
                        // If the caret is outside the visible range, scroll it into view first to ensure the menu pops up at the correct position
                        EnsureCharVisible(m_bSelForward ? nSelEnd : nSelStart);
                        const UiRect rcCaret = GetCaretRect();
                        // Caret coordinates are layout coordinates; subtract the outer scroll container offset to convert to window client coordinates
                        UiPoint caretPt(rcCaret.left, rcCaret.top);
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

bool RichEdit2::IsEnableDefaultContextMenu() const
{
    return m_bEnableDefaultContextMenu;
}

void RichEdit2::ShowPopupMenu(const ui::UiPoint& point, bool bUpdateCaretPos)
{
    RichEdit2* pRichEdit = this;
    if ((pRichEdit == nullptr) || !pRichEdit->IsEnabled() || pRichEdit->IsPasswordMode()) {
        return;
    }

    // If no text is selected, move the caret to the clicked position (menus from keyboard shortcuts do not change caret position)
    int32_t nStartChar = 0;
    int32_t nEndChar = 0;
    pRichEdit->GetSel(nStartChar, nEndChar);
    if (bUpdateCaretPos && (nStartChar == nEndChar)) {
        bool bAtRowEnd = false;
        int32_t pos = pRichEdit->CharFromPos(point, bAtRowEnd);
        if (pos >= 0) {
            pRichEdit->SetSel(pos, pos);
            pRichEdit->UpdateCaretRowEndAffinity(pos, bAtRowEnd);
            pRichEdit->GetSel(nStartChar, nEndChar);
        }
    }

    std::string skinFolder = std::string(DUI_PUBLIC_RES_DIR) + ("/menu/");
    Menu* menu = new Menu(GetWindow());// The parent window must be set; otherwise when the menu pops up the application status bar becomes inactive
    menu->SetSkinFolder(skinFolder);
    std::string xml(("rich_edit_menu.xml"));

    // Do not hide the currently selected text while the menu is displayed
    bool bOldHideSelection = IsHideSelection();
    SetHideSelection(false);

    // Menu close event
    std::weak_ptr<WeakFlag> richEditFlag = GetWeakFlag();
    menu->AttachWindowCloseMsg([this, richEditFlag, bOldHideSelection](const ui::EventArgs&) {
        if (!richEditFlag.expired()) {
            // Restore the HideSelection property
            SetHideSelection(bOldHideSelection);
        }
        return true;
        });

    // Menu popup position coordinates must be screen coordinates
    UiPoint pt = point;
    ClientToScreen(pt);
    menu->ShowMenu(xml, pt);

    ui::MenuItem* menu_item = nullptr;
    // Update command state and add menu command handlers
    bool hasSelText = nEndChar > nStartChar ? true : false;
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(("edit_menu_copy")));
    if (menu_item != nullptr) {
        if (!hasSelText) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->Copy();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(("edit_menu_cut")));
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
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(("edit_menu_paste")));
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
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(("edit_menu_del")));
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
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(("edit_menu_sel_all")));
    if (menu_item != nullptr) {
        if ((nStartChar == 0) && (nEndChar == pRichEdit->GetTextLength())) {
            menu_item->SetEnabled(false);
        }
        menu_item->AttachClick([pRichEdit](const ui::EventArgs& /*args*/) {
            pRichEdit->SetSelAll();
            return true;
            });
    }
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(("edit_menu_undo")));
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
    menu_item = dynamic_cast<ui::MenuItem*>(menu->FindControl(("edit_menu_redo")));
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

void RichEdit2::OnTextChanged()
{
    // After text changes, invalidate the masked password text cache
    InvalidatePasswordTextCache();

    // Set the modified flag
    SetModify(true);

    // In numeric mode, after text changes clamp the number into [min_number, max_number].
    // Putting this here covers all entry points that modify text (key input, paste, SetText, drag-and-drop, etc.),
    // consistent with native Windows RichEdit behavior
    // Note: min_number greater than max_number is an invalid configuration; skip clamping then to avoid repeated correction between min and max
    if (IsNumberOnly() && !IsReadOnly() && IsEnabled() && (GetMinNumber() <= GetMaxNumber()) &&
        ((GetMinNumber() != INT64_MIN) || (GetMaxNumber() != INT64_MAX))) {
        std::string newText = GetText();
        if (!newText.empty()) {
            int64_t nValue = StringUtil::StringToInt64(newText);
            if (nValue < GetMinNumber()) {
                // Above the minimum number: correct it
                SetTextNoEvent(StringUtil::Int64ToString(GetMinNumber()));
            }
            else if (nValue > GetMaxNumber()) {
                // Above the maximum number: correct it
                SetTextNoEvent(StringUtil::Int64ToString(GetMaxNumber()));
            }
        }
    }
    if (!m_bDisableTextChangeEvent) {
        SendEvent(kEventTextChanged);
    }
}

bool RichEdit2::SetSpinClass(const std::string& spinClass)
{
    std::string spinBoxClass;
    std::string spinBtnUpClass;
    std::string spinBtnDownClass;
    std::vector<std::string> classNames = StringUtil::Split(spinClass, (","));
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
            // Spin buttons do not participate in TAB focus traversal and do not take focus (clicking them does not interrupt edit-box input)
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

        // Attach event handlers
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

bool RichEdit2::SetEnableSpin(bool bEnable, const std::string& spinClass, int64_t nMin, int64_t nMax)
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
        SetSpinClass((""));
        bRet = true;
        if (hasSpin) {
            SetNumberOnly(false);
            SetMaxNumber(INT64_MAX);
            SetMinNumber(INT64_MIN);
        }
    }
    return bRet;
}

int64_t RichEdit2::GetTextNumber() const
{
    std::string text = GetText();
    if (text.empty()) {
        return 0;
    }
    int64_t n = StringUtil::StringToInt64(text);
    return n;
}

void RichEdit2::SetTextNumber(int64_t nValue)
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

void RichEdit2::AdjustTextNumber(int32_t nDelta)
{
    ASSERT(IsNumberOnly());
    if (IsNumberOnly()) {
        const int64_t nOldValue = GetTextNumber();
        int64_t nNewValue = nOldValue + nDelta;
        if (((GetMinNumber() != INT64_MIN) || (GetMaxNumber() != INT64_MAX))) {
            if (nNewValue > GetMaxNumber()) {
                // Above the maximum number: correct it
                nNewValue = GetMaxNumber();
                if ((nDelta == 1) && (nOldValue == GetMaxNumber())) {
                    // Loop
                    nNewValue = GetMinNumber();
                }
            }
            else if (nNewValue < GetMinNumber()) {
                // Below the minimum number: correct it
                nNewValue = GetMinNumber();
                if ((nDelta == -1) && (nOldValue == GetMinNumber())) {
                    // Loop
                    nNewValue = GetMaxNumber();
                }
            }
        }
        if (nNewValue != nOldValue) {
            SetTextNumber(nNewValue);
        }
    }
}

void RichEdit2::StartAutoAdjustTextNumberTimer(int32_t nDelta)
{
    if (nDelta != 0) {
        // Start the timer
        m_flagAdjustTextNumber.Cancel();
        std::function<void()> closure = UiBind(&RichEdit2::StartAutoAdjustTextNumber, this, nDelta);
        GlobalManager::Instance().Timer().AddTimer(m_flagAdjustTextNumber.GetWeakFlag(), closure, 1000, 1);
    }
}

void RichEdit2::StartAutoAdjustTextNumber(int32_t nDelta)
{
    if (nDelta != 0) {
        // Start the timer
        m_flagAdjustTextNumber.Cancel();
        std::function<void()> closure = UiBind(&RichEdit2::AdjustTextNumber, this, nDelta);
        GlobalManager::Instance().Timer().AddTimer(m_flagAdjustTextNumber.GetWeakFlag(), closure, 120);
    }
}

void RichEdit2::StopAutoAdjustTextNumber()
{
    m_flagAdjustTextNumber.Cancel();
}

void RichEdit2::SetSpinStep(int32_t nStep)
{
    ASSERT(nStep > 0);
    if (nStep > 0) {
        m_nSpinStep = nStep;
    }
}

int32_t RichEdit2::GetSpinStep() const
{
    return m_nSpinStep;
}

void RichEdit2::SetReplaceNewline(bool bReplaceNewline)
{
    m_bReplaceNewline = bReplaceNewline;
}

bool RichEdit2::IsReplaceNewline() const
{
    return m_bReplaceNewline;
}

void RichEdit2::SetClearBtnClass(const std::string& btnClass)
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

        // Handle button click events
        pClearButton->AttachClick([this](const EventArgs& /*args*/) {
            SetText((""));
            return true;
            });
    }
}

void RichEdit2::SetClearButtonEnabled(bool bEnabled)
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

void RichEdit2::SetShowPasswordBtnClass(const std::string& btnClass)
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

        // Handle button click events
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

void RichEdit2::SetTextHAlignType(HorAlignType alignType)
{
    if (m_pTextData->GetHAlignType() != alignType) {
        m_pTextData->SetTextHAlignType(alignType);
        // Clear the drawing cache and redraw
        ClearCacheAndRedraw();
    }
}

HorAlignType RichEdit2::GetHAlignType() const
{
    return m_pTextData->GetHAlignType();
}

void RichEdit2::SetTextVAlignType(VerAlignType alignType)
{
    if (m_pTextData->GetVAlignType() != alignType) {
        m_pTextData->SetTextVAlignType(alignType);
        // Clear the drawing cache and redraw
        ClearCacheAndRedraw();
    }
}

VerAlignType RichEdit2::GetVAlignType() const
{
    return m_pTextData->GetVAlignType();
}

UiPoint RichEdit2::PosFromChar(int32_t lChar) const
{
    return m_pTextData->PosFromChar(lChar);
}

int32_t RichEdit2::CharFromPos(UiPoint pt)
{
    pt.Offset(GetScrollOffsetInScrollBox());
    return m_pTextData->CharFromPos(pt);
}

int32_t RichEdit2::CharFromPos(UiPoint pt, bool& bAtRowEnd)
{
    const UiPoint szOffset = GetScrollOffsetInScrollBox();
    pt.Offset(szOffset);
    return m_pTextData->CharFromPos(pt, bAtRowEnd);
}

int32_t RichEdit2::CharFromLayoutPos(UiPoint pt, bool& bAtRowEnd)
{
    // pt is in layout coordinates (same coordinate system as PosFromChar's return value); no need to add the outer scroll container offset
    return m_pTextData->CharFromPos(pt, bAtRowEnd);
}

uint16_t RichEdit2::GetTextStyle() const
{
    uint32_t uTextStyle = 0;
    HorAlignType hAlignType = GetHAlignType();
    if (hAlignType == HorAlignType::kAlignCenter) {
        uTextStyle |= TEXT_HCENTER;
    }
    else if (hAlignType == HorAlignType::kAlignRight) {
        uTextStyle |= TEXT_RIGHT;
    }
    else {
        uTextStyle |= TEXT_LEFT;
    }

    VerAlignType vAlignType = GetVAlignType();
    if (vAlignType == VerAlignType::kAlignCenter) {
        uTextStyle |= TEXT_VCENTER;
    }
    else if (vAlignType == VerAlignType::kAlignBottom) {
        uTextStyle |= TEXT_BOTTOM;
    }
    else {
        uTextStyle |= TEXT_TOP;
    }

    // Password mode: no automatic line wrapping
    if (IsWordWrap() && !IsPasswordMode()) {
        uTextStyle |= TEXT_WORD_WRAP;
    }

    // Single-line/multi-line property (multi-line if unset)
    if (!IsMultiLine()) {
        uTextStyle |= TEXT_SINGLELINE;
    }
    return ui::TruncateToUInt16(uTextStyle);
}

bool RichEdit2::GetRichTextForDraw(RichTextDataList& richTextDataList) const
{
    std::vector<std::wstring_view> textView;
    m_pTextData->GetTextView(textView);
    GetRichTextForDraw(textView, richTextDataList);
    return !richTextDataList.IsEmpty();
}

bool RichEdit2::GetRichTextForDraw(RichTextDataList& richTextDataList, size_t nFirstLine, size_t nLineCount) const
{
    std::vector<std::wstring_view> textView;
    m_pTextData->GetTextView(textView, nFirstLine, nLineCount);
    GetRichTextForDraw(textView, richTextDataList);
    return !richTextDataList.IsEmpty();
}

void RichEdit2::ReleaseDrawData()
{
    if (m_pTextData != nullptr) {
        m_pTextData->ClearDrawRichTextCache();
    }
    m_richTextDrawData.Release();
}

bool RichEdit2::GetRichTextForDraw(const std::vector<std::wstring_view>& textView,
                                  RichTextDataList& richTextDataList,
                                  size_t nStartLine,
                                  const std::vector<size_t>& modifiedLines) const
{
    if (nStartLine != (size_t)-1) {
        if (!modifiedLines.empty()) {
            ASSERT(modifiedLines[0] == nStartLine);
            if (modifiedLines[0] != nStartLine) {
                return false;
            }
        }
    }
    richTextDataList.Clear();
    if (textView.empty()) {
        return false;
    }
    std::string sFontId = GetCurrentFontId();
    if (sFontId.empty()) {
        return false;
    }
    IFont* pFont = GetIFontInternal(sFontId);
    ASSERT(pFont != nullptr);
    if (pFont == nullptr) {
        return false;
    }
    RichTextData richTextData;
    // Consistent with Windows RichEdit control: do not draw an ellipsis ("...") when the text area is insufficient;
    // clip the overflow directly; the scroll bar (or the control's own horizontal scroll offset) reveals it
    // (Windows RichEdit's ellipsis is off by default and must be explicitly enabled with EM_SETELLIPSISMODE,
    //  and is shown only when the control is inactive)
    richTextData.m_bTextOverflowEllipsis = false;
    // The control supports horizontal scrolling: the drawing cache must include the entire line of text; otherwise newly appearing areas after horizontal scrolling have no drawing data
    richTextData.m_bCacheFullTextWidth = true;
    // Default text attributes
    richTextData.m_textStyle = GetTextStyle();
    // Default text color
    UiColor textColor;
    if (!IsEnabled()) {
        textColor = GetUiColor(GetDisabledTextColor());
    }
    else {
        textColor = GetUiColor(GetTextColor());
    }
    if (textColor.IsEmpty()) {
        textColor = UiColor(UiColors::Black);
    }
    richTextData.m_nTextColorIndex = richTextDataList.m_attrs.AddColor(textColor);
    // Font information of the text
    UiFontEx fontInfo;
    fontInfo.m_fontName = pFont->FontName();
    fontInfo.m_fontSize = pFont->FontSize();
    fontInfo.m_bBold = pFont->IsBold();
    fontInfo.m_bUnderline = pFont->IsUnderline();
    fontInfo.m_bItalic = pFont->IsItalic();
    fontInfo.m_bStrikeOut = pFont->IsStrikeOut();
    richTextData.m_nFontIndex = richTextDataList.m_attrs.AddFont(&fontInfo);

    // Line spacing multiplier
    richTextData.m_fRowSpacingMul = GetRowSpacingMul();
    richTextData.m_fRowSpacingAdd = GetRowSpacingAdd();

    if (nStartLine != (size_t)-1) {
        // Incremental drawing: draw only changed parts
        size_t nLineIndex = 0;
        const size_t nCount = modifiedLines.size();
        richTextDataList.Reserve(nCount);
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            nLineIndex = modifiedLines[nIndex];
            ASSERT(nLineIndex < textView.size());
            if (nLineIndex < textView.size()) {
                ASSERT(!textView[nLineIndex].empty());
                if (!textView[nLineIndex].empty()) {
                    richTextData.m_textView = textView[nLineIndex];
                    richTextDataList.PushBack(richTextData);
                }
            }
            else {
                return false;
            }
        }
    }
    else {
        // Full redraw
        const size_t nCount = textView.size();
        richTextDataList.Reserve(nCount);
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            ASSERT(!textView[nIndex].empty());
            if (!textView[nIndex].empty()) {
                richTextData.m_textView = textView[nIndex];
                richTextDataList.PushBack(richTextData);
            }
        }
    }
    return !richTextDataList.IsEmpty();
}

UiRect RichEdit2::GetRichTextDrawRect() const
{
    return GetTextDrawRect(GetRect());
}

void RichEdit2::NormalizeSingleLineText(std::wstring& text) const
{
    if (IsMultiLine() || text.empty()) {
        return;
    }
    // Single-line mode does not support line breaks: replace "\r\n", "\r", "\n" uniformly with a single space
    // (Consistent with native Windows single-line edit box behavior, avoiding invisible line breaks remaining in text)
    bool bHasNewline = false;
    for (const wchar_t ch : text) {
        if ((ch == L'\r') || (ch == L'\n')) {
            bHasNewline = true;
            break;
        }
    }
    if (!bHasNewline) {
        return;
    }
    std::wstring newText;
    newText.reserve(text.size());
    const size_t nTextCount = text.size();
    for (size_t nIndex = 0; nIndex < nTextCount; ++nIndex) {
        const wchar_t ch = text[nIndex];
        if (ch == L'\r') {
            newText.push_back(L' ');
            // Treat "\r\n" as one line break and replace it with only one space
            if (((nIndex + 1) < nTextCount) && (text[nIndex + 1] == L'\n')) {
                ++nIndex;
            }
        }
        else if (ch == L'\n') {
            newText.push_back(L' ');
        }
        else {
            newText.push_back(ch);
        }
    }
    text.swap(newText);
}

uint8_t RichEdit2::GetDrawAlpha() const
{
    return GetAlpha();
}

void RichEdit2::OnTextRectsChanged()
{
    // Update the caret position
    int32_t nSelStartChar = -1;
    int32_t nSelEndChar = -1;
    GetSel(nSelStartChar, nSelEndChar);
    if (nSelStartChar == nSelEndChar) {
        SetCaretPos(nSelStartChar);
        EnsureCharVisible(nSelStartChar);
    }

    // Update the scroll bar range
    UpdateScrollRange();
}

int32_t RichEdit2::GetTextRowHeight() const
{
    return m_nRowHeight;
}

int32_t RichEdit2::GetTextCaretWidth() const
{
    return m_iCaretWidth;
}

bool RichEdit2::IsTextPasswordMode() const
{
    return IsPasswordMode();
}

UiSize RichEdit2::EstimateText(UiSize szAvailable)
{
    UiSize fixedSize;
    IRender* pRender = nullptr;
    if (GetWindow() != nullptr) {
        pRender = GetWindow()->GetRender();
    }
    if (pRender == nullptr) {
        return fixedSize;
    }

    int32_t nWidth = szAvailable.cx;
    if (GetFixedWidth().IsStretch()) {
        // For stretch type, use the external width
        nWidth = CalcStretchValue(GetFixedWidth(), szAvailable.cx);
    }
    else if (GetFixedWidth().IsInt32()) {
        nWidth = GetFixedWidth().GetInt32();
    }
    else if (GetFixedWidth().IsAuto()) {
        // When width is automatic, do not limit width
        nWidth = GetMaxWidth();
    }

    // Maximum height: unlimited
    int32_t nHeight = INT_MAX;

    UiRect rc;
    rc.left = 0;
    rc.right = rc.left + nWidth;
    rc.top = 0;
    rc.bottom = rc.top + nHeight;

    const UiPadding rcTextPadding = GetTextPadding();
    const UiPadding rcPadding = GetControlPadding();
    if (nWidth != INT_MAX) {
        rc.left += (rcPadding.left + rcTextPadding.left);
        rc.right -= (rcPadding.right + rcTextPadding.right);
    }
    if (nHeight != INT_MAX) {
        rc.top += (rcPadding.top + rcTextPadding.top);
        rc.bottom -= (rcPadding.bottom + rcTextPadding.bottom);
    }
    if (rc.IsEmpty()) {
        return fixedSize;
    }

    // Calculate the area occupied by drawing
    UiRect rect = m_pTextData->EstimateTextDisplayBounds(rc);

    fixedSize.cx = rect.Width();
    if (fixedSize.cx > 0) {
        fixedSize.cx += (rcTextPadding.left + rcTextPadding.right);
        fixedSize.cx += (rcPadding.left + rcPadding.right);
    }

    fixedSize.cy = rect.Height();
    if ((fixedSize.cy == 0) && GetFixedHeight().IsAuto() && (GetTextLength() == 0)) {
        // When text is empty and height is "auto", set height to the row height, consistent with the Windows version
        fixedSize.cy = m_nRowHeight > 0 ? m_nRowHeight : 0;
    }
    if (fixedSize.cy > 0) {
        fixedSize.cy += (rcTextPadding.top + rcTextPadding.bottom);
        fixedSize.cy += (rcPadding.top + rcPadding.bottom);
    }
    return fixedSize;
}

UiRect RichEdit2::GetTextDrawRect(const UiRect& rc) const
{
    UiRect rcAvailable = rc;
    rcAvailable.Deflate(GetTextPadding());
    rcAvailable.Deflate(GetControlPadding());

    // Only subtract the scroll bar's width and height when the scroll bar is actually shown (IsValid),
    // consistent with CalcRequiredSize adding scroll bar dimensions back to the text area,
    // to avoid subtracting one extra column from the text area when a scroll bar is declared but content does not overflow, which would offset centering and similar alignments
    if (!GetScrollBarFloat() && (GetVScrollBar() != nullptr) && GetVScrollBar()->IsValid()) {
        if (IsVScrollBarAtLeft()) {
            rcAvailable.left += GetVScrollBar()->GetFixedWidth().GetInt32();
        }
        else {
            rcAvailable.right -= GetVScrollBar()->GetFixedWidth().GetInt32();
        }
    }
    if (!GetScrollBarFloat() && (GetHScrollBar() != nullptr) && GetHScrollBar()->IsValid()) {
        rcAvailable.bottom -= GetHScrollBar()->GetFixedHeight().GetInt32();
    }
    rcAvailable.Validate();
    return rcAvailable;
}

UiSize64 RichEdit2::CalcRequiredSize(const UiRect& rc, bool bEstimateOnly)
{
    // Calculate child control sizes
    UiSize64 requiredSize = BaseClass::CalcRequiredSize(rc, bEstimateOnly);
    // Child controls beyond the available area are not counted in the control size (text size takes precedence);
    // width and height must be checked independently so height is still processed when width exceeds limits
    if (requiredSize.cx > rc.Width()) {
        requiredSize.cx = 0;
    }
    if (requiredSize.cy > rc.Height()) {
        requiredSize.cy = 0;
    }

    // Evaluate the text area: current control area minus padding minus scroll bar width or height
    UiRect rcAvailable = GetTextDrawRect(rc);
    UiSize szAvailable(rcAvailable.Width(), rcAvailable.Height());

    // Estimate the image area size
    UiSize imageSize = EstimateImage(szAvailable, EstimateImageType::kBoth);
    if (imageSize.cx > rc.Width()) {
        imageSize.cx = 0;
    }
    if (imageSize.cy > rc.Height()) {
        imageSize.cy = 0;
    }

    // Estimate the text area size; the function calculation already includes padding
    UiSize textSize = EstimateText(UiSize(rc.Width(), rc.Height()));
    // The text area must include the scroll bar's width and height (only when the scroll bar is not floating)
    if (!GetScrollBarFloat() && (GetVScrollBar() != nullptr) && GetVScrollBar()->IsValid()) {
        textSize.cx += GetVScrollBar()->GetFixedWidth().GetInt32();
    }
    if (!GetScrollBarFloat() && (GetHScrollBar() != nullptr) && GetHScrollBar()->IsValid()) {
        textSize.cy += GetHScrollBar()->GetFixedHeight().GetInt32();
    }

    UiSize szControlSize;
    szControlSize.cx = std::max(imageSize.cx, textSize.cx);
    szControlSize.cy = std::max(imageSize.cy, textSize.cy);

    // Text size takes precedence; child controls or background image size do not affect whether the control shows a scroll bar
    UiSize64 szSize = requiredSize;
    if (szSize.cx < szControlSize.cx) {
        szSize.cx = szControlSize.cx;
    }
    if (szSize.cy < szControlSize.cy) {
        szSize.cy = szControlSize.cy;
    }
    return szSize;
}

void RichEdit2::Redraw()
{
    m_nSelXPos = -1;
    m_pTextData->ClearDrawRichTextCache();
    Invalidate();
}

void RichEdit2::ClearCacheAndRedraw()
{
    m_pTextData->SetCacheDirty(true);
    Redraw();
    UpdateScrollRange();
}

////////////////////////////////////////////////////////////
bool RichEdit2::OnSetCursor(const EventArgs& msg)
{
    if (m_bUseControlCursor) {
        // Use the cursor set on Control
        return BaseClass::OnSetCursor(msg);
    }
    if (!IsEnabled()) {
        // In disabled state, use the default cursor
        return BaseClass::OnSetCursor(msg);
    }

    SetCursor(IsReadOnly() ? CursorType::kCursorArrow : CursorType::kCursorIBeam);
    return true;
}

bool RichEdit2::ShouldPaintFocusRect() const
{
    // The edit box focus frame is only used to indicate focus gained via TAB; it is not shown after text editing starts
    if (!m_bFocusFromTab) {
        return false;
    }
    return BaseClass::ShouldPaintFocusRect();
}

void RichEdit2::ClearFocusFromTab()
{
    if (m_bFocusFromTab) {
        m_bFocusFromTab = false;
        Invalidate();
    }
}

bool RichEdit2::OnSetFocus(const EventArgs& /*msg*/)
{
    m_bActive = true;
    // Open the IME when focus is gained
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        bool bEnableIME = IsVisible() && !IsReadOnly() && IsEnabled();
        pWindow->NativeWnd()->SetImeOpenStatus(bEnableIME);
        if (bEnableIME) {
            UiRect inputRect = GetRect();
            UiPoint scrollOffset = GetScrollOffsetInScrollBox();
            inputRect.Offset(-scrollOffset.x, -scrollOffset.y);
            pWindow->NativeWnd()->SetTextInputArea(&inputRect, 0);
        }
    }

    // Record focus source: only focus gained via TAB shows the focus frame
    m_bFocusFromTab = (pWindow != nullptr) && pWindow->IsTabFocusChange();

    if ((pWindow != nullptr) && IsVisible() && !IsReadOnly() && IsEnabled()) {
        m_bTextInputMode = true;
    }
    else {
        m_bTextInputMode = false;
    }

    // Set whether to show the caret
    ShowCaret(!HasSelText());

    if (m_bClearButtonEnabled && (m_pClearButton != nullptr) && !IsReadOnly()) {
        m_pClearButton->SetFadeVisible(true);
    }
    if ((m_pShowPasswordButton != nullptr) && IsPasswordMode() && !IsShowPassword()) {
        m_pShowPasswordButton->SetFadeVisible(true);
    }

    // Do not call the base class method
    // Focus visuals are expressed by the focus frame; no longer borrow the Hovered state

    Invalidate();
    return true;
}

bool RichEdit2::OnKillFocus(const EventArgs& msg)
{
    m_bActive = false;
    m_bFocusFromTab = false;
    ShowCaret(false);
    m_bSelAllEver = false;
    if (m_bNoSelOnKillFocus && IsReadOnly() && IsEnabled()) {
        SetSelNone();
    }
    m_bTextInputMode = false;
    // Always clear composition state on focus loss: SDL does not guarantee an "empty composition text" event on focus loss;
    // if composition state remains, after regaining focus PaintCaret will not draw the caret because m_bIsComposition is true.
    m_bIsComposition = false;
    m_strCompositionText.clear();

    if (m_pClearButton != nullptr) {
        m_pClearButton->SetFadeVisible(false);
    }
    if (m_pShowPasswordButton != nullptr) {
        m_pShowPasswordButton->SetFadeVisible(false);
    }
    return BaseClass::OnKillFocus(msg);
}

void RichEdit2::CheckSelAllOnFocus()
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

void RichEdit2::UpdateCompositionText(const EventArgs& msg)
{
#if defined (DUI_BUILD_FOR_SDL)
    // SDL: composition text is passed via event parameters (wParam is text address, lParam is character count)
    if ((msg.wParam != 0) && (msg.lParam > 0)) {
        const wchar_t* pCompositionText = (const wchar_t*)(uintptr_t)msg.wParam;
        m_strCompositionText.assign(pCompositionText, (size_t)msg.lParam);
    }
    else {
        m_strCompositionText.clear();
    }
#elif defined (DUI_BUILD_FOR_WIN)
    // Windows: read the current composition string from the IME context
    UNUSED_VARIABLE(msg);
    m_strCompositionText.clear();
    HWND hWnd = GetWindowHWND();
    if (hWnd != nullptr) {
        HIMC hImc = ::ImmGetContext(hWnd);
        if (hImc != nullptr) {
            const LONG nCompositionBytes = ::ImmGetCompositionStringW(hImc, GCS_COMPSTR, nullptr, 0);
            if (nCompositionBytes > 0) {
                m_strCompositionText.resize((size_t)nCompositionBytes / sizeof(wchar_t));
                ::ImmGetCompositionStringW(hImc, GCS_COMPSTR, &m_strCompositionText[0], nCompositionBytes);
            }
            ::ImmReleaseContext(hWnd, hImc);
        }
    }
#else
    (void)msg;
#endif
    Invalidate();
}

bool RichEdit2::OnImeStartComposition(const EventArgs& msg)
{
    // After the IME starts text input, do not show the focus frame
    ClearFocusFromTab();

    UpdateCompositionText(msg);
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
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

    int32_t xPos = 0;
    int32_t yPos = 0;
    GetCaretPos(xPos, yPos);

    // ImmSetCompositionWindow uses window client coordinates:
    // GetCaretPos returns layout coordinates (already including the control's own position and excluding the control's internal scroll offset),
    // so converting to window client coordinates only requires subtracting the outer scroll container's scroll offset, not adding the control position again
    pt.x = xPos - ptScrollOffset.x;
    pt.y = yPos - ptScrollOffset.y;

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
#elif defined (DUI_BUILD_FOR_SDL)
    // SDL lets the system IME draw the candidate box itself; the framework only needs to sync the candidate box position to the caret.
    // Position calculation is handled uniformly by ShowCaret() (it sets the input area when m_bTextInputMode is true).
    m_bIsComposition = true;
    // During composition, hide the text cursor (PaintCaret does not draw when m_bIsComposition is true),
    // but ShowCaret still needs to run so the candidate box position updates to the current caret.
    ShowCaret(false);
#endif
    return true;
}

bool RichEdit2::OnImeComposition(const EventArgs& msg)
{
    // Update the inline composition text display
    UpdateCompositionText(msg);
#if defined (DUI_BUILD_FOR_SDL)
    // When composition content changes (pinyin candidates grow or are replaced, etc.), the candidate box position must be recalculated.
    // Pass false here to avoid restarting the caret blink timer — the caret should not blink during composition.
    if (m_bIsComposition) {
        ShowCaret(false);
    }
#endif
    return true;
}

bool RichEdit2::OnImeEndComposition(const EventArgs& /*msg*/)
{
    // Composition ended; clear the inline composition text display
    m_strCompositionText.clear();
    Invalidate();
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    m_bIsComposition = false;
#elif defined (DUI_BUILD_FOR_SDL)
    m_bIsComposition = false;
    // During composition the text caret was hidden with ShowCaret(false); restore blinking here.
    // Note: do not call SetTextInputArea(nullptr, 0) to clear the input area here —
    // submitting composition is immediately followed by SDL_EVENT_TEXT_INPUT; after inserting text the caret moves and sets the input area again,
    // so clearing is redundant; cancelling composition does not insert text and the caret does not move, so after clearing the input area stays at a zero rectangle,
    // anchoring the first candidate box of the next composition to the window origin. Input area cleanup is handled by SetImeOpenStatus(false).
    if (m_bActive && !HasSelText()) {
        ShowCaret(true);
    }
#endif
    return true;
}

void RichEdit2::HandleEvent(const EventArgs& msg)
{
    std::weak_ptr<WeakFlag> richEditFlag = GetWeakFlag();
    if (IsDisabledEvents(msg)) {
        // For mouse/keyboard messages, if the control is Disabled, forward them to the parent control
        Box* pParent = GetParent();
        if (pParent != nullptr) {
            pParent->SendEventMsg(msg);
        }
        else {
            BaseClass::HandleEvent(msg);
        }
        return;
    }
    if (msg.eventType == kEventKeyDown) {
        // Intercept the base class KeyDown event and handle it first
        if (OnKeyDown(msg)) {
            return;
        }
    }
    else if (msg.eventType == kEventMouseWheel) {
        bool bCtrlDown = IsKeyDown(msg, ModifierKey::kControl);
        if (bCtrlDown && IsEnableWheelZoom()) {
            // Ctrl + mouse wheel adjusts the zoom ratio
            OnMouseWheel(msg.eventData, bCtrlDown);
            return;
        }
    }
    if (!richEditFlag.expired()) {
        BaseClass::HandleEvent(msg);
    }
}

bool RichEdit2::OnKeyDown(const EventArgs& msg)
{
    // Do not show the focus frame after text editing starts
    ClearFocusFromTab();

    // Implements the various supported shortcuts
    if (msg.vkCode == kVK_SHIFT) {
        // Record the selection start position (this OnKeyDown event keeps firing while Shift is held)
        if (m_nShiftStartIndex == -1) {
            int32_t nSelEnd = 0;
            GetSel(m_nShiftStartIndex, nSelEnd);
        }
    }
    if (msg.vkCode == kVK_CONTROL) {
        // Record the selection start position (this OnKeyDown event keeps firing while Ctrl is held)
        if (m_nCtrlStartIndex == -1) {
            int32_t nSelEnd = 0;
            GetSel(m_nCtrlStartIndex, nSelEnd);
        }
    }
    if (OnCtrlArrowKeyDownScrollView(msg)) {
        return true;
    }
    else if (OnArrowKeyDown(msg)) {
        return true;
    }
    else if ((msg.vkCode == kVK_RETURN) || (msg.vkCode == kVK_TAB) ||
             (msg.vkCode == kVK_DELETE) || (msg.vkCode == kVK_BACK)) {
        // Handle Enter, TAB, Delete, and Backspace in KeyDown
        OnInputChar(msg);
        if (msg.vkCode == kVK_RETURN) {
            // When Enter is not consumed as text input (e.g. single-line mode, want_return=false),
            // pass the key on to upper layers so they can handle default buttons and similar logic
            return CanInputReturn(msg);
        }
        return true;
    }
    else if (msg.vkCode == kVK_ESCAPE) {
        // ESC key
        SendEvent(kEventEsc);
        return true;
    }
    else if ((msg.vkCode == 'A') && IsKeyDown(msg, ModifierKey::kControl)) {
        // Ctrl + A: select all
        SetSelAll();
        return true;
    }
    else if ((msg.vkCode == 'C') && IsKeyDown(msg, ModifierKey::kControl)) {
        // Ctrl + C: copy
        Copy();
        return true;
    }
    else if ((msg.vkCode == kVK_INSERT) && IsKeyDown(msg, ModifierKey::kControl)) {
        // Ctrl + Insert: copy
        Copy();
        return true;
    }
    else if ((msg.vkCode == 'X') && IsKeyDown(msg, ModifierKey::kControl)) {
        // Ctrl + X: cut
        Cut();
        return true;
    }
    else if ((msg.vkCode == 'V') && IsKeyDown(msg, ModifierKey::kControl)) {
        // Ctrl + V: paste
        Paste();
        return true;
    }
    else if ((msg.vkCode == kVK_INSERT) && IsKeyDown(msg, ModifierKey::kShift)) {
        // Shift + Insert: paste
        Paste();
        return true;
    }
    else if ((msg.vkCode == 'Z') && IsKeyDown(msg, ModifierKey::kControl)) {
        // Ctrl + Z: undo
        Undo();
        return true;
    }
    else if ((msg.vkCode == 'Y') && IsKeyDown(msg, ModifierKey::kControl)) {
        // Ctrl + Y: redo
        Redo();
        return true;
    }
    else if ((msg.vkCode == 'W') && IsKeyDown(msg, ModifierKey::kControl)) {
        // Ctrl + W: toggle word wrap
        if (IsMultiLine() && !IsPasswordMode() && IsEnabled()) {
            SetWordWrap(!IsWordWrap());
        }
        return true;
    }
    // Return false for unhandled keys so the key event continues to upper layers and does not swallow window-level shortcuts (F5, Ctrl+F, etc.)
    return false;
}

bool RichEdit2::CanInputReturn(const EventArgs& msg) const
{
    if (IsReadOnly() || !IsEnabled() || IsPasswordMode() || !IsMultiLine()) {
        // Line break input is not supported in read-only, Disabled, password, or single-line modes
        return false;
    }
    const bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
    const bool bCtrlDown = IsKeyDown(msg, ModifierKey::kControl);
    if (bCtrlDown && !bShiftDown) {
        return m_bWantCtrlReturn;
    }
    return m_bWantReturn;
}

bool RichEdit2::OnCtrlArrowKeyDownScrollView(const EventArgs& msg)
{
    bool bCtrlArrowKeyDown = false;
    if (IsKeyDown(msg, ModifierKey::kControl)) {
        if ((msg.vkCode == kVK_DOWN) || (msg.vkCode == kVK_UP) ||
            (msg.vkCode == kVK_NEXT) || (msg.vkCode == kVK_PRIOR) ||
            (msg.vkCode == kVK_HOME) || (msg.vkCode == kVK_END)) {
            bCtrlArrowKeyDown = true;
        }
    }
    if (!bCtrlArrowKeyDown) {
        return false;
    }

    bool bHandled = false;
    if (msg.vkCode == kVK_HOME) {
        //Ctrl + Home
        InternalSetSel(0, 0);
        m_nSelXPos = -1;
        bHandled = true;
    }
    else if (msg.vkCode == kVK_END) {
        //Ctrl + End
        int32_t nTextLen = GetTextLength();
        InternalSetSel(nTextLen, nTextLen);
        m_nSelXPos = -1;
        bHandled = true;
    }
    // Hold Ctrl + arrow keys to trigger ScrollBox functionality
    // Note: Ctrl+Left/Right is not handled here; leave it to OnArrowKeyDown for word-wise caret movement
    const bool bScrollKey = (msg.vkCode == kVK_UP) || (msg.vkCode == kVK_DOWN) ||
                            (msg.vkCode == kVK_PRIOR) || (msg.vkCode == kVK_NEXT) ||
                            (msg.vkCode == kVK_HOME) || (msg.vkCode == kVK_END);
    ScrollBar* pVScrollBar = GetVScrollBar();
    ScrollBar* pHScrollBar = GetHScrollBar();
    if (bScrollKey && (pVScrollBar != nullptr) && pVScrollBar->IsValid() && pVScrollBar->IsEnabled()) {
        bHandled = true;
        switch (msg.vkCode) {
        case kVK_DOWN:
            LineDown(GetLineScrollDeltaValue(true));
            break;
        case kVK_UP:
            LineUp(GetLineScrollDeltaValue(false));
            break;
        case kVK_NEXT:
            PageDown();
            break;
        case kVK_PRIOR:
            PageUp();
            break;
        case kVK_HOME:
            HomeUp();
            break;
        case kVK_END:
            EndDown(false);
            break;
        default:
            break;
        }
    }
    else if (bScrollKey && (pHScrollBar != nullptr) && pHScrollBar->IsValid() && pHScrollBar->IsEnabled()) {
        bHandled = true;
        switch (msg.vkCode) {
        case kVK_DOWN:
            LineRight();
            break;
        case kVK_UP:
            LineLeft();
            break;
        case kVK_NEXT:
            PageRight();
            break;
        case kVK_PRIOR:
            PageLeft();
            break;
        case kVK_HOME:
            HomeLeft();
            break;
        case kVK_END:
            EndRight();
            break;
        default:
            break;
        }
    }
    // Without a scroll bar, do not handle Ctrl + arrow keys; return false to subsequent key handling (e.g. word-wise caret movement)
    return bHandled;
}

bool RichEdit2::OnArrowKeyDown(const EventArgs& msg)
{
    bool bArrowKeyDown = false;
    if ((msg.vkCode == kVK_LEFT) || (msg.vkCode == kVK_RIGHT) ||
        (msg.vkCode == kVK_DOWN) || (msg.vkCode == kVK_UP)    ||
        (msg.vkCode == kVK_NEXT) || (msg.vkCode == kVK_PRIOR) ||
        (msg.vkCode == kVK_HOME) || (msg.vkCode == kVK_END)) {
        bArrowKeyDown = true;
    }
    if (!bArrowKeyDown) {
        return false;
    }
    if (IsNumberOnly() && !IsReadOnly() && IsEnabled() && ((msg.vkCode == kVK_UP) || (msg.vkCode == kVK_DOWN))) {
        // In numeric mode, arrow keys adjust the number value
        if (msg.vkCode == kVK_UP) {
            AdjustTextNumber(GetSpinStep());
        }
        else {
            AdjustTextNumber(-GetSpinStep());
        }
        return true;
    }

    if (msg.vkCode == kVK_LEFT) {
        // Left key
        m_nSelXPos = -1;
        int32_t nSelStartChar = -1;
        int32_t nSelEndChar = -1;
        GetSel(nSelStartChar, nSelEndChar);
        ASSERT(nSelEndChar >= nSelStartChar);

        bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
        bool bCtrlDown = IsKeyDown(msg, ModifierKey::kControl);
        if (bShiftDown && (m_nShiftStartIndex != -1)) {
            // Shift + Left (word movement for Ctrl + Shift + Left)
            if (nSelEndChar <= m_nShiftStartIndex) {
                nSelStartChar = bCtrlDown ? m_pTextData->GetPrevValidWordIndex(nSelStartChar)
                                          : m_pTextData->GetPrevValidCharIndex(nSelStartChar);
                nSelEndChar = m_nShiftStartIndex;
                m_bSelForward = false;
            }
            else {
                nSelStartChar = m_nShiftStartIndex;
                nSelEndChar = bCtrlDown ? m_pTextData->GetPrevValidWordIndex(nSelEndChar)
                                        : m_pTextData->GetPrevValidCharIndex(nSelEndChar);
                m_bSelForward = true;
            }
            InternalSetSel(nSelStartChar, nSelEndChar);
            EnsureCharVisible(nSelStartChar);
        }
        else if (bCtrlDown && (m_nCtrlStartIndex != -1)) {
            // Ctrl + Left
            if (nSelEndChar <= m_nCtrlStartIndex) {
                nSelStartChar = m_pTextData->GetPrevValidWordIndex(nSelStartChar);
                nSelEndChar = m_nCtrlStartIndex;
                m_bSelForward = false;
            }
            else {
                nSelStartChar = m_nCtrlStartIndex;
                nSelEndChar = m_pTextData->GetPrevValidWordIndex(nSelEndChar);
                m_bSelForward = true;
            }
            InternalSetSel(nSelStartChar, nSelEndChar);
            EnsureCharVisible(nSelStartChar);
        }
        else {
            // Left key
            nSelEndChar = m_pTextData->GetPrevValidCharIndex(nSelEndChar);
            InternalSetSel(nSelEndChar, nSelEndChar);
            EnsureCharVisible(nSelEndChar);
            m_bSelForward = true;
        }
    }
    else if (msg.vkCode == kVK_RIGHT) {
        m_nSelXPos = -1;
        // Right key
        int32_t nSelStartChar = -1;
        int32_t nSelEndChar = -1;
        GetSel(nSelStartChar, nSelEndChar);
        ASSERT(nSelEndChar >= nSelStartChar);

        bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
        bool bCtrlDown = IsKeyDown(msg, ModifierKey::kControl);
        if (bShiftDown && (m_nShiftStartIndex != -1)) {
            // Shift + Right (word movement for Ctrl + Shift + Right)
            if (nSelEndChar <= m_nShiftStartIndex) {
                nSelStartChar = bCtrlDown ? m_pTextData->GetNextValidWordIndex(nSelStartChar)
                                          : m_pTextData->GetNextValidCharIndex(nSelStartChar);
                nSelEndChar = m_nShiftStartIndex;
                m_bSelForward = false;
            }
            else {
                nSelStartChar = m_nShiftStartIndex;
                nSelEndChar = bCtrlDown ? m_pTextData->GetNextValidWordIndex(nSelEndChar)
                                        : m_pTextData->GetNextValidCharIndex(nSelEndChar);
                m_bSelForward = true;
            }
            InternalSetSel(nSelStartChar, nSelEndChar);
            EnsureCharVisible(nSelEndChar);
        }
        else if (bCtrlDown && (m_nCtrlStartIndex != -1)) {
            // Ctrl + Right
            if (nSelEndChar <= m_nCtrlStartIndex) {
                nSelStartChar = m_pTextData->GetNextValidWordIndex(nSelStartChar);
                nSelEndChar = m_nCtrlStartIndex;
                m_bSelForward = false;
            }
            else {
                nSelStartChar = m_nCtrlStartIndex;
                nSelEndChar = m_pTextData->GetNextValidWordIndex(nSelEndChar);
                m_bSelForward = true;
            }
            InternalSetSel(nSelStartChar, nSelEndChar);
            EnsureCharVisible(nSelEndChar);
        }
        else {
            // Right key
            nSelEndChar = m_pTextData->GetNextValidCharIndex(nSelEndChar);
            InternalSetSel(nSelEndChar, nSelEndChar);
            EnsureCharVisible(nSelEndChar);
            m_bSelForward = true;
        }
    }
    else if (msg.vkCode == kVK_DOWN) {
        // Down key
        int32_t nSelStartChar = -1;
        int32_t nSelEndChar = -1;
        GetSel(nSelStartChar, nSelEndChar);
        ASSERT(nSelEndChar >= nSelStartChar);

        // Reference visual line: if the caret is shown at the end of the previous visual line, use that line's last character as reference
        int32_t nRefIndex = nSelEndChar;
        UiPoint ptCaret;
        if ((m_nCaretRowEndIndex == nSelEndChar) && (nSelEndChar > 0)) {
            nRefIndex = m_pTextData->GetPrevValidCharIndex(nSelEndChar);
            ptCaret = m_pTextData->CaretPosFromVisualRowEnd(nSelEndChar);
        }
        else {
            ptCaret = PosFromChar(nSelEndChar);
        }
        if (m_nSelXPos == -1) {
            m_nSelXPos = ptCaret.x;
        }
        // Move to the next visual line (use the actual rectangle of this line to avoid failing to move when line heights differ)
        const UiRect rcRow = m_pTextData->GetCharRowRect(nRefIndex);
        UiPoint pt(m_nSelXPos, rcRow.bottom);
        bool bAtRowEnd = false;
        nSelEndChar = CharFromLayoutPos(pt, bAtRowEnd);

        bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
        if (bShiftDown) {
            // Shift + Down
            InternalSetSel(nSelStartChar, nSelEndChar);
        }
        else {
            InternalSetSel(nSelEndChar, nSelEndChar);
        }
        UpdateCaretRowEndAffinity(nSelEndChar, bAtRowEnd);
        EnsureCharVisible(nSelEndChar);
        m_bSelForward = true;
    }
    else if (msg.vkCode == kVK_UP) {
        // Up key
        int32_t nSelStartChar = -1;
        int32_t nSelEndChar = -1;
        GetSel(nSelStartChar, nSelEndChar);
        ASSERT(nSelEndChar >= nSelStartChar);

        // Reference visual line: if the caret is shown at the end of the previous visual line, use that line's last character as reference
        int32_t nRefIndex = nSelStartChar;
        UiPoint ptCaret;
        if ((m_nCaretRowEndIndex == nSelStartChar) && (nSelStartChar > 0)) {
            nRefIndex = m_pTextData->GetPrevValidCharIndex(nSelStartChar);
            ptCaret = m_pTextData->CaretPosFromVisualRowEnd(nSelStartChar);
        }
        else {
            ptCaret = PosFromChar(nSelStartChar);
        }
        if (m_nSelXPos == -1) {
            m_nSelXPos = ptCaret.x;
        }
        // Move to the previous visual line (use the actual rectangle of this line to avoid failing to move when line heights differ)
        const UiRect rcRow = m_pTextData->GetCharRowRect(nRefIndex);
        UiPoint pt(m_nSelXPos, rcRow.top - 1);
        bool bAtRowEnd = false;
        nSelStartChar = CharFromLayoutPos(pt, bAtRowEnd);

        bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
        if (bShiftDown) {
            // Shift + Up
            InternalSetSel(nSelStartChar, nSelEndChar);
        }
        else {
            InternalSetSel(nSelStartChar, nSelStartChar);
        }
        UpdateCaretRowEndAffinity(nSelStartChar, bAtRowEnd);
        EnsureCharVisible(nSelStartChar);
        m_bSelForward = false;
    }
    else if (msg.vkCode == kVK_NEXT) {
        // PageDown key
        int32_t nPageHeight = GetPageScrollDeltaValue(true);
        ASSERT(nPageHeight > 0);

        int32_t nSelStartChar = -1;
        int32_t nSelEndChar = -1;
        GetSel(nSelStartChar, nSelEndChar);
        ASSERT(nSelEndChar >= nSelStartChar);

        // Reference visual line: if the caret is shown at the end of the previous visual line, use that line's last character as reference
        int32_t nRefIndex = nSelEndChar;
        UiPoint ptCaret;
        if ((m_nCaretRowEndIndex == nSelEndChar) && (nSelEndChar > 0)) {
            nRefIndex = m_pTextData->GetPrevValidCharIndex(nSelEndChar);
            ptCaret = m_pTextData->CaretPosFromVisualRowEnd(nSelEndChar);
        }
        else {
            ptCaret = PosFromChar(nSelEndChar);
        }
        if (m_nSelXPos == -1) {
            m_nSelXPos = ptCaret.x;
        }
        const UiRect rcRow = m_pTextData->GetCharRowRect(nRefIndex);
        UiPoint pt(m_nSelXPos, rcRow.top + nPageHeight);
        bool bAtRowEnd = false;
        const int32_t nTextLength = GetTextLength();
        if ((nTextLength > 0) && (pt.y >= m_pTextData->GetCharRowRect(nTextLength - 1).bottom)) {
            // When the page-down target position exceeds the end of text, place the caret at the end of text (after the last character)
            nSelEndChar = nTextLength;
        }
        else {
            nSelEndChar = CharFromLayoutPos(pt, bAtRowEnd);
        }

        bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
        if (bShiftDown) {
            // Shift + PageDown
            InternalSetSel(nSelStartChar, nSelEndChar);
        }
        else {
            InternalSetSel(nSelEndChar, nSelEndChar);
        }
        UpdateCaretRowEndAffinity(nSelEndChar, bAtRowEnd);
        EnsureCharVisible(nSelEndChar);
        m_bSelForward = true;
    }
    else if (msg.vkCode == kVK_PRIOR) {
        // PageUp key
        int32_t nPageHeight = GetPageScrollDeltaValue(false);
        ASSERT(nPageHeight > 0);

        int32_t nSelStartChar = -1;
        int32_t nSelEndChar = -1;
        GetSel(nSelStartChar, nSelEndChar);
        ASSERT(nSelEndChar >= nSelStartChar);

        // Reference visual line: if the caret is shown at the end of the previous visual line, use that line's last character as reference
        int32_t nRefIndex = nSelStartChar;
        UiPoint ptCaret;
        if ((m_nCaretRowEndIndex == nSelStartChar) && (nSelStartChar > 0)) {
            nRefIndex = m_pTextData->GetPrevValidCharIndex(nSelStartChar);
            ptCaret = m_pTextData->CaretPosFromVisualRowEnd(nSelStartChar);
        }
        else {
            ptCaret = PosFromChar(nSelStartChar);
        }
        if (m_nSelXPos == -1) {
            m_nSelXPos = ptCaret.x;
        }
        const UiRect rcRow = m_pTextData->GetCharRowRect(nRefIndex);
        UiPoint pt(m_nSelXPos, rcRow.top - nPageHeight);
        bool bAtRowEnd = false;
        if (pt.y < m_pTextData->GetCharRowRect(0).top) {
            // When the page-up target position exceeds the start of text, place the caret at the start of text (before the first character)
            nSelStartChar = 0;
        }
        else {
            nSelStartChar = CharFromLayoutPos(pt, bAtRowEnd);
        }
        bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
        if (bShiftDown) {
            // Shift + PageUp
            InternalSetSel(nSelStartChar, nSelEndChar);
        }
        else {
            InternalSetSel(nSelStartChar, nSelStartChar);
        }
        UpdateCaretRowEndAffinity(nSelStartChar, bAtRowEnd);
        EnsureCharVisible(nSelStartChar);
        m_bSelForward = false;
    }
    else if (msg.vkCode == kVK_HOME) {
        m_nSelXPos = -1;
        // HOME key
        int32_t nSelStartChar = -1;
        int32_t nSelEndChar = -1;
        GetSel(nSelStartChar, nSelEndChar);
        ASSERT(nSelEndChar >= nSelStartChar);

        // Get the visual line's start index (if the caret is shown at the end of the previous visual line, use that line's last character as reference)
        auto getVisualRowStart = [this](int32_t nCharIndex) {
            if ((m_nCaretRowEndIndex == nCharIndex) && (nCharIndex > 0)) {
                nCharIndex = m_pTextData->GetPrevValidCharIndex(nCharIndex);
            }
            return m_pTextData->GetVisualRowStartCharIndex(nCharIndex);
        };

        bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
        if (bShiftDown && (m_nShiftStartIndex != -1)) {
            // Shift + Home
            int32_t nShiftRowStartIndex = getVisualRowStart(m_nShiftStartIndex);
            int32_t nRowStartIndex = getVisualRowStart(nSelStartChar);
            int32_t nRowStartIndex2 = getVisualRowStart(nSelEndChar);
            if (nRowStartIndex == nRowStartIndex2) {
                // On the same line; no need to distinguish operation direction
                if (nShiftRowStartIndex == nRowStartIndex) {
                    InternalSetSel(nRowStartIndex, m_nShiftStartIndex);
                }
                else {
                    InternalSetSel(nRowStartIndex, nSelEndChar);
                }
                EnsureCharVisible(nRowStartIndex);
            }
            else {
                // On different lines
                if (m_bSelForward) {
                    // Direction: forward
                    nSelEndChar = getVisualRowStart(nSelEndChar);
                    InternalSetSel(nSelStartChar, nSelEndChar);
                }
                else {
                    // Direction: backward
                    nSelStartChar = getVisualRowStart(nSelStartChar);
                    InternalSetSel(nSelStartChar, nSelEndChar);
                }
                EnsureCharVisible(nSelStartChar);
            }
        }
        else {
            // Home key
            nSelStartChar = getVisualRowStart(nSelStartChar);
            InternalSetSel(nSelStartChar, nSelStartChar);
            EnsureCharVisible(nSelStartChar);
            m_bSelForward = true;
        }
    }
    else if (msg.vkCode == kVK_END) {
        m_nSelXPos = -1;
        // END key
        int32_t nSelStartChar = -1;
        int32_t nSelEndChar = -1;
        GetSel(nSelStartChar, nSelEndChar);
        ASSERT(nSelEndChar >= nSelStartChar);

        // Get the visual line's end index (if the caret is shown at the end of the previous visual line, use that line's last character as reference)
        auto getVisualRowEnd = [this](int32_t nCharIndex) {
            if ((m_nCaretRowEndIndex == nCharIndex) && (nCharIndex > 0)) {
                nCharIndex = m_pTextData->GetPrevValidCharIndex(nCharIndex);
            }
            return m_pTextData->GetVisualRowEndCharIndex(nCharIndex);
        };

        bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
        if (bShiftDown && (m_nShiftStartIndex != -1)) {
            // Shift + End
            int32_t nShiftRowEndIndex = getVisualRowEnd(m_nShiftStartIndex);
            int32_t nRowEndIndex = getVisualRowEnd(nSelStartChar);
            int32_t nRowEndIndex2 = getVisualRowEnd(nSelEndChar);
            if (nRowEndIndex == nRowEndIndex2) {
                // On the same line; no need to distinguish operation direction
                if (nShiftRowEndIndex == nRowEndIndex) {
                    InternalSetSel(m_nShiftStartIndex, nRowEndIndex);
                }
                else {
                    InternalSetSel(nSelStartChar, nRowEndIndex);
                }
                UpdateCaretRowEndAffinity(nRowEndIndex, true);
                EnsureCharVisible(nRowEndIndex);
            }
            else {
                // On different lines
                if (m_bSelForward) {
                    // Direction: forward
                    nSelEndChar = getVisualRowEnd(nSelEndChar);
                    InternalSetSel(nSelStartChar, nSelEndChar);
                    UpdateCaretRowEndAffinity(nSelEndChar, true);
                }
                else {
                    // Direction: backward
                    nSelStartChar = getVisualRowEnd(nSelStartChar);
                    InternalSetSel(nSelStartChar, nSelEndChar);
                }
                EnsureCharVisible(nSelEndChar);
            }
        }
        else {
            // End key
            nSelEndChar = getVisualRowEnd(nSelEndChar);
            InternalSetSel(nSelEndChar, nSelEndChar);
            UpdateCaretRowEndAffinity(nSelEndChar, true);
            EnsureCharVisible(nSelEndChar);
            m_bSelForward = true;
        }
    }
    return true;
}

int32_t RichEdit2::GetLineScrollDeltaValue(bool bLineDown) const
{
    int32_t nLineDeltaValue = DUI_NOSET_VALUE;
    if (m_nRowHeight > 0) {
        nLineDeltaValue = m_nRowHeight;
        UiSize64 scrollPos = GetScrollPos();
        if ((scrollPos.cy % nLineDeltaValue) != 0) {
            // Ensure alignment by line
            if (bLineDown) {
                nLineDeltaValue = nLineDeltaValue - (scrollPos.cy % nLineDeltaValue);
            }
            else {
                nLineDeltaValue = scrollPos.cy % nLineDeltaValue;
            }
        }
    }
    return nLineDeltaValue;
}

int32_t RichEdit2::GetPageScrollDeltaValue(bool bPageDown) const
{
    UiRect rcDrawRect = GetTextDrawRect(GetRect());
    int32_t nPageDeltaValue = rcDrawRect.Height();
    // Align by line
    if (m_nRowHeight > 0) {
        UiSize64 scrollPos = GetScrollPos();
        if ((scrollPos.cy % m_nRowHeight) != 0) {
            // Ensure alignment by line
            if (bPageDown) {
                nPageDeltaValue = nPageDeltaValue - (scrollPos.cy % m_nRowHeight);
            }
            else {
                nPageDeltaValue += scrollPos.cy % m_nRowHeight;
                nPageDeltaValue -= m_nRowHeight;
            }
            if (nPageDeltaValue <= 0) {
                nPageDeltaValue = rcDrawRect.Height();
            }
        }
    }
    return nPageDeltaValue;
}

void RichEdit2::CheckKeyDownStartIndex(const EventArgs& msg)
{
    if ((m_nShiftStartIndex != -1) && !IsKeyDown(msg, ModifierKey::kShift)) {
        // Restore the selection start position
        m_nShiftStartIndex = -1;
    }
    else if ((m_nCtrlStartIndex != -1) && !IsKeyDown(msg, ModifierKey::kControl)) {
        // Restore the selection start position
        m_nCtrlStartIndex = -1;
    }
}

bool RichEdit2::OnKeyUp(const EventArgs& msg)
{
    CheckKeyDownStartIndex(msg);
    return BaseClass::OnKeyUp(msg);
}

bool RichEdit2::OnChar(const EventArgs& msg)
{
    // Do not show the focus frame after text editing starts
    ClearFocusFromTab();

    // Input a character
    OnInputChar(msg);
    return true;
}

bool RichEdit2::ButtonDown(const EventArgs& msg)
{
    // Do not show the focus frame after clicking the edit box with the mouse
    ClearFocusFromTab();

    bool bRet = BaseClass::ButtonDown(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }

    // Record the mouse-down position to detect text drag-out
    m_bDraggingOutMouseDown = false;
    const bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
    // Shift-click or triple-click adjusts text selection and must not trigger "drag text outside" operations
    if (!bShiftDown && !IsTripleClick(msg.ptMouse, false)) {
        CheckDragOutStart(msg.ptMouse);
    }

    if (!m_bDraggingOutMouseDown) {
        // On mouse click, check key state (because when holding Shift/Ctrl, if a key combination is pressed the Up message for Shift/Ctrl may be lost, leaving stale state)
        CheckKeyDownStartIndex(msg);

        // Handle mouse-down event and record state
        OnLButtonDown(msg.ptMouse, msg.GetSender(), bShiftDown);
    }
    return bRet;
}

bool RichEdit2::ButtonUp(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonUp(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    OnLButtonUp(msg.ptMouse, msg.GetSender());
    if (m_bDraggingOutMouseDown) {
        // Adjust the caret position to the mouse click position
        bool bAtRowEnd = false;
        int32_t nCharPosIndex = CharFromPos(msg.ptMouse, bAtRowEnd);
        InternalSetSel(nCharPosIndex, nCharPosIndex);
        UpdateCaretRowEndAffinity(nCharPosIndex, bAtRowEnd);
        m_bDraggingOutMouseDown = false;
    }
    return bRet;
}

bool RichEdit2::ButtonDoubleClick(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonDoubleClick(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    OnLButtonDoubleClick(msg.ptMouse, msg.GetSender());
    m_bDraggingOutMouseDown = false;
    return bRet;
}

bool RichEdit2::RButtonDown(const EventArgs& msg)
{
    bool bRet = BaseClass::RButtonDown(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    OnRButtonDown(msg.ptMouse, msg.GetSender());
    m_bDraggingOutMouseDown = false;
    return bRet;
}

bool RichEdit2::RButtonUp(const EventArgs& msg)
{
    bool bRet = BaseClass::RButtonUp(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    OnRButtonUp(msg.ptMouse, msg.GetSender());
    return bRet;
}

bool RichEdit2::MouseMove(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseMove(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }

    if (IsEnableDragOut() && m_bDraggingOutMouseDown) {
        // Detect drag-and-drop operations
        CheckDoDragDrop(msg.ptMouse);
    }
    else {
        // Detect mouse frame selection (select text by holding the mouse and sliding)
        OnMouseMove(msg.ptMouse, msg.GetSender());
    }
    return bRet;
}

bool RichEdit2::MouseWheel(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseWheel(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    OnMouseWheel(msg.eventData, IsKeyDown(msg, ModifierKey::kControl));
    return bRet;
}

bool RichEdit2::OnWindowKillFocus(const EventArgs& msg)
{
    bool bRet = BaseClass::OnWindowKillFocus(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    OnWindowKillFocus();
    return bRet;
}

bool RichEdit2::IsTripleClick(const UiPoint& ptMouse, bool bReset)
{
    if (m_nLastDoubleClickTime == 0) {
        return false;
    }
    int32_t nDx = ptMouse.x - m_ptLastDoubleClick.x;
    int32_t nDy = ptMouse.y - m_ptLastDoubleClick.y;
    if (nDx < 0) {
        nDx = -nDx;
    }
    if (nDy < 0) {
        nDy = -nDy;
    }
    const uint64_t nNowTime = GetCurrentTimeMilliSeconds();
    const bool bTripleClick = (nNowTime >= m_nLastDoubleClickTime) &&
                              ((nNowTime - m_nLastDoubleClickTime) <= 500) &&
                              (nDx <= 3) && (nDy <= 3);
    if (bTripleClick && bReset) {
        m_nLastDoubleClickTime = 0;
    }
    return bTripleClick;
}

void RichEdit2::OnLButtonDown(const UiPoint& ptMouse, Control* pSender, bool bShiftDown)
{
    if (m_bInMouseMove) {
        m_bInMouseMove = false;
        Invalidate();
    }
    m_bMouseDownInView = (pSender == this) ? true : false;
    m_bMouseDown = true;
    m_pMouseSender = pSender;
    UiSize64 scrollPos = GetScrollPos();
    m_ptMouseDown.cx = ptMouse.x + scrollPos.cx;
    m_ptMouseDown.cy = ptMouse.y + scrollPos.cy;

    // Adjust the caret position to the mouse click position
    bool bAtRowEnd = false;
    int32_t nCharPosIndex = CharFromPos(ptMouse, bAtRowEnd);
    // Detect triple-click: if the interval from the last double-click is short enough and the click position is close, treat it as a triple-click
    if (IsTripleClick(ptMouse, true)) {
        if (IsMultiLine()) {
            // Multi-line mode: select the current paragraph (one line separated by newline)
            int32_t nRowStartIndex = m_pTextData->GetRowStartCharIndex(nCharPosIndex);
            int32_t nRowEndIndex = m_pTextData->GetRowEndCharIndex(nCharPosIndex) + 1;
            const int32_t nTextLength = GetTextLength();
            if (nRowEndIndex > nTextLength) {
                nRowEndIndex = nTextLength;
            }
            if (nRowStartIndex < nRowEndIndex) {
                InternalSetSel(nRowStartIndex, nRowEndIndex);
            }
        }
        else {
            // Single-line mode: select all text
            SetSelAll();
        }
        m_nSelXPos = -1;
        return;
    }
    if (bShiftDown && (m_nShiftStartIndex != -1)) {
        // While Shift is held, select the range relative to the original anchor
        InternalSetSel(m_nShiftStartIndex, nCharPosIndex);
        m_bSelForward = (nCharPosIndex >= m_nShiftStartIndex) ? true : false;
        if (m_bSelForward) {
            UpdateCaretRowEndAffinity(nCharPosIndex, bAtRowEnd);
        }
    }
    else {
        InternalSetSel(nCharPosIndex, nCharPosIndex);
        m_bSelForward = true;
        UpdateCaretRowEndAffinity(nCharPosIndex, bAtRowEnd);
    }
    m_nSelXPos = -1;

    CheckSelAllOnFocus();
}

void RichEdit2::OnLButtonUp(const UiPoint& /*ptMouse*/, Control* /*pSender*/)
{
    if (m_bInMouseMove) {
        m_bInMouseMove = false;
        Invalidate();
    }
    m_bMouseDownInView = false;
    m_bMouseDown = false;
    m_pMouseSender = nullptr;
}

void RichEdit2::OnLButtonDoubleClick(const UiPoint& ptMouse, Control* /*pSender*/)
{
    // Record the time and position of this double-click for detecting subsequent triple-clicks
    m_nLastDoubleClickTime = GetCurrentTimeMilliSeconds();
    m_ptLastDoubleClick = ptMouse;

    if (IsReadOnly()) {
        // In read-only mode, double-click selects all text
        SetSelAll();
    }
    else {
        // In non-read-only mode, select the word
        bool bAtRowEnd = false;
        int32_t nCharPosIndex = CharFromPos(ptMouse, bAtRowEnd);
        if (bAtRowEnd && (nCharPosIndex > 0) && m_pTextData->IsSoftWrapRowStartCharIndex(nCharPosIndex)) {
            // If the click position is at the end of a soft-wrapped line, treat it as the last character of this visual line
            nCharPosIndex = m_pTextData->GetPrevValidCharIndex(nCharPosIndex);
        }
        int32_t nWordStartIndex = 0;
        int32_t nWordEndIndex = 0;
        if (m_pTextData->GetCurrentWordIndex(nCharPosIndex, nWordStartIndex, nWordEndIndex)) {
            InternalSetSel(nWordStartIndex, nWordEndIndex);
            m_nSelXPos = -1;
        }
    }
}

void RichEdit2::OnRButtonDown(const UiPoint& ptMouse, Control* pSender)
{
    if (m_bInMouseMove) {
        m_bInMouseMove = false;
        Invalidate();
    }
    m_bMouseDownInView = (pSender == this) ? true : false;
    m_bRMouseDown = true;
    m_pMouseSender = pSender;
    UiSize64 scrollPos = GetScrollPos();
    m_ptMouseDown.cx = ptMouse.x + scrollPos.cx;
    m_ptMouseDown.cy = ptMouse.y + scrollPos.cy;

    if (!HasSelText()) {
        // Adjust the caret position to the mouse click position
        bool bAtRowEnd = false;
        int32_t nCharPosIndex = CharFromPos(ptMouse, bAtRowEnd);
        InternalSetSel(nCharPosIndex, nCharPosIndex);
        UpdateCaretRowEndAffinity(nCharPosIndex, bAtRowEnd);
        m_nSelXPos = -1;
    }

    CheckSelAllOnFocus();
}

void RichEdit2::OnRButtonUp(const UiPoint& /*ptMouse*/, Control* /*pSender*/)
{
    if (m_bInMouseMove) {
        m_bInMouseMove = false;
        Invalidate();
    }
    m_bMouseDownInView = false;
    m_bRMouseDown = false;
    m_pMouseSender = nullptr;
}

void RichEdit2::OnMouseMove(const UiPoint& ptMouse, Control* pSender)
{
    if ((m_bMouseDown || m_bRMouseDown) &&
        (pSender != nullptr) &&
        (m_pMouseSender == pSender) && pSender->IsMouseFocused()) {
        UiSize64 scrollPos = GetScrollPos();
        m_ptMouseMove.cx = ptMouse.x + scrollPos.cx;
        m_ptMouseMove.cy = ptMouse.y + scrollPos.cy;

        // Only start drag selection after the mouse moves beyond the specified pixel count, to avoid treating a normal click as frame selection
        constexpr const int32_t minPt = 8;
        if (!m_bInMouseMove) {
            if ((std::abs(m_ptMouseMove.cx - m_ptMouseDown.cx) > minPt) ||
                (std::abs(m_ptMouseMove.cy - m_ptMouseDown.cy) > minPt)) {
                // Start frame selection
                m_bInMouseMove = true;
                OnCheckScrollView();
            }
        }
        else {
            // Scroll the view as needed and update the mouse position after scrolling
            OnCheckScrollView();
        }
    }
    else if (m_bInMouseMove) {
        m_bInMouseMove = false;
        Invalidate();
    }
}

void RichEdit2::OnMouseWheel(int32_t wheelDelta, bool bCtrlDown)
{
    if (bCtrlDown && IsEnableWheelZoom()) {
        bool bZoomIn = wheelDelta > 0 ? true : false;
        uint32_t nZoomPercent = GetNextZoomPercent(GetZoomPercent(), bZoomIn);
        SetZoomPercent(nZoomPercent);
    }
}

uint32_t RichEdit2::GetNextZoomPercent(uint32_t nOldZoomPercent, bool bZoomIn) const
{
    // Set zoom ratio via table lookup (zoom in and out can return to the original ratio)
    // Build the zoom ratio table only once: the old implementation rebuilt a std::vector on every call and used insert(begin), causing O(n²)
    static const std::vector<uint32_t> zoomPercentList = []() {
        std::vector<uint32_t> zoomPercentDownList;
        uint32_t nZoomPercent = 100;
        while (nZoomPercent > 1) {
            nZoomPercent = (uint32_t)(nZoomPercent * 0.90f);
            zoomPercentDownList.push_back(nZoomPercent);
        }
        std::vector<uint32_t> percentList;
        percentList.reserve(zoomPercentDownList.size() + 32);
        percentList.assign(zoomPercentDownList.rbegin(), zoomPercentDownList.rend());
        nZoomPercent = 100;
        while (nZoomPercent < MAX_ZOOM_PERCENT) {
            percentList.push_back(nZoomPercent);
            nZoomPercent = (uint32_t)(nZoomPercent * 1.10f);
        }
        percentList.push_back(MAX_ZOOM_PERCENT);
        return percentList;
    }();

    bool bFound = false;
    uint32_t nZoomPercent = nOldZoomPercent;
    const size_t nPercentCount = zoomPercentList.size();
    for (size_t nPercentIndex = 0; nPercentIndex < nPercentCount; ++nPercentIndex) {
        if ((zoomPercentList[nPercentIndex] > nZoomPercent) || (nPercentIndex == (nPercentCount - 1))) {
            if (nPercentIndex <= 1) {
                size_t nCurrentIndex = 0;// Currently the first element
                if (bZoomIn) {
                    // Zoom in
                    nZoomPercent = zoomPercentList[nCurrentIndex + 1];
                }
                else {
                    // Zoom out (already at minimum; cannot zoom out further)
                    nZoomPercent = zoomPercentList[nCurrentIndex];
                }
            }
            else if (zoomPercentList[nPercentIndex] > nZoomPercent) {
                size_t nCurrentIndex = nPercentIndex - 1;// Middle element
                if (bZoomIn) {
                    // Zoom in
                    nZoomPercent = zoomPercentList[nCurrentIndex + 1];
                }
                else {
                    // Zoom out
                    nZoomPercent = zoomPercentList[nCurrentIndex - 1];
                }
            }
            else if (nPercentIndex == (nPercentCount - 1)) {
                size_t nCurrentIndex = nPercentCount - 1;// Currently the last element
                if (bZoomIn) {
                    // Zoom in (already at maximum; cannot zoom in further)
                    nZoomPercent = zoomPercentList[nCurrentIndex];
                }
                else {
                    // Zoom out
                    nZoomPercent = zoomPercentList[nCurrentIndex - 1];
                }
            }
            bFound = true;
            break;
        }
    }

    if (!bFound) {
        // If the table lookup yields no result, scale proportionally to zoom in or out
        if (bZoomIn) {
            // Zoom in
            nZoomPercent = (uint32_t)(nZoomPercent * 1.10f);
            if (nZoomPercent == nOldZoomPercent) {
                // Avoid failing to zoom in when the value is too small
                ++nZoomPercent;
            }
        }
        else {
            // Zoom out
            nZoomPercent = (uint32_t)(nZoomPercent * 0.91f);
        }
    }
    if (nZoomPercent < 1) {
        nZoomPercent = 1;
    }
    return nZoomPercent;
}

void RichEdit2::OnWindowKillFocus()
{
    if (m_bInMouseMove) {
        Invalidate();
    }
    m_bMouseDownInView = false;
    m_bMouseDown = false;
    m_bRMouseDown = false;
    m_bInMouseMove = false;
    m_pMouseSender = nullptr;
}

void RichEdit2::OnCheckScrollView()
{
    if (!m_bInMouseMove) {
        // Cancel the timer
        m_scrollViewFlag.Cancel();
        return;
    }
    bool bScrollView = false;
    const UiSize64 scrollPos = GetScrollPos();
    UiSize64 pt = m_ptMouseMove;
    pt.cx -= scrollPos.cx;
    pt.cy -= scrollPos.cy;
    const UiSize64 ptMouseMove = pt; // Record the original value

    if (m_bInMouseMove) {
        int32_t nHScrollValue = DUI_NOSET_VALUE;
        int32_t nVScrollValue = DUI_NOSET_VALUE;
        UiRect viewRect = GetRect();
        if (pt.cx <= viewRect.left) {
            // Scroll the view left
            LineLeft(nHScrollValue);
            bScrollView = true;
        }
        else if (pt.cx >= viewRect.right) {
            // Scroll the view right
            LineRight(nHScrollValue);
            bScrollView = true;
        }
        if (pt.cy <= viewRect.top) {
            // Scroll the view up
            LineUp(nVScrollValue);
            bScrollView = true;
        }
        else if (pt.cy >= viewRect.bottom) {
            // Scroll the view down
            LineDown(nVScrollValue);
            bScrollView = true;
        }
    }

    if (bScrollView) {
        UiSize64 scrollPosNew = GetScrollPos();
        if (scrollPos != scrollPosNew) {
            // Update the mouse position
            m_ptMouseMove.cx = ptMouseMove.cx + scrollPosNew.cx;
            m_ptMouseMove.cy = ptMouseMove.cy + scrollPosNew.cy;
        }

        // Start the timer
        m_scrollViewFlag.Cancel();
        GlobalManager::Instance().Timer().AddTimer(m_scrollViewFlag.GetWeakFlag(),
                                                   UiBind(&RichEdit2::OnCheckScrollView, this),
                                                   50, 1); // Execute only once
    }
    else {
        // Cancel the timer
        m_scrollViewFlag.Cancel();
    }

    OnFrameSelection(m_ptMouseDown, m_ptMouseMove);
}

void RichEdit2::OnFrameSelection(UiSize64 ptMouseDown64, UiSize64 ptMouseMove64)
{
    const UiSize64 scrollPos = GetScrollPos();// Used to restore the coordinate system of the character drawing area
    UiPoint ptMouseDown;
    ptMouseDown.x = ui::TruncateToInt32(ptMouseDown64.cx - scrollPos.cx);
    ptMouseDown.y = ui::TruncateToInt32(ptMouseDown64.cy - scrollPos.cy);

    UiPoint ptMouseMove;
    ptMouseMove.x = ui::TruncateToInt32(ptMouseMove64.cx - scrollPos.cx);
    ptMouseMove.y = ui::TruncateToInt32(ptMouseMove64.cy - scrollPos.cy);

    // Trigger a redraw without recalculating
    Invalidate();

    bool bStartAtRowEnd = false;
    bool bEndAtRowEnd = false;
    int32_t nStart = CharFromPos(ptMouseDown, bStartAtRowEnd);
    int32_t nEnd = CharFromPos(ptMouseMove, bEndAtRowEnd);
    m_bSelForward = nEnd >= nStart ? true : false;

    InternalSetSel(nStart, nEnd);
    if (m_bSelForward) {
        UpdateCaretRowEndAffinity(nEnd, bEndAtRowEnd);
    }
    else {
        UpdateCaretRowEndAffinity(nStart, bStartAtRowEnd);
    }
    m_nSelXPos = -1;
}

void RichEdit2::UpdateScrollRange()
{
    // Done through the base class SetPos
    SetPos(GetPos());
}

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
/** Gets an input character (Windows API implementation part)
*/
std::wstring RichEdit2::GetInputTextW(UINT uMsg, WPARAM wParam)
{
    ASSERT((uMsg == WM_CHAR) || (uMsg == WM_UNICHAR));
    std::wstring text;
    if ((uMsg != WM_CHAR) && (uMsg != WM_UNICHAR)) {
        return text;
    }
    // Filter: all other 0~31 control characters + DEL
    if (wParam <= 0x1F || wParam == 0x7F) {
#ifdef DUI_UNICODE
        m_chHighSurrogate = L'\0';
#else
        m_pendingChars.clear();
        m_dwLastCharTime = 0;
#endif
        return text;
    }

    if (uMsg == WM_UNICHAR) {
        text = (std::wstring::value_type)wParam;
        return text;
    }

#ifdef DUI_UNICODE
    // Windows API mode: one character at a time
    if (IS_HIGH_SURROGATE(wParam)) {
        m_chHighSurrogate = (WCHAR)wParam;
    }
    else {
        WCHAR utf16[3];
        utf16[0] = m_chHighSurrogate ? m_chHighSurrogate : (WCHAR)wParam;
        utf16[1] = m_chHighSurrogate ? (WCHAR)wParam : L'\0';
        utf16[2] = L'\0';
        text = utf16;
        m_chHighSurrogate = L'\0';
    }
#else
    // MBCS mode: supports only 1-byte and 2-byte text input; 4-byte text input is not supported
    bool bHandled = false;
    if (m_pendingChars.empty()) {
        if (IsDBCSLeadByte((BYTE)wParam)) {
            m_pendingChars.push_back((BYTE)wParam);
            bHandled = true;
        }
    }
    else {
        if (m_pendingChars.size() == 1) {
            BYTE chMBCS[8] = { m_pendingChars.front(), (BYTE)wParam, 0, };
            std::wstring::value_type chWideChar[4] = { 0, };
            ::MultiByteToWideChar(CP_ACP, 0, (const char*)chMBCS, 2, chWideChar, 4);
            if (chWideChar[0] != 0) {
                text = chWideChar;// Got the text content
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
    if (!bHandled) {
        BYTE chMBCS[8] = { (BYTE)wParam, 0, 0, };
        std::wstring::value_type chWideChar[4] = { 0, };
        ::MultiByteToWideChar(CP_ACP, 0, (const char*)chMBCS, 2, chWideChar, 4);
        if (chWideChar[0] != 0) {
            text = chWideChar;// Got the text content
        }
    }
#endif // DUI_UNICODE
    return text;
}
#endif

void RichEdit2::OnInputChar(const EventArgs& msg)
{
    // Validate whether the current state allows editing
    m_nSelXPos = -1;
    if (IsReadOnly() || !IsEnabled()) {
        // Read-only or Disabled: editing is forbidden
        return;
    }

    // Validate whether input parameters are valid
    if (msg.eventType == ui::kEventKeyDown) {
        // Handle only Enter, TAB, Delete, and Backspace logic
        ASSERT((msg.vkCode == kVK_RETURN) || (msg.vkCode == kVK_TAB) || (msg.vkCode == kVK_DELETE) || (msg.vkCode == kVK_BACK));
        if ((msg.vkCode != kVK_RETURN) && (msg.vkCode != kVK_TAB) && (msg.vkCode != kVK_DELETE) && (msg.vkCode != kVK_BACK)) {
            return;
        }
    }
    else {
        ASSERT(msg.eventType == ui::kEventChar);
        if (msg.eventType != ui::kEventChar) {
            return;
        }
#ifdef DUI_BUILD_FOR_SDL
        ASSERT(msg.eventData == SDL_EVENT_TEXT_INPUT);
        if (msg.eventData != SDL_EVENT_TEXT_INPUT) {
            return;
        }
#elif defined (DUI_BUILD_FOR_WIN)
        ASSERT((msg.eventData == WM_CHAR) || (msg.eventData == WM_SYSCHAR) || (msg.eventData == WM_UNICHAR));
        if (msg.eventData == WM_SYSCHAR) {
            // Do not handle this message
            return;
        }
#endif
    }

    // Preprocess TAB and Enter keys (these two keys are configurable; whether input is allowed depends on options)
    if (msg.vkCode == kVK_TAB) {
        // TAB pressed
        bool bEnableInputChar = true;
        if (!m_bWantTab) {
            // TAB is not accepted; raise the TAB key event
            bEnableInputChar = false;
            SendEvent(kEventTab);
        }
        if (bEnableInputChar && IsPasswordMode()) {
            // In password mode, TAB characters cannot be entered
            bEnableInputChar = false;
        }
        if (!bEnableInputChar) {
            // No text edit needed
            return;
        }
    }
    else if (msg.vkCode == kVK_RETURN) {
        // Enter pressed
        bool bEnableInputChar = true;
        bool bShiftDown = IsKeyDown(msg, ModifierKey::kShift);
        bool bCtrlDown = IsKeyDown(msg, ModifierKey::kControl);
        if (bCtrlDown && !bShiftDown) {
            if (!m_bWantCtrlReturn) {
                // Ctrl + Enter is not accepted; raise the Enter key event
                bEnableInputChar = false;
                SendEvent(kEventReturn);
            }
        }
        else {
            if (!m_bWantReturn) {
                // Enter is not accepted; raise the Enter key event
                bEnableInputChar = false;
                SendEvent(kEventReturn);
            }
        }
        if (bEnableInputChar && (!IsMultiLine() || IsPasswordMode())) {
            // Line breaks are not supported in single-line or password mode
            bEnableInputChar = false;
        }
        if (!bEnableInputChar) {
            // No text edit needed
            return;
        }
    }

    // Get the text input this time
    std::wstring text;
    if (msg.eventType == ui::kEventKeyDown) {
        if (msg.vkCode == kVK_RETURN) {
            // Enter: convert to a line break: "\r\n" or "\n"
#if defined (DUI_BUILD_FOR_WIN)
            text = L"\r\n";
#else
            text = L"\n";
#endif
        }
        else if (msg.vkCode == kVK_TAB) {
            // TAB key
            text = L"\t";
        }
        else if (msg.vkCode == kVK_DELETE) {
            text.clear();
        }
        else if (msg.vkCode == kVK_BACK) {
            text.clear();
        }
        else {
            ASSERT(0);
            return;
        }
    }
    else {
        // Text input
        ASSERT(msg.eventType == ui::kEventChar);
        if (msg.eventType != ui::kEventChar) {
            return;
        }
        text.clear();
#if defined (DUI_BUILD_FOR_SDL)
        ASSERT(msg.eventData == SDL_EVENT_TEXT_INPUT);
        ASSERT(msg.vkCode == kVK_None);
        if ((msg.eventData == SDL_EVENT_TEXT_INPUT) && (msg.wParam != 0) && (msg.lParam > 0)) {
            // The currently entered character or string (e.g. Chinese input commits candidate words at once, unlike Windows SDK's per-character input)
            text = (std::wstring::value_type*)msg.wParam;
        }
#elif defined (DUI_BUILD_FOR_WIN)
        // Windows API implementation
        text = GetInputTextW((UINT)msg.eventData, msg.wParam);
#else
        // DUI native backend (macOS/Linux/FreeBSD): the IME submits a string at once
        if ((msg.wParam != 0) && (msg.lParam > 0)) {
            text = (std::wstring::value_type*)msg.wParam;
        }
#endif  //DUI_BUILD_FOR_SDL
        if (text.empty()) {
            // No valid text input
            return;
        }
    }

    // Password mode: delete invalid characters
    if (!text.empty() && IsPasswordMode()) {
        RemoveInvalidPasswordChar(text);
    }

    // Numeric mode: check for disallowed input characters (numeric mode allows only digits)
    if (!text.empty() && IsNumberOnly()) {
        size_t nTextIndex = 0;
        if (text[0] == ('-')) {
            // The first character is a minus sign, representing a negative number
            if (GetMinNumber() >= 0) {
                // The minimum number is 0 or positive; disallow entering a minus sign
                return;
            }
            if (GetTextLength() > 0) {
                // When text already exists: allow a minus sign only when all text is selected (this input will replace everything)
                int32_t nSelStartChar = -1;
                int32_t nSelEndChar = -1;
                GetSel(nSelStartChar, nSelEndChar);
                if ((nSelStartChar != 0) || (nSelEndChar != GetTextLength())) {
                    // Not all text selected; disallow entering a minus sign
                    return;
                }
            }
            nTextIndex += 1;
        }
        const size_t nTextCount = text.size();
        for (; nTextIndex < nTextCount; ++nTextIndex) {
            if (text[nTextIndex] < L'0' || text[nTextIndex] > L'9') {
                // Encountered a non-digit character; disallow input
                return;
            }
        }
    }

    // In restricted-character mode, check for disallowed input characters
    if (!text.empty() && (m_pLimitChars != nullptr)) {
        const size_t nTextCount = text.size();
        for (size_t nIndex = 0; nIndex < nTextCount; ++nIndex) {
            if (!IsInLimitChars(text[nIndex])) {
                // Character is not in the list; disallow input
                return;
            }
        }
    }

    // Enter a character
    int32_t nSelStartChar = -1;
    int32_t nSelEndChar = -1;
    GetSel(nSelStartChar, nSelEndChar);
    ASSERT(nSelEndChar >= nSelStartChar);
    if (nSelEndChar < nSelStartChar) {
        // Error
        return;
    }

    if (msg.vkCode == kVK_DELETE) {
        // Delete key
        if (nSelEndChar > nSelStartChar) {
            // Text selected: delete the selection
            text.clear();
        }
        else {
            // No text selected: delete the next character
            text.clear();
            bool bMatchWord = IsKeyDown(msg, ModifierKey::kControl); // Ctrl + Delete: delete the word after the caret
            if (bMatchWord) {
                nSelEndChar = m_pTextData->GetNextValidWordIndex(nSelStartChar);
            }
            else {
                nSelEndChar = m_pTextData->GetNextValidCharIndex(nSelStartChar);
            }
        }
        if ((nSelEndChar == nSelStartChar) && text.empty()) {
            // Delete conditions not met
            return;
        }
    }
    else if (msg.vkCode == kVK_BACK) {
        // Backspace key
        if (nSelEndChar > nSelStartChar) {
            // Text selected: delete the selection
            text.clear();
        }
        else {
            // No text selected: delete the previous character
            text.clear();
            bool bMatchWord = IsKeyDown(msg, ModifierKey::kControl); // Ctrl + Backspace: delete the word before the caret
            if (bMatchWord) {
                nSelStartChar = m_pTextData->GetPrevValidWordIndex(nSelStartChar);
            }
            else {
                nSelStartChar = m_pTextData->GetPrevValidCharIndex(nSelStartChar);
            }
        }
        if ((nSelEndChar == nSelStartChar) && text.empty()) {
            // Delete conditions not met
            return;
        }
    }
    else if (text.empty()) {
        // No input text
        return;
    }

    bool bRet = m_pTextData->ReplaceText(nSelStartChar, nSelEndChar, text, true, true, true);
    if (!bRet) {
        return;
    }
    int32_t nNewSelChar = nSelStartChar + (int32_t)text.size();
    InternalSetSel(nNewSelChar, nNewSelChar);

    // Password flashing (flashes characters only when input comes from the end)
    if (IsPasswordMode()) {
        m_falshPasswordFlag.Cancel();
    }
    if (IsPasswordMode() && !IsShowPassword() && IsFlashPasswordChar()) {
        if (nNewSelChar == GetTextLength()) {
            m_bInputPasswordChar = true;
            InvalidatePasswordTextCache();
            std::function<void()> closure = UiBind(&RichEdit2::StopFlashPasswordChar, this);
            GlobalManager::Instance().Timer().AddTimer(m_falshPasswordFlag.GetWeakFlag(), closure, 1500);
        }
    }

    // Update the scroll bar
    UpdateScrollRange();

    // Ensure the caret is visible
    EnsureCharVisible(nNewSelChar);

    // Fire the text change event (in numeric mode, clamping to the number range is handled centrally in OnTextChanged)
    OnTextChanged();
}

void RichEdit2::SetEnableDragDrop(bool bEnable)
{
    BaseClass::SetEnableDragDrop(bEnable);
    if (bEnable) {
        if (m_pControlDropTarget == nullptr) {
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
            m_pControlDropTarget = new RichEditDropTarget_Windows(this);
#elif defined (DUI_BUILD_FOR_SDL)
            m_pControlDropTarget = new RichEditDropTarget_SDL(this);
#endif
        }
    }
    else {
        if (m_pControlDropTarget != nullptr) {
            delete m_pControlDropTarget;
            m_pControlDropTarget = nullptr;
        }
    }
}

bool RichEdit2::IsEnableDragDrop() const
{
    return (m_pControlDropTarget != nullptr);
}

ControlDropTarget_Windows* RichEdit2::GetControlDropTarget()
{
    if (IsReadOnly() || IsPasswordMode() || !IsEnabled()) {
        // In read-only, password, or disabled modes, disable drag-and-drop
        return nullptr;
    }
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    return m_pControlDropTarget;
#else
    return nullptr;
#endif
}

void RichEdit2::SetEnableDragOut(bool bEnable)
{
#if defined(DUI_BUILD_FOR_WIN)
    m_bEnableDragOut = bEnable;
#else
    (void)bEnable;
#endif
}

bool RichEdit2::IsEnableDragOut() const
{
#if defined(DUI_BUILD_FOR_WIN)
    return m_bEnableDragOut;
#else
    return false;
#endif
}

void RichEdit2::CheckDragOutStart(const UiPoint& ptMouse)
{
    m_bDraggingOutMouseDown = false;
    m_bDraggingOut = false;
#if defined(DUI_BUILD_FOR_WIN)
    if (IsEnableDragOut() && !IsPasswordMode() && IsEnabled()) {
        const UiSize64 scrollPos = GetScrollPos();
        m_ptDragOutStart.cx = ptMouse.x + scrollPos.cx;
        m_ptDragOutStart.cy = ptMouse.y + scrollPos.cy;

        if (IsMouseOnSelectionText(ptMouse)) {
            // When text is selected and the mouse clicks on selected text, begin detecting drag-out
            m_bDraggingOutMouseDown = true;
        }
    }
#else
    (void)ptMouse;
#endif
}

bool RichEdit2::IsMouseOnSelectionText(const UiPoint& ptMouse)
{
    bool bRet = false;
    int32_t nSelStartChar = -1;
    int32_t nSelEndChar = -1;
    GetSel(nSelStartChar, nSelEndChar);
    if ((nSelEndChar > nSelStartChar) && (nSelStartChar >= 0)) {
        // Text is selected and the mouse clicked on selected text
        int32_t nCharPosIndex = CharFromPos(ptMouse);
        if ((nCharPosIndex >= nSelStartChar) && (nCharPosIndex < nSelEndChar)) {
            bRet = true;
        }
    }
    return bRet;
}

bool RichEdit2::CanDropTextOnMousePosition(const UiPoint& ptMouse)
{
#if defined(DUI_BUILD_FOR_WIN)
    if (IsEnableDragOut() && !IsPasswordMode() && IsEnabled() && !IsReadOnly()) {
        if (m_bDraggingOutMouseDown && m_bDraggingOut) {
            if (IsMouseOnSelectionText(ptMouse)) {
                // Cannot drop onto the text currently being dragged out
                return false;
            }
        }
    }
    return true;
#else
    return true;
#endif
}

void RichEdit2::SetDropTextPosition(int32_t nDropPos)
{
    m_nDropTextPos = nDropPos;
}

void RichEdit2::CheckDoDragDrop(const UiPoint& ptMouse)
{
#if defined(DUI_BUILD_FOR_WIN)
    // Check whether drag-out is enabled
    if (!IsEnableDragOut() || IsPasswordMode() || !IsEnabled()) {
        m_bDraggingOutMouseDown = false;
        m_bDraggingOut = false;
        return;
    }

    // Check whether dragging is in progress (avoid duplicate triggers)
    if (m_bDraggingOut) {
        return;
    }

    // Check whether there is selected text
    int32_t nDragOutStart = 0;
    int32_t nDragOutEnd = 0;
    GetSel(nDragOutStart, nDragOutEnd);
    if (nDragOutStart >= nDragOutEnd) {
        // No selected text
        return;
    }

    // Compute mouse movement distance
    const UiSize64 scrollPos = GetScrollPos();
    int64_t dx = abs(ptMouse.x + scrollPos.cx - m_ptDragOutStart.cx);
    int64_t dy = abs(ptMouse.y + scrollPos.cy - m_ptDragOutStart.cy);

    // Define drag threshold (3 pixels)
    const int32_t nDragThreshold = Dpi().GetScaleInt(3);

    // If movement exceeds the threshold, start drag-and-drop
    if (dx > nDragThreshold || dy > nDragThreshold) {
        m_bDraggingOut = true;

        // Get the selected text
#ifdef DUI_UNICODE
        std::wstring selectedText = GetSelText();
#else
        std::wstring selectedText = StringConvert::UTF8ToWString(GetSelText());
#endif

        if (!selectedText.empty()) {
            // Perform drag-and-drop
            m_nDropTextPos = -1;
#if defined(DUI_BUILD_FOR_SDL)
            // SDL platform: the drop target side is implemented inside SDL and always returns DROPEFFECT_COPY to OLE,
            // so we must record ourselves whether "this dragged text was accepted by a RichEdit2 in this application"
            RichEditDropTarget_SDL::ResetDropTextAccepted();
#endif
            bool bCtrlPressedAtDrop = false;
            uint32_t effect = DoDragDrop(selectedText, bCtrlPressedAtDrop);
#if defined(DUI_BUILD_FOR_SDL)
            // SDL platform: when DoDragDrop returns, queued drop events (such as DROP_TEXT/DROP_COMPLETE) may still be undispatched;
            // dispatch them first to ensure the target control has finished inserting text (m_nDropTextPos and similar state are also updated)
            MessageLoop_SDL::DispatchDropEvents();

            // Match Windows RichEdit behavior: dragging with Ctrl held copies; otherwise moves;
            // treat as move only when the text was accepted by a RichEdit2 in this application, avoiding deleting original text when an external application only copies
            if ((effect == DROPEFFECT_COPY) && !bCtrlPressedAtDrop && RichEditDropTarget_SDL::IsDropTextAccepted()) {
                effect = DROPEFFECT_MOVE;
            }
#endif
            // Handle according to drag-and-drop result
            if ((effect == DROPEFFECT_MOVE) && !IsReadOnly()) {
                // Move operation: delete the original text
                if (m_nDropTextPos == -1) {
                    // Drop operation was not inside this RichEdit
                    ReplaceSel((""), true);
                }
                else {
                    // Drop operation was inside this RichEdit
                    if (m_nDropTextPos < nDragOutStart) {
                        // Drop position is before the selected text
                        int32_t nDropStart = 0;
                        int32_t nDropEnd = 0;
                        GetSel(nDropStart, nDropEnd);

                        nDragOutStart += (int32_t)selectedText.size();
                        nDragOutEnd += (int32_t)selectedText.size();
                        SetSel(nDragOutStart, nDragOutEnd);
                        ReplaceSel((""), true);

                        SetSel(nDropStart, nDropEnd);
                    }
                    else if (m_nDropTextPos >= nDragOutEnd) {
                        // Drop position is after the selected text
                        int32_t nDropStart = 0;
                        int32_t nDropEnd = 0;
                        GetSel(nDropStart, nDropEnd);

                        SetSel(nDragOutStart, nDragOutEnd);
                        ReplaceSel((""), true);

                        nDropStart -= (int32_t)selectedText.size();
                        nDropEnd -= (int32_t)selectedText.size();
                        SetSel(nDropStart, nDropEnd);
                    }
                    else {
                        // Drop point is within the original selected text range: the drop target rejected the operation, so normal flow cannot reach this branch;
                        // handle as a fallback here without deleting any text, to avoid text loss or duplication
                    }
                }
            }
        }
        m_bDraggingOutMouseDown = false;
        m_bDraggingOut = false;
    }
#else
    (void)ptMouse;
#endif
}

uint32_t RichEdit2::DoDragDrop(const std::wstring& text, bool& bCtrlPressedAtDrop)
{
    bCtrlPressedAtDrop = false;
#if defined(DUI_BUILD_FOR_WIN)
    if (text.empty() || !IsEnableDragOut() || IsPasswordMode() || !IsEnabled()) {
        return DROPEFFECT_NONE;
    }

    RichEditDataObject_Windows* pDataObject = RichEditDataObject_Windows::Create(text);
    if (pDataObject == nullptr) {
        return DROPEFFECT_NONE;
    }
    pDataObject->AddRef();

    RichEditDragSource_Windows* pDropSource = RichEditDragSource_Windows::Create();
    if (pDropSource == nullptr) {
        pDataObject->Release();
        return DROPEFFECT_NONE;
    }
    pDropSource->AddRef();

    DWORD dwEffect = DROPEFFECT_COPY;
    HRESULT hr = ::DoDragDrop(pDataObject, pDropSource, DROPEFFECT_COPY | DROPEFFECT_MOVE, &dwEffect);

    // Whether Ctrl was held when drag-and-drop ended (mouse release) (used on SDL to distinguish move from copy)
    bCtrlPressedAtDrop = pDropSource->IsCtrlPressedAtDrop();

    pDropSource->Release();
    pDataObject->Release();

    if (hr != DRAGDROP_S_DROP) {
        return DROPEFFECT_NONE;
    }
    return dwEffect;
#else
    return 0;
#endif
}

} // namespace ui
