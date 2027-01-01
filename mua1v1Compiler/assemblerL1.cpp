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

std::vector<std::string> assemblerL1(std::vector<std::vector<std::string>> assemblyL1)
{
	// 変換後のmsa3を入れる
	std::vector<std::string> complete_msa3 = {};

	// msa3_to_CREDJXXXVII.cppに送る形にする前のmsa3
	std::vector<std::array<std::string, 4>> before_msa3 = {};

	// ラベルの番号と物理的なROMアドレスの対応表
	std::vector<label_ROMaddress> label_ROMaddress_list = {};

	// assemblyL1からラベルだけ分離してbefore_msa3に入れる
	for (int i = 0; i < assemblyL1.size(); i++)
	{
		check_instruction_size(assemblyL1[i]);
		// 命令の本体をニーモニックに変換する
		// 無効な命令は check_instruction_size で既に弾かれている
		const std::optional<mnemonic> op = mnemonic_from_string(assemblyL1[i][0]);
		switch (*op)
		{
		// add 保存レジスタ 対象レジスタA 対象レジスタB
		case mnemonic::add:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::add), assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
			break;
		// nand 保存レジスタ 対象レジスタA 対象レジスタB
		case mnemonic::nand:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::nand), assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
			break;
		// sub 保存レジスタ 対象レジスタA 対象レジスタB
		case mnemonic::sub:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::sub), assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
			break;
		// mul 保存レジスタ 対象レジスタA 対象レジスタB
		case mnemonic::mul:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::mul), assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
			break;
		// div 保存レジスタ 対象レジスタA 対象レジスタB
		case mnemonic::div:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::div), assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
			break;
		// mod 保存レジスタ 対象レジスタA 対象レジスタB
		case mnemonic::mod:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::mod), assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
			break;
		// inc 保存レジスタ 対象レジスタ
		// 3番目のオペランドの0はインクリメントを表す
		case mnemonic::inc:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::inc_dec), assemblyL1[i][1], assemblyL1[i][2], "0" });
			break;
		// dec 保存レジスタ 対象レジスタ
		// 3番目のオペランドの8はデクリメントを表す
		case mnemonic::dec:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::inc_dec), assemblyL1[i][1], assemblyL1[i][2], "8" });
			break;
		// imm 保存レジスタ 即値(0~255)
		// 即値は上位4ビットと下位4ビットに分けて格納する
		case mnemonic::imm:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::imm), assemblyL1[i][1], std::to_string(std::stoi(assemblyL1[i][2]) / 16), std::to_string(std::stoi(assemblyL1[i][2]) % 16) });
			break;
		// mem_load 保存レジスタ レジスタのアドレス(メモリアドレス用)
		case mnemonic::mem_load:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::mem_load), assemblyL1[i][1], "0", assemblyL1[i][2] });
			break;
		// mem_store レジスタのアドレス(メモリアドレス用) 読み出すレジスタ
		case mnemonic::mem_store:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::mem_store), "0", assemblyL1[i][2], assemblyL1[i][1] });
			break;
		// sto_load 書き込むメモリアドレス(上位4bit) レジスタのアドレス(読み出すストレージアドレス用)
		case mnemonic::sto_load:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::sto_load), "0", assemblyL1[i][1], assemblyL1[i][2] });
			break;
		// sto_store レジスタのアドレス(書き込むストレージアドレス用) 読み出すメモリアドレス(上位4bit)
		case mnemonic::sto_store:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::sto_store), "0", assemblyL1[i][2], assemblyL1[i][1] });
			break;
		// input 保存レジスタ インプットポート
		case mnemonic::input:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::input), assemblyL1[i][1], "0", assemblyL1[i][2]});
			break;
		// output アウトプットポート 読み出すレジスタ
		case mnemonic::output:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::output), "0", assemblyL1[i][2], assemblyL1[i][1] });
			break;
		// halt
		// 分岐命令もオペコード15を共有する
		case mnemonic::halt:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::halt), "0", "0", "0" });
			break;
		// if フラグ ジャンプするラベル
		case mnemonic::if_:
		{
			// 分岐条件をニーモニックに変換する
			const std::optional<branch_condition> condition = branch_condition_from_string(assemblyL1[i][1]);
			if (!condition)
			{
				throw std::invalid_argument("分岐条件が無効です。");
			}
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::halt), branch_condition_to_msa3(*condition), assemblyL1[i][2], "" });
			break;
		}
		// jump ジャンプするラベル
		// 2番目のオペランドの8はジャンプを表す
		case mnemonic::jump:
			before_msa3.push_back({ msa3_opcode_to_string(msa3_opcode::halt), "8", assemblyL1[i][1], "" });
			break;
		// label ラベル番号
		case mnemonic::label:
			label_ROMaddress_list.push_back({ assemblyL1[i][1], static_cast<int>(before_msa3.size()) });
			break;
		// ダミー命令はL2で除去されているためここには来ない
		case mnemonic::dummy:
			throw std::invalid_argument("無効な命令です。対象の命令は " + assemblyL1[i][0] + " です。");
		}
		if (before_msa3.size() > 3712)
		{
			throw std::out_of_range("プログラムのサイズがROMのアドレス空間（3712命令）を超えています。");
		}
	}

	// before_msa3のジャンプ系の命令のラベルを物理アドレスに変換する
	for (int i = 0; i < before_msa3.size(); i++)
	{
		if ("" == before_msa3[i][3])	// ジャンプ系の命令だけアドレスではなくラベルなので4つめの要素が空("")
		{
			for (int j = 0; j < label_ROMaddress_list.size(); j++)	// ラベルとアドレスの対応表から目的のラベルのアドレスを取り出す
			{
				if (before_msa3[i][2] == label_ROMaddress_list[j].label)
				{
					// if命令の2つ手前にあるジャンプアドレス用即値命令にアドレスを入れる
					// jump命令は1つ手前にあるジャンプアドレス用即値命令にアドレスを入れる
					const int address = label_ROMaddress_list[j].ROMaddress;
					const int imm = i - ("8" == before_msa3[i][1] ? 1 : 2);
					if (imm < 0 || "8" != before_msa3[imm][0] || "15" != before_msa3[imm][1] ||
						address >= static_cast<int>(before_msa3.size()))
					{
						throw std::invalid_argument("ジャンプ先のアドレスまたはアドレスの読み込み命令が無効です。");
					}
					before_msa3[i][2] = std::to_string(address / 256);
					before_msa3[i][3] = "15";	// ジャンプアドレス用のレジスタには15番地を使用
					before_msa3[imm][2] = std::to_string(address / 16 % 16);
					before_msa3[imm][3] = std::to_string(address % 16);
					break;
				}
			}
			if (before_msa3[i][3].empty())
			{
				throw std::invalid_argument("ジャンプ先のラベルが見つかりませんでした。");
			}
		}
	}

	// before_msa3の0~15を0~Fに変換するなどしてcomplete_msa3に保存し結果をreturnする
	for (int i = 0; i < before_msa3.size(); i++)
	{
		complete_msa3.push_back(
			four_bit_DEC_to_HEX(before_msa3[i][0]) + "," +
			four_bit_DEC_to_HEX(before_msa3[i][1]) + "," +
			four_bit_DEC_to_HEX(before_msa3[i][2]) + "," +
			four_bit_DEC_to_HEX(before_msa3[i][3])
		);
	}

	std::cout << "ここからcomplete_msa3の中身\n";
	for (int i = 0; i < complete_msa3.size(); i++)
	{
		std::cout << complete_msa3[i] + "\n";
	}
	std::cout << "\n";

	return complete_msa3;
}
