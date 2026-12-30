#include "ScreenColorPicker.h"
#include "dui/Control/Label.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/ScreenCapture.h"
#include <memory>
#include <string>

namespace ui
{
class ScreenColorPreview : public Label
{
    typedef Label BaseClass;
public:
    explicit ScreenColorPreview(Window* pWindow):
        Label(pWindow)
    {
    }
    /** Entry function for drawing the background image
    * @param[in] pRender Specified drawing area
    */
    virtual void PaintBkImage(IRender* pRender) override
    {
        BaseClass::PaintBkImage(pRender);
        if (pRender == nullptr) {
            return;
        }
        if (m_spBitmap == nullptr) {
            return;
        }
        if (m_spBitmap->GetWidth() < 1) {
            return;
        }
        UiRect rc = GetRect();
        UiRect rcPaint = GetPaintRect();
        IBitmap* pBitmap = m_spBitmap.get();
        if (pBitmap == nullptr) {
            return;
        }
        UiRect rcDest = rc;
        rcDest.bottom = rcDest.top + rcDest.Width() * pBitmap->GetHeight() / pBitmap->GetWidth(); //Keep the original image's aspect ratio

        UiRect rcSource;
        rcSource.left = 0;
        rcSource.top = 0;
        rcSource.right = rcSource.left + pBitmap->GetWidth();
        rcSource.bottom = rcSource.top + pBitmap->GetHeight();

        uint8_t uFade = 255;
        IMatrix* pMatrix = nullptr;
        if (pBitmap != nullptr) {        
            ImageDrawParam drawParam;
            drawParam.uFade = uFade;
            drawParam.pMatrix = pMatrix;
            drawParam.rcPaint = rcPaint;
            pRender->DrawImage(pBitmap, rcDest, rcSource, drawParam);
            if (GetTopBorderSize() > 0) {
                pRender->DrawRect(UiRectF::MakeFromRect(rcDest), GetUiColor(GetBorderColor(kControlStateNormal)), GetTopBorderSize());
            }
        }

        //Draw the circle at the preview center point
        UiPoint centerPt = rcDest.Center();
        float fRadius = Dpi().GetScaleFloat(6);
        UiColor penColor = UiColor(UiColors::Brown);
        float fWidth = Dpi().GetScaleFloat(2);
        pRender->DrawCircle(UiPointF::MakeFromPoint(centerPt), fRadius, penColor, fWidth);
    }

    /** Get the capture size (width and height) of the preview bitmap
    */
    void GetPreviewBitmapSize(int32_t& nPreviewWidth, int32_t& nPreviewHeight) const
    {
        nPreviewWidth = GetWidth() / 16;
        if ((nPreviewWidth % 2) != 0) {
            nPreviewWidth += 1;
        }
        nPreviewHeight = nPreviewWidth / 2;//Aspect ratio is 2:1
        if ((nPreviewHeight % 2) != 0) {
            nPreviewHeight += 1;
        }
    }

    /** Set the preview bitmap
    */
    void SetPreviewBitmap(const std::shared_ptr<IBitmap>& spBitmap)
    {
        m_spBitmap = spBitmap;
        Invalidate();
    }

private:
    /** Screen color picker preview bitmap
    */
    std::shared_ptr<IBitmap> m_spBitmap;
};

/** Screen color picker control
*/
class ScreenColorPicker : public Control
{
    typedef Control BaseClass;
public:
    explicit ScreenColorPicker(Window* pWindow):
        Control(pWindow),
        m_cursorId(0),
        m_pColorPreview(nullptr)
    {
    }

    virtual ~ScreenColorPicker() override
    {
        m_pColorPreview = nullptr;
        m_selColor = UiColor();
    }

    /** Set specified control attributes
     */
    virtual void SetAttribute(const std::string& strName, const std::string& strValue2) override
    {
        std::string strValue = GetExpandVarStrings(strValue2);
        if (strName == "cursor_file") {
            m_cursorFile = strValue;
        }
        else {
            BaseClass::SetAttribute(strName, strValue);
        }
    }

