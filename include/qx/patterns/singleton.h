/**

    @file      singleton.h
    @author    Khrapov
    @date      17.06.2019
    @copyright © Nick Khrapov, 2021. All right reserved.

**/
#pragma once

#include <type_traits>

namespace qx
{

/**

    @class   base_singleton
    @brief   Base singleton class
    @author  Khrapov
    @date    18.09.2025

**/
class base_singleton
{
    template<class T, class... dependencies_t>
        requires(std::is_base_of_v<base_singleton, dependencies_t> && ...)
    friend class singleton;

public:
    virtual ~base_singleton() = default;

private:
    base_singleton() = default;
};

/**

    @class   singleton
    @brief   Inherit the necessary singleton class from this 
    @details You can override init() and a destructor to control object creation and destruction events.
             The singletons are destroyed in the reverse order of their creation, so a singleton is destroyed
             before its dependencies. You can use multiple inheritance with this class, but T must be final.
             The instance is one per process if T is exported, see QX_API.
    @tparam  T              - singleton type
    @tparam  dependencies_t - singleton dependencies, they will be initialized before this one,
                              unless they have already been initialized
    @author  Khrapov
    @date    18.09.2025

**/
template<class T, class... dependencies_t>
    requires(std::is_base_of_v<base_singleton, dependencies_t> && ...)
class singleton : public base_singleton
{
    friend T;

public:
    /**
        @brief  Get singleton instance
        @return  - singleton instance
    **/
    static T& get_instance();

    /**
        @brief Init the singleton (called on the first get_instance())
    **/
    virtual void init();

    singleton(const singleton&)            = delete;
    singleton(singleton&&)                 = delete;
    singleton& operator=(const singleton&) = delete;
    singleton& operator=(singleton&&)      = delete;

private:
    singleton() noexcept = default;
};

} // namespace qx

#include <qx/patterns/singleton.inl>
