// アセンブリL3をアセンブリL2に変換するcppファイルです
// 変数をどのレジスタに割り当てるか決定します
// 出力はそのままassemblerL2.cppに送れるような形になっています
// 元々assemblerL2だったのをL3にしたためその名残が残っています(レジスタ割り当て決定とメモリアクセスを分離するため)
// CPUのレジスタの総数からレジスタ管理のメモリアクセスに使用される1つを引いた数が、このアセンブラL3が管理するレジスタの数

#include <string>
#include <vector>
#include <algorithm>
#include <iterator>
#include <stdexcept>

#include "Header.h"

#include <iostream>

// 空のレジスタ内容を作る
static register_file empty_registers()
{
    return register_file(g_cpu_spec.managed_register_count, "");
}

struct assemblyL2_block
{
    // ブロックが対応するラベル(無ければ-1)
    int label = -1;
    // ブロックに分割されたコード本体
    std::vector<allocated_instruction> instruction = {};
    // このブロックに入る可能性があるブロック
    std::vector<int> in_block_num = {};
    // このブロックから行く可能性があるブロック
    std::vector<int> out_block_num = {};
};

struct frequently_used_registers
{
    // 変数番号
    std::vector<std::string> variable_number = {};
    // 変数の一致回数
    std::vector<int> register_match_count = {};
};

// エンコーディングから命令の役割を取り出す
// labelとダミー命令はエンコーディングを持たないためnoneを返す
static instruction_encoding encoding_of(mnemonic op)
{
    const std::optional<instruction_encoding> encoding = instruction_encoding_of(op);
    if (!encoding)
    {
        return instruction_encoding{
            .opcode = msa3_opcode::add,
            .role1 = operand_role::none,
            .role2 = operand_role::none,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::zero,
            .slot2 = msa3_slot::zero,
            .slot3 = msa3_slot::zero,
        };
    }
    return *encoding;
}

// オペランドの1番目を読み出しレジスタとして使う命令
static bool uses_first_read_operand(mnemonic op)
{
    return operand_role::read_register == encoding_of(op).role1;
}

// オペランドの1番目を書き込みレジスタとして使う命令
static bool uses_first_write_operand(mnemonic op)
{
    return operand_role::write_register == encoding_of(op).role1;
}

// オペランドの2番目を読み出しレジスタとして使う命令
static bool uses_second_read_operand(mnemonic op)
{
    return operand_role::read_register == encoding_of(op).role2;
}

// オペランドの3番目を読み出しレジスタとして使う命令
static bool uses_third_read_operand(mnemonic op)
{
    return operand_role::read_register == encoding_of(op).role3;
}

// 命令列をジャンプ系の命令とラベルの境界でブロックに分割する
static std::vector<assemblyL2_block> split_into_blocks(const std::vector<instruction>& assemblyL2)
{
    // ブロックに分割した内容を入れる
    std::vector<assemblyL2_block> asmL2_block_list = {};

    // 分割中のブロック
    assemblyL2_block asmL2_block = {};

    // 今のブロックのラベル
    int now_block_label = -1;

    // ジャンプ系の命令とラベルで別のブロックに分割する
    for (int i = 0; i < assemblyL2.size(); i++)
    {
        check_instruction_size(assemblyL2[i]);
        // ジャンプ系の命令はブロックの区切り
        const mnemonic op = assemblyL2[i].op;
        if (mnemonic::if_ == op || mnemonic::jump == op)
        {
            asmL2_block.instruction.push_back(allocated_instruction{ assemblyL2[i], empty_registers(), empty_registers() });
            asmL2_block.label = now_block_label;
            asmL2_block_list.push_back(asmL2_block);
            asmL2_block = {};
            now_block_label = -1;
        }
        else if (mnemonic::label == op)
        {
            if (0 != asmL2_block.instruction.size())
            {
                // ブロックの最後に空白の命令を用意して最後の命令の処理が完了した後にブロック移動のためのレジスタ管理が行われるようにする
                asmL2_block.instruction.push_back(allocated_instruction{ instruction{ mnemonic::dummy }, empty_registers(), empty_registers() });
                asmL2_block.label = now_block_label;
                asmL2_block_list.push_back(asmL2_block);
                asmL2_block = {};
            }
            asmL2_block.instruction.push_back(allocated_instruction{ assemblyL2[i], empty_registers(), empty_registers() });
            now_block_label = std::stoi(assemblyL2[i].operands[0]);
        }
        else
        {
            asmL2_block.instruction.push_back(allocated_instruction{ assemblyL2[i], empty_registers(), empty_registers() });
        }
    }
    if (0 != asmL2_block.instruction.size())
    {
        asmL2_block.label = now_block_label;
        asmL2_block_list.push_back(asmL2_block);
        asmL2_block = {};
    }

    return asmL2_block_list;
}

