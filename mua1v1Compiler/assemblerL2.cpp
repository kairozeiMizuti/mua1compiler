// アセンブリL2をアセンブリL1に変換するcppファイルです
// 命令とレジスタの配置を受け取り、ラベル以外を機械語にほぼ1対1で対応するアセンブリに変換します
// 出力はそのままassemblerL1.cppに送れるような形になっています
// レジスタ15番地はレジスタ管理のメモリアクセス用に用意されています

#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <iterator>
#include <stdexcept>

#include "Header.h"

#include <iostream>

static std::string register_number(const std::vector<std::string>& registers, const std::string& variable)
{
	auto reg = std::find(registers.begin(), registers.end(), variable);
	if (reg == registers.end())
	{
		throw std::runtime_error("レジスタが割り当てられていない変数があります。対象の変数は " + variable + " です。");
	}
	return std::to_string(std::distance(registers.begin(), reg));
}

// オペランドの場所とレジスタ番号変換の有無
struct operand_slot
{
	// オペランドの場所
	int position;
	// レジスタ番号変換を適用するかどうか
	bool convert;
};

// ニーモニックごとにレジスタ番号変換を適用するオペランドの場所を返す
static std::vector<operand_slot> operand_slots(mnemonic op)
{
	switch (op)
	{
	// 1番目から3番目までのオペランドがすべてレジスタの命令
	case mnemonic::add:
	case mnemonic::nand:
	case mnemonic::sub:
	case mnemonic::mul:
	case mnemonic::div:
	case mnemonic::mod:
		return { { 1, true }, { 2, true }, { 3, true } };
	// 1番目と2番目のオペランドがレジスタの命令
	case mnemonic::inc:
	case mnemonic::dec:
		return { { 1, true }, { 2, true } };
	// 1番目がレジスタ、2番目がそのままの値の命令
	case mnemonic::imm:
	case mnemonic::mem_load:
	case mnemonic::sto_store:
	case mnemonic::input:
		return { { 1, true }, { 2, false } };
	// 1番目がそのままの値、2番目がレジスタの命令
	case mnemonic::mem_store:
	case mnemonic::sto_load:
	case mnemonic::output:
		return { { 1, false }, { 2, true } };
	// 分岐命令はオペランドをそのまま通す
	// if 分岐条件 ジャンプするラベル
	case mnemonic::if_:
		return { { 1, false }, { 2, false } };
	// jump ジャンプするラベル
	case mnemonic::jump:
		return { { 1, false } };
	// オペランドなしの命令
	case mnemonic::halt:
		return {};
	default:
		return {};
	}
}

