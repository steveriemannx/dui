#ifndef UI_CONTROL_TRAFFICLIGHTS_H_
#define UI_CONTROL_TRAFFICLIGHTS_H_

#include "dui/dui_defs.h"
#include "dui/Core/Control.h"

namespace ui
{
/** Self-drawn red/yellow/green window buttons ("traffic lights").
 *
 * Painted by dui itself, so the window can draw a native-looking title bar
 * without a system decoration. Two styles:
 *
 *  - kMacOS (default): the macOS title bar - 14pt circles at the macOS
 *    positions, the macOS colors, and the "x" / "-" / expand glyphs revealed
 *    while the pointer is on the group.
 *  - kPolluxOS: what the PolluxDesk compositor paints - 16px circles at
 *    x = 14 + i*22 in a 28px bar, the compositor's colors and its inactive
 *    grey, so a window drawn by dui looks like a compositor-decorated one.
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

    /** Geometry, colors and glyph metrics of one style. Public so the .cpp can
     *  build one per style; not part of the control API otherwise. The centers
     *  are in points, scaled by the DPI factor at paint/hit-test time; the glyph
     *  sizes are tied to the macOS circle radius and scale with the radius.
     */
    struct Metrics
    {
        float centerX[3];  // close, minimize, zoom (button centers)
        float radius;      // visual circle radius
        float hitRadius;   // hit-test radius (slightly larger)
        UiColor close;
        UiColor closePressed;
        UiColor minimize;
        UiColor minimizePressed;
        UiColor zoom;
        UiColor zoomPressed;
        UiColor inactive;
    };

    TrafficLights(Window* pWindow);

    /** Pick the geometry and colors; kMacOS when not called. */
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
