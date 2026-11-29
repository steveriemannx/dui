#ifndef UI_CONTROL_TRAFFICLIGHTS_H_
#define UI_CONTROL_TRAFFICLIGHTS_H_

#include "dui/dui_defs.h"
#include "dui/Core/Control.h"

namespace ui
{
/** Self-drawn red/yellow/green window buttons ("traffic lights").
 *
 * Painted by dui itself, so the window can draw a native-looking title bar
 * without a system decoration. The geometry and colors are the native macOS
 * ones (14pt circles at the macOS positions, the macOS colors, and the "x" /
 * "-" / expand glyphs revealed while the pointer is on the group), so the
 * PolluxOS self-drawn title bar uses the same control and matches macOS too.
 *
 * The control reports a click through the standard kEventClick; the window
 * reads GetClickedZone() to dispatch it (green = toggle fullscreen, which is
 * both the macOS and the PolluxDesk behavior).
 */
class DUI_API TrafficLights : public Control
{
public:
    enum class ClickZone
    {
        kClose = 0,
        kMinimize = 1,
        kZoom = 2,
        kNone = 3,
    };

    TrafficLights(Window* pWindow);

    /** Set the window activation state: true keeps the buttons colored,
     *  false switches them to the style's inactive grey.
     */
    void SetWindowActive(bool bActive);
    bool IsWindowActive() const { return m_bWindowActive; }

    /** The button zone of the most recent click (read inside the click handler). */
    ClickZone GetClickedZone() const { return m_clickedZone; }

protected:
    void Paint(IRender* pRender, const UiRect& rcPaint) override;
    void HandleEvent(const EventArgs& msg) override;
    bool CanPlaceCaptionBar() const override { return true; }

private:
    ClickZone HitTestZone(const UiPoint& pt) const;
    UiColor GetZoneColor(ClickZone zone, bool bPressed) const;
    /** Paint the glyphs shown inside the circles while the pointer is on them:
     *  "x" (close), "-" (minimize) and the two facing triangles (zoom).
     *  @param [in] cx Window-absolute x of the three circle centers
     *  @param [in] cy Window-absolute y of the circle centers
     */
    void PaintGlyphs(IRender* pRender, float fScale, const float (&cx)[3], float cy) const;

    bool m_bWindowActive = true;
    ClickZone m_hoverZone = ClickZone::kNone;
    ClickZone m_pressedZone = ClickZone::kNone;
    ClickZone m_clickedZone = ClickZone::kNone;
};

} // namespace ui

#endif // UI_CONTROL_TRAFFICLIGHTS_H_
