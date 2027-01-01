// 色んなcppファイルで使うと思う関数をまとめた道具箱
// 各cppファイルで関数名が被るとまずいらしいから、各ファイルで使いそうな関数をここに書く

#include <string>
#include <stdexcept>
#include <map>

#include "Header.h"

// stringがintに変換可能ならtrueを返す
bool string_to_int_check(std::string str)
{
    try {
        std::size_t pos = 0;
        std::stoi(str, &pos);
        return pos == str.size();
    }
    catch (const std::invalid_argument& e) {
        return false;
    }
    catch (const std::out_of_range& e) {
        return false;
    }
}

// 0~15を0~Fに変換する
std::string four_bit_DEC_to_HEX(std::string dec)
{
    if ("0" == dec)
    {
        return "0";
    }
    else if ("1" == dec)
    {
        return "1";
    }
    else if ("2" == dec)
    {
        return "2";
    }
    else if ("3" == dec)
    {
        return "3";
    }
    else if ("4" == dec)
    {
        return "4";
    }
    else if ("5" == dec)
    {
        return "5";
    }
    else if ("6" == dec)
    {
        return "6";
    }
    else if ("7" == dec)
    {
        return "7";
    }
    else if ("8" == dec)
    {
        return "8";
    }
    else if ("9" == dec)
    {
        return "9";
    }
    else if ("10" == dec)
    {
        return "A";
    }
    else if ("11" == dec)
    {
        return "B";
    }
    else if ("12" == dec)
    {
        return "C";
    }
    else if ("13" == dec)
    {
        return "D";
    }
    else if ("14" == dec)
    {
        return "E";
    }
    else if ("15" == dec)
    {
        return "F";
    }
    throw std::invalid_argument("4ビットの10進数として無効な値です。対象の値は " + dec + " です。");
}

// 文字列をニーモニックに変換する
std::optional<mnemonic> mnemonic_from_string(const std::string& str)
{
    // ニーモニックと文字列の対応表
    static const std::map<std::string, mnemonic> mnemonic_table = {
        { "add", mnemonic::add },
        { "nand", mnemonic::nand },
        { "sub", mnemonic::sub },
        { "mul", mnemonic::mul },
        { "div", mnemonic::div },
        { "mod", mnemonic::mod },
        { "inc", mnemonic::inc },
        { "dec", mnemonic::dec },
        { "imm", mnemonic::imm },
        { "mem_load", mnemonic::mem_load },
        { "mem_store", mnemonic::mem_store },
        { "sto_load", mnemonic::sto_load },
        { "sto_store", mnemonic::sto_store },
        { "input", mnemonic::input },
        { "output", mnemonic::output },
        { "halt", mnemonic::halt },
        { "if", mnemonic::if_ },
        { "jump", mnemonic::jump },
        { "label", mnemonic::label },
        { "dummy", mnemonic::dummy },
    };
    auto it = mnemonic_table.find(str);
    if (mnemonic_table.end() == it)
    {
        return std::nullopt;
    }
    return it->second;
}

// ニーモニックを文字列に変換する
std::string mnemonic_to_string(mnemonic op)
{
    switch (op)
    {
    case mnemonic::add:
        return "add";
    case mnemonic::nand:
        return "nand";
    case mnemonic::sub:
        return "sub";
    case mnemonic::mul:
        return "mul";
    case mnemonic::div:
        return "div";
    case mnemonic::mod:
        return "mod";
    case mnemonic::inc:
        return "inc";
    case mnemonic::dec:
        return "dec";
    case mnemonic::imm:
        return "imm";
    case mnemonic::mem_load:
        return "mem_load";
    case mnemonic::mem_store:
        return "mem_store";
    case mnemonic::sto_load:
        return "sto_load";
    case mnemonic::sto_store:
        return "sto_store";
    case mnemonic::input:
        return "input";
    case mnemonic::output:
        return "output";
    case mnemonic::halt:
        return "halt";
    case mnemonic::if_:
        return "if";
    case mnemonic::jump:
        return "jump";
    case mnemonic::label:
        return "label";
    case mnemonic::dummy:
        return "dummy";
    }
    // 網羅していないニーモニックは到達しない
    throw std::invalid_argument("無効なニーモニックです。");
}

