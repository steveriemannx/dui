#include <memory>

#include "dui/Core/DragWindow.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/WindowCreateAttributes.h"
#include "dui/Core/DpiManager.h"

namespace ui
{
/** The bitmap display control
*/
class DragWindowBitmap: public Control
{
    typedef Control BaseClass;
public:
    explicit DragWindowBitmap(Window* pWindow):
        Control(pWindow)
    {
    }

    /** The draw function
    */
    virtual void Paint(ui::IRender* pRender, const ui::UiRect& rcPaint) override
    {
        BaseClass::Paint(pRender, rcPaint);
        if ((pRender != nullptr) && (m_pBitmap != nullptr)) {
            UiRect destRect = GetRect();
            UiRect srcRect;
            srcRect.right = m_pBitmap->GetWidth();
            srcRect.bottom = m_pBitmap->GetHeight();
            //Align to the center
            if (srcRect.Height() < destRect.Height()) {
                destRect.top = destRect.CenterY() - srcRect.Height() / 2;
                destRect.bottom = destRect.top + srcRect.Height();
            }
            if (srcRect.Width() < destRect.Width()) {
                destRect.left = destRect.CenterX() - srcRect.Width() / 2;
                destRect.right = destRect.left + srcRect.Width();
            }
            ImageDrawParam drawParam;
            drawParam.rcPaint = rcPaint;
            pRender->DrawImage(m_pBitmap.get(), destRect, srcRect, drawParam);
        }
    }

