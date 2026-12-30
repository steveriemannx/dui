#ifndef UI_CORE_PLACE_HOLDER_H_
#define UI_CORE_PLACE_HOLDER_H_

#include "dui/Core/Callback.h"
#include "dui/Core/UiTypes.h"

namespace ui 
{
    class Box;
    class Window;
    class DpiManager;

/** Basic encapsulation of a control's position, size and appearance shape
*/
class DUI_API PlaceHolder : public SupportWeakCallback
{
public:
    explicit PlaceHolder(Window* pWindow);
    PlaceHolder(const PlaceHolder& r) = delete;
    PlaceHolder& operator=(const PlaceHolder& r) = delete;
    virtual ~PlaceHolder();

    /** Control type
    */
    virtual std::string GetType() const;

    /** Gets the control name, corresponding to the name attribute in XML
     */
    std::string GetName() const;

    /** Gets the control name, corresponding to the name attribute in XML
     * @return Returns the control name (UTF-8 encoded)
     */
    std::string GetUTF8Name() const;

    /** Sets the control name; setting it in memory does not write it to XML
     * @param [in] strName Name to set
     */
    void SetName(const std::string& strName);

    /** Sets the control name; setting it in memory does not write it to XML (UTF-8 encoded)
     * @param [in] strName Name to set
     */
    void SetUTF8Name(const std::string& strName);

    /** Determines whether control names are equal
    */
    bool IsNameEquals(const std::string& name) const;

    /** Determines whether the control has a name
    */
    bool HasName() const;

    /** Gets an ancestor container pointer by name
    * @param [in] strName Name of the ancestor container to get
    */
    Box* GetAncestor(const std::string& strName);

    /** Gets an ancestor container pointer by name (const version)
    * @param [in] strName Name of the ancestor container to get
    */
    const Box* GetAncestor(const std::string& strName) const;

    /** Sets the window that contains the container
     * @param [in] pParent Parent container pointer
     */
    virtual void SetParent(Box* pParent);

    /** Sets the window that contains the container
     * @param [in] pWindow Window pointer
     */
    virtual void SetWindow(Window* pWindow);

    /** Gets the parent container pointer
    */
    Box* GetParent() const { return m_pParent; }

    /** Gets the associated window pointer
     * @return Returns the associated window pointer
     */
    Window* GetWindow() const { return m_pWindow; }

    /** Initialization function (called when this control is added to a parent control)
     */
    virtual void Init();

    /** Whether it has been initialized
    */
    bool IsInited() const;

public:
    /** Sets whether this control is visible
     */
    void SetVisible(bool bVisible);

    /** Determines whether it is visible
     */
    bool IsVisible() const;

    /** Sets whether ancestor controls are visible
    */
    void SetAncestorVisible(bool bAncestorVisible);

    /**@ Determines whether ancestors are visible
     */
    bool IsAncestorVisible() const;

    /** Sets the control enabled state
     * @param [in] bEnable When true the control is enabled; when false the control is disabled and unavailable
     */
    void SetEnabled(bool bEnable);

    /** Checks whether the control is enabled
     * @return Control enabled state; returns true when the control is enabled, otherwise false
     */
    bool IsEnabled() const;

    /** Sets the enabled state of ancestor controls
     * @param [in] bEnable When true the control is enabled; when false the control is disabled and unavailable
     */
    void SetAncestorEnabled(bool bAncestorEnable);

    /** Checks whether ancestor controls are enabled
     * @return Control enabled state; returns true when the control is enabled, otherwise false
     */
    bool IsAncestorEnabled() const;

    /** Sets whether the control responds to mouse events
     * @param [in] bEnable When true it responds to mouse events; when false it does not respond to mouse events
     */
    void SetMouseEnabled(bool bEnable);

    /** Checks whether the control responds to mouse events
     * @return Returns whether the control responds to mouse events; true means it responds, false means it does not
     */
    bool IsMouseEnabled() const { return m_bMouseEnabled; }

    /** Sets whether the control responds to keyboard events
     * @param [in] bEnable When true it responds to keyboard events; when false it does not respond to keyboard events
     */
    void SetKeyboardEnabled(bool bEnable);

    /** Checks whether the control responds to keyboard events
     * @return Returns whether the control responds to keyboard events; true means it responds, false means it does not
     */
    bool IsKeyboardEnabled() const { return m_bKeyboardEnabled; }

    /** Sets whether the control is floating
     * @param [in] bFloat true means floating, false means not floating
     */
    void SetFloat(bool bFloat);

    /** Determines whether the control is floating, corresponding to the float attribute in XML
     */
    bool IsFloat() const { return m_bFloat; }