    /** Set the screen bitmap
    */
    void SetBitmap(const std::shared_ptr<IBitmap>& spBitmap)
    {
        m_spBitmap = spBitmap;
    }

    /** Set the preview control interface
    */
    void SetColorPreview(ScreenColorPreview* pColorPreview)
    {
        m_pColorPreview = pColorPreview;
    }

    /** Get the selected color value
    */
    UiColor GetSelColor() const 
    {
        return m_selColor;
    }

private:
    /** Entry function for drawing the background image
    * @param[in] pRender Specified drawing area
    */
    virtual void PaintBkImage(IRender* pRender) override
    {
        BaseClass::PaintBkImage(pRender);
        if (pRender == nullptr) {
            return;
        }
        if (m_spBitmap == nullptr) {
            return;
        }
        UiRect rc = GetRect();
        UiRect rcPaint = GetPaintRect();
        IBitmap* pBitmap = m_spBitmap.get();
        UiRect rcDest = rc;
        UiRect rcSource;
        rcSource.left = 0;
        rcSource.top = 0;
        rcSource.right = rcSource.left + rc.Width();
        rcSource.bottom = rcSource.top + rc.Height();
        uint8_t uFade = 255;
        IMatrix* pMatrix = nullptr;

        if (pBitmap != nullptr) {
            ImageDrawParam drawParam;
            drawParam.uFade = uFade;
            drawParam.pMatrix = pMatrix;
            drawParam.rcPaint = rcPaint;
            pRender->DrawImage(pBitmap, rcDest, rcSource, drawParam);
        }
    }

    /** Set the cursor shape
    */
    virtual bool OnSetCursor(const EventArgs& /*msg*/) override
    {
        if (m_cursorId != 0) {
            GlobalManager::Instance().Cursor().SetCursorByID(m_cursorId);
        }
        else if (!m_cursorFile.empty()) {
            if (GlobalManager::Instance().Cursor().SetImageCursor(GetWindow(), FilePath(m_cursorFile.c_str()))) {
                m_cursorId = GlobalManager::Instance().Cursor().GetCursorID();
            }
        }
        
        return true;
    }

    /** Left mouse button down: select color
    */
    virtual bool ButtonDown(const EventArgs& msg) override
    {
        bool bRet = BaseClass::ButtonDown(msg);
        if (msg.IsSenderExpired()) {
            return false;
        }

        //Update selected color
        m_selColor = GetMousePosColor(msg.ptMouse);

        Window* pWindow = GetWindow();
        if (pWindow != nullptr) {
            pWindow->CloseWnd();
        }
        return bRet;
    }

    /** Mouse move: update the color at the cursor position to the preview control
    */
    virtual bool MouseMove(const EventArgs& msg) override
    {
        if (m_pColorPreview == nullptr) {
            return true;
        }
        const int32_t offset = Dpi().GetScaleInt(36);
        const UiRect rcPickker = GetRect();
        const UiRect rcPreview = m_pColorPreview->GetRect();
        UiRect rcPreviewNew;
        if ((msg.ptMouse.x + offset + rcPreview.Width()) > rcPickker.right) {
            //Display on the left
            rcPreviewNew.left = msg.ptMouse.x - offset - rcPreview.Width();
        }
        else {
            //Display on the right
            rcPreviewNew.left = msg.ptMouse.x + offset;                
        }
        rcPreviewNew.right = rcPreviewNew.left + rcPreview.Width();

        if ((msg.ptMouse.y + offset + rcPreview.Height()) > rcPickker.bottom) {
            //Display above
            rcPreviewNew.top = msg.ptMouse.y - offset - rcPreview.Height();
        }
        else {
            //Display below
            rcPreviewNew.top = msg.ptMouse.y + offset;
        }
        rcPreviewNew.bottom = rcPreviewNew.top + rcPreview.Height();
        m_pColorPreview->SetPos(rcPreviewNew);

        //Update preview bitmap
        std::shared_ptr<IBitmap> spBitmap = GetMousePosBitmap(msg.ptMouse);
        m_pColorPreview->SetPreviewBitmap(spBitmap);

        //Update preview color
        UiColor selColor = GetMousePosColor(msg.ptMouse);
        if (!selColor.IsEmpty()) {
            //Set background color
            m_pColorPreview->SetBkColor(selColor);

            //Set text
            std::string text = m_pColorPreview->GetColorString(selColor);
            m_pColorPreview->SetText(text);
            m_pColorPreview->SetAttribute("text_align", "hcenter,vcenter");
            m_pColorPreview->SetTextPadding(UiPadding(0, m_pColorPreview->GetHeight() / 2, 0, 0), false);
            //Set text color
            UiColor textColor = UiColor(255 - selColor.GetR(), 255 - selColor.GetG(), 255 - selColor.GetB());
            m_pColorPreview->SetStateTextColor(kControlStateNormal, m_pColorPreview->GetColorString(textColor));
        }
        return true;
    }

