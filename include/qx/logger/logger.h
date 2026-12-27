/**

    @file      logger.h
    @author    Khrapov
    @date      17.06.2019
    @copyright © Nick Khrapov, 2021. All right reserved.

**/
#pragma once

#include <qx/containers/flags.h>
#include <qx/logger/fwrite_logger_stream.h>
#include <qx/logger/logger_interceptor.h>
#include <qx/macros/config.h>
#include <qx/macros/details/macro_user_message.h>
#include <qx/memory/sbo_poly.h>
#include <qx/patterns/singleton.h>

#include <ranges>
#include <shared_mutex>

/**
    @page logger_readme logger
    @include README.md
*/

/**
    @brief Log with category
    @param category   - category to be used to manage output
    @param eVerbosity - message verbosity
    @param ...        - user message and its format args. the format string should be without QXT
**/
#define QX_LOG_C(category, eVerbosity, ...) QX_DETAILS_LOG_C(constexpr, category, eVerbosity __VA_OPT__(, ) __VA_ARGS__)

/**
    @brief Log message
    @param eVerbosity - message verbosity
    @param ...        - user message and its format args. the format string should be without QXT
**/
#define QX_LOG(eVerbosity, ...) QX_LOG_C(QX_GET_FILE_CATEGORY(), eVerbosity __VA_OPT__(, ) __VA_ARGS__)

/**
    @brief Log with category and with non compile time category check
    @param category   - category to be used to manage output
    @param eVerbosity - message verbosity
    @param ...        - user message and its format args. the format string should be without QXT
**/
#define QX_LOG_REF(category, eVerbosity, ...) QX_DETAILS_LOG_C(, category, eVerbosity __VA_OPT__(, ) __VA_ARGS__)

namespace qx
{

/**

    @class   logger
    @brief   Logger class
    @author  Khrapov
    @date    10.01.2020

**/
class logger
{
public:
    using logger_sbo = sbo_poly<
        base_logger_stream,
#if QX_CLANG || QX_APPLE_CLANG || QX_GNU
        1024
#else
        512
#endif
        >;

    using logger_string_pool = string_pool<>;

    struct category_data
    {
        verbosity eRuntimeVerbosity = verbosity::detailed;

        // You can:
        // 1. Modify `message` inplace and return this object, in this case you can ignore `stringPool`
        // 2. Aquire a new string pool item, format its string and return this object.
        //    In this case you must release the `message` object using `stringPool`.
        // This helps to avoid additional allocations.
        //
        // When using this feature, keep in mind, that this function can be invoked from different threads.
        //
        // Also, try to keep the capture list as short as possible - ideally no more than two pointers.
        // This improves cache locality.
        using format_user_message_func =
            std::function<logger_string_pool::item(logger_string_pool::item message, logger_string_pool& stringPool)>;
        format_user_message_func FormatUserMessage;
    };
    struct category_name_hash : std::hash<string_view>
    {
        using is_transparent = void;
    };

    using category_data_map = std::unordered_map<string, category_data, category_name_hash, std::equal_to<>>;

    enum class message_necessity_type
    {
        not_required         = 0,
        default_verbosity    = 1 << 0,
        category_verbosity   = 1 << 1,
        interceptor_requires = 1 << 2
    };

public:
    logger() noexcept;
    virtual ~logger() noexcept;

    /**
        @brief  Add an output stream to the logger
        @tparam stream_t - stream type, derived from base_logger_stream
        @param  stream   - stream object
    **/
    template<sbo_poly_assignable_c<base_logger_stream> stream_t>
    void add_stream(stream_t stream) noexcept;

    /**
        @brief   Get the first occurrence of a stream of the given type
        @warning This must be protected with get_streams_mutex() shared lock
        @tparam  stream_t - stream type to search for
        @return           - stream pointer or nullptr if no stream found
    **/
    template<sbo_poly_assignable_c<base_logger_stream> stream_t>
    stream_t* get_stream() noexcept;

    /**
        @brief   Get all the streams of the given type
        @warning This must be protected with get_streams_mutex() shared lock
        @tparam  stream_t - stream type to search for
        @return           - streams view
    **/
    template<sbo_poly_assignable_c<base_logger_stream> stream_t>
    auto get_streams() noexcept;

    /**
        @brief  Get streams mutex
        @return  - streams mutex
    **/
    std::shared_mutex& get_streams_mutex() noexcept;

