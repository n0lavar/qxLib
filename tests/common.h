/**

    @file      common.h
    @brief     Tests configuring
    @author    Khrapov
    @date      8.03.2020
    @copyright © Nick Khrapov, 2021. All right reserved.

**/
#pragma once

#include <qx/macros/suppress_warnings.h>

QX_PUSH_SUPPRESS_ALL_WARNINGS();
#include <gtest/gtest.h>
QX_POP_SUPPRESS_ALL_WARNINGS();

#define QX_GTEST_SINGLE_ARGUMENT(...) (__VA_ARGS__)

/**

    @class  scoped_disable_gtest_break
    @brief  Temporarily disable Google Test breaks for an intentionally reported failure.
    @author Khrapov
    @date   31.10.2026

**/
class scoped_disable_gtest_break
{
public:
    scoped_disable_gtest_break();
    ~scoped_disable_gtest_break();

private:
    bool m_bPrevious;
};

inline scoped_disable_gtest_break::scoped_disable_gtest_break() : m_bPrevious(GTEST_FLAG_GET(break_on_failure))
{
    GTEST_FLAG_SET(break_on_failure, false);
}

inline scoped_disable_gtest_break::~scoped_disable_gtest_break()
{
    GTEST_FLAG_SET(break_on_failure, m_bPrevious);
}
