/**

    @file      logger.inl
    @author    Khrapov
    @date      17.06.2019
    @copyright © Nick Khrapov, 2021. All right reserved.

**/

namespace qx
{

namespace details
{

template<sbo_poly_assignable_c<base_logger_stream> stream_t>
static constexpr auto k_LoggerStreamFilter = [](const logger::logger_sbo& stream)
{
    return stream->is<stream_t>();
};

} // namespace details

inline logger::logger() noexcept
{
    logger::reset();
    add_stream(fwrite_logger_stream());
}

inline logger::~logger() noexcept
{
    logger::flush();
}

template<sbo_poly_assignable_c<base_logger_stream> stream_t>
inline void logger::add_stream(stream_t stream) noexcept
{
    std::unique_lock _(m_StreamsMutex);
    m_Streams.emplace_back(std::move(stream));
}

template<sbo_poly_assignable_c<base_logger_stream> stream_t>
inline stream_t* logger::get_stream() noexcept
{
    auto it = std::ranges::find_if(m_Streams, details::k_LoggerStreamFilter<stream_t>);
    return it != m_Streams.end() ? static_cast<stream_t*>(&it->get()) : nullptr;
}

template<sbo_poly_assignable_c<base_logger_stream> stream_t>
inline auto logger::get_streams() noexcept
{
    return m_Streams | std::views::filter(details::k_LoggerStreamFilter<stream_t>)
           | std::views::transform(
               [](logger_sbo& stream)
               {
                   return static_cast<stream_t*>(&stream.get());
               });
}

inline std::shared_mutex& logger::get_streams_mutex() noexcept
{
    return m_StreamsMutex;
}

template<sbo_poly_assignable_c<base_logger_stream> stream_t>
inline size_t logger::remove_streams() noexcept
{
    std::unique_lock _(m_StreamsMutex);
    return std::erase_if(m_Streams, details::k_LoggerStreamFilter<stream_t>);
}

inline void logger::register_category(const category& category, category_data data) noexcept
{
    register_category(string(category.get_name()), std::move(data));
}

inline void logger::register_category(string sCategoryName, category_data data) noexcept
{
    std::unique_lock _(m_RegisteredCategoriesMutex);
    m_RegisteredCategories.try_emplace(std::move(sCategoryName), std::move(data));
}

inline void logger::set_category_formatter(
    const category&                         category,
    category_data::format_user_message_func FormatUserMessage) noexcept
{
    set_category_formatter(category.get_name(), std::move(FormatUserMessage));
}

inline void logger::set_category_formatter(
    string_view                             svCategoryName,
    category_data::format_user_message_func FormatUserMessage) noexcept
{
    std::unique_lock _(m_RegisteredCategoriesMutex);
    if (auto it = m_RegisteredCategories.find(svCategoryName); it != m_RegisteredCategories.end())
    {
        it->second.FormatUserMessage = std::move(FormatUserMessage);
    }
}

inline compile_pattern_result logger::set_default_pattern(string sPattern) noexcept
{
    const compile_pattern_result eResult = compile_pattern(sPattern);

    if (eResult == compile_pattern_result::ok)
        m_sDefaultPattern = std::move(sPattern);

    return eResult;
}

inline string_view logger::get_default_pattern() const noexcept
{
    return m_sDefaultPattern;
}

inline void logger::add_interceptor(logger_interceptor* pInterceptor)
{
    std::unique_lock _(m_InterceptorsMutex);
    m_Interceptors.push_back(pInterceptor);
}

inline void logger::remove_interceptor(logger_interceptor* pInterceptor)
{
    std::unique_lock _(m_InterceptorsMutex);
    std::erase(m_Interceptors, pInterceptor);
}

inline void logger::log_macro(
    const category&                       category,
    verbosity                             eVerbosity,
    std::thread::id                       threadId,
    std::chrono::system_clock::time_point messageTime,
    string_view                           svFile,
    string_view                           svFunction,
    int                                   nLine,
    flags<message_necessity_type>         eMessageNecessity,
    logger_string_pool::item              message)
{
    logger_message logMessage { .pCategory   = &category,
                                .eVerbosity  = eVerbosity,
                                .threadId    = threadId,
                                .messageTime = messageTime,
                                .svFile      = svFile,
                                .svFunction  = svFunction,
                                .nLine       = nLine,
                                .sMessage    = std::move(message.sValue) };

    if (eMessageNecessity.contains(message_necessity_type::interceptor_requires))
    {
        {
            std::shared_lock _(m_InterceptorsMutex);
            for (logger_interceptor* pInterceptor : m_Interceptors)
            {
                if (pInterceptor->requires_message(
                        *logMessage.pCategory,
                        logMessage.eVerbosity,
                        logMessage.threadId,
                        logMessage.messageTime,
                        logMessage.svFile,
                        logMessage.svFunction,
                        logMessage.nLine))
                {
                    pInterceptor->on_message(logMessage);
                }
            }
        }

        // the interceptors could change the message, and they already have it
        eMessageNecessity = get_message_necessity_type(
            *logMessage.pCategory,
            logMessage.eVerbosity,
            logMessage.threadId,
            logMessage.messageTime,
            logMessage.svFile,
            logMessage.svFunction,
            logMessage.nLine);
        eMessageNecessity.remove(message_necessity_type::interceptor_requires);
    }

    // return the string to the pool item to reuse its memory
    message.sValue = std::move(logMessage.sMessage);

    if (eMessageNecessity != message_necessity_type::not_required)
    {
        do_log(
            *logMessage.pCategory,
            logMessage.eVerbosity,
            logMessage.threadId,
            logMessage.messageTime,
            logMessage.svFile,
            logMessage.svFunction,
            logMessage.nLine,
            eMessageNecessity,
            std::move(message));
    }
    else
    {
        m_StringsPool.release(std::move(message));
    }
}

inline void logger::do_log(
    const category&                       category,
    verbosity                             eVerbosity,
    std::thread::id                       threadId,
    std::chrono::system_clock::time_point messageTime,
    string_view                           svFile,
    string_view                           svFunction,
    int                                   nLine,
    flags<message_necessity_type>         eMessageNecessity,
    logger_string_pool::item              message)
{
    {
        std::shared_lock _(m_RegisteredCategoriesMutex);
        if (auto itRegisteredCategory = m_RegisteredCategories.find(category.get_name());
            itRegisteredCategory != m_RegisteredCategories.end())
        {
            const category_data& data = itRegisteredCategory->second;
            if (data.FormatUserMessage)
            {
                message = data.FormatUserMessage(std::move(message), m_StringsPool);
            }
        }
    }

    if (eMessageNecessity != message_necessity_type::not_required)
    {
        // assume most streams will not have their own pattern and pre-format with the default pattern
        logger_string_pool::item finalLogMessage = m_StringsPool.acquire();
        append_log_specifiers(
            finalLogMessage.sValue,
            m_sDefaultPattern,
            category,
            eVerbosity,
            threadId,
            messageTime,
            svFile,
            svFunction,
            nLine,
            message.sValue);

        {
            std::shared_lock _(m_StreamsMutex);
            for (auto& stream : m_Streams)
            {
                std::optional<logger_string_pool::item> optStreamLogMessage;
                if (const std::optional<string_view> optPattern = stream->get_pattern())
                {
                    optStreamLogMessage = m_StringsPool.acquire();
                    append_log_specifiers(
                        optStreamLogMessage->sValue,
                        *optPattern,
                        category,
                        eVerbosity,
                        threadId,
                        messageTime,
                        svFile,
                        svFunction,
                        nLine,
                        message.sValue);
                }

                stream->log(
                    category,
                    eVerbosity,
                    threadId,
                    messageTime,
                    svFile,
                    svFunction,
                    nLine,
                    optStreamLogMessage ? optStreamLogMessage->sValue : finalLogMessage.sValue);

                if (optStreamLogMessage)
                    m_StringsPool.release(std::move(*optStreamLogMessage));
            }
        }

        m_StringsPool.release(std::move(finalLogMessage));
    }

    m_StringsPool.release(std::move(message));
}

inline void logger::flush()
{
    std::shared_lock _(m_StreamsMutex);
    for (auto& stream : m_Streams)
        stream->flush();
}

inline void logger::reset() noexcept
{
    flush();

    {
        std::unique_lock _(m_StreamsMutex);
        m_Streams.clear();
    }

    {
        std::unique_lock _(m_RegisteredCategoriesMutex);
        m_RegisteredCategories.clear();
    }

    // m_Interceptors are kept on purpose: the logger does not own them

    /*
        Default pattern for the logger. Some examples:

        >   [08.01.2026_23:51:41] Time? Is it really that time again?
        >   [08.01.2026_23:51:41][CatCore] Time? Is it really that time again?
        >[W][08.01.2026_23:51:41] Time? Is it really that time again?
        >[W][08.01.2026_23:51:41][CatCore] Time? Is it really that time again?
    */
    set_default_pattern(QXT("{verbosity:l}[{time:%d.%m.%Y_%H:%M:%S}]{category:l} {message}\n"));
}

inline flags<logger::message_necessity_type> logger::get_message_necessity_type(
    const category&                       category,
    verbosity                             eVerbosity,
    std::thread::id                       threadId,
    std::chrono::system_clock::time_point messageTime,
    string_view                           svFile,
    string_view                           svFunction,
    int                                   nLine) const noexcept
{
    flags<message_necessity_type> eMessageNecessity;
    {
        std::shared_lock _(m_InterceptorsMutex);
        const bool       bSomeInterceptorRequires = std::ranges::any_of(
            m_Interceptors,
            [&category, eVerbosity, threadId, messageTime, svFile, svFunction, nLine](
                const logger_interceptor* pInterceptor)
            {
                return pInterceptor
                    ->requires_message(category, eVerbosity, threadId, messageTime, svFile, svFunction, nLine);
            });
        if (bSomeInterceptorRequires)
            eMessageNecessity |= message_necessity_type::interceptor_requires;
    }

    {
        std::shared_lock _(m_RegisteredCategoriesMutex);
        if (auto itRegisteredCategory = m_RegisteredCategories.find(category.get_name());
            itRegisteredCategory != m_RegisteredCategories.end())
        {
            const category_data& data = itRegisteredCategory->second;
            if (eVerbosity >= data.eRuntimeVerbosity)
                eMessageNecessity |= message_necessity_type::category_verbosity;
        }
    }

    if (eVerbosity >= verbosity::log)
        eMessageNecessity |= message_necessity_type::default_verbosity;

    return eMessageNecessity;
}

inline logger::logger_string_pool* logger::_get_string_pool() noexcept
{
    return &m_StringsPool;
}

} // namespace qx
