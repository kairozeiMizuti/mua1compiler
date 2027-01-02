// instruction.h : アセンブリ命令の型定義
//
// ニーモニック、msa3オペコード、分岐条件、mua1の演算子と比較記号の列挙型と
// 命令を1つのビット列として定義するエンコーディングテーブルをここに置く
// 命令の本体は文字列のままパイプラインを流れるため、文字列との対応を一元管理する

#pragma once

#include <string>
#include <vector>
#include <array>
#include <cstdint>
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
    z,  // ゼロフラグがオンの時
    nz, // ゼロフラグがオフの時
    c,  // キャリーフラグがオンの時
    nc, // キャリーフラグがオフの時
};

// mua1の演算子
// 変数に入れる値の式で2つの値をまとめるときに使う
// orとandと xorは C++ の予約語のためアンダースコア付き
enum class math_operator
{
    add,
    sub,
    mul,
    div,
    mod,
    or_,
    nor,
    xor_,
    xnor,
    and_,
    nand,
};

// mua1の比較記号
// if命令の条件式で2つの値を比べるときに使う
enum class comparison_operator
{
    equal,
    not_equal,
    greater,
    greater_equal,
    less,
    less_equal,
};

// 命令のオペランドの役割
enum class operand_role
{
    // 使われないオペランド
    none,
    // 書き込みレジスタ
    write_register,
    // 読み出しレジスタ
    read_register,
    // 変換なしのままの値
    value,
};

// msa3の各スロットに入れるもの
// スロット0はオペコード専用
enum class msa3_slot
{
    // 定数の0
    zero,
    // 命令の1番目のオペランド
    operand1,
    // 命令の2番目のオペランド
    operand2,
    // 命令の3番目のオペランド
    operand3,
    // 定数の8
    eight,
    // 分岐条件
    branch,
    // 即値の上位4ビット
    immediate_upper,
    // 即値の下位4ビット
    immediate_lower,
    // 空
    empty,
};

// 1命令
// ニーモニックと最大3個のオペランドを持つ
// オペランドはレジスタ番号や値の文字列
// 命令使われないオペランドは空文字
struct instruction
{
    // ニーモニック
    mnemonic op = mnemonic::dummy;
    // オペランド 1番目 2番目 3番目
    std::array<std::string, 3> operands = { "", "", "" };
};

// レジスタファイルの中身
// レジスタ管理のメモリアクセスに使われるレジスタを除いた14個のレジスタ
// 空のレジスタは空文字
// 先頭にゼロレジスタの-1を挿入して15個として扱う場所もある
using register_file = std::vector<std::string>;

// レジスタ割り当て後の1命令
// 命令本体と実行前後のレジスタの中身を持つ
struct allocated_instruction
{
    // 命令本体
    instruction inst = {};
    // 命令の実行前のレジスタの中身
    register_file before_exe_reg = {};
    // 命令の実行後のレジスタの中身
    register_file after_exe_reg = {};
};

// 1命令のエンコーディング
// 1命令を1つの64ビット列として定義する
//
// ビット配置:
//   0〜3:   msa3のオペコード
//   4〜5:   1番目のオペランドの役割
//   6〜7:   2番目のオペランドの役割
//   8〜9:   3番目のオペランドの役割
//   10〜13: msa3のスロット1に入れるもの
//   14〜17: msa3のスロット2に入れるもの
//   18〜21: msa3のスロット3に入れるもの
//
// オペランドの役割は2ビット、スロットは4ビットで表すため
// 命令の構造は22ビットに収まり、64ビット列に余裕を持って収まる
struct instruction_encoding
{
    // msa3のオペコード
    msa3_opcode opcode;
    // 1番目のオペランドの役割
    operand_role role1;
    // 2番目のオペランドの役割
    operand_role role2;
    // 3番目のオペランドの役割
    operand_role role3;
    // msa3のスロット1に入れるもの
    msa3_slot slot1;
    // msa3のスロット2に入れるもの
    msa3_slot slot2;
    // msa3のスロット3に入れるもの
    msa3_slot slot3;
};

// ニーモニックからエンコーディングを取り出す
// labelとdummyはmsa3に変換しないためstd::nullopt
std::optional<instruction_encoding> instruction_encoding_of(mnemonic op);

// 文字列をニーモニックに変換する。無効な文字列ならstd::nullopt
std::optional<mnemonic> mnemonic_from_string(const std::string& str);

// ニーモニックを文字列に変換する
std::string mnemonic_to_string(mnemonic op);

// 文字列を分岐条件に変換する。無効な文字列なら std::nullopt
std::optional<branch_condition> branch_condition_from_string(const std::string& str);

// 分岐条件をmsa3の2番目のオペランドの値に変換する
std::string branch_condition_to_msa3(branch_condition condition);

// 文字列を演算子に変換する。無効な文字列なら std::nullopt
std::optional<math_operator> math_operator_from_string(const std::string& str);

// 文字列を比較記号に変換する。無効な文字列なら std::nullopt
std::optional<comparison_operator> comparison_operator_from_string(const std::string& str);

// msa3のオペコードを文字列に変換する
std::string msa3_opcode_to_string(msa3_opcode opcode);

// 命令のオペランドの数を調べる
// オペランドの役割がnoneではないオペランドの数が命令のオペランドの数
std::size_t instruction_operand_count(mnemonic op);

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
    // オペランドの数を調べる
    const std::size_t required = instruction_operand_count(*op);
    if (instruction.size() < required + 1)
    {
        throw std::invalid_argument("オペランドが不足しています。対象の命令は " + instruction[0] + " です。");
    }
}

// 文字列の列から命令を組み立てる
// 0番目がニーモニック 1番目以降がオペランド
// オペランドは先頭から順に格納され最大3個
inline instruction instruction_from_strings(const std::vector<std::string>& strings)
{
    instruction inst;
    inst.op = mnemonic_from_string(strings[0]).value_or(mnemonic::dummy);
    for (std::size_t i = 1; i < strings.size() && i <= 3; i++)
    {
        inst.operands[i - 1] = strings[i];
    }
    return inst;
}

// 命令を文字列の列に変換する
// ニーモニックの次に埋まっているオペランドを順に並べる
// 空のオペランドは並べないので文字列の列の形と一致する
inline std::vector<std::string> strings_from_instruction(const instruction& inst)
{
    std::vector<std::string> strings = { mnemonic_to_string(inst.op) };
    for (const std::string& operand : inst.operands)
    {
        if ("" == operand)
        {
            break;
        }
        strings.push_back(operand);
    }
    return strings;
}

// 命令のオペランドの数を確認する
// オペランドは先頭から詰めて格納されるため空文字まで数える
inline void check_instruction_size(const instruction& inst)
{
    // オペランドの数を調べる
    const std::size_t required = instruction_operand_count(inst.op);
    std::size_t present = 0;
    for (const std::string& operand : inst.operands)
    {
        if ("" == operand)
        {
            break;
        }
        present += 1;
    }
    if (present < required)
    {
        throw std::invalid_argument("オペランドが不足しています。対象の命令は " + mnemonic_to_string(inst.op) + " です。");
    }
}