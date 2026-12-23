/**

    @file      delegate.gtest.cpp
    @author    Khrapov
    @date      7.01.2024
    @copyright © Nick Khrapov, 2024. All right reserved.

**/
#include <common.h>

#include <qx/containers/string/string.h>
#include <qx/meta/type_strings.h>
#include <qx/patterns/delegate.h>

#include <expected>
#include <optional>
#include <span>

//V_EXCLUDE_PATH *.gtest.cpp

struct sum_pipe
{
    sum_pipe operator|(const sum_pipe& pipe) const
    {
        return { .nData = nData + pipe.nData, .sData = sData + pipe.sData };
    }

    bool operator==(const sum_pipe&) const = default;

    size_t     nData = 0;
    qx::string sData {};
};

struct not_a_pipe
{
    bool operator==(const not_a_pipe&) const = default;

    size_t     nData = 0;
    qx::string sData {};
};

enum class callable_type
{
    lambda,
    function,
    static_method,
    method
};

static std::vector<callable_type> g_Tracker;




// ----------------------------------------------------- callables -----------------------------------------------------

template<class get_get_result_t, class return_t, class args_tuple_t>
struct get_lambda;

template<class get_get_result_t, class return_t>
struct get_lambda<get_get_result_t, return_t, std::tuple<void>>
{
    static constexpr auto value = []()
    {
        g_Tracker.push_back(callable_type::lambda);
        return get_get_result_t::value();
    };
};

template<class get_get_result_t, class return_t, class... args_t>
struct get_lambda<get_get_result_t, return_t, std::tuple<args_t...>>
{
    static constexpr auto value = [](args_t... args)
    {
        g_Tracker.push_back(callable_type::lambda);
        return get_get_result_t::value(args...);
    };
};




template<class get_get_result_t, class return_t, class... args_t>
static return_t function(args_t... args)
{
    g_Tracker.push_back(callable_type::function);
    return get_get_result_t::value(args...);
}

template<class get_get_result_t, class return_t, class args_tuple_t>
struct get_function;

template<class get_get_result_t, class return_t, class... args_t>
struct get_function<get_get_result_t, return_t, std::tuple<args_t...>>
{
    static constexpr auto value = function<get_get_result_t, return_t, args_t...>;
};

template<class get_get_result_t, class return_t>
struct get_function<get_get_result_t, return_t, std::tuple<void>>
{
    static constexpr auto value = function<get_get_result_t, return_t>;
};




template<class get_get_result_t, class return_t, class... args_t>
class static_method_component
{
public:
    static return_t callback(args_t... args);
};

template<class get_get_result_t, class return_t, class... args_t>
inline return_t static_method_component<get_get_result_t, return_t, args_t...>::callback(args_t... args)
{
    g_Tracker.push_back(callable_type::static_method);
    return get_get_result_t::value(args...);
}

template<class get_get_result_t, class return_t>
class static_method_component<get_get_result_t, return_t, void>
{
public:
    static return_t callback();
};

template<class get_get_result_t, class return_t>
inline return_t static_method_component<get_get_result_t, return_t, void>::callback()
{
    g_Tracker.push_back(callable_type::static_method);
    return get_get_result_t::value();
}

template<class get_get_result_t, class return_t, class args_tuple_t>
struct get_static_method;

template<class get_get_result_t, class return_t, class... args_t>
struct get_static_method<get_get_result_t, return_t, std::tuple<args_t...>>
{
    static constexpr auto value = static_method_component<get_get_result_t, return_t, args_t...>::callback;
};




template<class get_get_result_t, class return_t, class args_tuple_t>
class method_component;

template<class get_get_result_t, class return_t, class... args_t>
class method_component<get_get_result_t, return_t, std::tuple<args_t...>>
{
public:
    return_t callback(args_t... args);
};

template<class get_get_result_t, class return_t, class... args_t>
inline return_t method_component<get_get_result_t, return_t, std::tuple<args_t...>>::callback(args_t... args)
{
    g_Tracker.push_back(callable_type::method);
    return get_get_result_t::value(args...);
}

template<class get_get_result_t, class return_t>
class method_component<get_get_result_t, return_t, std::tuple<std::type_identity<void>>>
{
public:
    return_t callback();
};

template<class get_get_result_t, class return_t>
inline return_t method_component<get_get_result_t, return_t, std::tuple<std::type_identity<void>>>::callback()
{
    g_Tracker.push_back(callable_type::method);
    return get_get_result_t::value();
}




// ---------------------------------------------- execute args generator ---------------------------------------------

static size_t get_next_value(size_t nValue)
{
    return (nValue + 1) * 2;
}

template<class return_t, class... args_t>
struct execute_generator;

template<>
struct execute_generator<void, void>
{
    static void execute(qx::delegate<void()>& delegate, size_t)
    {
        delegate.execute();
    }
};

