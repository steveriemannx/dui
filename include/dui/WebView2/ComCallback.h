#ifndef UI_WEBVIEW2_COM_CALLBACK_H_
#define UI_WEBVIEW2_COM_CALLBACK_H_

#include "dui/dui_defs.h"

#if defined (DUI_BUILD_FOR_WIN) && defined (DUI_BUILD_FOR_WEBVIEW2)

#include "dui/WebView2/ComPtr.h"

#include <unknwn.h>
#include <Shlwapi.h>
#include <utility>
#include <memory>
#include <functional>
#include <type_traits>
#include <tuple>

namespace ui
{
    // Forward declaration of the smart pointer class (used with the previously implemented ComPtr)
    template<typename T> class ComPtr;

    // ------------------------------
    // Extract the parameter types of the interface's Invoke method (supports STDMETHODCALLTYPE calling convention)
    // ------------------------------

    // Primary template: no Invoke method by default
    template <typename TInterface, typename = void>
    struct InvokeTraits {
        static constexpr bool HasInvoke = false;
    };

    // Specialized template: matches an Invoke method with STDMETHODCALLTYPE (__stdcall)
    template <typename TInterface>
    struct InvokeTraits<TInterface, std::void_t<decltype(&TInterface::Invoke)>> {
        static constexpr bool HasInvoke = true;

        // Member function supporting the STDMETHODCALLTYPE (__stdcall) calling convention
        template <typename R, typename... Args>
        static std::tuple<Args...> GetArgs(R(STDMETHODCALLTYPE TInterface::*)(Args...));

        // Extract parameter types of the Invoke method
        using ArgsTuple = decltype(GetArgs(&TInterface::Invoke));

        // Number of parameters
        static constexpr size_t ArgCount = std::tuple_size_v<ArgsTuple>;
    };

    // ------------------------------
    // Callback implementation class: specialized by parameter count (supports 0-6 parameters)
    // ------------------------------

    // Primary template (disabled; a specialized version must be used)
    template <typename TInterface, const IID& IID_TInterface, typename TCallback, size_t ArgCount>
    class ComCallbackImpl;

    // Specialization: Invoke method with 0 parameters
    template <typename TInterface, const IID& IID_TInterface, typename TCallback>
    class ComCallbackImpl<TInterface, IID_TInterface, TCallback, 0> : public TInterface {
    public:
        explicit ComCallbackImpl(TCallback callback)
            : m_callback(std::move(callback)), m_refCount(1) {
        }
        virtual ~ComCallbackImpl() = default;

        // IUnknown implementation
        STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
            if (riid == IID_IUnknown || riid == IID_TInterface) {
                *ppv = static_cast<TInterface*>(this);
                AddRef();
                return S_OK;
            }
            *ppv = nullptr;
            return E_NOINTERFACE;
        }

        STDMETHOD_(ULONG, AddRef)() override {
            return InterlockedIncrement(&m_refCount);
        }

        STDMETHOD_(ULONG, Release)() override {
            ULONG ref = InterlockedDecrement(&m_refCount);
            if (ref == 0) {
                delete this;
            }
            return ref;
        }

        // Implement 0-parameter Invoke
        STDMETHOD(Invoke)() override {
            return m_callback();
        }

