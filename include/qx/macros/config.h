/**

    @file      config.h
    @author    Khrapov
    @date      25.09.2020
    @copyright © Nick Khrapov, 2021. All right reserved.

**/
#pragma once

#if defined(__clang__) && !defined(__apple_build_version__)
_Pragma("GCC diagnostic push");
_Pragma("GCC diagnostic ignored \"-Wreserved-identifier\"");
_Pragma("GCC diagnostic ignored \"-Wreserved-macro-identifier\"");
#endif

#include <version>

#if defined(__clang__) && !defined(__apple_build_version__)
_Pragma("GCC diagnostic pop");
#endif

//---------------------------------- platform ----------------------------------

#if defined(_WIN64) || defined(_WIN32)
    #define QX_WIN 1
#else
    #define QX_WIN 0
#endif

#ifdef __APPLE__
    #define QX_MACOS 1
#else
    #define QX_MACOS 0
#endif

#ifdef __linux__
    #define QX_LINUX 1
#else
    #define QX_LINUX 0
#endif

//---------------------------------- compiler ----------------------------------

#if defined(_MSC_VER)
    #define QX_MSVC_COMPATIBLE 1
#else
    #define QX_MSVC_COMPATIBLE 0
#endif

#if QX_MSVC_COMPATIBLE && !defined(__clang__) && !defined(__INTEL_COMPILER)
    #define QX_MSVC 1
#else
    #define QX_MSVC 0
#endif

#ifdef __GNUG__
    #define QX_GNU 1
#else
    #define QX_GNU 0
#endif

#if defined(__clang__) && !defined(__apple_build_version__)
    #define QX_CLANG 1
#else
    #define QX_CLANG 0
#endif

#if defined(__clang__) && defined(__apple_build_version__)
    #define QX_APPLE_CLANG 1
#else
    #define QX_APPLE_CLANG 0
#endif

//---------------------------------- standard library ----------------------------------

#ifdef _LIBCPP_VERSION
    #define QX_LIBCPP 1
#else
    #define QX_LIBCPP 0
#endif

#ifdef _MSVC_STL_VERSION
    #define QX_MSVC_STL 1
#else
    #define QX_MSVC_STL 0
#endif

#ifdef __GLIBCXX__
    #define QX_LIBSTDCXX 1
#else
    #define QX_LIBSTDCXX 0
#endif

//------------------------------------ build -----------------------------------

#ifndef QX_DEBUG
    #ifdef _DEBUG
        #define QX_DEBUG 1
    #else
        #define QX_DEBUG 0
    #endif
#endif

#ifndef QX_RELEASE
    #ifdef _DEBUG
        #define QX_RELEASE 0
    #else
        #define QX_RELEASE 1
    #endif
#endif

#ifndef QX_REL_WITH_DEBUG_INFO
    #define QX_REL_WITH_DEBUG_INFO 0
#endif

#ifndef QX_MIN_SIZE_RELEASE
    #define QX_MIN_SIZE_RELEASE 0
#endif

#ifndef QX_WITH_DEBUG_INFO
    #define QX_WITH_DEBUG_INFO QX_DEBUG || QX_REL_WITH_DEBUG_INFO
#endif

//------------------------------------- Misc -----------------------------------

#ifndef QX_API
    /**
        @brief   Export macro of the entities of qxLib that must be one per process, such as the singletons
        @details Empty by default: each executable and shared library has its own copy. To share them, one library
                 defines QX_API as its export macro and includes qx/exports.h in a cpp file, the other binaries define
                 it as the import macro.
    **/
    #define QX_API
#endif

#ifdef __cpp_exceptions
    #define QX_EXCEPTIONS 1
#else
    #define QX_EXCEPTIONS 0
#endif