template<>
struct execute_generator<void, size_t>
{
    static void execute(qx::delegate<void(size_t)>& delegate, size_t nBroadcast)
    {
        delegate.execute(get_next_value(nBroadcast));
    }
};

template<>
struct execute_generator<void, size_t, const qx::string&>
{
    static void execute(qx::delegate<void(size_t, const qx::string&)>& delegate, size_t nBroadcast)
    {
        size_t nNextValue = get_next_value(nBroadcast);
        delegate.execute(nNextValue, qx::string::static_from(nNextValue));
    }
};

template<class return_t>
struct execute_generator<return_t, void>
{
    static return_t execute(qx::delegate<return_t()>& delegate, size_t)
    {
        return delegate.execute();
    }
};

template<class return_t>
struct execute_generator<return_t, size_t>
{
    static return_t execute(qx::delegate<return_t(size_t)>& delegate, size_t nBroadcast)
    {
        return delegate.execute(get_next_value(nBroadcast));
    }
};

template<class return_t>
struct execute_generator<return_t, size_t, const qx::string&>
{
    static return_t execute(qx::delegate<return_t(size_t, const qx::string&)>& delegate, size_t nBroadcast)
    {
        size_t nNextValue = get_next_value(nBroadcast);
        return delegate.execute(nNextValue, qx::string::static_from(nNextValue));
    }
};



// --------------------------------------------- callable result generator ---------------------------------------------

template<class return_t, class... args_t>
struct get_get_result;

template<>
struct get_get_result<void, void>
{
    static constexpr void call()
    {
    }
    static constexpr auto value = &call;
};

template<class... args_t>
struct get_get_result<void, args_t...>
{
    static constexpr void call(args_t...)
    {
    }
    static constexpr auto value = &call;
};

template<>
struct get_get_result<sum_pipe, void>
{
    static sum_pipe call()
    {
        return sum_pipe {};
    }
    static constexpr auto value = &call;
};

template<class... args_t>
struct get_get_result<sum_pipe, args_t...>
{
    static sum_pipe call(args_t... args)
    {
        return sum_pipe { args... };
    }
    static constexpr auto value = &call;
};


template<>
struct get_get_result<not_a_pipe, void>
{
    static not_a_pipe call()
    {
        return not_a_pipe {};
    }
    static constexpr auto value = &call;
};

template<class... args_t>
struct get_get_result<not_a_pipe, args_t...>
{
    static not_a_pipe call(args_t... args)
    {
        return not_a_pipe { args... };
    }
    static constexpr auto value = &call;
};



// ------------------------------------------------------- traits ------------------------------------------------------

// gcc and clang have a compiler bug not allowing to compile std::shared_ptr<T<std::tuple<void>>>
// https://stackoverflow.com/questions/78068095/making-shared-pointer-of-template-class-using-stdtuplevoid-tries-to-form-a-r
template<class T>
struct replace_void
{
    using type = T;
};

template<>
struct replace_void<void>
{
    using type = std::type_identity<void>;
};

template<class T, class... args_t>
struct get_delegate_type
{
    using type = qx::delegate<T(args_t...)>;
};

template<class T>
struct get_delegate_type<T, void>
{
    using type = qx::delegate<T()>;
};

template<class return_t, class... args_t>
struct delegate_fixture_traits
{
    using return_type         = return_t;
    using args_tuple_type     = std::tuple<args_t...>;
    using delegate_type       = get_delegate_type<return_t, args_t...>::type;
    using get_get_result_type = get_get_result<return_t, args_t...>;
    using method_component_type =
        method_component<get_get_result_type, return_type, std::tuple<typename replace_void<args_t>::type...>>;
    using execute_generator = ::execute_generator<return_t, args_t...>;
};

using implementations_type = ::testing::Types<
    delegate_fixture_traits<void, void>,
    delegate_fixture_traits<void, size_t>,
    delegate_fixture_traits<void, size_t, const qx::string&>,
    delegate_fixture_traits<sum_pipe, void>,
    delegate_fixture_traits<sum_pipe, size_t>,
    delegate_fixture_traits<sum_pipe, size_t, const qx::string&>,
    delegate_fixture_traits<not_a_pipe, void>,
    delegate_fixture_traits<not_a_pipe, size_t>,
    delegate_fixture_traits<not_a_pipe, size_t, const qx::string&>>;

template<class traits_t>
class delegate_base_fixture : public ::testing::Test
{
protected:
    void TearDown() override;

    void check_execute(bool bExpectFilled)
        requires(std::is_void_v<typename traits_t::return_type>);

    void check_execute(bool bExpectFilled)
        requires(
            !std::is_void_v<typename traits_t::return_type>
            && std::tuple_size_v<typename traits_t::args_tuple_type> == 1
            && std::is_same_v<std::tuple_element_t<0, typename traits_t::args_tuple_type>, void>);

    void check_execute(bool bExpectFilled)
        requires(
            !std::is_void_v<typename traits_t::return_type>
            && std::tuple_size_v<typename traits_t::args_tuple_type> == 1
            && std::is_same_v<std::tuple_element_t<0, typename traits_t::args_tuple_type>, size_t>);

