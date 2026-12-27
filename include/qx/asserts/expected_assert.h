/**

    @file      expected_assert.h
    @author    Khrapov
    @date      31.10.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/asserts/asserts.h>
#include <qx/testing/expected_event.h>

#include <atomic>
#include <optional>

namespace qx
{

class expected_assert;

/**

    @class   expected_assert_builder
    @brief   Selects assertion properties and the number of expected occurrences.
    @details Only specified properties are matched. Strings match exactly unless regex search is enabled; a selected category
             must outlive the expectation. The default expected count is one.
    @author  Khrapov
    @date    31.10.2026

**/
class expected_assert_builder : public details::expected_event_builder<expected_assert_builder>
{
    friend class expected_assert;

public:
    using expected_event_builder::expected_event_builder;

    /**
        @brief  Match the failed condition text.
        @param  svCondition - expected text or regex pattern
        @param  bRegex      - search using a regex instead of comparing the complete text
    **/
    [[nodiscard]] expected_assert_builder& condition(string_view svCondition, bool bRegex = false);

    /**
        @brief  Require the specified assertion type.
        @param  eType - expected value
    **/
    [[nodiscard]] expected_assert_builder& type(assert_type eType);

    /**
        @brief  Start observing assertions using the selected criteria.
        @return - scoped expectation that reports a count mismatch on destruction
    **/
    [[nodiscard]] expected_assert build() const;

private:
    std::optional<details::expected_string> m_Condition;
    std::optional<assert_type>              m_Type;
};

/**

    @class   expected_assert
    @brief   Counts assertions matching the criteria selected by expected_assert_builder.
    @details Matched assertions are consumed in registration order; other assertions follow normal handling.
             A matched QX_EXPECT or QX_ENSURE suppresses logging, the assertion callback and debug break;
             QX_EXPECT control-flow variants still perform their return, break or continue. QX_ENSURE and
             QX_ASSERT are disabled when QX_WITH_DEBUG_ASSERTS is false. A matched QX_ASSERT or QX_VERIFY
             also suppresses reporting and debug break, but still calls the fatal exit handler. With the default
             handler the process terminates without unwinding, so this object's destructor cannot report the count.
             Otherwise the destructor calls the mismatch handler if the observed count differs from the expected count.
    @author  Khrapov
    @date    31.10.2026

**/
class expected_assert
{
    friend class expected_assert_builder;

    QX_NONCOPYMOVABLE(expected_assert);

public:
    ~expected_assert();

private:
    explicit expected_assert(const expected_assert_builder& builder);

private:
    expected_assert_builder m_Builder;
    std::atomic_size_t      m_nActual = 0;
};

} // namespace qx

#include <qx/asserts/expected_assert.inl>
