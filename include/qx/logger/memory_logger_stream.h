/**

    @file      memory_logger_stream.h
    @author    Khrapov
    @date      23.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/logger/base_logger_stream.h>
#include <qx/logger/logger_message.h>

#include <utility>
#include <vector>

namespace qx
{

/**

    @class   memory_logger_stream
    @brief   Logger stream that keeps formatted messages in memory, e.g. to write them to another stream later
    @details The number of the messages isn't limited, each one allocates memory
    @author  Khrapov
    @date    23.12.2026

**/
class memory_logger_stream : public base_logger_stream
{
    QX_RTTI_CLASS(memory_logger_stream, base_logger_stream);

public:
    /**
        @brief memory_logger_stream object constructor
        @param streamConfig - logger stream configuration
    **/
    memory_logger_stream(const config& streamConfig = config()) noexcept;

    memory_logger_stream(memory_logger_stream&&) noexcept = default;

    /**
        @brief   Take the kept messages out of the stream, it continues with the new ones
        @warning If the stream is in a logger, this must be protected with logger::get_streams_mutex() unique lock
        @return  - messages in the order they were logged
    **/
    std::vector<logger_message> take_messages() noexcept;

private:
    // base_logger_stream
    //
    virtual void do_log(
        const category&                       category,
        verbosity                             eVerbosity,
        std::thread::id                       threadId,
        std::chrono::system_clock::time_point messageTime,
        string_view                           svFile,
        string_view                           svFunction,
        int                                   nLine,
        string_view                           svMessage) override;
    virtual void do_flush() override;

private:
    std::vector<logger_message> m_Messages;
};

} // namespace qx

#include <qx/logger/memory_logger_stream.inl>