    void check_execute(bool bExpectFilled)
        requires(
            !std::is_void_v<typename traits_t::return_type>
            && std::tuple_size_v<typename traits_t::args_tuple_type> == 2);

protected:
    typename traits_t::delegate_type m_Delegate;
    std::optional<callable_type>     m_optCallableType;
};

template<class traits_t>
inline void delegate_base_fixture<traits_t>::TearDown()
{
    Test::TearDown();
    check_execute(true);
}

template<class traits_t>
inline void delegate_base_fixture<traits_t>::check_execute(bool bExpectFilled)
    requires(std::is_void_v<typename traits_t::return_type>)
{
    size_t nBroadcast = 0;

    traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 1 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 2 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 3 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    g_Tracker.clear();
}

template<class traits_t>
inline void delegate_base_fixture<traits_t>::check_execute(bool bExpectFilled)
    requires(
        !std::is_void_v<typename traits_t::return_type> && std::tuple_size_v<typename traits_t::args_tuple_type> == 1
        && std::is_same_v<std::tuple_element_t<0, typename traits_t::args_tuple_type>, void>)
{
    size_t nBroadcast = 0;

    typename traits_t::return_type result1 = traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(result1, typename traits_t::return_type());
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 1 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    typename traits_t::return_type result2 = traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(result2, typename traits_t::return_type());
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 2 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    typename traits_t::return_type result3 = traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(result3, typename traits_t::return_type());
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 3 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    g_Tracker.clear();
}

template<class traits_t>
inline void delegate_base_fixture<traits_t>::check_execute(bool bExpectFilled)
    requires(
        !std::is_void_v<typename traits_t::return_type> && std::tuple_size_v<typename traits_t::args_tuple_type> == 1
        && std::is_same_v<std::tuple_element_t<0, typename traits_t::args_tuple_type>, size_t>)
{
    size_t nBroadcast = 0;

    typename traits_t::return_type result1 = traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(result1.nData, bExpectFilled ? 2 : 0);
    EXPECT_EQ(result1.sData, QXT(""));
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 1 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    typename traits_t::return_type result2 = traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(result2.nData, bExpectFilled ? 4 : 0);
    EXPECT_EQ(result2.sData, QXT(""));
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 2 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    typename traits_t::return_type result3 = traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(result3.nData, bExpectFilled ? 6 : 0);
    EXPECT_EQ(result3.sData, QXT(""));
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 3 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    g_Tracker.clear();
}

template<class traits_t>
inline void delegate_base_fixture<traits_t>::check_execute(bool bExpectFilled)
    requires(
        !std::is_void_v<typename traits_t::return_type> && std::tuple_size_v<typename traits_t::args_tuple_type> == 2)
{
    size_t nBroadcast = 0;

    typename traits_t::return_type result1 = traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(result1.nData, bExpectFilled ? 2 : 0);
    EXPECT_EQ(result1.sData, bExpectFilled ? QXT("2") : QXT(""));
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 1 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    typename traits_t::return_type result2 = traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(result2.nData, bExpectFilled ? 4 : 0);
    EXPECT_EQ(result2.sData, bExpectFilled ? QXT("4") : QXT(""));
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 2 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    typename traits_t::return_type result3 = traits_t::execute_generator::execute(m_Delegate, nBroadcast++);
    EXPECT_EQ(result3.nData, bExpectFilled ? 6 : 0);
    EXPECT_EQ(result3.sData, bExpectFilled ? QXT("6") : QXT(""));
    EXPECT_EQ(g_Tracker.size(), bExpectFilled ? 3 : 0);
    if (bExpectFilled)
        EXPECT_EQ(g_Tracker.back(), *m_optCallableType);

    g_Tracker.clear();
}




// --------------------------------------------------- token fixture ---------------------------------------------------

template<class traits_t>
class delegate_token_fixture : public delegate_base_fixture<traits_t>
{
};

TYPED_TEST_SUITE(delegate_token_fixture, implementations_type);

TYPED_TEST(delegate_token_fixture, token_lambda)
{
    this->m_optCallableType = callable_type::lambda;
    this->m_Delegate.add_token(
        get_lambda<
            typename TypeParam::get_get_result_type,
            typename TypeParam::return_type,
            typename TypeParam::args_tuple_type>::value);
}

TYPED_TEST(delegate_token_fixture, token_function)
{
    this->m_optCallableType = callable_type::function;
    this->m_Delegate.add_token(
        get_function<
            typename TypeParam::get_get_result_type,
            typename TypeParam::return_type,
            typename TypeParam::args_tuple_type>::value);
}

TYPED_TEST(delegate_token_fixture, token_static_method)
{
    this->m_optCallableType = callable_type::static_method;
    this->m_Delegate.add_token(
        get_static_method<
            typename TypeParam::get_get_result_type,
            typename TypeParam::return_type,
            typename TypeParam::args_tuple_type>::value);
}

