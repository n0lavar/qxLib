/**

    @file      delegate.h
    @author    Khrapov
    @date      7.01.2024
    @copyright © Nick Khrapov, 2024. All right reserved.

**/
#pragma once

#include <qx/destruction_callback.h>
#include <qx/macros/common.h>
#include <qx/macros/config.h>
#include <qx/macros/static_assert.h>
#include <qx/meta/concepts.h>
#include <qx/priority.h>

#include <concepts>
#include <flat_map>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace qx
{

template<class T>
concept delegate_pipe_c = std::default_initializable<T> && requires(T left, T right) {
    { std::move(left) | std::move(right) } -> std::convertible_to<T>;
};

using delegate_token_type = time_ordered_priority_key;

/**

    @class   delegate
    @brief   Single or multicast delegate.

    @details For a singlecast version:
             1. Create with qx::delegate<...>::create_singlecast(...);
             2. Call delegate.execute(...).

             For a multicast version:
             1. Default construct;
             2. All various callbacks with delegate.add_xxx(...);
             2. Call delegate.execute(...).

             If a delegate has only one function inside (i.e. singlecast delegate),
             it's stored inplace without a container allocation.
             If a function is small enough (token overload with max 2 bytes captured,
             object + method pointer overload, weak overload with 1 byte max captured),
             there will be no allocations at all.
             The destruction callback overloads require 1 allocation for the alive marker (1 per delegate),
             because they need to unsubscribe safely.

             A callable may add and remove the callables of its delegate, including itself, and execute it again:
             a callable removed during an execution isn't called anymore, a callable added during an execution
             is called after the outermost execution ends. Not thread safe.

    @tparam  signature_t - std::function-like signature of the delegate. For example: void(size_t, const qx::string&).
                           If the result type satisfies qx::delegate_pipe_c,
                           the result of each callable will be piped into the next one,
                           and the final result will be returned by execute().
                           Otherwise, the result of the last callable will be returned by execute(),
                           and the results of the previous callables will be ignored.
    @author  Khrapov
    @date    4.07.2025

**/
template<class signature_t>
class delegate;

namespace details
{

/**

    @class   base_delegate
    @brief   Base delegate type
    @tparam  derived_t - CRTP derived class type
    @tparam  return_t  - the exact type that all the passed callables and execute() should return
    @tparam  args_t    - the exact type that all the passed callables and execute() should take
    @author  Khrapov
    @date    17.02.2026

**/
template<class derived_t, class return_t, class... args_t>
class base_delegate
{
    friend derived_t;

    base_delegate() noexcept = default;
    base_delegate(base_delegate&& other) noexcept;
    base_delegate(const base_delegate& other) noexcept = delete;

public:
    using function_type = std::function<return_t(args_t...)>;

private:
    // a removed callable is only marked: it may be executed right now, and the erasure goes through all the callables
    struct callable_entry
    {
        function_type function;
        bool          bRemoved = false;
    };

    using single_value_type = std::pair<time_ordered_priority_key, callable_entry>;
    using container_type    = std::flat_map<time_ordered_priority_key, callable_entry>;
    using variant_type      = std::variant<single_value_type, container_type>;
    using data_type         = std::optional<variant_type>;

public:
    base_delegate& operator=(base_delegate&& other) noexcept;
    base_delegate& operator=(const base_delegate& other) noexcept = delete;

    /**
        @brief  Create a singlecast delegate
        @tparam creation_args_t - any arguments that can be used in add_weak or add_token
        @param  args            - template parameter pack
        @return                 - created delegate
    **/
    template<class... creation_args_t>
    static derived_t create_singlecast(creation_args_t... args) noexcept;

    /**
        @brief   Add a callable using a token with manual unsubscribing.
        @warning If you capture `this` in the lambda passed and the object becomes invalid, it'll crash.
                 You must unsubscribe manually using remove()
                 Consider using add_destruction_callback or add_weak.
        @tparam  callable_t - any callable type: lambda, function, static method pointer, ect
        @param   callable   - callable object
        @param   ePriority  - callable priority. Callables will be called in order of priority,
                              from highest to lowest, and in the order they were added.
        @return             - a token that can be used to remove this callable from the delegate
    **/
    template<callable_c<return_t, args_t...> callable_t>
    [[maybe_unused]] delegate_token_type add_token(callable_t callable, priority ePriority = priority::normal) noexcept;

    /**
        @brief   Add a callable using a token with manual unsubscribing.
        @warning If you capture `this` in the lambda passed and the object becomes invalid, it'll crash.
                 You must unsubscribe manually using remove()
                 Consider using add_destruction_callback or add_weak.
        @tparam  object_t  - object type
        @param   object    - object reference
        @param   pMethod   - object's method pointer
        @param   ePriority - callable priority. Callables will be called in order of priority,
                             from highest to lowest, and in the order they were added.
        @return            - a token that can be used to remove this callable from the delegate
    **/
    template<class object_t>
    [[maybe_unused]] delegate_token_type add_token(
        object_t& object,
        return_t (object_t::*pMethod)(args_t...),
        priority ePriority = priority::normal) noexcept;

    /**
        @brief  Add a callable that will be removed from the delegate when its destruction callback is destroyed
        @tparam callable_t - any callable type: lambda, function, static method pointer, ect
        @param  callable   - callable object
        @param  ePriority  - callable priority. Callables will be called in order of priority,
                             from highest to lowest, and in the order they were added.
        @return            - an object that removes this callable from the delegate on its destruction
    **/
    template<callable_c<return_t, args_t...> callable_t>
    [[nodiscard]] destruction_callback add_destruction_callback(
        callable_t callable,
        priority   ePriority = priority::normal) noexcept;

    /**
        @brief  Add a callable that will be removed from the delegate when its destruction callback is destroyed
        @tparam object_t  - object type
        @param  object    - object reference
        @param  pMethod   - object's method pointer
        @param  ePriority - callable priority. Callables will be called in order of priority,
                            from highest to lowest, and in the order they were added.
        @return           - an object that removes this callable from the delegate on its destruction
    **/
    template<class object_t>
    [[nodiscard]] destruction_callback add_destruction_callback(
        object_t& object,
        return_t (object_t::*pMethod)(args_t...),
        priority ePriority = priority::normal) noexcept;

    /**
        @brief  Add a callable that will be executed only if the appropriate weak object is valid
        @tparam object_t    - object type
        @tparam callable_t  - any callable type: lambda, function, static method pointer, ect
        @param  pWeakObject - an object to track
        @param  callable    - callable object
        @param  ePriority   - callable priority. Callables will be called in order of priority,
                              from highest to lowest, and in the order they were added.
        @return             - a token that can be used to remove this callable from the delegate
    **/
    template<class object_t, callable_c<return_t, args_t...> callable_t>
    [[maybe_unused]] delegate_token_type add_weak(
        std::weak_ptr<object_t> pWeakObject,
        callable_t              callable,
        priority                ePriority = priority::normal) noexcept;

    /**
        @brief  Add a callable that will be executed only if the appropriate weak object is valid
        @tparam object_t    - object type
        @param  pWeakObject - an object to track and to apply the method to
        @param  pMethod     - object's method pointer
        @param  ePriority   - callable priority. Callables will be called in order of priority,
                              from highest to lowest, and in the order they were added.
        @return             - a token that can be used to remove this callable from the delegate
    **/
    template<class object_t>
    [[maybe_unused]] delegate_token_type add_weak(
        std::weak_ptr<object_t> pWeakObject,
        return_t (object_t::*pMethod)(args_t...),
        priority ePriority = priority::normal) noexcept;

    /**
        @brief  Remove a callable using its token
        @param  token - callable token
        @return       - true is a callable was deleted
    **/
    bool remove(delegate_token_type token) noexcept;

    /**
        @brief Clear all the callables in this delegate
    **/
    void clear() noexcept;

    /**
        @brief Remove weak subscriptions whose tracked objects have expired, without invoking callbacks.
    **/
    void clear_dead() noexcept;

    /**
        @brief  Get the number of functions bound to this delegate
        @return  - the number of functions bound to this delegate
    **/
    size_t size() const noexcept;

    /**
        @brief  Check whether exactly one callable is bound to this delegate.
        @details Expired weak subscriptions remain counted until the callables are added or removed
                 or clear_dead() is called.
        @return - true if exactly one callable is bound
    **/
    bool is_singlecast() const noexcept;

    /**
        @brief  Check if this delegate is empty
        @return  - true if this delegate is empty
    **/
    bool empty() const noexcept;

protected:
    /**
        @brief  Execute all callables
        @tparam invoke_single_t   - a callable type that executes a delegate callable by moving args into it
        @tparam invoke_multiple_t - a callable type that executes a delegate callable by copying args into it
        @param  invokeSingle      - invoke_single_t object
        @param  invokeMultiple    - invoke_multiple_t object
        @return                   - void or piping result of all delegate callables 
    **/
    template<class invoke_single_t, class invoke_multiple_t>
    return_t execute_internal(const invoke_single_t& invokeSingle, const invoke_multiple_t& invokeMultiple) noexcept;

private:
    /**
        @brief  Remove a callable without modifying weak subscription metadata.
        @param  token - callable token
        @return       - true if a callable was removed
    **/
    bool remove_function(delegate_token_type token) noexcept;

    /**
        @brief  Add a value using the destruction callback strategy
        @param  key   - priority + time key
        @param  value - a function to add
        @return       - a destruction callback
    **/
    destruction_callback add_destruction_callback(time_ordered_priority_key key, function_type value) noexcept;

    /**
        @brief Add a delegate entity
        @param key      - priority + time key
        @param function - a function to add
    **/
    void add_function(time_ordered_priority_key key, function_type function) noexcept;

    /**
        @brief  Add a value using the weak object strategy
        @tparam object_t    - weak object type
        @tparam callable_t  - a callable to execute if the weak is alive
        @param  key         - priority + time key
        @param  pWeakObject - weak object to track
        @param  callable    - callable_t object
    **/
    template<class object_t, callable_c<return_t, object_t*, args_t...> callable_t>
    void add_weak(time_ordered_priority_key key, std::weak_ptr<object_t> pWeakObject, callable_t callable) noexcept;

    /**
        @brief Apply the changes made during the executions after the outermost one ends
        @param bEraseRemoved - true to erase the removed callables, false to leave them marked
    **/
    void apply_execution_changes(bool bEraseRemoved) noexcept;

private:
    data_type      m_optCallables;
    container_type m_AddedDuringExecution; // applied after the outermost execution
    size_t         m_nExecutions = 0;
    size_t         m_nSize       = 0; // the number of the callables that aren't removed

    std::flat_map<time_ordered_priority_key, std::weak_ptr<const void>> m_WeakSubscriptions;

    // in case a delegate was destroyed before a destruction callback
    std::shared_ptr<void*> m_pDelegateAliveMarker;
};

} // namespace details

// @copydoc delegate
template<class return_t, class... args_t>
    requires(sizeof...(args_t) > 0 && (!std::is_void_v<args_t> && ...))
class delegate<return_t(args_t...)> final
    : public details::base_delegate<delegate<return_t(args_t...)>, return_t, args_t...>
{
    using super_type = details::base_delegate<delegate, return_t, args_t...>;

public:
    /**
        @brief  Execute all the callables the delegate has
        @param  args - arguments to pass to all the callbacks
        @return      - void or piping result of all delegate callables
    **/
    return_t execute(args_t... args) noexcept;
};

// @copydoc delegate
template<class return_t>
class delegate<return_t()> final : public details::base_delegate<delegate<return_t()>, return_t>
{
    using super_type = details::base_delegate<delegate, return_t>;

public:
    /**
        @brief  Execute all the callables the delegate has
        @return  - void or piping result of all delegate callables
    **/
    return_t execute() noexcept;
};

} // namespace qx

#include <qx/patterns/delegate.inl>
