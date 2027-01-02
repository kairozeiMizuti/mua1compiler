// アセンブリL2をアセンブリL1に変換するcppファイルです
// 命令とレジスタの配置を受け取り、ラベル以外を機械語にほぼ1対1で対応するアセンブリに変換します
// 出力はそのままAssemblerL1.cppに送れるような形になっています
// レジスタ15番地はレジスタ管理のメモリアクセス用に用意されています

#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <iterator>
#include <stdexcept>

#include "Header.h"

#include <iostream>

static std::string register_number(const register_file& registers, const std::string& variable)
{
    auto reg = std::find(registers.begin(), registers.end(), variable);
    if (reg == registers.end())
    {
        throw std::runtime_error("レジスタが割り当てられていない変数があります。対象の変数は " + variable + " です。");
    }
    return std::to_string(std::distance(registers.begin(), reg));
}

std::vector<instruction> assemblerL2(std::vector<allocated_instruction> assemblyL2)
{
    // 変換後のアセンブリL1を入れる
    std::vector<instruction> complete_assemblyL1 = {};

    // レジスタ管理のメモリアクセスに使用するレジスタの番地
    const std::string management_register = std::to_string(g_cpu_spec.register_management_number);

    // 変数番号-1はゼロレジスタを意味するので全てのレジスタの配列の先頭に-1を追加する
    // ゼロレジスタを含む15個のレジスタ的文件に組み立て直す
    for (int i = 0; i < assemblyL2.size(); i++)
    {
        if (assemblyL2[i].before_exe_reg.size() != g_cpu_spec.managed_register_count || assemblyL2[i].after_exe_reg.size() != g_cpu_spec.managed_register_count)
        {
            throw std::invalid_argument("レジスタの割り当て情報が無効です。");
        }
        check_instruction_size(assemblyL2[i].inst);
        // ゼロレジスタを先頭に挿入した15個のレジスタ文件を作る
        register_file before = assemblyL2[i].before_exe_reg;
        before.insert(before.begin(), "-1");
        register_file after = assemblyL2[i].after_exe_reg;
        after.insert(after.begin(), "-1");
        assemblyL2[i].before_exe_reg = before;
        assemblyL2[i].after_exe_reg = after;
    }

    // 変数番号が変化した場合は変数番号をメモリアドレスとしてメモリにアクセスしてレジスタの中身を書き換える

    for (int i = 0; i < assemblyL2.size(); i++)
    {
        // 命令のニーモニック
        const mnemonic op = assemblyL2[i].inst.op;

        // ラベルにジャンプした後メモリ読み出しが行われるようにするためにラベルだけここで追加する
        if (mnemonic::label == op)
        {
            complete_assemblyL1.push_back(assemblyL2[i].inst);
        }

        for (int j = 0; j < assemblyL2[i].before_exe_reg.size(); j++)
        {
            if (assemblyL2[i].before_exe_reg[j] != assemblyL2[i].after_exe_reg[j])
            {
                if ("" != assemblyL2[i].before_exe_reg[j])
                {
                    complete_assemblyL1.push_back({ mnemonic::imm, { management_register, assemblyL2[i].before_exe_reg[j] } });
                    complete_assemblyL1.push_back({ mnemonic::mem_store, { management_register, std::to_string(j) } });
                }
            }
        }
        // 別のレジスタに値を再読み込みする前に、退避する値をすべて保存する
        for (std::size_t j = 0; j < assemblyL2[i].after_exe_reg.size(); j++)
        {
            if (assemblyL2[i].before_exe_reg[j] != assemblyL2[i].after_exe_reg[j])
            {
                if ("" != assemblyL2[i].after_exe_reg[j])
                {
                    complete_assemblyL1.push_back({ mnemonic::imm, { management_register, assemblyL2[i].after_exe_reg[j] } });
                    complete_assemblyL1.push_back({ mnemonic::mem_load, { std::to_string(j), management_register } });
                }
            }
        }

        // 命令の変数をレジスタのアドレスに変換しながらcomplete_assemblyL1に追加していく

        // ダミー命令は追加しない
        if (mnemonic::dummy == op)
        {
            continue;
        }
        // ラベルは上で追加済み
        if (mnemonic::label == op)
        {
            continue;
        }

        // ニーモニックからエンコーディングを取り出す
        const instruction_encoding encoding = *instruction_encoding_of(op);

        // オペランドの役割ごとにレジスタ番号変換を適用しながら命令を組み立てる
        instruction converted;
        converted.op = op;
        const std::array<operand_role, 3> roles = { encoding.role1, encoding.role2, encoding.role3 };
        for (std::size_t j = 0; j < roles.size(); j++)
        {
            if (operand_role::none == roles[j])
            {
                continue;
            }
            // レジスタのオペランドはレジスタ番号に変換する
            if (operand_role::value == roles[j])
            {
                converted.operands[j] = assemblyL2[i].inst.operands[j];
            }
            else
            {
                converted.operands[j] = register_number(assemblyL2[i].after_exe_reg, assemblyL2[i].inst.operands[j]);
            }
        }
        complete_assemblyL1.push_back(converted);
    }

    /*	ジャンプ系の命令の場合は
		ジャンプアドレス用即値命令(ここで追加)
		条件用演算命令
		ジャンプ命令
		の順番になるようにして、途中でレジスタ管理のメモリアクセスなどが発生しないようにする*/

    for (int i = 0; i < complete_assemblyL1.size(); i++)
    {
        const mnemonic op = complete_assemblyL1[i].op;
        if (mnemonic::if_ == op)
        {
            // 条件用演算命令を入れる
            instruction calculation_inst;
            // 条件用演算命令を探しに行く
            for (int j = i - 1; j >= 0; j -= 2)
            {
                if (mnemonic::mem_store == complete_assemblyL1[j].op)
                {
                    continue;
                }
                else
                {
                    calculation_inst = complete_assemblyL1[j];
                    complete_assemblyL1.erase(complete_assemblyL1.begin() + j);
                    break;
                }
            }
            if (mnemonic::dummy == calculation_inst.op || mnemonic::sub != calculation_inst.op)
            {
                throw std::runtime_error("分岐命令の前に比較命令がありません。");
            }
            // 条件用演算命令をジャンプ命令の1つ前に配置しなおす
            complete_assemblyL1.insert(complete_assemblyL1.begin() + i - 1, calculation_inst);
            // ジャンプアドレス用即値命令を条件用演算命令の1つ前に追加する
            complete_assemblyL1.insert(complete_assemblyL1.begin() + i - 1, { mnemonic::imm, { management_register, "0" } });
            // 命令を追加した分iを調整する
            i += 1;
        }
        else if (mnemonic::jump == op)
        {
            // ジャンプアドレス用即値命令をjumpの1つ前に追加する
            complete_assemblyL1.insert(complete_assemblyL1.begin() + i, { mnemonic::imm, { management_register, "0" } });
            // 命令を追加した分iを調整する
            i += 1;
        }
    }


    std::cout << "ここからcomplete_assemblyL1の中身\n";
    for (const auto& inst : complete_assemblyL1)
    {
        const std::vector<std::string> strings = strings_from_instruction(inst);
        for (const auto& s : strings)
        {
            std::cout << s << " ";
        }
        std::cout << "\n";
    }
    std::cout << "\n";

    return complete_assemblyL1;
}