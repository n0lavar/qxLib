/**

    @file      assert.gtest.cpp
    @author    Khrapov
    @date      29.10.2020
    @copyright © Nick Khrapov, 2021. All right reserved.

**/
#include <common.h>

#define QX_DEBUG_BREAK() (void)0

#include <qx/asserts/asserts.h>
#include <qx/containers/string/format.h>
#include <qx/logger/cout_logger_stream.h>

#include <array>
#include <sstream>
#include <string>
#include <utility>

//V_EXCLUDE_PATH *.gtest.cpp

QX_SET_FILE_CATEGORY(CatDefault);

QX_DEFINE_CATEGORY(CatAssertsTests, qx::color::white());

static_assert(qx::details::trim_assert_expression(QXT(" nValue\t")) == QXT("nValue"));
static_assert(qx::details::split_assert_arguments(QXT("qx::assert_eq(nValue, 42)")).first == QXT("nValue"));
static_assert(qx::details::split_assert_arguments(QXT("qx::assert_eq(nValue, 42)")).second == QXT("42"));
static_assert(qx::details::split_assert_arguments(QXT("qx::assert_eq(foo(a, b), 42)")).first == QXT("foo(a, b)"));
static_assert(
    qx::details::split_assert_arguments(QXT("qx::assert_eq(value<std::pair<int, int>>(), 42)")).first
    == QXT("value<std::pair<int, int>>()"));
static_assert(
    qx::details::split_assert_arguments(QXT("qx::assert_eq(values[index(a, b)], 42)")).first
    == QXT("values[index(a, b)]"));
static_assert(qx::details::split_assert_arguments(QXT("qx::assert_eq(\"a, b\", 42)")).first == QXT("\"a, b\""));
static_assert(qx::details::split_assert_arguments(QXT("qx::assert_eq(',', 42)")).first == QXT("','"));
static_assert(qx::details::split_assert_arguments(QXT("qx::assert_eq((a, b), 42)")).first == QXT("(a, b)"));
static_assert(qx::details::split_assert_arguments(QXT("qx::assert_eq(a], 42)")).first.empty());
static_assert(qx::details::split_assert_arguments(QXT("qx::assert_eq(a}, 42)")).first.empty());
static_assert(qx::details::split_assert_arguments(QXT("qx::assert_eq([a), 42)")).first.empty());

TEST(expected_assert_tests, formats_assert_types)
{
    EXPECT_EQ(qx::format("{}", qx::assert_type::assert), "assert");
    EXPECT_EQ(qx::format("{}", qx::assert_type::verify), "verify");
    EXPECT_EQ(qx::format("{}", qx::assert_type::expect), "expect");
    EXPECT_EQ(qx::format("{}", qx::assert_type::ensure), "ensure");
    EXPECT_EQ(qx::format(L"{}", qx::assert_type::assert), L"assert");
    EXPECT_EQ(qx::format(L"{}", qx::assert_type::verify), L"verify");
    EXPECT_EQ(qx::format(L"{}", qx::assert_type::expect), L"expect");
    EXPECT_EQ(qx::format(L"{}", qx::assert_type::ensure), L"ensure");
}

class assert_exit_tests_fixture : public ::testing::Test
{
protected:
    void SetUp() override;

    void TearDown() override;
};

inline void assert_exit_tests_fixture::SetUp()
{
    qx::get_logger().reset();
    qx::get_logger().add_stream(qx::cout_logger_stream());
}

inline void assert_exit_tests_fixture::TearDown()
{
    qx::get_logger().reset();
}

