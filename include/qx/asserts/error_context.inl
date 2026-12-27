/**

    @file      error_context.inl
    @author    Khrapov
    @date      10.02.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/

QX_SET_FILE_CATEGORY(CatDefault);

namespace qx
{

inline error_context::error_context(verbosity eMinCaptureVerbosity, string_view svHeader, string_view svFooter) noexcept
    : m_svHeader(svHeader)
    , m_svFooter(svFooter)
    , m_eMinCatchVerbosity(eMinCaptureVerbosity)
{
    get_logger().add_interceptor(this);
    m_OnErrorToken = asserts_manager::get_instance().get_on_error().lock()->add_token(*this, &error_context::on_error);
}

inline error_context::~error_context() noexcept
{
    asserts_manager::get_instance().get_on_error().lock()->remove(m_OnErrorToken);
    get_logger().remove_interceptor(this);
}

inline void error_context::on_error(std::thread::id errorThreadId) noexcept
{
    if (m_ThreadId == errorThreadId && !m_sMessages.empty())
        QX_LOG(qx::verbosity::log, "\n{}\n{}{}", m_svHeader, m_sMessages, m_svFooter);
}

inline bool error_context::requires_message(
    const category&                       category,
    verbosity                             eVerbosity,
    std::thread::id                       threadId,
    std::chrono::system_clock::time_point messageTime,
    string_view                           svFile,
    string_view                           svFunction,
    int                                   nLine) const noexcept
{
    // on_error() of any context logs from this file, the contexts must not capture it
    return threadId == m_ThreadId && eVerbosity >= m_eMinCatchVerbosity && svFile != QX_SHORT_FILE;
}

inline void error_context::on_message(logger_message& message)
{
    append_log_specifiers(
        m_sMessages,
        get_logger().get_default_pattern(),
        *message.pCategory,
        message.eVerbosity,
        message.threadId,
        message.messageTime,
        message.svFile,
        message.svFunction,
        message.nLine,
        message.sMessage);
}

} // namespace qx
