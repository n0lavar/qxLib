/**

    @file      transparent_string_hash.h
    @author    Khrapov
    @date      28.12.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/containers/string/string_view.h>

#include <functional>

namespace qx
{

/**

    @struct  transparent_string_hash
    @brief   Hash of strings for finding them by string views without creating a string
    @details Must be used with a transparent comparison:
             std::unordered_map<string, T, transparent_string_hash, std::equal_to<>>
    @author  Khrapov
    @date    28.12.2026

**/
struct transparent_string_hash : std::hash<string_view>
{
    using is_transparent = void;
};

} // namespace qx
