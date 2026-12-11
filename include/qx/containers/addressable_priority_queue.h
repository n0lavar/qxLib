/**

    @file      addressable_priority_queue.h
    @author    Khrapov
    @date      30.11.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/containers/slot_map.h>

namespace qx
{

/**
    @brief   Requirements for an ordering of priority queue elements
    @details The ordering must not throw: the queue calls it from noexcept methods.
    @tparam  compare_t - ordering type
    @tparam  T         - element type
**/
template<class compare_t, class T>
concept priority_queue_compare_c = std::strict_weak_order<const compare_t&, const T&, const T&>;

namespace details
{

template<class T, class node_iterator_t>
class addressable_priority_queue_const_iterator;

} // namespace details

/**

    @class   addressable_priority_queue
    @brief   Priority queue that gives each element a stable key to access, modify and erase it
    @details Follows the semantics of std::priority_queue: with std::less the top is the greatest element.
             Push, pop, erasure and modification by key are O(log n), top and lookup by key are O(1).
             Keys have the guarantees of slot_map keys. Iteration visits the elements in unspecified order.
             An element is modified only through modify(), which restores the order.
    @tparam  T         - element type
    @tparam  compare_t - strict weak ordering of elements that doesn't throw
    @author  Khrapov
    @date    30.11.2026

**/
template<slot_map_value_c T, priority_queue_compare_c<T> compare_t = std::less<T>>
class addressable_priority_queue
{
    struct node
    {
        template<class... args_t>
        constexpr node(std::in_place_t, args_t&&... args);

        T      value;
        size_t nHeapIndex = 0;
    };

    using nodes_type = slot_map<node>;

    static constexpr size_t k_nMinHeapCapacity = 8;

public:
    using key_type        = slot_map_key;
    using value_type      = T;
    using value_compare   = compare_t;
    using size_type       = size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = const T&;
    using const_reference = const T&;
    using const_iterator  = details::addressable_priority_queue_const_iterator<T, typename nodes_type::const_iterator>;
    using iterator        = const_iterator;

public:
    constexpr addressable_priority_queue() noexcept(std::is_nothrow_default_constructible_v<compare_t>) = default;

    /**
        @brief  addressable_priority_queue object constructor
        @param  compare - ordering of elements
    **/
    constexpr addressable_priority_queue(const compare_t& compare);

    /**
        @brief      Get an iterator to the first element
        @complexity O(n) in the worst case: skips erased elements
        @return     - iterator to the first element in unspecified order, end() if the queue is empty
    **/
    constexpr const_iterator begin() const noexcept;

    /**
        @brief      Get an iterator to the first element
        @complexity O(n) in the worst case: skips erased elements
        @return     - iterator to the first element in unspecified order, cend() if the queue is empty
    **/
    constexpr const_iterator cbegin() const noexcept;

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
        @brief  Check whether the queue is empty
        @return - true if the queue has no elements
    **/
    constexpr bool empty() const noexcept;

    /**
        @brief  Get the number of elements
        @return - number of elements
    **/
    constexpr size_type size() const noexcept;

    /**
        @brief      Allocate storage for the specified number of elements
        @complexity O(n)
        @param      nCapacity - number of elements to hold without allocation
    **/
    constexpr void reserve(size_type nCapacity);

    /**
        @brief      Erase all elements
        @details    The keys of the erased elements stay invalid.
        @complexity O(n)
    **/
    constexpr void clear() noexcept;

    /**
        @brief      Get the top element
        @complexity O(1)
        @return     - the element that no other element precedes by the ordering, the queue must not be empty
    **/
    constexpr const_reference top() const noexcept;

    /**
        @brief      Get the key of the top element
        @complexity O(1)
        @return     - key of the top element, the queue must not be empty
    **/
    constexpr key_type top_key() const noexcept;

    /**
        @brief      Insert an element
        @complexity amortized O(log n)
        @param      value - element to copy
        @return           - key of the inserted element
    **/
    constexpr key_type push(const value_type& value);

    /**
        @brief      Insert an element
        @complexity amortized O(log n)
        @param      value - element to move
        @return           - key of the inserted element
    **/
    constexpr key_type push(value_type&& value);

    /**
        @brief      Construct an element in place
        @complexity amortized O(log n)
        @tparam     args_t - constructor argument types
        @param      args   - constructor arguments
        @return            - key of the constructed element
    **/
    template<class... args_t>
    constexpr key_type emplace(args_t&&... args);

    /**
        @brief      Erase the top element, the queue must not be empty
        @complexity O(log n)
    **/
    constexpr void pop() noexcept;

    /**
        @brief      Erase an element by its key
        @complexity O(log n)
        @param      key - element key
        @return         - true if the element was found and erased
    **/
    constexpr bool erase(key_type key) noexcept;

    /**
        @brief      Move an element out of the queue and erase it
        @complexity O(log n)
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
    constexpr const_iterator find(key_type key) const noexcept;

    /**
        @brief      Check whether the queue has an element with the key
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
    constexpr const_reference operator[](key_type key) const noexcept;

    /**
        @brief      Modify an element and restore the order
        @details    The modifier must not throw.
        @complexity O(log n)
        @tparam     modifier_t - callable type taking T&
        @param      key        - element key
        @param      modifier   - callable that modifies the element
        @return                - true if the element was found and modified
    **/
    template<class modifier_t>
        requires std::invocable<modifier_t&, T&>
    constexpr bool modify(key_type key, modifier_t&& modifier);

    /**
        @brief  Get the ordering of elements
        @return - ordering object
    **/
    constexpr value_compare value_comp() const noexcept(std::is_nothrow_copy_constructible_v<compare_t>);

    /**
        @brief  Swap the contents with another queue
        @param  other - queue to swap with
    **/
    constexpr void swap(addressable_priority_queue& other) noexcept(std::is_nothrow_swappable_v<compare_t>);

private:
    constexpr key_type push_node(key_type key);
    constexpr void     remove_from_heap(size_t nHeapIndex) noexcept;
    constexpr void     sift_up(size_t nHeapIndex) noexcept;
    constexpr void     sift_down(size_t nHeapIndex) noexcept;
    constexpr bool     precedes(key_type left, key_type right) const noexcept;
    constexpr void     place(size_t nHeapIndex, key_type key) noexcept;

private:
    nodes_type            m_Nodes;
    std::vector<key_type> m_Heap;
    compare_t             m_Compare;
};

/**
    @brief  Swap the contents of two queues
    @tparam T         - element type
    @tparam compare_t - ordering of elements
    @param  left      - first queue
    @param  right     - second queue
**/
template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr void swap(
    addressable_priority_queue<T, compare_t>& left,
    addressable_priority_queue<T, compare_t>& right) noexcept(std::is_nothrow_swappable_v<compare_t>);

} // namespace qx

#include <qx/containers/addressable_priority_queue.inl>