// ブロックの繋がりを調べる
// 各ブロックから行く可能性のあるブロックと来る可能性のあるブロックの番号を記録する
static void link_blocks(std::vector<assemblyL2_block>& asmL2_block_list)
{
    // 自分のブロックからどのブロックに移動する可能性があるか調べる
    for (int i = 0; i < asmL2_block_list.size(); i++)
    {
        // 今のブロックの最後の命令のニーモニック
        const mnemonic last_op = asmL2_block_list[i].instruction.back().inst.op;

        // 最初に入れる自分の次のブロック番号(次のブロックが存在しない場合は-1)
        int next_block_num = -1;
        if (i < asmL2_block_list.size() - 1 && mnemonic::jump != last_op)
        {
            asmL2_block_list[i].out_block_num.push_back(i + 1);
            next_block_num = i + 1;
        }
        if (mnemonic::if_ == last_op)
        {
            for (int j = 0; j < asmL2_block_list.size(); j++)
            {
                const mnemonic target_op = asmL2_block_list[j].instruction[0].inst.op;
                if (mnemonic::label == target_op &&
                    asmL2_block_list[i].instruction.back().inst.operands[1] == asmL2_block_list[j].instruction[0].inst.operands[0] &&
                    next_block_num != j)
                {
                    asmL2_block_list[i].out_block_num.push_back(j);
                }
            }
        }
        else if (mnemonic::jump == last_op)
        {
            for (int j = 0; j < asmL2_block_list.size(); j++)
            {
                const mnemonic target_op = asmL2_block_list[j].instruction[0].inst.op;
                if (mnemonic::label == target_op &&
                    asmL2_block_list[i].instruction.back().inst.operands[0] == asmL2_block_list[j].instruction[0].inst.operands[0] &&
                    next_block_num != j)
                {
                    asmL2_block_list[i].out_block_num.push_back(j);
                }
            }
        }
    }

    // どのブロックから自分のブロックに移動する可能性があるか調べる
    for (int i = 0; i < asmL2_block_list.size(); i++)
    {
        for (int j = 0; j < asmL2_block_list.size(); j++)
        {
            for (int k = 0; k < asmL2_block_list[j].out_block_num.size(); k++)
            {
                if (i == asmL2_block_list[j].out_block_num[k])
                {
                    asmL2_block_list[i].in_block_num.push_back(j);
                }
            }
        }
    }
}

