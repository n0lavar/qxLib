/**

    @file      delegate.inl
    @author    Khrapov
    @date      7.01.2024
    @copyright © Nick Khrapov, 2024. All right reserved.

**/

namespace qx
{

namespace details
{

/**
    @brief   Make an alive marker of a delegate
    @details Not a template and never inlined, so the marker refers only to the code of the library that exports qxLib
             (see QX_API): a delegate may outlive the library that has subscribed to it first.
    @param   pDelegate - delegate
    @return            - pointer to the delegate, expires with it
**/
QX_API QX_NO_INLINE inline std::shared_ptr<void*> make_delegate_alive_marker(void* pDelegate)
{
    return std::make_shared<void*>(pDelegate);
}

template<class return_t, class function_t>
class base_invoker
{
public:
    virtual ~base_invoker() noexcept                             = default;
    virtual return_t invoke(const function_t& function) noexcept = 0;
};

template<class return_t, class function_t, class invoke_function_t>
class invoker : public base_invoker<return_t, function_t>
{
public:
    invoker(const invoke_function_t& invoke) noexcept : m_InvokeFunction(invoke)
    {
    }

private:
    virtual return_t invoke(const function_t& function) noexcept override;

private:
    const invoke_function_t& m_InvokeFunction;
};

template<class return_t, class function_t, class invoke_function_t>
inline return_t invoker<return_t, function_t, invoke_function_t>::invoke(const function_t& function) noexcept
{
    return m_InvokeFunction(function);
}

template<class derived_t, class return_t, class... args_t>
base_delegate<derived_t, return_t, args_t...>::base_delegate(base_delegate&& other) noexcept
{
    *this = std::move(other);
}

template<class derived_t, class return_t, class... args_t>
base_delegate<derived_t, return_t, args_t...>& base_delegate<derived_t, return_t, args_t...>::operator=(
    base_delegate&& other) noexcept
{
    std::swap(m_optCallables, other.m_optCallables);
    std::swap(m_AddedDuringExecution, other.m_AddedDuringExecution);
    std::swap(m_nSize, other.m_nSize);
    std::swap(m_WeakSubscriptions, other.m_WeakSubscriptions);
    std::swap(m_pDelegateAliveMarker, other.m_pDelegateAliveMarker);

    if (m_pDelegateAliveMarker)
        *m_pDelegateAliveMarker = this;

    if (other.m_pDelegateAliveMarker)
        *other.m_pDelegateAliveMarker = &other;

    return *this;
}

template<class derived_t, class return_t, class... args_t>
template<class... creation_args_t>
derived_t base_delegate<derived_t, return_t, args_t...>::create_singlecast(creation_args_t... args) noexcept
{
    derived_t delegate;
    if constexpr (requires(derived_t d) { d.add_weak(args...); })
        delegate.add_weak(args...);
    if constexpr (requires(derived_t d) { d.add_token(args...); })
        delegate.add_token(args...);
    else
        QX_STATIC_ASSERT_NO_INSTANTIATION("No overload that takes these args");

    return delegate;
}

template<class derived_t, class return_t, class... args_t>
template<callable_c<return_t, args_t...> callable_t>
delegate_token_type base_delegate<derived_t, return_t, args_t...>::add_token(
    callable_t callable,
    priority   ePriority) noexcept
{
    time_ordered_priority_key key(ePriority);
    // SSO depends on the size of the input callable
    add_function(key, std::move(callable));
    return key;
}

template<class derived_t, class return_t, class... args_t>
template<class object_t>
delegate_token_type base_delegate<derived_t, return_t, args_t...>::add_token(
    object_t& object,
    return_t (object_t::*pMethod)(args_t...),
    priority ePriority) noexcept
{
    return add_token(
        // 2 pointers, SOO on all compilers
        [pMethod, &object](args_t... args)
        {
            return (object.*pMethod)(std::forward<args_t>(args)...);
        },
        ePriority);
}

template<class derived_t, class return_t, class... args_t>
template<callable_c<return_t, args_t...> callable_t>
destruction_callback base_delegate<derived_t, return_t, args_t...>::add_destruction_callback(
    callable_t callable,
    priority   ePriority) noexcept
{
    // SSO depends on the size of the input callable
    return add_destruction_callback(time_ordered_priority_key(ePriority), function_type(std::move(callable)));
}

template<class derived_t, class return_t, class... args_t>
template<class object_t>
destruction_callback base_delegate<derived_t, return_t, args_t...>::add_destruction_callback(
    object_t& object,
    return_t (object_t::*pMethod)(args_t...),
    priority ePriority) noexcept
{
    return add_destruction_callback(
        time_ordered_priority_key(ePriority),
        // 2 pointers, SOO on all compilers
        [&object, pMethod](args_t... args)
        {
            return (object.*pMethod)(std::forward<args_t>(args)...);
        });
}

template<class derived_t, class return_t, class... args_t>
template<class object_t, callable_c<return_t, args_t...> callable_t>
delegate_token_type base_delegate<derived_t, return_t, args_t...>::add_weak(
    std::weak_ptr<object_t> pWeakObject,
    callable_t              callable,
    priority                ePriority) noexcept
{
    time_ordered_priority_key key(ePriority);
    add_weak(
        key,
        std::move(pWeakObject),
        // SSO depends on the size of the input callable
        [callable_ = std::move(callable)](object_t*, args_t... args)
        {
            return callable_(std::forward<args_t>(args)...);
        });
    return key;
}

template<class derived_t, class return_t, class... args_t>
template<class object_t>
delegate_token_type base_delegate<derived_t, return_t, args_t...>::add_weak(
    std::weak_ptr<object_t> pWeakObject,
    return_t (object_t::*pMethod)(args_t...),
    priority ePriority) noexcept
{
    time_ordered_priority_key key(ePriority);
    add_weak(
        key,
        std::move(pWeakObject),
        // 1 pointer, SOO on all compilers
        [pMethod](object_t* pObject, args_t... args)
        {
            return (pObject->*pMethod)(std::forward<args_t>(args)...);
        });
    return key;
}

template<class derived_t, class return_t, class... args_t>
bool base_delegate<derived_t, return_t, args_t...>::remove(delegate_token_type token) noexcept
{
    clear_dead();
    m_WeakSubscriptions.erase(token);
    return remove_function(token);
}

template<class derived_t, class return_t, class... args_t>
void base_delegate<derived_t, return_t, args_t...>::clear() noexcept
{
    if (m_optCallables)
    {
        std::visit(
            []<class T>(T& value)
            {
                if constexpr (std::is_same_v<T, single_value_type>)
                {
                    value.second.bRemoved = true;
                }
                else
                {
                    for (auto&& [key, entry] : value)
                        entry.bRemoved = true;
                }
            },
            *m_optCallables);
    }

    // destroyed last, as the captured objects may use this delegate in their destructors
    const container_type addedCallables = std::exchange(m_AddedDuringExecution, {});

    m_nSize = 0;
    m_WeakSubscriptions.clear();
    apply_execution_changes(true);
}

template<class derived_t, class return_t, class... args_t>
void base_delegate<derived_t, return_t, args_t...>::clear_dead() noexcept
{
    std::vector<delegate_token_type> deadTokens;
    std::erase_if(
        m_WeakSubscriptions,
        [&deadTokens](const auto& pair)
        {
            const bool bDead = pair.second.expired();
            if (bDead)
                deadTokens.push_back(pair.first);

            return bDead;
        });

    // after the iteration, as the captured objects may use this delegate in their destructors
    for (const delegate_token_type& token : deadTokens)
        remove_function(token);
}

template<class derived_t, class return_t, class... args_t>
size_t base_delegate<derived_t, return_t, args_t...>::size() const noexcept
{
    return m_nSize;
}

template<class derived_t, class return_t, class... args_t>
bool base_delegate<derived_t, return_t, args_t...>::is_singlecast() const noexcept
{
    return size() == 1;
}

template<class derived_t, class return_t, class... args_t>
bool base_delegate<derived_t, return_t, args_t...>::empty() const noexcept
{
    return size() == 0;
}

template<class derived_t, class return_t, class... args_t>
template<class invoke_single_t, class invoke_multiple_t>
return_t base_delegate<derived_t, return_t, args_t...>::execute_internal(
    const invoke_single_t&   invokeSingle,
    const invoke_multiple_t& invokeMultiple) noexcept
{
    if (!m_optCallables)
    {
        if constexpr (std::is_void_v<return_t>)
            return;
        else
            return return_t {};
    }

    // the storage doesn't grow during an execution, so the callables keep their addresses
    ++m_nExecutions;
    const destruction_callback onExecuted(
        [this]()
        {
            --m_nExecutions;
            apply_execution_changes(true);
        });

    if (const single_value_type* pSingle = std::get_if<single_value_type>(&*m_optCallables))
    {
        if (!pSingle->second.bRemoved)
            return invokeSingle(pSingle->second.function);

        if constexpr (std::is_void_v<return_t>)
            return;
        else
            return return_t {};
    }

    // the values of the container aren't moved during the execution
    const typename container_type::mapped_container_type& entries = std::get<container_type>(*m_optCallables).values();

    invoker<return_t, function_type, invoke_single_t>   invokerSingle(invokeSingle);
    invoker<return_t, function_type, invoke_multiple_t> invokerMultiple(invokeMultiple);
    base_invoker<return_t, function_type>*              invoker = nullptr;
    if (m_nSize == 1)
        invoker = &invokerSingle;
    else
        invoker = &invokerMultiple;

    if constexpr (std::is_void_v<return_t>)
    {
        for (size_t i = 0; i < entries.size(); ++i)
            if (!entries[i].bRemoved)
                invoker->invoke(entries[i].function);

        return;
    }
    else
    {
        return_t result {};
        for (size_t i = 0; i < entries.size(); ++i)
        {
            if (entries[i].bRemoved)
                continue;

            if constexpr (delegate_pipe_c<return_t>)
                result = std::move(result) | invoker->invoke(entries[i].function);
            else
                result = invoker->invoke(entries[i].function);
        }

        return result;
    }
}

template<class derived_t, class return_t, class... args_t>
bool base_delegate<derived_t, return_t, args_t...>::remove_function(delegate_token_type token) noexcept
{
    // destroyed last, as the captured objects may use this delegate in their destructors
    function_type function;

    // isn't executed yet
    if (const auto it = m_AddedDuringExecution.find(token); it != m_AddedDuringExecution.end())
    {
        function = std::exchange(it->second.function, {});
        m_AddedDuringExecution.erase(it);
        --m_nSize;
        return true;
    }

    if (!m_optCallables)
        return false;

    // a callable may be executed right now, so it's only marked
    callable_entry* pEntry  = nullptr;
    size_t          nStored = 1;
    if (single_value_type* pSingle = std::get_if<single_value_type>(&*m_optCallables))
    {
        pEntry = pSingle->first == token ? &pSingle->second : nullptr;
    }
    else
    {
        container_type& container = std::get<container_type>(*m_optCallables);
        const auto      it        = container.find(token);
        pEntry                    = it != container.end() ? &it->second : nullptr;
        nStored                   = container.size();
    }

    if (!pEntry || pEntry->bRemoved)
        return false;

    pEntry->bRemoved = true;
    --m_nSize;

    if (m_nExecutions == 0)
        function = std::exchange(pEntry->function, {});

    // an erasure goes through all the callables, so it's done when most of them are removed
    apply_execution_changes(m_nSize * 2 < nStored);
    return true;
}

template<class derived_t, class return_t, class... args_t>
destruction_callback base_delegate<derived_t, return_t, args_t...>::add_destruction_callback(
    time_ordered_priority_key key,
    function_type             value) noexcept
{
    add_function(key, std::move(value));

    if (!m_pDelegateAliveMarker)
        m_pDelegateAliveMarker = make_delegate_alive_marker(this);

    return [key, pDelegateAliveMarker = std::weak_ptr(m_pDelegateAliveMarker)]()
    {
        if (const auto pDelegate = pDelegateAliveMarker.lock())
            static_cast<base_delegate*>(*pDelegate)->remove(key);
    };
}

template<class derived_t, class return_t, class... args_t>
void base_delegate<derived_t, return_t, args_t...>::add_function(
    time_ordered_priority_key key,
    function_type             function) noexcept
{
    clear_dead();

    ++m_nSize;
    callable_entry entry { .function = std::move(function) };

    // the executed storage doesn't change
    if (m_nExecutions > 0)
    {
        m_AddedDuringExecution.try_emplace(key, std::move(entry));
    }
    else if (!m_optCallables)
    {
        m_optCallables = variant_type(single_value_type(key, std::move(entry)));
    }
    else if (single_value_type* pSingle = std::get_if<single_value_type>(&*m_optCallables))
    {
        container_type container;
        container.try_emplace(pSingle->first, std::move(pSingle->second));
        container.try_emplace(key, std::move(entry));
        m_optCallables = std::move(container);
    }
    else
    {
        std::get<container_type>(*m_optCallables).try_emplace(key, std::move(entry));
    }
}

template<class derived_t, class return_t, class... args_t>
template<class object_t, callable_c<return_t, object_t*, args_t...> callable_t>
void base_delegate<derived_t, return_t, args_t...>::add_weak(
    time_ordered_priority_key key,
    std::weak_ptr<object_t>   pWeakObject,
    callable_t                callable) noexcept
{
    // after add_function(), which removes the dead subscriptions, so this one is removed with its function
    add_function(
        key,
        [pWeakObject, callable_ = std::move(callable)](args_t... args)
        {
            if (std::shared_ptr<object_t> pObject = pWeakObject.lock())
                return callable_(pObject.get(), std::forward<args_t>(args)...);

            return return_t();
        });
    m_WeakSubscriptions.emplace(key, pWeakObject);
}

template<class derived_t, class return_t, class... args_t>
void base_delegate<derived_t, return_t, args_t...>::apply_execution_changes(bool bEraseRemoved) noexcept
{
    if (m_nExecutions > 0)
        return;

    // destroyed last, as the captured objects may use this delegate in their destructors
    std::vector<callable_entry> removedCallables;

    if (m_optCallables)
    {
        if (single_value_type* pSingle = std::get_if<single_value_type>(&*m_optCallables))
        {
            if (pSingle->second.bRemoved)
            {
                if (pSingle->second.function)
                    removedCallables.push_back({ .function = std::exchange(pSingle->second.function, {}) });

                m_optCallables.reset();
            }
        }
        else
        {
            container_type& container = std::get<container_type>(*m_optCallables);
            if (bEraseRemoved)
            {
                for (auto&& [key, entry] : container)
                    if (entry.bRemoved && entry.function)
                        removedCallables.push_back({ .function = std::exchange(entry.function, {}) });

                std::erase_if(
                    container,
                    [](const auto& pair)
                    {
                        return pair.second.bRemoved;
                    });

                if (container.empty())
                    m_optCallables.reset();
            }
        }
    }

    if (m_AddedDuringExecution.empty())
        return;

    if (!m_optCallables)
    {
        // a single callable doesn't need a container
        if (m_AddedDuringExecution.size() == 1)
        {
            auto it        = m_AddedDuringExecution.begin();
            m_optCallables = variant_type(single_value_type(it->first, std::move(it->second)));
        }
        else
        {
            m_optCallables = std::move(m_AddedDuringExecution);
        }
    }
    else if (single_value_type* pSingle = std::get_if<single_value_type>(&*m_optCallables))
    {
        m_AddedDuringExecution.try_emplace(pSingle->first, std::move(pSingle->second));
        m_optCallables = std::move(m_AddedDuringExecution);
    }
    else
    {
        container_type& container = std::get<container_type>(*m_optCallables);
        for (auto&& [key, entry] : m_AddedDuringExecution)
            container.try_emplace(key, std::move(entry));
    }

    m_AddedDuringExecution.clear();
}

} // namespace details

template<class return_t, class... args_t>
    requires(sizeof...(args_t) > 0 && (!std::is_void_v<args_t> && ...))
return_t delegate<return_t(args_t...)>::execute(args_t... args) noexcept
{
    return this->execute_internal(
        [&args...](const typename super_type::function_type& function)
        {
            return function(std::forward<args_t>(args)...);
        },
        [&args...](const typename super_type::function_type& function)
        {
            return function(args...);
        });
}

template<class return_t>
return_t delegate<return_t(void)>::execute() noexcept
{
    return this->execute_internal(
        [](const typename super_type::function_type& function)
        {
            return function();
        },
        [](const typename super_type::function_type& function)
        {
            return function();
        });
}

} // namespace qx