    /** Get the color value at the mouse position
    */
    UiColor GetMousePosColor(const UiPoint& pt) const
    {
        UiColor selColor;
        const UiRect rcPickker = GetRect();
        if (m_spBitmap != nullptr) {
            const uint32_t* pPixelBits = (const uint32_t*)m_spBitmap->GetPixelBits();
            if (pPixelBits != nullptr) {
                const int32_t nWidth = (int32_t)m_spBitmap->GetWidth();
                const int32_t nHeight = (int32_t)m_spBitmap->GetHeight();
                int32_t nColumn = pt.x - rcPickker.left;
                int32_t nRow = pt.y - rcPickker.top;
                if (nColumn >= nWidth) {
                    nColumn = nWidth - 1;
                }
                if (nColumn < 0) {
                    nColumn = 0;
                }
                if (nRow >= nHeight) {
                    nRow = nHeight - 1;
                }
                if (nRow < 0) {
                    nRow = 0;
                }
                int32_t colorXY = nRow * nWidth + nColumn;
                ASSERT(colorXY < nWidth * nHeight);
                uint32_t colorValue = pPixelBits[colorXY];
                selColor = UiColor(colorValue);
#ifdef DUI_BUILD_FOR_WIN
                //SDL_PIXELFORMAT_BGRA32
                selColor = UiColor(selColor.GetR(), selColor.GetG(), selColor.GetB());
#else
                //SDL_PIXELFORMAT_RGBA32
                selColor = UiColor(selColor.GetB(), selColor.GetG(), selColor.GetR());
#endif
            }
        }
        return selColor;
    }