TEST_F(assert_exit_tests_fixture, assert)
{
#if QX_WITH_DEBUG_ASSERTS
    EXPECT_EXIT({ QX_ASSERT(0); }, ::testing::ExitedWithCode(0), "\\[0\\]");
    EXPECT_EXIT({ QX_ASSERT(0, ""); }, ::testing::ExitedWithCode(0), "\\[0\\]");
    EXPECT_EXIT({ QX_ASSERT_C(0, CatAssertsTests); }, ::testing::ExitedWithCode(0), "\\[0\\]");
    EXPECT_EXIT({ QX_ASSERT_C(0, CatAssertsTests, ""); }, ::testing::ExitedWithCode(0), "\\[0\\]");
    EXPECT_EXIT({ QX_ASSERT(QX_NO_ENTRY); }, ::testing::ExitedWithCode(0), "\\(false && \"No entry\"\\)");
    EXPECT_EXIT(
        { QX_ASSERT(QX_NO_ENTRY, "{}", 42); },
        ::testing::ExitedWithCode(0),
        "\\(false && \"No entry\"\\)\\] 42");
    EXPECT_EXIT(
        { QX_ASSERT_C(QX_NO_ENTRY, CatAssertsTests); },
        ::testing::ExitedWithCode(0),
        "\\(false && \"No entry\"\\)");
    EXPECT_EXIT(
        { QX_ASSERT_C(QX_NO_ENTRY, CatAssertsTests, "{}", 42); },
        ::testing::ExitedWithCode(0),
        "\\(false && \"No entry\"\\)\\] 42");
#else
    // must not crash, as it must expand to nothing
    QX_ASSERT(0);
    QX_ASSERT(0, "");
    QX_ASSERT_C(0, CatDeCatAssertsTestsfault);
    QX_ASSERT_C(0, CatAssertsTests, "");
    QX_ASSERT(QX_NO_ENTRY);
    QX_ASSERT(QX_NO_ENTRY, "{}", 42);
    QX_ASSERT_C(QX_NO_ENTRY, CatAssertsTests);
    QX_ASSERT_C(QX_NO_ENTRY, CatAssertsTests, "{}", 42);
#endif
}

TEST_F(assert_exit_tests_fixture, verify)
{
    EXPECT_EXIT({ QX_VERIFY(0); }, ::testing::ExitedWithCode(0), "\\[0\\]");
    EXPECT_EXIT({ QX_VERIFY(0, ""); }, ::testing::ExitedWithCode(0), "\\[0\\]");
    EXPECT_EXIT({ QX_VERIFY_C(0, CatAssertsTests); }, ::testing::ExitedWithCode(0), "\\[0\\]");
    EXPECT_EXIT({ QX_VERIFY_C(0, CatAssertsTests, ""); }, ::testing::ExitedWithCode(0), "\\[0\\]");
    EXPECT_EXIT({ QX_VERIFY(QX_NO_ENTRY); }, ::testing::ExitedWithCode(0), "\\(false && \"No entry\"\\)");
    EXPECT_EXIT(
        { QX_VERIFY(QX_NO_ENTRY, "{}", 42); },
        ::testing::ExitedWithCode(0),
        "\\(false && \"No entry\"\\)\\] 42");
    EXPECT_EXIT(
        { QX_VERIFY_C(QX_NO_ENTRY, CatAssertsTests); },
        ::testing::ExitedWithCode(0),
        "\\(false && \"No entry\"\\)");
    EXPECT_EXIT(
        { QX_VERIFY_C(QX_NO_ENTRY, CatAssertsTests, "{}", 42); },
        ::testing::ExitedWithCode(0),
        "\\(false && \"No entry\"\\)\\] 42");
}

QX_PUSH_SUPPRESS_MSVC_WARNINGS(4390);
QX_PUSH_SUPPRESS_CLANG_WARNINGS("-Wdangling-else");
QX_PUSH_SUPPRESS_CLANG_WARNINGS("-Wreturn-type");
QX_PUSH_SUPPRESS_CLANG_WARNINGS("-Wempty-body");

static void foo()
{
}

#define TEST_QX_ASSERT_COMMON(macro_call) \
    do                                    \
    {                                     \
        macro_call;                       \
                                          \
        if (false)                        \
            macro_call;                   \
                                          \
        if (false)                        \
            macro_call;                   \
        else                              \
            foo();                        \
                                          \
        if (false)                        \
            foo();                        \
        else                              \
            macro_call;                   \
                                          \
        if (false)                        \
        {                                 \
            macro_call;                   \
            foo();                        \
        }                                 \
                                          \
        if (false)                        \
            foo();                        \
        else                              \
        {                                 \
            macro_call;                   \
            foo();                        \
        }                                 \
    } while (false)

