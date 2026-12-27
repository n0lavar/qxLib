/**

    @file      expected_event.h
    @author    Khrapov
    @date      25.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/category.h>
#include <qx/containers/string/format.h>
#include <qx/containers/string/string.h>

#include <optional>
#include <regex>
#include <utility>

namespace qx::details
{

/**

    @class   expected_string
    @brief   Matches strings against an expected text or a regex pattern.
    @author  Khrapov
    @date    25.12.2026

**/
class expected_string
{
public:
    expected_string(string_view svValue, bool bRegex);
    bool        matches(string_view svValue) const;
    string_view get_pattern() const;
    bool        is_regex() const;

private:
    string                                     m_Value;
    std::optional<std::basic_regex<char_type>> m_Regex;
};

/**

    @class   expected_event_builder
    @brief   Selects the properties common to all events with a source location and the number of expected occurrences.
    @details Only specified properties are matched. Strings match exactly unless regex search is enabled; a selected
             category must outlive the expectation. The default expected count is one.
    @tparam  builder_t - derived builder, returned from the methods
    @author  Khrapov
    @date    25.12.2026

**/
template<class builder_t>
class expected_event_builder
{
public:
    // gets a description of the count mismatch, e.g. to fail the current test
    using mismatch_handler = void (*)(string_view svDescription);

public:
    /**
        @brief expected_event_builder object constructor
        @param pMismatchHandler - function to call if the observed count differs from the expected count, not null
    **/
    explicit expected_event_builder(mismatch_handler pMismatchHandler);

    /**
        @brief  Require the specified event category.
        @param  category - expected value
    **/
    [[nodiscard]] builder_t& category(const qx::category& category);

    /**
        @brief  Match the formatted user message.
        @param  svPattern - expected text or regex pattern
        @param  bRegex    - search using a regex instead of comparing the complete message
    **/
    [[nodiscard]] builder_t& message(string_view svPattern, bool bRegex = false);

    /**
        @brief  Match the source function name.
        @param  svFunction - expected text or regex pattern
        @param  bRegex     - search using a regex instead of comparing the complete name
    **/
    [[nodiscard]] builder_t& function(string_view svFunction, bool bRegex = false);

    /**
        @brief  Match the source file name.
        @param  svFile - expected text or regex pattern
        @param  bRegex - search using a regex instead of comparing the complete name
    **/
    [[nodiscard]] builder_t& file(string_view svFile, bool bRegex = false);

    /**
        @brief  Require the specified source line.
        @param  nLine - expected value
    **/
    [[nodiscard]] builder_t& line(i32 nLine);

    /**
        @brief  Set the required number of matching events.
        @param  nCount - expected count, including zero
    **/
    [[nodiscard]] builder_t& count(size_t nCount);

protected:
    bool matches(
        const qx::category& category,
        string_view         svMessage,
        string_view         svFunction,
        string_view         svFile,
        i32                 nLine) const;

    /**
        @brief Call the mismatch handler if the observed count differs from the expected count.
        @param nActual  - observed count
        @param svEvents - plural name of the events
        @param sDetails - descriptions of the properties selected by the derived builder
    **/
    void check_count(size_t nActual, string_view svEvents, string sDetails) const;

    static void append_details(string& sDetails, string_view svName, const std::optional<expected_string>& optExpected);

private:
    builder_t& get_builder();

private:
    mismatch_handler               m_pMismatchHandler;
    const qx::category*            m_pCategory = nullptr;
    std::optional<expected_string> m_Message;
    std::optional<expected_string> m_Function;
    std::optional<expected_string> m_File;
    std::optional<i32>             m_Line;
    size_t                         m_nCount = 1;
};

} // namespace qx::details

#include <qx/testing/expected_event.inl>
