#ifndef UI_CORE_CALLBACK_H_
#define UI_CORE_CALLBACK_H_

#include "dui/dui_defs.h"
#include <memory>
#include <functional>
#include <mutex>

namespace ui
{

/** Prototype of the callback function
*/
typedef std::function<void(void)> StdClosure;

/** Type flag of the weak_ptr smart pointer
*/
class WeakFlag
{
};

/** Callback class based on weak_ptr
*/
template<typename T>
class WeakCallback
{
public:
    WeakCallback(const std::weak_ptr<WeakFlag>& weak_flag, const T& t) :
        m_weak_flag(weak_flag),
        m_func(t)
    {
    }

    WeakCallback(const std::weak_ptr<WeakFlag>& weak_flag, T&& t) :
        m_weak_flag(weak_flag),
        m_func(std::move(t))
    {

    }

    template<class WeakType>
    explicit WeakCallback(const WeakType& weak_callback) :
        m_weak_flag(weak_callback.GetFlag()),
        m_func(weak_callback.GetFunc())
    {
    }

    /** Invoke the callback function
    *   If the associated weak reference flag has expired, do not execute the callback and return the default value directly
    */
    template<class... Args>
    auto operator ()(Args && ... args) const
    {
        if (!m_weak_flag.expired()) {
            return m_func(std::forward<Args>(args)...);
        }
        else {
            return decltype(m_func(std::forward<Args>(args)...))();
        }
    }

    /** Check whether the associated weak reference flag has expired
    */
    bool Expired() const
    {
        return m_weak_flag.expired();
    }

    /** Get the associated weak reference flag
    */
    const std::weak_ptr<WeakFlag>& GetFlag() const
    {
        return m_weak_flag;
    }

    /** Get the wrapped callback function object
    */
    const T& GetFunc() const
    {
        return m_func;
    }

private:
    std::weak_ptr<WeakFlag> m_weak_flag;
    mutable T m_func;
};

/** Base class supporting callback classes based on weak_ptr
*/
class DUI_API SupportWeakCallback
{
public:
    typedef std::weak_ptr<WeakFlag> _TyWeakFlag;
public:
    SupportWeakCallback() = default;
    // Note: no virtual destructor is declared here to avoid adding a vtable pointer to derived classes (saves memory);
    // This base class only provides the weak callback flag and does not support deleting derived objects through SupportWeakCallback* pointers.
    // If a derived class needs polymorphic deletion, it should declare its own virtual destructor
    ~SupportWeakCallback() = default;

    /** Wrap a regular callback function as a weak callback (bound to the current object's lifetime)
    * @param [in] closure Callback function to wrap
    * @return Returns the wrapped weak callback function
    */
    template<typename CallbackType>
    auto ToWeakCallback(const CallbackType& closure)
        ->WeakCallback<CallbackType>
    {
        return WeakCallback<CallbackType>(GetWeakFlag(), closure);
    }

    /** Get the weak reference flag (creates one if it has not been created yet)
    * @return Returns the weak reference flag
    */
    std::weak_ptr<WeakFlag> GetWeakFlag()
    {
        std::lock_guard<std::mutex> guard(m_weakFlagMutex);
        if (m_weakFlag.use_count() == 0) {
            m_weakFlag = std::make_shared<WeakFlag>();
        }
        return m_weakFlag;
    }

private:
    template<typename ReturnValue, typename... Param, typename WeakFlag>
    static std::function<ReturnValue(Param...)> ConvertToWeakCallback(
        const std::function<ReturnValue(Param...)>& callback, std::weak_ptr<WeakFlag> expiredFlag)
    {
        auto weakCallback = [expiredFlag, callback](Param... p) {
            if (!expiredFlag.expired()) {
                return callback(p...);
            }
            return ReturnValue();
        };

        return weakCallback;
    }

protected:
    std::shared_ptr<WeakFlag> m_weakFlag;
    mutable std::mutex m_weakFlagMutex;
};

// WeakCallbackFlag is normally used as a class member variable. To inherit, use SupportWeakCallback without the Cancel() function.
// Inheritance is disallowed here mainly to prevent misuse. When using this class to package multiple Callbacks with Weak semantics, an incorrect Cancel() call
// would cancel all Callbacks, which may not be what the user wants. In that case, use multiple WeakCallbackFlag member variables with the Cancel() function,
// one for each Callback, to control each Weak-semantics Callback individually.
/** Weak callback flag class supporting cancellation (calling Cancel invalidates all associated weak callbacks immediately)
*/
class DUI_API WeakCallbackFlag final : public SupportWeakCallback
{
public:
    /** Cancel all associated weak callbacks, invalidating them immediately
    */
    void Cancel()
    {
        std::lock_guard<std::mutex> guard(m_weakFlagMutex);
        m_weakFlag.reset();
    }

    /** Check whether any associated weak callbacks are still alive
    * @return Returns true if there are still live associated weak callbacks
    */
    bool HasUsed()
    {
        std::lock_guard<std::mutex> guard(m_weakFlagMutex);
        return m_weakFlag.use_count() != 0;
    }
};

// Global functions
template<class F, class... Args, class = typename std::enable_if<!std::is_member_function_pointer<F>::value>::type>
auto UiBind(F && f, Args && ... args)
    ->decltype(std::bind(f, args...))
{
    return std::bind(f, args...);
}

// Global function bound to an object (uses a weak reference to the object; the callback is automatically invalidated when the object is destroyed)
template<class C, class F, class... Args, class = typename std::enable_if<!std::is_member_function_pointer<F>::value>::type>
auto UiBind(C* p, F&& f, Args && ... args)
    -> WeakCallback<decltype(std::bind(f, args...))>
{
    std::weak_ptr<WeakFlag> weak_flag = p->GetWeakFlag();
    auto bind_obj = std::bind(f, args...);
    static_assert(std::is_base_of<SupportWeakCallback, C>::value, "SupportWeakCallback should be base of C");
    WeakCallback<decltype(bind_obj)> weak_callback(weak_flag, std::move(bind_obj));
    return weak_callback;
}

// const class member function
template<class R, class C, class... DArgs, class P, class... Args>
auto UiBind(R(C::*f)(DArgs...) const, P && p, Args && ... args)
    ->WeakCallback<decltype(std::bind(f, p, args...))>
{
    std::weak_ptr<WeakFlag> weak_flag = p->GetWeakFlag();
    auto bind_obj = std::bind(f, p, args...);
    static_assert(std::is_base_of<SupportWeakCallback, C>::value, "SupportWeakCallback should be base of C");
    WeakCallback<decltype(bind_obj)> weak_callback(weak_flag, std::move(bind_obj));
    return weak_callback;
}

// non-const class member function
template<class R, class C, class... DArgs, class P, class... Args>
auto UiBind(R(C::*f)(DArgs...), P && p, Args && ... args)
    ->WeakCallback<decltype(std::bind(f, p, args...))>
{
    std::weak_ptr<WeakFlag> weak_flag = p->GetWeakFlag();
    auto bind_obj = std::bind(f, p, args...);
    static_assert(std::is_base_of<SupportWeakCallback, C>::value, "SupportWeakCallback should be base of C");
    WeakCallback<decltype(bind_obj)> weak_callback(weak_flag, std::move(bind_obj));
    return weak_callback;
}

} // namespace ui

#endif  // UI_CORE_CALLBACK_H_