    /** Gets the position relative to the parent control (valid only when the control is floating)
    * @return If the returned cx and cy are both INT32_MIN, the value is invalid; other values are valid
    */
    UiSize GetFloatPos() const;

    /** Sets whether the floating control keeps its position relative to the parent when the parent's position and size change
    */
    void SetKeepFloatPos(bool bKeepFloatPos);

    /** Gets whether the floating control keeps its position relative to the parent when the parent's position and size change
    */
    bool IsKeepFloatPos() const;

public:
    /** Gets the width and height set for the control; both include padding but exclude margins
    */
    const UiFixedSize& GetFixedSize() const;

    /** Gets the set width (includes padding, excludes margins), corresponding to the width attribute in XML; if not set, the default is stretch
     */
    const UiFixedInt& GetFixedWidth() const;

    /** Gets the fixed height (includes padding, excludes margins), corresponding to the height attribute in XML; if not set, the default is stretch
     */
    const UiFixedInt& GetFixedHeight() const;

    /** Sets the width of the control
     * @param [in] cx Width to set (includes padding, excludes margins)
     * @param [in] bArrange Whether to re-arrange, default true
     * @param [in] bNeedDpiScale Whether to apply DPI scaling, default true
     */
    void SetFixedWidth(UiFixedInt cx, bool bArrange, bool bNeedDpiScale);

    /** Sets the height of the control
     * @param [in] cy Fixed height to set (includes padding, excludes margins)
     * @param [in] bArrange Whether to re-arrange, default true
     * @param [in] bNeedDpiScale Whether to apply DPI scaling, default true
     */
    void SetFixedHeight(UiFixedInt cy, bool bArrange, bool bNeedDpiScale);

public:
    /** Determines whether the size needs to be re-estimated
    * @param [in] szAvailable Available rectangle size during estimation
    */
    bool IsReEstimateSize(const UiSize& szAvailable) const;

    /** Sets whether the size needs to be re-estimated
    * @param [in] bReEstimateSize Whether to re-estimate
    */
    void SetReEstimateSize(bool bReEstimateSize);

    /** Gets the estimated size (width and height) of the control, equivalent to the cached value estimated by EstimateSize
    */
    UiEstSize GetEstimateSize() const;

    /** Sets the estimated size (width and height) of the control, equivalent to the cached value estimated by EstimateSize
    *@param [in] szEstimateSize Estimation result, saved as the cache
    *@param [in] szAvailable Available rectangle size during estimation
    */
    void SetEstimateSize(const UiEstSize& szEstimateSize, const UiSize& szAvailable);

public:
    /** Gets the minimum width
    * @return Returns the minimum width (includes padding, excludes margins) (return value >= 0)
    */
    int32_t GetMinWidth() const;

    /**@brief Sets the minimum width
     * @param [in] cx Minimum width to set (includes padding, excludes margins) (value >= 0)
     * @param [in] bNeedDpiScale Whether to apply DPI scaling
     * @note If the set value is greater than the current maximum width, the maximum width is adjusted to that value at the same time,
     *       so that minimum width <= maximum width is always maintained, regardless of the call order of minimum/maximum width setters
     */
    void SetMinWidth(int32_t cx, bool bNeedDpiScale);

    /** Gets the maximum width
    * @return Returns the maximum width (includes padding, excludes margins) (return value >= 0)
    */
    int32_t GetMaxWidth() const;

    /** Sets the maximum width
     * @param [in] cx Maximum width to set (includes padding, excludes margins) (value >= 0)
     * @param [in] bNeedDpiScale Whether to apply DPI scaling
     * @note If the set value is less than the current minimum width, the minimum width is adjusted to that value at the same time,
     *       so that minimum width <= maximum width is always maintained, regardless of the call order of minimum/maximum width setters
     */
    void SetMaxWidth(int32_t cx, bool bNeedDpiScale);

    /** Gets the minimum height
    * @return Returns the minimum height (includes padding, excludes margins) (return value >= 0)
    */
    int32_t GetMinHeight() const;

    /** Sets the minimum height
     * @param [in] cy Minimum height to set (includes padding, excludes margins) (value >= 0)
     * @param [in] bNeedDpiScale Whether to apply DPI scaling
     * @note If the set value is greater than the current maximum height, the maximum height is adjusted to that value at the same time,
     *       so that minimum height <= maximum height is always maintained, regardless of the call order of minimum/maximum height setters
     */
    void SetMinHeight(int32_t cy, bool bNeedDpiScale);

