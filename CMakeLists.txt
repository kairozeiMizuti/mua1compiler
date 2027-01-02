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

file(GLOB _llvm_bins
    "$ENV{ProgramW6432}/Microsoft Visual Studio/2022/*/VC/Tools/Llvm/x64/bin"
    "C:/Program Files (x86)/Microsoft Visual Studio/2022/*/VC/Tools/Llvm/x64/bin"
)
list(SORT _llvm_bins COMPARE NATURAL ORDER DESCENDING)
set(_clang_format "")
set(_clang_tidy "")
if(_llvm_bins)
    list(GET _llvm_bins 0 _llvm_bin)
    find_program(_found_format NAMES clang-format HINTS "${_llvm_bin}" NO_DEFAULT_PATH)
    if(_found_format)
        set(_clang_format ${_found_format})
    endif()
    find_program(_found_tidy NAMES clang-tidy HINTS "${_llvm_bin}" NO_DEFAULT_PATH)
    if(_found_tidy)
        set(_clang_tidy ${_found_tidy})
    endif()
endif()
if(NOT _clang_format)
    find_program(_found_format2 NAMES clang-format)
    if(_found_format2)
        set(_clang_format ${_found_format2})
    endif()
endif()
if(NOT _clang_tidy)
    find_program(_found_tidy2 NAMES clang-tidy)
    if(_found_tidy2)
        set(_clang_tidy ${_found_tidy2})
    endif()
endif()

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

file(GLOB _msvc_includes
    "$ENV{ProgramW6432}/Microsoft Visual Studio/2022/*/VC/Tools/MSVC/*/include"
)
list(SORT _msvc_includes COMPARE NATURAL ORDER DESCENDING)
file(GLOB _sdk_includes
    "C:/Program Files (x86)/Windows Kits/10/Include/*"
)
list(SORT _sdk_includes COMPARE NATURAL ORDER DESCENDING)
if(_clang_tidy AND _msvc_includes AND _sdk_includes)
    list(GET _msvc_includes 0 _msvc_include)
    list(GET _sdk_includes 0 _sdk_include)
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

