/**

    @file      layered_configs_manager.h
    @author    Khrapov
    @date      12.05.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#pragma once

#include <qx/algo/contains.h>
#include <qx/algo/sort.h>
#include <qx/containers/string/string_converters.h>
#include <qx/logger/logger.h>
#include <qx/macros/config.h>
#include <qx/patterns/singleton.h>

#include <any>
#include <expected>
#include <functional>
#include <map>
#include <unordered_map>

namespace qx
{

namespace details
{

struct layered_config_variable_data
{
    string_view svEnvName;
    string_view svFullCommandLineName;
    string_view svShortCommandLineName;

    string_view svGroupName;
    string_view svDescription;
    bool        bRequired = false;

    std::optional<std::any> (*pStringToT)(string_view svData) = nullptr;
    string (*pTToString)(const std::any& data)                = nullptr;
    string_view svTypeName;
};

} // namespace details

/**
    @brief Public variable metadata for enumeration and help; views refer to registered static names.
**/
struct layered_config_variable_info
{
    string_view svName;
    string_view svDescription;
    string_view svTypeName;
    string_view svGroupName;
};

/**

    @class   layered_configs_manager
    @brief   A singleton that manages layered configuration variables
    @details Doesn't support multithreading
    @author  Khrapov
    @date    17.05.2026

**/
class QX_API layered_configs_manager final : public singleton<layered_configs_manager>
{
    template<class T>
    friend class layered_config_variable;

public:
    /**
        @brief Errors returned when reading a registered variable.
    **/
    enum class get_error
    {
        unknown_variable,
        type_mismatch
    };

    /**
        @brief Errors returned when writing a variable; failed writes preserve the current value.
    **/
    enum class set_error
    {
        unknown_variable,
        type_mismatch,
        invalid_value
    };

public:
    /**
        @brief Set app description. It will be shown in help message.
        @param sAppDescription - app description
    **/
    void set_app_description(string sAppDescription) noexcept;

    /**
        @brief   Copy command line arguments, converting narrow input with to_string().
        @details Should be called once at the beginning of the app before the first parse().
                 Non-positive argc or null argv clears the command line arguments.
        @param   argc - number of command line arguments
        @param   argv - array of command line arguments
    **/
    void set_args(int argc, char* argv[]) noexcept;

    /**
        @brief   Show help message if "--help" or "-h" argument is present in command line arguments.
        @details Should be called after set_args().
        @return  - true if help message was shown. usually the app should exit after that
    **/
    bool show_help() const noexcept;

    /**
        @brief   Parse command line arguments, environment variables, and default values.
        @details Should be called after set_args() and before get()/set() of any variable.
                 You can call it multiple times during the app lifetime, for example, to load variables from different DLLs.
        @return  - true all required variables are present and have valid values
    **/
    bool parse() noexcept;

    /**
        @brief  Get variable value by runtime name.
        @tparam T             - type of variable
        @param  svRuntimeName - runtime name of variable
        @return               - value, or unknown_variable / type_mismatch error
    **/
    template<class T>
    std::expected<T, get_error> get(string_view svRuntimeName) const noexcept;

    /**
        @brief  Set variable value by runtime name. Only set if the variable type matches.
        @tparam T             - type of variable
        @param  svRuntimeName - runtime name of variable
        @param  value         - new variable value
        @return               - success, or unknown_variable / type_mismatch error
    **/
    template<class T>
    std::expected<void, set_error> set(string_view svRuntimeName, T value) noexcept;

    /**
        @brief   Read the current value without knowing its C++ type.
        @details The reference is valid until the stored value is removed or the manager is reset.
                 Setting or parsing values may change which value is current.
        @param   svRuntimeName - registered runtime name, matched exactly
        @return                - reference to the stored value, or unknown_variable error
    **/
    std::expected<std::reference_wrapper<const std::any>, get_error> get(string_view svRuntimeName) const noexcept;

    /**
        @brief Set a type-erased value using the variable's exact registered C++ type.
        @param svRuntimeName - registered runtime name
        @param value         - owned value; a mismatched type leaves the variable unchanged
        @return              - success, or unknown_variable / type_mismatch error
    **/
    std::expected<void, set_error> set(string_view svRuntimeName, std::any value) noexcept;

    /**
        @brief  Read a value through its registered string formatter without knowing its C++ type.
        @param  svRuntimeName - registered runtime name, matched exactly
        @return               - owned string for the current value or default, or unknown_variable error
    **/
    std::expected<string, get_error> get_string(string_view svRuntimeName) const noexcept;

    /**
        @brief   Set a variable from text using its existing registered parser.
        @details Every registered variable is writable. Conversion rules match environment and command-line
                 parsing. On success this uses the same runtime storage as set<T>(); no file is written.
                 Failure leaves the previous value unchanged. Call only on the manager's owning thread.
        @param  svRuntimeName - registered runtime name, matched exactly
        @param  svValue       - text to convert to the variable's declared type
        @return               - success, or unknown_variable / invalid_value error
    **/
    std::expected<void, set_error> set_string(string_view svRuntimeName, string_view svValue) noexcept;

    /**
        @brief  Enumerate registered variables without exposing converters or stored values.
        @return - metadata sorted by runtime name; views retain the registered names' and descriptions' lifetime
    **/
    std::vector<layered_config_variable_info> get_variables() const noexcept;

    /**
        @brief Clear all variables and command line arguments. You should call parse() after that to set variables again.
    **/
    void reset() noexcept;

private:
    /**
        @brief  Add a variable to the manager. Called from variables
        @tparam T             - type of variable
        @param  svRuntimeName - runtime name of variable
        @param  data          - information about variable
        @param  defaultValue  - default variable value
    **/
    template<class T>
    void add_variable(
        string_view                                  svRuntimeName,
        const details::layered_config_variable_data& data,
        T                                            defaultValue) noexcept;

    /**
        @brief Remove a variable with all its values from the manager. Called from variables
        @param svRuntimeName - runtime name of variable
    **/
    void remove_variable(string_view svRuntimeName) noexcept;

private:
    string              m_sAppDescription;
    std::vector<string> m_Args;

    std::unordered_map<string_view, details::layered_config_variable_data> m_VariableData;
    std::unordered_map<string_view, std::any>                              m_DefaultVariables;
    std::unordered_map<string_view, std::any>                              m_Variables;
};

} // namespace qx

#include <qx/layered_config/layered_configs_manager.inl>
