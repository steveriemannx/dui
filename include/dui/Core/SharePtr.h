#ifndef UI_CORE_SHARE_PTR_H_
#define UI_CORE_SHARE_PTR_H_

#include "dui/dui_defs.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <type_traits>
#include <utility>

namespace ui
{
/** Implementation of reference counting (modified from the Skia source code skia\include\core\SkRefCnt.h)
*/
class RefCount
{
public:
    /** Default constructor; the initial reference count is 1
    */
    RefCount(): m_nRefCnt(1)
    {
    }

    /** Destructor
    */
    virtual ~RefCount()
    {
    #ifdef _DEBUG
        ASSERT(this->GetRefCount() == 1);
        // Invalid value, used to trigger an assertion if the object is reused after delete
        m_nRefCnt.store(0, std::memory_order_relaxed);
    #endif
    }

    /** May return true if the caller is the only owner.
     *  This function guarantees that all operations of previous owners have completed.
     */
    bool Unique() const
    {
        if (1 == m_nRefCnt.load(std::memory_order_acquire)) {
            // The acquire barrier is only really needed when returning true: it prevents code depending on Unique()
            // from running before all previous owners have fully completed Release().
            return true;
        }
        return false;
    }

    /** Increment the reference count; must be paired with a Release() call.
    */
    void AddRef() const
    {
#ifdef _DEBUG
        ASSERT(this->GetRefCount() > 0);
#endif
        // No memory barrier is needed.
        (void)m_nRefCnt.fetch_add(+1, std::memory_order_relaxed);
    }

    /** Decrement the reference count. If the reference count is 1 before the
        decrement, then delete the object. Note that if this is the case, then
        the object needs to have been allocated via new, and not on the stack.
    */
    void Release() const {
#ifdef _DEBUG
        ASSERT(this->GetRefCount() > 0);
#endif
        // The release barrier here replaces all release operations we "should have" performed in ref().
        if (1 == m_nRefCnt.fetch_add(-1, std::memory_order_acq_rel)) {
            // Similar to unique(), the acquire barrier is only needed on success,
            // ensuring that code in OnInternalDispose() does not run before the decrement.
            this->OnInternalDispose();
        }
    }

private:

#ifdef _DEBUG
    /** Get the reference count; for debugging only.
    */
    int32_t GetRefCount() const {
        return m_nRefCnt.load(std::memory_order_relaxed);
    }
#endif

    /**
     *  Called when the reference count drops to 0.
     */
    virtual void OnInternalDispose() const {
    #ifdef _DEBUG
        ASSERT(0 == this->GetRefCount());
        m_nRefCnt.store(1, std::memory_order_relaxed);
    #endif
        delete this;
    }

    mutable std::atomic<int32_t> m_nRefCnt;

    RefCount(RefCount&&) = delete;
    RefCount(const RefCount&) = delete;
    RefCount& operator=(RefCount&&) = delete;
    RefCount& operator=(const RefCount&) = delete;
};

///////////////////////////////////////////////////////////////////////////////
/** Check whether the argument is non-null; if so, call obj->AddRef() and return obj.
 */
template <typename T> static inline T* SafeAddRef(T* obj) {
    if (obj) {
        obj->AddRef();
    }
    return obj;
}

/** Check whether the argument is non-null; if so, call obj->Release()
 */
template <typename T> static inline void SafeRelease(T* obj) {
    if (obj) {
        obj->Release();
    }
}

///////////////////////////////////////////////////////////////////////////////

/** Reference counting implementation without virtual functions
*/
template <typename Derived>
class NVRefCount
{
public:
    NVRefCount() : m_nRefCnt(1) {}
    ~NVRefCount()
    {
        ASSERT(m_nRefCnt.load(std::memory_order_relaxed) == 1);
    }

