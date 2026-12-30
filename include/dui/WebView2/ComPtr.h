#ifndef UI_WEBVIEW2_COM_PTR_H_
#define UI_WEBVIEW2_COM_PTR_H_

#include "dui/dui_defs.h"

#if defined (DUI_BUILD_FOR_WIN) && defined (DUI_BUILD_FOR_WEBVIEW2)

#include <cstddef>
#include <utility>

namespace ui
{
/** Lightweight COM smart pointer that automatically manages the lifetime of COM objects
 *  Implements automatic reference counting for COM objects to avoid memory leaks
 */
template<typename T>
class ComPtr
{
public:
    typedef T Interface;

    /** Default constructor, initializes to a null pointer
     */
    ComPtr(): m_pInterface(nullptr) {}
    
    /** Null pointer constructor
     */
    ComPtr(std::nullptr_t) : m_pInterface(nullptr) {}

    /** Construct from a raw COM pointer
     * @param pInterface Raw COM interface pointer; increases the reference count
     */
    explicit ComPtr(T* pInterface) : m_pInterface(pInterface)
    {
        if (m_pInterface) {
            m_pInterface->AddRef(); // Increment the reference count when taking ownership
        }
    }

    /** Copy constructor
     * @param other Another ComPtr instance; shares the same COM object
     */
    ComPtr(const ComPtr& other) : m_pInterface(other.m_pInterface)
    {
        if (m_pInterface) {
            m_pInterface->AddRef(); // Increment the reference count when copying
        }
    }

    /** Template copy constructor, supports construction from compatible interface types
     * @tparam U Source interface type; must be convertible to T
     * @param other Source ComPtr instance
     */
    template<typename U>
    ComPtr(const ComPtr<U>& other) : m_pInterface(other.Get())
    {
        if (m_pInterface) {
            m_pInterface->AddRef(); // Increment the reference count when copying across interface types
        }
    }

    /** Move constructor
     * @param other The ComPtr instance being moved from; becomes empty after the move
     */
    ComPtr(ComPtr&& other) noexcept : m_pInterface(other.m_pInterface)
    {
        other.m_pInterface = nullptr; // Transfer ownership and clear the source pointer
    }

    /** Template move constructor, supports moving from compatible interface types
     * @tparam U Source interface type; must be convertible to T
     * @param other The ComPtr instance being moved from
     */
    template<typename U>
    ComPtr(ComPtr<U>&& other) noexcept : m_pInterface(other.Detach()) {}

    /** Destructor, automatically releases the held COM object
     */
    ~ComPtr()
    {
        if (m_pInterface) {
            m_pInterface->Release(); // Decrement the reference count when releasing ownership
        }
    }

    /** Null pointer assignment operator
     */
    ComPtr& operator=(std::nullptr_t)
    {
        Reset();
        return *this;
    }

    /** Raw pointer assignment operator
     * @param pInterface Raw COM interface pointer
     */
    ComPtr& operator=(T* pInterface)
    {
        if (m_pInterface != pInterface) {
            ComPtr temp(pInterface);
            Swap(temp); // Use a temporary object to implement exception-safe assignment
        }
        return *this;
    }

    /** Copy assignment operator
     * @param other Another ComPtr instance
     */
    ComPtr& operator=(const ComPtr& other)
    {
        if (this != &other) {
            ComPtr temp(other);
            Swap(temp); // Use copy-and-swap to implement exception safety
        }
        return *this;
    }

    /** Template copy assignment operator
     * @tparam U Source interface type
     * @param other Source ComPtr instance
     */
    template<typename U>
    ComPtr& operator=(const ComPtr<U>& other)
    {
        ComPtr temp(other);
        Swap(temp);
        return *this;
    }

    /** Move assignment operator
     * @param other The ComPtr instance being moved from
     */
    ComPtr& operator=(ComPtr&& other) noexcept
    {
        ComPtr temp(std::move(other));
        Swap(temp);
        return *this;
    }

    /** Template move assignment operator
     * @tparam U Source interface type
     * @param other The ComPtr instance being moved from
     */
    template<typename U>
    ComPtr& operator=(ComPtr<U>&& other) noexcept
    {
        ComPtr temp(std::move(other));
        Swap(temp);
        return *this;
    }

    /** Get the pointer address, used to receive output from COM object creation functions
     * @note Calling this method resets the current pointer
     */
    T** GetAddressOf()
    {
        Reset();
        return &m_pInterface;
    }

    /** Get the const pointer address, for const objects
     */
    T* const* GetAddressOf() const
    {
        return &m_pInterface;
    }

    /** Release the current object and get the pointer address
     * @note Calling this method resets the current pointer
     */
    T** ReleaseAndGetAddressOf()
    {
        Reset();
        return &m_pInterface;
    }

