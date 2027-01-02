#pragma once

#include <string>
#include <vector>

// アセンブリ命令の型定義
#include "instruction.h"

// CPU仕様
#include "cpu_spec.h"

std::vector<std::string> lexer(std::vector<std::string>);

std::vector<instruction> compilerL1(std::vector<std::string>, std::string&);

std::vector<std::string> assemblerL1(std::vector<instruction>);

std::vector<instruction> assemblerL2(std::vector<allocated_instruction>);

std::vector<allocated_instruction> assemblerL3(std::vector<instruction>);

std::vector<std::string> msa3_to_CREDJXXXVII(std::vector<std::string>);


// stringがintに変換可能ならtrueを返す
bool string_to_int_check(std::string);

// 0~15を0~Fに変換する
std::string four_bit_DEC_to_HEX(std::string);