TYPED_TEST(delegate_token_fixture, token_method)
{
    this->m_optCallableType = callable_type::method;
    typename TypeParam::method_component_type component;
    this->m_Delegate.add_token(component, &TypeParam::method_component_type::callback);
}




// -------------------------------------------- destruction callback fixture -------------------------------------------

template<class traits_t>
class delegate_destruction_callback_fixture : public delegate_base_fixture<traits_t>
{
protected:
    void TearDown() override;

protected:
    qx::destruction_callback m_DelegateDestructionCallback;
};

template<class traits_t>
inline void delegate_destruction_callback_fixture<traits_t>::TearDown()
{
    delegate_base_fixture<traits_t>::TearDown();

    m_DelegateDestructionCallback = qx::destruction_callback();
    delegate_base_fixture<traits_t>::check_execute(false);
}

TYPED_TEST_SUITE(delegate_destruction_callback_fixture, implementations_type);

TYPED_TEST(delegate_destruction_callback_fixture, destruction_callback_lambda)
{
    this->m_optCallableType             = callable_type::lambda;
    this->m_DelegateDestructionCallback = this->m_Delegate.add_destruction_callback(
        get_lambda<
            typename TypeParam::get_get_result_type,
            typename TypeParam::return_type,
            typename TypeParam::args_tuple_type>::value);
}

TYPED_TEST(delegate_destruction_callback_fixture, destruction_callback_function)
{
    this->m_optCallableType             = callable_type::function;
    this->m_DelegateDestructionCallback = this->m_Delegate.add_destruction_callback(
        get_function<
            typename TypeParam::get_get_result_type,
            typename TypeParam::return_type,
            typename TypeParam::args_tuple_type>::value);
}

TYPED_TEST(delegate_destruction_callback_fixture, destruction_callback_static_method)
{
    this->m_optCallableType             = callable_type::static_method;
    this->m_DelegateDestructionCallback = this->m_Delegate.add_destruction_callback(
        get_static_method<
            typename TypeParam::get_get_result_type,
            typename TypeParam::return_type,
            typename TypeParam::args_tuple_type>::value);
}

TYPED_TEST(delegate_destruction_callback_fixture, destruction_callback_method)
{
    this->m_optCallableType = callable_type::method;
    typename TypeParam::method_component_type component;
    this->m_DelegateDestructionCallback =
        this->m_Delegate.add_destruction_callback(component, &TypeParam::method_component_type::callback);
}




// ---------------------------------------------------- weak fixture ---------------------------------------------------

template<class traits_t>
class delegate_weak_fixture : public delegate_base_fixture<traits_t>
{
protected:
    void TearDown() override;

protected:
    std::shared_ptr<typename traits_t::method_component_type> m_pComponent =
        std::make_shared<typename traits_t::method_component_type>();
    qx::delegate_token_type m_DelegateToken;
};

template<class traits_t>
inline void delegate_weak_fixture<traits_t>::TearDown()
{
    delegate_base_fixture<traits_t>::TearDown();

    m_pComponent.reset();
    delegate_base_fixture<traits_t>::check_execute(false);
}

TYPED_TEST_SUITE(delegate_weak_fixture, implementations_type);

TYPED_TEST(delegate_weak_fixture, weak_lambda)
{
    this->m_optCallableType = callable_type::lambda;
    this->m_DelegateToken   = this->m_Delegate.add_weak(
        std::weak_ptr<typename TypeParam::method_component_type>(this->m_pComponent),
        get_lambda<
            typename TypeParam::get_get_result_type,
            typename TypeParam::return_type,
            typename TypeParam::args_tuple_type>::value);
}

TYPED_TEST(delegate_weak_fixture, weak_function)
{
    this->m_optCallableType = callable_type::function;
    this->m_DelegateToken   = this->m_Delegate.add_weak(
        std::weak_ptr<typename TypeParam::method_component_type>(this->m_pComponent),
        get_function<
            typename TypeParam::get_get_result_type,
            typename TypeParam::return_type,
            typename TypeParam::args_tuple_type>::value);
}

TYPED_TEST(delegate_weak_fixture, weak_static_method)
{
    this->m_optCallableType = callable_type::static_method;
    this->m_DelegateToken   = this->m_Delegate.add_weak(
        std::weak_ptr<typename TypeParam::method_component_type>(this->m_pComponent),
        get_static_method<
            typename TypeParam::get_get_result_type,
            typename TypeParam::return_type,
            typename TypeParam::args_tuple_type>::value);
}