// ブロック内のレジスタ割り当てを決定する
static void block_register_allocation_assemblerL3(assemblyL2_block& asmL2_block, double last_variable_maintain)
{
    // 1命令ずつ順番に命令とレジスタを見ていく

    for (int i = 0; i < asmL2_block.instruction.size(); i++)
    {
        // 命令の実行に必要な変数を調べる

        // 命令実行前のレジスタに必要な変数
        std::vector<std::string> before_required_variable = {};
        // 命令実行後のレジスタに必要な変数
        std::vector<std::string> after_required_variable = {};

        // 命令のニーモニック
        const mnemonic op = asmL2_block.instruction[i].inst.op;

        // オペランドの1番目を書き込みレジスタとして使う命令
        if (uses_first_write_operand(op))
        {
            if ("-1" != asmL2_block.instruction[i].inst.operands[0])
            {
                after_required_variable.push_back(asmL2_block.instruction[i].inst.operands[0]);
            }
        }
        // オペランドの1番目を読み出しレジスタとして使う命令
        if (uses_first_read_operand(op))
        {
            if ("-1" != asmL2_block.instruction[i].inst.operands[0])
            {
                before_required_variable.push_back(asmL2_block.instruction[i].inst.operands[0]);
            }
        }
        // オペランドの2番目を読み出しレジスタとして使う命令
        if (uses_second_read_operand(op))
        {
            if ("-1" != asmL2_block.instruction[i].inst.operands[1])
            {
                before_required_variable.push_back(asmL2_block.instruction[i].inst.operands[1]);
            }
        }
        // オペランドの3番目を読み出しレジスタとして使う命令
        if (uses_third_read_operand(op))
        {
            if ("-1" != asmL2_block.instruction[i].inst.operands[2])
            {
                before_required_variable.push_back(asmL2_block.instruction[i].inst.operands[2]);
            }
        }

        /*	各レジスタの優先度を計算する
			各レジスタは次使用されるまでの期間が長いほど優先数値が大きくなる

			最後に残っていてほしい変数だった場合は処理が優先数値を下げる処理が加えられる
			優先数値から引く値 = ( 現在のブロック内命令行目 * 2 - ブロック全体の命令行数 ) * 適用具合
			優先数値から引く値が正の数になった場合のみ引く
			適用具合が1の場合、ブロック内のコードの後半から動作し始め、最後の命令では優先数値が0になる
			適用具合が1の場合は最後に残る変数を必ず守るため、
			少しずつ適用して最初は最後の変数が変化するようにすることで、
			最後の変数と最初の変数の組み合わせが最適化されることを祈っている*/

        // 各レジスタの優先数値を入れる
        std::vector<double> register_priority(g_cpu_spec.managed_register_count);
        for (std::size_t j = 0; j < register_priority.size(); j++)
        {
            register_priority[j] = static_cast<double>(asmL2_block.instruction.size());
        }

        // この後の命令を見て優先度を調べる

        for (int j = static_cast<int>(asmL2_block.instruction.size()) - 1; j >= i; j--)
        {
            // 命令で使用する変数を調べる

            // 命令で使用する変数
            std::vector<std::string> use_variable = {};

            // 命令のニーモニック
            const mnemonic op = asmL2_block.instruction[j].inst.op;

            // オペランドの1番目を書き込みレジスタとして使う命令
            if (uses_first_write_operand(op))
            {
                use_variable.push_back(asmL2_block.instruction[j].inst.operands[0]);
            }
            // オペランドの1番目を読み出しレジスタとして使う命令
            if (uses_first_read_operand(op))
            {
                use_variable.push_back(asmL2_block.instruction[j].inst.operands[0]);
            }
            // オペランドの2番目を読み出しレジスタとして使う命令
            if (uses_second_read_operand(op))
            {
                use_variable.push_back(asmL2_block.instruction[j].inst.operands[1]);
            }
            // オペランドの3番目を読み出しレジスタとして使う命令
            if (uses_third_read_operand(op))
            {
                use_variable.push_back(asmL2_block.instruction[j].inst.operands[2]);
            }

            // 今のレジスタと一致している場所があれば優先数値を更新する

            for (int k = 0; k < use_variable.size(); k++)
            {
                for (int l = 0; l < asmL2_block.instruction[i].before_exe_reg.size(); l++)
                {
                    if (use_variable[k] == asmL2_block.instruction[i].before_exe_reg[l])
                    {
                        register_priority[l] = j - i;
                    }
                }
            }
        }

        // 最後の変数の配置を維持しやすくする優先数値調整

        const double retention = (2.0 * i - static_cast<double>(asmL2_block.instruction.size()) + 1) * last_variable_maintain;
        for (int j = 0; j < asmL2_block.instruction.back().before_exe_reg.size(); j++)
        {
            if (asmL2_block.instruction[i].before_exe_reg[j] == asmL2_block.instruction.back().after_exe_reg[j] && "" != asmL2_block.instruction.back().after_exe_reg[j])
            {
                if (0 < retention)
                {
                    register_priority[j] -= retention;
                }
            }
        }

        // 空のレジスタが選ばれやすいようにする

        for (int j = 0; j < asmL2_block.instruction[i].before_exe_reg.size(); j++)
        {
            if ("" == asmL2_block.instruction[i].before_exe_reg[j])
            {
                register_priority[j] += 1;
            }
        }

        // 優先数値を見てレジスタに必要な変数を割り当てる

        // レジスタ内の変数が被らないようにする
        for (int j = 0; j < asmL2_block.instruction[i].after_exe_reg.size(); j++)
        {
            asmL2_block.instruction[i].after_exe_reg[j] = "";
        }
        for (int j = 0; j < asmL2_block.instruction[i].before_exe_reg.size(); j++)
        {
            bool existence = false;
            for (int k = 0; k < asmL2_block.instruction[i].before_exe_reg.size(); k++)
            {
                if (asmL2_block.instruction[i].before_exe_reg[j] == asmL2_block.instruction[i].after_exe_reg[k])
                {
                    existence = true;
                }
            }
            if (!existence)
            {
                asmL2_block.instruction[i].after_exe_reg[j] = asmL2_block.instruction[i].before_exe_reg[j];
            }
        }

        auto& registers = asmL2_block.instruction[i].after_exe_reg;
        before_required_variable.insert(before_required_variable.end(), after_required_variable.begin(), after_required_variable.end());
        for (const auto& variable : before_required_variable)
        {
            if (std::find(registers.begin(), registers.end(), variable) != registers.end())
            {
                continue;
            }
            // 保持によって他のスコアが負になる場合でも、この命令のオペランドはすべて残す
            std::size_t index = registers.size();
            for (std::size_t j = 0; j < registers.size(); j++)
            {
                if (std::find(before_required_variable.begin(), before_required_variable.end(), registers[j]) != before_required_variable.end())
                {
                    continue;
                }
                if (index == registers.size() || register_priority[j] > register_priority[index])
                {
                    index = j;
                }
            }
            if (index == registers.size())
            {
                throw std::runtime_error("レジスタの割り当てに失敗しました。");
            }
            registers[index] = variable;
        }

        if (i < asmL2_block.instruction.size() - 1)
        {
            for (int j = 0; j < asmL2_block.instruction[i].after_exe_reg.size(); j++)
            {
                asmL2_block.instruction[i + 1].before_exe_reg[j] = asmL2_block.instruction[i].after_exe_reg[j];
            }
        }
    }
}

