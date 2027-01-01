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

# CPU仕様ファイルをコンパイラの実行ファイルの隣にコピーする
add_custom_command(TARGET mua1v1Compiler POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/mua1v1Compiler/cpu_spec.ini
        $<TARGET_FILE_DIR:mua1v1Compiler>
)

enable_testing()
add_test(NAME golden_test COMMAND golden_test)

