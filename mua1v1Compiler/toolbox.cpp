// 色んなcppファイルで使うと思う関数をまとめた道具箱
// 各cppファイルで関数名が被るとまずいらしいから、各ファイルで使いそうな関数をここに書く

#include <string>
#include <vector>
#include <stdexcept>

#include "Header.h"

// stringがintに変換可能ならtrueを返す
bool string_to_int_check(std::string str)
{
    try
    {
        std::size_t pos = 0;
        static_cast<void>(std::stoi(str, &pos));
        return pos == str.size();
    }
    catch (const std::invalid_argument& e)
    {
        return false;
    }
    catch (const std::out_of_range& e)
    {
        return false;
    }
}

// 4ビットの10進数1文字と16進数1文字の対応
struct four_bit_info
{
    // 10進数の文字列
    const char* dec;
    // 16進数の文字列
    const char* hex;
};

// 0~15の10進数と16進数の対応表
// 実行時に構築するため現在はコード内蔵だが将来は外部ファイルから読み込める
static const std::vector<four_bit_info> four_bit_table = {
    { "0", "0" },
    { "1", "1" },
    { "2", "2" },
    { "3", "3" },
    { "4", "4" },
    { "5", "5" },
    { "6", "6" },
    { "7", "7" },
    { "8", "8" },
    { "9", "9" },
    { "10", "A" },
    { "11", "B" },
    { "12", "C" },
    { "13", "D" },
    { "14", "E" },
    { "15", "F" },
};

// 0~15を0~Fに変換する
std::string four_bit_DEC_to_HEX(std::string dec)
{
    for (const auto& info : four_bit_table)
    {
        if (dec == info.dec)
        {
            return info.hex;
        }
    }
    throw std::invalid_argument("4ビットの10進数として無効な値です。対象の値は " + dec + " です。");
}

// 1ニーモニック分の情報
// 命令名とニーモニックとmsa3エンコーディングを1つのテーブルで持つ
struct mnemonic_info
{
    // mua1の命令名
    const char* name;
    // ニーモニック
    mnemonic value;
    // msa3のエンコーディング
    // ラベルとダミーでは使われない
    instruction_encoding encoding;
};

