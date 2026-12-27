/**

    @file      category.h
    @author    Khrapov
    @date      5.12.2022
    @copyright © Nick Khrapov, 2022. All right reserved.

**/
#pragma once

#include <qx/containers/string/string_hash.h>
#include <qx/containers/string/string_utils.h>
#include <qx/macros/common.h>
#include <qx/macros/static_assert.h>
#include <qx/render/color.h>
#include <qx/verbosity.h>

#include <optional>

#ifndef QX_CONF_USE_DEFAULT_CATEGORY
    /**
        @brief   Use CatDefault in the files without QX_SET_FILE_CATEGORY
        @details Enabled by default. If it's 0, getting the category of such a file is a compile error, so every log and
                 assert must have a category. CatDefault can still be used explicitly.
    **/
    #define QX_CONF_USE_DEFAULT_CATEGORY 1
#endif

/**
    @brief Define a category
    @param name - category name
    @param ...  - optional category color
**/
#define QX_DEFINE_CATEGORY(name, ...) \
    inline constexpr qx::category name = qx::category(QXT(#name) __VA_OPT__(, ) __VA_ARGS__)

/**
    @brief Set the file category
           You can access this value via QX_GET_FILE_CATEGORY()
           This category will not be exported via #include
    @param _category - category to use in this file
**/
#define QX_SET_FILE_CATEGORY(_category)                                 \
    template<>                                                          \
    struct qx::details::file_category<qx::djb2a_hash(QX_SHORT_FILE, 0)> \
    {                                                                   \
        static constexpr const qx::category& get() noexcept             \
        {                                                               \
            return _category;                                           \
        }                                                               \
    }

/**
    @brief Get category defined in QX_SET_FILE_CATEGORY
           If there is none, see QX_CONF_USE_DEFAULT_CATEGORY
**/
#define QX_GET_FILE_CATEGORY() qx::details::file_category<qx::djb2a_hash(QX_SHORT_FILE)>::get()

namespace qx
{

/**

    @class   category
    @brief   A category is a class that identifies a particular piece of code.
             This code can be located in different files, but united by one functionality.
             Objects of this class can be used in logging, asserts and profiling.
    @author  Khrapov
    @date    5.12.2022

**/
class category
{
public:
    constexpr category()                           = default;
    constexpr category(const category&)            = default;
    constexpr category(category&&)                 = default;
    constexpr category& operator=(const category&) = default;
    constexpr category& operator=(category&&)      = default;

    constexpr bool operator==(const category&) const = default;

    /**
        @brief  category object constructor
        @param  svName           - category name. For ex. CatRendering or CatWidgets
        @param  optCategoryColor - color to be used if supported.
                                   If it isn't provided, a color generated from a name hash is used.
    **/
    constexpr explicit category(string_view svName, std::optional<color> optCategoryColor = std::nullopt) noexcept;

    /**
        @brief  Create new category from this one with custom verbosity
        @param  eVerbosity - category verbosity.
                             User code will use this category with top priority and perform compile time checks if possible
        @return            - new category
    **/
    constexpr category set_verbosity(verbosity eVerbosity) const noexcept;

    /**
        @brief  Get category name
        @return - category name
    **/
    constexpr string_view get_name() const noexcept;

    /**
        @brief  Get category color
        @return  - category color
    **/
    constexpr const color& get_color() const noexcept;

    /**
        @brief  Get category verbosity
        @return  - category verbosity
                   User code will use this category with top priority and perform compile time checks if possible
    **/
    constexpr verbosity get_verbosity() const noexcept;

private:
    color       m_Color;
    string_view m_svName;
    verbosity   m_eVerbosity = QX_CONF_COMPILE_TIME_VERBOSITY;
};

} // namespace qx

#include <qx/category.inl>

QX_DEFINE_CATEGORY(CatDefault, qx::color::white());

namespace qx::details
{

template<size_t nHash>
struct file_category
{
    static constexpr const category& get() noexcept
    {
#if !QX_CONF_USE_DEFAULT_CATEGORY
        QX_STATIC_ASSERT_NO_INSTANTIATION("The file has no category, set it with QX_SET_FILE_CATEGORY");
#endif
        return CatDefault;
    }
};

} // namespace qx::details

template<class char_t>
struct QX_FMT_NS::formatter<qx::category, char_t>
{
    bool bLog = false;

    template<class format_parse_context_t>
    constexpr auto parse(format_parse_context_t& ctx)
    {
        auto it = ctx.begin();

        // format for logs
        if (it != ctx.end() && *it == QX_CHAR_PREFIX(char_t, 'l'))
        {
            ++it;
            bLog = true;
        }

        if (it != ctx.end() && *it != QX_CHAR_PREFIX(char_t, '}'))
            QX_THROW(QX_FMT_NS::format_error("unknown spec"));

        return it;
    }

    template<class format_context_type>
    constexpr auto format(const qx::category& value, format_context_type& ctx) const -> decltype(ctx.out())
    {
        if (bLog)
        {
            if (value != CatDefault)
                return QX_FMT_NS::format_to(ctx.out(), QX_STR_PREFIX(char_t, "[{}]"), value.get_name());
            else
                return ctx.out();
        }
        else
        {
            return QX_FMT_NS::format_to(ctx.out(), QX_STR_PREFIX(char_t, "{}"), value.get_name());
        }
    }
};