#define TEST_QX_ASSERT_COMMON_LOOP(macro_call) \
    do                                         \
    {                                          \
        TEST_QX_ASSERT_COMMON(macro_call);     \
    } while (false)

TEST(qx_assert, assert_compilation)
{
    GTEST_SKIP();

    TEST_QX_ASSERT_COMMON(QX_ASSERT(false));
    TEST_QX_ASSERT_COMMON(QX_ASSERT(false, "msg {}", 41));
    TEST_QX_ASSERT_COMMON(QX_ASSERT_C(false, CatAssertsTests));
    TEST_QX_ASSERT_COMMON(QX_ASSERT_C(false, CatAssertsTests, "msg {}", 41));
    TEST_QX_ASSERT_COMMON(QX_ASSERT(QX_NO_ENTRY));
    TEST_QX_ASSERT_COMMON(QX_ASSERT(QX_NO_ENTRY, "msg {}", 41));
    TEST_QX_ASSERT_COMMON(QX_ASSERT_C(QX_NO_ENTRY, CatAssertsTests));
    TEST_QX_ASSERT_COMMON(QX_ASSERT_C(QX_NO_ENTRY, CatAssertsTests, "msg {}", 41));
}

TEST(qx_assert, verify_compilation)
{
    GTEST_SKIP();

    TEST_QX_ASSERT_COMMON(QX_VERIFY(false));
    TEST_QX_ASSERT_COMMON(QX_VERIFY(false, "msg {}", 41));
    TEST_QX_ASSERT_COMMON(QX_VERIFY_C(false, CatAssertsTests));
    TEST_QX_ASSERT_COMMON(QX_VERIFY_C(false, CatAssertsTests, "msg {}", 41));
    TEST_QX_ASSERT_COMMON(QX_VERIFY(QX_NO_ENTRY));
    TEST_QX_ASSERT_COMMON(QX_VERIFY(QX_NO_ENTRY, "msg {}", 41));
    TEST_QX_ASSERT_COMMON(QX_VERIFY_C(QX_NO_ENTRY, CatAssertsTests));
    TEST_QX_ASSERT_COMMON(QX_VERIFY_C(QX_NO_ENTRY, CatAssertsTests, "msg {}", 41));
}

TEST(qx_assert, ensure_compilation)
{
    GTEST_SKIP();

    TEST_QX_ASSERT_COMMON(QX_ENSURE(false));
    TEST_QX_ASSERT_COMMON(QX_ENSURE(false, "msg {}", 41));
    TEST_QX_ASSERT_COMMON(QX_ENSURE_C(false, CatAssertsTests));
    TEST_QX_ASSERT_COMMON(QX_ENSURE_C(false, CatAssertsTests, "msg {}", 41));
    TEST_QX_ASSERT_COMMON(QX_ENSURE(QX_NO_ENTRY));
    TEST_QX_ASSERT_COMMON(QX_ENSURE(QX_NO_ENTRY, "msg {}", 41));
    TEST_QX_ASSERT_COMMON(QX_ENSURE_C(QX_NO_ENTRY, CatAssertsTests));
    TEST_QX_ASSERT_COMMON(QX_ENSURE_C(QX_NO_ENTRY, CatAssertsTests, "msg {}", 41));
}

#define TEST_QX_ASSERT_BOOL(macro_call) \
    TEST_QX_ASSERT_COMMON(macro_call);  \
                                        \
    if (macro_call)                     \
        ;                               \
                                        \
    [[maybe_unused]] const bool QX_LINE_NAME(result) = macro_call

