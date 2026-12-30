#if !defined(UI_CONTROL_RICHEDIT_HOST_WINDOWS_H_)
#define UI_CONTROL_RICHEDIT_HOST_WINDOWS_H_

#include "dui/Core/UiTypes.h"

#if defined(DUI_BUILD_FOR_WIN)

// Uses the Windows ITextHost implementation
#include <memory>
#include <Richedit.h>
#include <TextServ.h>
#include <RichOle.h>

namespace ui
{

class RichEdit;
class DpiManager;

/** RichEditHost is the ITextHost interface implementation for the RichEdit control on Windows, with these key features:
*  1. Provides host-window callback interfaces for the text services object (ITextServices)
*  2. Manages text service creation, activation, scroll bars, caret, input method, and other interactions
*  3. Manages object lifetime through reference counting
*/
class DUI_API RichEditHost : public ITextHost
{
public:
    /** Constructor; the reference count is 1 after construction, and external code can control the object's lifetime via AddRef and Release
    */
    explicit RichEditHost(RichEdit* pRichEdit);
    RichEditHost(const RichEditHost& r) = delete;
    RichEditHost& operator=(const RichEditHost& r) = delete;

private:
    virtual ~RichEditHost();

public:
    /** Get the ITextServices interface
    */
    ITextServices* GetTextServices(void) const;

    /** Release resources
    */
    void ShutdownTextServices();

    /** Set the control's client rectangle (in pixels); also updates the text service dimensions internally
    * @param [in] rc Client rectangle
    */
    void SetClientRect(const UiRect& rc);

    /** Get the control rectangle (via an output parameter)
    * @param [out] prc Receives the control rectangle; if nullptr is passed, the function does nothing
    */
    void GetControlRect(UiRect* prc);

    /** Get the control rectangle
    * @return Returns the control rectangle
    */
    UiRect GetControlRect();

    /** Set whether word wrap is enabled (only effective in single-line mode; ignored in multi-line mode)
    * @param [in] bWordWrap true enables word wrap
    */
    void SetWordWrap(bool bWordWrap);

    /** Whether word wrap is enabled
    * @return true if word wrap is enabled
    */
    bool IsWordWrap() const;

    /** Set whether automatic word selection is enabled (Word-style selection by word)
    * @param [in] bEnableAutoWordSel true enables it
    */
    void SetEnableAutoWordSel(bool bEnableAutoWordSel);

    /** Set whether the control is read-only
    * @param [in] fReadOnly true makes the control read-only
    */
    void SetReadOnly(bool fReadOnly);

    /** Whether the control is read-only
    * @return true if read-only
    */
    bool IsReadOnly() const;

    /** Set the password character; it must be a valid character and must not be '\0'
    * @param [in] chPasswordChar Password character
    */
    void SetPasswordChar(WCHAR chPasswordChar);

    /** Set whether password mode is enabled
    * @param [in] bPassword true enables password mode
    */
    void SetPassword(bool bPassword);

    /** Whether password mode is enabled
    * @return true if password mode is enabled
    */
    bool IsPassword() const;

    /** Set whether the password is shown in plain text
    * @param [in] bShow true shows the password in plain text; false hides it
    */
    void SetShowPassword(bool bShow);

    /** Whether the password is shown in plain text
    * @return true if the password is shown in plain text; false if hidden
    */
    bool IsShowPassword() const;

    /** Set whether the password character is briefly shown before being hidden
    * @param [in] bFlash true briefly shows the character
    */
    void SetFlashPasswordChar(bool bFlash);

    /** Whether the password character is briefly shown
    * @return true if briefly shown
    */
    bool IsFlashPasswordChar() const;

    /** Get the password text (plain text)
    * @return Returns the password text
    */
    std::string GetPasswordText() const;

    /** Whether only numeric characters may be entered
    * @return true if only numbers may be entered
    */
    bool IsNumberOnly() const;

    /** Set whether only numeric characters may be entered
    * @param [in] bNumberOnly true allows only numbers to be entered
    */
    void SetNumberOnly(bool bNumberOnly);

    /** Whether multi-line text is supported
    * @return true if multi-line is supported
    */
    bool IsMultiLine() const;

    /** Set whether multi-line text is supported
    * @param [in] bMultiLine true enables multi-line support
    */
    void SetMultiLine(bool bMultiLine);

    /** Set the horizontal text alignment
    * @param [in] alignType Horizontal alignment type
    */
    void SetTextHAlignType(HorAlignType alignType);

    /** Set the vertical text alignment
    * @param [in] alignType Vertical alignment type
    */
    void SetTextVAlignType(VerAlignType alignType);

    /** Get the horizontal text alignment (used when drawing placeholder text)
    * @return Returns the horizontal alignment type
    */
    HorAlignType GetTextHAlignType() const;

    /** Set whether the vertical scroll bar is enabled
    * @param [in] bEnable true enables it
    */
    void SetVScrollBar(bool bEnable);

    /** Set whether the horizontal scroll bar is enabled
    * @param [in] bEnable true enables it
    */
    void SetHScrollBar(bool bEnable);    