class delegate_common_tests_fixture : public ::testing::Test
{
protected:
    using return_type         = sum_pipe;
    using args_tuple_type     = std::tuple<size_t, const qx::string&>;
    using delegate_type       = qx::delegate<sum_pipe(size_t, const qx::string&)>;
    using get_get_result_type = get_get_result<sum_pipe, size_t, const qx::string&>;

protected:
    void SetUp() override;

protected:
    delegate_type           m_Delegate;
    qx::delegate_token_type m_Token1;
    qx::delegate_token_type m_Token2;
    qx::delegate_token_type m_Token3;
};

inline void delegate_common_tests_fixture::SetUp()
{
    m_Token1 = m_Delegate.add_token(get_lambda<get_get_result_type, sum_pipe, args_tuple_type>::value);
    m_Token2 = m_Delegate.add_token(get_function<get_get_result_type, sum_pipe, args_tuple_type>::value);
    m_Token3 = m_Delegate.add_token(get_static_method<get_get_result_type, sum_pipe, args_tuple_type>::value);
}


// ------------------------------------------------- check pipe result -------------------------------------------------

TEST_F(delegate_common_tests_fixture, pipe)
{
    std::vector expectedResult { callable_type::lambda, callable_type::function, callable_type::static_method };

    sum_pipe result1 = m_Delegate.execute(5, QXT("1"));
    EXPECT_EQ(result1.nData, 15);
    EXPECT_EQ(result1.sData, QXT("111"));
    EXPECT_EQ(g_Tracker, expectedResult);
    g_Tracker.clear();

    sum_pipe result2 = m_Delegate.execute(2, QXT("//"));
    EXPECT_EQ(result2.nData, 6);
    EXPECT_EQ(result2.sData, QXT("//////"));
    EXPECT_EQ(g_Tracker, expectedResult);
    g_Tracker.clear();
    sum_pipe result3 = m_Delegate.execute(0, QXT("-*/"));
    EXPECT_EQ(result3.nData, 0);
    EXPECT_EQ(result3.sData, QXT("-*/-*/-*/"));
    EXPECT_EQ(g_Tracker, expectedResult);
    g_Tracker.clear();
}




// ------------------------------------------------ check remove, clear ------------------------------------------------

TEST_F(delegate_common_tests_fixture, remove)
{
    sum_pipe result1 = m_Delegate.execute(5, QXT("1"));
    EXPECT_EQ(result1.nData, 15);
    EXPECT_EQ(result1.sData, QXT("111"));
    std::vector expectedResult1 { callable_type::lambda, callable_type::function, callable_type::static_method };
    EXPECT_EQ(g_Tracker, expectedResult1);
    g_Tracker.clear();

    EXPECT_TRUE(m_Delegate.remove(m_Token1));

    sum_pipe result2 = m_Delegate.execute(5, QXT("1"));
    EXPECT_EQ(result2.nData, 10);
    EXPECT_EQ(result2.sData, QXT("11"));
    std::vector expectedResult2 { callable_type::function, callable_type::static_method };
    EXPECT_EQ(g_Tracker, expectedResult2);
    g_Tracker.clear();

    EXPECT_TRUE(m_Delegate.remove(m_Token2));

    sum_pipe result3 = m_Delegate.execute(5, QXT("1"));
    EXPECT_EQ(result3.nData, 5);
    EXPECT_EQ(result3.sData, QXT("1"));
    std::vector expectedResult3 { callable_type::static_method };
    EXPECT_EQ(g_Tracker, expectedResult3);
    g_Tracker.clear();

    EXPECT_FALSE(m_Delegate.remove(m_Token2));

    sum_pipe result4 = m_Delegate.execute(5, QXT("1"));
    EXPECT_EQ(result4.nData, 5);
    EXPECT_EQ(result4.sData, QXT("1"));
    std::vector expectedResult4 { callable_type::static_method };
    EXPECT_EQ(g_Tracker, expectedResult4);
    g_Tracker.clear();

    EXPECT_TRUE(m_Delegate.remove(m_Token3));

    sum_pipe result5 = m_Delegate.execute(5, QXT("1"));
    EXPECT_EQ(result5.nData, 0);
    EXPECT_EQ(result5.sData, QXT(""));
    std::vector<callable_type> expectedResult5;
    EXPECT_EQ(g_Tracker, expectedResult5);
    g_Tracker.clear();
}

TEST_F(delegate_common_tests_fixture, clear)
{
    sum_pipe result1 = m_Delegate.execute(5, QXT("1"));
    EXPECT_EQ(result1.nData, 15);
    EXPECT_EQ(result1.sData, QXT("111"));
    std::vector expectedResult1 { callable_type::lambda, callable_type::function, callable_type::static_method };
    EXPECT_EQ(g_Tracker, expectedResult1);
    g_Tracker.clear();

    m_Delegate.clear();

    sum_pipe result2 = m_Delegate.execute(5, QXT("1"));
    EXPECT_EQ(result2.nData, 0);
    EXPECT_EQ(result2.sData, QXT(""));
    std::vector<callable_type> expectedResult2;
    EXPECT_EQ(g_Tracker, expectedResult2);
    g_Tracker.clear();
}




