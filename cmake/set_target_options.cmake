function(add_compile_options_for_configs _target _configs _options)
    foreach(config IN LISTS _configs)
        foreach(option IN LISTS _options)
            target_compile_options(${_target} PRIVATE
                $<$<CONFIG:${config}>:${option}>
            )
        endforeach()
    endforeach()
endfunction()

# Set the compiler and linker options of a target
#   QX_EXCEPTIONS - enable the exceptions, they are disabled by default
function(set_target_options _target)
    cmake_parse_arguments(PARSE_ARGV 1 _arg "QX_EXCEPTIONS" "" "")
    if(_arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "Options of ${_target}: unknown arguments '${_arg_UNPARSED_ARGUMENTS}'")
    endif()

    # MSVC-like compilers disable the exceptions by default, the others enable them
    if(MSVC AND _arg_QX_EXCEPTIONS)
        target_compile_options(${_target} PRIVATE /EHsc)
    elseif(NOT MSVC AND NOT _arg_QX_EXCEPTIONS)
        target_compile_options(${_target} PRIVATE -fno-exceptions)
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "GNU")

        # enable all warnings: MSVC-like clang-cl maps -Wall to -Weverything, plain clang needs it explicitly, GCC has no -Weverything
        if(MSVC)
            target_compile_options(${_target} PRIVATE -Wall)
        elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            target_compile_options(${_target} PRIVATE -Weverything)
        else()
            target_compile_options(${_target} PRIVATE -Wall -Wextra)
        endif()

        target_compile_options(${_target} PRIVATE
            # treat warnings as errors
            -Werror

            -Wno-switch # 4061, 4062 - enumerator in switch of enum is not explicitly handled
            -Wno-unused-parameter # 4100 - unreferenced formal parameter
            -Wno-unused-variable # 4101 - unreferenced local variable
            -Wno-overloaded-virtual # 4264, 4266 - no override available for virtual member function
            -Wno-padded # 4324, 4820 - structure was padded
            -Wno-sign-conversion # 4365 - signed/unsigned mismatch
            -Wno-sign-compare # 4365 - signed/unsigned mismatch
            -Wno-unused-value # 4554 - expression result not used
            -Wno-unreachable-code # 4702 - unreachable code
            -Wno-deprecated-declarations # 4996 - deprecated declaration used
            -Wno-missing-braces # 5246 - initialization of a subobject should be wrapped in braces
            -Wno-implicit-fallthrough # 5262 - implicit fall-through occurs here
            -Wno-unused-const-variable # 5264 - 'const' variable is not used
            -Wno-switch-default # a forced 'default' in enum switches disables -Wswitch-enum reporting new enumerators, so it cannot be both safe and satisfied
            -Wno-switch-enum # 'switch + defensive default' is the project convention (see -Wno-switch-default), so enumerating every enumerator is neither wanted nor feasible (partial key dispatch)

            $<$<CONFIG:Debug>:-D_DEBUG>
            $<$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>,$<CONFIG:MinSizeRel>>:-DNDEBUG>
        )

        # disable the following warnings for the Debug and RelWithDebInfo configurations
        set(NON_DEBUG_WARNINGS
            -Wno-unused-but-set-variable # 4189 - local variable is initialized but not referenced
            -Wno-unused-function # 4505 - unreferenced local function has been removed
        )

        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            target_compile_options(${_target} PRIVATE
                -Wno-unknown-warning-option # older clang versions (CI clang 20) do not know some of the warnings disabled here
                -Wno-inconsistent-missing-override # 4265 - 'function' should have an 'override' specifier
                -Wno-microsoft-template-shadow # 4456 - 'identifier' is shadowed by a template parameter
                -Wno-unsafe-buffer-usage # clang-p2996 f17c8d6 crashes with an access violation on this analysis (assert/logger tests)
                -Wno-global-constructors # namespace scope objects with non-trivial constructors: gtest/benchmark registration and the engine's static registries
                -Wno-exit-time-destructors # their destruction is deliberate too: singletons destroyed in the reverse order of creation and per-module type registries
                -Wno-logical-op-parentheses # && binds tighter than || always, mixed operators without parentheses are unambiguous and readable
                -Wno-covered-switch-default # defensive 'default' for out-of-range enum values read from files is intentional (GL converters)
                -Wno-missing-designated-field-initializers # omitting fields in designated initializers is deliberate 'empty = absent' style (empty formatter/payload/children), defaults are meaningful
                -Wno-ctad-maybe-unsupported # CTAD for std locks is the project style; libstdc++ does not mark them as CTAD-ready

                # clang-specific compat family has no MSVC counterpart
                -Wno-c++98-compat-pedantic
                -Wno-c++20-compat
                -Wno-c++20-extensions

                # clang's comment parser does not understand the project's Doxygen usage: @struct on class templates, @tparam on concepts
                -Wno-documentation
                # Doxygen ALIASES commands (@complexity etc.) are valid for the docs, but clang knows nothing about them
                -Wno-documentation-unknown-command
            )

            list(APPEND NON_DEBUG_WARNINGS
                -Wno-unused-lambda-capture # 5233 - explicit lambda capture is not used
            )
        else()
            target_compile_options(${_target} PRIVATE
                -Wno-parentheses # GCC counterpart of clang's -Wno-logical-op-parentheses
                -Wno-missing-field-initializers # GCC counterpart of clang's -Wno-missing-designated-field-initializers
            )
        endif()

        add_compile_options_for_configs(${_target} "Debug;RelWithDebInfo" "${NON_DEBUG_WARNINGS}")

    elseif(${CMAKE_CXX_COMPILER_ID} STREQUAL MSVC)

        string(REGEX REPLACE "bin/.+" "include" MSVC_INCLUDE_PATH ${CMAKE_CXX_COMPILER})

        target_compile_options(${_target} PRIVATE
            # MSVC requires it for __VA_OPT__, despite being C++20 feature
            /Zc:preprocessor

            # sources are UTF-8 without BOM
            /utf-8

            # enable all warnings and treat them as errors
            /Wall /WX
            # ignore all MSVC headers warnings
            /external:I"${MSVC_INCLUDE_PATH}" /external:W0
            # ignore trash or too pedantic warnings
            /wd4061 # enumerator 'identifier' in switch of enum 'enumeration' is not explicitly handled by a case label
            /wd4062 # enumerator 'identifier' in switch of enum 'enumeration' is not handled
            /wd4100 # 'identifier' : unreferenced formal parameter
            /wd4101 # 'identifier' : unreferenced local variable
            /wd4263 # 'function' : member function does not override any base class virtual member function
            /wd4264 # 'virtual_function' : no override available for virtual member function from base 'class'; function is hidden
            /wd4266 # 'function' : no override available for virtual member function from base 'type'; function is hidden
            /wd4324 # 'structname': structure was padded due to alignment specifier
            /wd4355 # 'this' : used in base member initializer list
            /wd4365 # 'action' : conversion from 'type_1' to 'type_2', signed/unsigned mismatch: MVSC headers warnings
            /wd4514 # 'function' : unreferenced inline function has been removed
            /wd4599 # 'flag path': command line argument number number does not match precompiled header: conflict with /external:I path which leads to the broken "edit and continue"
            /wd4623 # 'derived class' : default constructor was implicitly defined as deleted because a base class default constructor is inaccessible or deleted
            /wd4625 # 'type': move assignment operator was implicitly defined as deleted
            /wd4626 # 'derived class' : assignment operator was implicitly defined as deleted because a base class assignment operator is inaccessible or deleted
            /wd4702 # unreachable code
            /wd4710 # 'function' : function not inlined
            /wd4711 # 'function' selected for inline expansion. Inlining is performed at the compiler's discretion
            /wd4820 # 'bytes' bytes padding added after construct 'member_name'
            /wd4868 # 'file(line_number)' compiler may not enforce left-to-right evaluation order in braced initializer list
            /wd5026 # 'type': move constructor was implicitly defined as deleted
            /wd5027 # 'type': move assignment operator was implicitly defined as deleted
            /wd5045 # Compiler will insert Spectre mitigation for memory load if /Qspectre switch specified
            /wd5246 # 'member': the initialization of a subobject should be wrapped in braces
            /wd5262 # 'implicit fall-through occurs here; are you missing a break statement? Use [[fallthrough]] when a break statement is intentionally omitted between cases
            /wd5264 # 'variable-name': 'const' variable is not used

            $<$<CONFIG:Debug>: /ZI /D_DEBUG /bigobj>
            $<$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>,$<CONFIG:MinSizeRel>>: /DNDEBUG>
        )

        # disable the following warnings for the Debug configuration
        set(NON_DEBUG_WARNINGS
            /wd4127 # conditional expression is constant
            /wd4189 # 'variable' : local variable is initialized but not referenced
            /wd4505 # 'function' : unreferenced local function has been removed
            /wd5233 # explicit lambda capture 'identifier' is not used
        )
        add_compile_options_for_configs(${_target} "Debug;RelWithDebInfo" "${NON_DEBUG_WARNINGS}")

        target_link_options(${_target} PRIVATE
            $<$<CONFIG:Release>: /NODEFAULTLIB:LIBCMTD>
            $<$<CONFIG:Debug>: /INCREMENTAL>
            "/ignore:4098" # defaultlib 'library' conflicts with use of other libs; use /NODEFAULTLIB:library
            "/ignore:4099" # PDB 'filename' was not found with 'object/library' or at 'path'; linking object as if no debug info
        )

        target_compile_definitions(${_target} PRIVATE
            _CRT_SECURE_NO_WARNINGS
        )

    endif()

    target_compile_definitions(${_target} PRIVATE
        $<$<CONFIG:Debug>:          QX_DEBUG=1 QX_RELEASE=0 QX_REL_WITH_DEBUG_INFO=0 QX_MIN_SIZE_RELEASE=0>
        $<$<CONFIG:Release>:        QX_DEBUG=0 QX_RELEASE=1 QX_REL_WITH_DEBUG_INFO=0 QX_MIN_SIZE_RELEASE=0>
        $<$<CONFIG:RelWithDebInfo>: QX_DEBUG=0 QX_RELEASE=0 QX_REL_WITH_DEBUG_INFO=1 QX_MIN_SIZE_RELEASE=0>
        $<$<CONFIG:MinSizeRel>:     QX_DEBUG=0 QX_RELEASE=0 QX_REL_WITH_DEBUG_INFO=0 QX_MIN_SIZE_RELEASE=1>
    )

    target_compile_features(${_target} PRIVATE
        cxx_std_23
    )

    set_target_properties(${_target} PROPERTIES
        LINKER_LANGUAGE CXX
    )

    if(CMAKE_GENERATOR MATCHES "Visual Studio")
        set_target_properties(${_target} PROPERTIES
            VS_GLOBAL_UseMultiToolTask true
        )
    endif()

endfunction()
