#include "dui/Control/ColorPicker.h"
#include "ScreenColorPicker.h"
#include "dui/Box/TabBox.h"
#include "dui/Control/ColorPickerRegular.h"
#include "dui/Control/ColorPickerStandard.h"
#include "dui/Control/ColorPickerStandardGray.h"
#include "dui/Control/ColorPickerCustom.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/WindowCreateParam.h"
#include "dui/Utils/ScreenCapture.h"
#include "dui/Utils/Clipboard.h"
#include "dui/Utils/ToastWnd.h"
#include "dui/Control/RichEdit.h"

namespace ui
{
/** Color preview control
*/
class ColorPreviewLabel: public Label
{
    typedef Label BaseClass;
public:
    explicit ColorPreviewLabel(Window* pWindow): Label(pWindow)
    {
    }
    virtual ~ColorPreviewLabel() override = default;

    /** Paint the background color and add a black/gray checkerboard background for transparent color preview
    */
    virtual void PaintBkColor(IRender* pRender) override
    {
        if (pRender == nullptr) {
            return;
        }
        //Draw the transparent checkerboard cells
        UiRect rc = GetRect();
        const int32_t nGridSize = Dpi().GetScaleInt(8);
        int32_t nRows = rc.Width() / nGridSize + 1;
        int32_t nCols = rc.Height() / nGridSize + 1;
        for (int32_t i = 0; i < nRows; ++i) {
            for (int32_t j = 0; j < nCols; ++j) {
                UiRect rect;
                rect.left = rc.left + i * nGridSize;
                rect.top = rc.top + j * nGridSize;
                rect.right = rect.left + nGridSize;
                rect.bottom = rect.top + nGridSize;
                if (j % 2) {
                    pRender->FillRect(UiRectF::MakeFromRect(rect), (i % 2) == 1 ? UiColor(UiColors::DarkGray) : UiColor(UiColors::White));
                }
                else {
                    pRender->FillRect(UiRectF::MakeFromRect(rect), (i % 2) == 0 ? UiColor(UiColors::DarkGray) : UiColor(UiColors::White));
                }
            }
        }

        //Draw the actual displayed color
        BaseClass::PaintBkColor(pRender);
    }
};

ColorPicker::ColorPicker():
    m_pNewColor(nullptr),
    m_pOldColor(nullptr),
    m_pRegularPicker(nullptr),
    m_pStandardPicker(nullptr),
    m_pStandardGrayPicker(nullptr),
    m_pCustomPicker(nullptr),
    m_bInitColorValid(false),
    m_bAdjustWindowPos(false)
{
}

ColorPicker::~ColorPicker()
{
}

std::string ColorPicker::GetSkinFolder()
{
    return "public";
}

std::string ColorPicker::GetSkinFile()
{
    return "color/color_picker.xml";
}

LRESULT ColorPicker::OnWindowCloseMsg(uint32_t wParam, const NativeMsg& nativeMsg, bool& bHandled)
{
    UiColor selectedColor;
    if (wParam == kWindowCloseOK) {
        //Save the selected color only when the "OK" button is clicked
        if (m_pNewColor != nullptr) {
            std::string bkColor = m_pNewColor->GetBkColor();
            if (!bkColor.empty()) {
                selectedColor = m_pNewColor->GetUiColor(bkColor);
            }
        }
    }    
    m_selectedColor = selectedColor;
    return BaseClass::OnWindowCloseMsg(wParam, nativeMsg, bHandled);
}

LRESULT ColorPicker::OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    //Common dialog keyboard shortcuts: Esc to cancel, Enter to confirm
    if (vkCode == kVK_ESCAPE) {
        CloseWnd(kWindowCloseCancel);
        bHandled = true;
        return 0;
    }
    if (vkCode == kVK_RETURN) {
        CloseWnd(kWindowCloseOK);
        bHandled = true;
        return 0;
    }
    return BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
}

void ColorPicker::AttachSelectColor(const EventCallback& callback)
{
    m_colorCallback = callback;
}