// ニーモニックの対応表
// 実行時に構築するため現在はコード内蔵だが将来は外部ファイルから読み込める
static const std::vector<mnemonic_info> mnemonic_info_table = {
    // 保存レジスタ 対象レジスタA 対象レジスタB
    { "add", mnemonic::add, {
                                .opcode = msa3_opcode::add,
                                .role1 = operand_role::write_register,
                                .role2 = operand_role::read_register,
                                .role3 = operand_role::read_register,
                                .slot1 = msa3_slot::operand1,
                                .slot2 = msa3_slot::operand2,
                                .slot3 = msa3_slot::operand3,
                            } },
    // 保存レジスタ 対象レジスタA 対象レジスタB
    { "nand", mnemonic::nand, {
                                  .opcode = msa3_opcode::nand,
                                  .role1 = operand_role::write_register,
                                  .role2 = operand_role::read_register,
                                  .role3 = operand_role::read_register,
                                  .slot1 = msa3_slot::operand1,
                                  .slot2 = msa3_slot::operand2,
                                  .slot3 = msa3_slot::operand3,
                              } },
    // 保存レジスタ 対象レジスタA 対象レジスタB
    { "sub", mnemonic::sub, {
                                .opcode = msa3_opcode::sub,
                                .role1 = operand_role::write_register,
                                .role2 = operand_role::read_register,
                                .role3 = operand_role::read_register,
                                .slot1 = msa3_slot::operand1,
                                .slot2 = msa3_slot::operand2,
                                .slot3 = msa3_slot::operand3,
                            } },
    // 保存レジスタ 対象レジスタA 対象レジスタB
    { "mul", mnemonic::mul, {
                                .opcode = msa3_opcode::mul,
                                .role1 = operand_role::write_register,
                                .role2 = operand_role::read_register,
                                .role3 = operand_role::read_register,
                                .slot1 = msa3_slot::operand1,
                                .slot2 = msa3_slot::operand2,
                                .slot3 = msa3_slot::operand3,
                            } },
    // 保存レジスタ 対象レジスタA 対象レジスタB
    { "div", mnemonic::div, {
                                .opcode = msa3_opcode::div,
                                .role1 = operand_role::write_register,
                                .role2 = operand_role::read_register,
                                .role3 = operand_role::read_register,
                                .slot1 = msa3_slot::operand1,
                                .slot2 = msa3_slot::operand2,
                                .slot3 = msa3_slot::operand3,
                            } },
    // 保存レジスタ 対象レジスタA 対象レジスタB
    { "mod", mnemonic::mod, {
                                .opcode = msa3_opcode::mod,
                                .role1 = operand_role::write_register,
                                .role2 = operand_role::read_register,
                                .role3 = operand_role::read_register,
                                .slot1 = msa3_slot::operand1,
                                .slot2 = msa3_slot::operand2,
                                .slot3 = msa3_slot::operand3,
                            } },
    // 保存レジスタ 対象レジスタ
    // 3番目のスロットの0はインクリメントを表す
    { "inc", mnemonic::inc, {
                                .opcode = msa3_opcode::inc_dec,
                                .role1 = operand_role::write_register,
                                .role2 = operand_role::read_register,
                                .role3 = operand_role::none,
                                .slot1 = msa3_slot::operand1,
                                .slot2 = msa3_slot::operand2,
                                .slot3 = msa3_slot::zero,
                            } },
    // 保存レジスタ 対象レジスタ
    // 3番目のスロットの8はデクリメントを表す
    { "dec", mnemonic::dec, {
                                .opcode = msa3_opcode::inc_dec,
                                .role1 = operand_role::write_register,
                                .role2 = operand_role::read_register,
                                .role3 = operand_role::none,
                                .slot1 = msa3_slot::operand1,
                                .slot2 = msa3_slot::operand2,
                                .slot3 = msa3_slot::eight,
                            } },
    // 保存レジスタ 即値 0~255
    // 即値は上位4ビットと下位4ビットに分けて格納する
    { "imm", mnemonic::imm, {
                                .opcode = msa3_opcode::imm,
                                .role1 = operand_role::write_register,
                                .role2 = operand_role::value,
                                .role3 = operand_role::none,
                                .slot1 = msa3_slot::operand1,
                                .slot2 = msa3_slot::immediate_upper,
                                .slot3 = msa3_slot::immediate_lower,
                            } },
    // 保存レジスタ レジスタのアドレス メモリアドレス用
    { "mem_load", mnemonic::mem_load, {
                                          .opcode = msa3_opcode::mem_load,
                                          .role1 = operand_role::write_register,
                                          .role2 = operand_role::value,
                                          .role3 = operand_role::none,
                                          .slot1 = msa3_slot::operand1,
                                          .slot2 = msa3_slot::zero,
                                          .slot3 = msa3_slot::operand2,
                                      } },
    // レジスタのアドレス メモリアドレス用 読み出すレジスタ
    { "mem_store", mnemonic::mem_store, {
                                            .opcode = msa3_opcode::mem_store,
                                            .role1 = operand_role::value,
                                            .role2 = operand_role::read_register,
                                            .role3 = operand_role::none,
                                            .slot1 = msa3_slot::zero,
                                            .slot2 = msa3_slot::operand2,
                                            .slot3 = msa3_slot::operand1,
                                        } },
    // 書き込むメモリアドレス 上位4ビット レジスタのアドレス 読み出すストレージアドレス用
    { "sto_load", mnemonic::sto_load, {
                                          .opcode = msa3_opcode::sto_load,
                                          .role1 = operand_role::value,
                                          .role2 = operand_role::read_register,
                                          .role3 = operand_role::none,
                                          .slot1 = msa3_slot::zero,
                                          .slot2 = msa3_slot::operand1,
                                          .slot3 = msa3_slot::operand2,
                                      } },
    // レジスタのアドレス 書き込むストレージアドレス用 読み出すメモリアドレス 上位4ビット
    { "sto_store", mnemonic::sto_store, {
                                            .opcode = msa3_opcode::sto_store,
                                            .role1 = operand_role::write_register,
                                            .role2 = operand_role::value,
                                            .role3 = operand_role::none,
                                            .slot1 = msa3_slot::zero,
                                            .slot2 = msa3_slot::operand2,
                                            .slot3 = msa3_slot::operand1,
                                        } },
    // 保存レジスタ インプットポート
    { "input", mnemonic::input, {
                                    .opcode = msa3_opcode::input,
                                    .role1 = operand_role::write_register,
                                    .role2 = operand_role::value,
                                    .role3 = operand_role::none,
                                    .slot1 = msa3_slot::operand1,
                                    .slot2 = msa3_slot::zero,
                                    .slot3 = msa3_slot::operand2,
                                } },
    // アウトプットポート 読み出すレジスタ
    { "output", mnemonic::output, {
                                      .opcode = msa3_opcode::output,
                                      .role1 = operand_role::value,
                                      .role2 = operand_role::read_register,
                                      .role3 = operand_role::none,
                                      .slot1 = msa3_slot::zero,
                                      .slot2 = msa3_slot::operand2,
                                      .slot3 = msa3_slot::operand1,
                                  } },
    // オペランドなし
    { "halt", mnemonic::halt, {
                                  .opcode = msa3_opcode::halt,
                                  .role1 = operand_role::none,
                                  .role2 = operand_role::none,
                                  .role3 = operand_role::none,
                                  .slot1 = msa3_slot::zero,
                                  .slot2 = msa3_slot::zero,
                                  .slot3 = msa3_slot::zero,
                              } },
    // フラグ ジャンプするラベル
    // 分岐命令もオペコード15を共有する
    { "if", mnemonic::if_, {
                               .opcode = msa3_opcode::halt,
                               .role1 = operand_role::value,
                               .role2 = operand_role::value,
                               .role3 = operand_role::none,
                               .slot1 = msa3_slot::branch,
                               .slot2 = msa3_slot::operand2,
                               .slot3 = msa3_slot::empty,
                           } },
    // ジャンプするラベル
    // 2番目のスロットの8はジャンプを表す
    { "jump", mnemonic::jump, {
                                  .opcode = msa3_opcode::halt,
                                  .role1 = operand_role::value,
                                  .role2 = operand_role::none,
                                  .role3 = operand_role::none,
                                  .slot1 = msa3_slot::eight,
                                  .slot2 = msa3_slot::operand1,
                                  .slot3 = msa3_slot::empty,
                              } },
    // ラベルとダミーはmsa3に変換しないためエンコーディングを使わない
    { "label", mnemonic::label, {} },
    { "dummy", mnemonic::dummy, {} },
};

