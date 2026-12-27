/**

    @file      expected_log.h
    @author    Khrapov
    @date      25.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/logger/logger.h>
#include <qx/testing/expected_event.h>

#include <algorithm>
#include <atomic>
#include <optional>

namespace qx
{

class expected_log;

/**

    @class   expected_log_builder
    @brief   Selects properties of a logged message and the number of expected occurrences.
    @details Only specified properties are matched. Strings match exactly unless regex search is enabled; a selected
             category must outlive the expectation. The default expected count is one.
    @author  Khrapov
    @date    25.12.2026

**/
class expected_log_builder : public details::expected_event_builder<expected_log_builder>
{
    friend class expected_log;

public:
    using expected_event_builder::expected_event_builder;

    /**
        @brief  Require the specified message verbosity.
        @param  eVerbosity - expected value
    **/
    [[nodiscard]] expected_log_builder& verbosity(qx::verbosity eVerbosity);

    /**
        @brief  Set the verbosity to lower matched messages to, detailed by default.
        @param  eVerbosity - new verbosity, messages that are already lower keep their own
    **/
    [[nodiscard]] expected_log_builder& lower_to(qx::verbosity eVerbosity);

    /**
        @brief  Start observing messages of the current logger using the selected criteria.
        @return - scoped expectation that reports a count mismatch on destruction
    **/
    [[nodiscard]] expected_log build() const;

private:
    std::optional<qx::verbosity> m_Verbosity;
    qx::verbosity                m_eLoweredVerbosity = qx::verbosity::detailed;
};

/**

    @class   expected_log
    @brief   Counts logged messages matching the criteria selected by expected_log_builder.
    @details Matched messages are lowered to the selected verbosity and marked with the original one, so they are hidden
             by default; other messages are logged as usual. The next expectations get matched messages already changed.
             The destructor calls the mismatch handler if the observed count differs from the expected count.
             The logger must not be replaced with set_logger() during the lifetime of this object.
    @author  Khrapov
    @date    25.12.2026

**/
class expected_log : public logger_interceptor
{
    friend class expected_log_builder;

    QX_NONCOPYMOVABLE(expected_log);

public:
    virtual ~expected_log() override;

private:
    explicit expected_log(const expected_log_builder& builder);

    // logger_interceptor
    //
    virtual bool requires_message(
        const category&                       category,
        verbosity                             eVerbosity,
        std::thread::id                       threadId,
        std::chrono::system_clock::time_point messageTime,
        string_view                           svFile,
        string_view                           svFunction,
        int                                   nLine) const noexcept override;
    virtual void on_message(logger_message& message) override;

private:
    expected_log_builder m_Builder;
    std::atomic_size_t   m_nActual = 0;
};

} // namespace qx

#include <qx/logger/expected_log.inl>
