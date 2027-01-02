// アセンブリL1をCREDJXXXVIIの機械語(msa3)16進数に変換するcppファイルです
// msa3とほぼ1対1で対応するアセンブリを16進数に変換します(ラベルをROMの物理アドレスに置き換えます)
// 出力はそのままmsa3_to_CREDJXXXVII.cppに送れるような形になっています

#include <string>
#include <vector>
#include <array>
#include <stdexcept>

#include "Header.h"

#include <iostream>

struct label_ROMaddress
{
    // ラベル番号
    std::string label = "";
    // ROMアドレス
    int ROMaddress = 0;
};

std::vector<std::string> assemblerL1(std::vector<instruction> assemblyL1)
{
    // 変換後のmsa3を入れる
    std::vector<std::string> complete_msa3 = {};

    // msa3_to_CREDJXXXVII.cppに送る形にする前のmsa3
    std::vector<std::array<std::string, 4>> before_msa3 = {};

    // ラベルの番号と物理的なROMアドレスの対応表
    std::vector<label_ROMaddress> label_ROMaddress_list = {};

    // ジャンプアドレス用のレジスタの番地
    const std::string management_register = std::to_string(g_cpu_spec.register_management_number);

    // assemblyL1からラベルだけ分離して before_msa3に入れる
    for (int i = 0; i < assemblyL1.size(); i++)
    {
        check_instruction_size(assemblyL1[i]);
        // 命令のニーモニック
        const mnemonic op = assemblyL1[i].op;

        // ラベルはラベルの対応表に登録する
        if (mnemonic::label == op)
        {
            label_ROMaddress_list.push_back({ assemblyL1[i].operands[0], static_cast<int>(before_msa3.size()) });
        }
        // ダミー命令はL2で除去されているためここには来ない
        else if (mnemonic::dummy == op)
        {
            throw std::invalid_argument("無効な命令です。対象の命令は " + mnemonic_to_string(op) + " です。");
        }
        // ニーモニックからエンコーディングを取り出し、エンコーディングごとにmsa3を作る
        else
        {
            const instruction_encoding encoding = *instruction_encoding_of(op);

            // 即値命令の即値は2番目のオペランドから取り出す
            const int immediate = mnemonic::imm == op ? std::stoi(assemblyL1[i].operands[1]) : 0;
            // if命令の分岐条件は1番目のオペランドから取り出す
            const std::optional<branch_condition> condition = mnemonic::if_ == op ? branch_condition_from_string(assemblyL1[i].operands[0]) : std::nullopt;
            if (mnemonic::if_ == op && !condition)
            {
                throw std::invalid_argument("分岐条件が無効です。");
            }

            // msa3のスロットごとに入れるものをエンコーディングから取り出す
            const std::array<msa3_slot, 3> slots = { encoding.slot1, encoding.slot2, encoding.slot3 };
            std::array<std::string, 4> msa3_instruction = { msa3_opcode_to_string(encoding.opcode), "", "", "" };
            for (std::size_t j = 0; j < slots.size(); j++)
            {
                switch (slots[j])
                {
                    case msa3_slot::zero:
                        msa3_instruction[j + 1] = "0";
                        break;
                    case msa3_slot::operand1:
                        msa3_instruction[j + 1] = assemblyL1[i].operands[0];
                        break;
                    case msa3_slot::operand2:
                        msa3_instruction[j + 1] = assemblyL1[i].operands[1];
                        break;
                    case msa3_slot::operand3:
                        msa3_instruction[j + 1] = assemblyL1[i].operands[2];
                        break;
                    case msa3_slot::eight:
                        msa3_instruction[j + 1] = "8";
                        break;
                    case msa3_slot::branch:
                        msa3_instruction[j + 1] = branch_condition_to_msa3(*condition);
                        break;
                    case msa3_slot::immediate_upper:
                        msa3_instruction[j + 1] = std::to_string(immediate / 16);
                        break;
                    case msa3_slot::immediate_lower:
                        msa3_instruction[j + 1] = std::to_string(immediate % 16);
                        break;
                    case msa3_slot::empty:
                        msa3_instruction[j + 1] = "";
                        break;
                }
            }
            before_msa3.push_back(msa3_instruction);
        }
        if (static_cast<int>(before_msa3.size()) > g_cpu_spec.rom_instruction_count)
        {
            throw std::out_of_range("プログラムのサイズがROMのアドレス空間（" + std::to_string(g_cpu_spec.rom_instruction_count) + "命令）を超えています。");
        }
    }

    // before_msa3のジャンプ系の命令のラベルを物理アドレスに変換する
    for (int i = 0; i < before_msa3.size(); i++)
    {
        if ("" == before_msa3[i][3]) // ジャンプ系の命令だけアドレスではなくラベルなので4つめの要素が空("")
        {
            for (int j = 0; j < label_ROMaddress_list.size(); j++) // ラベルとアドレスの対応表から目的のラベルのアドレスを取り出す
            {
                if (before_msa3[i][2] == label_ROMaddress_list[j].label)
                {
                    // if命令の2つ手前にあるジャンプアドレス用即値命令にアドレスを入れる
                    // jump命令は1つ手前にあるジャンプアドレス用即値命令にアドレスを入れる
                    const int address = label_ROMaddress_list[j].ROMaddress;
                    const int imm = i - ("8" == before_msa3[i][1] ? 1 : 2);
                    if (imm < 0 || "8" != before_msa3[imm][0] || management_register != before_msa3[imm][1] ||
                        address >= static_cast<int>(before_msa3.size()))
                    {
                        throw std::invalid_argument("ジャンプ先のアドレスまたはアドレスの読み込み命令が無効です。");
                    }
                    // ジャンプアドレスの下位は即値命令でレジスタ管理のレジスタに入れ、上位は分岐命令のオペランドに入れる
                    before_msa3[i][2] = std::to_string(address / (1 << g_cpu_spec.data_width_bits));
                    before_msa3[i][3] = management_register; // ジャンプアドレス用のレジスタにはレジスタ管理のレジスタを使用
                    const int address_low = address % (1 << g_cpu_spec.data_width_bits);
                    before_msa3[imm][2] = std::to_string(address_low / 16);
                    before_msa3[imm][3] = std::to_string(address_low % 16);
                    break;
                }
            }
            if (before_msa3[i][3].empty())
            {
                throw std::invalid_argument("ジャンプ先のラベルが見つかりませんでした。");
            }
        }
    }

    // before_msa3の0~15を0~Fに変換するなどして complete_msa3に保存し結果をreturnする
    for (int i = 0; i < before_msa3.size(); i++)
    {
        complete_msa3.push_back(
            four_bit_DEC_to_HEX(before_msa3[i][0]) + "," +
            four_bit_DEC_to_HEX(before_msa3[i][1]) + "," +
            four_bit_DEC_to_HEX(before_msa3[i][2]) + "," +
            four_bit_DEC_to_HEX(before_msa3[i][3]));
    }

    std::cout << "ここからcomplete_msa3の中身\n";
    for (int i = 0; i < complete_msa3.size(); i++)
    {
        std::cout << complete_msa3[i] + "\n";
    }
    std::cout << "\n";

    return complete_msa3;
}