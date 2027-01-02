cmake_minimum_required(VERSION 3.20)

project(mua1compiler
    VERSION 0.1.0
    DESCRIPTION "mua1 language compiler and CREDJXXXVII ROM tools"
    LANGUAGES CXX
)

add_executable(mua1v1Compiler
    mua1v1Compiler/mua1Compiler.cpp
    mua1v1Compiler/lexer.cpp
    mua1v1Compiler/parser.cpp
    mua1v1Compiler/compilerL1.cpp
    mua1v1Compiler/assemblerL3.cpp
    mua1v1Compiler/assemblerL2.cpp
    mua1v1Compiler/assemblerL1.cpp
    mua1v1Compiler/msa3_to_CREDJXXXVII.cpp
    mua1v1Compiler/cpu_spec.cpp
    mua1v1Compiler/toolbox.cpp
)

add_executable(CREDJXXXVII_to_mcfunction
    CREDJXXXVII_to_mcfunction/CREDJXXXVII_to_mcfunction.cpp
)

add_executable(golden_test
    tests/golden_test.cpp
)

foreach(target mua1v1Compiler CREDJXXXVII_to_mcfunction golden_test)
    target_compile_features(${target} PRIVATE cxx_std_20)

    if(MSVC)
        target_compile_options(${target} PRIVATE /utf-8)
    endif()

    if(WIN32)
        target_link_libraries(${target} PRIVATE comdlg32)
    endif()

    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )
endforeach()

add_custom_command(TARGET mua1v1Compiler POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/cpu_specs/credjxxxvii.ini
        $<TARGET_FILE_DIR:mua1v1Compiler>
)

enable_testing()
add_test(NAME golden_test COMMAND golden_test)

find_program(_clang_format NAMES clang-format)
find_program(_clang_tidy NAMES clang-tidy)

file(GLOB _format_files CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/mua1v1Compiler/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/mua1v1Compiler/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/CREDJXXXVII_to_mcfunction/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp"
)
file(GLOB _lint_files CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/mua1v1Compiler/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/CREDJXXXVII_to_mcfunction/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp"
)

if(_clang_format)
    add_custom_target(format
        COMMAND ${_clang_format} -i ${_format_files}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "clang-format で整形する"
    )
    add_custom_target(format-check
        COMMAND ${_clang_format} --dry-run --Werror ${_format_files}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "clang-format の差分を確認する"
    )
else()
    message(WARNING "clang-format が見つかりませんでした。format ターゲットは作りません。")
endif()

get_filename_component(_cl_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
get_filename_component(_cl_dir "${_cl_dir}" DIRECTORY)
get_filename_component(_cl_dir "${_cl_dir}" DIRECTORY)
get_filename_component(_msvc_root "${_cl_dir}" DIRECTORY)
set(_msvc_include "${_msvc_root}/include")
find_path(_sdk_um_dir
    NAMES windows.h
    HINTS "C:/Program Files (x86)/Windows Kits/10/Include/${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}"
    PATH_SUFFIXES um
    NO_DEFAULT_PATH
)
if(_sdk_um_dir)
    get_filename_component(_sdk_include "${_sdk_um_dir}" DIRECTORY)
endif()
if(_clang_tidy AND EXISTS "${_msvc_include}" AND _sdk_include)
    set(_tidy_flags
        --target=x86_64-pc-windows-msvc
        -std=c++20
        -fms-compatibility
        -fexceptions
        -DWIN32
        -D_WINDOWS
        -D_WIN64
        -D_MBCS
        -D_CRT_SECURE_NO_WARNINGS
        -I${CMAKE_CURRENT_SOURCE_DIR}/mua1v1Compiler
        -I${CMAKE_CURRENT_SOURCE_DIR}/CREDJXXXVII_to_mcfunction
        -I${CMAKE_CURRENT_SOURCE_DIR}/tests
        -I${_sdk_include}/ucrt
        -I${_sdk_include}/um
        -I${_sdk_include}/shared
        -I${_sdk_include}/winrt
        -I${_msvc_include}
    )
    add_custom_target(lint
        COMMAND ${_clang_tidy} ${_lint_files} -- ${_tidy_flags}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "clang-tidy で静的解析する"
    )
else()
    message(WARNING "clang-tidy または MSVC の include パスが見つかりませんでした。lint ターゲットは作りません。")
endif()

