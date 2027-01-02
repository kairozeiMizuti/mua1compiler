#pragma once

#include <string>
#include <vector>
#include <stdexcept>

#ifndef HEADER_H
#define HEADER_H

std::vector<std::string> lexer(std::vector<std::string>);

std::vector<std::string> assembler(std::vector<std::vector<std::string>>);


std::vector<std::vector<std::string>> compilerL1(std::vector<std::string>, std::string&);


inline void check_instruction_size(const std::vector<std::string>&);

std::vector<std::string> assemblerL1(std::vector<std::vector<std::string>>);

std::vector<std::vector<std::string>> assemblerL2(std::vector<std::vector<std::vector<std::string>>>);

std::vector<std::vector<std::vector<std::string>>> assemblerL3(std::vector<std::vector<std::string>>);

std::vector<std::string> msa3_to_CREDJXXXVII(std::vector<std::string>);


// stringがintに変換可能ならtrueを返す
bool string_to_int_check(std::string);

// 0~15を0~Fに変換する
std::string four_bit_DEC_to_HEX(std::string);

#endif