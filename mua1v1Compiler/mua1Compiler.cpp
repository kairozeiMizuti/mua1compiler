// mua1Compiler.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
// mua1言語で書かれたプログラムをCREDJXXXVII向けの樽生成mcfunctionに変換します

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <array>
#include <sstream>
#include <stdexcept>

#include <windows.h>
#include <commdlg.h>

#include "Header.h"

// CSVファイル読み込み
// 引数のパスが空ならファイル選択ダイアログを使う
static bool readCode(std::vector<std::string>& data, const std::filesystem::path& input_path)
{
    std::ifstream file;

    if (input_path.empty())
    {
        wchar_t filename[MAX_PATH] = L"";

        OPENFILENAMEW dialog{};
        dialog.lStructSize = sizeof(dialog);
        dialog.lpstrFile = filename;
        dialog.nMaxFile = MAX_PATH;
        dialog.lpstrFilter = L"txtファイル (*.txt)\0*.txt\0";
        dialog.Flags = OFN_FILEMUSTEXIST;

        // ファイル選択
        if (!GetOpenFileNameW(&dialog))
        {
            if (CommDlgExtendedError() != 0)
            {
                throw std::runtime_error("ファイルの選択に失敗しました。");
            }
            return false;
        }

        // ファイルを開く
        file.open(filename);
    }
    else
    {
        // ファイルを開く
        file.open(input_path);
    }

    if (!file.is_open())
    {
        throw std::runtime_error("入力ファイルを開けませんでした。");
    }

    std::string line;

    while (std::getline(file, line))
    {
        data.push_back(line);
    }

    if (file.bad() || !file.eof())
    {
        throw std::runtime_error("入力ファイルの読み込みに失敗しました。");
    }
    return true;
}

// エラーログ書き込み
static void writeERROR(const std::string error_mes)
{
    std::ofstream file("error_log.txt");

    file << error_mes << std::endl;

    file.close();
}

// CSVファイル書き込み
// 引数のパスが空なら保存先選択ダイアログを使う
static void writeCSV(const std::vector<std::string>& data, const std::filesystem::path& output_path)
{
    std::ofstream file;

    if (output_path.empty())
    {
        wchar_t filename[MAX_PATH] = L"msa3_program.csv";

        OPENFILENAMEW dialog{};
        dialog.lStructSize = sizeof(dialog);
        dialog.lpstrFile = filename;
        dialog.nMaxFile = MAX_PATH;
        dialog.lpstrFilter = L"CSVファイル (*.csv)\0*.csv\0";
        dialog.lpstrDefExt = L"csv";
        dialog.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;

        // 保存先選択
        if (!GetSaveFileNameW(&dialog))
        {
            return;
        }

        // ファイルを開く
        file.open(filename);
    }
    else
    {
        // ファイルを開く
        file.open(output_path);
    }

    if (!file.is_open())
    {
        std::cout << "保存エラー\n";
        return;
    }

    for (const auto& line : data)
    {
        file << line << '\n';
    }
}


int main(int argc, char* argv[])
try
{
    // 引数: 入力ファイル.txt 出力ファイル.csv [--cpu-spec 仕様ファイル.ini]
    // 引数がなければ入力も出力もファイル選択ダイアログを使う
    // --cpu-spec でCPU仕様ファイルを指定できる。指定がなければ実行ファイルの隣のcredjxxxvii.iniを使う
    std::filesystem::path input_path;
    std::filesystem::path output_path;
    std::filesystem::path cpu_spec_path;

    // --cpu-spec とその値を取り出し、残りを位置引数として集める
    std::vector<std::string> positional;
    for (int i = 1; i < argc; i++)
    {
        if ("--cpu-spec" == std::string(argv[i]))
        {
            if (i + 1 >= argc)
            {
                std::cerr << "--cpu-spec には仕様ファイルのパスを指定してください。\n";
                return 1;
            }
            cpu_spec_path = argv[++i];
        }
        else
        {
            positional.push_back(argv[i]);
        }
    }

    // 位置引数があるならCLIモードで入出力パスを使う
    // 位置引数がなければ入出力パスが空のままになりファイル選択ダイアログになる
    if (0 < positional.size())
    {
        if (2 != positional.size())
        {
            std::cerr << "使い方: mua1v1Compiler.exe 入力ファイル.txt 出力ファイル.csv [--cpu-spec 仕様ファイル.ini]\n";
            return 1;
        }
        input_path = positional[0];
        output_path = positional[1];
    }

    // CPU仕様ファイルを読み込む
    // --cpu-spec がなければ実行ファイルの隣のcredjxxxvii.iniを標準で読む
    wchar_t module_path[MAX_PATH] = L"";
    GetModuleFileNameW(nullptr, module_path, MAX_PATH);
    if (cpu_spec_path.empty())
    {
        cpu_spec_path = std::filesystem::path(module_path).parent_path() / "credjxxxvii.ini";
    }
    load_cpu_spec(cpu_spec_path);

    // エラーメッセージを入れる
    std::string error_mes = "エラーはありません";

    // エラーメッセージが更新されていたらエラー内容を出力する
    const std::string default_error_mes = error_mes;

    // mua1ソースコード読み込み
    std::vector<std::string> input_data;
    if (!readCode(input_data, input_path))
    {
        return 0;
    }

    // 字句解析を行った後のコード
    std::vector<std::string> lexer_ed = lexer(input_data);

    std::vector<instruction> assemblyL3 = compilerL1(lexer_ed, error_mes);

    writeERROR(error_mes);

    if (default_error_mes != error_mes)
    {
        std::cout << "エラーが発生しました\n";
        std::cout << "エラー内容 : " + error_mes + "\n";

        return 1;
    }

    std::vector<allocated_instruction> assemblyL2 = assemblerL3(assemblyL3);

    std::vector<instruction> assemblyL1 = assemblerL2(assemblyL2);

    // アセンブリL1からmsa3(16進数)に変換後のコード
    std::vector<std::string> msa3 = assemblerL1(assemblyL1);

    // msa3をCREDJXXXVIIのROMの形に合うように変換する
    std::vector<std::string> CREDJXXXVII_program = msa3_to_CREDJXXXVII(msa3);

    writeCSV(CREDJXXXVII_program, output_path);

    return 0;
}
catch (const std::exception& e)
{
    writeERROR(e.what());
    std::cerr << e.what() << "\n";
    return 1;
}