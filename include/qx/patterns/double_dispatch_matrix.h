/**

    @file      double_dispatch_matrix.h
    @author    Khrapov
    @date      17.01.2025
    @copyright © Nick Khrapov, 2025. All right reserved.

**/
#pragma once

#include <qx/containers/triangular_vector.h>
#include <qx/rtti/class_id.h>

#include <bit>
#include <optional>
#include <unordered_map>

namespace qx
{

/**

    @class   double_dispatch_matrix
    @brief   Functions of the pairs of types, chosen at runtime by the types of two objects
    @details A function of a pair is used for both orders of the arguments.
             An object is passed with the id of its type, see class_id::create(), or with the index of its type,
             see find_type_index(). The call by the ids searches the indices of the types; the call by the indices
             doesn't search anything, so a frequent caller takes the indices once and keeps them.
    @code
    qx::double_dispatch_matrix<bool> intersections;
    intersections.register_function<circle, square>(&intersects);
    std::optional<bool> optIntersects = intersections.invoke(circle1, square1);
    @endcode
    @tparam  return_t - return type of the functions, not void
    @author  Khrapov
    @date    16.02.2025

**/
template<class return_t>
class double_dispatch_matrix
{
public:
    using return_type = return_t;

    /**
        @brief   Add a function of a pair of types, the types get their indices if they have none, see find_type_index()
        @details A function of the same pair is replaced.
        @tparam  first_t   - first type
        @tparam  second_t  - second type, may be the same as first_t
        @param   pFunction - function of the objects of the types
    **/
    template<class first_t, class second_t>
    void register_function(return_t (*pFunction)(const first_t&, const second_t&));

    /**
        @brief  Get the index of a type
        @param  id - id of the type
        @return    - index or std::nullopt if the type has no function, see register_function()
    **/
    std::optional<size_t> find_type_index(const class_id& id) const;

    /**
        @brief  Get the index of a type
        @tparam T - type
        @return   - index or std::nullopt if the type has no function, see register_function()
    **/
    template<class T>
    std::optional<size_t> find_type_index() const;

    /**
        @brief  Call the function of the types of two objects
        @param  nFirstType  - index of the type of the first object, see find_type_index()
        @param  pFirst      - first object
        @param  nSecondType - index of the type of the second object
        @param  pSecond     - second object
        @return             - result of the function or std::nullopt if there is no function of the types
    **/
    std::optional<return_t> invoke(size_t nFirstType, const void* pFirst, size_t nSecondType, const void* pSecond)
        const;

    /**
        @brief  Call the function of the types of two objects
        @param  firstId  - id of the type of the first object
        @param  pFirst   - first object
        @param  secondId - id of the type of the second object
        @param  pSecond  - second object
        @return          - result of the function or std::nullopt if there is no function of the types
    **/
    std::optional<return_t> invoke(
        const class_id& firstId,
        const void*     pFirst,
        const class_id& secondId,
        const void*     pSecond) const;

    /**
        @brief  Call the function of the types of two objects
        @tparam first_t  - first type
        @tparam second_t - second type
        @param  first    - first object
        @param  second   - second object
        @return          - result of the function or std::nullopt if there is no function of the types
    **/
    template<class first_t, class second_t>
    std::optional<return_t> invoke(const first_t& first, const second_t& second) const;

    /**
        @brief  Check that each registered type has a function with every registered type, including itself
        @return - true if the matrix is complete
    **/
    bool check_matrix_completeness() const noexcept;

private:
    using erased_function_type = void (*)();

    // the function of a pair is stored once: its arguments are the objects of the row type and the column type
    struct function_entry
    {
        return_t (*pCall)(erased_function_type pFunction, const void* pRow, const void* pColumn) = nullptr;
        erased_function_type pFunction                                                           = nullptr;
    };

private:
    // the indices are given in the order of the registration from 0
    template<class T>
    size_t register_type();

    template<class first_t, class second_t, bool bFirstIsColumn>
    static return_t call(erased_function_type pFunction, const void* pRow, const void* pColumn);

private:
    std::unordered_map<class_id, size_t> m_TypeIndices;
    triangular_vector<function_entry>    m_Functions;
};

} // namespace qx

#include <qx/patterns/double_dispatch_matrix.inl>
