#ifndef UI_LAYOUT_VFLOWLAYOUT_H_
#define UI_LAYOUT_VFLOWLAYOUT_H_

#include "dui/Layout/Layout.h"

namespace ui 
{

/** Vertical flow layout: child controls are arranged sequentially along the vertical direction; when the height of the target area is exceeded, layout automatically wraps to a new column
 *  Horizontal alignment: none by default; during layout, child controls are arranged according to the alignment specified by each child control itself (within the same column)
 *  Vertical alignment: top-aligned by default; the vertical alignment specified by child controls themselves has no effect
 */
class DUI_API VFlowLayout : public Layout
{
    typedef Layout BaseClass;
public:
    /** Distribution mode along the main axis (vertical direction)
    */
    enum class JustifyContent
    {
        kNotSet,        //Not set: keep the original behavior of child_valign
        kStart,         //Start (top) aligned
        kCenter,        //Center
        kEnd,           //End (bottom) aligned
        kSpaceBetween,  //Space between: align both ends and distribute remaining space evenly between adjacent items
        kSpaceAround,   //Space around: distribute remaining space on both sides of each item (half spacing at the start and end)
        kSpaceEvenly    //Space evenly: all gaps (including start and end) are equal
    };

public:
    VFlowLayout();

    /** Layout type
    */
    virtual LayoutType GetLayoutType() const override { return LayoutType::VFlowLayout; }

    /** Get the main-axis distribution mode
    */
    JustifyContent GetJustifyContent() const { return m_justifyContent; }

    /** Set the main-axis distribution mode (triggers re-layout when the value changes and an Owner exists)
    */
    void SetJustifyContent(JustifyContent justifyContent);

    /** Adjust the position and size of all inner child controls according to the layout policy
     * @param [in] items Child control list
     * @param [in] rc Current container position and size information, including padding but excluding margins
     * @param [in] bEstimateOnly true means only evaluate without adjusting control positions; false means adjust control positions
     * @return Returns the final layout width and height after arrangement, including the Box container padding but excluding the Box container's own margins (used when the container supports scrollbars)
     */
    virtual UiSize64 ArrangeChildren(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly = false) override;

    /** Estimate the container layout size based on inner child control sizes (used to evaluate the size of controls whose width or height is "auto"; stretched child controls are not included in the size estimation)
     * @param [in] items Child control list
     * @param [in] szAvailable Available width and height of the container, including the padding allocated to the container but excluding the margins allocated to the container
     * @return Returns the final layout size information (width and height) after arrangement, including the Box container's own padding but excluding its own margins;
     */
    virtual UiSize64 EstimateLayoutSize(const std::vector<Control*>& items, UiSize szAvailable) override;

    /** Set layout attributes
     * @param [in] strName Name of the attribute to set
     * @param [in] strValue Value of the attribute to set
     * @param [in] dpiManager DPI management interface
     * @return true if set successfully, false if the attribute does not exist
     */
    virtual bool SetAttribute(const std::string& strName,
                              const std::string& strValue,
                              const DpiManager& dpiManager) override;

private:
    /** Adjust the position information of all inner controls
     * @param [in] items Control list
     * @param [in] rc Current container position information, including padding but excluding margins
     * @param [in] bEstimateOnly true means only evaluate without adjusting control positions; false means adjust control positions
     * @param [in] bEstimateLayoutSize Whether this is currently used to estimate the control size (the "auto" attribute); in this case, the handling of stretched controls differs
     * @return Returns the final box width and height information after arrangement, including the Owner Box padding, excluding margins
     */
    UiSize64 ArrangeChildInternal(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly, bool bEstimateLayoutSize) const;

private:
    /** Distribution mode along the main axis (vertical direction)
    */
    JustifyContent m_justifyContent;
};

} // namespace ui

#endif // UI_LAYOUT_VFLOWLAYOUT_H_
