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
		if ("add" == assemblyL1[i][0])	// add 保存レジスタ 対象レジスタA 対象レジスタB
		{
			before_msa3.push_back({ "0", assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
		}
		else if ("nand" == assemblyL1[i][0])	// nand 保存レジスタ 対象レジスタA 対象レジスタB
		{
			before_msa3.push_back({ "1", assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
		}
		else if ("sub" == assemblyL1[i][0])	// sub 保存レジスタ 対象レジスタA 対象レジスタB
		{
			before_msa3.push_back({ "2", assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
		}
		else if ("mul" == assemblyL1[i][0])	// mul 保存レジスタ 対象レジスタA 対象レジスタB
		{
			before_msa3.push_back({ "3", assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
		}
		else if ("div" == assemblyL1[i][0])	// div 保存レジスタ 対象レジスタA 対象レジスタB
		{
			before_msa3.push_back({ "4", assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
		}
		else if ("mod" == assemblyL1[i][0])	// mod 保存レジスタ 対象レジスタA 対象レジスタB
		{
			before_msa3.push_back({ "5", assemblyL1[i][1], assemblyL1[i][2], assemblyL1[i][3] });
		}
		else if ("inc" == assemblyL1[i][0])	// inc 保存レジスタ 対象レジスタ
		{
			before_msa3.push_back({ "7", assemblyL1[i][1], assemblyL1[i][2], "0" });
		}
		else if ("dec" == assemblyL1[i][0])	// dec 保存レジスタ 対象レジスタ
		{
			before_msa3.push_back({ "7", assemblyL1[i][1], assemblyL1[i][2], "8" });
		}
		else if ("imm" == assemblyL1[i][0])	// imm 保存レジスタ 即値(0~255)
		{
			before_msa3.push_back({ "8", assemblyL1[i][1], std::to_string(std::stoi(assemblyL1[i][2]) / 16), std::to_string(std::stoi(assemblyL1[i][2]) % 16) });
		}
		else if ("mem_load" == assemblyL1[i][0])	// mem_load 保存レジスタ レジスタのアドレス(メモリアドレス用)
		{
			before_msa3.push_back({ "9", assemblyL1[i][1], "0", assemblyL1[i][2] });
		}
		else if ("mem_store" == assemblyL1[i][0])	// mem_store レジスタのアドレス(メモリアドレス用) 読み出すレジスタ
		{
			before_msa3.push_back({ "10", "0", assemblyL1[i][2], assemblyL1[i][1] });
		}
		else if ("sto_load" == assemblyL1[i][0])	// sto_load 書き込むメモリアドレス(上位4bit) レジスタのアドレス(読み出すストレージアドレス用)
		{
			before_msa3.push_back({ "11", "0", assemblyL1[i][1], assemblyL1[i][2] });
		}
		else if ("sto_store" == assemblyL1[i][0])	// sto_store レジスタのアドレス(書き込むストレージアドレス用) 読み出すメモリアドレス(上位4bit)
		{
			before_msa3.push_back({ "12", "0", assemblyL1[i][2], assemblyL1[i][1] });
		}
		else if ("input" == assemblyL1[i][0])	// input 保存レジスタ インプットポート
		{
			before_msa3.push_back({ "13", assemblyL1[i][1], "0", assemblyL1[i][2]});
		}
		else if ("output" == assemblyL1[i][0])	// output アウトプットポート 読み出すレジスタ
		{
			before_msa3.push_back({ "14", "0", assemblyL1[i][2], assemblyL1[i][1] });
		}
		else if ("halt" == assemblyL1[i][0])	// halt
		{
			before_msa3.push_back({ "15", "0", "0", "0" });
		}
		else if ("if" == assemblyL1[i][0])	// if フラグ ジャンプするラベル
		{
			if ("z" == assemblyL1[i][1])	// ゼロフラグがオンの時
			{
				before_msa3.push_back({ "15", "4", assemblyL1[i][2], "" });
			}
			else if ("nz" == assemblyL1[i][1])	// ゼロフラグがオフの時
			{
				before_msa3.push_back({ "15", "6", assemblyL1[i][2], "" });
			}
			else if ("c" == assemblyL1[i][1])	// キャリーフラグがオンの時
			{
				before_msa3.push_back({ "15", "5", assemblyL1[i][2], "" });
			}
			else if ("nc" == assemblyL1[i][1])	// キャリーフラグがオフの時
			{
				before_msa3.push_back({ "15", "7", assemblyL1[i][2], "" });
			}
			else
			{
				throw std::invalid_argument("分岐条件が無効です。");
			}
		}
		else if ("jump" == assemblyL1[i][0])	// jump ジャンプするラベル
		{
			before_msa3.push_back({ "15", "8", assemblyL1[i][1], "" });
		}
		else if ("label" == assemblyL1[i][0])	// label ラベル番号
		{
			label_ROMaddress_list.push_back({ assemblyL1[i][1], static_cast<int>(before_msa3.size()) });
		}
		else
		{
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
