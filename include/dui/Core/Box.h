#ifndef UI_CORE_BOX_H_
#define UI_CORE_BOX_H_

#include "dui/Layout/Layout.h"
#include "dui/Core/Control.h"
#include "dui/Core/ControlPtrT.h"
#include <memory>

namespace ui 
{
/** Container base class
*/
class DUI_API Box : public Control
{
    typedef Control BaseClass;
public:
    using Control::OnLanguageChanged;
    using Control::OnThemeChanged;
    explicit Box(Window* pWindow);
    /** Takes exclusive ownership of the supplied non-null layout. */
    explicit Box(Window* pWindow, Layout* pLayout);
    Box(const Box& r) = delete;
    Box& operator=(const Box& r) = delete;
    virtual ~Box() override;

public:
    /** Invalid item index
    */
    static constexpr auto InvalidIndex{ static_cast<size_t>(-1) };

    /** @brief Whether it is a valid child control index
    */
    static bool IsValidItemIndex(size_t index) { return index != Box::InvalidIndex; }

public:
    /// Override the parent class interface to provide customized functionality. For details of the methods, see the Control control
    virtual std::string GetType() const override;
    virtual void SetParent(Box* pParent) override;
    virtual void SetWindow(Window* pWindow) override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override;
    virtual Control* FindControl(FINDCONTROLPROC Proc, void* pProcData, uint32_t uFlags,
                                 const UiPoint& ptMouse = UiPoint(),
                                 const UiPoint& scrollPos = UiPoint()) override;
    virtual void ClearImageCache() override;
    virtual uint32_t GetControlFlags() const override;

    /** Set the control position (subclass can change the behavior)
     * @param [in] rc The rectangle information to set, including the inner padding, not including the outer margin
     */
    virtual void SetPos(UiRect rc) override;

    /** Get the actual usable rectangle of the control
    *@return The actual usable area of the control, i.e. the area after subtracting Padding from GetPos
    */
    virtual UiRect GetPosWithoutPadding() const;

    /** Get the actual usable rectangle of the control
    *@return The actual usable area of the control, i.e. the area after subtracting Padding from GetRect
    */
    UiRect GetRectWithoutPadding() const;

    /** Calculate the control size (width and height)
        If an image is set and either width or height is set to auto, the final size will be calculated based on the image size and the text size
     *  @param [in] szAvailable The available size, not including the inner padding and the outer margin
     *  @return The estimated size of the control, including the inner padding (Box), not including the outer margin
     */
    virtual UiEstSize EstimateSize(UiSize szAvailable) override;

    /** DPI changed, update the control size and layout
    * @param [in] nOldDpiScale The old DPI scale percentage
    * @param [in] nNewDpiScale The new DPI scale percentage, consistent with the value of Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

    /** Language changed, refresh the UI text display related content
    */
    virtual void OnLanguageChanged() override;

public:
    /** @name Methods related to operating child controls (items)
    * @{
    */
    /** Get the number of child controls
     */
    virtual size_t GetItemCount() const;

    /** Find the specified control by index
     * @param[in] iIndex The control index
     */
    virtual Control* GetItemAt(size_t iIndex) const;

    /** Get the index by the control pointer
     * @param[in] pControl The control pointer
     * @return The index of the control pointed to by pControl, or Box::InvalidIndex if not found
     */
    virtual size_t GetItemIndex(Control* pControl) const;

    /** Set the control index (the control positions will be rearranged internally)
     * @param[in] pControl The control pointer
     * @param[in] iIndex The index value to set
     * @return Returns true on success, false on failure
     */
    virtual bool SetItemIndex(Control* pControl, size_t iIndex);

    /** Add a control to the container
     * Legacy compatibility contract: if auto-destroy-child is enabled the
     * container adopts the raw owner on success; if disabled it borrows it.
     * Prefer AddOwnedItem / AddBorrowedItem for new code.
     * @param[in] pControl The control pointer
     * @return Returns true if added successfully, false if failed
     */
    virtual bool AddItem(Control* pControl);

