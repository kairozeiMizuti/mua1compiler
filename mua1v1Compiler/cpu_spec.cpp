// cpu_spec.hで宣言したCPU仕様の定義と読み込みを行うcppファイルです
// CPU仕様はINI形式のファイルで定義する
// ファイルの値は数値の形状だけを表し、命令の構造は instruction.h の列挙型が担う

#include <string>
#include <vector>
#include <fstream>
#include <filesystem>
#include <stdexcept>

#include "cpu_spec.h"

// 実行中のコンパイルで使うCPU仕様
// 値はload_cpu_specでINIファイルから埋められる
cpu_spec g_cpu_spec = {};

// 即値命令で扱える最大値
// データ幅のビット数だけで表すため2つの4ビットに収まる
int cpu_spec::immediate_max_value() const
{
    return (1 << data_width_bits) - 1;
}

// 文字列の前後の空白を除去する
static std::string trim(const std::string& str)
{
    const std::size_t first = str.find_first_not_of(" \t");
    if (std::string::npos == first)
    {
        return "";
    }
    const std::size_t last = str.find_last_not_of(" \t");
    return str.substr(first, last - first + 1);
}

// 文字列が0以上の整数なら整数に変換する
static int parse_int(const std::string& str, int line_number)
{
    if (str.empty())
    {
        throw std::runtime_error("CPU仕様ファイルの " + std::to_string(line_number) + " 行目に値がありません。");
    }
    // 数字以外の文字がないか調べる
    for (const char c : str)
    {
        if ('0' > c || '9' < c)
        {
            throw std::runtime_error("CPU仕様ファイルの " + std::to_string(line_number) + " 行目の値が数値ではありません。対象の値は " + str + " です。");
        }
    }
    try
    {
        return std::stoi(str);
    }
    catch (const std::out_of_range&)
    {
        throw std::runtime_error("CPU仕様ファイルの " + std::to_string(line_number) + " 行目の値が大きすぎます。対象の値は " + str + " です。");
    }
}