void ColorPicker::AttachWindowClose(const EventCallback& callback)
{
    BaseClass::AttachWindowCloseMsg(callback);
}

Control* ColorPicker::CreateControl(const std::string& strClass)
{
    if (strClass == "ColorPreviewLabel") {
        return new ColorPreviewLabel(this);
    }
    return nullptr;
}

void ColorPicker::OnInitWindow()
{
    m_pNewColor = dynamic_cast<Label*>(FindControl("color_picker_new_color"));
    m_pOldColor = dynamic_cast<Label*>(FindControl("color_picker_old_color"));

    ASSERT(m_pNewColor != nullptr);
    ASSERT(m_pOldColor != nullptr);

    m_pRegularPicker = dynamic_cast<ColorPickerRegular*>(FindControl("color_picker_regular"));
    m_pStandardPicker = dynamic_cast<ColorPickerStandard*>(FindControl("color_picker_standard"));
    m_pStandardGrayPicker = dynamic_cast<ColorPickerStandardGray*>(FindControl("color_picker_standard_gray"));
    m_pCustomPicker = dynamic_cast<ColorPickerCustom*>(FindControl("color_picker_custom"));

    // Wrap the this pointer with ControlPtrT to avoid dangling callbacks after the window is destroyed
    ControlPtrT<ColorPicker> pThis(this);
    if (m_pRegularPicker != nullptr) {
        m_pRegularPicker->AttachSelectColor([pThis](const ui::EventArgs& args) {
            if (pThis != nullptr) {
                UiColor newColor((uint32_t)args.wParam);
                pThis->OnSelectColor(newColor);
            }
            return true;
            });
    }
    if (m_pStandardPicker != nullptr) {
        m_pStandardPicker->AttachSelectColor([pThis](const ui::EventArgs& args) {
            if (pThis != nullptr) {
                UiColor newColor((uint32_t)args.wParam);
                pThis->OnSelectColor(newColor);
                if (pThis->m_pStandardGrayPicker != nullptr) {
                    pThis->m_pStandardGrayPicker->SelectColor(UiColor());
                }
            }
            return true;
            });
    }
    if (m_pStandardGrayPicker != nullptr) {
        m_pStandardGrayPicker->AttachSelectColor([pThis](const ui::EventArgs& args) {
            if (pThis != nullptr) {
                UiColor newColor((uint32_t)args.wParam);
                pThis->OnSelectColor(newColor);
                if (pThis->m_pStandardPicker != nullptr) {
                    pThis->m_pStandardPicker->SelectColor(UiColor());
                }
            }
            return true;
            });
    }
    if (m_pCustomPicker != nullptr) {
        m_pCustomPicker->AttachSelectColor([pThis](const ui::EventArgs& args) {
            if (pThis != nullptr) {
                UiColor newColor((uint32_t)args.wParam);
                pThis->OnSelectColor(newColor);
            }
            return true;
            });
    }

    TabBox* pTabBox = dynamic_cast<TabBox*>(FindControl("color_picker_tab"));
    if (pTabBox != nullptr) {
        pTabBox->AttachTabSelect([pThis](const ui::EventArgs& args) {
            if (pThis == nullptr) {
                return true;
            }
            UiColor selectedColor;
            if (pThis->m_pNewColor != nullptr) {
                std::string bkColor = pThis->m_pNewColor->GetBkColor();
                if (!bkColor.empty()) {
                    selectedColor = pThis->m_pNewColor->GetUiColor(bkColor);
                }                
            }
            if (args.wParam == 0) {
                //Regular colors
                if (pThis->m_pRegularPicker != nullptr) {
                    pThis->m_pRegularPicker->SelectColor(selectedColor);
                }                
            }
            else if (args.wParam == 1) {
                //Standard colors
                if (pThis->m_pStandardPicker != nullptr) {
                    pThis->m_pStandardPicker->SelectColor(selectedColor);
                }
                if (pThis->m_pStandardGrayPicker != nullptr) {
                    pThis->m_pStandardGrayPicker->SelectColor(selectedColor);
                }
            }
            else if (args.wParam == 2) {
                //Custom colors
                if (pThis->m_pCustomPicker != nullptr) {
                    pThis->m_pCustomPicker->SelectColor(selectedColor);
                }
            }
            return true;
            });
    }

    //OK button
    Button* pButton = dynamic_cast<Button*>(FindControl("color_picker_ok"));
    if (pButton != nullptr) {
        pButton->AttachClick([pThis](const ui::EventArgs& /*args*/) {
            if (pThis != nullptr) {
                pThis->CloseWnd(kWindowCloseOK);
            }
            return true;
            });
    }
    //Cancel button
    pButton = dynamic_cast<Button*>(FindControl("color_picker_cancel"));
    if (pButton != nullptr) {
        pButton->AttachClick([pThis](const ui::EventArgs& /*args*/) {
            if (pThis != nullptr) {
                pThis->CloseWnd(kWindowCloseCancel);
            }
            return true;
            });
    }

    //Pick: screen color picker
    pButton = dynamic_cast<Button*>(FindControl("color_picker_choose"));
    if (pButton != nullptr) {
        pButton->AttachClick([pThis](const ui::EventArgs& /*args*/) {
            if (pThis != nullptr) {
                pThis->OnPickColorFromScreen();
            }
            return true;
            });
    }

    //Copy color value button: new color preview area (color_picker_copy2), copies the "new color" preview text
    ui::Button* pCopyBtn = dynamic_cast<Button*>(FindControl("color_picker_copy2"));
    if (pCopyBtn != nullptr) {
        ControlPtrT<Label> pNewColorLabel = m_pNewColor;
        pCopyBtn->AttachClick([pThis, pNewColorLabel](const ui::EventArgs&) {
            if ((pThis != nullptr) && (pNewColorLabel != nullptr)) {
                pThis->CopyColorToClipboard(pNewColorLabel->GetText());
            }
            return true;
            });
    }

    //Copy color value button: ARGB input row (color_picker_copy), copies the color text in the current edit box.
    //Previously this button had no logic bound (dead button); copy functionality and feedback are added here.
    pCopyBtn = dynamic_cast<Button*>(FindControl("color_picker_copy"));
    if (pCopyBtn != nullptr) {
        ControlPtrT<RichEdit> pNewColorEdit(dynamic_cast<RichEdit*>(FindControl("color_picker_new_color_edit")));
        pCopyBtn->AttachClick([pThis, pNewColorEdit](const ui::EventArgs&) {
            if (pThis != nullptr) {
                std::string colorValue;
                if (pNewColorEdit != nullptr) {
                    colorValue = pNewColorEdit->GetText();
                }
                pThis->CopyColorToClipboard(colorValue);
            }
            return true;
            });
    }

    //Apply the color set via SetSelectedColor before window creation (controls are only now created; previously set values were only staged)
    if (m_bInitColorValid) {
        ApplyColor(m_initColor);
    }

    //Adjust the window position to display beside the parent window only when the "do not cover parent window" switch is explicitly enabled;
    //otherwise keep the original logic (centering per creation parameters) without changing window positioning.
    //Note: during window creation, after OnInitWindow returns the framework sets the position again according to centering parameters,
    //      so adjust immediately here (the final position when the caller did not enable centering), and post once more as a fallback.
    if (m_bAdjustWindowPos) {
        AdjustWindowPos();
        GlobalManager::Instance().Thread().PostTask(kThreadUI, [pThis]() {
            if (pThis != nullptr) {
                pThis->AdjustWindowPos();
            }
        });
    }
}

