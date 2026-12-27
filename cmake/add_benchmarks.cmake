macro(set_benchmark_options _target)
    if((CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "GNU") AND NOT WIN32)
        target_link_libraries(${_target} PRIVATE
            -pthread
            -lstdc++fs
        )
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        target_compile_options(${_target} PRIVATE
            /bigobj
        )
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        # header-only library: polymorphic classes cannot have an out-of-line key function (Itanium ABI only)
        target_compile_options(${_target} PRIVATE -Wno-weak-vtables)
    endif()
endmacro()

macro(add_benchmarks
    # a folder in VS where this benchmark should be placed
    _ide_folder
    # benchmark cpps search pattern
    _glob_recurse_pattern
)
    option(GENERATE_BENCHMARKS "Generate benchmarks projects? Enabling this requires benchmark" OFF)

    if (GENERATE_BENCHMARKS)
        if(QX_DEPENDENCIES_BUILD_DIR)
            find_package(benchmark REQUIRED CONFIG PATHS
                "${EXTERNAL_FOLDER}/benchmark/${QX_DEPENDENCIES_BUILD_DIR}" NO_DEFAULT_PATH)
        else()
            find_package(benchmark REQUIRED CONFIG PATHS
                "${EXTERNAL_FOLDER}/benchmark/build"
                "${CMAKE_CURRENT_SOURCE_DIR}/../benchmark/build"
            )
        endif()

        set_target_properties(benchmark::benchmark benchmark::benchmark_main PROPERTIES
            MAP_IMPORTED_CONFIG_RELWITHDEBINFO Release
            MAP_IMPORTED_CONFIG_MINSIZEREL Release
        )

        file(GLOB_RECURSE BENCHMARKS_SRC_FILES "${_glob_recurse_pattern}")

        # from list of files we'll create benchmarks name.bench.cpp -> name
        foreach(_file ${BENCHMARKS_SRC_FILES})
            get_filename_component(_target ${_file} NAME_WE)
            set(_target "${_target}.bench")

            add_executable("${_target}" ${_file} ${PVSCONFIG_FILE})

            target_include_directories(${_target} PRIVATE
                ${BENCHMARK_INCLUDE_DIR}
                ${GLM_INCLUDE_DIRS}
                ${FMT_INCLUDE_DIRS}
               "${CMAKE_CURRENT_LIST_DIR}/include/"
            )

            target_link_libraries(${_target} PRIVATE
                benchmark::benchmark
            )

            set_target_options(${_target} QX_EXCEPTIONS)
            set_benchmark_options(${_target})
            target_link_libraries(${_target} PRIVATE
                ${BENCHMARK_LIBRARIES}
            )


            if(${CMAKE_CXX_COMPILER_ID} STREQUAL MSVC)
                target_compile_options(${_target} PRIVATE
                    /wd4266
                )
                target_compile_options(${_target} PRIVATE
                    $<$<CONFIG:RelWithDebInfo>:/Ob2>
                )
            endif()

            set_target_properties (${_target} PROPERTIES
                FOLDER "${_ide_folder}"
            )
        endforeach()
    endif()
endmacro()