    /** Add a control at the specified position
     * @param[in] pControl The control pointer
     * @param[in] iIndex Insert the control after this index
     * @return Returns true if added successfully, false if failed
     */
    virtual bool AddItemAt(Control* pControl, size_t iIndex);

    /** Add an owned control to the container.
     * On success the container owns pControl; on rejection (null, invalid
     * index, duplicate or attached to another container) pControl is destroyed.
     */
    virtual bool AddOwnedItem(std::unique_ptr<Control> pControl);

    /** Add an owned control at the specified position (same rejection contract
     * as AddOwnedItem).
     */
    virtual bool AddOwnedItemAt(std::unique_ptr<Control> pControl, size_t iIndex);

    /** Add a borrowed control: the container does not own it and will not
     * destroy it on removal or destruction. The caller guarantees the borrowed
     * control outlives its membership in this container; removal or container
     * destruction clears its parent link.
     */
    virtual bool AddBorrowedItem(Control* pControl);

    /** Add a borrowed control at the specified position. */
    virtual bool AddBorrowedItemAt(Control* pControl, size_t iIndex);

    /** Whether pControl is currently owned by this container. */
    bool IsItemOwned(const Control* pControl) const;

    /** Remove a control from the container by control pointer
     * @param[in] pControl The pointer of the control
     * @return Returns true if removed successfully, false if failed (the control may not exist)
     */
    virtual bool RemoveItem(Control* pControl);

    /** Remove a control from the container by control index
     * @param[in] iIndex The index of the control to remove
     * @return Returns true if removed successfully, false if failed (the index is too small or exceeds the total number of child controls)
     */
    virtual bool RemoveItemAt(size_t iIndex);

    /** Remove all child controls
     */
    virtual void RemoveAllItems();

    /** Detach a control from the container without destroying it
     * @param[in] pControl The pointer of the control to remove
     * @return Returns the detached control, whose ownership is handed over to the caller;
     *         nullptr if the control is not a child of this container
     * @note This is the ownership-transfer operation: afterwards the control has no parent
     *       and no container will destroy it. Callers used to hand-roll it by clearing
     *       IsAutoDestroyChild around RemoveItem and restoring it afterwards.
     */
    Control* ReleaseItem(Control* pControl);

    /** @} */

public:
    /** Find the index of the next selectable control (for list, combo)
     * @param[in] iIndex The index to start searching from
     * @param[in] bForward true to search incrementally, false to search decrementally
     * @return The index of the next selectable control; Box::InvalidIndex means no selectable control
     */
    size_t FindSelectable(size_t iIndex, bool bForward = true) const;

    /**
     * @brief Find the specified child control
     * @param[in] pstrSubControlName The child control name
     * @return Returns the child control pointer
     */
    Control* FindSubControl(const std::string& pstrSubControlName);

    /**
     * @brief Whether to destroy automatically
     * @return true to destroy automatically, false not to
     */
    /** Legacy container-wide ownership compatibility mode. New code should use
     * AddOwnedItem/AddBorrowedItem/ReleaseItem instead of toggling this flag.
     */
    bool IsAutoDestroyChild() const { return m_bAutoDestroyChild; }

    /** Legacy container-wide ownership compatibility mode; affects legacy raw
     * AddItem/AddItemAt and removal/destruction of already configured children.
     */
    void SetAutoDestroyChild(bool bAuto) { m_bAutoDestroyChild = bAuto; }

    /**
     * @brief Get whether the container responds to mouse operations
     * @return true to respond, false not to
     */
    bool IsMouseChildEnabled() const { return m_bMouseChildEnabled; }

    /**
     * @brief Set whether the container responds to mouse operations
     * @param[in] bEnable Set to true to respond to mouse operations, set to false not to; the default is true
     */
    void SetMouseChildEnabled(bool bEnable) { m_bMouseChildEnabled = bEnable; }

    /**
     * @brief Get the layout object pointer of the container
     * @return Returns the layout object pointer associated with the container
     */
    Layout* GetLayout() const { return m_pLayout.get(); }

