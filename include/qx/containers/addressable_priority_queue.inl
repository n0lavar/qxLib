/**

    @file      addressable_priority_queue.inl
    @author    Khrapov
    @date      30.11.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/

namespace qx
{

namespace details
{

/**

    @class   addressable_priority_queue_const_iterator
    @brief   Bidirectional constant iterator over the elements of addressable_priority_queue
    @tparam  T               - element type
    @tparam  node_iterator_t - constant iterator over the queue nodes
    @author  Khrapov
    @date    30.11.2026

**/
template<class T, class node_iterator_t>
class addressable_priority_queue_const_iterator
{
public:
    using iterator_concept  = std::bidirectional_iterator_tag;
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type        = T;
    using difference_type   = std::ptrdiff_t;
    using pointer           = const T*;
    using reference         = const T&;

public:
    constexpr addressable_priority_queue_const_iterator() noexcept = default;
    constexpr explicit addressable_priority_queue_const_iterator(node_iterator_t it) noexcept;

    constexpr reference                                  operator*() const noexcept;
    constexpr pointer                                    operator->() const noexcept;
    constexpr addressable_priority_queue_const_iterator& operator++() noexcept;
    constexpr addressable_priority_queue_const_iterator  operator++(int) noexcept;
    constexpr addressable_priority_queue_const_iterator& operator--() noexcept;
    constexpr addressable_priority_queue_const_iterator  operator--(int) noexcept;

    constexpr bool operator==(const addressable_priority_queue_const_iterator& other) const noexcept = default;

    /**
        @brief  Get the key of the pointed element
        @return - element key
    **/
    constexpr slot_map_key key() const noexcept;

private:
    node_iterator_t m_It;
};

template<class T, class node_iterator_t>
constexpr addressable_priority_queue_const_iterator<T, node_iterator_t>::addressable_priority_queue_const_iterator(
    node_iterator_t it) noexcept
    : m_It(it)
{
}

template<class T, class node_iterator_t>
constexpr typename addressable_priority_queue_const_iterator<T, node_iterator_t>::reference
    addressable_priority_queue_const_iterator<T, node_iterator_t>::operator*() const noexcept
{
    return m_It->value;
}

template<class T, class node_iterator_t>
constexpr typename addressable_priority_queue_const_iterator<T, node_iterator_t>::pointer
    addressable_priority_queue_const_iterator<T, node_iterator_t>::operator->() const noexcept
{
    return &m_It->value;
}

template<class T, class node_iterator_t>
constexpr addressable_priority_queue_const_iterator<T, node_iterator_t>& addressable_priority_queue_const_iterator<
    T,
    node_iterator_t>::operator++() noexcept
{
    ++m_It;
    return *this;
}

template<class T, class node_iterator_t>
constexpr addressable_priority_queue_const_iterator<T, node_iterator_t> addressable_priority_queue_const_iterator<
    T,
    node_iterator_t>::operator++(int) noexcept
{
    addressable_priority_queue_const_iterator it = *this;
    ++m_It;
    return it;
}

template<class T, class node_iterator_t>
constexpr addressable_priority_queue_const_iterator<T, node_iterator_t>& addressable_priority_queue_const_iterator<
    T,
    node_iterator_t>::operator--() noexcept
{
    --m_It;
    return *this;
}

template<class T, class node_iterator_t>
constexpr addressable_priority_queue_const_iterator<T, node_iterator_t> addressable_priority_queue_const_iterator<
    T,
    node_iterator_t>::operator--(int) noexcept
{
    addressable_priority_queue_const_iterator it = *this;
    --m_It;
    return it;
}

template<class T, class node_iterator_t>
constexpr slot_map_key addressable_priority_queue_const_iterator<T, node_iterator_t>::key() const noexcept
{
    return m_It.key();
}

} // namespace details

// node

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
template<class... args_t>
constexpr addressable_priority_queue<T, compare_t>::node::node(std::in_place_t, args_t&&... args)
    : value(std::forward<args_t>(args)...)
{
}

