#ifndef UI_LAYOUT_HFLOWLAYOUT_H_
#define UI_LAYOUT_HFLOWLAYOUT_H_

#include "dui/Layout/Layout.h"

namespace ui 
{

/** Horizontal flow layout: child controls are arranged left to right in the horizontal direction and wrap automatically when exceeding the target area width
 *  Horizontal alignment: defaults to left alignment; alignment specified by child controls themselves does not take effect
 *  Vertical alignment: defaults to none; the layout arranges child controls according to their own alignment (within the same row)
 */
class DUI_API HFlowLayout : public Layout
{
    typedef Layout BaseClass;
public:
    /** Distribution mode of the main axis (horizontal direction)
    */
    enum class JustifyContent
    {
        kNotSet,        //Not set: keeps the existing behavior of child_halign
        kStart,         //Align to the start
        kCenter,        //Center
        kEnd,           //Align to the end
        kSpaceBetween,  //Justify: distribute remaining space evenly between adjacent items
        kSpaceAround,   //Space evenly around each item (half spacing at each end)
        kSpaceEvenly    //All gaps (including both ends) are equal
    };

public:
    HFlowLayout();

    /** Layout type
    */
    virtual LayoutType GetLayoutType() const override { return LayoutType::HFlowLayout; }

    /** Get the main axis distribution mode
    */
    JustifyContent GetJustifyContent() const { return m_justifyContent; }

    /** Set the main axis distribution mode (triggers re-layout when the value changes and an Owner exists)
    */
    void SetJustifyContent(JustifyContent justifyContent);

    /** Adjust the position and size of all child controls according to the layout strategy
     * @param [in] items List of child controls
     * @param [in] rc Current container position and size, including padding but excluding margin
     * @param [in] bEstimateOnly true means only estimate without adjusting control positions; false means adjust control positions
     * @return Returns the width and height of the final layout after arrangement, including the Box container's padding but excluding the Box container's own margin (used when the container supports scrollbars)
     */
    virtual UiSize64 ArrangeChildren(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly = false) override;

    /** Estimate the container layout size from child control sizes (used to evaluate the size of controls whose width or height is "auto"; stretch-type child controls are not included in the size estimate)
     * @param [in] items List of child controls
     * @param [in] szAvailable Available width and height of the container, including padding allocated to the container but excluding margin allocated to the container
     * @return Returns the size (width and height) of the final layout after arrangement, including the Box container's own padding but excluding the Box container's own margin;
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
    /** Adjust the position of all internal controls
     * @param [in] items List of controls
     * @param [in] rc Current container position, including padding but excluding margin
     * @param [in] bEstimateOnly true means only estimate without adjusting control positions; false means adjust control positions
     * @param [in] bEstimateLayoutSize Whether this is for estimating control size ("auto" attribute); in this case stretch controls are handled differently
     * @return Returns the width and height of the final box after arrangement, including the Owner Box's padding but excluding margin
     */
    UiSize64 ArrangeChildInternal(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly, bool bEstimateLayoutSize) const;

private:
    /** Distribution mode of the main axis (horizontal direction)
    */
    JustifyContent m_justifyContent;
};

} // namespace ui

#endif // UI_LAYOUT_HFLOWLAYOUT_H_
