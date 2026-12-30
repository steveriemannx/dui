#ifndef UI_RENDER_AUTO_CLIP_H_
#define UI_RENDER_AUTO_CLIP_H_

#include "dui/Core/UiRect.h"

namespace ui
{

class IRender;

/** @class AutoClip
  * @brief Automatically manages the IRender clip region using RAII.
  *
  * This class is a lightweight "scope guard":
  *   - On construction, it sets a rectangular or rounded-rectangle clip region on the bound IRender according to the given parameters;
  *   - On destruction, it automatically restores the IRender clip region to the state before it was set.
  *
  * Recommended usage:
  * @code
  *   void DrawSomething(IRender* pRender, const UiRect& rc)
  *   {
  *       // Sets the clip region when entering this scope and clears it automatically when leaving
  *       AutoClip clip(pRender, rc);
  *
  *       // All drawing operations here are clipped to rc
  *       pRender->DrawRect(...);
  *       // ...
  *   } // <- clip is destroyed here, automatically calling IRender::RestoreClip()
  * @endcode
  *
  * This design avoids:
  *   1. Forgetting to call RestoreClip() and leaking the clip region, affecting later drawing;
  *   2. Duplicating RestoreClip() code across multiple early-return / exception branches.
  *
  * @note This class only holds the externally supplied IRender pointer and does not manage its lifetime.
  *       The caller must ensure pRender stays valid for the lifetime of the AutoClip object.
  */
class DUI_API AutoClip
{
public:
    /** @brief Constructs a rectangular clip guard.
      *
      * When @p bClip is true, the constructor immediately calls
      * IRender::ClipRect(rc), intersecting @p rc with the current clip region as the new clip region;
      * when @p bClip is false, this object performs no operation on IRender,
      * and does not call RestoreClip() on destruction, acting as a no-op guard.
      *
      * @param [in] pRender Pointer to the target render object; must stay valid for the lifetime of AutoClip.
      *                    nullptr is not allowed when @p bClip is true.
      * @param [in] rc      Rectangular clip region to set (coordinates relative to the top-left of the current render target).
      * @param [in] bClip   Whether to enable clipping. Defaults to true.
      *                    Passing false is useful for template/generic code that controls clipping with a single variable.
      */
    AutoClip(IRender* pRender, const UiRect& rc, bool bClip = true);

    /** @brief Constructs a rounded-rectangle clip guard.
      *
      * When @p bClip is true, the constructor immediately calls
      * IRender::ClipRoundRect(rcRound, fRoundWidth, fRoundHeight),
      * intersecting a rounded rectangle with the current clip region as the new clip region;
      * when @p bClip is false, this object performs no operation on IRender.
      *
      * @param [in] pRender      Pointer to the target render object; must stay valid for the lifetime of AutoClip.
      *                        nullptr is not allowed when @p bClip is true.
      * @param [in] rcRound      Bounding rectangle of the rounded-rectangle clip region (coordinates relative to the top-left of the current render target).
      * @param [in] fRoundWidth  Horizontal corner radius (X direction corner radius).
      * @param [in] fRoundHeight Vertical corner radius (Y direction corner radius).
      * @param [in] bClip        Whether to enable clipping. Defaults to true.
      */
    AutoClip(IRender* pRender, const UiRect& rcRound, float fRoundWidth, float fRoundHeight, bool bClip = true);

    /** @brief Destructor.
      *
      * Calls IRender::RestoreClip() to restore the render state to what it was before clipping,
      * if and only if clipping was actually enabled at construction (m_bClip is true) and m_pRender is valid.
      *
      * @note The destructor does not throw exceptions.
      */
    ~AutoClip();

    /** @brief Copy construction is disabled.
      *
      * AutoClip is a "scope guard" whose semantics are "set clipping on construction, clear clipping on destruction".
      * If copying were allowed, two objects would hold the same m_nClipState, and RestoreClip would be called twice
      * on the same render state during destruction, restoring the clip state twice (corrupting drawing results).
      * Therefore copy construction and copy assignment are explicitly disabled.
      */
    AutoClip(const AutoClip&) = delete;

    /** @brief Copy assignment is disabled (same reason as copy construction).
      */
    AutoClip& operator=(const AutoClip&) = delete;

private:
    /** @brief Pointer to the bound render object.
      *  May be non-null only when clipping is enabled (m_bClip == true).
      *  Does not own the object; the caller manages its lifetime.
      */
    IRender* m_pRender;

    /** Device context flag for the clip region
    */
    int32_t m_nClipState;

    /** @brief Indicates whether this construction actually set a clip region.
      *  - true  : ClipRect/ClipRoundRect was called on construction; RestoreClip is needed on destruction;
      *  - false : No clipping was set (the caller passed bClip=false or pRender is invalid);
      *            no cleanup is needed on destruction.
      */
    bool m_bClip;
};

} // namespace ui

#endif // UI_RENDER_AUTO_CLIP_H_