TEST(qx_assert, expect_compilation)
{
    GTEST_SKIP();

    TEST_QX_ASSERT_BOOL(QX_EXPECT(false));
    TEST_QX_ASSERT_BOOL(QX_EXPECT(false, "msg {}", 41));
    TEST_QX_ASSERT_BOOL(QX_EXPECT_C(false, CatAssertsTests));
    TEST_QX_ASSERT_BOOL(QX_EXPECT_C(false, CatAssertsTests, "msg {}", 41));
    TEST_QX_ASSERT_BOOL(QX_EXPECT(QX_NO_ENTRY));
    TEST_QX_ASSERT_BOOL(QX_EXPECT(QX_NO_ENTRY, "msg {}", 41));
    TEST_QX_ASSERT_BOOL(QX_EXPECT_C(QX_NO_ENTRY, CatAssertsTests));
    TEST_QX_ASSERT_BOOL(QX_EXPECT_C(QX_NO_ENTRY, CatAssertsTests, "msg {}", 41));

    TEST_QX_ASSERT_COMMON_LOOP(QX_EXPECT_CONTINUE(false));
    TEST_QX_ASSERT_COMMON_LOOP(QX_EXPECT_CONTINUE(false, "msg {}", 41));
    TEST_QX_ASSERT_COMMON_LOOP(QX_EXPECT_CONTINUE_C(false, CatAssertsTests));
    TEST_QX_ASSERT_COMMON_LOOP(QX_EXPECT_CONTINUE_C(false, CatAssertsTests, "msg {}", 41));

    TEST_QX_ASSERT_COMMON_LOOP(QX_EXPECT_BREAK(false));
    TEST_QX_ASSERT_COMMON_LOOP(QX_EXPECT_BREAK(false, "msg {}", 41));
    TEST_QX_ASSERT_COMMON_LOOP(QX_EXPECT_BREAK_C(false, CatAssertsTests));
    TEST_QX_ASSERT_COMMON_LOOP(QX_EXPECT_BREAK_C(false, CatAssertsTests, "msg {}", 41));

    TEST_QX_ASSERT_COMMON(QX_EXPECT_RETURN(false));
    TEST_QX_ASSERT_COMMON(QX_EXPECT_RETURN(false, "msg {}", 41));
    TEST_QX_ASSERT_COMMON(QX_EXPECT_RETURN_C(false, CatAssertsTests));
    TEST_QX_ASSERT_COMMON(QX_EXPECT_RETURN_C(false, CatAssertsTests, "msg {}", 41));

    [[maybe_unused]] auto Check = []() -> int
    {
        TEST_QX_ASSERT_COMMON(QX_EXPECT_RETURN_T(false, 1));
        TEST_QX_ASSERT_COMMON(QX_EXPECT_RETURN_T(false, 1, "msg {}", 41));
        TEST_QX_ASSERT_COMMON(QX_EXPECT_RETURN_CT(false, CatAssertsTests, 1));
        TEST_QX_ASSERT_COMMON(QX_EXPECT_RETURN_CT(false, CatAssertsTests, 1, "msg {}", 41));
    };
}

QX_POP_SUPPRESS_CLANG_WARNINGS();
QX_POP_SUPPRESS_CLANG_WARNINGS();
QX_POP_SUPPRESS_CLANG_WARNINGS();
QX_POP_SUPPRESS_MSVC_WARNINGS();

class assert_callback_tests_fixture : public ::testing::Test
{
protected:
    void SetUp() override;

    void TearDown() override;

protected:
    qx::string_view     m_svExpectedCondition;
    const qx::category* m_pExpectedCategory   = nullptr;
    qx::assert_type     m_eExpectedAssertType = qx::assert_type::assert;
    qx::string_view     m_svExpectedUserMessage;
    qx::string          m_sExpectedFunction;
    qx::string_view     m_svExpectedFile;
    i32                 m_nExpectedLine = 0;

    bool m_bHit = false;
};

inline void assert_callback_tests_fixture::SetUp()
{
    auto config        = qx::asserts_manager::get_instance().get_config();
    config.onAssertion = [this](
                             qx::string_view     svCondition,
                             const qx::category& category,
                             qx::assert_type     eAssertType,
                             qx::string_view     svUserMessage,
                             qx::string_view     svFunction,
                             qx::string_view     svFile,
                             i32                 nLine)
    {
        EXPECT_EQ(svCondition, m_svExpectedCondition);
        EXPECT_EQ(*m_pExpectedCategory, category);
        EXPECT_EQ(m_eExpectedAssertType, eAssertType);
        EXPECT_EQ(m_svExpectedUserMessage, svUserMessage);
        EXPECT_EQ(m_sExpectedFunction, svFunction);
        EXPECT_EQ(m_svExpectedFile, svFile);
        EXPECT_EQ(m_nExpectedLine, nLine);

        m_bHit = true;
    };

    qx::asserts_manager::get_instance().set_config(std::move(config));
}