void ColorPicker::SetAdjustWindowPos(bool bAdjust)
{
    m_bAdjustWindowPos = bAdjust;
}

void ColorPicker::CopyColorToClipboard(const std::string& colorValue)
{
    if (colorValue.empty()) {
        return;
    }
    Clipboard::SetClipboardText(colorValue);

    //Copy-success feedback: non-modal Toast that does not steal parent focus and disappears automatically after about 1.5 seconds;
    //the text is composed of the "copied" localized string and the color value; language switches take effect on the next click.
    //Use kPosTop for position: ColorPicker is a self-drawn title bar window,
    //the title bar is inside the client area (<Window caption="0,0,0,35"> and the title bar HBox is 36px high),
    //the default kPosTop (client.top + 24) falls into the title bar area, covering the "Choose Color" text and close buttons;
    //kPosCenter displays centered, covering neither the title bar nor the bottom OK/Cancel buttons, making feedback most prominent.
    std::string tip = ui::StringUtil::Printf("%s  %s",
        ui::GlobalManager::Instance().Lang().GetStringByID("STRID_PUBLIC_COLORPICKER_COPIED").c_str(),
        colorValue.c_str());
    ui::ToastWnd::Show(this, tip, ui::ToastWnd::kTypeSuccess, 1500, ui::ToastWnd::kPosTop);
}

