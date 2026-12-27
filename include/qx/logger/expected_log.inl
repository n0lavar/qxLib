/**

    @file      expected_log.inl
    @author    Khrapov
    @date      25.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/

namespace qx
{

inline expected_log_builder& expected_log_builder::verbosity(qx::verbosity eVerbosity)
{
    m_Verbosity = eVerbosity;
    return *this;
}

inline expected_log_builder& expected_log_builder::lower_to(qx::verbosity eVerbosity)
{
    m_eLoweredVerbosity = eVerbosity;
    return *this;
}

inline expected_log expected_log_builder::build() const
{
    return expected_log(*this);
}

inline expected_log::expected_log(const expected_log_builder& builder) : m_Builder(builder)
{
    get_logger().add_interceptor(this);
}

inline expected_log::~expected_log()
{
    get_logger().remove_interceptor(this);

    string sDetails;
    if (m_Builder.m_Verbosity)
        sDetails.append_format(QXT("\n  verbosity: {}"), *m_Builder.m_Verbosity);

    m_Builder.check_count(m_nActual, QXT("log messages"), std::move(sDetails));
}

inline bool expected_log::requires_message(
    const category&                       category,
    verbosity                             eVerbosity,
    std::thread::id                       threadId,
    std::chrono::system_clock::time_point messageTime,
    string_view                           svFile,
    string_view                           svFunction,
    int                                   nLine) const noexcept
{
    return !m_Builder.m_Verbosity || eVerbosity == *m_Builder.m_Verbosity;
}

inline void expected_log::on_message(logger_message& message)
{
    if (!m_Builder.matches(*message.pCategory, message.sMessage, message.svFunction, message.svFile, message.nLine))
        return;

    ++m_nActual;

    message.sMessage.insert(0, qx::format(QXT("[expected {}] "), message.eVerbosity));
    message.eVerbosity = std::min(message.eVerbosity, m_Builder.m_eLoweredVerbosity);
}

} // namespace qx
