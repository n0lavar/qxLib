/**

    @file      logger.expected_log.gtest.cpp
    @author    Khrapov
    @date      25.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#include <add_failure.h>
#include <common.h>

#include <qx/logger/expected_log.h>
#include <qx/logger/memory_logger_stream.h>

QX_PUSH_SUPPRESS_ALL_WARNINGS();
#include <gtest/gtest-spi.h>
QX_POP_SUPPRESS_ALL_WARNINGS();

#include <thread>
#include <vector>

QX_DEFINE_CATEGORY(CatExpectedLog, qx::color::white());
QX_DEFINE_CATEGORY(CatOtherExpectedLog, qx::color::white());

QX_SET_FILE_CATEGORY(CatExpectedLog);

class expected_log_tests : public ::testing::Test
{
protected:
    virtual void SetUp() override;
    virtual void TearDown() override;

protected:
    static std::vector<qx::logger_message> take_messages();
};

inline void expected_log_tests::SetUp()
{
    qx::get_logger().reset();
    qx::get_logger().set_default_pattern(QXT("{verbosity:l} {message}"));
    qx::get_logger().add_stream(qx::memory_logger_stream());
}

inline void expected_log_tests::TearDown()
{
    qx::get_logger().reset();
}

inline std::vector<qx::logger_message> expected_log_tests::take_messages()
{
    qx::logger&      logger = qx::get_logger();
    std::unique_lock lock(logger.get_streams_mutex());
    return logger.get_stream<qx::memory_logger_stream>()->take_messages();
}

TEST_F(expected_log_tests, hides_matched_messages_by_default)
{
    const qx::expected_log expected =
        qx::expected_log_builder(&add_failure).message(QXT("value [0-9]+"), true).count(2).build();
    QX_LOG(qx::verbosity::warning, "value {}", 42);
    QX_LOG(qx::verbosity::error, "value {}", 13);
    EXPECT_TRUE(take_messages().empty());
}

TEST_F(expected_log_tests, lowers_matched_messages_to_selected_verbosity)
{
    qx::get_logger().register_category(CatExpectedLog, { .eRuntimeVerbosity = qx::verbosity::verbose });

    const qx::expected_log expected =
        qx::expected_log_builder(&add_failure).lower_to(qx::verbosity::verbose).count(3).build();
    QX_LOG(qx::verbosity::warning, "first");
    QX_LOG(qx::verbosity::error, "second");
    QX_LOG(qx::verbosity::critical, "third");

    const std::vector<qx::logger_message> messages = take_messages();
    ASSERT_EQ(messages.size(), 3);
    for (const qx::logger_message& message : messages)
        EXPECT_EQ(message.eVerbosity, qx::verbosity::verbose);

    EXPECT_STREQ(messages[0].sMessage.c_str(), QXT("[V] [expected warning] first"));
    EXPECT_STREQ(messages[1].sMessage.c_str(), QXT("[V] [expected error] second"));
    EXPECT_STREQ(messages[2].sMessage.c_str(), QXT("[V] [expected critical] third"));
}

TEST_F(expected_log_tests, keeps_other_messages)
{
    {
        const qx::expected_log expected = qx::expected_log_builder(&add_failure).message(QXT("expected")).build();
        QX_LOG(qx::verbosity::warning, "expected");
        QX_LOG(qx::verbosity::warning, "other");
    }
    QX_LOG(qx::verbosity::warning, "expected");

    const std::vector<qx::logger_message> messages = take_messages();
    ASSERT_EQ(messages.size(), 2);
    EXPECT_STREQ(messages[0].sMessage.c_str(), QXT("[W] other"));
    EXPECT_STREQ(messages[1].sMessage.c_str(), QXT("[W] expected"));
}

TEST_F(expected_log_tests, supports_simultaneous_expectations)
{
    const qx::expected_log first  = qx::expected_log_builder(&add_failure).message(QXT("first")).count(2).build();
    const qx::expected_log second = qx::expected_log_builder(&add_failure).message(QXT("second")).build();
    QX_LOG(qx::verbosity::error, "first");
    QX_LOG(qx::verbosity::error, "second");
    QX_LOG(qx::verbosity::error, "first");
    EXPECT_TRUE(take_messages().empty());
}

TEST_F(expected_log_tests, stays_after_logger_reset)
{
    const qx::expected_log expected = qx::expected_log_builder(&add_failure).message(QXT("message")).build();
    qx::get_logger().reset();
    QX_LOG(qx::verbosity::error, "message");
}

TEST_F(expected_log_tests, reports_missing_and_excess_messages)
{
    EXPECT_NONFATAL_FAILURE(
        {
            scoped_disable_gtest_break disableBreak;
            const qx::expected_log expected = qx::expected_log_builder(&add_failure).message(QXT("missing")).build();
        },
        "Expected 1 matching log messages, got 0");
    EXPECT_NONFATAL_FAILURE(
        {
            scoped_disable_gtest_break disableBreak;
            const qx::expected_log     expected = qx::expected_log_builder(&add_failure).message(QXT("extra")).build();
            QX_LOG(qx::verbosity::error, "extra");
            QX_LOG(qx::verbosity::error, "extra");
        },
        "Expected 1 matching log messages, got 2");
}

TEST_F(expected_log_tests, reports_selected_expectation_details)
{
    ::testing::TestPartResultArray failures;
    {
        ::testing::ScopedFakeTestPartResultReporter reporter(
            ::testing::ScopedFakeTestPartResultReporter::INTERCEPT_ONLY_CURRENT_THREAD,
            &failures);
        {
            scoped_disable_gtest_break disableBreak;
            const qx::expected_log     expected = qx::expected_log_builder(&add_failure)
                                                      .verbosity(qx::verbosity::error)
                                                      .category(CatOtherExpectedLog)
                                                      .message(QXT("bad [a-z]+"), true)
                                                      .build();
        }
    }

    ASSERT_EQ(failures.size(), 1);
    const std::string sReport = failures.GetTestPartResult(0).message();
    EXPECT_NE(sReport.find("verbosity: error"), std::string::npos);
    EXPECT_NE(sReport.find("category: CatOtherExpectedLog"), std::string::npos);
    EXPECT_NE(sReport.find("message (regex): bad [a-z]+"), std::string::npos);
    EXPECT_EQ(sReport.find("function"), std::string::npos);
    EXPECT_EQ(sReport.find("file:"), std::string::npos);
    EXPECT_EQ(sReport.find("line:"), std::string::npos);
}

TEST_F(expected_log_tests, counts_matches_from_multiple_threads)
{
    constexpr size_t       nThreads = 4;
    constexpr size_t       nCalls   = 100;
    const qx::expected_log expected =
        qx::expected_log_builder(&add_failure).message(QXT("parallel")).count(nThreads * nCalls).build();
    std::vector<std::thread> threads;
    for (size_t i = 0; i < nThreads; ++i)
    {
        threads.emplace_back(
            []
            {
                for (size_t j = 0; j < nCalls; ++j)
                    QX_LOG(qx::verbosity::warning, "parallel");
            });
    }
    for (std::thread& thread : threads)
        thread.join();

    EXPECT_TRUE(take_messages().empty());
}

namespace
{

void log_expected_message()
{
    QX_LOG_C(CatOtherExpectedLog, qx::verbosity::warning, "message.");
}

} // namespace

TEST_F(expected_log_tests, matches_all_selected_fields)
{
    log_expected_message();
    const std::vector<qx::logger_message> sourceMessages = take_messages();
    ASSERT_EQ(sourceMessages.size(), 1);
    const qx::logger_message& source = sourceMessages.front();

    const auto CheckMismatch = [](qx::expected_log_builder builder)
    {
        {
            const qx::expected_log expected = builder.count(0).build();
            log_expected_message();
        }
        EXPECT_EQ(take_messages().size(), 1);
    };
    CheckMismatch(qx::expected_log_builder(&add_failure).verbosity(qx::verbosity::error));
    CheckMismatch(qx::expected_log_builder(&add_failure).category(CatExpectedLog));
    CheckMismatch(qx::expected_log_builder(&add_failure).message(QXT("message")));
    CheckMismatch(qx::expected_log_builder(&add_failure).function(QXT("wrong")));
    CheckMismatch(qx::expected_log_builder(&add_failure).file(QXT("wrong")));
    CheckMismatch(qx::expected_log_builder(&add_failure).line(source.nLine + 1));

    const qx::expected_log expected = qx::expected_log_builder(&add_failure)
                                          .verbosity(qx::verbosity::warning)
                                          .category(CatOtherExpectedLog)
                                          .message(QXT("message."))
                                          .function(source.svFunction)
                                          .file(source.svFile)
                                          .line(source.nLine)
                                          .build();
    log_expected_message();
    EXPECT_TRUE(take_messages().empty());
}

namespace
{

// keeps messages instead of writing them, like an asynchronous logger does
class deferred_logger : public qx::logger
{
public:
    const std::vector<qx::string>& get_messages() const;

private:
    // qx::logger
    //
    virtual void do_log(
        const qx::category&                   category,
        qx::verbosity                         eVerbosity,
        std::thread::id                       threadId,
        std::chrono::system_clock::time_point messageTime,
        qx::string_view                       svFile,
        qx::string_view                       svFunction,
        int                                   nLine,
        qx::flags<message_necessity_type>     eMessageNecessity,
        logger_string_pool::item              message) override;

private:
    std::vector<qx::string> m_Messages;
};

void deferred_logger::do_log(
    const qx::category&                   category,
    qx::verbosity                         eVerbosity,
    std::thread::id                       threadId,
    std::chrono::system_clock::time_point messageTime,
    qx::string_view                       svFile,
    qx::string_view                       svFunction,
    int                                   nLine,
    qx::flags<message_necessity_type>     eMessageNecessity,
    logger_string_pool::item              message)
{
    m_Messages.push_back(message.sValue);
}

const std::vector<qx::string>& deferred_logger::get_messages() const
{
    return m_Messages;
}

} // namespace

TEST_F(expected_log_tests, handles_messages_before_deferred_logging)
{
    deferred_logger logger;
    qx::set_logger(&logger);
    {
        const qx::expected_log expected = qx::expected_log_builder(&add_failure).message(QXT("expected")).build();
        QX_LOG(qx::verbosity::warning, "expected");
        QX_LOG(qx::verbosity::warning, "other");
    }
    qx::set_logger(nullptr);

    ASSERT_EQ(logger.get_messages().size(), 1);
    EXPECT_STREQ(logger.get_messages()[0].c_str(), QXT("other"));
}
