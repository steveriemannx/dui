#ifndef UI_RENDER_SKIA_FAST_VECTOR_H_
#define UI_RENDER_SKIA_FAST_VECTOR_H_

#include <cstdlib>   // malloc, free
#include <cstring>   // memcpy
#include <cstddef>   // size_t
#include <memory>    // std::unique_ptr
#include <utility>   // std::swap

namespace ui 
{
// General-purpose template container with extreme performance, replacing std::vector
// Features: no exceptions, no copies, no value initialization, raw native memory, extremely fast access
template <typename T>
class FastVector
{
public:
    // Define STL-compatible iterator types (raw pointers, fastest)
    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using iterator = T*;
    using const_iterator = const T*;
    using size_type = size_t;

public:
    // Default constructor: empty container, no memory allocation
    FastVector() noexcept
        : m_data(), m_size(0), m_capacity(0)
    {
    }

    // Destructor: the buffer is released by m_data
    ~FastVector() noexcept = default;

    // Copying is disabled (for maximum speed; implement it yourself if copying is needed)
    FastVector(const FastVector&) = delete;
    FastVector& operator=(const FastVector&) = delete;

    // Move semantics are supported (high-performance ownership transfer without copying data)
    FastVector(FastVector&& other) noexcept
        : m_data(std::move(other.m_data)), m_size(other.m_size), m_capacity(other.m_capacity)
    {
        other.m_size = 0;
        other.m_capacity = 0;
    }

    FastVector& operator=(FastVector&& other) noexcept
    {
        if (this != &other) {
            // unique_ptr move assignment releases this object's own memory
            m_data = std::move(other.m_data);
            m_size = other.m_size;
            m_capacity = other.m_capacity;

            // Clear other
            other.m_size = 0;
            other.m_capacity = 0;
        }
        return *this;
    }

    // reserve: preallocate memory without changing size or initializing (fastest)
    void reserve(size_t new_capacity) noexcept
    {
        if (new_capacity <= m_capacity) {
            return;
        }

        // Allocate by type size to ensure memory alignment and type safety
        T* new_data = static_cast<T*>(std::malloc(new_capacity * sizeof(T)));
        if (!new_data) {
            return; // Allocation failure is not handled (for maximum performance)
        }

        // Copy existing data (only valid data, no redundancy)
        if (m_data != nullptr) {
            if (m_size > 0) {
                std::memcpy(new_data, m_data.get(), m_size * sizeof(T));
            }
        }

        // Releases the old buffer, if any
        m_data.reset(new_data);
        m_capacity = new_capacity;
    }

    // push_back: append an element at the end, no exceptions, no redundant checks
    inline void push_back(const T& value) noexcept
    {
        // Automatically grow when capacity is insufficient (1.5x growth, more memory-efficient than 2x with similar speed)
        if (m_size >= m_capacity) {
            const size_t new_cap = (m_capacity == 0) ? 16 : m_capacity * 3 / 2;
            reserve(new_cap);
            //Fix: if allocation fails, m_capacity is not increased and continuing to write would dereference a null pointer (crash); abort this append here
            if (m_size >= m_capacity) {
                return;
            }
        }
        // Direct assignment without calling the constructor (for maximum performance)
        m_data.get()[m_size++] = value;
    }

    // size: return the current number of elements (inline, direct read)
    inline size_t size() const noexcept
    {
        return m_size;
    }

    // capacity: return the current capacity (inline, direct read)
    inline size_t capacity() const noexcept
    {
        return m_capacity;
    }

    // Fast direct access (no bounds checking, maximum speed)
    inline T& operator[](size_t index) noexcept
    {
        return m_data.get()[index];
    }

    // const fast access
    inline const T& operator[](size_t index) const noexcept
    {
        return m_data.get()[index];
    }

    // empty: return the current number of elements (inline, direct read)
    inline bool empty() const noexcept
    {
        return m_size == 0;
    }

    // Set the count to zero while retaining memory (extremely fast)
    inline void clear() noexcept
    {
        m_size = 0;
    }

    // swap function
    inline void swap(FastVector& other) noexcept
    {
        // Swap only pointer, size and capacity -> zero copy, maximum performance
        m_data.swap(other.m_data);
        std::swap(m_size, other.m_size);
        std::swap(m_capacity, other.m_capacity);
    }

    // Get raw pointer (compatible with C interfaces; non-owning borrow)
    inline T* data() noexcept
    {
        return m_data.get();
    }

    // Get raw pointer (compatible with C interfaces; non-owning borrow)
    inline const T* data() const noexcept
    {
        return m_data.get();
    }

    // Resize: grow without initialization (for maximum performance), shrink by truncating directly
    void resize(size_t new_size) noexcept
    {
        // Size unchanged; return immediately
        if (new_size == m_size) {
            return;
        }

        // Shrink: change size directly without freeing memory
        if (new_size < m_size) {
            m_size = new_size;
            return;
        }

        // Grow: capacity expansion is required
        if (new_size > m_capacity) {
            reserve(new_size);
            //Fix: if allocation fails, do not increase size, otherwise subsequent accesses will be out of bounds
            if (new_size > m_capacity) {
                return;
            }
        }

        // Only change size without initializing new elements (fastest)
        m_size = new_size;
    }

    // Version 2: resize and initialize new elements with the specified value (safe, STL-compatible)
    void resize(size_t new_size, const T& default_value) noexcept
    {
        if (new_size == m_size) {
            return;
        }

        // Shrink: truncate directly
        if (new_size < m_size) {
            m_size = new_size;
            return;
        }

        // Grow: first ensure capacity is sufficient
        if (new_size > m_capacity) {
            reserve(new_size);
            //Fix: if allocation fails, do not continue initializing or changing size
            if (new_size > m_capacity) {
                return;
            }
        }

        // Assign default_value to all newly added elements
        for (size_t i = m_size; i < new_size; ++i) {
            m_data.get()[i] = default_value;
        }

        m_size = new_size;
    }

    // --------------------------
    // STL iterator support (key addition)
    // --------------------------
    inline iterator begin() noexcept
    {
        return m_data.get();
    }

    inline const_iterator begin() const noexcept
    {
        return m_data.get();
    }

    inline const_iterator cbegin() const noexcept
    {
        return m_data.get();
    }

    inline iterator end() noexcept
    {
        return m_data.get() + m_size;
    }

    inline const_iterator end() const noexcept
    {
        return m_data.get() + m_size;
    }

    inline const_iterator cend() const noexcept
    {
        return m_data.get() + m_size;
    }

private:
    // Owns the malloc-allocated buffer and frees it with std::free
    struct FreeDeleter
    {
        void operator()(T* pData) const noexcept
        {
            std::free(pData);
        }
    };

    std::unique_ptr<T, FreeDeleter> m_data; // Owning buffer (non-owning views via data())
    size_t m_size;      // Current element count
    size_t m_capacity;  // Allocated capacity (number of elements)
};
} // namespace ui

#endif // UI_RENDER_SKIA_FAST_VECTOR_H_