    /** Detach the current pointer, relinquishing ownership without releasing the object
     * @return Raw COM interface pointer
     */
    T* Detach()
    {
        T* pInterface = m_pInterface;
        m_pInterface = nullptr;
        return pInterface;
    }

    /** Reset the pointer to null and release the held COM object
     */
    void Reset()
    {
        ComPtr().Swap(*this); // Use temporary object swap for safe release
    }

    /** Reset the pointer to a new value, releasing the original object
     * @param pInterface New COM interface pointer
     */
    void Reset(T* pInterface)
    {
        ComPtr(pInterface).Swap(*this);
    }

    /** Swap the contents of two ComPtr instances
     * @param other The other ComPtr instance to swap with
     */
    void Swap(ComPtr& other) noexcept
    {
        T* temp = m_pInterface;
        m_pInterface = other.m_pInterface;
        other.m_pInterface = temp;
    }

    /** Get the raw COM interface pointer
     * @return Raw COM interface pointer, may be nullptr
     */
    T* Get() const
    {
        return m_pInterface;
    }

    /** Get the address of the raw COM interface pointer
    */
    T** operator&() noexcept {
        if (m_pInterface) {
            m_pInterface->Release();
            m_pInterface = nullptr;
        }
        return &m_pInterface;
    }

    /** Overloaded arrow operator for direct access to COM interface methods
     */
    T* operator->() const
    {
        return m_pInterface;
    }

    /** Boolean conversion, used in conditional checks
     */
    explicit operator bool() const
    {
        return m_pInterface != nullptr;
    }

    /** Equality comparison operator
     * @tparam U Interface type being compared
     */
    template<typename U>
    bool operator==(const ComPtr<U>& other) const
    {
        return m_pInterface == other.Get();
    }

    /** Compare with a null pointer
     */
    bool operator==(std::nullptr_t) const
    {
        return m_pInterface == nullptr;
    }

    /** Inequality comparison operator
     * @tparam U Interface type being compared
     */
    template<typename U>
    bool operator!=(const ComPtr<U>& other) const
    {
        return !(*this == other);
    }

    /** Compare with a null pointer
     */
    bool operator!=(std::nullptr_t) const
    {
        return !(*this == nullptr);
    }

    /** Query for an interface to obtain another COM interface
     * @tparam U Target interface type
     * @param p Output parameter that receives the target interface pointer
     * @return HRESULT indicating the operation result
     */
    template<typename U>
    HRESULT As(ComPtr<U>* p) const
    {
        if (!p) {
            return E_POINTER;
        }
        //Note: IID_PPV_ARGS cannot be used with ComPtr*; take the internal pointer address and then query by IID
        return AsIID<U>(__uuidof(U), reinterpret_cast<void**>(p->GetAddressOf()));
    }

    /** Query for an interface to obtain another COM interface
     * @tparam U Target interface type
     * @return ComPtr instance holding the target interface
     */
    template<typename U>
    ComPtr<U> As() const
    {
        ComPtr<U> result;
        As(&result);
        return result;
    }

    /** Query for an interface by IID
     * @param riid IID of the target interface
     * @param ppvObject Output parameter that receives the target interface pointer
     * @return HRESULT indicating the operation result
     */
    template<typename U>
    HRESULT AsIID(REFIID riid, void** ppvObject) const
    {
        if (!ppvObject)
        {
            return E_POINTER;
        }
        *ppvObject = nullptr;
        return m_pInterface ? m_pInterface->QueryInterface(riid, ppvObject) : E_NOINTERFACE;
    }

private:
    template<typename U> friend class ComPtr;
    T* m_pInterface; // Managed COM interface pointer
};

// Helper functions

/** Create a ComPtr instance from a raw pointer
 * @tparam T Target interface type
 * @tparam U Source interface type
 * @param p Raw COM interface pointer
 * @return ComPtr instance
 */
template<typename T, typename U>
ComPtr<T> MakeComPtr(U* p)
{
    return ComPtr<T>(p);
}

/** Create a ComPtr instance
*/
template<typename T>
ComPtr<T> MakeComPtr()
{
    //Note: new objects have a reference count of 1; write directly into the internal pointer (without calling AddRef) to avoid the extra reference causing a leak
    ComPtr<T> spObject;
    *spObject.GetAddressOf() = new T;
    return spObject;
}

/**
 * @brief Helper function to compare a raw pointer with a ComPtr
 */
template<typename T, typename U>
bool operator==(U* lhs, const ComPtr<T>& rhs)
{
    return lhs == rhs.Get();
}

/** Helper function to compare a raw pointer with a ComPtr
 */
template<typename T, typename U>
bool operator!=(U* lhs, const ComPtr<T>& rhs)
{
    return !(lhs == rhs);
}

} //namespace ui

#endif //DUI_BUILD_FOR_WEBVIEW2

#endif //UI_WEBVIEW2_COM_PTR_H_
