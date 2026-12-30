#ifndef UI_CORE_MACOS_OBJC_REF_H_
#define UI_CORE_MACOS_OBJC_REF_H_

#include "dui/dui_config.h"

#if defined(DUI_BUILD_FOR_MACOS)

namespace ui {

/** RAII owner of a +1 Objective-C object reference.
 *  Keeps Objective-C types out of plain C++ headers; the out-of-line
 *  implementation handles both ARC and manual retain/release builds.
 */
class MacOSObjCRef
{
public:
    MacOSObjCRef() = default;
    explicit MacOSObjCRef(void* ownedReference) noexcept : m_object(ownedReference) {}
    ~MacOSObjCRef();

    MacOSObjCRef(const MacOSObjCRef&) = delete;
    MacOSObjCRef& operator=(const MacOSObjCRef&) = delete;

    MacOSObjCRef(MacOSObjCRef&& other) noexcept : m_object(other.release()) {}
    MacOSObjCRef& operator=(MacOSObjCRef&& other) noexcept
    {
        if (this != &other) {
            reset(other.release());
        }
        return *this;
    }

    /** Borrow the owned pointer; the caller must not release it. */
    void* get() const noexcept { return m_object; }
    explicit operator bool() const noexcept { return m_object != nullptr; }

    /** Release the current reference and adopt a +1 reference (or nullptr). */
    void reset(void* ownedReference = nullptr) noexcept;

    /** Relinquish ownership and return the +1 reference. */
    void* release() noexcept
    {
        void* object = m_object;
        m_object = nullptr;
        return object;
    }

private:
    void* m_object = nullptr;
};

/** RAII owner of a +1 NSTimer reference; invalidates the timer before releasing it. */
class MacOSObjCTimerRef
{
public:
    MacOSObjCTimerRef() = default;
    explicit MacOSObjCTimerRef(void* ownedReference) noexcept : m_object(ownedReference) {}
    ~MacOSObjCTimerRef();

    MacOSObjCTimerRef(const MacOSObjCTimerRef&) = delete;
    MacOSObjCTimerRef& operator=(const MacOSObjCTimerRef&) = delete;

    MacOSObjCTimerRef(MacOSObjCTimerRef&& other) noexcept : m_object(other.release()) {}
    MacOSObjCTimerRef& operator=(MacOSObjCTimerRef&& other) noexcept
    {
        if (this != &other) {
            reset(other.release());
        }
        return *this;
    }

    /** Borrow the owned timer pointer; the caller must not release it. */
    void* get() const noexcept { return m_object; }
    explicit operator bool() const noexcept { return m_object != nullptr; }

    /** Invalidate and release the current timer, then adopt a +1 reference (or nullptr). */
    void reset(void* ownedReference = nullptr) noexcept;

    /** Relinquish ownership and return the +1 reference without invalidating the timer. */
    void* release() noexcept
    {
        void* object = m_object;
        m_object = nullptr;
        return object;
    }

private:
    void* m_object = nullptr;
};

/** Adopt an alloc/init (+1) or otherwise owned Objective-C reference as void*.
 *  ARC builds add the matching retained bridge for the caller's local strong reference.
 */
void* MacOSObjCAdopt(void* object) noexcept;

/** Retain an Objective-C object and return its +1 reference as void*. */
void* MacOSObjCRetain(void* object) noexcept;

} // namespace ui

#endif // DUI_BUILD_FOR_MACOS

#endif // UI_CORE_MACOS_OBJC_REF_H_
