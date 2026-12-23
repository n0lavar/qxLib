/**

    @file      logger_message.h
    @author    Khrapov
    @date      23.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/category.h>
#include <qx/containers/string/string.h>
#include <qx/verbosity.h>

#include <chrono>
#include <thread>

namespace qx
{

// The category, the file and the function are referenced, so they must outlive the message
struct logger_message
{
    const category*                       pCategory  = nullptr;
    verbosity                             eVerbosity = verbosity::none;
    std::thread::id                       threadId;
    std::chrono::system_clock::time_point messageTime;
    string_view                           svFile;
    string_view                           svFunction;
    int                                   nLine = 0;
    string                                sMessage;
};

} // namespace qx