    /** Gets the maximum height
    * @return Returns the maximum height (includes padding, excludes margins) (return value >= 0)
    */
    int32_t GetMaxHeight() const;

    /** Sets the maximum height
     * @param[in] cy Maximum height to set (includes padding, excludes margins) (value >= 0)
     * @param [in] bNeedDpiScale Whether to apply DPI scaling
     * @note If the set value is less than the current minimum height, the minimum height is adjusted to that value at the same time,
     *       so that minimum height <= maximum height is always maintained, regardless of the call order of minimum/maximum height setters
     */
    void SetMaxHeight(int32_t cy, bool bNeedDpiScale);

    /** Gets the actual width (includes padding, excludes margins)
     */
    int32_t GetWidth() const { return m_uiRect.Width(); }

    /** Gets the actual height (includes padding, excludes margins)
     */
    int32_t GetHeight() const { return m_uiRect.Height(); }

    /** Gets the horizontal alignment; see the HorAlignType enum
     */
    HorAlignType GetHorAlignType() const;

    /** Sets the horizontal alignment
     * @param [in] horAlignType Alignment to set; see the HorAlignType enum
     */
    void SetHorAlignType(HorAlignType horAlignType);

    /** Gets the vertical alignment; see the VerAlignType enum
     */
    VerAlignType GetVerAlignType() const;

    /** Sets the vertical alignment
     * @param [in] vorAlignType Alignment to set; see the VerAlignType enum
     */
    void SetVerAlignType(VerAlignType verAlignType);

    /** Gets the control margin
     */
    UiMargin GetMargin() const;

    /** Sets the control margin
     * @param [in] rcMargin Control margin information
     * @param [in] bNeedDpiScale Whether to scale the margin by DPI; false means no DPI scaling
     */
    void SetMargin(UiMargin rcMargin, bool bNeedDpiScale);

    /** Gets the padding
     * @return Returns the padding sizes on all four sides (the four Rect parameters represent the padding of each side)
     */
    UiPadding GetPadding() const;

    /** Sets the padding
     * @param [in] rcPadding Padding data
     * @param [in] bNeedDpiScale Whether to scale by DPI
     */
    void SetPadding(UiPadding rcPadding, bool bNeedDpiScale);

    /** Whether the control itself is allowed to apply padding
    * @param [in] bEnable true means the control itself also applies padding (Box and Control);
                          false means the control itself does not apply padding and padding is used only to lay out child controls (Box case)
    */
    void SetEnableControlPadding(bool bEnable);

    /** Determines whether the control itself is allowed to apply padding
    * @return true means the control itself also applies padding (Box and Control);
              false means the control itself does not apply padding and padding is used only to lay out child controls (Box case)
    */
    bool IsEnableControlPadding() const;

    /** Gets the control's own padding (returns empty if applying padding is disabled)
     * @return Returns the padding sizes on all four sides (the four Rect parameters represent the padding of each side)
    */
    UiPadding GetControlPadding() const;

    /** Gets the control position (subclasses may change behavior)
     * @return Returns the control rectangle (includes padding, excludes margins)
     */
    virtual UiRect GetPos() const { return m_uiRect; }

    /** Sets the control position (subclasses may change behavior)
     * @param [in] rc Rectangle information to set (includes padding, excludes margins)
     */
    virtual void SetPos(UiRect rc);

    /** Gets the control rectangle (simply returns m_uiRect), includes padding, excludes margins
    */
    const UiRect& GetRect() const { return m_uiRect; }

    /** Sets the control rectangle (simply sets m_uiRect), includes padding, excludes margins
    */
    void SetRect(const UiRect& rc);

    /** Sets the cell span attribute (number of rows occupied); effective only in GridLayout layout
    * @param [in] rowSpan Number of rows to span, valid range [1, 32767]:
    *                     <= 0 ignores this setting (asserts in Debug); > 32767 stores 32767 (asserts in Debug)
    * @note A change in value triggers re-layout
    */
    void SetRowSpan(int32_t rowSpan);

    /** Gets the cell span attribute (number of rows occupied); effective only in GridLayout layout
    * @return Return value >= 1
    */
    int32_t GetRowSpan() const;

    /** Sets the cell span attribute (number of columns occupied); effective only in GridLayout layout
    * @param [in] colSpan Number of columns to span, valid range [1, 32767]:
    *                     <= 0 ignores this setting (asserts in Debug); > 32767 stores 32767 (asserts in Debug)
    * @note A change in value triggers re-layout
    */
    void SetColumnSpan(int32_t colSpan);

    /** Gets the cell span attribute (number of columns occupied); effective only in GridLayout layout
    * @return Return value >= 1
    */
    int32_t GetColumnSpan() const;

