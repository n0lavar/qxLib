/**

    @file      logger.gtest.cpp
    @author    Khrapov
    @date      19.01.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#include <add_failure.h>
#include <common.h>

#define QX_DEBUG_BREAK() (void)0

#include <qx/asserts/asserts.h>
#include <qx/asserts/error_context.h>
#include <qx/containers/string/string.h>
#include <qx/logger/cout_logger_stream.h>
#include <qx/logger/debugger_logger_stream.h>
#include <qx/logger/expected_log.h>
#include <qx/logger/file_logger_stream_fopen.h>
#include <qx/logger/file_logger_stream_mapping.h>
#include <qx/logger/file_logger_stream_ofstream.h>
#include <qx/logger/fwrite_logger_stream.h>
#include <qx/logger/logger.h>
#include <qx/logger/memory_logger_stream.h>

#include <filesystem>
#include <mutex>
#include <regex>
#include <thread>
#include <unordered_map>
#include <vector>

#if QX_WIN
    #include <fcntl.h>
    #include <io.h>
    #define QX_DUP    _dup
    #define QX_DUP2   _dup2
    #define QX_CLOSE  _close
    #define QX_READ   _read
    #define QX_PIPE   _pipe
    #define QX_FILENO _fileno
#else
    #include <fcntl.h>
    #include <unistd.h>
    #define QX_DUP    dup
    #define QX_DUP2   dup2
    #define QX_CLOSE  close
    #define QX_READ   read
    #define QX_FILENO fileno
#endif

//V_EXCLUDE_PATH *.gtest.cpp

QX_DEFINE_CATEGORY(CatLoggerTest);
QX_DEFINE_CATEGORY(CatLoggerTestLogVerbosity);
QX_DEFINE_CATEGORY(CatLoggerTestFileWide);
QX_DEFINE_CATEGORY(CatErrorContextTest);
QX_DEFINE_CATEGORY(CatCustomMessageTest);
QX_SET_FILE_CATEGORY(CatLoggerTestFileWide);

static_assert(qx::sbo_poly_fittable_types_v<
              qx::logger::logger_sbo,
              qx::cout_logger_stream,
              qx::file_logger_stream_fopen,
              qx::file_logger_stream_mapping,
              qx::file_logger_stream_ofstream,
              qx::fwrite_logger_stream,
              qx::debugger_logger_stream,
              qx::memory_logger_stream>);

constexpr qx::string_view k_svLogsDirectory = QXT("./");
constexpr qx::string_view k_svFilePrefix    = QXT("logger_output_test");
constexpr qx::string_view k_svFileExtension = QXT(".log");

namespace
{

const qx::string& get_log_file_name()
{
    static auto s_sLogFileName = qx::string(k_svLogsDirectory) + k_svFilePrefix + k_svFileExtension;
    return s_sLogFileName;
}

std::vector<qx::logger_message> take_memory_stream_messages()
{
    qx::logger&      logger = qx::get_logger();
    std::unique_lock lock(logger.get_streams_mutex());
    return logger.get_stream<qx::memory_logger_stream>()->take_messages();
}

} // namespace

QX_CALL_BEFORE_MAIN = []()
{
    if (std::filesystem::exists(get_log_file_name().c_str()))
        std::filesystem::remove(get_log_file_name().c_str());
};

namespace traits
{

struct base_traits
{
    static constexpr bool bResetTestOnStart = true;

    static qx::string get_color_regex(bool bOptional = false)
    {
        return {};
    }
};

struct base_file : base_traits
{
    static void set_up()
    {
        EXPECT_FALSE(std::filesystem::exists(get_log_file_name().c_str()));
    }

    static qx::string get_content()
    {
        qx::get_logger().flush();
        qx::get_logger().reset();

        EXPECT_TRUE(std::filesystem::exists(get_log_file_name().c_str()));

        const std::filesystem::path path(get_log_file_name().c_str());
        std::ifstream               file(path, std::ios::binary);

        const qx::cstring sUtf8 { std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>() };
        return qx::utf8_to_string(sUtf8);
    }

    static void tear_down()
    {
        std::filesystem::remove(get_log_file_name().c_str());
    }
};

struct ostream_default_buffer : base_file
{
    static void set_up()
    {
        base_file::set_up();
        qx::get_logger().add_stream(
            qx::file_logger_stream_ofstream(
                { .eLogFilePolicy  = qx::log_file_policy::clear_then_upend,
                  .svLogsDirectory = k_svLogsDirectory,
                  .svFilePrefix    = k_svFilePrefix,
                  .svFileExtension = k_svFileExtension },
                qx::unit<size_t, qx::units::data> { 0, qx::units::data::bytes }));
    }
};

struct ostream : base_file
{
    static void set_up()
    {
        base_file::set_up();
        qx::get_logger().add_stream(
            qx::file_logger_stream_ofstream(
                { .eLogFilePolicy  = qx::log_file_policy::clear_then_upend,
                  .svLogsDirectory = k_svLogsDirectory,
                  .svFilePrefix    = k_svFilePrefix,
                  .svFileExtension = k_svFileExtension }));
    }
};

struct fopen_default_buffer : base_file
{
    static void set_up()
    {
        base_file::set_up();
        qx::get_logger().add_stream(
            qx::file_logger_stream_fopen(
                { .eLogFilePolicy  = qx::log_file_policy::clear_then_upend,
                  .svLogsDirectory = k_svLogsDirectory,
                  .svFilePrefix    = k_svFilePrefix,
                  .svFileExtension = k_svFileExtension },
                qx::unit<size_t, qx::units::data> { 0, qx::units::data::bytes }));
    }
};

struct fopen : base_file
{
    static void set_up()
    {
        base_file::set_up();
        qx::get_logger().add_stream(
            qx::file_logger_stream_fopen(
                { .eLogFilePolicy  = qx::log_file_policy::clear_then_upend,
                  .svLogsDirectory = k_svLogsDirectory,
                  .svFilePrefix    = k_svFilePrefix,
                  .svFileExtension = k_svFileExtension }));
    }
};

struct mapping_default_initial_size : base_file
{
    static void set_up()
    {
        base_file::set_up();
        qx::get_logger().add_stream(
            qx::file_logger_stream_mapping(
                { .eLogFilePolicy  = qx::log_file_policy::clear_then_upend,
                  .svLogsDirectory = k_svLogsDirectory,
                  .svFilePrefix    = k_svFilePrefix,
                  .svFileExtension = k_svFileExtension },
                qx::unit<size_t, qx::units::data> { 0, qx::units::data::bytes }));
    }
};

struct mapping : base_file
{
    static void set_up()
    {
        base_file::set_up();
        qx::get_logger().add_stream(
            qx::file_logger_stream_mapping(
                { .eLogFilePolicy  = qx::log_file_policy::clear_then_upend,
                  .svLogsDirectory = k_svLogsDirectory,
                  .svFilePrefix    = k_svFilePrefix,
                  .svFileExtension = k_svFileExtension }));
    }
};

struct base_cout : base_traits
{
    // Saved original file descriptors for stdout/stderr
    static inline int s_nOldOutDescriptor = -1;
    static inline int s_nOldErrDescriptor = -1;

    static inline int s_nReadPipe  = -1;
    static inline int s_nWritePipe = -1;

    // Redirect stdout and stderr into a single pipe
    static void set_up()
    {
        std::fflush(stdout);
        std::fflush(stderr);

        // Save original stdout/stderr descriptors
        s_nOldOutDescriptor = QX_DUP(QX_FILENO(stdout));
        ASSERT_GE(s_nOldOutDescriptor, 0);
        s_nOldErrDescriptor = QX_DUP(QX_FILENO(stderr));
        ASSERT_GE(s_nOldErrDescriptor, 0);

        int fds[2];
#if QX_WIN
        // Create binary pipe (no CR/LF or encoding conversion)
        ASSERT_EQ(QX_PIPE(fds, 1 << 16, _O_BINARY), 0);
#else
        // Create POSIX pipe
        ASSERT_EQ(::pipe(fds), 0);
#endif
        s_nReadPipe  = fds[0];
        s_nWritePipe = fds[1];

        // Redirect both stdout and stderr to the same pipe
#if QX_WIN
        ASSERT_EQ(QX_DUP2(s_nWritePipe, QX_FILENO(stdout)), 0);
        ASSERT_EQ(QX_DUP2(s_nWritePipe, QX_FILENO(stderr)), 0);
#else
        ASSERT_NE(QX_DUP2(s_nWritePipe, STDOUT_FILENO), -1);
        ASSERT_NE(QX_DUP2(s_nWritePipe, STDERR_FILENO), -1);
#endif
    }

    // Restore stdout/stderr and return captured output
    static qx::string get_content()
    {
        // Restore original stdout/stderr
        QX_DUP2(s_nOldOutDescriptor, QX_FILENO(stdout));
        QX_DUP2(s_nOldErrDescriptor, QX_FILENO(stderr));
        QX_CLOSE(s_nOldOutDescriptor);
        s_nOldOutDescriptor = -1;
        QX_CLOSE(s_nOldErrDescriptor);
        s_nOldErrDescriptor = -1;

        // Close write end so read end receives EOF
        QX_CLOSE(s_nWritePipe);
        s_nWritePipe = -1;

        // Read all captured UTF-8 bytes
        qx::cstring            sUtf8;
        std::array<char, 1024> buffer;
        while (true)
        {
            const int n =
                static_cast<int>(QX_READ(s_nReadPipe, buffer.data(), static_cast<unsigned int>(buffer.size())));
            if (n <= 0)
                break;

            sUtf8.append(buffer.data(), buffer.data() + n);
        }

        QX_CLOSE(s_nReadPipe);
        s_nReadPipe = -1;

        return qx::utf8_to_string(sUtf8);
    }

    static void tear_down()
    {
    }
};

struct cout : base_cout
{
    static void set_up()
    {
        base_cout::set_up();
        qx::get_logger().add_stream(qx::cout_logger_stream(qx::cout_logger_stream::config { {}, false, false }));
    }
};

struct fwrite : base_cout
{
    static void set_up()
    {
        base_cout::set_up();
        qx::get_logger().add_stream(qx::fwrite_logger_stream(qx::fwrite_logger_stream::config()));
    }
};

struct cout_colors : base_cout
{
    static qx::string get_color_regex(bool bOptional = false)
    {
        return qx::string(QXT("(\x1B(?:[@-Z\\-_]|\\[[0-?]*[ -\\/]*[@-~]))")) + (bOptional ? QXT("?") : QXT(""));
    }

    static void set_up()
    {
        base_cout::set_up();
        qx::get_logger().add_stream(
            qx::cout_logger_stream(qx::cout_logger_stream::config { { .bUseColors = true }, false, false }));
    }
};

struct fwrite_colors : base_cout
{
    static qx::string get_color_regex(bool bOptional = false)
    {
        return qx::string(QXT("(\x1B(?:[@-Z\\-_]|\\[[0-?]*[ -\\/]*[@-~]))")) + (bOptional ? QXT("?") : QXT(""));
    }

    static void set_up()
    {
        base_cout::set_up();
        qx::get_logger().add_stream(qx::fwrite_logger_stream(qx::fwrite_logger_stream::config({ .bUseColors = true })));
    }
};

struct memory : base_traits
{
    static void set_up()
    {
        qx::get_logger().add_stream(qx::memory_logger_stream());
    }

    static qx::string get_content()
    {
        qx::string sContent;
        for (const qx::logger_message& message : take_memory_stream_messages())
            sContent += message.sMessage;

        return sContent;
    }

    static void tear_down()
    {
    }
};

struct default_constructed : base_cout
{
    static constexpr bool bResetTestOnStart = false;

    static void set_up()
    {
        base_cout::set_up();
        // default constructed logger should have fwrite_logger_stream inside and be ready to be used
    }
};

} // namespace traits

using implementations_type = ::testing::Types<
    traits::default_constructed,
    traits::ostream_default_buffer,
    traits::ostream,
    traits::fopen_default_buffer,
    traits::fopen,
    traits::mapping_default_initial_size,
    traits::mapping,
    traits::cout,
    traits::fwrite,
    traits::cout_colors,
    traits::fwrite_colors,
    traits::memory>;

template<class traits_t>
class logger_output_test : public ::testing::Test
{
protected:
    virtual void SetUp() override;

    virtual void TearDown() override;

protected:
    static void check_line(
        qx::string_view     svLine,
        qx::verbosity       eVerbosity,
        const qx::category& category,
        qx::string_view     svMessage,
        bool                bOptionalColor = false);

protected:
    std::function<void(std::span<const qx::string_view> lines)> m_CheckContent;
};

template<class traits_t>
inline void logger_output_test<traits_t>::SetUp()
{
    if constexpr (traits_t::bResetTestOnStart)
        qx::get_logger().reset();

    qx::get_logger().register_category(CatLoggerTestFileWide, { .eRuntimeVerbosity = qx::verbosity::detailed });
    traits_t::set_up();
}

template<class traits_t>
inline void logger_output_test<traits_t>::TearDown()
{
    qx::get_logger().flush();

    const qx::string             sContent = traits_t::get_content();
    std::vector<qx::string_view> lines    = sContent.split(QXT('\n'));
    for (qx::string_view& svLine : lines)
        if (svLine.ends_with(QXT('\r')))
            svLine.remove_suffix(1);

    m_CheckContent(lines);

    traits_t::tear_down();
}

template<class traits_t>
inline void logger_output_test<traits_t>::check_line(
    qx::string_view     svLine,
    qx::verbosity       eVerbosity,
    const qx::category& category,
    qx::string_view     svMessage,
    bool                bOptionalColor)
{
    qx::string sPattern = traits_t::get_color_regex(bOptionalColor); // line color

    // verbosity
    switch (eVerbosity)
    {
    case qx::verbosity::detailed:
        sPattern += QXT("\\[D\\]");
        break;

    case qx::verbosity::verbose:
        sPattern += QXT("\\[V\\]");
        break;

    case qx::verbosity::log:
        sPattern += QXT("   ");
        break;

    case qx::verbosity::important:
        sPattern += QXT("\\[I\\]");
        break;

    case qx::verbosity::warning:
        sPattern += QXT("\\[W\\]");
        break;

    case qx::verbosity::error:
        sPattern += QXT("\\[E\\]");
        break;

    case qx::verbosity::critical:
        sPattern += QXT("\\[C\\]");
        break;

    case qx::verbosity::none:
        sPattern += QXT("   ");
        break;
    }

    // date + time
    sPattern += QXT("\\[\\d{2}.\\d{2}.\\d{4}_\\d{2}:\\d{2}:\\d{2}\\]");

    // category
    if (category != CatDefault)
    {
        sPattern += QXT("\\[");
        sPattern += traits_t::get_color_regex(bOptionalColor); // reset
        sPattern += traits_t::get_color_regex(bOptionalColor); // category color
        sPattern += category.get_name();
        sPattern += traits_t::get_color_regex(bOptionalColor); // reset
        sPattern += traits_t::get_color_regex(bOptionalColor); // line color
        sPattern += QXT("\\]");
    }

    // message
    sPattern += QXT(" ");
    sPattern += svMessage;
    sPattern += traits_t::get_color_regex(true); // reset (can be absent in multiline log messages)

    std::match_results<qx::string::const_pointer> match;
    auto                                          regex = std::basic_regex(sPattern.data());
    EXPECT_TRUE(std::regex_search(std::basic_string(svLine).c_str(), match, regex))
        << "regex: " << qx::to_cstring(sPattern).c_str() << std::endl
        << "line:  " << qx::to_cstring(svLine).c_str() << std::endl;
}

TYPED_TEST_SUITE(logger_output_test, implementations_type);

TYPED_TEST(logger_output_test, categories)
{
    // file category
    QX_LOG(qx::verbosity::log, "Categories check 1");

    // manual category
    QX_LOG_C(CatLoggerTest, qx::verbosity::log, "Categories check 2");

    // manual default category ([CatDefault] must not appear)
    QX_LOG_C(CatDefault, qx::verbosity::log, "Categories check 3");

    this->m_CheckContent = [](std::span<const qx::string_view> lines)
    {
        auto it = lines.begin();

        TestFixture::check_line(*it++, qx::verbosity::log, CatLoggerTestFileWide, QXT("Categories check 1"));
        TestFixture::check_line(*it++, qx::verbosity::log, CatLoggerTest, QXT("Categories check 2"));
        TestFixture::check_line(*it++, qx::verbosity::log, CatDefault, QXT("Categories check 3"));

        EXPECT_EQ(it, lines.end());
    };
}

TYPED_TEST(logger_output_test, verbosity)
{
    qx::get_logger().register_category(CatLoggerTestLogVerbosity, { .eRuntimeVerbosity = qx::verbosity::log });

    QX_LOG(qx::verbosity::detailed, "Verbosity check 1");
    QX_LOG(qx::verbosity::verbose, "Verbosity check 2");
    QX_LOG(qx::verbosity::log, "Verbosity check 3");
    QX_LOG(qx::verbosity::important, "Verbosity check 4");
    QX_LOG(qx::verbosity::warning, "Verbosity check 5");
    QX_LOG(qx::verbosity::error, "Verbosity check 6");
    QX_LOG(qx::verbosity::critical, "Verbosity check 7");

    QX_LOG_C(CatLoggerTestLogVerbosity, qx::verbosity::detailed, "Verbosity check 8");
    QX_LOG_C(CatLoggerTestLogVerbosity, qx::verbosity::verbose, "Verbosity check 9");
    QX_LOG_C(CatLoggerTestLogVerbosity, qx::verbosity::log, "Verbosity check 10");
    QX_LOG_C(CatLoggerTestLogVerbosity, qx::verbosity::important, "Verbosity check 11");
    QX_LOG_C(CatLoggerTestLogVerbosity, qx::verbosity::warning, "Verbosity check 12");
    QX_LOG_C(CatLoggerTestLogVerbosity, qx::verbosity::error, "Verbosity check 13");
    QX_LOG_C(CatLoggerTestLogVerbosity, qx::verbosity::critical, "Verbosity check 14");

    this->m_CheckContent = [](std::span<const qx::string_view> lines)
    {
        auto it = lines.begin();

        TestFixture::check_line(*it++, qx::verbosity::detailed, CatLoggerTestFileWide, QXT("Verbosity check 1"));
        TestFixture::check_line(*it++, qx::verbosity::verbose, CatLoggerTestFileWide, QXT("Verbosity check 2"));
        TestFixture::check_line(*it++, qx::verbosity::log, CatLoggerTestFileWide, QXT("Verbosity check 3"));
        TestFixture::check_line(*it++, qx::verbosity::important, CatLoggerTestFileWide, QXT("Verbosity check 4"));
        TestFixture::check_line(*it++, qx::verbosity::warning, CatLoggerTestFileWide, QXT("Verbosity check 5"));
        TestFixture::check_line(*it++, qx::verbosity::error, CatLoggerTestFileWide, QXT("Verbosity check 6"));
        TestFixture::check_line(*it++, qx::verbosity::critical, CatLoggerTestFileWide, QXT("Verbosity check 7"));

        TestFixture::check_line(*it++, qx::verbosity::log, CatLoggerTestLogVerbosity, QXT("Verbosity check 10"));
        TestFixture::check_line(*it++, qx::verbosity::important, CatLoggerTestLogVerbosity, QXT("Verbosity check 11"));
        TestFixture::check_line(*it++, qx::verbosity::warning, CatLoggerTestLogVerbosity, QXT("Verbosity check 12"));
        TestFixture::check_line(*it++, qx::verbosity::error, CatLoggerTestLogVerbosity, QXT("Verbosity check 13"));
        TestFixture::check_line(*it++, qx::verbosity::critical, CatLoggerTestLogVerbosity, QXT("Verbosity check 14"));

        EXPECT_EQ(it, lines.end());
    };
}

TYPED_TEST(logger_output_test, formatting)
{
    QX_LOG(qx::verbosity::log, "Hello {}", QXT("world"));
    QX_LOG(qx::verbosity::log, "The {} is {}", QXT("answer"), 42);

    this->m_CheckContent = [](std::span<const qx::string_view> lines)
    {
        auto it = lines.begin();

        TestFixture::check_line(*it++, qx::verbosity::log, CatLoggerTestFileWide, QXT("Hello world"));
        TestFixture::check_line(*it++, qx::verbosity::log, CatLoggerTestFileWide, QXT("The answer is 42"));

        EXPECT_EQ(it, lines.end());
    };
}

TYPED_TEST(logger_output_test, error_context)
{
    qx::logger& logger = qx::get_logger();
    logger.register_category(CatErrorContextTest, { .eRuntimeVerbosity = qx::verbosity::log });

    qx::error_context _(qx::verbosity::detailed);

    QX_LOG_C(CatErrorContextTest, qx::verbosity::detailed, "Check 1");
    QX_LOG_C(CatErrorContextTest, qx::verbosity::verbose, "Check 2");
    QX_LOG_C(CatErrorContextTest, qx::verbosity::log, "Check 3");
    QX_LOG_C(CatErrorContextTest, qx::verbosity::important, "Check 4");
    QX_LOG_C(CatErrorContextTest, qx::verbosity::warning, "Check 5");
    QX_LOG_C(CatErrorContextTest, qx::verbosity::error, "Check 6");
    QX_LOG_C(CatErrorContextTest, qx::verbosity::critical, "Check 7");

    QX_EXPECT_C(false, CatErrorContextTest);

    this->m_CheckContent = [](std::span<const qx::string_view> lines)
    {
        auto it = lines.begin();

        TestFixture::check_line(*it++, qx::verbosity::log, CatErrorContextTest, QXT("Check 3"));
        TestFixture::check_line(*it++, qx::verbosity::important, CatErrorContextTest, QXT("Check 4"));
        TestFixture::check_line(*it++, qx::verbosity::warning, CatErrorContextTest, QXT("Check 5"));
        TestFixture::check_line(*it++, qx::verbosity::error, CatErrorContextTest, QXT("Check 6"));
        TestFixture::check_line(*it++, qx::verbosity::critical, CatErrorContextTest, QXT("Check 7"));
        TestFixture::check_line(*it++, qx::verbosity::error, CatErrorContextTest, QXT("\\[false\\] "));
        TestFixture::check_line(*it++, qx::verbosity::log, CatDefault, QXT(""));
        EXPECT_EQ(*it++, QXT("Error context start"));
        TestFixture::check_line(*it++, qx::verbosity::detailed, CatErrorContextTest, QXT("Check 1"), true);
        TestFixture::check_line(*it++, qx::verbosity::verbose, CatErrorContextTest, QXT("Check 2"), true);
        TestFixture::check_line(*it++, qx::verbosity::log, CatErrorContextTest, QXT("Check 3"), true);
        TestFixture::check_line(*it++, qx::verbosity::important, CatErrorContextTest, QXT("Check 4"), true);
        TestFixture::check_line(*it++, qx::verbosity::warning, CatErrorContextTest, QXT("Check 5"), true);
        TestFixture::check_line(*it++, qx::verbosity::error, CatErrorContextTest, QXT("Check 6"), true);
        TestFixture::check_line(*it++, qx::verbosity::critical, CatErrorContextTest, QXT("Check 7"), true);
        TestFixture::check_line(*it++, qx::verbosity::error, CatErrorContextTest, QXT("\\[false\\] "), true);
        EXPECT_TRUE((it++)->starts_with(QXT("Error context end"))); // could have a color mark at the end

        EXPECT_EQ(it, lines.end());
    };
}

TEST(logger_test, streams)
{
    qx::logger& logger = qx::get_logger();
    logger.reset();

    qx::cout_logger_stream* pStream = logger.get_stream<qx::cout_logger_stream>();
    EXPECT_FALSE(pStream);

    logger.add_stream(qx::cout_logger_stream());
    pStream = logger.get_stream<qx::cout_logger_stream>();
    EXPECT_TRUE(pStream);

    logger.add_stream(qx::cout_logger_stream());
    pStream = logger.get_stream<qx::cout_logger_stream>();
    EXPECT_TRUE(pStream);
    auto streams = logger.get_streams<qx::cout_logger_stream>();
    EXPECT_EQ(std::distance(streams.begin(), streams.end()), 2);

    logger.remove_streams<qx::fwrite_logger_stream>();
    pStream = logger.get_stream<qx::cout_logger_stream>();
    EXPECT_TRUE(pStream);
    streams = logger.get_streams<qx::cout_logger_stream>();
    EXPECT_EQ(std::distance(streams.begin(), streams.end()), 2);

    logger.remove_streams<qx::cout_logger_stream>();
    pStream = logger.get_stream<qx::cout_logger_stream>();
    EXPECT_FALSE(pStream);
    streams = logger.get_streams<qx::cout_logger_stream>();
    EXPECT_EQ(std::distance(streams.begin(), streams.end()), 0);
}

namespace
{

void test_rotation(qx::log_file_policy eLogFilePolicy)
{
    auto reset_logger = [eLogFilePolicy]()
    {
        qx::logger& logger = qx::get_logger();
        logger.reset();
        logger.set_default_pattern(QXT("{message}"));
        logger.add_stream(
            qx::file_logger_stream_mapping(
                { .eLogFilePolicy  = eLogFilePolicy,
                  .nMaxLogFiles    = 3,
                  .svLogsDirectory = k_svLogsDirectory,
                  .svFilePrefix    = k_svFilePrefix,
                  .svFileExtension = k_svFileExtension }));
    };

    auto check_log_files = [eLogFilePolicy](std::span<const qx::string_view> messages)
    {
        qx::logger& logger = qx::get_logger();
        logger.reset();

        std::vector<std::filesystem::directory_entry> logFiles;
        for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(k_svLogsDirectory)
                                                                 | std::views::filter(
                                                                     [](const std::filesystem::directory_entry& entry)
                                                                     {
                                                                         return entry.path().extension()
                                                                                == k_svFileExtension;
                                                                     }))
        {
            const std::basic_string<qx::char_type> sFilename = entry.path().filename().generic_string<qx::char_type>();
            if (sFilename.starts_with(k_svFilePrefix))
                logFiles.push_back(entry);
        }

        std::ranges::sort(
            logFiles,
            [](const std::filesystem::directory_entry& left, const std::filesystem::directory_entry& right)
            {
                return std::filesystem::last_write_time(left) < std::filesystem::last_write_time(right);
            });

        std::vector<qx::string> contents;
        for (size_t i = 0; i < logFiles.size(); ++i)
        {
            std::basic_ifstream<qx::char_type> file(logFiles[i].path());
            ASSERT_TRUE(file.is_open());

            if (i == logFiles.size() - 1 && eLogFilePolicy == qx::log_file_policy::time_name_keep_current)
            {
                qx::string sFileName = logFiles[i].path().filename().string<qx::char_type>();
                EXPECT_EQ(sFileName, qx::string(k_svFilePrefix) + k_svFileExtension);
            }

            std::istreambuf_iterator<qx::char_type> itBegin = file;
            contents.emplace_back(1, *itBegin);
        }

        EXPECT_TRUE(
            std::ranges::equal(
                messages,
                contents,
                [](const qx::string_view& left, const qx::string& right)
                {
                    return left == right;
                }));
    };

    for (const auto& entry : std::filesystem::directory_iterator(k_svLogsDirectory))
        if (entry.path().extension() == k_svFileExtension)
            std::filesystem::remove(entry.path());

    reset_logger();
    QX_LOG(qx::verbosity::log, "0");
    check_log_files({ { { QXT("0") } } });
    std::this_thread::sleep_for(std::chrono::seconds(1));

    reset_logger();
    QX_LOG(qx::verbosity::log, "1");
    check_log_files({ { { QXT("0") }, { QXT("1") } } });
    std::this_thread::sleep_for(std::chrono::seconds(1));

    reset_logger();
    QX_LOG(qx::verbosity::log, "2");
    check_log_files({ { { QXT("0") }, { QXT("1") }, { QXT("2") } } });
    std::this_thread::sleep_for(std::chrono::seconds(1));

    reset_logger();
    QX_LOG(qx::verbosity::log, "3");
    check_log_files({ { { QXT("1") }, { QXT("2") }, { QXT("3") } } });
    std::this_thread::sleep_for(std::chrono::seconds(1));

    reset_logger();
    QX_LOG(qx::verbosity::log, "4");
    check_log_files({ { { QXT("2") }, { QXT("3") }, { QXT("4") } } });
}

} // namespace

TEST(logger_test, rotation_time_name)
{
    test_rotation(qx::log_file_policy::time_name);
}

TEST(logger_test, rotation_time_name_keep_current)
{
    test_rotation(qx::log_file_policy::time_name_keep_current);
}

class stub_stream : public qx::base_logger_stream
{
    QX_RTTI_CLASS(stub_stream, qx::base_logger_stream);

public:
    stub_stream(const qx::base_logger_stream::config& streamConfig) noexcept
        : super_class_type(streamConfig)
        , m_pMessages(std::make_shared<std::vector<qx::string>>())
    {
    }

    std::shared_ptr<std::vector<qx::string>> get_messages() const noexcept;

    virtual void do_log(
        const qx::category&                   category,
        qx::verbosity                         eVerbosity,
        std::thread::id                       threadId,
        std::chrono::system_clock::time_point messageTime,
        qx::string_view                       svFile,
        qx::string_view                       svFunction,
        int                                   nLine,
        qx::string_view                       svMessage) noexcept override;

    virtual void do_flush() noexcept override
    {
    }

private:
    std::shared_ptr<std::vector<qx::string>> m_pMessages;
};

inline std::shared_ptr<std::vector<qx::string>> stub_stream::get_messages() const noexcept
{
    return m_pMessages;
}

inline void stub_stream::do_log(
    const qx::category&                   category,
    qx::verbosity                         eVerbosity,
    std::thread::id                       threadId,
    std::chrono::system_clock::time_point messageTime,
    qx::string_view                       svFile,
    qx::string_view                       svFunction,
    int                                   nLine,
    qx::string_view                       svMessage) noexcept
{
    m_pMessages->emplace_back(svMessage);
}

TEST(logger_test, stream_patterns)
{
    qx::get_logger().reset();
    qx::compile_pattern_result default_pattern_compile_result =
        qx::get_logger().set_default_pattern(QXT("{verbosity:l}{category:l} {message}"));
    EXPECT_EQ(default_pattern_compile_result, qx::compile_pattern_result::ok);

    stub_stream                              stub_stream_default(qx::base_logger_stream::config {});
    std::shared_ptr<std::vector<qx::string>> messages_default = stub_stream_default.get_messages();
    qx::get_logger().add_stream(std::move(stub_stream_default));

    stub_stream                              stub_stream_custom(qx::base_logger_stream::config {});
    std::shared_ptr<std::vector<qx::string>> messages_custom = stub_stream_custom.get_messages();
    qx::compile_pattern_result custom_pattern_compile_result = stub_stream_custom.set_pattern(QXT("{message}"));
    EXPECT_EQ(custom_pattern_compile_result, qx::compile_pattern_result::ok);
    qx::get_logger().add_stream(std::move(stub_stream_custom));

    QX_LOG(qx::verbosity::log, "message 1");
    QX_LOG(qx::verbosity::important, "message 2");
    QX_LOG(qx::verbosity::error, "message 3");

    EXPECT_EQ(messages_default->size(), 3);
    EXPECT_STREQ((*messages_default)[0].c_str(), QXT("   [CatLoggerTestFileWide] message 1"));
    EXPECT_STREQ((*messages_default)[1].c_str(), QXT("[I][CatLoggerTestFileWide] message 2"));
    EXPECT_STREQ((*messages_default)[2].c_str(), QXT("[E][CatLoggerTestFileWide] message 3"));

    EXPECT_EQ(messages_custom->size(), 3);
    EXPECT_STREQ((*messages_custom)[0].c_str(), QXT("message 1"));
    EXPECT_STREQ((*messages_custom)[1].c_str(), QXT("message 2"));
    EXPECT_STREQ((*messages_custom)[2].c_str(), QXT("message 3"));
}

TEST(logger_test, custom_category_message)
{
    qx::get_logger().reset();

    stub_stream                              stub_stream(qx::base_logger_stream::config {});
    std::shared_ptr<std::vector<qx::string>> messages = stub_stream.get_messages();
    stub_stream.set_pattern(QXT("{message}"));
    qx::get_logger().add_stream(std::move(stub_stream));

    int some_counter = 0;
    qx::get_logger().register_category(
        CatCustomMessageTest,
        qx::logger::category_data {
            .FormatUserMessage = [&some_counter](
                                     qx::logger::logger_string_pool::item message,
                                     qx::logger::logger_string_pool& stringPool) -> qx::logger::logger_string_pool::item
            {
                qx::logger::logger_string_pool::item new_message = stringPool.acquire();
                new_message.sValue.format(QXT("[{}] {}"), some_counter, message.sValue);
                stringPool.release(std::move(message));
                return new_message;
            } });

    QX_LOG_C(CatCustomMessageTest, qx::verbosity::log, "message 1");
    ++some_counter;
    QX_LOG_C(CatCustomMessageTest, qx::verbosity::log, "message 2");
    ++some_counter;
    QX_LOG_C(CatCustomMessageTest, qx::verbosity::log, "message 3");

    EXPECT_EQ(messages->size(), 3);
    EXPECT_STREQ((*messages)[0].c_str(), QXT("[0] message 1"));
    EXPECT_STREQ((*messages)[1].c_str(), QXT("[1] message 2"));
    EXPECT_STREQ((*messages)[2].c_str(), QXT("[2] message 3"));
}

TEST(logger_test, owns_registered_category_names)
{
    auto& logger = qx::get_logger();
    logger.reset();

    stub_stream stream(qx::base_logger_stream::config {});
    const auto  pMessages = stream.get_messages();
    stream.set_pattern(QXT("{message}"));
    logger.add_stream(std::move(stream));

    {
        qx::string sCategoryName(CatCustomMessageTest.get_name());
        logger.register_category(sCategoryName, { .eRuntimeVerbosity = qx::verbosity::detailed });

        // Mutate the source while it is still alive, so a borrowed key fails deterministically.
        sCategoryName[0] = QXT('X');
        ASSERT_NE(
            logger.get_message_necessity_type(
                CatCustomMessageTest,
                qx::verbosity::detailed,
                std::this_thread::get_id(),
                std::chrono::system_clock::now(),
                {},
                {},
                0),
            qx::logger::message_necessity_type::not_required);
    }

    // Lookup and formatting must still work after the source string has been destroyed.
    logger.set_category_formatter(
        CatCustomMessageTest,
        [](qx::logger::logger_string_pool::item message,
           qx::logger::logger_string_pool&      stringPool) -> qx::logger::logger_string_pool::item
        {
            auto newMessage = stringPool.acquire();
            newMessage.sValue.format(QXT("owned: {}"), message.sValue);
            stringPool.release(std::move(message));
            return newMessage;
        });

    QX_LOG_C(CatCustomMessageTest, qx::verbosity::log, "message");

    ASSERT_EQ(pMessages->size(), 1);
    EXPECT_STREQ((*pMessages)[0].c_str(), QXT("owned: message"));
}

TEST(logger_test, error_context_captures_only_messages_of_its_thread)
{
    qx::logger& logger = qx::get_logger();
    logger.reset();
    logger.set_default_pattern(QXT("{verbosity:l} {message}\n"));
    logger.add_stream(qx::memory_logger_stream());
    logger.register_category(CatErrorContextTest, { .eRuntimeVerbosity = qx::verbosity::log });

    {
        qx::error_context outerContext(qx::verbosity::verbose, QXT("outer start"), QXT("outer end"));
        qx::error_context innerContext(qx::verbosity::verbose, QXT("inner start"), QXT("inner end"));

        const qx::expected_log expected = qx::expected_log_builder(&add_failure).message(QXT("expected")).build();

        QX_LOG_C(CatErrorContextTest, qx::verbosity::detailed, "too detailed");
        QX_LOG_C(CatErrorContextTest, qx::verbosity::verbose, "captured");
        QX_LOG_C(CatErrorContextTest, qx::verbosity::warning, "expected");
        std::thread(
            []
            {
                QX_LOG_C(CatErrorContextTest, qx::verbosity::verbose, "other thread");
            })
            .join();

        QX_EXPECT_C(false, CatErrorContextTest);
    }

    const std::vector<qx::logger_message> messages = take_memory_stream_messages();
    logger.reset();

    ASSERT_EQ(messages.size(), 3);
    EXPECT_STREQ(messages[0].sMessage.c_str(), QXT("[E] [false] \n"));
    EXPECT_STREQ(
        messages[1].sMessage.c_str(),
        QXT("    \nouter start\n[V] captured\n[W] expected\n[E] [false] \nouter end\n"));
    EXPECT_STREQ(
        messages[2].sMessage.c_str(),
        QXT("    \ninner start\n[V] captured\n[W] expected\n[E] [false] \ninner end\n"));
}

TEST(logger_test, error_context_captures_lowered_messages)
{
    qx::logger& logger = qx::get_logger();
    logger.reset();
    logger.set_default_pattern(QXT("{verbosity:l} {message}\n"));
    logger.add_stream(qx::memory_logger_stream());

    {
        const qx::expected_log expected = qx::expected_log_builder(&add_failure).message(QXT("expected")).build();
        qx::error_context      context(qx::verbosity::detailed, QXT("start"), QXT("end"));

        QX_LOG_C(CatErrorContextTest, qx::verbosity::warning, "expected");
        QX_EXPECT_C(false, CatErrorContextTest);
    }

    const std::vector<qx::logger_message> messages = take_memory_stream_messages();
    logger.reset();

    ASSERT_EQ(messages.size(), 2);
    EXPECT_STREQ(messages[0].sMessage.c_str(), QXT("[E] [false] \n"));
    EXPECT_STREQ(
        messages[1].sMessage.c_str(),
        QXT("    \nstart\n[D] [expected warning] expected\n[E] [false] \nend\n"));
}

TEST(logger_test, terminal_colors)
{
    // just output all the colors so we can visually see that it works
    // (and improve tests coverage)
    qx::terminal_color::test_colors();
}