// ------------------------------------------------------ priority -----------------------------------------------------

TEST_F(delegate_common_tests_fixture, priority)
{
    m_Delegate.add_token(get_static_method<get_get_result_type, sum_pipe, args_tuple_type>::value, qx::priority::high);
    m_Delegate.add_token(get_lambda<get_get_result_type, sum_pipe, args_tuple_type>::value, qx::priority::very_high);
    m_Delegate.add_token(get_function<get_get_result_type, sum_pipe, args_tuple_type>::value, qx::priority::low);
    m_Delegate.add_token(
        get_static_method<get_get_result_type, sum_pipe, args_tuple_type>::value,
        qx::priority::very_low);
    m_Delegate.add_token(get_lambda<get_get_result_type, sum_pipe, args_tuple_type>::value, qx::priority::low);
    m_Delegate.add_token(get_function<get_get_result_type, sum_pipe, args_tuple_type>::value, qx::priority::high);

    m_Delegate.execute(5, QXT("1"));

    std::vector expectedResult { callable_type::lambda,   callable_type::static_method, callable_type::function,
                                 callable_type::lambda,   callable_type::function,      callable_type::static_method,
                                 callable_type::function, callable_type::lambda,        callable_type::static_method };
    EXPECT_EQ(g_Tracker, expectedResult);
    g_Tracker.clear();
}



// ---------------------------------------------------- other tests ----------------------------------------------------

TEST(delegate, singlecast)
{
    qx::delegate<sum_pipe(size_t, const qx::string&)> delegate =
        qx::delegate<sum_pipe(size_t, const qx::string&)>::create_singlecast(
            [](size_t, const qx::string&)
            {
                return sum_pipe();
            });
}

TEST(delegate, non_pipe_result)
{
    qx::delegate<not_a_pipe(size_t, const qx::string&)> delegate;

    delegate.add_token(
        [](size_t nData, const qx::string& sData)
        {
            return not_a_pipe { nData, sData };
        });
    delegate.add_token(
        [](size_t nData, const qx::string& sData)
        {
            return not_a_pipe { nData + 1, sData + sData };
        });

    not_a_pipe result = delegate.execute(0, QXT("0"));
    EXPECT_EQ(result.nData, 1);
    EXPECT_EQ(result.sData, QXT("00"));
}

TEST(delegate, size)
{
    qx::delegate<int()> delegate;
    EXPECT_EQ(delegate.execute(), 0);
    EXPECT_TRUE(delegate.empty());
    EXPECT_EQ(delegate.size(), 0);

    qx::delegate_token_type token1 = delegate.add_token(
        []()
        {
            return 1;
        });
    EXPECT_EQ(delegate.execute(), 1);
    EXPECT_FALSE(delegate.empty());
    EXPECT_EQ(delegate.size(), 1);

    qx::delegate_token_type token2 = delegate.add_token(
        []()
        {
            return 2;
        });
    EXPECT_EQ(delegate.execute(), 3);
    EXPECT_FALSE(delegate.empty());
    EXPECT_EQ(delegate.size(), 2);

    qx::delegate_token_type token3 = delegate.add_token(
        []()
        {
            return 4;
        });
    EXPECT_EQ(delegate.execute(), 7);
    EXPECT_FALSE(delegate.empty());
    EXPECT_EQ(delegate.size(), 3);

    delegate.remove(token3);
    EXPECT_EQ(delegate.execute(), 3);
    EXPECT_FALSE(delegate.empty());
    EXPECT_EQ(delegate.size(), 2);

    delegate.remove(token2);
    EXPECT_EQ(delegate.execute(), 1);
    EXPECT_FALSE(delegate.empty());
    EXPECT_EQ(delegate.size(), 1);

    delegate.remove(token1);
    EXPECT_EQ(delegate.execute(), 0);
    EXPECT_TRUE(delegate.empty());
    EXPECT_EQ(delegate.size(), 0);
}

// ------------------------------------------- changes during the execution -------------------------------------------

TEST(delegate, remove_during_execution)
{
    qx::delegate<void()> delegate;
    std::vector<int>     calls;

    qx::delegate_token_type token1;
    qx::delegate_token_type token2;
    token1 = delegate.add_token(
        [&]()
        {
            calls.push_back(1);

            // itself and the next one
            EXPECT_TRUE(delegate.remove(token1));
            EXPECT_TRUE(delegate.remove(token2));
            EXPECT_FALSE(delegate.remove(token2));
        });
    token2 = delegate.add_token(
        [&]()
        {
            calls.push_back(2);
        });
    delegate.add_token(
        [&]()
        {
            calls.push_back(3);
        });

    delegate.execute();
    EXPECT_EQ(calls, (std::vector { 1, 3 }));
    EXPECT_EQ(delegate.size(), 1);

    calls.clear();
    delegate.execute();
    EXPECT_EQ(calls, (std::vector { 3 }));
}