    /**
        @brief  Remove all the streams of the given type
        @tparam stream_t - stream type to search for
        @return          - number of streams removed
    **/
    template<sbo_poly_assignable_c<base_logger_stream> stream_t>
    size_t remove_streams() noexcept;

    /**
        @brief Add custom rules for category
        @param category - category to register
        @param data     - category data
    **/
    void register_category(const category& category, category_data data) noexcept;

    /**
        @brief Add custom rules for category
        @param sCategoryName - category name owned by the logger (category existence is not checked)
        @param data          - category data
    **/
    void register_category(string sCategoryName, category_data data) noexcept;

    /**
        @brief Set category formatter
        @param category          - category to set formatter for
        @param FormatUserMessage - category formatter
    **/
    void set_category_formatter(
        const category&                         category,
        category_data::format_user_message_func FormatUserMessage) noexcept;

    /**
        @brief Set category formatter
        @param svCategoryName    - category to set formatter for
        @param FormatUserMessage - category formatter
    **/
    void set_category_formatter(
        string_view                             svCategoryName,
        category_data::format_user_message_func FormatUserMessage) noexcept;

    /**
        @brief   Compile and set the default pattern for log messages.
        @warning Not thread safe on purpose due to optimization reasons.
                 Make sure you set it only once before any log line.
        @param   sPattern - formatting pattern, see qx::logger_specifiers
        @return           - compilation result. If != ok the pattern is unchanged.
    **/
    compile_pattern_result set_default_pattern(string sPattern) noexcept;

    /**
        @brief  Get the compiled default pattern for log messages
        @return  - pattern for append_log_specifiers(), valid until the next set_default_pattern() or reset()
    **/
    string_view get_default_pattern() const noexcept;

    /**
        @brief   Add an interceptor of messages.
        @details Interceptors are called in the order they were added. A changed message is filtered again by its new
                 category and verbosity.
        @param   pInterceptor - interceptor, must be removed before its destruction
    **/
    void add_interceptor(logger_interceptor* pInterceptor);

    /**
        @brief  Remove an interceptor, waiting for its calls already in progress.
        @param  pInterceptor - interceptor to remove
    **/
    void remove_interceptor(logger_interceptor* pInterceptor);

    /**
        @brief   Pass a message through the interceptors and log it with do_log(). For macro usage.
        @warning All input args must be ready for async work (i.e. be stable)
        @param   category          - code category
        @param   eVerbosity        - message verbosity
        @param   threadId          - thread where the log is called
        @param   messageTime       - message creation time
        @param   svFile            - file name string
        @param   svFunction        - function name string
        @param   nLine             - code line number
        @param   eMessageNecessity - result of get_message_necessity_type for this message
        @param   message           - user message string
    **/
    void log_macro(
        const category&                       category,
        verbosity                             eVerbosity,
        std::thread::id                       threadId,
        std::chrono::system_clock::time_point messageTime,
        string_view                           svFile,
        string_view                           svFunction,
        int                                   nLine,
        flags<message_necessity_type>         eMessageNecessity,
        logger_string_pool::item              message);

    /**
        @brief Flush all streams
    **/
    virtual void flush();

    /**
        @brief   Reset logger and clear all streams
        @details Interceptors are kept: the logger does not own them.
    **/
    virtual void reset() noexcept;

    /**
        @brief   Check if this message will go somewhere
        @details Typically you don't want to use it.
                 It may be useful with async logging to avoid unnecessary formatting and queueing.
        @param   category    - code category
        @param   eVerbosity  - message verbosity
        @param   threadId    - thread where the log is called
        @param   messageTime - message creation time
        @param   svFile      - file name string
        @param   svFunction  - function name string
        @param   nLine       - code line number
        @return              - get message necessity type
    **/
    flags<message_necessity_type> get_message_necessity_type(
        const category&                       category,
        verbosity                             eVerbosity,
        std::thread::id                       threadId,
        std::chrono::system_clock::time_point messageTime,
        string_view                           svFile,
        string_view                           svFunction,
        int                                   nLine) const noexcept;

