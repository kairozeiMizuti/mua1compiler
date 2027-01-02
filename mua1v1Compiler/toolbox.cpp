// 色んなcppファイルで使うと思う関数をまとめた道具箱
// 各cppファイルで関数名が被るとまずいらしいから、各ファイルで使いそうな関数をここに書く

#include <string>
#include <stdexcept>

#include "Header.h"

// stringがintに変換可能ならtrueを返す
bool string_to_int_check(std::string str)
{
    try {
        std::size_t pos = 0;
        std::stoi(str, &pos);
        return pos == str.size();
    }
    catch (const std::invalid_argument& e) {
        return false;
    }
    catch (const std::out_of_range& e) {
        return false;
    }
}

// 0~15を0~Fに変換する
std::string four_bit_DEC_to_HEX(std::string dec)
{
    if ("0" == dec)
    {
        return "0";
    }
    else if ("1" == dec)
    {
        return "1";
    }
    else if ("2" == dec)
    {
        return "2";
    }
    else if ("3" == dec)
    {
        return "3";
    }
    else if ("4" == dec)
    {
        return "4";
    }
    else if ("5" == dec)
    {
        return "5";
    }
    else if ("6" == dec)
    {
        return "6";
    }
    else if ("7" == dec)
    {
        return "7";
    }
    else if ("8" == dec)
    {
        return "8";
    }
    else if ("9" == dec)
    {
        return "9";
    }
    else if ("10" == dec)
    {
        return "A";
    }
    else if ("11" == dec)
    {
        return "B";
    }
    else if ("12" == dec)
    {
        return "C";
    }
    else if ("13" == dec)
    {
        return "D";
    }
    else if ("14" == dec)
    {
        return "E";
    }
    else if ("15" == dec)
    {
        return "F";
    }
    throw std::invalid_argument("4ビットの10進数として無効な値です。対象の値は " + dec + " です。");
}

inline void check_instruction_size(const std::vector<std::string>& instruction)
{
    if (instruction.empty())
    {
        throw std::invalid_argument("命令が空です。");
    }
    const auto& op = instruction[0];
    std::size_t required = 3;
    if ("add" == op || "nand" == op || "sub" == op || "mul" == op || "div" == op || "mod" == op)
    {
        required = 4;
    }
    else if ("label" == op || "jump" == op)
    {
        required = 2;
    }
    else if ("halt" == op || "dummy" == op)
    {
        required = 1;
    }
    if (instruction.size() < required)
    {
        throw std::invalid_argument("オペランドが不足しています。対象の命令は " + op + " です。");
    }
}