TEST(delegate, destruction_callback_during_execution)
{
    qx::delegate<void()>                    delegate;
    std::vector<int>                        calls;
    std::optional<qx::destruction_callback> optSecond;

    const qx::destruction_callback first = delegate.add_destruction_callback(
        [&]()
        {
            calls.push_back(1);
            optSecond.reset();
        });
    optSecond = delegate.add_destruction_callback(
        [&]()
        {
            calls.push_back(2);
        });

    delegate.execute();
    EXPECT_EQ(calls, (std::vector { 1 }));
    EXPECT_EQ(delegate.size(), 1);
}

// removes its callables in the destructor
struct subscriber
{
    std::vector<qx::destruction_callback> callbacks;
};

TEST(delegate, remove_in_destructor_of_captured_object)
{
    qx::delegate<void()> delegate;
    std::vector<int>     calls;

    auto pSubscriber = std::make_shared<subscriber>();
    for (int i = 0; i < 3; ++i)
    {
        pSubscriber->callbacks.push_back(delegate.add_destruction_callback(
            [&calls, i]()
            {
                calls.push_back(i);
            }));
    }

    // owns the subscriber, so its callables are removed when this one is destroyed after the execution
    std::optional<qx::destruction_callback> optOwner;
    optOwner = delegate.add_destruction_callback(
        [&optOwner, pSubscriber]()
        {
            optOwner.reset();
        });

    const std::weak_ptr<subscriber> pWeakSubscriber = pSubscriber;
    pSubscriber.reset();

    delegate.execute();
    EXPECT_EQ(calls, (std::vector { 0, 1, 2 }));
    EXPECT_TRUE(pWeakSubscriber.expired());
    EXPECT_TRUE(delegate.empty());

    calls.clear();
    delegate.execute();
    EXPECT_TRUE(calls.empty());
}

TEST(delegate, remove_added_in_destructor_of_captured_object)
{
    qx::delegate<void()> delegate;
    int                  nCalls      = 0;
    auto                 pSubscriber = std::make_shared<subscriber>();

    delegate.add_token(
        [&]()
        {
            if (!pSubscriber)
                return;

            for (int i = 0; i < 4; ++i)
            {
                pSubscriber->callbacks.push_back(delegate.add_destruction_callback(
                    [&nCalls]()
                    {
                        ++nCalls;
                    }));
            }

            const qx::delegate_token_type owner = delegate.add_token(
                [pOwned = std::move(pSubscriber)]()
                {
                });
            EXPECT_EQ(delegate.size(), 6);
            EXPECT_TRUE(delegate.remove(owner));
            EXPECT_EQ(delegate.size(), 1);
        });

    delegate.execute();
    delegate.execute();
    EXPECT_EQ(nCalls, 0);
    EXPECT_EQ(delegate.size(), 1);
}

TEST(delegate, clear_in_destructor_of_captured_object)
{
    qx::delegate<void()> delegate;
    int                  nCalls      = 0;
    auto                 pSubscriber = std::make_shared<subscriber>();

    const auto AddCallables = [&]()
    {
        for (int i = 0; i < 4; ++i)
        {
            pSubscriber->callbacks.push_back(delegate.add_destruction_callback(
                [&nCalls]()
                {
                    ++nCalls;
                }));
        }
    };

    AddCallables();
    delegate.add_token(
        [&]()
        {
            AddCallables();
            delegate.add_token(
                [pOwned = std::move(pSubscriber)]()
                {
                });
            delegate.clear();
        });

    delegate.execute();
    EXPECT_EQ(nCalls, 4);
    EXPECT_TRUE(delegate.empty());

    delegate.execute();
    EXPECT_EQ(nCalls, 4);
}

TEST(delegate, clear_dead_in_destructor_of_captured_object)
{
    qx::delegate<void()> delegate;
    int                  nCalls      = 0;
    auto                 pSubscriber = std::make_shared<subscriber>();
    auto                 pOwnerAlive = std::make_shared<int>();
    const auto           pAlive      = std::make_shared<int>();

    const auto AddCall = [&nCalls]()
    {
        ++nCalls;
    };

    // die with the subscriber, i.e. while the subscription of its owner is removed
    std::vector<std::shared_ptr<int>> objects;
    for (int i = 0; i < 4; ++i)
    {
        objects.push_back(std::make_shared<int>());
        delegate.add_weak(std::weak_ptr(objects.back()), AddCall);
    }

    pSubscriber->callbacks.push_back(delegate.add_destruction_callback(AddCall));
    delegate.add_weak(
        std::weak_ptr(pOwnerAlive),
        [pOwned = std::move(pSubscriber), objects_ = std::move(objects)]()
        {
        });
    delegate.add_weak(std::weak_ptr(pAlive), AddCall);

    pOwnerAlive.reset();
    delegate.clear_dead();

    // the objects have died after the search for the dead ones, so they may be still counted
    delegate.clear_dead();
    EXPECT_EQ(delegate.size(), 1);

    delegate.execute();
    EXPECT_EQ(nCalls, 1);
}

