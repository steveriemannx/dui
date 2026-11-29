#ifndef UI_CONTROL_TRAFFICLIGHTS_H_
#define UI_CONTROL_TRAFFICLIGHTS_H_

#include "dui/dui_defs.h"
#include "dui/Core/Control.h"

namespace ui
{
/** Self-drawn red/yellow/green window buttons ("traffic lights").
 *
 * Painted by dui itself, so the window can draw a native-looking title bar
 * without a system decoration. The colors are the macOS ones and the two
 * geometries are the same design at two scales:
 *
 *  - kMacOS: the native macOS metrics (14pt circles at centers 15.75/38.5/61.5)
 *    used by the macOS caption bar.
 *  - kPolluxOS: the same design scaled by 1.2 for the 1x (non-Retina) PolluxOS
 *    desktop, whose title bar is 38px tall with 16px circles at 18.9/46.2/73.8
 *    - the size the native macOS title bar has in screen-area proportion.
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

    enum class Style
    {
        kMacOS = 0,
        kPolluxOS = 1,
    };

    /** Geometry of one style: circle centers (in points, DPI scaled at paint
     *  time), the visual radius and the slightly larger hit radius.
     */
    struct Metrics
    {
        float centerX[3];  // close, minimize, zoom (button centers)
        float radius;      // visual circle radius
        float hitRadius;   // hit-test radius
    };

    TrafficLights(Window* pWindow);

    /** Pick the geometry; kMacOS when not called. */
    void SetStyle(Style style);
    Style GetStyle() const { return m_style; }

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

    Style m_style = Style::kMacOS;
    Metrics m_metrics;
    bool m_bWindowActive = true;
    ClickZone m_hoverZone = ClickZone::kNone;
    ClickZone m_pressedZone = ClickZone::kNone;
    ClickZone m_clickedZone = ClickZone::kNone;
};

} // namespace ui

#endif // UI_CONTROL_TRAFFICLIGHTS_H_
