/**

    @file      error_context.h
    @author    Khrapov
    @date      10.02.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/asserts/asserts_manager.h>
#include <qx/logger/logger.h>

namespace qx
{

/**

    @class   error_context
    @brief   Collects all log messages in the scope of its lifetime and outputs them when any assertion is triggered.
             Particularly useful in multithreaded context where many threads write simultaneously,
             allowing seeing a clear thread output.
    @details Does not display anything if there were no log messages.
             Otherwise, it displays the header, all messages, and then the footer for visual differentiation.
             Doesn't catch constexpr verbosity erased messages and doesn't apply category formatters.
             The logger must not be replaced with set_logger() during the lifetime of this object.
    @warning Does not support fibres and coroutines (thread switching)
    @author  Khrapov
    @date    10.02.2026

**/
class error_context : public logger_interceptor
{
    QX_NONCOPYMOVABLE(error_context);

public:
    /**
        @brief error_context object constructor
        @param eMinCaptureVerbosity - minimum verbosity of messages this context should capture
        @param svHeader             - a header to add when there is at least one message
        @param svFooter             - a footer to add when there is at least one message
    **/
    error_context(
        verbosity   eMinCaptureVerbosity,
        string_view svHeader = QXT("Error context start"),
        string_view svFooter = QXT("Error context end")) noexcept;

    virtual ~error_context() noexcept override;

private:
    /**
        @brief Error occured event
        @param errorThreadId - the thread where error occured
    **/
    void on_error(std::thread::id errorThreadId) noexcept;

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
    const string_view     m_svHeader;
    const string_view     m_svFooter;
    const verbosity       m_eMinCatchVerbosity;
    const std::thread::id m_ThreadId = std::this_thread::get_id();
    string                m_sMessages;
    delegate_token_type   m_OnErrorToken;
};

} // namespace qx

#include <qx/asserts/error_context.inl>