TEST(delegate, add_during_execution)
{
    qx::delegate<void()>                 delegate;
    std::vector<int>                     calls;
    std::vector<qx::delegate_token_type> added;

    delegate.add_token(
        [&]()
        {
            calls.push_back(1);

            // before and after the current callable, both are called from the next execution
            if (added.empty())
            {
                added.push_back(delegate.add_token(
                    [&]()
                    {
                        calls.push_back(0);
                    },
                    qx::priority::very_high));
                added.push_back(delegate.add_token(
                    [&]()
                    {
                        calls.push_back(3);
                    },
                    qx::priority::very_low));
            }
        });
    delegate.add_token(
        [&]()
        {
            calls.push_back(2);
        });

    delegate.execute();
    EXPECT_EQ(calls, (std::vector { 1, 2 }));
    EXPECT_EQ(delegate.size(), 4);

    calls.clear();
    delegate.execute();
    EXPECT_EQ(calls, (std::vector { 0, 1, 2, 3 }));
}

TEST(delegate, clear_during_execution)
{
    qx::delegate<int()> delegate;
    int                 nCalls = 0;

    delegate.add_token(
        [&]()
        {
            ++nCalls;
            delegate.clear();
            return 1;
        });
    delegate.add_token(
        [&]()
        {
            ++nCalls;
            return 2;
        });

    EXPECT_EQ(delegate.execute(), 1);
    EXPECT_EQ(nCalls, 1);
    EXPECT_TRUE(delegate.empty());
    EXPECT_EQ(delegate.execute(), 0);

    // the cleared delegate is filled again
    delegate.add_token(
        []()
        {
            return 4;
        });
    EXPECT_EQ(delegate.execute(), 4);
}

TEST(delegate, nested_execution)
{
    qx::delegate<void(bool)> delegate;
    std::vector<qx::string>  calls;

    qx::delegate_token_type third;
    delegate.add_token(
        [&](bool bNested)
        {
            calls.push_back(bNested ? QXT("nested 1") : QXT("1"));
            if (!bNested)
                delegate.execute(true);
        });
    delegate.add_token(
        [&](bool bNested)
        {
            calls.push_back(bNested ? QXT("nested 2") : QXT("2"));
            if (bNested)
            {
                EXPECT_TRUE(delegate.remove(third));
                delegate.add_token(
                    [&](bool)
                    {
                        calls.push_back(QXT("added"));
                    });
            }
        });
    third = delegate.add_token(
        [&](bool bNested)
        {
            calls.push_back(bNested ? QXT("nested 3") : QXT("3"));
        });

    // the removed callable is called by neither execution, the added one after both
    delegate.execute(false);
    EXPECT_EQ(calls, (std::vector<qx::string> { QXT("1"), QXT("nested 1"), QXT("nested 2"), QXT("2") }));
    EXPECT_EQ(delegate.size(), 3);
}

TEST(delegate, other_delegate_of_same_type_during_execution)
{
    qx::delegate<void()> outer;
    qx::delegate<void()> inner;
    std::vector<int>     calls;

    inner.add_token(
        [&]()
        {
            calls.push_back(10);
        });
    outer.add_token(
        [&]()
        {
            calls.push_back(1);
            inner.execute();
        });
    outer.add_token(
        [&]()
        {
            calls.push_back(2);
        });

    outer.execute();
    EXPECT_EQ(calls, (std::vector { 1, 10, 2 }));
}

// Compilation regression: instantiating execute() with std::expected previously failed in Bloomberg clang/libc++.
// Exercise the void, piped and non-piped return paths with multiple subscribers.
TEST(delegate, expected_argument)
{
    using argument_type = std::expected<int, int>;
    argument_type value = 2;

    int                               nCalled = 0;
    qx::delegate<void(argument_type)> voidDelegate;
    voidDelegate.add_token(
        [&nCalled](argument_type arg)
        {
            nCalled += *arg;
        });
    voidDelegate.add_token(
        [&nCalled](argument_type arg)
        {
            nCalled += *arg;
        });
    voidDelegate.execute(value);
    EXPECT_EQ(nCalled, 4);

    qx::delegate<int(argument_type)> pipeDelegate;
    pipeDelegate.add_token(
        [](argument_type arg)
        {
            return *arg;
        });
    pipeDelegate.add_token(
        [](argument_type arg)
        {
            return *arg + 1;
        });
    EXPECT_EQ(pipeDelegate.execute(value), 3);

    qx::delegate<not_a_pipe(argument_type)> delegate;
    delegate.add_token(
        [](argument_type arg)
        {
            return not_a_pipe { static_cast<size_t>(*arg), {} };
        });
    delegate.add_token(
        [](argument_type arg)
        {
            return not_a_pipe { static_cast<size_t>(*arg + 1), {} };
        });
    EXPECT_EQ(delegate.execute(value).nData, 3);
}