// ブロック全体を繰り返してレジスタ割り当てを決定する
// 試行回数を増やすごとに最後の変数を優先する度合いが強くなる
static void allocate_registers(std::vector<assemblyL2_block>& asmL2_block_list)
{
    // レジスタ割り当て試行回数
    const int number_of_register_allocations = 100;

    for (int i = 0; i <= number_of_register_allocations; i++)
    {
        // ブロックの繋がりを考慮して多くのブロックから同じレジスタに同じ変数が入っている場合にそれを初期値として使う

        for (int j = 0; j < asmL2_block_list.size(); j++)
        {
            // 各ブロックから来る時のレジスタの中身
            std::vector<frequently_used_registers> registers_content_list(g_cpu_spec.register_count);

            for (int k = 0; k < asmL2_block_list[j].in_block_num.size(); k++)
            {
                for (int l = 0; l < asmL2_block_list[j].instruction.back().after_exe_reg.size(); l++)
                {
                    // registers_content_listに変数が入っていなかった
                    bool existence = true;
                    for (int m = 0; m < registers_content_list[l].variable_number.size(); m++)
                    {
                        if (registers_content_list[l].variable_number[m] == asmL2_block_list[asmL2_block_list[j].in_block_num[k]].instruction.back().after_exe_reg[l])
                        {
                            registers_content_list[l].register_match_count[m] += 1;
                            existence = false;
                            break;
                        }
                    }
                    if (existence)
                    {
                        if ("" == asmL2_block_list[asmL2_block_list[j].in_block_num[k]].instruction.back().after_exe_reg[l])
                        {
                            continue;
                        }
                        registers_content_list[l].variable_number.push_back(asmL2_block_list[asmL2_block_list[j].in_block_num[k]].instruction.back().after_exe_reg[l]);
                        registers_content_list[l].register_match_count.push_back(1);
                    }
                }
            }

            // ブロックの繋がりと最後のレジスタの中身から自分のブロックの初期値を決定する

            // ブロックのレジスタの初期値をリセットする
            asmL2_block_list[j].instruction[0].before_exe_reg = empty_registers();

            for (int k = 0; k < asmL2_block_list[j].instruction[0].before_exe_reg.size(); k++)
            {
                if (0 == registers_content_list[k].register_match_count.size())
                {
                    continue;
                }
                auto max_register_count = std::max_element(registers_content_list[k].register_match_count.begin(), registers_content_list[k].register_match_count.end());
                int max_register_count_index = static_cast<int>(std::distance(registers_content_list[k].register_match_count.begin(), max_register_count));
                asmL2_block_list[j].instruction[0].before_exe_reg[k] = registers_content_list[k].variable_number[max_register_count_index];
            }
        }

        // ブロック内でレジスタを割り当てる

        for (int j = 0; j < asmL2_block_list.size(); j++)
        {
            block_register_allocation_assemblerL3(asmL2_block_list[j], static_cast<double>(i) / number_of_register_allocations);
        }
    }
}