// 文字列をニーモニックに変換する
std::optional<mnemonic> mnemonic_from_string(const std::string& str)
{
    for (const auto& info : mnemonic_info_table)
    {
        if (str == info.name)
        {
            return info.value;
        }
    }
    return std::nullopt;
}

// ニーモニックを文字列に変換する
std::string mnemonic_to_string(mnemonic op)
{
    for (const auto& info : mnemonic_info_table)
    {
        if (op == info.value)
        {
            return info.name;
        }
    }
    // 表にないニーモニックは到達しない
    throw std::invalid_argument("無効なニーモニックです。");
}

// 1分岐条件分の情報
// 命令名と分岐条件とmsa3のオペランドの値を1つのテーブルで持つ
struct branch_condition_info
{
    // mua1の分岐条件名
    const char* name;
    // 分岐条件
    branch_condition value;
    // msa3の2番目のオペランドの値
    const char* msa3;
};

// 分岐条件の対応表
// 実行時に構築するため現在はコード内蔵だが将来は外部ファイルから読み込める
static const std::vector<branch_condition_info> branch_condition_table = {
    { "z", branch_condition::z, "4" },   // ゼロフラグがオンの時
    { "nz", branch_condition::nz, "6" }, // ゼロフラグがオフの時
    { "c", branch_condition::c, "5" },   // キャリーフラグがオンの時
    { "nc", branch_condition::nc, "7" }, // キャリーフラグがオフの時
};