    /** Automatically scroll the text up by one page when the user presses ENTER on the last line
    * @param [in] bEnable true enables it
    */
    void SetAutoVScroll(bool bEnable);

    /** Automatically scroll the text right by 10 characters when the user types a character at the end of a line;
    *   when the user presses Enter, the control scrolls all text back to position zero
    * @param [in] bEnable true enables it
    */
    void SetAutoHScroll(bool bEnable);

    /** Set the size used by the text service (in HIMETRIC units); called internally by SetClientRect
    * @param [in] sizelExtent Text size
    */
    void SetExtent(SIZEL sizelExtent);

    /** Set whether a beep is allowed
    * @param [in] bAllowBeep true allows it
    */
    void SetAllowBeep(bool bAllowBeep);

    /** Whether a beep is allowed
    * @return true if allowed
    */
    bool IsAllowBeep() const;

    /** Set whether the selection state is saved on focus loss
    * @param [in] fSaveSelection true saves the selection state
    * @return Returns the fSaveSelection parameter value
    */
    bool SetSaveSelection(bool fSaveSelection);

    /** Set whether the selection state is hidden on focus loss
    * @param [in] fHideSelection true hides the selection state
    */
    void SetHideSelection(bool fHideSelection);

    /** Whether the selection state is hidden on focus loss
    * @return true if the selection state is hidden
    */
    bool IsHideSelection() const;

    /** Update the text cursor shape based on the mouse position
    * @param [in] prc Rectangle used to check whether the mouse is inside; if nullptr, the control's client rectangle is used
    * @param [in] pt Mouse position (window client coordinates); returns false if nullptr
    * @return true if the mouse is inside the given rectangle and the cursor was set; false if not handled
    */
    bool SetCursor(const UiRect* prc, const UiPoint* pt);

    /** Set whether the text background is transparent
    * @param [in] fTransparent true makes it transparent
    */
    void SetTransparent(bool fTransparent);    

    /** Set the selection bar width (in HIMETRIC units); negative values are treated as 0
    * @param [in] lSelBarWidth Selection bar width
    */
    void SetSelBarWidth(LONG lSelBarWidth);

    /** Notify the text services object that it is leaving in-place activation
    * @return Returns an HRESULT; S_OK indicates success
    */
    HRESULT OnTxInPlaceDeactivate();

    /** Notify the text services object that it is entering in-place activation
    * @param [in] prcClient Client rectangle; may be nullptr
    * @return Returns an HRESULT; S_OK indicates success
    */
    HRESULT OnTxInPlaceActivate(LPCRECT prcClient);

public:
    // -----------------------------
    //    IUnknown interface
    // -----------------------------
    /// Overrides the base class method to provide custom behavior; see the base class declaration
    virtual HRESULT _stdcall QueryInterface(REFIID riid, void** ppvObject) override;
    virtual ULONG _stdcall AddRef(void) override;
    virtual ULONG _stdcall Release(void) override;

    // -----------------------------
    //    ITextHost interface
    // -----------------------------
    /// Overrides the base class method to provide custom behavior; see the base class declaration
    // Get the host window's device context (DC)
    virtual HDC TxGetDC() override;

    // Release a device context (DC) obtained from the host
    virtual INT TxReleaseDC(HDC hdc) override;

    // Show or hide a scroll bar
    virtual BOOL TxShowScrollBar(INT fnBar, BOOL fShow) override;

    // Enable or disable a scroll bar
    virtual BOOL TxEnableScrollBar(INT fuSBFlags, INT fuArrowflags) override;

    // Set the scroll range of a scroll bar
    virtual BOOL TxSetScrollRange( INT fnBar,
                                   LONG nMinPos,
                                   INT nMaxPos,
                                   BOOL fRedraw) override;

    // Set the current position of a scroll bar
    virtual BOOL TxSetScrollPos(INT fnBar, INT nPos, BOOL fRedraw) override;

    // Invalidate the specified rectangle to trigger a repaint
    virtual void TxInvalidateRect(LPCRECT prc, BOOL fMode) override;

    // Notify the host that the view content has changed
    virtual void TxViewChange(BOOL fUpdate) override;

    // Create the caret
    virtual BOOL TxCreateCaret(HBITMAP hbmp, INT xWidth, INT yHeight) override;

    // Show or hide the caret
    virtual BOOL TxShowCaret(BOOL fShow) override;

    // Set the caret position
    virtual BOOL TxSetCaretPos(INT x, INT y) override;

    // Create a timer with the specified timeout
    virtual BOOL TxSetTimer(UINT idTimer, UINT uTimeout) override;

    // Destroy a timer
    virtual void TxKillTimer(UINT idTimer) override;

    // Scroll the contents of the specified window client area
    virtual void TxScrollWindowEx( INT dx,
                                   INT dy,
                                   LPCRECT lprcScroll,
                                   LPCRECT lprcClip,
                                   HRGN hrgnUpdate,
                                   LPRECT lprcUpdate,
                                   UINT fuScroll) override;

    // Set mouse capture
    virtual void TxSetCapture(BOOL fCapture) override;

    // Set focus to the text window
    virtual void TxSetFocus() override;

