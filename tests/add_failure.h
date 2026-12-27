/**

    @file      add_failure.h
    @author    Khrapov
    @date      25.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <common.h>

#include <qx/containers/string/string_converters.h>

/**
    @brief Fail the current test, for the builders of expected events
    @param svDescription - failure description
**/
inline void add_failure(qx::string_view svDescription)
{
    ADD_FAILURE() << qx::to_cstring(svDescription).c_str();
}