inline void assert_callback_tests_fixture::TearDown()
{
    EXPECT_TRUE(m_bHit || !QX_WITH_DEBUG_ASSERTS);

    qx::asserts_manager::get_instance().set_config(qx::asserts_manager::config());
}

// A fatal assertion ends the process of the death test, so the checks of the callback are passed by the exit code
class assert_fatal_callback_tests_fixture : public assert_callback_tests_fixture
{
protected:
    void SetUp() override;

    void TearDown() override;
};

inline void assert_fatal_callback_tests_fixture::SetUp()
{
    assert_callback_tests_fixture::SetUp();

    auto config   = qx::asserts_manager::get_instance().get_config();
    config.onExit = [this](const qx::category&, qx::assert_type)
    {
        std::exit(m_bHit && !HasFailure() ? 0 : 1);
    };

    qx::asserts_manager::get_instance().set_config(std::move(config));
}

inline void assert_fatal_callback_tests_fixture::TearDown()
{
    qx::asserts_manager::get_instance().set_config(qx::asserts_manager::config());
}

#define TEST_ON_ASSERTION(macro_call, condition, category, assert_type, user_message) \
    TEST_F(assert_callback_tests_fixture, QX_LINE_NAME(test_on_assertion))            \
    {                                                                                 \
        this->m_svExpectedCondition   = QXT(QX_STRINGIFY(condition));                 \
        this->m_pExpectedCategory     = &category;                                    \
        this->m_eExpectedAssertType   = assert_type;                                  \
        this->m_svExpectedUserMessage = QXT(user_message);                            \
        this->m_sExpectedFunction     = qx::to_string(__FUNCTION__);                  \
        this->m_svExpectedFile        = QXT(__FILE__);                                \
        this->m_nExpectedLine         = QX_LINE;                                      \
                                                                                      \
        macro_call;                                                                   \
    }

#define TEST_ON_FATAL_ASSERTION(macro_call, condition, category, assert_type, user_message) \
    TEST_F(assert_fatal_callback_tests_fixture, QX_LINE_NAME(test_on_assertion))            \
    {                                                                                       \
        this->m_svExpectedCondition   = QXT(QX_STRINGIFY(condition));                       \
        this->m_pExpectedCategory     = &category;                                          \
        this->m_eExpectedAssertType   = assert_type;                                        \
        this->m_svExpectedUserMessage = QXT(user_message);                                  \
        this->m_sExpectedFunction     = qx::to_string(__FUNCTION__);                        \
        this->m_svExpectedFile        = QXT(__FILE__);                                      \
        this->m_nExpectedLine         = QX_LINE;                                            \
                                                                                            \
        EXPECT_EXIT({ macro_call; }, ::testing::ExitedWithCode(0), "");                     \
    }

#define TEST_ON_ASSERTION_LOOP(macro_call, condition, category, assert_type, user_message) \
    TEST_F(assert_callback_tests_fixture, QX_LINE_NAME(test_on_assertion))                 \
    {                                                                                      \
        this->m_svExpectedCondition   = QXT(QX_STRINGIFY(condition));                      \
        this->m_pExpectedCategory     = &category;                                         \
        this->m_eExpectedAssertType   = assert_type;                                       \
        this->m_svExpectedUserMessage = QXT(user_message);                                 \
        this->m_sExpectedFunction     = qx::to_string(__FUNCTION__);                       \
        this->m_svExpectedFile        = QXT(__FILE__);                                     \
        this->m_nExpectedLine         = QX_LINE;                                           \
                                                                                           \
        do                                                                                 \
        {                                                                                  \
            macro_call;                                                                    \
        } while (false);                                                                   \
    }

#define TEST_ON_ASSERTION_RETURN(macro_call, condition, category, assert_type, user_message) \
    TEST_F(assert_callback_tests_fixture, QX_LINE_NAME(test_on_assertion))                   \
    {                                                                                        \
        auto Check = [this]() -> int                                                         \
        {                                                                                    \
            this->m_svExpectedCondition   = QXT(QX_STRINGIFY(condition));                    \
            this->m_pExpectedCategory     = &category;                                       \
            this->m_eExpectedAssertType   = assert_type;                                     \
            this->m_svExpectedUserMessage = QXT(user_message);                               \
            this->m_sExpectedFunction     = qx::to_string(__FUNCTION__);                     \
            this->m_svExpectedFile        = QXT(__FILE__);                                   \
            this->m_nExpectedLine         = QX_LINE;                                         \
                                                                                             \
            macro_call;                                                                      \
            return 0;                                                                        \
        };                                                                                   \
        Check();                                                                             \
    }