// CPU仕様ファイルを読み込む
// ファイルが存在しない場合や値が不正な場合は例外を投げる
void load_cpu_spec(const std::filesystem::path& path)
{
    std::ifstream file(path);

    // ファイルがなければエラー
    // コード内蔵のデフォルト値はなくINIファイルが唯一の情報源のため
    if (!file.is_open())
    {
        throw std::runtime_error("CPU仕様ファイルを開けませんでした。対象のファイルは " + path.string() + " です。");
    }

    std::string line;
    // [cpu]セクションの中かどうか
    bool in_cpu_section = false;
    // 各キーが読み込まれたかどうか
    // 読み込まれなかったキーは0のままになり後の整合性チェックで弾かれるが、ここで明示的に調べる
    bool seen[9] = { false, false, false, false, false, false, false, false, false };
    int line_number = 0;
    while (std::getline(file, line))
    {
        line_number += 1;

        // 最初の行のUTF-8のBOMを取り除く
        // 文字リテラルだと符号付きcharで値が変化するため整数リテラルで比較する
        if (1 == line_number && 3 <= line.size() &&
            0xEF == static_cast<unsigned char>(line[0]) &&
            0xBB == static_cast<unsigned char>(line[1]) &&
            0xBF == static_cast<unsigned char>(line[2]))
        {
            line = line.substr(3);
        }

        const std::string trimmed = trim(line);

        // 空行とコメントをスキップする
        if (trimmed.empty() || ';' == trimmed[0])
        {
            continue;
        }

        // セクション見出し
        if ('[' == trimmed[0])
        {
            in_cpu_section = ("[cpu]" == trimmed);
            continue;
        }

        // [cpu]セクション以外のキーはスキップする
        if (!in_cpu_section)
        {
            continue;
        }

        // キーと値を分割する
        const std::size_t separator = trimmed.find('=');
        if (std::string::npos == separator)
        {
            throw std::runtime_error("CPU仕様ファイルの " + std::to_string(line_number) + " 行目が不正です。");
        }
        const std::string key = trim(trimmed.substr(0, separator));
        const int value = parse_int(trim(trimmed.substr(separator + 1)), line_number);

        // キーごとの値を設定する
        if ("register_count" == key)
        {
            g_cpu_spec.register_count = value;
            seen[0] = true;
        }
        else if ("managed_register_count" == key)
        {
            g_cpu_spec.managed_register_count = value;
            seen[1] = true;
        }
        else if ("register_management_number" == key)
        {
            g_cpu_spec.register_management_number = value;
            seen[2] = true;
        }
        else if ("rom_instruction_count" == key)
        {
            g_cpu_spec.rom_instruction_count = value;
            seen[3] = true;
        }
        else if ("input_port_count" == key)
        {
            g_cpu_spec.input_port_count = value;
            seen[4] = true;
        }
        else if ("output_port_count" == key)
        {
            g_cpu_spec.output_port_count = value;
            seen[5] = true;
        }
        else if ("jump_address_bits" == key)
        {
            g_cpu_spec.jump_address_bits = value;
            seen[6] = true;
        }
        else if ("data_memory_bytes" == key)
        {
            g_cpu_spec.data_memory_bytes = value;
            seen[7] = true;
        }
        else if ("data_width_bits" == key)
        {
            g_cpu_spec.data_width_bits = value;
            seen[8] = true;
        }
        else
        {
            throw std::runtime_error("CPU仕様ファイルに不明なキーがあります。対象のキーは " + key + " です。場所は " + std::to_string(line_number) + " 行目です。");
        }
    }

    // 読み込まれなかったキーがないか調べる
    // キーの対応表は設定する場所と順番を揃えておく
    const std::vector<std::string> key_names = {
        "register_count",
        "managed_register_count",
        "register_management_number",
        "rom_instruction_count",
        "input_port_count",
        "output_port_count",
        "jump_address_bits",
        "data_memory_bytes",
        "data_width_bits",
    };
    for (std::size_t i = 0; i < key_names.size(); i++)
    {
        if (!seen[i])
        {
            throw std::runtime_error("CPU仕様ファイルにキーがありません。対象のキーは " + key_names[i] + " です。");
        }
    }

    // 値の整合性を調べる
    // レジスタの割当に使う数は1以上
    if (0 >= g_cpu_spec.register_count)
    {
        throw std::runtime_error("CPU仕様のレジスタの総数が0以下です。");
    }
    if (0 >= g_cpu_spec.managed_register_count)
    {
        throw std::runtime_error("CPU仕様のアセンブラが管理するレジスタの数が0以下です。");
    }
    // 管理するレジスタの数はレジスタの総数を超えられない
    if (g_cpu_spec.managed_register_count > g_cpu_spec.register_count)
    {
        throw std::runtime_error("CPU仕様の管理するレジスタの数がレジスタの総数を超えています。");
    }
    // レジスタ管理のメモリアクセスに使うレジスタの番地は0以上
    if (0 > g_cpu_spec.register_management_number)
    {
        throw std::runtime_error("CPU仕様のレジスタ管理のレジスタの番地が負です。");
    }
    // ROMに収まる命令の数は1以上
    if (0 >= g_cpu_spec.rom_instruction_count)
    {
        throw std::runtime_error("CPU仕様のROMに収まる命令の数が0以下です。");
    }
    // 入出力ポートの数は1以上
    if (0 >= g_cpu_spec.input_port_count || 0 >= g_cpu_spec.output_port_count)
    {
        throw std::runtime_error("CPU仕様の入出力ポートの数が0以下です。");
    }
    // ジャンプアドレスのビット数は1以上
    if (0 >= g_cpu_spec.jump_address_bits)
    {
        throw std::runtime_error("CPU仕様のジャンプアドレスのビット数が0以下です。");
    }
    // データメモリ容量は1バイト以上
    if (0 >= g_cpu_spec.data_memory_bytes)
    {
        throw std::runtime_error("CPU仕様のデータメモリ容量が0以下です。");
    }
    // 即値命令はデータを2つの4ビットに分けて格納するためデータ幅は8ビット以下
    if (8 < g_cpu_spec.data_width_bits)
    {
        throw std::runtime_error("CPU仕様のデータのビット数が8を超えています。");
    }
    // ジャンプアドレスの上位は1つのオペランドに収まるためジャンプアドレスはデータ幅+4ビット以下
    if (g_cpu_spec.jump_address_bits > g_cpu_spec.data_width_bits + 4)
    {
        throw std::runtime_error("CPU仕様のジャンプアドレスのビット数が大きすぎます。");
    }
}