    // The implementation is basically the same as SkRefCntBase, with the same required memory barriers:
    //   - Unique() needs acquire when returning true, and no barrier when returning false;
    //   - AddRef() needs no barriers;
    //   - Release() needs a release barrier, and if delete is to be performed, an acquire barrier.
    bool Unique() const { return 1 == m_nRefCnt.load(std::memory_order_acquire); }
    void AddRef() const { (void)m_nRefCnt.fetch_add(+1, std::memory_order_relaxed); }
    void Release() const
    {
        if (1 == m_nRefCnt.fetch_add(-1, std::memory_order_acq_rel)) {
            // restore the 1 for our destructor's assert. This has to be enabled in
            // exactly the configurations where ASSERT is live, or every last release
            // aborts: ASSERT tracks NDEBUG outside MSVC (dui_config.h) and _DEBUG on
            // it, but this used to be guarded by _DEBUG alone -- which nothing in this
            // CMake defines on macOS or Linux, so the assert fired with the count
            // still at 0.
#if defined(_DEBUG) || !defined(NDEBUG)
            m_nRefCnt.store(1, std::memory_order_relaxed);
#endif
            delete (const Derived*)this;
        }
    }

private:
    mutable std::atomic<int32_t> m_nRefCnt;

    NVRefCount(NVRefCount&&) = delete;
    NVRefCount(const NVRefCount&) = delete;
    NVRefCount& operator=(NVRefCount&&) = delete;
    NVRefCount& operator=(const NVRefCount&) = delete;
};

///////////////////////////////////////////////////////////////////////////////////////////////////

/** Smart pointer class for wrapping classes that support the AddRef()/Release() interface.
 *  It can be used for classes inheriting from RefCount/NVRefCount.
 */
template <typename T>
class SharePtr
{
public:
    using element_type = T;

    constexpr SharePtr() : m_ptr(nullptr) {}
    constexpr SharePtr(std::nullptr_t) : m_ptr(nullptr) {}

    /**
     *  Share the underlying object by calling AddRef(), so that both the argument object and the newly created SharePtr hold a reference to it.
     */
    SharePtr(const SharePtr<T>& that) : m_ptr(SafeAddRef(that.get())) {}
    template <typename U,
              typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type>
    SharePtr(const SharePtr<U>& that) : m_ptr(SafeAddRef(that.get())) {}

    /**
     *  Transfer the underlying object from the argument object to the newly created SharePtr. Afterwards only the new SharePtr holds a reference,
     *  and the argument object points to null. ref() or unref() is not called.
     */
    SharePtr(SharePtr<T>&& that) : m_ptr(that.release()) {}
    template <typename U,
              typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type>
    SharePtr(SharePtr<U>&& that) : m_ptr(that.release()) {}

    /**
     *  Pass a raw pointer to the newly created SharePtr to take ownership.
     *  ref() or unref() is not called.
     */
    explicit SharePtr(T* obj) : m_ptr(obj) {}

    /**
     *  Call Release() on the underlying object pointer.
     */
    ~SharePtr() {
        SafeRelease(m_ptr);
#ifdef _DEBUG
        m_ptr = nullptr;
#endif // _DEBUG
    }

    SharePtr<T>& operator=(std::nullptr_t) { this->reset(); return *this; }

    /**
     *  Share the underlying object referenced by the argument by calling ref(). If this SharePtr previously held a reference to an object
     *  (i.e. is not null), unref() is called on that object.
     */
    SharePtr<T>& operator=(const SharePtr<T>& that) {
        if ((this != &that) && (m_ptr != that.get())) {
            this->reset(SafeAddRef(that.get()));
        }
        return *this;
    }
    template <typename U,
              typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type>
    SharePtr<T>& operator=(const SharePtr<U>& that) {
        if (m_ptr != that.get()) {
            this->reset(SafeAddRef(that.get()));
        }
        return *this;
    }

    /**
     *  Move the underlying object from the argument object to this SharePtr. If this SharePtr previously held a reference to another object,
     *  unref() is called on that object. ref() is not called.
     */
    SharePtr<T>& operator=(SharePtr<T>&& that) {
        if (this == &that) {
            return *this;
        }
        this->reset(that.release());
        return *this;
    }
    template <typename U,
              typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type>
    SharePtr<T>& operator=(SharePtr<U>&& that) {
        this->reset(that.release());
        return *this;
    }