    // Set a new mouse cursor shape
    virtual void TxSetCursor(HCURSOR hcur, BOOL fText) override;

    // Convert the specified point's screen coordinates to client coordinates
    virtual BOOL TxScreenToClient(LPPOINT lppt) override;

    // Convert the specified point's client coordinates to screen coordinates
    virtual BOOL TxClientToScreen(LPPOINT lppt) override;

    // Request the host to activate text services
    virtual HRESULT TxActivate(LONG* plOldState) override;

    // Request the host to deactivate text services
    virtual HRESULT TxDeactivate(LONG lNewState) override;

    // Get the window client rectangle
    virtual HRESULT TxGetClientRect(LPRECT prc) override;

    // Get the view rectangle relative to the inset
    virtual HRESULT TxGetViewInset(LPRECT prc) override;

    // Get the default character format for the text
    virtual HRESULT TxGetCharFormat(const CHARFORMATW** ppCF) override;

    // Get the default paragraph format for the text
    virtual HRESULT TxGetParaFormat(const PARAFORMAT** ppPF) override;

    // Get a system color
    virtual COLORREF TxGetSysColor(int nIndex) override;

    // Get the background style (opaque or transparent)
    virtual HRESULT TxGetBackStyle(TXTBACKSTYLE* pstyle) override;

    // Get the maximum text length
    virtual HRESULT TxGetMaxLength(DWORD* plength) override;

    // Get the requested scroll bar flags
    virtual HRESULT TxGetScrollBars(DWORD* pdwScrollBar) override;

    // Get the character displayed for password input
    virtual HRESULT TxGetPasswordChar(_Out_ TCHAR* pch) override;

    // Get the position of the accelerator character
    virtual HRESULT TxGetAcceleratorPos(LONG* pcp) override;

    // Get the natural size of the text
    virtual HRESULT TxGetExtent(LPSIZEL lpExtent) override;

    // Notify the host that the default character format has changed
    virtual HRESULT OnTxCharFormatChange(const CHARFORMATW* pCF) override;

    // Notify the host that the default paragraph format has changed
    virtual HRESULT OnTxParaFormatChange(const PARAFORMAT* pPF) override;

    // Get property bits in bulk
    virtual HRESULT TxGetPropertyBits(DWORD dwMask, DWORD* pdwBits) override;

    // Send an event notification to the host
    virtual HRESULT TxNotify(DWORD iNotify, void* pv) override;

    // East Asian languages: get the input method context
    virtual HIMC TxImmGetContext() override;

    // East Asian languages: release the input method context
    virtual void TxImmReleaseContext(HIMC himc) override;

    // Get the HIMETRIC width of the selection bar
    virtual HRESULT TxGetSelectionBarWidth(LONG* lSelBarWidth) override;

private:
    /** Notify the OnTxPropertyBitsChange interface
    */
    void OnTxPropertyBitsChange(DWORD dwMask, DWORD dwBits);

    // Post-construction initialization
    void Init();

    /** Convert the rectangle format (RECT to UiRect)
    * @param [in] rc RECT to convert
    * @return Returns the converted UiRect
    */
    UiRect MakeUiRect(const RECT& rc);

    /** Convert an X-axis pixel value to HIMETRIC units
    * @param [in] dx Pixel value
    * @param [in] xPerInch Pixels per inch
    * @return Returns the value in HIMETRIC units
    */
    LONG DXtoHimetricX(LONG dx, LONG xPerInch);

    /** Convert a Y-axis pixel value to HIMETRIC units
    * @param [in] dy Pixel value
    * @param [in] yPerInch Pixels per inch
    * @return Returns the value in HIMETRIC units
    */
    LONG DYtoHimetricY(LONG dy, LONG yPerInch);

private:
    // Reference count
    ULONG m_cRefs;

    // Non-owning back-pointer to the owning RichEdit control.
    RichEdit* m_pRichEdit;

    /** Releases the owned COM reference when the host is destroyed or reset. */
    struct TextServicesReleaser
    {
        void operator()(ITextServices* pTextServices) const noexcept
        {
            if (pTextServices != nullptr) {
                pTextServices->Release();
            }
        }
    };

    // Owns the COM ITextServices reference obtained in Init() and released in ShutdownTextServices().
    std::unique_ptr<ITextServices, TextServicesReleaser> m_pTextServices;

    uint16_t m_dwStyle;         // style bits
    bool m_fEnableAutoWordSel;  // enable Word style auto word selection?
    bool m_fWordWrap;           // Whether control should word wrap
    bool m_fAllowBeep;          // Whether beep is allowed
    bool m_fSaveSelection;      // Whether to save the selection when inactive
    bool m_fInplaceActive;      // Whether control is inplace active
    bool m_fTransparent;        // Whether control is transparent

    LONG m_lSelBarWidth;        // Width of the selection bar
    UiRect m_rcClient;          // Client Rect for this control
    SIZEL m_sizelExtent;        // Extent array
    
    WCHAR m_chPasswordChar;     // Password character
    bool m_bShowPassword;       // Whether to show the password
    bool m_bFlashPasswordChar;  // Briefly show the password character, then hide it
};


}//name space ui

#endif

#endif
