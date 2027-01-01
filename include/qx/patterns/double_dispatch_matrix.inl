/**

    @file      double_dispatch_matrix.inl
    @author    Khrapov
    @date      17.01.2025
    @copyright © Nick Khrapov, 2025. All right reserved.

**/

namespace qx
{

template<class return_t>
template<class first_t, class second_t>
void double_dispatch_matrix<return_t>::register_function(return_t (*pFunction)(const first_t&, const second_t&))
{
    const size_t nFirst  = register_type<first_t>();
    const size_t nSecond = register_type<second_t>();

    // the row is the larger index
    function_entry entry;
    entry.pFunction = std::bit_cast<erased_function_type>(pFunction);
    entry.pCall     = nFirst >= nSecond ? &call<first_t, second_t, false> : &call<first_t, second_t, true>;
    m_Functions.set(nFirst, nSecond, entry);
}

template<class return_t>
std::optional<size_t> double_dispatch_matrix<return_t>::find_type_index(const class_id& id) const
{
    const auto it = m_TypeIndices.find(id);
    return it != m_TypeIndices.end() ? std::optional(it->second) : std::nullopt;
}

template<class return_t>
template<class T>
std::optional<size_t> double_dispatch_matrix<return_t>::find_type_index() const
{
    constexpr class_id id = class_id::create<T>();
    return find_type_index(id);
}

template<class return_t>
std::optional<return_t> double_dispatch_matrix<return_t>::invoke(
    size_t      nFirstType,
    const void* pFirst,
    size_t      nSecondType,
    const void* pSecond) const
{
    if (nFirstType >= m_TypeIndices.size() || nSecondType >= m_TypeIndices.size())
        return std::nullopt;

    const function_entry& entry = m_Functions.get(nFirstType, nSecondType);
    if (!entry.pCall)
        return std::nullopt;

    return nFirstType >= nSecondType ? entry.pCall(entry.pFunction, pFirst, pSecond)
                                     : entry.pCall(entry.pFunction, pSecond, pFirst);
}

template<class return_t>
std::optional<return_t> double_dispatch_matrix<return_t>::invoke(
    const class_id& firstId,
    const void*     pFirst,
    const class_id& secondId,
    const void*     pSecond) const
{
    const std::optional<size_t> optFirst  = find_type_index(firstId);
    const std::optional<size_t> optSecond = find_type_index(secondId);
    if (!optFirst || !optSecond)
        return std::nullopt;

    return invoke(*optFirst, pFirst, *optSecond, pSecond);
}

template<class return_t>
template<class first_t, class second_t>
std::optional<return_t> double_dispatch_matrix<return_t>::invoke(const first_t& first, const second_t& second) const
{
    constexpr class_id firstId  = class_id::create<first_t>();
    constexpr class_id secondId = class_id::create<second_t>();
    return invoke(firstId, &first, secondId, &second);
}

template<class return_t>
bool double_dispatch_matrix<return_t>::check_matrix_completeness() const noexcept
{
    for (size_t nRow = 0; nRow < m_TypeIndices.size(); ++nRow)
        for (size_t nColumn = 0; nColumn <= nRow; ++nColumn)
            if (!m_Functions.get(nRow, nColumn).pCall)
                return false;

    return true;
}

template<class return_t>
template<class T>
size_t double_dispatch_matrix<return_t>::register_type()
{
    if (const std::optional<size_t> optIndex = find_type_index<T>())
        return *optIndex;

    const size_t nIndex = m_TypeIndices.size();
    m_TypeIndices.emplace(class_id::create<T>(), nIndex);

    // the elements of the new row aren't initialized
    m_Functions.resize(nIndex + 1);
    for (size_t nColumn = 0; nColumn <= nIndex; ++nColumn)
        m_Functions.set(nIndex, nColumn, function_entry {});

    return nIndex;
}

template<class return_t>
template<class first_t, class second_t, bool bFirstIsColumn>
return_t double_dispatch_matrix<return_t>::call(erased_function_type pFunction, const void* pRow, const void* pColumn)
{
    const auto pTypedFunction = std::bit_cast<return_t (*)(const first_t&, const second_t&)>(pFunction);
    if constexpr (bFirstIsColumn)
        return pTypedFunction(*static_cast<const first_t*>(pColumn), *static_cast<const second_t*>(pRow));
    else
        return pTypedFunction(*static_cast<const first_t*>(pRow), *static_cast<const second_t*>(pColumn));
}

} // namespace qx