    /** Repaints the control
    * @note The repaint area is computed in the control's absolute coordinates (window client-area coordinates); scroll offsets of parent containers at each level are subtracted internally;
    *       the area is ultimately limited by 32-bit coordinates, so coordinates become distorted when the content scroll offset exceeds the int32 range
    */
    virtual void Invalidate();

    /** Repaints part of the control
    * @param [in] rc Area to repaint, in the control's absolute coordinates (window client-area coordinates),
    *                 excluding parent container scroll offsets; internally it is first intersected with the control's drawing area (including box-shadow expansion),
    *                 then submitted for repaint after subtracting the scroll offsets of parent containers at each level
    * @note The area is ultimately limited by 32-bit coordinates, so coordinates become distorted when the content scroll offset exceeds the int32 range
    *       (only occurs in extreme data-volume scenarios such as virtual lists)
    */
    virtual void InvalidateRect(const UiRect& rc);

    /** Gets this control's drawing expansion area including box-shadow
    * @return Returns the total area after expanding rc by box-shadow; returns rc if there is no box-shadow
    */
    virtual UiRect GetBoxShadowExpandedRect(const UiRect& rc) const;

    /** Re-arranges the control layout
     */
    virtual void Arrange();

    /** Lets the parent container re-arrange its layout
    *  If the control is not yet associated with a window (or the window has no Root), the parent container re-arranges; if there is no parent container, calls this control's ArrangeSelf().
    *  This function only issues a re-arrange request; the actual layout is executed uniformly when the window processes the layout message.
    * @note ArrangeSelf() returns immediately when the control is not visible, so calling this function does not guarantee the layout has executed;
    *       layout-related setters by convention do not call this function when the attribute value is unchanged, to avoid meaningless re-layout and repaint
    */
    virtual void ArrangeAncestor();

    /** Determines whether a layout re-arrange is needed or only a repaint, based on control attributes
    */
    void RelayoutOrRedraw();

    /** Determines whether it has already been arranged
     */
    bool IsArranged() const { return m_bIsArranged; }

    /** Sets whether it has already been arranged
     */
    void SetArranged(bool bArranged);

    /** Sets whether to clip the drawing range
    * @param [in] clip true if clipping is needed, otherwise false; see the drawing functions
    */
    void SetClip(bool bClip) { m_bClip = bClip; }

    /** Determines whether to clip the drawing range
    * @return Returns true if needed, false if not
    */
    bool IsClip() const { return m_bClip; }

    /** Gets the outer scroll offset (X and Y directions)
    *  Note: Subclasses may override this function to adapt to special coordinate conventions (for example, ListCtrl's frozen column area is displayed fixed
    *        and does not move with horizontal scrolling, so the horizontal offset of its internal controls must be counted as 0)
     */
    virtual UiPoint GetScrollOffsetInScrollBox() const;
    virtual UiSize64 GetScrollOffsetInScrollBox64() const;

    /** Whether the current control is a scroll container (ScrollBox or its derived classes)
    *  Note: This interface is provided to replace dynamic_cast and avoid RTTI checks on high-frequency paths such as drawing and repainting
     */
    virtual bool IsScrollBox() const { return false; }

    /** Determines whether two controls are equal or have a parent-child or ancestor-descendant relationship
     * @param [in] pAncestor Ancestor-level control
     * @param [in] pChild Descendant-level control
     * @return Returns true if the two controls are equal or have a parent-child or ancestor-descendant relationship, otherwise false
     */
    static bool IsControlRelated(const PlaceHolder* pAncestor, const PlaceHolder* pChild);

    /** Gets the DPI manager corresponding to this window
    */
    const DpiManager& Dpi() const;

    /** Sets whether variable expansion is supported (for feature details, see the ExpandVarStrings function)
    * @param [in] bEnableVars true means supported, false means not supported
    */
    void SetEnableVars(bool bEnableVars);

    /** Gets whether variable expansion is supported
    */
    bool IsEnableVars() const;

    /** Function: replaces variables defined by Var in varValue with their corresponding values
     *   Usage example: suppose a variable definition line is added to globle.xml: <Var name="SIZE_ICON_SMALL" value="16"/>
     *   The attribute string can use this variable as follows: width='${SIZE_ICON_SMALL}'
     *   After expansion with this function, the variable value becomes: width='16'
     * @param [in,out] varValue String in which to expand variables
     * @return Returns varValue
     */
    std::string& ExpandVarStrings(std::string& varValue) const;
    std::string GetExpandVarStrings(const std::string& varValue) const;

protected:
    /** Visibility state (for internal subclasses to override visibility; returns true if visible, false if not visible)
    */
    virtual bool IsVisibleInternal() const { return true; }