    /** Get a bitmap around the mouse position
    */
    std::shared_ptr<IBitmap> GetMousePosBitmap(const UiPoint& pt) const
    {
        std::shared_ptr<IBitmap> spBitmap;
        if (m_pColorPreview == nullptr) {
            return spBitmap;
        }
        int32_t nPreviewWidth = 0;
        int32_t nPreviewHeight = 0;
        m_pColorPreview->GetPreviewBitmapSize(nPreviewWidth, nPreviewHeight);
        if ((nPreviewWidth <= 0) || (nPreviewHeight <= 0)) {
            return spBitmap;
        }

        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        ASSERT(pRenderFactory != nullptr);
        if (pRenderFactory != nullptr) {
            spBitmap.reset(pRenderFactory->CreateBitmap());
        }
        if (spBitmap == nullptr) {
            return spBitmap;
        }
        if (!spBitmap->Init(nPreviewWidth, nPreviewHeight, nullptr)) {
            return nullptr;
        }
        uint32_t* pDestPixelBits = (uint32_t*)spBitmap->LockPixelBits();
        if (pDestPixelBits == nullptr) {
            return nullptr;
        }

        int32_t destColorIndex = 0;
        const UiRect rcPickker = GetRect();
        if (m_spBitmap != nullptr) {
            const uint32_t* pPixelBits = (const uint32_t*)m_spBitmap->GetPixelBits();
            if (pPixelBits != nullptr) {
                const int32_t nWidth = (int32_t)m_spBitmap->GetWidth();
                const int32_t nHeight = (int32_t)m_spBitmap->GetHeight();
                for (int32_t y = pt.y - nPreviewHeight / 2; y < (pt.y + nPreviewHeight / 2); ++y) {
                    for (int32_t x = pt.x - nPreviewWidth / 2; x < (pt.x + nPreviewWidth / 2); ++x ) {                    
                        int32_t nColumn = x - rcPickker.left;
                        int32_t nRow = y - rcPickker.top;
                        if (nColumn >= nWidth) {
                            nColumn = nWidth - 1;
                        }
                        if (nColumn < 0) {
                            nColumn = 0;
                        }
                        if (nRow >= nHeight) {
                            nRow = nHeight - 1;
                        }
                        if (nRow < 0) {
                            nRow = 0;
                        }
                        int32_t colorXY = nRow * nWidth + nColumn;
                        ASSERT(colorXY < nWidth * nHeight);
                        ASSERT(destColorIndex < (int32_t)spBitmap->GetWidth() * (int32_t)spBitmap->GetHeight());
                        pDestPixelBits[destColorIndex++] = pPixelBits[colorXY];
                    }
                }
            }
            ASSERT(destColorIndex == (int32_t)(spBitmap->GetWidth() * spBitmap->GetHeight()));
        }
        spBitmap->UnLockPixelBits();
        return spBitmap;
    }

private:
    /** Cursor ID
    */
    CursorID m_cursorId;

    /** Cursor file name
    */
    UiString m_cursorFile;

    /** Screen bitmap
    */
    std::shared_ptr<IBitmap> m_spBitmap;

    /** Preview control interface
    */
    ScreenColorPreview* m_pColorPreview;

    /** Selected color
    */
    UiColor m_selColor;
};

/** Screen color picking window (fullscreen)
*/

ScreenColorPickerWnd::ScreenColorPickerWnd() :
    m_pScreenColorPicker(nullptr)
{
}

std::string ScreenColorPickerWnd::GetSkinFolder()
{
    return DUI_PUBLIC_RES_DIR;
}

std::string ScreenColorPickerWnd::GetSkinFile()
{
    return "color/screen_color_picker.xml";
}

Control* ScreenColorPickerWnd::CreateControl(const std::string& strClass)
{
    if (strClass == "ScreenColorPicker") {
        if (m_pScreenColorPicker == nullptr) {
            m_pScreenColorPicker = new ScreenColorPicker(this);
            if (m_spBitmap != nullptr) {
                m_pScreenColorPicker->SetBitmap(m_spBitmap);
                m_spBitmap.reset();
            }
        }
        return m_pScreenColorPicker;
    }
    else if (strClass == "ScreenColorPreview") {
        ScreenColorPreview* pScreenColorPreview = new ScreenColorPreview(this);
        if (m_pScreenColorPicker != nullptr) {
            m_pScreenColorPicker->SetColorPreview(pScreenColorPreview);
        }
        return pScreenColorPreview;
    }
    return nullptr;
}

void ScreenColorPickerWnd::OnWindowExitFullscreen()
{
    BaseClass::OnWindowExitFullscreen();
    CloseWnd();
}

bool ScreenColorPickerWnd::ScreenCapture(const Window* pWindow)
{
    m_spBitmap = ScreenCapture::CaptureBitmap(pWindow);
    return m_spBitmap != nullptr;
}

UiColor ScreenColorPickerWnd::GetSelColor() const
{
    UiColor selColor;
    if (m_pScreenColorPicker != nullptr) {
        selColor = m_pScreenColorPicker->GetSelColor();
    }
    return selColor;
}

} // namespace ui