void ColorPicker::AdjustWindowPos()
{
    //Goal: do not cover the parent window, so the user can see both the parent window and the palette.
    //There is a transparent margin between the window region (including shadow) and the visible region (excluding shadow); subtract it during coordinate conversion,
    //otherwise "docked display" appears far away and docking to the work area edge is misjudged as out of bounds.
    WindowBase* pOwner = GetParentWindow();
    if ((pOwner == nullptr) || !pOwner->IsWindow() || !IsWindow()) {
        return;
    }

    UiRect rcSelf;                          //This window's window region (including shadow), logical pixels
    GetWindowRect(rcSelf);
    const UiRect rcSelfVisible = GetWindowPos(false);
    if (rcSelf.IsEmpty() || rcSelfVisible.IsEmpty()) {
        return;
    }

    UiRect rcOwner;                         //Parent window's window region (including shadow), logical pixels
    pOwner->GetWindowRect(rcOwner);
    const UiRect rcOwnerVisible = pOwner->GetWindowPos(false);

    UiRect rcWork;                          //Work area of the monitor containing the parent window
    if (!pOwner->GetMonitorWorkRect(rcWork)) {
        return;
    }

    const int32_t nShadowLeft   = rcSelfVisible.left - rcSelf.left;
    const int32_t nShadowTop    = rcSelfVisible.top - rcSelf.top;
    const int32_t nWidth        = rcSelf.Width();
    const int32_t nHeight       = rcSelf.Height();
    const int32_t nVisibleWidth = rcSelfVisible.Width();
    const int32_t nVisibleHeight = rcSelfVisible.Height();
    const int32_t nGap          = Dpi().GetScaleWindowSize(8);   //Logical pixels -> window coordinates

    //Prefer placing on the right of the parent window; if it does not fit on the right, place on the left; if neither side is wide enough,
    //if the combined width of the parent and this window does not exceed the work area, shift the parent left a bit to free complete right-side space for this window,
    //achieving no overlap with the parent window (only triggered when the parent is centered and both sides are narrow; this is a minimal shift).
    int32_t nX = rcOwnerVisible.right + nGap;
    if (nX + nVisibleWidth > rcWork.right) {
        const int32_t nLeftX = rcOwnerVisible.left - nGap - nVisibleWidth;
        if (nLeftX >= rcWork.left) {
            //Fits on the left
            nX = nLeftX;
        }
        else {
            //Neither side fits; try shifting the parent left so this window can be placed fully on the right
            const int32_t nOverflow = (rcOwnerVisible.right + nGap + nVisibleWidth) - rcWork.right;
            const int32_t nNewOwnerLeft = rcOwnerVisible.left - nOverflow;
            if (nNewOwnerLeft >= rcWork.left) {
                const int32_t nOwnerShadowLeft = rcOwnerVisible.left - rcOwner.left;
                pOwner->MoveWindow(nNewOwnerLeft - nOwnerShadowLeft,
                                  rcOwner.top,
                                  rcOwner.Width(), rcOwner.Height(), true);
                nX = nNewOwnerLeft + rcOwnerVisible.Width() + nGap;
            }
            else {
                //Even shifting the parent left is insufficient (screen too small): dock to the side with more space to minimize overlap with the parent
                if ((rcWork.right - rcOwnerVisible.right) >= (rcOwnerVisible.left - rcWork.left)) {
                    nX = rcWork.right - nVisibleWidth;
                }
                else {
                    nX = rcWork.left;
                }
            }
        }
    }

    int32_t nY = rcOwnerVisible.top;            //Align with the top of the parent window
    if (nY + nVisibleHeight > rcWork.bottom) {
        nY = rcWork.bottom - nVisibleHeight;
    }
    if (nY < rcWork.top) {
        nY = rcWork.top;
    }

    MoveWindow(nX - nShadowLeft, nY - nShadowTop, nWidth, nHeight, true);
}

