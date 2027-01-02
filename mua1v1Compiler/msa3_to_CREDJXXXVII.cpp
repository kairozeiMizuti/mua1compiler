// 0~Fのcsvで書かれたmsa3のプログラムをCREDJXXXVIIのROMの形式に合う形の0~Fのcsvファイルに変換します

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <array>
#include <sstream>
#include <stdexcept>

#include <windows.h>
#include <commdlg.h>

#include "Header.h"

// 0~Fを0000~1111に変換する
std::array<int, 4> four_bit_HEX_to_BIN(std::string hex)
{
    // 16進数1桁を10進数の値にする
    int value = -1;
    if (1 == hex.size())
    {
        if ('0' <= hex[0] && hex[0] <= '9')
        {
            value = hex[0] - '0';
        }
        else if ('A' <= hex[0] && hex[0] <= 'F')
        {
            value = hex[0] - 'A' + 10;
        }
    }
    if (-1 == value)
    {
        throw std::invalid_argument("4ビットの16進数として無効な値です。対象の値は " + hex + " です。");
    }
    // 上位ビットから順に1ビットずつ取り出す
    return std::array<int, 4> { (value >> 3) & 1, (value >> 2) & 1, (value >> 1) & 1, value & 1 };
}

// 0~Fの16進数2桁から2進数8桁に変換する
std::array<int, 8> one_byte_HEX_to_BIN(std::array<std::string, 2> hex)
{
    std::array<int, 4> hi = four_bit_HEX_to_BIN(hex[0]);
    std::array<int, 4> low = four_bit_HEX_to_BIN(hex[1]);
    std::array<int, 8> byte = { hi[0], hi[1], hi[2], hi[3], low[0], low[1], low[2], low[3] };
    return byte;
}


// メイン処理
std::vector<std::string> msa3_to_CREDJXXXVII(std::vector<std::string> input_data)
{
    // 新しいCSVに書き込む内容
    std::vector<std::string> output_data;
    output_data.push_back("0,0,0");
    output_data.push_back("+X,+Z");
    output_data.push_back("2,2,32");

    // 出力する命令部分の行数
    int output_line = input_data.size() / 2;
    if (1 == input_data.size() % 2)
    {
        output_line += 1;
    }

    // 変換中のROM1行分の情報
    std::array<int, 8> barrel = { 0, 0, 0, 0, 0, 0, 0, 0 };

    // msa3命令を1Byteずつ2進数に変換して樽の信号強度を計算する
    std::array<int, 8> one_byte_array = {};

    // CREDJXXXVIIのROM1行の形に変換したstring
    std::string rom_one_line;

    // msa3をCREDJXXXVIIのROM形式に変換する
    for (int i = 0; i < output_line; i++)
    {
        // 0始まりで偶数番目のmsa3命令をカンマで別要素の配列にする

        std::string instruction = input_data[i * 2];
        std::stringstream inst_stream(instruction);
        std::string value;
        std::vector<std::string> inst_vector;
        while (std::getline(inst_stream, value, ','))
        {
            inst_vector.push_back(value);
        }
        if (inst_vector.size() != 4 || instruction.back() == ',')
        {
            throw std::invalid_argument("機械語命令が無効です。");
        }

        // 0始まりで偶数番目のmsa3命令の上位8bitを barrel に書き込む

        one_byte_array = one_byte_HEX_to_BIN({ inst_vector[0], inst_vector[1] });
        barrel = one_byte_array;

        // 0始まりで偶数番目のmsa3命令の下位8bitを barrel に書き込む

        one_byte_array = one_byte_HEX_to_BIN({ inst_vector[2], inst_vector[3] });
        for (int j = 0; j < 8; j++)
        {
            barrel[j] += one_byte_array[j] * 2;
        }

        // 0始まりで奇数番目のmsa3命令をカンマで別要素の配列にする

        // 奇数番目の行が存在するか確認する
        if ((1 != input_data.size() % 2) || (output_line != i + 1))
        {
            std::string instruction = input_data[i * 2 + 1];
            std::stringstream inst_stream(instruction);
            std::string value;
            std::vector<std::string> inst_vector;
            while (std::getline(inst_stream, value, ','))
            {
                inst_vector.push_back(value);
            }
            if (inst_vector.size() != 4 || instruction.back() == ',')
            {
                throw std::invalid_argument("機械語命令が無効です。");
            }

            // 0始まりで奇数番目のmsa3命令の上位8bitを barrel に書き込む

            one_byte_array = one_byte_HEX_to_BIN({ inst_vector[0], inst_vector[1] });
            for (int j = 0; j < 8; j++)
            {
                barrel[j] += one_byte_array[j] * 4;
            }

            // 0始まりで奇数番目のmsa3命令の下位8bitを barrel に書き込む

            one_byte_array = one_byte_HEX_to_BIN({ inst_vector[2], inst_vector[3] });
            for (int j = 0; j < 8; j++)
            {
                barrel[j] += one_byte_array[j] * 8;
            }
        }

        // 変換結果をCSVとして出力する output_data に追加していく

        rom_one_line = "";
        for (int j = 0; j < 8; j++)
        {
            rom_one_line += four_bit_DEC_to_HEX(std::to_string(barrel[j]));
            // 最後のループではカンマを追加しない
            if (7 != j)
            {
                rom_one_line += ',';
            }
        }
        output_data.push_back(rom_one_line);
    }

    return output_data;
}
