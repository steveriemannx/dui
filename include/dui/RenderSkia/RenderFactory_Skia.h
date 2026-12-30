#ifndef UI_RENDER_SKIA_RENDER_FACTORY_H_
#define UI_RENDER_SKIA_RENDER_FACTORY_H_

#include "dui/Render/IRender.h"
#include <memory>

class SkFontMgr;

namespace ui 
{

/** RenderFactory_Skia is the Skia implementation of IRenderFactory, used to create rendering resources for the Skia backend. Key features:
 *  1. Create basic rendering objects such as fonts, pens, brushes, paths, matrices and bitmaps
 *  2. Create bitmap render objects, offscreen render objects and window render objects
 *  3. Manage and share the font manager and encapsulate Skia-related implementation details
 */
class RenderFactory_Skia : public IRenderFactory
{
public:
    RenderFactory_Skia();
    RenderFactory_Skia(const RenderFactory_Skia& r) = delete;
    RenderFactory_Skia& operator = (const RenderFactory_Skia& r) = delete;
    virtual ~RenderFactory_Skia() override;

    /// Override base class methods; see the base class declaration for details: create basic rendering objects
    virtual IFont* CreateIFont() override;
    virtual IPen* CreatePen(UiColor color, float fWidth = 1.0f) override;
    virtual IBrush* CreateBrush(UiColor color) override;
    virtual IPath* CreatePath() override;
    virtual IMatrix* CreateMatrix() override;
    virtual IBitmap* CreateBitmap() override;
    virtual IBitmap* CreateBitmap(uint32_t nWidth, uint32_t nHeight, AlphaType alphaType) override;

    /** Create a Render object that draws directly to the specified bitmap (zero-copy)
    * @param [in] pBitmap Bitmap of the drawing target
    * @param [in] spRenderDpi Associated DPI conversion interface
    */
    virtual std::unique_ptr<IRender> CreateBitmapRender(IBitmap* pBitmap,
                                                        const IRenderDpiPtr& spRenderDpi = nullptr) override;

    /** Query whether the specified backend supports offscreen rendering
    * @param [in] backendType Backend type to query
    */
    virtual bool IsOffscreenBackendSupported(RenderBackendType backendType) const override;

    /** Create an offscreen render object (not associated with any window)
    * @param [in] nWidth Canvas width (physical pixels), may be 0
    * @param [in] nHeight Canvas height (physical pixels), may be 0
    * @param [in] spRenderDpi Associated DPI conversion interface
    * @param [in] backendType Offscreen rendering backend
    * @param [in] alphaType Canvas alpha type
    */
    virtual std::unique_ptr<IRender> CreateOffscreenRender(uint32_t nWidth, uint32_t nHeight,
                                                           const IRenderDpiPtr& spRenderDpi = nullptr,
                                                           RenderBackendType backendType = RenderBackendType::kRaster_BackendType,
                                                           AlphaType alphaType = AlphaType::kPremul) override;

    /** Create a window Render object
    * @param [in] spRenderDpi Associated DPI conversion interface
    * @param [in] platformData Platform-related data; on Windows this value is the window handle
    * @param [in] backendType Backend rendering method
    * @param [in] nMsaaSampleCount MSAA sample count (0 means use the default value; minimum value is 1, invalid values are treated as 1)
    * @param [in] bDisableVsync Whether to disable vertical sync (true means disabled, false means enabled)
    */
    virtual IRenderWindow* CreateWindowRender(const IRenderDpiPtr& spRenderDpi,
                                              void* platformData,
                                              RenderBackendType backendType = RenderBackendType::kRaster_BackendType,
                                              int32_t nMsaaSampleCount = 0,
                                              bool bDisableVsync = kDefaultDisableVsync) override;

    /** Get the font manager interface (each factory shares one object)
    */
    virtual IFontMgr* GetFontMgr() const override;

private:
    /** Internal implementation class
    */
    class TImpl;
    std::unique_ptr<TImpl> m_impl;
};

} // namespace ui

#endif // UI_RENDER_SKIA_RENDER_FACTORY_H_