// 文字列を分岐条件に変換する
std::optional<branch_condition> branch_condition_from_string(const std::string& str)
{
    if ("z" == str)
    {
        return branch_condition::z;
    }
    if ("nz" == str)
    {
        return branch_condition::nz;
    }
    if ("c" == str)
    {
        return branch_condition::c;
    }
    if ("nc" == str)
    {
        return branch_condition::nc;
    }
    return std::nullopt;
}

// 分岐条件をmsa3の2番目のオペランドの値に変換する
std::string branch_condition_to_msa3(branch_condition condition)
{
    switch (condition)
    {
    case branch_condition::z:
        return "4";    // ゼロフラグがオンの時
    case branch_condition::c:
        return "5";    // キャリーフラグがオンの時
    case branch_condition::nz:
        return "6";    // ゼロフラグがオフの時
    case branch_condition::nc:
        return "7";    // キャリーフラグがオフの時
    }
    // 網羅していない分岐条件は到達しない
    throw std::invalid_argument("無効な分岐条件です。");
}

// msa3のオペコードを文字列に変換する
std::string msa3_opcode_to_string(msa3_opcode opcode)
{
    return std::to_string(static_cast<int>(opcode));
}

// ニーモニックからエンコーディングを取り出す
// labelとdummyはmsa3に変換しないため std::nullopt
std::optional<instruction_encoding> instruction_encoding_of(mnemonic op)
{
    switch (op)
    {
    // add 保存レジスタ 対象レジスタA 対象レジスタB
    case mnemonic::add:
        return instruction_encoding{
            .opcode = msa3_opcode::add,
            .role1 = operand_role::write_register,
            .role2 = operand_role::read_register,
            .role3 = operand_role::read_register,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::operand3,
        };
    // nand 保存レジスタ 対象レジスタA 対象レジスタB
    case mnemonic::nand:
        return instruction_encoding{
            .opcode = msa3_opcode::nand,
            .role1 = operand_role::write_register,
            .role2 = operand_role::read_register,
            .role3 = operand_role::read_register,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::operand3,
        };
    // sub 保存レジスタ 対象レジスタA 対象レジスタB
    case mnemonic::sub:
        return instruction_encoding{
            .opcode = msa3_opcode::sub,
            .role1 = operand_role::write_register,
            .role2 = operand_role::read_register,
            .role3 = operand_role::read_register,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::operand3,
        };
    // mul 保存レジスタ 対象レジスタA 対象レジスタB
    case mnemonic::mul:
        return instruction_encoding{
            .opcode = msa3_opcode::mul,
            .role1 = operand_role::write_register,
            .role2 = operand_role::read_register,
            .role3 = operand_role::read_register,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::operand3,
        };
    // div 保存レジスタ 対象レジスタA 対象レジスタB
    case mnemonic::div:
        return instruction_encoding{
            .opcode = msa3_opcode::div,
            .role1 = operand_role::write_register,
            .role2 = operand_role::read_register,
            .role3 = operand_role::read_register,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::operand3,
        };
    // mod 保存レジスタ 対象レジスタA 対象レジスタB
    case mnemonic::mod:
        return instruction_encoding{
            .opcode = msa3_opcode::mod,
            .role1 = operand_role::write_register,
            .role2 = operand_role::read_register,
            .role3 = operand_role::read_register,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::operand3,
        };
    // inc 保存レジスタ 対象レジスタ
    // 3番目のスロットの0はインクリメントを表す
    case mnemonic::inc:
        return instruction_encoding{
            .opcode = msa3_opcode::inc_dec,
            .role1 = operand_role::write_register,
            .role2 = operand_role::read_register,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::zero,
        };
    // dec 保存レジスタ 対象レジスタ
    // 3番目のスロットの8はデクリメントを表す
    case mnemonic::dec:
        return instruction_encoding{
            .opcode = msa3_opcode::inc_dec,
            .role1 = operand_role::write_register,
            .role2 = operand_role::read_register,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::eight,
        };
    // imm 保存レジスタ 即値(0~255)
    // 即値は上位4ビットと下位4ビットに分けて格納する
    case mnemonic::imm:
        return instruction_encoding{
            .opcode = msa3_opcode::imm,
            .role1 = operand_role::write_register,
            .role2 = operand_role::value,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::immediate_upper,
            .slot3 = msa3_slot::immediate_lower,
        };
    // mem_load 保存レジスタ レジスタのアドレス(メモリアドレス用)
    case mnemonic::mem_load:
        return instruction_encoding{
            .opcode = msa3_opcode::mem_load,
            .role1 = operand_role::write_register,
            .role2 = operand_role::value,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::zero,
            .slot3 = msa3_slot::operand2,
        };
    // mem_store レジスタのアドレス(メモリアドレス用) 読み出すレジスタ
    case mnemonic::mem_store:
        return instruction_encoding{
            .opcode = msa3_opcode::mem_store,
            .role1 = operand_role::value,
            .role2 = operand_role::read_register,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::zero,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::operand1,
        };
    // sto_load 書き込むメモリアドレス(上位4bit) レジスタのアドレス(読み出すストレージアドレス用)
    case mnemonic::sto_load:
        return instruction_encoding{
            .opcode = msa3_opcode::sto_load,
            .role1 = operand_role::value,
            .role2 = operand_role::read_register,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::zero,
            .slot2 = msa3_slot::operand1,
            .slot3 = msa3_slot::operand2,
        };
    // sto_store レジスタのアドレス(書き込むストレージアドレス用) 読み出すメモリアドレス(上位4bit)
    case mnemonic::sto_store:
        return instruction_encoding{
            .opcode = msa3_opcode::sto_store,
            .role1 = operand_role::write_register,
            .role2 = operand_role::value,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::zero,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::operand1,
        };
    // input 保存レジスタ インプットポート
    case mnemonic::input:
        return instruction_encoding{
            .opcode = msa3_opcode::input,
            .role1 = operand_role::write_register,
            .role2 = operand_role::value,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::operand1,
            .slot2 = msa3_slot::zero,
            .slot3 = msa3_slot::operand2,
        };
    // output アウトプットポート 読み出すレジスタ
    case mnemonic::output:
        return instruction_encoding{
            .opcode = msa3_opcode::output,
            .role1 = operand_role::value,
            .role2 = operand_role::read_register,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::zero,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::operand1,
        };
    // halt
    case mnemonic::halt:
        return instruction_encoding{
            .opcode = msa3_opcode::halt,
            .role1 = operand_role::none,
            .role2 = operand_role::none,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::zero,
            .slot2 = msa3_slot::zero,
            .slot3 = msa3_slot::zero,
        };
    // if フラグ ジャンプするラベル
    // 分岐命令もオペコード15を共有する
    case mnemonic::if_:
        return instruction_encoding{
            .opcode = msa3_opcode::halt,
            .role1 = operand_role::value,
            .role2 = operand_role::value,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::branch,
            .slot2 = msa3_slot::operand2,
            .slot3 = msa3_slot::empty,
        };
    // jump ジャンプするラベル
    // 2番目のスロットの8はジャンプを表す
    case mnemonic::jump:
        return instruction_encoding{
            .opcode = msa3_opcode::halt,
            .role1 = operand_role::value,
            .role2 = operand_role::none,
            .role3 = operand_role::none,
            .slot1 = msa3_slot::eight,
            .slot2 = msa3_slot::operand1,
            .slot3 = msa3_slot::empty,
        };
    // labelとdummyはmsa3に変換しない
    case mnemonic::label:
    case mnemonic::dummy:
        return std::nullopt;
    }
    // 網羅していないニーモニックは到達しない
    throw std::invalid_argument("無効なニーモニックです。");
}

// 命令のオペランドの数を調べる
// オペランドの役割がnoneではないオペランドの数が命令のオペランドの数
std::size_t instruction_operand_count(mnemonic op)
{
    // labelとdummyはエンコーディングを持たない
    // labelは1個、0個のオペランドを持つ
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