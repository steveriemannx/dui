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
    /** Takes exclusive ownership of the supplied layout. A null layout creates
     * a default layout so the container always owns one.
     */
    explicit Box(Window* pWindow, std::unique_ptr<Layout> pLayout);
    /** Legacy compatibility adapter: takes exclusive ownership of the supplied
     * layout and behaves like the unique_ptr overload. Prefer passing a
     * std::unique_ptr from new code.
     */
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

    /** Adopt an already allocated control at the specified position.
     * Unlike AddOwnedItemAt, rejection or allocation failure leaves pControl
     * owned by the caller and does not delete or mutate it.
     */
    bool AdoptItemAt(Control* pControl, size_t iIndex);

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

    /** Detach an owned control from the container and return its owner.
     * On success the control has no parent and the caller exclusively owns it;
     * on rejection (null, not a child, or a borrowed child) it returns nullptr
     * and leaves membership unchanged. A borrowed child stays owned by its
     * actual owner and is removed with RemoveItem instead.
     */
    std::unique_ptr<Control> DetachOwnedItem(Control* pControl);

    /** Legacy compatibility adapter for DetachOwnedItem.
     * For an owned child it returns the transferred raw owner; for a borrowed
     * child it unlinks the borrow and returns the same raw pointer without
     * taking ownership. New code should use DetachOwnedItem for owned children
     * or RemoveItem for borrowed children.
     * @return The detached control or nullptr when it is not a child.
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

    /** Legacy container-wide ownership compatibility mode. The flag only chooses
     * whether legacy raw AddItem/AddItemAt adopts or borrows; explicit
     * AddOwnedItem/AddBorrowedItem and removal/destruction never consult it.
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

    /** Re-associate the layout object and return the previously associated
     * layout owner. A null replacement leaves the current layout unchanged and
     * returns nullptr. Passing ownership of the currently attached layout is
     * rejected without double delete; use GetLayout() for a borrow instead.
     */
    std::unique_ptr<Layout> ResetLayoutOwned(std::unique_ptr<Layout> pNewLayout);

    /** Legacy compatibility adapter for ResetLayoutOwned.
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

    /** Unlink a borrowed child that is being destroyed while still a member.
     * Called from Control's destructor; UI-thread affine. */
    void InvalidateBorrowedChild(Control* pControl);

    friend class Control;

    /** Flat pointer-to-pool index lookup used to avoid linear ownership scans
     * and unique_ptr shifts during removal. */
    struct OwnedIndexEntry
    {
        Control* key = nullptr;
        size_t value = 0;
    };
    bool FindOwnedIndex(const Control* pControl, size_t& iIndex,
                        size_t* pEntryPos = nullptr) const;
    void BuildOwnedIndex() const;
    void InsertOwnedIndex(Control* pControl, size_t iIndex) const;
    bool EraseOwnedIndex(Control* pControl, size_t nEntryPos = static_cast<size_t>(-1)) const;
    void RehashOwnedIndex(size_t nCapacity) const;
    void ClearOwnedIndex() const;
    static Control* OwnedIndexTombstone();

    /** Transfer the owner in pool slot iIndex out of the pool and repair the
     * lookup table and swap-and-pop bookkeeping. */
    std::unique_ptr<Control> DetachOwnedSlot(size_t iIndex, Control* pControl,
                                             size_t nEntryPos = static_cast<size_t>(-1));
    /** Append an owner to the pool and index without finalizing the child. */
    void AppendOwnedSlot(std::unique_ptr<Control> pControl);

protected:

    // Parallel child representations are required because the container must
    // expose a contiguous ordered view of all children (owned and borrowed) to
    // layout and FindControlInItems while keeping ownership in the type system
    // rather than a per-child runtime flag. m_items is the ordered non-owning
    // view; m_ownedItems is an unordered pool of exclusive owners indexed by a
    // flat pointer table (m_ownedIndex) so single removal does not scan or shift
    // unique_ptr elements; and m_borrowedObservers holds checked borrows so
    // teardown never touches an expired borrower. All three are UI-thread affine,
    // so no synchronization is needed. Storage overhead is one pointer per child
    // plus one indexed pool entry per owned child (or one observer per borrowed
    // child). Insert, single removal, and bulk removal stay linear on average;
    // explicit removal and destruction are benchmarked separately at increasing
    // child counts in tests/benchmarks.cpp. See docs/Performance.md for the
    // measured decision to retain this layout over a map or aligned owner vector.
    std::vector<Control*> m_items;

    // Exclusive owners of owned children; borrowed children appear only in m_items.
    std::vector<std::unique_ptr<Control>> m_ownedItems;

    // Open-addressed index from owned Control* to its m_ownedItems slot.
    // Pool slots are stable (removed slots become reusable holes), so removal
    // never moves another owner or rewrites its index entry. Built lazily on the
    // first lookup/removal for larger containers so simple construction and
    // append workloads do not pay hash-table setup cost.
    mutable std::vector<OwnedIndexEntry> m_ownedIndex;
    mutable size_t m_nOwnedIndexCount = 0;
    mutable size_t m_nOwnedIndexUsed = 0;
    mutable bool m_bOwnedIndexBuilt = false;
    mutable std::vector<size_t> m_ownedFreeSlots;

    // Checked observers for borrowed children so teardown never touches a
    // borrower whose lifetime already ended.
    std::vector<ControlPtrT<Control>> m_borrowedObservers;

private:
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