    /** Re-associate the layout object, and return the previously associated layout object
      * @param [in] pNewLayout Transfers exclusive ownership of a non-null layout.
      * @return The caller owns the detached layout and can release it with FreeLayout.
      * Passing the current layout changes nothing and returns nullptr.
     */
    Layout* ResetLayout(Layout* pNewLayout);

    /** Release the layout object
    * @param [in] pLayout The layout object pointer
    */
    void FreeLayout(Layout* pLayout);

public:
    /** Set whether dragging and dropping into this container is supported: if not equal to 0, dropping in is supported, otherwise not (drag in from a container with DragOutId==DropInId)
    */
    void SetDropInId(uint8_t nDropInId);

    /** Get whether dragging and dropping into this container is supported: if not equal to 0, dropping in is supported, otherwise not
    */
    uint8_t GetDropInId() const;

    /** Set whether dragging out of this container is supported: if not equal to 0, dragging out is supported, otherwise not (drag out to a container with DropInId==DragOutId)
    */
    void SetDragOutId(uint8_t nDragOutId);

    /** Get whether dragging out of this container is supported: if not equal to 0, dragging out is supported, otherwise not
    */
    uint8_t GetDragOutId() const;

protected:

    /** Find a control, the child control list is passed in externally
    */
    Control* FindControlInItems(const std::vector<Control*>& items, 
                                FINDCONTROLPROC Proc, void* pProcData,
                                uint32_t uFlags, 
                                const UiPoint& ptMouse, 
                                const UiPoint& scrollPos);

protected:
    /** Set visible state event
    * @param [in] bChanged true means the state changed, false means the state did not change
    */
    virtual void OnSetVisible(bool bChanged) override;

    /** Set enabled state event
    * @param [in] bChanged true means the state changed, false means the state did not change
    */
    virtual void OnSetEnabled(bool bChanged) override;

private:
    /**@brief Add a control at the specified position (legacy compatibility path)
     * @param[in] pControl The control pointer
     * @param[in] iIndex Insert the control after this index
     */
    bool DoAddItemAt(Control* pControl, size_t iIndex);

    /**@brief Remove a control from the container by control pointer
     * @param[in] pControl The pointer of the control
     */
    bool DoRemoveItem(Control* pControl);

    /** Insert an owned child; returns false and destroys the owner on rejection. */
    bool InsertOwnedItem(std::unique_ptr<Control> pControl, size_t iIndex);

    /** Insert a borrowed child; never destroys pControl on rejection. */
    bool InsertBorrowedItem(Control* pControl, size_t iIndex);

    /** Initialize a child after it was inserted into the ordered list. */
    void FinalizeAddedItem(Control* pControl);

protected:

    // Ordered non-owning view of all child controls (owned and borrowed) used by
    // layout and traversal. Ownership is tracked separately in m_ownedItems.
    std::vector<Control*> m_items;

    // Exclusive owners of owned children; borrowed children appear only in m_items.
    std::vector<std::unique_ptr<Control>> m_ownedItems;

    // Checked observers for borrowed children so teardown never touches a
    // borrower whose lifetime already ended.
    std::vector<ControlPtrT<Control>> m_borrowedObservers;

private:
    Box(Window* pWindow, std::unique_ptr<Layout> layout);
    std::unique_ptr<Layout> m_pLayout;

    // Legacy container-wide ownership compatibility mode.
    bool m_bAutoDestroyChild;

    // Whether to allow responding to mouse messages of child controls
    bool m_bMouseChildEnabled;

    // Whether dragging and dropping into this container is supported: if not equal to 0, dropping in is supported, otherwise not (drag in from a container with DragOutId==DropInId)
    uint8_t m_nDropInId;

    // Whether dragging out of this container is supported: if not equal to 0, dragging out is supported, otherwise not (drag out to a container with DropInId==DragOutId)
    uint8_t m_nDragOutId;
};

} // namespace ui

#endif // UI_CORE_BOX_H_