// addressable_priority_queue

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr addressable_priority_queue<T, compare_t>::addressable_priority_queue(const compare_t& compare)
    : m_Compare(compare)
{
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::const_iterator addressable_priority_queue<T, compare_t>::
    begin() const noexcept
{
    return const_iterator(m_Nodes.begin());
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::const_iterator addressable_priority_queue<T, compare_t>::
    cbegin() const noexcept
{
    return begin();
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::const_iterator addressable_priority_queue<T, compare_t>::
    end() const noexcept
{
    return const_iterator(m_Nodes.end());
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::const_iterator addressable_priority_queue<T, compare_t>::
    cend() const noexcept
{
    return end();
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr bool addressable_priority_queue<T, compare_t>::empty() const noexcept
{
    return m_Heap.empty();
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::size_type addressable_priority_queue<T, compare_t>::size()
    const noexcept
{
    return m_Heap.size();
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr void addressable_priority_queue<T, compare_t>::reserve(size_type nCapacity)
{
    m_Nodes.reserve(nCapacity);
    m_Heap.reserve(nCapacity);
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr void addressable_priority_queue<T, compare_t>::clear() noexcept
{
    m_Nodes.clear();
    m_Heap.clear();
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::const_reference addressable_priority_queue<T, compare_t>::
    top() const noexcept
{
    return m_Nodes[m_Heap.front()].value;
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::key_type addressable_priority_queue<T, compare_t>::
    top_key() const noexcept
{
    return m_Heap.front();
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::key_type addressable_priority_queue<T, compare_t>::push(
    const value_type& value)
{
    return emplace(value);
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::key_type addressable_priority_queue<T, compare_t>::push(
    value_type&& value)
{
    return emplace(std::move(value));
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
template<class... args_t>
constexpr typename addressable_priority_queue<T, compare_t>::key_type addressable_priority_queue<T, compare_t>::emplace(
    args_t&&... args)
{
    // The heap grows first, so a failed allocation doesn't leave a node outside of it.
    if (m_Heap.size() == m_Heap.capacity())
        m_Heap.reserve(std::max(k_nMinHeapCapacity, m_Heap.capacity() * 2));

    return push_node(m_Nodes.emplace(std::in_place, std::forward<args_t>(args)...));
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr void addressable_priority_queue<T, compare_t>::pop() noexcept
{
    const key_type key = m_Heap.front();
    remove_from_heap(0);
    m_Nodes.erase(key);
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr bool addressable_priority_queue<T, compare_t>::erase(key_type key) noexcept
{
    const typename nodes_type::const_iterator it = m_Nodes.find(key);
    if (it == m_Nodes.end())
        return false;

    remove_from_heap(it->nHeapIndex);
    m_Nodes.erase(it);
    return true;
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr std::optional<typename addressable_priority_queue<T, compare_t>::value_type> addressable_priority_queue<
    T,
    compare_t>::extract(key_type key)
{
    const typename nodes_type::const_iterator it = m_Nodes.find(key);
    if (it == m_Nodes.end())
        return std::nullopt;

    // Moved out first, so a throwing move leaves the queue unchanged.
    std::optional<value_type> optValue(std::move(m_Nodes[key].value));
    remove_from_heap(it->nHeapIndex);
    m_Nodes.erase(it);
    return optValue;
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::const_iterator addressable_priority_queue<T, compare_t>::
    find(key_type key) const noexcept
{
    return const_iterator(m_Nodes.find(key));
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr bool addressable_priority_queue<T, compare_t>::contains(key_type key) const noexcept
{
    return m_Nodes.contains(key);
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::const_reference addressable_priority_queue<T, compare_t>::
    operator[](key_type key) const noexcept
{
    return m_Nodes[key].value;
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
template<class modifier_t>
    requires std::invocable<modifier_t&, T&>
constexpr bool addressable_priority_queue<T, compare_t>::modify(key_type key, modifier_t&& modifier)
{
    const typename nodes_type::iterator it = m_Nodes.find(key);
    if (it == m_Nodes.end())
        return false;

    modifier(it->value);

    // Only one direction actually moves the element.
    sift_up(it->nHeapIndex);
    sift_down(m_Nodes[key].nHeapIndex);
    return true;
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::value_compare addressable_priority_queue<T, compare_t>::
    value_comp() const noexcept(std::is_nothrow_copy_constructible_v<compare_t>)
{
    return m_Compare;
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr void addressable_priority_queue<T, compare_t>::swap(addressable_priority_queue& other) noexcept(
    std::is_nothrow_swappable_v<compare_t>)
{
    using std::swap;
    swap(m_Nodes, other.m_Nodes);
    swap(m_Heap, other.m_Heap);
    swap(m_Compare, other.m_Compare);
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr typename addressable_priority_queue<T, compare_t>::key_type addressable_priority_queue<T, compare_t>::
    push_node(key_type key)
{
    m_Heap.push_back(key);
    m_Nodes[key].nHeapIndex = m_Heap.size() - 1;
    sift_up(m_Heap.size() - 1);
    return key;
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr void addressable_priority_queue<T, compare_t>::remove_from_heap(size_t nHeapIndex) noexcept
{
    const key_type lastKey = m_Heap.back();
    m_Heap.pop_back();
    if (nHeapIndex == m_Heap.size())
        return;

    place(nHeapIndex, lastKey);
    sift_up(nHeapIndex);
    sift_down(m_Nodes[lastKey].nHeapIndex);
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr void addressable_priority_queue<T, compare_t>::sift_up(size_t nHeapIndex) noexcept
{
    const key_type key = m_Heap[nHeapIndex];

    while (nHeapIndex > 0)
    {
        const size_t nParentIndex = (nHeapIndex - 1) / 2;
        if (!precedes(key, m_Heap[nParentIndex]))
            break;

        place(nHeapIndex, m_Heap[nParentIndex]);
        nHeapIndex = nParentIndex;
    }

    place(nHeapIndex, key);
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr void addressable_priority_queue<T, compare_t>::sift_down(size_t nHeapIndex) noexcept
{
    const key_type key   = m_Heap[nHeapIndex];
    const size_t   nSize = m_Heap.size();

    while (true)
    {
        size_t nChildIndex = 2 * nHeapIndex + 1;
        if (nChildIndex >= nSize)
            break;

        if (nChildIndex + 1 < nSize && precedes(m_Heap[nChildIndex + 1], m_Heap[nChildIndex]))
            ++nChildIndex;

        if (!precedes(m_Heap[nChildIndex], key))
            break;

        place(nHeapIndex, m_Heap[nChildIndex]);
        nHeapIndex = nChildIndex;
    }

    place(nHeapIndex, key);
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr bool addressable_priority_queue<T, compare_t>::precedes(key_type left, key_type right) const noexcept
{
    // The top is the greatest element, as in std::priority_queue.
    return m_Compare(m_Nodes[right].value, m_Nodes[left].value);
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr void addressable_priority_queue<T, compare_t>::place(size_t nHeapIndex, key_type key) noexcept
{
    m_Heap[nHeapIndex]      = key;
    m_Nodes[key].nHeapIndex = nHeapIndex;
}

template<slot_map_value_c T, priority_queue_compare_c<T> compare_t>
constexpr void swap(
    addressable_priority_queue<T, compare_t>& left,
    addressable_priority_queue<T, compare_t>& right) noexcept(std::is_nothrow_swappable_v<compare_t>)
{
    left.swap(right);
}

} // namespace qx
