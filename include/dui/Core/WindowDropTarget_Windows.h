#ifndef UI_CORE_WINDOW_DROP_TARGET_WINDOWS_H_
#define UI_CORE_WINDOW_DROP_TARGET_WINDOWS_H_

#include "dui/Core/ControlDropTarget.h"

#if defined (DUI_BUILD_FOR_WIN)

#include <memory>
#include <objidl.h>
#include <oleidl.h>

namespace ui 
{
class NativeWindow_Windows;

/** Drag and drop support for the window
*/
class DUI_API WindowDropTarget : public IDropTarget
{
public:
    explicit WindowDropTarget(NativeWindow_Windows* pNativeWindow);
    WindowDropTarget(const WindowDropTarget& r) = delete;
    WindowDropTarget& operator=(const WindowDropTarget& r) = delete;
    virtual ~WindowDropTarget();

public:
    // Implementation of the IUnknown interface (COM reference counting)
    virtual HRESULT STDMETHODCALLTYPE QueryInterface(/* [in] */ REFIID riid,
                                                     /* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject) override;
    virtual ULONG STDMETHODCALLTYPE AddRef(void) override;

    /** Release reference count (IUnknown interface)
    */
    virtual ULONG STDMETHODCALLTYPE Release(void) override;

    // Implementation of the IDropTarget interface (drop target event handling)
    virtual HRESULT STDMETHODCALLTYPE DragEnter(/* [unique][in] */ __RPC__in_opt IDataObject* pDataObj,
                                                /* [in] */ DWORD grfKeyState,
                                                /* [in] */ POINTL pt,
                                                /* [out][in] */ __RPC__inout DWORD* pdwEffect) override;

    virtual HRESULT STDMETHODCALLTYPE DragOver(/* [in] */ DWORD grfKeyState,
                                               /* [in] */ POINTL pt,
                                               /* [out][in] */ __RPC__inout DWORD* pdwEffect) override;

    virtual HRESULT STDMETHODCALLTYPE DragLeave(void) override;

    /** Perform the drop operation (IDropTarget interface)
    */
    virtual HRESULT STDMETHODCALLTYPE Drop( /* [unique][in] */ __RPC__in_opt IDataObject* pDataObj,
                                            /* [in] */ DWORD grfKeyState,
                                            /* [in] */ POINTL pt,
                                            /* [out][in] */ __RPC__inout DWORD* pdwEffect) override;

public:
    /** Register the drag and drop interface
    */
    bool RegisterDragDrop();

    /** Unregister the drag and drop interface
    */
    bool UnregisterDragDrop();

protected: 
    /** Implementation of the DragOver function
    */
    HRESULT OnDragOver(DWORD grfKeyState, POINTL pt, DWORD* pdwEffect);

    /** Find the control interface corresponding to a point coordinate
    * @param [in] screenPt Screen coordinate point
    */
    ControlPtrT<ControlDropTarget_Windows> GetControlDropTarget(const UiPoint& screenPt) const;

private:
    /** Reference count
    */
    int32_t m_nRef;

    /** Releases the owned COM IDataObject reference. */
    struct DataObjectReleaser
    {
        void operator()(IDataObject* pDataObject) const noexcept
        {
            if (pDataObject != nullptr) {
                pDataObject->Release();
            }
        }
    };

    /** The data object interface passed in by IDropTarget::DragEnter (owned COM reference) */
    std::unique_ptr<IDataObject, DataObjectReleaser> m_pDataObj;

    /** The control interface currently in the Hover state
    */
    ControlPtrT<ControlDropTarget_Windows> m_pHoverDropTarget;

    /** Non-owning observer of the native window that owns this drop target
    */
    NativeWindow_Windows* m_pNativeWindow;

    /** Whether the drag and drop interface has been successfully registered
    */
    bool m_bRegisterDragDrop;
};

} // namespace ui

#endif //defined (DUI_BUILD_FOR_WIN)

#endif // UI_CORE_WINDOW_DROP_TARGET_WINDOWS_H_