void ColorPicker::SetColorLabel(Label* pLabel, const UiColor& color)
{
    if (pLabel == nullptr) {
        return;
    }
    pLabel->SetBkColor(color);
    pLabel->SetText(pLabel->GetBkColor());

    // Use the YIQ formula to choose black/white text for better readability contrast
    UiColor textColor = GetContrastTextColor(color);
    pLabel->SetStateTextColor(kControlStateNormal, pLabel->GetColorString(textColor));
}

void ColorPicker::ApplyColor(const UiColor& color)
{
    //Set both the new color and original color to this color (they are identical at this point)
    SetColorLabel(m_pNewColor.get(), color);
    SetColorLabel(m_pOldColor.get(), color);

    if (m_pCustomPicker != nullptr) {
        m_pCustomPicker->SelectColor(color);
    }
    if (m_pRegularPicker != nullptr) {
        m_pRegularPicker->SelectColor(color);
    }
    if (m_pStandardPicker != nullptr) {
        m_pStandardPicker->SelectColor(color);
    }
    if (m_pStandardGrayPicker != nullptr) {
        m_pStandardGrayPicker->SelectColor(color);
    }
}

void ColorPicker::OnSelectColor(const UiColor& newColor)
{
    UiColor oldColor;
    if (m_pNewColor != nullptr) {
        std::string colorString = m_pNewColor->GetBkColor();
        if (!colorString.empty()) {
            oldColor = m_pNewColor->GetUiColor(colorString);
        }
    }
    if (oldColor == newColor) {
        //Color unchanged (e.g., events generated while syncing the staged color to each color picker during initialization); no duplicate processing needed
        return;
    }

    SetColorLabel(m_pNewColor.get(), newColor);
    if (m_colorCallback != nullptr) {
        EventArgs args;
        args.wParam = newColor.GetARGB();
        args.lParam = oldColor.GetARGB();
        m_colorCallback(args);
    }
}

void ColorPicker::SetSelectedColor(const UiColor& color)
{
    //Stage first: this API may be called before the window is created, when controls do not exist yet
    m_initColor = color;
    m_bInitColorValid = true;

    if ((m_pNewColor == nullptr) && (m_pOldColor == nullptr)) {
        //Window creation not complete; apply later in OnInitWindow
        return;
    }
    ApplyColor(color);
}

UiColor ColorPicker::GetSelectedColor() const
{
    return m_selectedColor;
}

UiColor ColorPicker::GetContrastTextColor(const UiColor& bkColor)
{
    // YIQ formula: the human eye is most sensitive to green, then red, and least sensitive to blue
    // Y = 0.299R + 0.587G + 0.114B, range 0-255
    // When Y >= 128 the background is bright, choose black text; otherwise choose white text
    const double y = 0.299 * bkColor.GetR() + 0.587 * bkColor.GetG() + 0.114 * bkColor.GetB();
    if (y >= 128.0) {
        return UiColor(0, 0, 0);     // Black
    }
    else {
        return UiColor(255, 255, 255); // White
    }
}

