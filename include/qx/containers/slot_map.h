/**

    @file      slot_map.h
    @author    Khrapov
    @date      30.11.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/macros/suppress_warnings.h>
#include <qx/typedefs.h>

#include <concepts>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

namespace qx
{

/**
    @struct  slot_map_key
    @brief   Stable key of a slot_map element
    @details A key stays valid until its element is erased and never refers to another element after that,
             even if the element's storage is reused. A default constructed key is null and refers to nothing.
**/
struct slot_map_key
{
    u32 nIndex      = 0;
    u32 nGeneration = 0;

    constexpr bool operator==(const slot_map_key&) const noexcept = default;

    /**
        @brief  Check whether the key is not null
        @return - true if the key was issued by a slot_map, its element may already be erased
    **/
    constexpr operator bool() const noexcept;
};

/**
    @brief  Requirements for a slot_map element type
    @tparam T - element type
**/
template<class T>
concept slot_map_value_c = std::move_constructible<T> && std::destructible<T>;

/**

    @class   slot_map
    @brief   Unordered container that gives each element a stable key
    @details Insertion, erasure and lookup by key are O(1). Looking up the key of an erased element finds
             nothing, even if a new element reuses the same storage. References, pointers and iterators
             are invalidated by insertion; erasure invalidates only those to the erased element.
             Iteration is O(n), where n is the largest size the container has reached.
             Keys stay valid in a copy, after a move and after a swap, and refer to the same elements.
    @tparam  T - element type
    @author  Khrapov
    @date    30.11.2026

**/
template<slot_map_value_c T>
class slot_map
{
    struct slot;

    template<bool const_t>
    class basic_iterator;

public:
    using key_type        = slot_map_key;
    using value_type      = T;
    using size_type       = size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = T&;
    using const_reference = const T&;
    using pointer         = T*;
    using const_pointer   = const T*;
    using iterator        = basic_iterator<false>;
    using const_iterator  = basic_iterator<true>;

public:
    constexpr slot_map() noexcept = default;
    constexpr slot_map(const slot_map& other)
        requires std::copy_constructible<T>
    = default;
    constexpr slot_map(slot_map&& other) noexcept;
    constexpr slot_map& operator=(const slot_map& other)
        requires std::copy_constructible<T>;
    constexpr slot_map& operator=(slot_map&& other) noexcept;

    /**
        @brief      Get an iterator to the first element
        @complexity O(n) in the worst case: skips erased elements
        @return     - iterator to the first element in unspecified order, end() if the container is empty
    **/
    constexpr iterator begin() noexcept;

    /**
        @brief      Get an iterator to the first element
        @complexity O(n) in the worst case: skips erased elements
        @return     - iterator to the first element in unspecified order, end() if the container is empty
    **/
    constexpr const_iterator begin() const noexcept;

    /**
        @brief      Get an iterator to the first element
        @complexity O(n) in the worst case: skips erased elements
        @return     - iterator to the first element in unspecified order, cend() if the container is empty
    **/
    constexpr const_iterator cbegin() const noexcept;

    /**
        @brief  Get an iterator past the last element
        @return - iterator past the last element
    **/
    constexpr iterator end() noexcept;

    /**
        @brief  Get an iterator past the last element
        @return - iterator past the last element
    **/
    constexpr const_iterator end() const noexcept;

    /**
        @brief  Get an iterator past the last element
        @return - iterator past the last element
    **/
    constexpr const_iterator cend() const noexcept;

    /**
        @brief  Check whether the container is empty
        @return - true if the container has no elements
    **/
    constexpr bool empty() const noexcept;

    /**
        @brief  Get the number of elements
        @return - number of elements
    **/
    constexpr size_type size() const noexcept;

    /**
        @brief  Get the number of elements the container can hold without allocation
        @return - number of elements
    **/
    constexpr size_type capacity() const noexcept;

    /**
        @brief  Get the maximum number of elements the container can hold
        @return - maximum number of elements
    **/
    constexpr size_type max_size() const noexcept;

    /**
        @brief      Allocate storage for the specified number of elements
        @complexity O(n)
        @param      nCapacity - number of elements to hold without allocation
    **/
    constexpr void reserve(size_type nCapacity);

    /**
        @brief      Erase all elements
        @details    The storage is kept, the keys of the erased elements stay invalid.
        @complexity O(n)
    **/
    constexpr void clear() noexcept;

    /**
        @brief      Insert an element
        @complexity amortized O(1)
        @param      value - element to copy, may be an element of the container
        @return           - key of the inserted element, null if the size would exceed max_size()
    **/
    constexpr key_type insert(const value_type& value);

    /**
        @brief      Insert an element
        @complexity amortized O(1)
        @param      value - element to move
        @return           - key of the inserted element, null if the size would exceed max_size()
    **/
    constexpr key_type insert(value_type&& value);

    /**
        @brief      Construct an element in place
        @details    The arguments may refer to elements of the container. If the constructor throws,
                    the elements and the keys are not changed.
        @complexity amortized O(1)
        @tparam     args_t - constructor argument types
        @param      args   - constructor arguments
        @return            - key of the constructed element, null if the size would exceed max_size()
    **/
    template<class... args_t>
    constexpr key_type emplace(args_t&&... args);

