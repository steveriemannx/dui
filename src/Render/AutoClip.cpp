// AutoClip.cpp
// -----------------------------------------------------------------------------
// Implementation of the AutoClip class.
// This file implements a RAII-style "clip region scope guard":
//   - On construction, based on the parameters passed by the caller, calls IRender::ClipRect or
//     IRender::ClipRoundRect to set a new clip region;
//   - On destruction, if a clip region was actually set, calls IRender::RestoreClip
//     to restore the rendering state to what it was before.
//
// This lets callers manage clip regions "automatically" through a simple local variable declaration,
// avoiding clip region leaks when cleanup is forgotten or an early return occurs.
// -----------------------------------------------------------------------------

#include "dui/Render/AutoClip.h"
#include "dui/Render/IRender.h"

namespace ui
{

// Construct a rectangular clip guard.
// Behavior:
//   1. Default-initialize members: m_pRender = nullptr, m_bClip = false;
//   2. Only when bClip is true does it actually attempt to set a clip region on IRender;
//   3. When clipping is enabled, pRender must be non-null; ASSERT reports this in Debug,
//      and in Release it will not crash even if pRender is null (null protection is done in the destructor).
AutoClip::AutoClip(IRender* pRender, const UiRect& rc, bool bClip)
{
    // First initialize members to a safe state to prevent misuse of the object on the bClip=false path
    m_pRender = nullptr;
    m_bClip = false;
    m_nClipState = -1;

    if (bClip) {
        // Debug assertion: a valid render object pointer must be passed when clipping is enabled
        ASSERT(pRender != nullptr);

        // Save the render object pointer for calling RestoreClip in the destructor
        m_pRender = pRender;

        // Second null check: avoid dereferencing a null pointer in Release builds
        if (m_pRender != nullptr) {
            // Set the rectangular clip region; internally intersects with the current clip region and saves the old state
            m_nClipState = m_pRender->ClipRect(rc);
            // ClipRect returning -1 means "no clip was actually set" (for example, the render object is unavailable);
            // in this case the destructor must not call RestoreClip(-1), because that argument violates the IRender contract
            // (nState must be successfully returned by ClipRect/ClipRoundRect), triggering ASSERT in Debug.
            // Note: passing an empty rectangle is valid input; it returns a valid flag and produces an empty clip region (IsClipEmpty is true),
            //       and the destructor still needs to restore normally.
            m_bClip = (m_nClipState >= 0);
        }
    }
}

// Construct a rounded rectangle clip guard.
// Behavior is the same as the rectangular version, except it ultimately calls ClipRoundRect.
AutoClip::AutoClip(IRender* pRender, const UiRect& rcRound,
                   float fRoundWidth, float fRoundHeight, bool bClip)
{
    // Likewise, first reset members to a safe state
    m_pRender = nullptr;
    m_bClip = false;
    m_nClipState = -1;

    if (bClip) {
        ASSERT(pRender != nullptr);

        m_pRender = pRender;

        if (m_pRender != nullptr) {
            // Set the rounded rectangle clip region; internally intersects with the current clip region and saves the old state
            m_nClipState = m_pRender->ClipRoundRect(rcRound, fRoundWidth, fRoundHeight);
            // Same as rectangular clipping: returning -1 means no clip was actually set, so RestoreClip must not (and should not) be called in the destructor
            m_bClip = (m_nClipState >= 0);
        }
    }
}

// Destructor: clear the clip region only when a clip was actually set and the render object is valid.
// Benefits:
//   1. Symmetric with construction — ClipRect/ClipRoundRect is paired with RestoreClip;
//   2. For a "no-op" guard with bClip=false, the destructor has no side effects;
//   3. The m_pRender != nullptr check guarantees that even in Release it will not
//      call RestoreClip on a null pointer, avoiding crashes.
AutoClip::~AutoClip()
{
    if (m_bClip && (m_pRender != nullptr)) {
        // Clear the current clip region and restore the most recently saved state
        m_pRender->RestoreClip(m_nClipState);
    }
}

} // namespace ui