// 文字列を分岐条件に変換する
std::optional<branch_condition> branch_condition_from_string(const std::string& str)
{
    for (const auto& info : branch_condition_table)
    {
        if (str == info.name)
        {
            return info.value;
        }
    }
    return std::nullopt;
}

// 分岐条件をmsa3の2番目のオペランドの値に変換する
std::string branch_condition_to_msa3(branch_condition condition)
{
    for (const auto& info : branch_condition_table)
    {
        if (condition == info.value)
        {
            return info.msa3;
        }
    }
    // 表にない分岐条件は到達しない
    throw std::invalid_argument("無効な分岐条件です。");
}

// 1演算子分の情報
// 演算子名と列挙値を1つのテーブルで持つ
struct math_operator_info
{
    // mua1の演算子名
    const char* name;
    // 演算子
    math_operator value;
};

// 演算子の対応表
// 実行時に構築するため現在はコード内蔵だが将来は外部ファイルから読み込める
static const std::vector<math_operator_info> math_operator_table = {
    { "+", math_operator::add },
    { "-", math_operator::sub },
    { "*", math_operator::mul },
    { "/", math_operator::div },
    { "%", math_operator::mod },
    { "or", math_operator::or_ },
    { "nor", math_operator::nor },
    { "xor", math_operator::xor_ },
    { "xnor", math_operator::xnor },
    { "and", math_operator::and_ },
    { "nand", math_operator::nand },
};

// 文字列を演算子に変換する
std::optional<math_operator> math_operator_from_string(const std::string& str)
{
    for (const auto& info : math_operator_table)
    {
        if (str == info.name)
        {
            return info.value;
        }
    }
    return std::nullopt;
}

// 1比較記号分の情報
// 比較記号名と列挙値を1つのテーブルで持つ
struct comparison_operator_info
{
    // mua1の比較記号名
    const char* name;
    // 比較記号
    comparison_operator value;
};

// 比較記号の対応表
// 実行時に構築するため現在はコード内蔵だが将来は外部ファイルから読み込める
static const std::vector<comparison_operator_info> comparison_operator_table = {
    { "==", comparison_operator::equal },
    { "!=", comparison_operator::not_equal },
    { ">", comparison_operator::greater },
    { ">=", comparison_operator::greater_equal },
    { "<", comparison_operator::less },
    { "<=", comparison_operator::less_equal },
};

// 文字列を比較記号に変換する
std::optional<comparison_operator> comparison_operator_from_string(const std::string& str)
{
    for (const auto& info : comparison_operator_table)
    {
        if (str == info.name)
        {
            return info.value;
        }
    }
    return std::nullopt;
}

// msa3のオペコードを文字列に変換する
std::string msa3_opcode_to_string(msa3_opcode opcode)
{
    return std::to_string(static_cast<int>(opcode));
}

// ニーモニックからエンコーディングを取り出す
// ラベルとダミーはmsa3に変換しないためnullopt
std::optional<instruction_encoding> instruction_encoding_of(mnemonic op)
{
    // ラベルとダミーはエンコーディングを持たない
    if (mnemonic::label == op || mnemonic::dummy == op)
    {
        return std::nullopt;
    }
    for (const auto& info : mnemonic_info_table)
    {
        if (op == info.value)
        {
            return info.encoding;
        }
    }
    // 表にないニーモニックは到達しない
    throw std::invalid_argument("無効なニーモニックです。");
}

// 命令のオペランドの数を調べる
// オペランドの役割がnoneではないオペランドの数が命令のオペランドの数
std::size_t instruction_operand_count(mnemonic op)
{
    // ラベルとダミーはエンコーディングを持たない
    // ラベルは1個、ダミーは0個のオペランドを持つ
    if (mnemonic::label == op)
    {
        return 1;
    }
    if (mnemonic::dummy == op)
    {
        return 0;
    }
    const instruction_encoding encoding = *instruction_encoding_of(op);
    std::size_t count = 0;
    if (operand_role::none != encoding.role1)
    {
        count += 1;
    }
    if (operand_role::none != encoding.role2)
    {
        count += 1;
    }
    if (operand_role::none != encoding.role3)
    {
        count += 1;
    }
    return count;
}