void ColorPicker::OnPickColorFromScreen()
{
    bool bHideWindow = true;
    CheckBox* pCheckBox = dynamic_cast<CheckBox*>(FindControl("color_picker_choose_hide"));
    if (pCheckBox != nullptr) {
        bHideWindow = pCheckBox->IsSelected();
    }
#ifdef DUI_BUILD_FOR_SDL
    bHideWindow = false;
#else
    //In SDL, hiding a window hides all child windows, so this window cannot be hidden
    if (bHideWindow) {
        //Hide this window
        ShowWindow(kSW_HIDE);

        //Do not hide the parent window
        Window* pParentWnd = GetParentWindow();
        if (pParentWnd != nullptr) {
            pParentWnd->ShowWindow(kSW_SHOW_NORMAL);
            pParentWnd->SetWindowForeground();
            pParentWnd->UpdateWindow();
        }
        UpdateWindow();
    }
#endif

    //Capture screen bitmap
    ScreenColorPickerWnd* pScreenColorPicker = new ScreenColorPickerWnd;    
    if (!pScreenColorPicker->ScreenCapture(this)) {
        delete pScreenColorPicker;
        return;
    }
    WindowCreateParam createWndParam;
    createWndParam.m_dwStyle = kWS_POPUP;
    createWndParam.m_dwExStyle = kWS_EX_TRANSPARENT;
    createWndParam.m_bCenterWindow = true;
    pScreenColorPicker->CreateWnd(nullptr, createWndParam);
    pScreenColorPicker->ShowWindow(ui::kSW_SHOW_NORMAL);
    if (!pScreenColorPicker->EnterFullscreen()) {
        //The window cannot enter fullscreen (e.g., a non-resizable popup under X11): close the color picker window,
        //to avoid leaving an empty overlay that does not cover the screen and makes color picking unavailable
        if (pScreenColorPicker->IsWindow()) {
            //Window created: close asynchronously; the framework destroys it automatically after closing
            pScreenColorPicker->CloseWnd();
        }
        else {
            //Window creation failed
            delete pScreenColorPicker;
        }
        if (bHideWindow) {
            //Restore the main window's visibility
            this->ShowWindow(ui::kSW_SHOW_NORMAL);
            InvalidateAll();
            UpdateWindow();

            //Redraw the parent window
            Window* pParentWnd = GetParentWindow();
            if (pParentWnd != nullptr) {
                pParentWnd->InvalidateAll();
                pParentWnd->UpdateWindow();
            }
        }
        return;
    }
    pScreenColorPicker->AttachWindowCloseMsg([this, pScreenColorPicker, bHideWindow](const ui::EventArgs& /*args*/) {
        //Update the selected color value
        UiColor selectedColor = pScreenColorPicker->GetSelColor();
        if (!selectedColor.IsEmpty()) {
            //Update the selected color
            this->OnSelectColor(selectedColor);
            //Update regular colors
            if (m_pRegularPicker != nullptr) {
                m_pRegularPicker->SelectColor(selectedColor);
            }
            //Update standard colors
            if (m_pStandardPicker != nullptr) {
                m_pStandardPicker->SelectColor(selectedColor);
            }
            if (m_pStandardGrayPicker != nullptr) {
                m_pStandardGrayPicker->SelectColor(selectedColor);
            }
            //Update custom colors
            if (m_pCustomPicker != nullptr) {
                m_pCustomPicker->SelectColor(selectedColor);
            }
        }
        if (bHideWindow) {
            //Show the main window
            this->ShowWindow(ui::kSW_SHOW_NORMAL);
            InvalidateAll();
            UpdateWindow();
            
            //Redraw the parent window
            Window* pParentWnd = GetParentWindow();
            if (pParentWnd != nullptr) {
                pParentWnd->InvalidateAll();
                pParentWnd->UpdateWindow();
            }
        }
        return true;
        });
}

} // namespace ui