// clang-format off
#if QX_WITH_DEBUG_ASSERTS
TEST_ON_FATAL_ASSERTION(QX_ASSERT(false),                                                false,       CatDefault,      qx::assert_type::assert, "");
TEST_ON_FATAL_ASSERTION(QX_ASSERT(false, "msg {}", 41),                                  false,       CatDefault,      qx::assert_type::assert, "msg 41");
TEST_ON_FATAL_ASSERTION(QX_ASSERT_C(false, CatAssertsTests),                             false,       CatAssertsTests, qx::assert_type::assert, "");
TEST_ON_FATAL_ASSERTION(QX_ASSERT_C(false, CatAssertsTests, "msg {}", 41),               false,       CatAssertsTests, qx::assert_type::assert, "msg 41");
TEST_ON_FATAL_ASSERTION(QX_ASSERT(QX_NO_ENTRY),                                          QX_NO_ENTRY, CatDefault,      qx::assert_type::assert, "");
TEST_ON_FATAL_ASSERTION(QX_ASSERT(QX_NO_ENTRY, "msg {}", 41),                            QX_NO_ENTRY, CatDefault,      qx::assert_type::assert, "msg 41");
TEST_ON_FATAL_ASSERTION(QX_ASSERT_C(QX_NO_ENTRY, CatAssertsTests),                       QX_NO_ENTRY, CatAssertsTests, qx::assert_type::assert, "");
TEST_ON_FATAL_ASSERTION(QX_ASSERT_C(QX_NO_ENTRY, CatAssertsTests, "msg {}", 41),         QX_NO_ENTRY, CatAssertsTests, qx::assert_type::assert, "msg 41");
#endif
                                                                                         
TEST_ON_FATAL_ASSERTION(QX_VERIFY(false),                                                false,       CatDefault,      qx::assert_type::verify, "");
TEST_ON_FATAL_ASSERTION(QX_VERIFY(false, "msg {}", 41),                                  false,       CatDefault,      qx::assert_type::verify, "msg 41");
TEST_ON_FATAL_ASSERTION(QX_VERIFY_C(false, CatAssertsTests),                             false,       CatAssertsTests, qx::assert_type::verify, "");
TEST_ON_FATAL_ASSERTION(QX_VERIFY_C(false, CatAssertsTests, "msg {}", 41),               false,       CatAssertsTests, qx::assert_type::verify, "msg 41");
TEST_ON_FATAL_ASSERTION(QX_VERIFY(QX_NO_ENTRY),                                          QX_NO_ENTRY, CatDefault,      qx::assert_type::verify, "");
TEST_ON_FATAL_ASSERTION(QX_VERIFY(QX_NO_ENTRY, "msg {}", 41),                            QX_NO_ENTRY, CatDefault,      qx::assert_type::verify, "msg 41");
TEST_ON_FATAL_ASSERTION(QX_VERIFY_C(QX_NO_ENTRY, CatAssertsTests),                       QX_NO_ENTRY, CatAssertsTests, qx::assert_type::verify, "");
TEST_ON_FATAL_ASSERTION(QX_VERIFY_C(QX_NO_ENTRY, CatAssertsTests, "msg {}", 41),         QX_NO_ENTRY, CatAssertsTests, qx::assert_type::verify, "msg 41");
                                                                                         
