/**

    @file      expected_event.inl
    @author    Khrapov
    @date      25.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/

namespace qx::details
{

inline expected_string::expected_string(string_view svValue, bool bRegex) : m_Value(svValue)
{
    if (bRegex)
        m_Regex.emplace(svValue.begin(), svValue.end());
}

inline bool expected_string::matches(string_view svValue) const
{
    return m_Regex ? std::regex_search(svValue.begin(), svValue.end(), *m_Regex) : svValue == m_Value;
}

inline string_view expected_string::get_pattern() const
{
    return m_Value;
}

inline bool expected_string::is_regex() const
{
    return m_Regex.has_value();
}

template<class builder_t>
inline expected_event_builder<builder_t>::expected_event_builder(mismatch_handler pMismatchHandler)
    : m_pMismatchHandler(pMismatchHandler)
{
}

template<class builder_t>
inline builder_t& expected_event_builder<builder_t>::category(const qx::category& category)
{
    m_pCategory = &category;
    return get_builder();
}

template<class builder_t>
inline builder_t& expected_event_builder<builder_t>::message(string_view svPattern, bool bRegex)
{
    m_Message.emplace(svPattern, bRegex);
    return get_builder();
}

template<class builder_t>
inline builder_t& expected_event_builder<builder_t>::function(string_view svFunction, bool bRegex)
{
    m_Function.emplace(svFunction, bRegex);
    return get_builder();
}

template<class builder_t>
inline builder_t& expected_event_builder<builder_t>::file(string_view svFile, bool bRegex)
{
    m_File.emplace(svFile, bRegex);
    return get_builder();
}

template<class builder_t>
inline builder_t& expected_event_builder<builder_t>::line(i32 nLine)
{
    m_Line = nLine;
    return get_builder();
}

template<class builder_t>
inline builder_t& expected_event_builder<builder_t>::count(size_t nCount)
{
    m_nCount = nCount;
    return get_builder();
}

template<class builder_t>
inline bool expected_event_builder<builder_t>::matches(
    const qx::category& category,
    string_view         svMessage,
    string_view         svFunction,
    string_view         svFile,
    i32                 nLine) const
{
    if (m_pCategory && *m_pCategory != category)
        return false;

    if (m_Message && !m_Message->matches(svMessage))
        return false;

    if (m_Function && !m_Function->matches(svFunction))
        return false;

    if (m_File && !m_File->matches(svFile))
        return false;

    return !m_Line || nLine == *m_Line;
}

template<class builder_t>
inline void expected_event_builder<builder_t>::check_count(size_t nActual, string_view svEvents, string sDetails) const
{
    if (nActual == m_nCount)
        return;

    if (m_pCategory)
        sDetails.append_format(QXT("\n  category: {}"), m_pCategory->get_name());

    append_details(sDetails, QXT("message"), m_Message);
    append_details(sDetails, QXT("function"), m_Function);
    append_details(sDetails, QXT("file"), m_File);

    if (m_Line)
        sDetails.append_format(QXT("\n  line: {}"), *m_Line);

    m_pMismatchHandler(qx::format(QXT("Expected {} matching {}, got {}{}"), m_nCount, svEvents, nActual, sDetails));
}

template<class builder_t>
inline void expected_event_builder<builder_t>::append_details(
    string&                               sDetails,
    string_view                           svName,
    const std::optional<expected_string>& optExpected)
{
    if (optExpected)
    {
        sDetails.append_format(
            QXT("\n  {}{}: {}"),
            svName,
            optExpected->is_regex() ? QXT(" (regex)") : QXT(""),
            optExpected->get_pattern());
    }
}

template<class builder_t>
inline builder_t& expected_event_builder<builder_t>::get_builder()
{
    return static_cast<builder_t&>(*this);
}

} // namespace qx::details