// ブロック間で移動する時レジスタの中身が一致する部分だけ残す
// それ以外はレジスタを空に設定しブロック間で移動する時にレジスタの整理を行えるようにする
static void reconcile_block_boundaries(std::vector<assemblyL2_block>& asmL2_block_list)
{
    // 変化があった
    bool change = true;
    while (change)
    {
        change = false;
        for (int i = 0; i < asmL2_block_list.size(); i++)
        {
            for (int j = 0; j < asmL2_block_list.size(); j++)
            {
                for (int k = 0; k < asmL2_block_list[j].out_block_num.size(); k++)
                {
                    if (i == asmL2_block_list[j].out_block_num[k])
                    {
                        for (int l = 0; l < asmL2_block_list[j].instruction.back().after_exe_reg.size(); l++)
                        {
                            if (asmL2_block_list[i].instruction[0].before_exe_reg[l] != asmL2_block_list[j].instruction.back().after_exe_reg[l])
                            {
                                asmL2_block_list[i].instruction[0].before_exe_reg[l] = "";
                                change = true;
                            }
                        }
                    }
                }
            }
        }
        for (int i = 0; i < asmL2_block_list.size(); i++)
        {
            for (int j = 0; j < asmL2_block_list.size(); j++)
            {
                for (int k = 0; k < asmL2_block_list[j].in_block_num.size(); k++)
                {
                    if (i == asmL2_block_list[j].in_block_num[k])
                    {
                        for (int l = 0; l < asmL2_block_list[j].instruction[0].before_exe_reg.size(); l++)
                        {
                            if (asmL2_block_list[i].instruction.back().after_exe_reg[l] != asmL2_block_list[j].instruction[0].before_exe_reg[l])
                            {
                                asmL2_block_list[i].instruction.back().after_exe_reg[l] = "";
                                change = true;
                            }
                        }
                    }
                }
            }
        }
    }
}

// ブロック分割とレジスタ割り当ての結果をデバッグ出力する
static void dump_blocks(const std::vector<assemblyL2_block>& asmL2_block_list)
{
    for (int i = 0; i < asmL2_block_list.size(); i++)
    {
        std::cout << "ここからブロック" << i << "の情報\n";
        std::cout << "ラベル:" << asmL2_block_list[i].label << "\n";
        std::cout << "命令:\n";
        std::cout << "実行前レジスタ:\n";
        std::cout << "実行後レジスタ:\n";
        for (int j = 0; j < asmL2_block_list[i].instruction.size(); j++)
        {
            const std::vector<std::string> strings = strings_from_instruction(asmL2_block_list[i].instruction[j].inst);
            for (const auto& s : strings)
            {
                std::cout << s << " ";
            }
            std::cout << "\n";
            for (int k = 0; k < asmL2_block_list[i].instruction[j].before_exe_reg.size(); k++)
            {
                std::cout << asmL2_block_list[i].instruction[j].before_exe_reg[k] << " ";
            }
            std::cout << "\n";
            for (int k = 0; k < asmL2_block_list[i].instruction[j].after_exe_reg.size(); k++)
            {
                std::cout << asmL2_block_list[i].instruction[j].after_exe_reg[k] << " ";
            }
            std::cout << "\n";
        }
        std::cout << "このブロックから行く可能性があるブロック:";
        for (int j = 0; j < asmL2_block_list[i].out_block_num.size(); j++)
        {
            std::cout << asmL2_block_list[i].out_block_num[j] << " ";
        }
        std::cout << "\n";
        std::cout << "このブロックに来る可能性があるブロック:";
        for (int j = 0; j < asmL2_block_list[i].in_block_num.size(); j++)
        {
            std::cout << asmL2_block_list[i].in_block_num[j] << " ";
        }
        std::cout << "\n\n";
    }
}

std::vector<allocated_instruction> assemblerL3(std::vector<instruction> assemblyL2)
{
    // 命令列をブロックに分割する
    std::vector<assemblyL2_block> asmL2_block_list = split_into_blocks(assemblyL2);

    // ブロックの繋がりを調べる
    link_blocks(asmL2_block_list);

    // レジスタ割り当てを決定する
    allocate_registers(asmL2_block_list);

    // ブロック境界のレジスタを整理する
    reconcile_block_boundaries(asmL2_block_list);

    // 結果をデバッグ出力する
    dump_blocks(asmL2_block_list);

    // 変換後のアセンブリL2を入れる
    // 各ブロックの命令と実行前後のレジスタの中身を順に並べる
    std::vector<allocated_instruction> complete_assemblyL2 = {};
    for (const auto& block : asmL2_block_list)
    {
        for (const auto& allocated : block.instruction)
        {
            complete_assemblyL2.push_back(allocated);
        }
    }

    return complete_assemblyL2;
}