    // only for internal usage in macros
    logger_string_pool* _get_string_pool() noexcept;

protected:
    /**
        @brief   Main log function: log to all streams
        @warning All input args must be ready for async work (i.e. be stable)
        @param   category          - code category
        @param   eVerbosity        - message verbosity
        @param   threadId          - thread where the log is called
        @param   messageTime       - message creation time
        @param   svFile            - file name string
        @param   svFunction        - function name string
        @param   nLine             - code line number
        @param   eMessageNecessity - result of get_message_necessity_type for this message
        @param   message           - user message string
    **/
    virtual void do_log(
        const category&                       category,
        verbosity                             eVerbosity,
        std::thread::id                       threadId,
        std::chrono::system_clock::time_point messageTime,
        string_view                           svFile,
        string_view                           svFunction,
        int                                   nLine,
        flags<message_necessity_type>         eMessageNecessity,
        logger_string_pool::item              message);

private:
    mutable std::shared_mutex m_StreamsMutex;
    std::vector<logger_sbo>   m_Streams;

    mutable std::shared_mutex m_RegisteredCategoriesMutex;
    category_data_map         m_RegisteredCategories;

    mutable std::shared_mutex        m_InterceptorsMutex;
    std::vector<logger_interceptor*> m_Interceptors;

    logger_string_pool m_StringsPool;

    string m_sDefaultPattern;
};

QX_FLAGS_ENUM_CLASS(logger::message_necessity_type);

/**

    @class   logger_singleton
    @brief   Default logger instance
    @author  Khrapov
    @date    19.08.2021

**/
class QX_API logger_singleton final : public singleton<logger_singleton>
{
public:
    logger& get_logger() noexcept;

private:
    logger m_Logger;
};

inline logger& logger_singleton::get_logger() noexcept
{
    return m_Logger;
}

namespace details
{

QX_API inline logger*& get_exported_logger() noexcept
{
    static logger* s_pLogger = nullptr;
    return s_pLogger;
}

} // namespace details

/**
    @brief Override the logger instance used in QX_LOG macros
    @param pLogger - logger to use, nullptr to use the logger of logger_singleton
**/
inline void set_logger(logger* pLogger) noexcept
{
    details::get_exported_logger() = pLogger;
}

/**
    @brief  Get the logger instance used in QX_LOG macros
    @return  - logger instance
**/
inline logger& get_logger() noexcept
{
    logger* pLogger = details::get_exported_logger();
    return pLogger ? *pLogger : logger_singleton::get_instance().get_logger();
}

} // namespace qx

#ifndef QX_DETAILS_LOG_C
// __FUNCTION__ isn't a char array on linux, so we need to convert it
    #define QX_DETAILS_LOG_C(verbosityCheckKeyword, category, eVerbosity, ...)                                       \
        do                                                                                                           \
        {                                                                                                            \
            verbosityCheckKeyword const auto& _category = category;                                                  \
            if verbosityCheckKeyword (eVerbosity >= _category.get_verbosity())                                       \
            {                                                                                                        \
                qx::logger&                                         _logger      = qx::get_logger();                 \
                const std::thread::id                               _threadId    = std::this_thread::get_id();       \
                const std::chrono::system_clock::time_point         _messageTime = std::chrono::system_clock::now(); \
                const qx::flags<qx::logger::message_necessity_type> _messageNecessity =                              \
                    _logger.get_message_necessity_type(                                                              \
                        _category,                                                                                   \
                        eVerbosity,                                                                                  \
                        _threadId,                                                                                   \
                        _messageTime,                                                                                \
                        QX_SHORT_FILE,                                                                               \
                        qx::convert_string_literal<qx::char_type, __FUNCTION__>(),                                   \
                        QX_LINE);                                                                                    \
                if (_messageNecessity != qx::logger::message_necessity_type::not_required)                           \
                {                                                                                                    \
                    _logger.log_macro(                                                                               \
                        _category,                                                                                   \
                        eVerbosity,                                                                                  \
                        _threadId,                                                                                   \
                        _messageTime,                                                                                \
                        QX_SHORT_FILE,                                                                               \
                        qx::convert_string_literal<qx::char_type, __FUNCTION__>(),                                   \
                        QX_LINE,                                                                                     \
                        _messageNecessity,                                                                           \
                        QX_DETAILS_MACRO_USER_MESSAGE(_logger._get_string_pool(), __VA_ARGS__));                     \
                }                                                                                                    \
            }                                                                                                        \
        } while (false)
#endif

#include <qx/logger/logger.inl>
