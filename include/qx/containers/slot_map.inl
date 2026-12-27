/**

    @file      slot_map.inl
    @author    Khrapov
    @date      30.11.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/

namespace qx
{

constexpr slot_map_key::operator bool() const noexcept
{
    return nGeneration != 0;
}

// slot_map

template<slot_map_value_c T>
constexpr slot_map<T>::slot_map(slot_map&& other) noexcept
    : m_Slots(std::move(other.m_Slots))
    , m_nSize(std::exchange(other.m_nSize, 0))
    , m_nFreeSlotHead(std::exchange(other.m_nFreeSlotHead, k_nNoFreeSlot))
{
    other.m_Slots.clear();
}

template<slot_map_value_c T>
constexpr slot_map<T>& slot_map<T>::operator=(const slot_map& other)
    requires std::copy_constructible<T>
{
    if (this != &other)
    {
        slot_map copy(other);
        swap(copy);
    }

    return *this;
}

template<slot_map_value_c T>
constexpr slot_map<T>& slot_map<T>::operator=(slot_map&& other) noexcept
{
    if (this != &other)
    {
        slot_map moved(std::move(other));
        swap(moved);
    }

    return *this;
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::iterator slot_map<T>::begin() noexcept
{
    return iterator(this, next_occupied(0));
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::const_iterator slot_map<T>::begin() const noexcept
{
    return const_iterator(this, next_occupied(0));
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::const_iterator slot_map<T>::cbegin() const noexcept
{
    return begin();
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::iterator slot_map<T>::end() noexcept
{
    return iterator(this, m_Slots.size());
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::const_iterator slot_map<T>::end() const noexcept
{
    return const_iterator(this, m_Slots.size());
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::const_iterator slot_map<T>::cend() const noexcept
{
    return end();
}

template<slot_map_value_c T>
constexpr bool slot_map<T>::empty() const noexcept
{
    return m_nSize == 0;
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::size_type slot_map<T>::size() const noexcept
{
    return m_nSize;
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::size_type slot_map<T>::capacity() const noexcept
{
    return m_Slots.capacity();
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::size_type slot_map<T>::max_size() const noexcept
{
    return std::min(static_cast<size_type>(k_nNoFreeSlot), m_Slots.max_size());
}

template<slot_map_value_c T>
constexpr void slot_map<T>::reserve(size_type nCapacity)
{
    m_Slots.reserve(nCapacity);
}

template<slot_map_value_c T>
constexpr void slot_map<T>::clear() noexcept
{
    for (size_type i = 0; i < m_Slots.size(); ++i)
        if (m_Slots[i].occupied())
            erase_index(i);
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::key_type slot_map<T>::insert(const value_type& value)
{
    return emplace(value);
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::key_type slot_map<T>::insert(value_type&& value)
{
    return emplace(std::move(value));
}

template<slot_map_value_c T>
template<class... args_t>
constexpr typename slot_map<T>::key_type slot_map<T>::emplace(args_t&&... args)
{
    if (m_nFreeSlotHead != k_nNoFreeSlot)
        return construct_in_free_slot(std::forward<args_t>(args)...);

    if (m_Slots.size() >= max_size())
        return key_type {};

    if (m_Slots.size() == m_Slots.capacity())
    {
        // The arguments may refer to elements, which the reallocation moves.
        T value(std::forward<args_t>(args)...);
        add_free_slot();
        return construct_in_free_slot(std::move(value));
    }

    add_free_slot();
    return construct_in_free_slot(std::forward<args_t>(args)...);
}

template<slot_map_value_c T>
constexpr bool slot_map<T>::erase(key_type key) noexcept
{
    const size_type nIndex = find_index(key);
    if (nIndex == m_Slots.size())
        return false;

    erase_index(nIndex);
    return true;
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::iterator slot_map<T>::erase(const_iterator it) noexcept
{
    erase_index(it.m_nIndex);
    return iterator(this, next_occupied(it.m_nIndex + 1));
}

template<slot_map_value_c T>
constexpr std::optional<typename slot_map<T>::value_type> slot_map<T>::extract(key_type key)
{
    const size_type nIndex = find_index(key);
    if (nIndex == m_Slots.size())
        return std::nullopt;

    std::optional<value_type> optValue(std::move(m_Slots[nIndex].value));
    erase_index(nIndex);
    return optValue;
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::iterator slot_map<T>::find(key_type key) noexcept
{
    return iterator(this, find_index(key));
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::const_iterator slot_map<T>::find(key_type key) const noexcept
{
    return const_iterator(this, find_index(key));
}

template<slot_map_value_c T>
constexpr bool slot_map<T>::contains(key_type key) const noexcept
{
    return find_index(key) != m_Slots.size();
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::reference slot_map<T>::operator[](key_type key) noexcept
{
    return m_Slots[key.nIndex].value;
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::const_reference slot_map<T>::operator[](key_type key) const noexcept
{
    return m_Slots[key.nIndex].value;
}

template<slot_map_value_c T>
constexpr void slot_map<T>::swap(slot_map& other) noexcept
{
    std::swap(m_Slots, other.m_Slots);
    std::swap(m_nSize, other.m_nSize);
    std::swap(m_nFreeSlotHead, other.m_nFreeSlotHead);
}

template<slot_map_value_c T>
constexpr void slot_map<T>::add_free_slot()
{
    // A new slot is added as free, so a throwing element constructor leaves it in the free list.
    m_Slots.emplace_back();
    m_nFreeSlotHead = static_cast<u32>(m_Slots.size() - 1);
}

template<slot_map_value_c T>
template<class... args_t>
constexpr typename slot_map<T>::key_type slot_map<T>::construct_in_free_slot(args_t&&... args)
{
    const u32 nIndex        = m_nFreeSlotHead;
    slot&     freeSlot      = m_Slots[nIndex];
    const u32 nNextFreeSlot = freeSlot.nNextFreeSlot;

#if QX_EXCEPTIONS
    if constexpr (!std::is_nothrow_constructible_v<T, args_t&&...>)
    {
        try
        {
            std::construct_at(&freeSlot.value, std::forward<args_t>(args)...);
        }
        catch (...)
        {
            // Restore the free list link, which the failed construction could overwrite.
            std::construct_at(&freeSlot.nNextFreeSlot, nNextFreeSlot);
            throw;
        }
    }
    else
#endif
    {
        std::construct_at(&freeSlot.value, std::forward<args_t>(args)...);
    }

    m_nFreeSlotHead = nNextFreeSlot;
    ++freeSlot.nGeneration;
    ++m_nSize;

    return key_type { nIndex, freeSlot.nGeneration };
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::size_type slot_map<T>::find_index(key_type key) const noexcept
{
    // A null key has an even generation and never matches an occupied slot.
    if (key.nIndex < m_Slots.size())
    {
        const slot& keySlot = m_Slots[key.nIndex];
        if (keySlot.occupied() && keySlot.nGeneration == key.nGeneration)
            return key.nIndex;
    }

    return m_Slots.size();
}

template<slot_map_value_c T>
constexpr typename slot_map<T>::size_type slot_map<T>::next_occupied(size_type nIndex) const noexcept
{
    while (nIndex < m_Slots.size() && !m_Slots[nIndex].occupied())
        ++nIndex;

    return nIndex;
}

template<slot_map_value_c T>
constexpr void slot_map<T>::erase_index(size_type nIndex) noexcept
{
    slot& erasedSlot = m_Slots[nIndex];
    std::destroy_at(&erasedSlot.value);
    --m_nSize;

    if (erasedSlot.nGeneration == k_nLastGeneration)
    {
        // Retired: stays free with an even generation and is never reused.
        std::construct_at(&erasedSlot.nNextFreeSlot, k_nNoFreeSlot);
        erasedSlot.nGeneration = 0;
        return;
    }

    std::construct_at(&erasedSlot.nNextFreeSlot, m_nFreeSlotHead);
    ++erasedSlot.nGeneration;
    m_nFreeSlotHead = static_cast<u32>(nIndex);
}

// slot

// Storage of one element or a link of the free slots list.
// An odd generation marks an occupied slot, so the keys of elements only have odd generations.
template<slot_map_value_c T>
struct slot_map<T>::slot
{
    union
    {
        T   value;
        u32 nNextFreeSlot;
    };

    u32 nGeneration = 0;

    constexpr slot() noexcept;
    constexpr slot(slot&& other) noexcept(std::is_nothrow_move_constructible_v<T>);
    constexpr slot(const slot& other)
        requires std::copy_constructible<T>;
    slot& operator=(const slot&) = delete;
    slot& operator=(slot&&)      = delete;
    constexpr ~slot();

    constexpr bool occupied() const noexcept;
};

template<slot_map_value_c T>
constexpr slot_map<T>::slot::slot() noexcept : nNextFreeSlot(k_nNoFreeSlot)
{
}

template<slot_map_value_c T>
constexpr slot_map<T>::slot::slot(slot&& other) noexcept(std::is_nothrow_move_constructible_v<T>)
    : nGeneration(other.nGeneration)
{
    if (occupied())
        std::construct_at(&value, std::move(other.value));
    else
        std::construct_at(&nNextFreeSlot, other.nNextFreeSlot);
}

template<slot_map_value_c T>
constexpr slot_map<T>::slot::slot(const slot& other)
    requires std::copy_constructible<T>
    : nGeneration(other.nGeneration)
{
    if (occupied())
        std::construct_at(&value, other.value);
    else
        std::construct_at(&nNextFreeSlot, other.nNextFreeSlot);
}

// The union member is destroyed explicitly
QX_PUSH_SUPPRESS_MSVC_WARNINGS(4583);

template<slot_map_value_c T>
constexpr slot_map<T>::slot::~slot()
{
    if (occupied())
        std::destroy_at(&value);
}

QX_POP_SUPPRESS_MSVC_WARNINGS();

template<slot_map_value_c T>
constexpr bool slot_map<T>::slot::occupied() const noexcept
{
    return (nGeneration & 1) != 0;
}

// basic_iterator

template<slot_map_value_c T>
template<bool const_t>
constexpr slot_map<T>::basic_iterator<const_t>::basic_iterator(const basic_iterator<!const_t>& other) noexcept
    requires(const_t)
    : m_pContainer(other.m_pContainer)
    , m_nIndex(other.m_nIndex)
{
}

template<slot_map_value_c T>
template<bool const_t>
constexpr typename slot_map<T>::template basic_iterator<const_t>::reference slot_map<T>::basic_iterator<
    const_t>::operator*() const noexcept
{
    return m_pContainer->m_Slots[m_nIndex].value;
}

template<slot_map_value_c T>
template<bool const_t>
constexpr typename slot_map<T>::template basic_iterator<const_t>::pointer slot_map<T>::basic_iterator<
    const_t>::operator->() const noexcept
{
    return &m_pContainer->m_Slots[m_nIndex].value;
}

template<slot_map_value_c T>
template<bool const_t>
constexpr typename slot_map<T>::template basic_iterator<const_t>& slot_map<T>::basic_iterator<
    const_t>::operator++() noexcept
{
    m_nIndex = m_pContainer->next_occupied(m_nIndex + 1);
    return *this;
}

template<slot_map_value_c T>
template<bool const_t>
constexpr typename slot_map<T>::template basic_iterator<const_t> slot_map<T>::basic_iterator<const_t>::operator++(
    int) noexcept
{
    basic_iterator it = *this;
    ++*this;
    return it;
}

template<slot_map_value_c T>
template<bool const_t>
constexpr typename slot_map<T>::template basic_iterator<const_t>& slot_map<T>::basic_iterator<
    const_t>::operator--() noexcept
{
    do
    {
        --m_nIndex;
    } while (!m_pContainer->m_Slots[m_nIndex].occupied());

    return *this;
}

template<slot_map_value_c T>
template<bool const_t>
constexpr typename slot_map<T>::template basic_iterator<const_t> slot_map<T>::basic_iterator<const_t>::operator--(
    int) noexcept
{
    basic_iterator it = *this;
    --*this;
    return it;
}

template<slot_map_value_c T>
template<bool const_t>
constexpr typename slot_map<T>::key_type slot_map<T>::basic_iterator<const_t>::key() const noexcept
{
    return key_type { static_cast<u32>(m_nIndex), m_pContainer->m_Slots[m_nIndex].nGeneration };
}

template<slot_map_value_c T>
template<bool const_t>
constexpr slot_map<T>::basic_iterator<const_t>::basic_iterator(container_type* pContainer, size_type nIndex) noexcept
    : m_pContainer(pContainer)
    , m_nIndex(nIndex)
{
}

template<slot_map_value_c T>
constexpr void swap(slot_map<T>& left, slot_map<T>& right) noexcept
{
    left.swap(right);
}

} // namespace qx