std::vector<std::vector<std::string>> assemblerL2(std::vector<std::vector<std::vector<std::string>>> assemblyL2)
{
	// assemblyL2[][0]は命令、assemblyL2[][1]は実行前のレジスタ、assemblyL2[][2]は実行後のレジスタ
	// 厳密には実行前のレジスタは命令の実行準備前のレジスタ、実行後のレジスタは命令の実行準備としてメモリアクセスを行った後のレジスタ

	// 変換後のassemblyL1を入れる
	std::vector<std::vector<std::string>> complete_assemblyL1 = {};

	// 変数番号-1はゼロレジスタを意味するので全てのレジスタの配列の先頭に-1を追加する
	for (int i = 0; i < assemblyL2.size(); i++)
	{
		if (assemblyL2[i].size() < 3 || assemblyL2[i][1].size() != 14 || assemblyL2[i][2].size() != 14)
		{
			throw std::invalid_argument("レジスタの割り当て情報が無効です。");
		}
		check_instruction_size(assemblyL2[i][0]);
		assemblyL2[i][1].insert(assemblyL2[i][1].begin(), "-1");
		assemblyL2[i][2].insert(assemblyL2[i][2].begin(), "-1");
	}

	// 変数番号が変化した場合は変数番号をメモリアドレスとしてメモリにアクセスしてレジスタの中身を書き換える
	
	for (int i = 0; i < assemblyL2.size(); i++)
	{
		// 命令の本体をニーモニックに変換する
		// 無効な命令は check_instruction_size で既に弾かれている
		const std::optional<mnemonic> op = mnemonic_from_string(assemblyL2[i][0][0]);

		// labelにジャンプした後メモリ読み出しが行われるようにするためにラベルだけここで追加する
		if (op && mnemonic::label == *op)
		{
			complete_assemblyL1.push_back(assemblyL2[i][0]);
		}

		for (int j = 0; j < assemblyL2[i][1].size(); j++)
		{
			if (assemblyL2[i][1][j] != assemblyL2[i][2][j])
			{
				if ("" != assemblyL2[i][1][j])
				{
					complete_assemblyL1.push_back({ "imm", "15", assemblyL2[i][1][j] });
					complete_assemblyL1.push_back({ "mem_store", "15", std::to_string(j) });
				}
			}
		}
		// 別のレジスタに値を再読み込みする前に、退避する値をすべて保存する
		for (std::size_t j = 0; j < assemblyL2[i][2].size(); j++)
		{
			if (assemblyL2[i][1][j] != assemblyL2[i][2][j])
			{
				if ("" != assemblyL2[i][2][j])
				{
					complete_assemblyL1.push_back({ "imm", "15", assemblyL2[i][2][j] });
					complete_assemblyL1.push_back({ "mem_load", std::to_string(j), "15" });
				}
			}
		}

		// 命令の変数をレジスタのアドレスに変換しながらcomplete_assemblyL1に追加していく

		// ダミー命令は追加しない
		if (op && mnemonic::dummy == *op)
		{
			continue;
		}
		// ラベルは上で追加済み。ニーモニックに変換できない命令はそのまま追加する
		if (!op || mnemonic::label == *op)
		{
			if (!op)
			{
				complete_assemblyL1.push_back(assemblyL2[i][0]);
			}
			continue;
		}

		// ニーモニックごとにレジスタ番号変換を適用するオペランドの場所を変換する
		std::vector<std::string> converted_instruction = { mnemonic_to_string(*op) };
		for (const auto& slot : operand_slots(*op))
		{
			if (slot.convert)
			{
				converted_instruction.push_back(register_number(assemblyL2[i][2], assemblyL2[i][0][slot.position]));
			}
			else
			{
				converted_instruction.push_back(assemblyL2[i][0][slot.position]);
			}
		}
		complete_assemblyL1.push_back(converted_instruction);
	}

	/*	ジャンプ系の命令の場合は
		ジャンプアドレス用即値命令(ここで追加)
		条件用演算命令
		ジャンプ命令
		の順番になるようにして、途中でレジスタ管理のメモリアクセスなどが発生しないようにする*/

	for (int i = 0; i < complete_assemblyL1.size(); i++)
	{
		// 命令の本体をニーモニックに変換する
		const std::optional<mnemonic> op = mnemonic_from_string(complete_assemblyL1[i][0]);
		if (op && mnemonic::if_ == *op)
		{
			// 条件用演算命令を入れる
			std::vector<std::string> calculation_inst = {};
			// 条件用演算命令を探しに行く
			for (int j = i - 1; j >= 0; j -= 2)
			{
				const std::optional<mnemonic> prev_op = mnemonic_from_string(complete_assemblyL1[j][0]);
				if (prev_op && mnemonic::mem_store == *prev_op)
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
			if (calculation_inst.empty() || mnemonic_from_string(calculation_inst[0]) != mnemonic::sub)
			{
				throw std::runtime_error("分岐命令の前に比較命令がありません。");
			}
			// 条件用演算命令をジャンプ命令の1つ前に配置しなおす
			complete_assemblyL1.insert(complete_assemblyL1.begin() + i - 1, calculation_inst);
			// ジャンプアドレス用即値命令を条件用演算命令の1つ前に追加する
			complete_assemblyL1.insert(complete_assemblyL1.begin() + i - 1, {"imm", "15", "0"});
			// 命令を追加した分iを調整する
			i += 1;
		}
		else if (op && mnemonic::jump == *op)
		{
			// ジャンプアドレス用即値命令をjumpの1つ前に追加する
			complete_assemblyL1.insert(complete_assemblyL1.begin() + i, { "imm", "15", "0" });
			// 命令を追加した分iを調整する
			i += 1;
		}
	}


	std::cout << "ここからcomplete_assemblyL1の中身\n";
	for (int i = 0; i < complete_assemblyL1.size(); i++)
	{
		for (int j = 0; j < complete_assemblyL1[i].size(); j++)
		{
			std::cout << complete_assemblyL1[i][j] << " ";
		}
		std::cout << "\n";
	}
	std::cout << "\n";

	return complete_assemblyL1;
}