    /** Set the bitmap to be drawn
    */
    void SetBitmap(const std::shared_ptr<IBitmap>& pBitmap)
    {
        m_pBitmap = pBitmap;
    }

private:
    /** The bitmap to be displayed
    */
    std::shared_ptr<IBitmap> m_pBitmap;
};

DragWindow::DragWindow():
    m_nRefCount(0)
{
}

DragWindow::~DragWindow()
{
}

void DragWindow::AddRef()
{
    ASSERT(m_nRefCount >= 0);
    ++m_nRefCount;
}

void DragWindow::Release()
{
    ASSERT(m_nRefCount > 0);
    --m_nRefCount;
    if (m_nRefCount == 0) {
        delete this;
    }
}

std::string DragWindow::GetSkinFolder()
{
    return "";
}

std::string DragWindow::GetSkinFile()
{
    return "<?xml version = \"1.0\" encoding=\"utf-8\"?>"
           "<Window class=\"popup_window\" size=\"90,90\" shadow_snap=\"false\">"
           "    <VBox width=\"stretch\" height=\"stretch\" visible=\"true\" bkcolor=\"bg_window_card\"/>"
           "</Window>";
}

void DragWindow::OnFinalMessage()
{
    Release();
}

void DragWindow::SetDragImage(const std::shared_ptr<IBitmap>& pBitmap)
{
    Box* pBox = GetXmlRoot();
    if (pBox == nullptr) {
        return;
    }

    int32_t nExtraHeight = 0;
    if (pBitmap == nullptr) {
        const size_t nCount = pBox->GetItemCount();
        if (nCount > 0) {
            DragWindowBitmap* pBitmapControl = dynamic_cast<DragWindowBitmap*>(pBox->GetItemAt(nCount - 1));
            if (pBitmapControl != nullptr) {
                pBitmapControl->SetBitmap(nullptr);
            }
        }
        return;
    }
    else {
        const size_t nCount = pBox->GetItemCount();
        for (size_t nItem = 0; nItem < nCount; ++nItem) {
            Control* pControl = pBox->GetItemAt(nItem);
            if (pControl != nullptr) {
                if (pControl->GetFixedHeight().IsAuto()) {
                    UiRect rcClient;
                    GetClientRect(rcClient);
                    nExtraHeight = pControl->EstimateSize(UiSize(rcClient.Width(), rcClient.Height())).cy.GetInt32();
                }
                else {
                    nExtraHeight = pControl->GetFixedHeight().GetInt32();
                }
            }
        }
    }
    const int32_t nImageWidth = pBitmap->GetWidth();
    const int32_t nImageHeight = pBitmap->GetHeight();

    auto pBitmapControl = std::make_unique<DragWindowBitmap>(this);
    pBitmapControl->SetBitmap(pBitmap);
    pBitmapControl->SetAttribute("width", "100%");
    pBitmapControl->SetAttribute("height", "100%");
    pBitmapControl->SetAttribute("bkcolor", "white");
    pBox->AddOwnedItem(std::move(pBitmapControl));

    //Adjust the window size according to the size of the bitmap
    int32_t cx = nImageWidth;
    int32_t cy = nImageHeight + nExtraHeight;
    Dpi().ClientSizeToWindowSize(cx);
    Dpi().ClientSizeToWindowSize(cy);
    Resize(cx, cy, false, false);
}

UiRect DragWindow::CalcWindowRect(const IBitmap* pBitmap, const UiPoint& ptCursor, const DpiManager& dpi)
{
    //Prefetch the initial size and shadow margins from the window XML (shadow margins are in DIP and need conversion)
    WindowCreateAttributes createAttributes;
    GetCreateWindowAttributes(createAttributes);

    //Shadow margins: DIP -> screen coordinates
    UiPadding rcShadow;
    rcShadow.left   = dpi.GetScaleWindowSize(createAttributes.m_rcShadowCorner.left);
    rcShadow.top    = dpi.GetScaleWindowSize(createAttributes.m_rcShadowCorner.top);
    rcShadow.right  = dpi.GetScaleWindowSize(createAttributes.m_rcShadowCorner.right);
    rcShadow.bottom = dpi.GetScaleWindowSize(createAttributes.m_rcShadowCorner.bottom);

    //Client area size: prefer the bitmap size (physical pixels -> screen coordinates); otherwise use the initial size configured in XML
    int32_t nClientWidth = 0;
    int32_t nClientHeight = 0;
    if (pBitmap != nullptr) {
        nClientWidth = pBitmap->GetWidth();
        nClientHeight = pBitmap->GetHeight();
        dpi.ClientSizeToWindowSize(nClientWidth);
        dpi.ClientSizeToWindowSize(nClientHeight);
    }
    if ((nClientWidth <= 0) || (nClientHeight <= 0)) {
        //The initial size configured in XML already includes the shadow; subtract the shadow to get the client area size
        nClientWidth = createAttributes.m_szInitSize.cx;
        nClientHeight = createAttributes.m_szInitSize.cy;
        if (createAttributes.m_bShadowAttached) {
            nClientWidth -= (rcShadow.left + rcShadow.right);
            nClientHeight -= (rcShadow.top + rcShadow.bottom);
        }
        if (nClientWidth < 0) {
            nClientWidth = 0;
        }
        if (nClientHeight < 0) {
            nClientHeight = 0;
        }
    }

    //Keep consistent with AdjustPos positioning rule: the mouse position aligns with the top center of the client area
    UiRect rcWindow;
    rcWindow.left = ptCursor.x - rcShadow.left - nClientWidth / 2;
    rcWindow.top = ptCursor.y - rcShadow.top;
    rcWindow.right = rcWindow.left + nClientWidth + rcShadow.left + rcShadow.right;
    rcWindow.bottom = rcWindow.top + nClientHeight + rcShadow.top + rcShadow.bottom;
    return rcWindow;
}

void DragWindow::AdjustPos()
{
    UiPadding rcCorner = GetCurrentShadowCorner();
    Dpi().ClientSizeToWindowSize(rcCorner);
    UiPoint ptCursor;
    GetCursorPos(ptCursor);
    ptCursor.x -= rcCorner.left;
    ptCursor.y -= rcCorner.top;
    UiRect rc;
    GetWindowRect(rc);
    ptCursor.x -= (rc.right - rc.left - rcCorner.left - rcCorner.right) / 2;
   
    rc.left = ptCursor.x;
    rc.top = ptCursor.y;
    rc.right = rc.left;
    rc.bottom = rc.top;
    SetWindowPos(InsertAfterWnd(), rc.left, rc.top, rc.Width(), rc.Height(), kSWP_NOSIZE | kSWP_SHOWWINDOW | kSWP_NOACTIVATE);
}

}