    private:
        TCallback m_callback;
        LONG m_refCount;
    };

    // Specialization: Invoke method with 1 parameter
    template <typename TInterface, const IID& IID_TInterface, typename TCallback>
    class ComCallbackImpl<TInterface, IID_TInterface, TCallback, 1> : public TInterface {
    public:
        explicit ComCallbackImpl(TCallback callback)
            : m_callback(std::move(callback)), m_refCount(1) {
        }
        virtual ~ComCallbackImpl() = default;

        STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
            if (riid == IID_IUnknown || riid == IID_TInterface) {
                *ppv = static_cast<TInterface*>(this);
                AddRef();
                return S_OK;
            }
            *ppv = nullptr;// Follow COM convention: set output parameter to null on query failure
            return E_NOINTERFACE;
        }

        STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&m_refCount); }
        STDMETHOD_(ULONG, Release)() override {
            ULONG ref = InterlockedDecrement(&m_refCount);
            if (ref == 0) {
                delete this;
            }
            return ref;
        }

        // Implement 1-parameter Invoke
        STDMETHOD(Invoke)(
            typename std::tuple_element_t<0, typename InvokeTraits<TInterface>::ArgsTuple> arg1
            ) override {
            return m_callback(arg1);
        }

    private:
        TCallback m_callback;
        LONG m_refCount;
    };

    // Specialization: Invoke method with 2 parameters (commonly used by WebView2)
    template <typename TInterface, const IID& IID_TInterface, typename TCallback>
    class ComCallbackImpl<TInterface, IID_TInterface, TCallback, 2> : public TInterface {
    public:
        explicit ComCallbackImpl(TCallback callback)
            : m_callback(std::move(callback)), m_refCount(1) {
        }
        virtual ~ComCallbackImpl() = default;

        STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
            if (riid == IID_IUnknown || riid == IID_TInterface) {
                *ppv = static_cast<TInterface*>(this);
                AddRef();
                return S_OK;
            }
            *ppv = nullptr;// Follow COM convention: set output parameter to null on query failure
            return E_NOINTERFACE;
        }

        STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&m_refCount); }
        STDMETHOD_(ULONG, Release)() override {
            ULONG ref = InterlockedDecrement(&m_refCount);
            if (ref == 0) {
                delete this;
            }
            return ref;
        }

        // Implement 2-parameter Invoke
        STDMETHOD(Invoke)(
            typename std::tuple_element_t<0, typename InvokeTraits<TInterface>::ArgsTuple> arg1,
            typename std::tuple_element_t<1, typename InvokeTraits<TInterface>::ArgsTuple> arg2
            ) override {
            return m_callback(arg1, arg2);
        }

    private:
        TCallback m_callback;
        LONG m_refCount;
    };

    // Specialization: Invoke method with 3 parameters
    template <typename TInterface, const IID& IID_TInterface, typename TCallback>
    class ComCallbackImpl<TInterface, IID_TInterface, TCallback, 3> : public TInterface {
    public:
        explicit ComCallbackImpl(TCallback callback)
            : m_callback(std::move(callback)), m_refCount(1) {
        }
        virtual ~ComCallbackImpl() = default;

        STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
            if (riid == IID_IUnknown || riid == IID_TInterface) {
                *ppv = static_cast<TInterface*>(this);
                AddRef();
                return S_OK;
            }
            *ppv = nullptr;// Follow COM convention: set output parameter to null on query failure
            return E_NOINTERFACE;
        }

        STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&m_refCount); }
        STDMETHOD_(ULONG, Release)() override {
            ULONG ref = InterlockedDecrement(&m_refCount);
            if (ref == 0) {
                delete this;
            }
            return ref;
        }

        // Implement 3-parameter Invoke
        STDMETHOD(Invoke)(
            typename std::tuple_element_t<0, typename InvokeTraits<TInterface>::ArgsTuple> arg1,
            typename std::tuple_element_t<1, typename InvokeTraits<TInterface>::ArgsTuple> arg2,
            typename std::tuple_element_t<2, typename InvokeTraits<TInterface>::ArgsTuple> arg3
            ) override {
            return m_callback(arg1, arg2, arg3);
        }

    private:
        TCallback m_callback;
        LONG m_refCount;
    };

    // Specialization: Invoke method with 4 parameters
    template <typename TInterface, const IID& IID_TInterface, typename TCallback>
    class ComCallbackImpl<TInterface, IID_TInterface, TCallback, 4> : public TInterface {
    public:
        explicit ComCallbackImpl(TCallback callback)
            : m_callback(std::move(callback)), m_refCount(1) {
        }
        virtual ~ComCallbackImpl() = default;

        STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
            if (riid == IID_IUnknown || riid == IID_TInterface) {
                *ppv = static_cast<TInterface*>(this);
                AddRef();
                return S_OK;
            }
            *ppv = nullptr;// Follow COM convention: set output parameter to null on query failure
            return E_NOINTERFACE;
        }

        STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&m_refCount); }
        STDMETHOD_(ULONG, Release)() override {
            ULONG ref = InterlockedDecrement(&m_refCount);
            if (ref == 0) {
                delete this;
            }
            return ref;
        }

        // Implement 4-parameter Invoke
        STDMETHOD(Invoke)(
            typename std::tuple_element_t<0, typename InvokeTraits<TInterface>::ArgsTuple> arg1,
            typename std::tuple_element_t<1, typename InvokeTraits<TInterface>::ArgsTuple> arg2,
            typename std::tuple_element_t<2, typename InvokeTraits<TInterface>::ArgsTuple> arg3,
            typename std::tuple_element_t<3, typename InvokeTraits<TInterface>::ArgsTuple> arg4
            ) override {
            return m_callback(arg1, arg2, arg3, arg4);
        }

    private:
        TCallback m_callback;
        LONG m_refCount;
    };

    // Specialization: Invoke method with 5 parameters
    template <typename TInterface, const IID& IID_TInterface, typename TCallback>
    class ComCallbackImpl<TInterface, IID_TInterface, TCallback, 5> : public TInterface {
    public:
        explicit ComCallbackImpl(TCallback callback)
            : m_callback(std::move(callback)), m_refCount(1) {
        }
        virtual ~ComCallbackImpl() = default;

        STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
            if (riid == IID_IUnknown || riid == IID_TInterface) {
                *ppv = static_cast<TInterface*>(this);
                AddRef();
                return S_OK;
            }
            *ppv = nullptr;// Follow COM convention: set output parameter to null on query failure
            return E_NOINTERFACE;
        }

        STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&m_refCount); }
        STDMETHOD_(ULONG, Release)() override {
            ULONG ref = InterlockedDecrement(&m_refCount);
            if (ref == 0) {
                delete this;
            }
            return ref;
        }

        // Implement 5-parameter Invoke
        STDMETHOD(Invoke)(
            typename std::tuple_element_t<0, typename InvokeTraits<TInterface>::ArgsTuple> arg1,
            typename std::tuple_element_t<1, typename InvokeTraits<TInterface>::ArgsTuple> arg2,
            typename std::tuple_element_t<2, typename InvokeTraits<TInterface>::ArgsTuple> arg3,
            typename std::tuple_element_t<3, typename InvokeTraits<TInterface>::ArgsTuple> arg4,
            typename std::tuple_element_t<4, typename InvokeTraits<TInterface>::ArgsTuple> arg5
            ) override {
            return m_callback(arg1, arg2, arg3, arg4, arg5);
        }

    private:
        TCallback m_callback;
        LONG m_refCount;
    };

    // Specialization: Invoke method with 6 parameters
    template <typename TInterface, const IID& IID_TInterface, typename TCallback>
    class ComCallbackImpl<TInterface, IID_TInterface, TCallback, 6> : public TInterface {
    public:
        explicit ComCallbackImpl(TCallback callback)
            : m_callback(std::move(callback)), m_refCount(1) {
        }
        virtual ~ComCallbackImpl() = default;

        STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
            if (riid == IID_IUnknown || riid == IID_TInterface) {
                *ppv = static_cast<TInterface*>(this);
                AddRef();
                return S_OK;
            }
            *ppv = nullptr;// Follow COM convention: set output parameter to null on query failure
            return E_NOINTERFACE;
        }

        STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&m_refCount); }
        STDMETHOD_(ULONG, Release)() override {
            ULONG ref = InterlockedDecrement(&m_refCount);
            if (ref == 0) {
                delete this;
            }
            return ref;
        }

        // Implement 6-parameter Invoke
        STDMETHOD(Invoke)(
            typename std::tuple_element_t<0, typename InvokeTraits<TInterface>::ArgsTuple> arg1,
            typename std::tuple_element_t<1, typename InvokeTraits<TInterface>::ArgsTuple> arg2,
            typename std::tuple_element_t<2, typename InvokeTraits<TInterface>::ArgsTuple> arg3,
            typename std::tuple_element_t<3, typename InvokeTraits<TInterface>::ArgsTuple> arg4,
            typename std::tuple_element_t<4, typename InvokeTraits<TInterface>::ArgsTuple> arg5,
            typename std::tuple_element_t<5, typename InvokeTraits<TInterface>::ArgsTuple> arg6
            ) override {
            return m_callback(arg1, arg2, arg3, arg4, arg5, arg6);
        }

    private:
        TCallback m_callback;
        LONG m_refCount;
    };

    // ------------------------------
    // Factory function: create a callback instance
    // ------------------------------

    template <typename TInterface, const IID& IID_TInterface, typename TCallback>
    ComPtr<TInterface> ComCallback(TCallback&& callback) {
        // Verify the interface contains Invoke: it must define an Invoke method with the STDMETHODCALLTYPE calling convention
        static_assert(InvokeTraits<TInterface>::HasInvoke,
            "The interface must define an Invoke method with the STDMETHODCALLTYPE calling convention");

        // Verify no more than 6 parameters: Invoke supports at most 6 parameters
        static_assert(InvokeTraits<TInterface>::ArgCount <= 6,
            "The Invoke method supports up to 6 parameters");

        // Instantiate the implementation class for the corresponding parameter count
        using Impl = ComCallbackImpl<
            TInterface,
            IID_TInterface,
            std::decay_t<TCallback>,
            InvokeTraits<TInterface>::ArgCount
        >;

        // Note: the callback object created by new has a reference count of 1; write it directly into ComPtr's internal pointer (without AddRef),
        // otherwise the reference count would be one too high and the callback object would never be released (memory leak)
        ComPtr<TInterface> spCallback;
        *spCallback.GetAddressOf() = new Impl(std::forward<TCallback>(callback));
        return spCallback;
    }

    // Version supporting member functions (matches the STDMETHODCALLTYPE calling convention)
    template <typename TInterface, const IID& IID_TInterface, typename T, typename... Args>
    ComPtr<TInterface> ComCallback(T* obj, HRESULT(STDMETHODCALLTYPE T::* method)(Args...)) {
        return ComCallback<TInterface, IID_TInterface>(
            [obj, method](Args... args) -> HRESULT {
                return (obj->*method)(args...);
            }
        );
    }

} //namespace ui

#endif //DUI_BUILD_FOR_WEBVIEW2

#endif //UI_WEBVIEW2_COM_CALLBACK_H_
