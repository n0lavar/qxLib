/**

    @file      memory_logger_stream.inl
    @author    Khrapov
    @date      23.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/

namespace qx
{

inline memory_logger_stream::memory_logger_stream(const config& streamConfig) noexcept
    : base_logger_stream(streamConfig)
{
}

inline std::vector<logger_message> memory_logger_stream::take_messages() noexcept
{
    return std::exchange(m_Messages, {});
}

inline void memory_logger_stream::do_log(
    const category&                       category,
    verbosity                             eVerbosity,
    std::thread::id                       threadId,
    std::chrono::system_clock::time_point messageTime,
    string_view                           svFile,
    string_view                           svFunction,
    int                                   nLine,
    string_view                           svMessage)
{
    m_Messages.push_back(
        { .pCategory   = &category,
          .eVerbosity  = eVerbosity,
          .threadId    = threadId,
          .messageTime = messageTime,
          .svFile      = svFile,
          .svFunction  = svFunction,
          .nLine       = nLine,
          .sMessage    = svMessage });
}

inline void memory_logger_stream::do_flush()
{
}

} // namespace qx
