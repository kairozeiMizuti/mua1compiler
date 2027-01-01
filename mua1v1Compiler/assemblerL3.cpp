// アセンブリL3をアセンブリL2に変換するcppファイルです
// 変数をどのレジスタに割り当てるか決定します
// 出力はそのままassemblerL2.cppに送れるような形になっています
// 元々assemblerL2だったのをL3にしたためその名残が残っています(レジスタ割り当て決定とメモリアクセスを分離するため)
// CPUのレジスタは15個ですが、15個目はレジスタ管理のメモリアクセスに使用されるため、このアセンブラL3では14個のレジスタを管理します

#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <iterator>
#include <stdexcept>

#include "Header.h"

#include <iostream>

struct inst_info
{
	// 命令本体
	std::vector<std::string> instruction = {};
	// この命令の実行前の時点のレジスタの中
	std::array<std::string, 14> before_exe_reg = { "", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" };
	// この命令の実行後の時点のレジスタの中
	std::array<std::string, 14> after_exe_reg = { "", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" };
};

struct assemblyL2_block
{
	// ブロックが対応するラベル(無ければ-1)
	int label = -1;
	// ブロックに分割されたコード本体
	std::vector<inst_info> instruction = {};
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

// オペランドの1番目を読み出しレジスタとして使う命令
static bool uses_first_read_operand(mnemonic op)
{
	return mnemonic::mem_store == op || mnemonic::sto_store == op;
}

// オペランドの1番目を書き込みレジスタとして使う命令
static bool uses_first_write_operand(mnemonic op)
{
	switch (op)
	{
	case mnemonic::add:
	case mnemonic::nand:
	case mnemonic::sub:
	case mnemonic::mul:
	case mnemonic::div:
	case mnemonic::mod:
	case mnemonic::inc:
	case mnemonic::dec:
	case mnemonic::imm:
	case mnemonic::mem_load:
	case mnemonic::input:
		return true;
	default:
		return false;
	}
}

// オペランドの2番目を読み出しレジスタとして使う命令
static bool uses_second_read_operand(mnemonic op)
{
	switch (op)
	{
	case mnemonic::add:
	case mnemonic::nand:
	case mnemonic::sub:
	case mnemonic::mul:
	case mnemonic::div:
	case mnemonic::mod:
	case mnemonic::inc:
	case mnemonic::dec:
	case mnemonic::mem_load:
	case mnemonic::mem_store:
	case mnemonic::sto_load:
	case mnemonic::output:
		return true;
	default:
		return false;
	}
}

// オペランドの3番目を書き込みレジスタとして使う命令
static bool uses_third_write_operand(mnemonic op)
{
	switch (op)
	{
	case mnemonic::add:
	case mnemonic::nand:
	case mnemonic::sub:
	case mnemonic::mul:
	case mnemonic::div:
	case mnemonic::mod:
		return true;
	default:
		return false;
	}
}

// ブロック内のレジスタ割り当てを決定する
void block_register_allocation_assemblerL3(assemblyL2_block& asmL2_block, double last_variable_maintain)
{
	// 1命令ずつ順番に命令とレジスタを見ていく

	for (int i = 0; i < asmL2_block.instruction.size(); i++)
	{
		// 命令の実行に必要な変数を調べる

		// 命令実行前のレジスタに必要な変数
		std::vector<std::string> before_required_variable = {};
		// 命令実行後のレジスタに必要な変数
		std::vector<std::string> after_required_variable = {};

		// 命令の本体をニーモニックに変換する
		// 無効な命令は check_instruction_size で既に弾かれている
		const std::optional<mnemonic> op = mnemonic_from_string(asmL2_block.instruction[i].instruction[0]);

		// オペランドの1番目を書き込みレジスタとして使う命令
		if (op && uses_first_write_operand(*op))
		{
			if ("-1" != asmL2_block.instruction[i].instruction[1])
			{
				after_required_variable.push_back(asmL2_block.instruction[i].instruction[1]);
			}
		}
		// オペランドの1番目を読み出しレジスタとして使う命令
		if (op && uses_first_read_operand(*op))
		{
			if ("-1" != asmL2_block.instruction[i].instruction[1])
			{
				before_required_variable.push_back(asmL2_block.instruction[i].instruction[1]);
			}
		}
		// オペランドの2番目を読み出しレジスタとして使う命令
		if (op && uses_second_read_operand(*op))
		{
			if ("-1" != asmL2_block.instruction[i].instruction[2])
			{
				before_required_variable.push_back(asmL2_block.instruction[i].instruction[2]);
			}
		}
		// オペランドの3番目を書き込みレジスタとして使う命令
		if (op && uses_third_write_operand(*op))
		{
			if ("-1" != asmL2_block.instruction[i].instruction[3])
			{
				before_required_variable.push_back(asmL2_block.instruction[i].instruction[3]);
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
		std::array<double, 14> register_priority = {};
		for (int j = 0; j < 14; j++)
		{
			register_priority[j] = asmL2_block.instruction.size();
		}

		// この後の命令を見て優先度を調べる

		for (int j = asmL2_block.instruction.size() - 1; j >= i; j--)
		{
			// 命令で使用する変数を調べる
			
			// 命令で使用する変数
			std::vector<std::string> use_variable = {};

			// 命令の本体をニーモニックに変換する
			const std::optional<mnemonic> op = mnemonic_from_string(asmL2_block.instruction[j].instruction[0]);

			// オペランドの1番目を書き込みレジスタとして使う命令
			if (op && uses_first_write_operand(*op))
			{
				use_variable.push_back(asmL2_block.instruction[j].instruction[1]);
			}
			// オペランドの1番目を読み出しレジスタとして使う命令
			if (op && uses_first_read_operand(*op))
			{
				use_variable.push_back(asmL2_block.instruction[j].instruction[1]);
			}
			// オペランドの2番目を読み出しレジスタとして使う命令
			if (op && uses_second_read_operand(*op))
			{
				use_variable.push_back(asmL2_block.instruction[j].instruction[2]);
			}
			// オペランドの3番目を書き込みレジスタとして使う命令
			if (op && uses_third_write_operand(*op))
			{
				use_variable.push_back(asmL2_block.instruction[j].instruction[3]);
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

		const double retention = (2.0 * i - asmL2_block.instruction.size() + 1) * last_variable_maintain;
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


std::vector<std::vector<std::vector<std::string>>> assemblerL3(std::vector<std::vector<std::string>> assemblyL2)
{
	// 変換後のassemblyL2を入れる
	std::vector<std::vector<std::vector<std::string>>> complete_assemblyL2 = {};

	// ブロックに分割した内容を入れる
	std::vector<assemblyL2_block> asmL2_block_list = {};

	// 分割中のブロック
	assemblyL2_block asmL2_block = {};

	// 今のブロックのラベル
	int now_block_label = -1;

	// ジャンプ系の命令とlabelで別のブロックに分割する
	for (int i = 0; i < assemblyL2.size(); i++)
	{
		check_instruction_size(assemblyL2[i]);
		// 命令の本体をニーモニックに変換する
		const std::optional<mnemonic> op = mnemonic_from_string(assemblyL2[i][0]);
		if (op && (mnemonic::if_ == *op || mnemonic::jump == *op))
		{
			asmL2_block.instruction.push_back(inst_info{ assemblyL2[i], { "", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" }, { "", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" } });
			asmL2_block.label = now_block_label;
			asmL2_block_list.push_back(asmL2_block);
			asmL2_block = {};
			now_block_label = -1;
		}
		else if (op && mnemonic::label == *op)
		{
			if (0 != asmL2_block.instruction.size())
			{
				// ブロックの最後に空白の命令を用意して最後の命令の処理が完了した後にブロック移動のためのレジスタ管理が行われるようにする
				asmL2_block.instruction.push_back(inst_info{ {"dummy"}, {"", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , ""}, {"", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , ""} });
				asmL2_block.label = now_block_label;
				asmL2_block_list.push_back(asmL2_block);
				asmL2_block = {};
			}
			asmL2_block.instruction.push_back(inst_info{ assemblyL2[i], { "", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" }, { "", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" } });
			now_block_label = std::stoi(assemblyL2[i][1]);
		}
		else
		{
			asmL2_block.instruction.push_back(inst_info{ assemblyL2[i], { "", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" }, { "", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" } });
		}
	}
	if (0 != asmL2_block.instruction.size())
	{
		asmL2_block.label = now_block_label;
		asmL2_block_list.push_back(asmL2_block);
		asmL2_block = {};
	}

	// 自分のブロックからどのブロックに移動する可能性があるか調べる
	for (int i = 0; i < asmL2_block_list.size(); i++)
	{
		// 今のブロックの最後の命令のニーモニック
		const std::optional<mnemonic> last_op = mnemonic_from_string(asmL2_block_list[i].instruction.back().instruction[0]);

		// 最初に入れる自分の次のブロック番号(次のブロックが存在しない場合は-1)
		int next_block_num = -1;
		if (i < asmL2_block_list.size() - 1 && !(last_op && mnemonic::jump == *last_op))
		{
			asmL2_block_list[i].out_block_num.push_back(i + 1);
			next_block_num = i + 1;
		}
		if (last_op && mnemonic::if_ == *last_op)
		{
			for (int j = 0; j < asmL2_block_list.size(); j++)
			{
				const std::optional<mnemonic> target_op = mnemonic_from_string(asmL2_block_list[j].instruction[0].instruction[0]);
				if (target_op && mnemonic::label == *target_op &&
					asmL2_block_list[i].instruction.back().instruction[2] == asmL2_block_list[j].instruction[0].instruction[1] &&
					next_block_num != j)
				{
					asmL2_block_list[i].out_block_num.push_back(j);
				}
			}
		}
		else if (last_op && mnemonic::jump == *last_op)
		{
			for (int j = 0; j < asmL2_block_list.size(); j++)
			{
				const std::optional<mnemonic> target_op = mnemonic_from_string(asmL2_block_list[j].instruction[0].instruction[0]);
				if (target_op && mnemonic::label == *target_op &&
					asmL2_block_list[i].instruction.back().instruction[1] == asmL2_block_list[j].instruction[0].instruction[1] &&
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

	// ここからレジスタ割り当て

	// レジスタ割り当て試行回数
	int number_of_register_allocations = 100;

	for (int i = 0; i <= number_of_register_allocations; i++)
	{
		// ブロックの繋がりを考慮して多くのブロックから同じレジスタに同じ変数が入っている場合にそれを初期値として使う

		for (int j = 0; j < asmL2_block_list.size(); j++)
		{
			// 各ブロックから来る時のレジスタの中身
			std::array<frequently_used_registers, 15> registers_content_list = {
				{{{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}, {{}, {}}}
			};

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
			asmL2_block_list[j].instruction[0].before_exe_reg = { "", "", "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , "" , ""  };

			for (int k = 0; k < asmL2_block_list[j].instruction[0].before_exe_reg.size(); k++)
			{
				if (0 == registers_content_list[k].register_match_count.size())
				{
					continue;
				}
				auto max_register_count = std::max_element(registers_content_list[k].register_match_count.begin(), registers_content_list[k].register_match_count.end());
				int max_register_count_index = std::distance(registers_content_list[k].register_match_count.begin(), max_register_count);
				asmL2_block_list[j].instruction[0].before_exe_reg[k] = registers_content_list[k].variable_number[max_register_count_index];
			}
		}

		// ブロック内でレジスタを割り当てる

		for (int j = 0; j < asmL2_block_list.size(); j++)
		{
			block_register_allocation_assemblerL3(asmL2_block_list[j], static_cast<double>(i) / number_of_register_allocations);
		}
	}

	// ブロック間で移動する時、レジスタの中身が一致する部分だけレジスタ割り当ての値を残す
	// それ以外はレジスタを空に設定し、ブロック間で移動する時にレジスタの整理を行えるようにする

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

	// {{命令}, {実行前レジスタの中}, {実行後レジスタの中}}になるようにcomplete_assemblyL2を作る

	for (int i = 0; i < asmL2_block_list.size(); i++)
	{
		for (int j = 0; j < asmL2_block_list[i].instruction.size(); j++)
		{
			std::vector<std::string> comp_asmL2_inst = {};
			std::vector<std::string> comp_asmL2_before = {};
			std::vector<std::string> comp_asmL2_after = {};
			for (int k = 0; k < asmL2_block_list[i].instruction[j].instruction.size(); k++)
			{
				comp_asmL2_inst.push_back(asmL2_block_list[i].instruction[j].instruction[k]);
			}
			for (int k = 0; k < asmL2_block_list[i].instruction[j].before_exe_reg.size(); k++)
			{
				comp_asmL2_before.push_back(asmL2_block_list[i].instruction[j].before_exe_reg[k]);
				comp_asmL2_after.push_back(asmL2_block_list[i].instruction[j].after_exe_reg[k]);
			}
			complete_assemblyL2.push_back({ comp_asmL2_inst, comp_asmL2_before, comp_asmL2_after });
		}
	}

	
	for (int i = 0; i < asmL2_block_list.size(); i++)
	{
		std::cout << "ここからブロック" << i << "の情報\n";
		std::cout << "ラベル:" << asmL2_block_list[i].label << "\n";
		std::cout << "命令:\n";
		std::cout << "実行前レジスタ:\n";
		std::cout << "実行後レジスタ:\n";
		for (int j = 0; j < asmL2_block_list[i].instruction.size(); j++)
		{
			for (int k = 0; k < asmL2_block_list[i].instruction[j].instruction.size(); k++)
			{
				std::cout << asmL2_block_list[i].instruction[j].instruction[k] << " ";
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
	

	return complete_assemblyL2;
}