TEST_ON_ASSERTION(QX_ENSURE(false),                                                      false,       CatDefault,      qx::assert_type::ensure, "");
TEST_ON_ASSERTION(QX_ENSURE(false, "msg {}", 41),                                        false,       CatDefault,      qx::assert_type::ensure, "msg 41");
TEST_ON_ASSERTION(QX_ENSURE_C(false, CatAssertsTests),                                   false,       CatAssertsTests, qx::assert_type::ensure, "");
TEST_ON_ASSERTION(QX_ENSURE_C(false, CatAssertsTests, "msg {}", 41),                     false,       CatAssertsTests, qx::assert_type::ensure, "msg 41");
TEST_ON_ASSERTION(QX_ENSURE(QX_NO_ENTRY),                                                QX_NO_ENTRY, CatDefault,      qx::assert_type::ensure, "");
TEST_ON_ASSERTION(QX_ENSURE(QX_NO_ENTRY, "msg {}", 41),                                  QX_NO_ENTRY, CatDefault,      qx::assert_type::ensure, "msg 41");
TEST_ON_ASSERTION(QX_ENSURE_C(QX_NO_ENTRY, CatAssertsTests),                             QX_NO_ENTRY, CatAssertsTests, qx::assert_type::ensure, "");
TEST_ON_ASSERTION(QX_ENSURE_C(QX_NO_ENTRY, CatAssertsTests, "msg {}", 41),               QX_NO_ENTRY, CatAssertsTests, qx::assert_type::ensure, "msg 41");
                                                                                         
TEST_ON_ASSERTION_LOOP(QX_EXPECT_CONTINUE(false),                                        false,       CatDefault,      qx::assert_type::expect, "");
TEST_ON_ASSERTION_LOOP(QX_EXPECT_CONTINUE(false, "msg {}", 41),                          false,       CatDefault,      qx::assert_type::expect, "msg 41");
TEST_ON_ASSERTION_LOOP(QX_EXPECT_CONTINUE_C(false, CatAssertsTests),                     false,       CatAssertsTests, qx::assert_type::expect, "");
TEST_ON_ASSERTION_LOOP(QX_EXPECT_CONTINUE_C(false, CatAssertsTests, "msg {}", 41),       false,       CatAssertsTests, qx::assert_type::expect, "msg 41");
                                                                                         
TEST_ON_ASSERTION_LOOP(QX_EXPECT_BREAK(false),                                           false,       CatDefault,      qx::assert_type::expect, "");
TEST_ON_ASSERTION_LOOP(QX_EXPECT_BREAK(false, "msg {}", 41),                             false,       CatDefault,      qx::assert_type::expect, "msg 41");
TEST_ON_ASSERTION_LOOP(QX_EXPECT_BREAK_C(false, CatAssertsTests),                        false,       CatAssertsTests, qx::assert_type::expect, "");
TEST_ON_ASSERTION_LOOP(QX_EXPECT_BREAK_C(false, CatAssertsTests, "msg {}", 41),          false,       CatAssertsTests, qx::assert_type::expect, "msg 41");
                                                                                         
TEST_ON_ASSERTION(QX_EXPECT_RETURN(false),                                               false,       CatDefault,      qx::assert_type::expect, "");
TEST_ON_ASSERTION(QX_EXPECT_RETURN(false, "msg {}", 41),                                 false,       CatDefault,      qx::assert_type::expect, "msg 41");
TEST_ON_ASSERTION(QX_EXPECT_RETURN_C(false, CatAssertsTests),                            false,       CatAssertsTests, qx::assert_type::expect, "");
TEST_ON_ASSERTION(QX_EXPECT_RETURN_C(false, CatAssertsTests, "msg {}", 41),              false,       CatAssertsTests, qx::assert_type::expect, "msg 41");
                                                                                         
TEST_ON_ASSERTION_RETURN(QX_EXPECT_RETURN_T(false, 1),                                   false,       CatDefault,      qx::assert_type::expect, "");
TEST_ON_ASSERTION_RETURN(QX_EXPECT_RETURN_T(false, 1, "msg {}", 41),                     false,       CatDefault,      qx::assert_type::expect, "msg 41");
TEST_ON_ASSERTION_RETURN(QX_EXPECT_RETURN_CT(false, CatAssertsTests, 1),                 false,       CatAssertsTests, qx::assert_type::expect, "");
TEST_ON_ASSERTION_RETURN(QX_EXPECT_RETURN_CT(false, CatAssertsTests, 1, "msg {}", 41),   false,       CatAssertsTests, qx::assert_type::expect, "msg 41");
// clang-format on
