/**

    @file      logger_interceptor.h
    @author    Khrapov
    @date      25.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/logger/logger_message.h>

namespace qx
{

/**

    @class   logger_interceptor
    @brief   Interface for reading and changing messages before they are logged
    @details The methods are called on the thread that logs the message, they must not log or add and remove
             interceptors.
    @author  Khrapov
    @date    25.12.2026

**/
class logger_interceptor
{
public:
    virtual ~logger_interceptor() = default;

    /**
        @brief   Returns true if the interceptor must get this message, even if the logger filters did not pass it.
        @details May be called several times for a message.
        @param   category    - code category
        @param   eVerbosity  - message verbosity
        @param   threadId    - thread where the log is called
        @param   messageTime - message creation time
        @param   svFile      - file name string
        @param   svFunction  - function name string
        @param   nLine       - code line number
        @return              - true if on_message() must be called for this message
    **/
    virtual bool requires_message(
        const category&                       category,
        verbosity                             eVerbosity,
        std::thread::id                       threadId,
        std::chrono::system_clock::time_point messageTime,
        string_view                           svFile,
        string_view                           svFunction,
        int                                   nLine) const noexcept = 0;

    /**
        @brief   Handle a required message
        @details Any field may be changed: the next interceptors and the streams get the message changed.
        @param   message - message before the category formatter
    **/
    virtual void on_message(logger_message& message) = 0;
};

} // namespace qx
