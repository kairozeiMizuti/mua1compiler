// instruction.h : アセンブリ命令の型定義
//
// ニーモニック、msa3オペコード、分岐条件の列挙型と
// 文字列との変換関数をここに置く
// 命令の本体は文字列のままパイプラインを流れるため、文字列との対応を一元管理する

#pragma once

#include <string>
#include <vector>
#include <stdexcept>
#include <optional>

// アセンブリ命令のニーモニック
enum class mnemonic
{
	add,
	nand,
	sub,
	mul,
	div,
	mod,
	inc,
	dec,
	imm,
	mem_load,
	mem_store,
	sto_load,
	sto_store,
	input,
	output,
	halt,
	// "if" は C++ の予約語のため if_
	if_,
	jump,
	label,
	// レジスタ割り当ての過程でブロックの区切りに挿入される空の命令
	dummy,
};

// msa3のオペコード
// incとdecはオペコード7を共有し、3番目のオペランドで区別する
// haltと分岐命令はオペコード15を共有し、2番目のオペランドで区別する
enum class msa3_opcode
{
	add = 0,
	nand = 1,
	sub = 2,
	mul = 3,
	div = 4,
	mod = 5,
	// オペコード6は論理シフト用でコンパイラは使わない
	inc_dec = 7,
	imm = 8,
	mem_load = 9,
	mem_store = 10,
	sto_load = 11,
	sto_store = 12,
	input = 13,
	output = 14,
	halt = 15,
};

// if命令の分岐条件
enum class branch_condition
{
	z,	// ゼロフラグがオンの時
	nz,	// ゼロフラグがオフの時
	c,	// キャリーフラグがオンの時
	nc,	// キャリーフラグがオフの時
};

// 文字列をニーモニックに変換する。無効な文字列なら std::nullopt
std::optional<mnemonic> mnemonic_from_string(const std::string& str);

// ニーモニックを文字列に変換する
std::string mnemonic_to_string(mnemonic op);

// 文字列を分岐条件に変換する。無効な文字列なら std::nullopt
std::optional<branch_condition> branch_condition_from_string(const std::string& str);

// 分岐条件をmsa3の2番目のオペランドの値に変換する
std::string branch_condition_to_msa3(branch_condition condition);

// msa3のオペコードを文字列に変換する
std::string msa3_opcode_to_string(msa3_opcode opcode);

// 命令のオペランドの数を確認する
inline void check_instruction_size(const std::vector<std::string>& instruction)
{
	if (instruction.empty())
	{
		throw std::invalid_argument("命令が空です。");
	}
	// 命令の本体をニーモニックに変換する
	const std::optional<mnemonic> op = mnemonic_from_string(instruction[0]);
	if (!op)
	{
		throw std::invalid_argument("無効な命令です。対象の命令は " + instruction[0] + " です。");
	}
	// ニーモニックごとに必要なオペランドの数を調べる
	std::size_t required = 3;
	switch (*op)
	{
	case mnemonic::add:
	case mnemonic::nand:
	case mnemonic::sub:
	case mnemonic::mul:
	case mnemonic::div:
	case mnemonic::mod:
		required = 4;
		break;
	case mnemonic::label:
	case mnemonic::jump:
		required = 2;
		break;
	case mnemonic::halt:
	case mnemonic::dummy:
		required = 1;
		break;
	default:
		break;
	}
	if (instruction.size() < required)
	{
		throw std::invalid_argument("オペランドが不足しています。対象の命令は " + instruction[0] + " です。");
	}
}