    /**
        @brief      Erase an element by its key
        @complexity O(1)
        @param      key - element key
        @return         - true if the element was found and erased
    **/
    constexpr bool erase(key_type key) noexcept;

    /**
        @brief      Erase an element by its iterator
        @complexity O(1), finding the following element is O(n) in the worst case
        @param      it - iterator to an element
        @return        - iterator following the erased element
    **/
    constexpr iterator erase(const_iterator it) noexcept;

    /**
        @brief      Move an element out of the container and erase it
        @complexity O(1)
        @param      key - element key
        @return         - the element, nullopt if the key is not found
    **/
    constexpr std::optional<value_type> extract(key_type key);

    /**
        @brief      Find an element by its key
        @complexity O(1)
        @param      key - element key
        @return         - iterator to the element, end() if the key is not found
    **/
    constexpr iterator find(key_type key) noexcept;

    /**
        @brief      Find an element by its key
        @complexity O(1)
        @param      key - element key
        @return         - iterator to the element, end() if the key is not found
    **/
    constexpr const_iterator find(key_type key) const noexcept;

    /**
        @brief      Check whether the container has an element with the key
        @complexity O(1)
        @param      key - element key
        @return         - true if the element is found
    **/
    constexpr bool contains(key_type key) const noexcept;

    /**
        @brief      Access an element by its key without checking the key
        @complexity O(1)
        @param      key - key of an existing element, otherwise the behavior is undefined
        @return         - element reference
    **/
    constexpr reference operator[](key_type key) noexcept;

    /**
        @brief      Access an element by its key without checking the key
        @complexity O(1)
        @param      key - key of an existing element, otherwise the behavior is undefined
        @return         - element reference
    **/
    constexpr const_reference operator[](key_type key) const noexcept;

    /**
        @brief  Swap the contents with another container
        @param  other - container to swap with
    **/
    constexpr void swap(slot_map& other) noexcept;

private:
    constexpr void add_free_slot();

    template<class... args_t>
    constexpr key_type  construct_in_free_slot(args_t&&... args);
    constexpr size_type find_index(key_type key) const noexcept;
    constexpr size_type next_occupied(size_type nIndex) const noexcept;
    constexpr void      erase_index(size_type nIndex) noexcept;

private:
    static constexpr u32 k_nNoFreeSlot = std::numeric_limits<u32>::max();

    // A slot is retired instead of wrapping its generation around, so a key never matches a new element.
    static constexpr u32 k_nLastGeneration = std::numeric_limits<u32>::max();

    std::vector<slot> m_Slots;
    size_type         m_nSize         = 0;
    u32               m_nFreeSlotHead = k_nNoFreeSlot;
};

/**

    @class   slot_map::basic_iterator
    @brief   Bidirectional iterator over the elements of slot_map
    @tparam  const_t - true for a constant iterator
    @author  Khrapov
    @date    30.11.2026

**/
template<slot_map_value_c T>
template<bool const_t>
class slot_map<T>::basic_iterator
{
    friend class slot_map;

    template<bool>
    friend class basic_iterator;

    using container_type = std::conditional_t<const_t, const slot_map, slot_map>;

public:
    using iterator_concept  = std::bidirectional_iterator_tag;
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type        = T;
    using difference_type   = std::ptrdiff_t;
    using pointer           = std::conditional_t<const_t, const T*, T*>;
    using reference         = std::conditional_t<const_t, const T&, T&>;

public:
    constexpr basic_iterator() noexcept = default;

    /**
        @brief  Convert a mutable iterator to a constant one
        @param  other - mutable iterator
    **/
    constexpr basic_iterator(const basic_iterator<!const_t>& other) noexcept
        requires(const_t);

    constexpr reference       operator*() const noexcept;
    constexpr pointer         operator->() const noexcept;
    constexpr basic_iterator& operator++() noexcept;
    constexpr basic_iterator  operator++(int) noexcept;
    constexpr basic_iterator& operator--() noexcept;
    constexpr basic_iterator  operator--(int) noexcept;

    constexpr bool operator==(const basic_iterator& other) const noexcept = default;

    /**
        @brief  Get the key of the pointed element
        @return - element key
    **/
    constexpr key_type key() const noexcept;

private:
    constexpr basic_iterator(container_type* pContainer, size_type nIndex) noexcept;

private:
    container_type* m_pContainer = nullptr;
    size_type       m_nIndex     = 0;
};

/**
    @brief  Swap the contents of two containers
    @tparam T     - element type
    @param  left  - first container
    @param  right - second container
**/
template<slot_map_value_c T>
constexpr void swap(slot_map<T>& left, slot_map<T>& right) noexcept;

} // namespace qx

template<>
struct std::hash<qx::slot_map_key>
{
    static constexpr u64 k_nGenerationShift = 32;

    size_t operator()(const qx::slot_map_key& key) const noexcept
    {
        return std::hash<u64>()(static_cast<u64>(key.nGeneration) << k_nGenerationShift | key.nIndex);
    }
};

#include <qx/containers/slot_map.inl>
