#include "dui/Core/DragWindow.h"
#include "dui/Core/GlobalManager.h"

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
            UiRect rcCorners;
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
            drawParam.rcImageBorder = UiMargin(rcCorners.left, rcCorners.top, rcCorners.right, rcCorners.bottom);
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
           "<Window size=\"90,90\" shadow_snap=\"false\">"
           "    <VBox width=\"stretch\" height=\"stretch\" visible=\"true\" bkcolor=\"white\"/>"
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

    DragWindowBitmap* pBitmapControl = new DragWindowBitmap(this);
    pBitmapControl->SetBitmap(pBitmap);
    pBitmapControl->SetAttribute("width", "100%");
    pBitmapControl->SetAttribute("height", "100%");
    pBitmapControl->SetAttribute("bkcolor", "white");
    pBox->AddItem(pBitmapControl);

    //Adjust the window size according to the size of the bitmap
    int32_t cx = nImageWidth;
    int32_t cy = nImageHeight + nExtraHeight;
    Dpi().ClientSizeToWindowSize(cx);
    Dpi().ClientSizeToWindowSize(cy);
    Resize(cx, cy, false, false);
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
