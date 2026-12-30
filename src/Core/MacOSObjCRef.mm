#include "dui/Core/MacOSObjCRef.h"

#if defined(DUI_BUILD_FOR_MACOS)

#import <Foundation/Foundation.h>

namespace ui {

namespace {

void ReleaseObjCReference(void* object) noexcept
{
    if (object == nullptr) {
        return;
    }
#if __has_feature(objc_arc)
    id released = (__bridge_transfer id)object;
    (void)released;
#else
    [(__bridge id)object release];
#endif
}

} // namespace

MacOSObjCRef::~MacOSObjCRef()
{
    ReleaseObjCReference(m_object);
}

void MacOSObjCRef::reset(void* ownedReference) noexcept
{
    if (m_object == ownedReference) {
        return;
    }
    ReleaseObjCReference(m_object);
    m_object = ownedReference;
}

MacOSObjCTimerRef::~MacOSObjCTimerRef()
{
    reset();
}

void MacOSObjCTimerRef::reset(void* ownedReference) noexcept
{
    if (m_object == ownedReference) {
        return;
    }
    if (m_object != nullptr) {
        NSTimer* timer = (__bridge NSTimer*)m_object;
        [timer invalidate];
    }
    ReleaseObjCReference(m_object);
    m_object = ownedReference;
}

void* MacOSObjCAdopt(void* object) noexcept
{
    if (object == nullptr) {
        return nullptr;
    }
#if __has_feature(objc_arc)
    id retained = (__bridge id)object;
    return (__bridge_retained void*)retained;
#else
    return object;
#endif
}

void* MacOSObjCRetain(void* object) noexcept
{
    if (object == nullptr) {
        return nullptr;
    }
#if __has_feature(objc_arc)
    id retained = (__bridge id)object;
    return (__bridge_retained void*)retained;
#else
    [(__bridge id)object retain];
    return object;
#endif
}

} // namespace ui

#endif // DUI_BUILD_FOR_MACOS
