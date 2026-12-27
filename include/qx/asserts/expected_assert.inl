/**

    @file      expected_assert.inl
    @author    Khrapov
    @date      31.10.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/

namespace qx
{

inline expected_assert_builder& expected_assert_builder::condition(string_view svCondition, bool bRegex)
{
    m_Condition.emplace(svCondition, bRegex);
    return *this;
}

inline expected_assert_builder& expected_assert_builder::type(assert_type eType)
{
    m_Type = eType;
    return *this;
}

inline expected_assert expected_assert_builder::build() const
{
    return expected_assert(*this);
}

inline expected_assert::expected_assert(const expected_assert_builder& builder) : m_Builder(builder)
{
    asserts_manager::get_instance().add_interceptor(
        this,
        [this](
            string_view         svCondition,
            const qx::category& category,
            assert_type         eType,
            string_view         svMessage,
            string_view         svFunction,
            string_view         svFile,
            i32                 nLine)
        {
            if (m_Builder.m_Condition && !m_Builder.m_Condition->matches(svCondition))
                return false;

            if (m_Builder.m_Type && eType != *m_Builder.m_Type)
                return false;

            if (!m_Builder.matches(category, svMessage, svFunction, svFile, nLine))
                return false;

            ++m_nActual;
            return true;
        });
}

inline expected_assert::~expected_assert()
{
    asserts_manager::get_instance().remove_interceptor(this);

    string sDetails;
    expected_assert_builder::append_details(sDetails, QXT("condition"), m_Builder.m_Condition);

    if (m_Builder.m_Type)
        sDetails.append_format(QXT("\n  type: {}"), *m_Builder.m_Type);

    m_Builder.check_count(m_nActual, QXT("assertions"), std::move(sDetails));
}

} // namespace qx