    T& operator*() const {
        ASSERT(this->get() != nullptr);
        return *this->get();
    }

    explicit operator bool() const { return this->get() != nullptr; }

    T* get() const { return m_ptr; }
    T* operator->() const { return m_ptr; }

    /**
     *  Take over a new raw pointer and call unref() on the previously held object (if not null).
     *  ref() is not called.
     */
    void reset(T* ptr = nullptr) {
        if (m_ptr == ptr) {
            return;
        }
        // Calling m_ptr->Release() may call this->~() or this->reset(T*).
        // http://wg21.cmeerw.net/lwg/issue998
        // http://wg21.cmeerw.net/lwg/issue2262
        T* oldPtr = m_ptr;
        m_ptr = ptr;
        SafeRelease(oldPtr);
    }

    /**
     *  Return the raw pointer and set the internal object pointer to nullptr.
     *  The caller must take ownership of the object and manage its reference count itself.
     *  unref() is not called.
     */
    [[nodiscard]] T* release() {
        T* ptr = m_ptr;
        m_ptr = nullptr;
        return ptr;
    }

    /** Swap the held object pointer with another SharePtr
    */
    void swap(SharePtr<T>& that) /*noexcept*/ {
        using std::swap;
        swap(m_ptr, that.m_ptr);
    }

private:
    T* m_ptr;
};

/** Swap the object pointers held by two SharePtr objects
*/
template <typename T> inline void swap(SharePtr<T>& a, SharePtr<T>& b) /*noexcept*/ {
    a.swap(b);
}

/** Determine whether two SharePtr objects point to the same object
*/
template <typename T, typename U> inline bool operator==(const SharePtr<T>& a, const SharePtr<U>& b) {
    return a.get() == b.get();
}
template <typename T> inline bool operator==(const SharePtr<T>& a, std::nullptr_t) /*noexcept*/ {
    return !a;
}
template <typename T> inline bool operator==(std::nullptr_t, const SharePtr<T>& b) /*noexcept*/ {
    return !b;
}

/** Determine whether two SharePtr objects point to different objects
*/
template <typename T, typename U> inline bool operator!=(const SharePtr<T>& a, const SharePtr<U>& b) {
    return a.get() != b.get();
}
template <typename T> inline bool operator!=(const SharePtr<T>& a, std::nullptr_t) /*noexcept*/ {
    return static_cast<bool>(a);
}
template <typename T> inline bool operator!=(std::nullptr_t, const SharePtr<T>& b) /*noexcept*/ {
    return static_cast<bool>(b);
}

template <typename C, typename CT, typename T>
auto operator<<(std::basic_ostream<C, CT>& os, const SharePtr<T>& sp) -> decltype(os << sp.get()) {
    return os << sp.get();
}

/** Create a SharePtr object (creates an object of type T with new and hands it to SharePtr)
* @param [in] args Arguments needed to construct the T object
* @return Returns the newly created SharePtr object
*/
template <typename T, typename... Args>
SharePtr<T> make_share_ptr(Args&&... args) {
    return SharePtr<T>(new T(std::forward<Args>(args)...));
}

/**
 *  Return a SharePtr wrapping the specified pointer, and call ref on the pointer (if not null).
 *
 *  This differs from the SharePtr constructor semantics: the constructor merely wraps the pointer, equivalent to "taking over" it.
 */
template <typename T> SharePtr<T> ref_share_ptr(T* obj) {
    return SharePtr<T>(SafeAddRef(obj));
}

template <typename T> SharePtr<T> ref_share_ptr(const T* obj) {
    return SharePtr<T>(const_cast<T*>(SafeAddRef(obj)));
}

} // namespace ui

#endif //UI_CORE_SHARE_PTR_H_
