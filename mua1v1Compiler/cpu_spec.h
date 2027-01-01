// cpu_spec.h : CPU仕様の定義
//
// CREDJXXXVIIのハードウェアの形状をここで一元管理する
// デフォルト値はコード内蔵で、実行ファイルの隣のcpu_spec.iniがあれば上書きする
// オペコードの構造はinstruction.hの列挙型が担うため、ここには数値の形状だけを書く

#pragma once

#include <filesystem>

// CPU仕様
struct cpu_spec
{
	// CPUのレジスタの総数
	int register_count = 15;
	// アセンブラが管理するレジスタの数
	// 15番地はレジスタ管理のメモリアクセスに使用されるため14個
	int managed_register_count = 14;
	// レジスタ管理のメモリアクセスに使用するレジスタの番地
	int register_management_number = 15;
	// ROMに収まる命令の数
	int rom_instruction_count = 3712;
	// インプットポートの数
	int input_port_count = 16;
	// アウトプットポートの数
	int output_port_count = 16;
	// ジャンプアドレスのビット数
	int jump_address_bits = 12;
	// データメモリ容量(バイト)
	int data_memory_bytes = 256;
	// データのビット数
	// 即値命令はデータ幅のビット数を2つの4ビットに分けて格納する
	int data_width_bits = 8;

	// 即値命令で扱える最大値
	// データ幅のビット数だけで表すため2つの4ビットに収まる
	int immediate_max_value() const
	{
		return (1 << data_width_bits) - 1;
	}
};

// 実行中のコンパイルで使うCPU仕様
// cpu_spec.iniで上書きされる
extern cpu_spec g_cpu_spec;

// CPU仕様ファイルを読み込む
// ファイルが存在しない場合はデフォルト値のまま
// 値が不正な場合は例外を投げる
void load_cpu_spec(const std::filesystem::path& path);