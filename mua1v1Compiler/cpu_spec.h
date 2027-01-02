// cpu_spec.h : CPU仕様の定義
//
// CREDJXXXVIIのハードウェアの形状をINIファイルで一元管理する
// 標準では実行ファイルの隣のcredjxxxvii.iniを読み込む
// --cpu-specで別の仕様ファイルを指定できる
// コード内蔵のデフォルト値はなくINIファイルが唯一の情報源
// オペコードの構造はinstruction.hの列挙型が担うため、ここには数値の形状だけを書く

#pragma once

#include <filesystem>

// CPU仕様
struct cpu_spec
{
    // CPUのレジスタの総数
    int register_count;
    // アセンブラが管理するレジスタの数
    // レジスタ管理のメモリアクセスに使う1つを引いた数
    int managed_register_count;
    // レジスタ管理のメモリアクセスに使用するレジスタの番地
    int register_management_number;
    // ROMに収まる命令の数
    int rom_instruction_count;
    // インプットポートの数
    int input_port_count;
    // アウトプットポートの数
    int output_port_count;
    // ジャンプアドレスのビット数
    int jump_address_bits;
    // データメモリ容量(バイト)
    int data_memory_bytes;
    // データのビット数
    // 即値命令はデータ幅のビット数を2つの4ビットに分けて格納する
    int data_width_bits;

    // 即値命令で扱える最大値
    // データ幅のビット数だけで表すため2つの4ビットに収まる
    int immediate_max_value() const
    {
        return (1 << data_width_bits) - 1;
    }
};

// 実行中のコンパイルで使うCPU仕様
// INIファイルで埋められる
extern cpu_spec g_cpu_spec;

// CPU仕様ファイルを読み込む
// ファイルが存在しない場合や値が不正な場合は例外を投げる
void load_cpu_spec(const std::filesystem::path& path);