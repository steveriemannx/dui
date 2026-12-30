#ifndef UI_CORE_UISTRING_H_
#define UI_CORE_UISTRING_H_

#include "dui/Utils/StringUtil.h"
#include <memory>

namespace ui
{

/** String used by controls, to replace std::string and reduce the memory usage of controls
*   This class is suitable for storing strings with lower memory usage; in terms of performance, due to more string copies, the performance is weaker
*/
template<typename T>
class UiStringT
{
    using string_type = std::basic_string<T, std::char_traits<T>, std::allocator<T>>;
    using value_type = typename string_type::value_type;
public:
    UiStringT() = default;
    UiStringT(const UiStringT& str)
    {
        if (!str.empty()) {
            Assign(str.c_str(), str.data() ? StringUtil::StringLen(str.c_str()) : 0);
        }
    }
    UiStringT(UiStringT&& str) noexcept = default;
    UiStringT(const string_type& str)
    {
        if (!str.empty()) {
            Assign(str.c_str(), str.size());
        }
    }
    UiStringT(const std::basic_string_view<value_type>& str)
    {
        if (!str.empty()) {
            Assign(str.data(), str.size());
        }
    }
    UiStringT(const value_type* pstr)
    {
        if (pstr != nullptr) {
            std::basic_string_view<value_type> str(pstr);
            if (!str.empty()) {
                Assign(str.data(), str.size());
            }
        }
    }
    ~UiStringT() = default;
public:

    bool empty() const { return (m_pData == nullptr) || (m_pData[0] == '\0'); }
    const value_type* data() const { return c_str(); }
    const value_type* c_str() const;
    void clear()
    {
        m_pData.reset();
    }

    UiStringT& operator=(const UiStringT& str)
    {
        if (&str == this) {
            return *this;
        }
        if (str.empty()) {
            clear();
        }
        else {
            Assign(str.c_str(), StringUtil::StringLen(str.c_str()));
        }
        return *this;
    }

    UiStringT& operator=(UiStringT&& str) noexcept = default;

    UiStringT& operator=(const string_type& str)
    {
        if (str.empty()) {
            clear();
        }
        else {
            Assign(str.c_str(), str.size());
        }
        return *this;
    }

    UiStringT& operator=(const std::basic_string_view<value_type>& str)
    {
        if (str.empty()) {
            clear();
        }
        else {
            Assign(str.data(), str.size());
        }
        return *this;
    }

    UiStringT& operator=(const value_type* pstr)
    {
        if (pstr != nullptr) {
            std::basic_string_view<value_type> str(pstr);
            if (!str.empty()) {
                Assign(str.data(), str.size());
                return *this;
            }
        }
        clear();
        return *this;
    }

    bool equals(const string_type& str) const
    {
        if (str.empty()) {
            return empty();
        }
        else {
            if (m_pData == nullptr) {
                return false;
            }
            else {
                return StringUtil::StringCompare(m_pData.get(), str.c_str()) == 0;
            }
        }
    }

    bool equals(const value_type* str) const
    {
        if ((str == nullptr) || (str[0] == '\0')) {
            return empty();
        }
        else {
            if (m_pData == nullptr) {
                return false;
            }
            else {
                return StringUtil::StringCompare(m_pData.get(), str) == 0;
            }
        }
    }

    bool equals(const UiStringT& str) const
    {
        if (str.empty()) {
            return empty();
        }
        else {
            if (m_pData == nullptr) {
                return false;
            }
            else {
                return StringUtil::StringCompare(m_pData.get(), str.c_str()) == 0;
            }
        }
    }

    friend bool operator==(const UiStringT& a, const UiStringT& b) {
        return a.equals(b);
    }
    friend bool operator==(const UiStringT& a, const string_type& b) {
        return a.equals(b);
    }
    friend bool operator==(const string_type& a, const UiStringT& b) {
        return b.equals(a);
    }
    friend bool operator==(const UiStringT& a, const value_type* b) {
        return a.equals(b);
    }
    friend bool operator==(const value_type* a, const UiStringT& b) {
        return b.equals(a);
    }
    friend bool operator!=(const UiStringT& a, const UiStringT& b) {
        return !a.equals(b);
    }
    friend bool operator!=(const UiStringT& a, const string_type& b) {
        return !a.equals(b);
    }
    friend bool operator!=(const string_type& a, const UiStringT& b) {
        return !b.equals(a);
    }
    friend bool operator!=(const UiStringT& a, const value_type* b) {
        return !a.equals(b);
    }
    friend bool operator!=(const value_type* a, const UiStringT& b) {
        return !b.equals(a);
    }
private:
    /** Allocate storage of size+1 and copy the supplied characters. */
    void Assign(const value_type* pData, size_t nSize)
    {
        ASSERT(pData != nullptr);
        std::unique_ptr<value_type[]> pNew =
            std::make_unique_for_overwrite<value_type[]>(nSize + 1);
        StringUtil::StringNCopy(pNew.get(), nSize + 1, pData, nSize);
        m_pData = std::move(pNew);
    }

    // Owned null-terminated string data.
    std::unique_ptr<value_type[]> m_pData;
};

template <>
inline const std::wstring::value_type* UiStringT<std::wstring::value_type>::c_str() const
{
    return (m_pData != nullptr) ? m_pData.get() : L"";
}

template <>
inline const std::string::value_type* UiStringT<std::string::value_type>::c_str() const
{
    return (m_pData != nullptr) ? m_pData.get() : "";
}

/** Template type definitions
*/
typedef UiStringT<std::string::value_type> UiString;
typedef UiStringT<std::string::value_type> UiStringA;
typedef UiStringT<std::wstring::value_type> UiStringW;

}//namespace ui

#endif // UI_CORE_UISTRING_H_
