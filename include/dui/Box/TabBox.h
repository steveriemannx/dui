#ifndef UI_BOX_TABBOX_H_
#define UI_BOX_TABBOX_H_

#include "dui/Core/Box.h"
#include <vector>

namespace ui
{
/** TabCtrl control (used for two-way synchronization)
*/
class TabCtrl;

/** Stacked/card layout: among multiple child controls, only one is visible and the rest are hidden; dynamically switchable with switch animation support
*/
class DUI_API TabBox : public Box
{
    typedef Box BaseClass;
public:
    explicit TabBox(Window* pWindow, Layout* pLayout = new Layout());

    /** Destructor: declared in the header and defined in the cpp file,
    *   to avoid instantiating the destructor in translation units where AnimationPlayer is an incomplete type in DLL mode (exported class)
    */
    virtual ~TabBox() override;

    // Used to initialize XML attributes
    virtual void OnInit() override;

    /// Override base class methods to provide custom behavior; see the base class declaration
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual bool AddItem(Control* pControl) override;
    virtual bool AddItemAt(Control* pControl, size_t iIndex) override;
    virtual bool RemoveItem(Control* pControl) override;
    virtual bool RemoveItemAt(size_t iIndex) override;
    virtual void RemoveAllItems() override;    

public:
    /** Get the current selected item
     * @return Current selected item index (returns Box::InvalidIndex if there is no valid index)
     */
    size_t GetCurSel() const;

    /** Select a child item by control index
     * @param [in] iIndex Index of the child item to select
     * @return Returns true on success, otherwise false
     */
    bool SelectItem(size_t iIndex);

    /** Select a child item by control pointer
     * @param [in] pControl Pointer to the child item to select
     * @return Returns true on success, otherwise false
     */
    bool SelectItem(Control* pControl);

    /** Select a child item by control name
     * @param [in] pControlName Name of the control to select
     * @return Returns true on success, otherwise false
     */
    bool SelectItem(const std::string& pControlName);
   
    /** Listen for the tab page selection event
     * @param [in] callback Callback function for event handling; see the EventCallback declaration
     * @param [in] callbackID ID corresponding to this callback function (used to remove the callback)
     */
    void AttachTabSelect(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventTabSelect, callback, callbackID); }

public:
    /** Register a tab selection listener (for TabCtrl two-way synchronization)
     * Unlike AttachTabSelect, this interface supports multiple listeners and does not overwrite user-registered event callbacks
     * @param [in] pTabCtrl TabCtrl control to listen to
     */
    void AddTabSelectListener(TabCtrl* pTabCtrl);

    /** Unregister a tab selection listener
     * @param [in] pTabCtrl TabCtrl control to unregister
     */
    void RemoveTabSelectListener(TabCtrl* pTabCtrl);

public:
    /** Type of page switch animation
    */
    enum class FadeSwitchType : int8_t
    {
        kNone,          //Do not show animation
        kFadeInOutX,    //Horizontal slide of the content area (left/right switching)
        kFadeInOut,     //Fade in/out of the content area
    };

    /** Set whether to show the animation effect
     * @param [in] bFadeSwitch true shows the animation, false hides it
     */
    void SetFadeSwitch(bool bFadeSwitch);

    /** Determine whether the animation effect should be shown
     * @return Returns true to show animation, false to hide it
     */
    bool IsFadeSwitch() const;

    /** Set the type of page switch animation
    */
    void SetFadeSwitchType(FadeSwitchType fadeSwitchType);

    /** Get the type of page switch animation
    */
    FadeSwitchType GetFadeSwitchType() const;

    /** Set the timer interval for playing the switch animation (milliseconds)
    * @param [in] frameIntervalMillSeconds Timer interval for playing the animation (milliseconds)
    */
    void SetFadeSwitchFrameIntervalMillSeconds(int32_t frameIntervalMillSeconds);

    /** Get the timer interval for playing the switch animation (milliseconds)
    */
    int32_t GetFadeSwitchFrameIntervalMillSeconds() const;

    /** Set the total playback duration of the switch animation (milliseconds)
    * @param [in] totalMillSeconds Total animation playback duration (milliseconds)
    */
    void SetFadeSwitchTotalMillSeconds(int32_t totalMillSeconds);

    /** Get the total playback duration of the switch animation (milliseconds)
    */
    int32_t GetFadeSwitchTotalMillSeconds() const;

    /** Set the easing function type for the switch animation
    */
    void SetFadeSwitchEasingFunctionType(EasingFunctionType easingFunctionType);

    /** Get the easing function type for the switch animation
    */
    EasingFunctionType GetFadeSwitchEasingFunctionType() const;

protected:
    /** Handle attributes when showing a TAB item
     * @param [in] it TAB item index
     */
    void OnShowTabItem(size_t index);

    /** Handle attributes when hiding a TAB item
     * @param [in] it TAB item index
     */
    void OnHideTabItem(size_t index);

protected:
    /** Start playing the animation
     * @param [in] pNewItemControl Interface of the newly selected tab page
     * @param [in] pOldItemControl Interface of the previously selected tab page
     */
    virtual bool StartSwitchItemAnimation(Control* pNewItemControl, Control* pOldItemControl);

protected:
    /** Visibility state change event
    * @param [in] bChanged true indicates the state changed, false indicates it did not
    */
    virtual void OnSetVisible(bool bChanged) override;

private:
    /** Select a child item by control index
     * @param [in] nItemIndex Index of the child item to select
     * @param [in] bFadeSwith Whether a switch animation is needed
     * @param [in] bCheckChanged Whether to check whether the item changed
     * @return Returns true on success, otherwise false
     */
    bool DoSelectItem(size_t nItemIndex, bool bFadeSwith, bool bCheckChanged);

    /** Set the type of page switch animation
    */
    void SetFadeSwitchTypeByString(const std::string& fadeSwitchType);

    /** Start playing the animation (dynamically switch X coordinates, horizontal slide of the content area)
     * @param [in] pNewItemControl Interface of the newly selected tab page
     * @param [in] pOldItemControl Interface of the previously selected tab page
     */
    bool StartSwitchItemAnimationFadeInOutX(Control* pNewItemControl, Control* pOldItemControl);

    /** Start playing the animation (fade in/out of the content area)
     * @param [in] pNewItemControl Interface of the newly selected tab page
     * @param [in] pOldItemControl Interface of the previously selected tab page
     */
    bool StartSwitchItemAnimationFadeInOut(Control* pNewItemControl, Control* pOldItemControl);

private:
    /** Animation playback interface
    */
    std::unique_ptr<AnimationPlayer> m_pAnimationPlayer;

    /** Timer interval for playing the animation (milliseconds)
    */
    int32_t m_frameIntervalMillSeconds;

    /** Total playback duration (milliseconds)
    */
    int32_t m_totalMillSeconds;

    /** Current selected item index
    */
    size_t m_nCurSel;

    /** Index of the item to select during initialization
    */
    size_t m_nInitSel;

    /** Easing function type
    */
    EasingFunctionType m_easingFunctionType;

    /** Whether switch animation is needed
    */
    FadeSwitchType m_fadeSwithType;

    /** Tab selection listeners (TabCtrl controls used for two-way synchronization)
    */
    std::vector<TabCtrl*> m_tabSelectListeners;
};

} //namespace ui

#endif // UI_BOX_TABBOX_H_