    /** Visible state change event
    * @param [in] bChanged true means the state changed, false means it did not change
    */
    virtual void OnSetVisible(bool bChanged) { UNUSED_VARIABLE(bChanged); }

    /** Enabled state change event
    * @param [in] bChanged true means the state changed, false means it did not change
    */
    virtual void OnSetEnabled(bool bChanged) { UNUSED_VARIABLE(bChanged); }

    /** Mouse-enabled state change event
    * @param [in] bChanged true means the state changed, false means it did not change
    */
    virtual void OnSetMouseEnabled(bool bChanged) { UNUSED_VARIABLE(bChanged); }

    /** Keyboard-enabled state change event
    * @param [in] bChanged true means the state changed, false means it did not change
    */
    virtual void OnSetKeyboardEnabled(bool bChanged) { UNUSED_VARIABLE(bChanged); }

protected:
    /** Re-arranges this control itself
    * @note Returns immediately when the control is not visible, without marking any re-arrange state
    */
    virtual void ArrangeSelf();

    /** Event that executes the initialization function (called once for each control during initialization)
     *  When this function executes, IsInited() is false; if IsInited() is true, the OnInit() function has been executed repeatedly.
     */
    virtual void OnInit();

private:
    /** Ensures that infrequently used data is created
    */
    void CheckPlaceHolderData();

private:
    /** Infrequently used data
    */
    struct TPlaceHolderData
    {
        // Constructor
        TPlaceHolderData();

        // Control name, used for operations such as finding controls
        UiString m_sName;

        // Position relative to the parent control (valid only when the control is floating)
        UiSize m_uiFloatPos;

        // Minimum control size
        UiSize m_cxyMin;

        // Maximum control size
        UiSize m_cxyMax;

        // Cell span attribute (1 row by default); effective only in GridLayout layout
        int16_t m_rowSpan;

        // Cell span attribute (1 column by default); effective only in GridLayout layout
        int16_t m_colSpan;

        // Keeps the floating control's position relative to the parent when the parent's position and size change
        bool m_bKeepFloatPos;
    };

private:
    // Associated window object
    Window* m_pWindow;

    // Parent control object
    Box* m_pParent;

    // Control position and size
    UiRect m_uiRect;

    // Externally set control size
    UiFixedSize m_cxyFixed;

    // Result of estimating the control size (used only when the control's width or height is auto)
    std::unique_ptr<UiEstResult> m_pEstResult;

    // Infrequently used data (includes control name, floating position, minimum/maximum size, cell span attributes, etc.)
    std::unique_ptr<TPlaceHolderData> m_pData;

    // Control margin attribute (top, bottom, left, right margins); the margin is space outside m_uiRect, not included in m_uiRect
    UiMargin16 m_rcMargin;

    // Padding sizes on all four sides (top, bottom, left, right); padding is space inside the control rectangle and is included in the control rectangle
    UiPadding16 m_rcPadding;

    // Control horizontal alignment (HorAlignType)
    HorAlignType m_horAlignType;

    // Control vertical alignment (VerAlignType)
    VerAlignType m_verAlignType;

    // Whether the size needs to be re-estimated
    bool m_bReEstimateSize;

    // Whether the control itself is allowed to set padding
    // (Original logic: Control itself has no padding, Box's Layout has padding, so Box's own background image etc. do not apply padding; only child controls apply padding)
    // This switch defaults to true; the option to disable it exists for compatibility with the original logic, e.g. shadow implementation must not enable padding or shadow drawing becomes abnormal
    bool m_bEnableControlPadding;

    // Whether the control has the float attribute
    bool m_bFloat;

    // Whether layout re-arrange is needed
    bool m_bIsArranged;

    // Whether to clip the drawing range
    bool m_bClip;

    // Whether visible
    bool m_bVisible;

    // Whether ancestor containers are visible
    bool m_bAncestorVisible;

    // Control Enable state (when false, does not respond to mouse, keyboard and other input messages)
    bool m_bEnabled;

    // Ancestor container Enable state
    bool m_bAncestorEnabled;

    // Mouse message Enable state (when false, does not respond to mouse messages)
    bool m_bMouseEnabled;

    // Keyboard message Enable state (when false, does not respond to keyboard messages)
    bool m_bKeyboardEnabled;

    // Whether initialization has completed
    bool m_bInited;

    // Whether variable expansion is supported
    bool m_bEnableVars;
};

} // namespace ui

#endif // UI_CORE_PLACE_HOLDER_H_
