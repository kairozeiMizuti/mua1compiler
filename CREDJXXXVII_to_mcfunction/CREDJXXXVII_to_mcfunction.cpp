// CREDJXXXVII_to_mcfunction.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
// 0~Fのcsvで書かれたCREDJXXXVIIのプログラムを樽として設置できるmcfunctionファイルに変換します



#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <array>
#include <sstream>
#include <stdexcept>
#include <climits>

#include <windows.h>
#include <commdlg.h>

// CSVファイル読み込み
// 引数のパスが空ならファイル選択ダイアログを使う
bool readCSV(std::vector<std::string>& data, const std::filesystem::path& input_path)
{
    std::ifstream file;

    if (input_path.empty())
    {
        wchar_t filename[MAX_PATH] = L"msa3_program.csv";

        OPENFILENAMEW dialog{};
        dialog.lStructSize = sizeof(dialog);
        dialog.lpstrFile = filename;
        dialog.nMaxFile = MAX_PATH;
        dialog.lpstrFilter = L"CSVファイル (*.csv)\0*.csv\0";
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


// CSVファイル書き込み
// 引数のパスが空なら保存先選択ダイアログを使う
void writeCSV(const std::vector<std::string>& data, const std::filesystem::path& output_path)
{
    std::ofstream file;

    if (output_path.empty())
    {
        wchar_t filename[MAX_PATH] = L"romcode.mcfunction";

        OPENFILENAMEW dialog{};
        dialog.lStructSize = sizeof(dialog);
        dialog.lpstrFile = filename;
        dialog.nMaxFile = MAX_PATH;
        dialog.lpstrFilter = L"mcfunctionファイル (*.mcfunction)\0*.mcfunction\0";
        dialog.lpstrDefExt = L"mcfunction";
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

// 座標計算
std::array<int, 2> pos_calculation(int line_number, std::string first_direction, int first_direction_limit, std::string second_direction, int x_start, long long x_step_move, int z_start, long long z_step_move)
{
    int first_direction_step = line_number % first_direction_limit;
    int second_direction_step = line_number / first_direction_limit;
    long long x_pos = 0;
    long long z_pos = 0;
    if ("+X" == first_direction)
    {
        x_pos = x_start + x_step_move * first_direction_step;
        if ("+Z" == second_direction)
        {
            z_pos = z_start + z_step_move * second_direction_step;
        }
        else if ("-Z" == second_direction)
        {
            z_pos = z_start - z_step_move * second_direction_step;
        }
    }
    else if ("-X" == first_direction)
    {
        x_pos = x_start - x_step_move * first_direction_step;
        if ("+Z" == second_direction)
        {
            z_pos = z_start + z_step_move * second_direction_step;
        }
        else if ("-Z" == second_direction)
        {
            z_pos = z_start - z_step_move * second_direction_step;
        }
    }
    else if ("+Z" == first_direction)
    {
        z_pos = z_start + z_step_move * first_direction_step;
        if ("+X" == second_direction)
        {
            x_pos = x_start + x_step_move * second_direction_step;
        }
        else if ("-X" == second_direction)
        {
            x_pos = x_start - x_step_move * second_direction_step;
        }
    }
    else if ("-Z" == first_direction)
    {
        z_pos = z_start - z_step_move * first_direction_step;
        if ("+X" == second_direction)
        {
            x_pos = x_start + x_step_move * second_direction_step;
        }
        else if ("-X" == second_direction)
        {
            x_pos = x_start - x_step_move * second_direction_step;
        }
    }
    if (x_pos < INT_MIN || x_pos > INT_MAX || z_pos < INT_MIN || z_pos > INT_MAX)
    {
        throw std::out_of_range("ROMの配置座標が範囲外です。");
    }
    return std::array<int, 2> {static_cast<int>(x_pos), static_cast<int>(z_pos)};
}

// string をカンマの所で別要素の array にする
std::vector<std::string> comma_separate(std::string STR)
{
    std::stringstream inst_STR(STR);
    std::string value;
    std::vector<std::string> v;
    while (std::getline(inst_STR, value, ','))
    {
        v.push_back(value);
    }
    if (!STR.empty() && STR.back() == ',')
    {
        v.push_back("");
    }
    return v;
}

// 樽の中のアイテムの数を計算する
std::string item_in_barrel(std::string signal_power)
{
    if ("0" == signal_power)
    {
        return "0";
    }
    else if ("1" == signal_power)
    {
        return "4";
    }
    else if ("2" == signal_power)
    {
        return "8";
    }
    else if ("3" == signal_power)
    {
        return "12";
    }
    else if ("4" == signal_power)
    {
        return "17";
    }
    else if ("5" == signal_power)
    {
        return "21";
    }
    else if ("6" == signal_power)
    {
        return "25";
    }
    else if ("7" == signal_power)
    {
        return "29";
    }
    else if ("8" == signal_power)
    {
        return "34";
    }
    else if ("9" == signal_power)
    {
        return "38";
    }
    else if ("A" == signal_power)
    {
        return "42";
    }
    else if ("B" == signal_power)
    {
        return "46";
    }
    else if ("C" == signal_power)
    {
        return "51";
    }
    else if ("D" == signal_power)
    {
        return "55";
    }
    else if ("E" == signal_power)
    {
        return "60";
    }
    else if ("F" == signal_power)
    {
        return "64";
    }
    throw std::invalid_argument("信号強度が無効です。対象の値は " + signal_power + " です。");
}


// メイン処理
int main(int argc, char* argv[]) try
{
    // 引数: 入力ファイル.csv 出力ファイル.mcfunction
    // 引数なしならファイル選択ダイアログを使う
    std::filesystem::path input_path;
    std::filesystem::path output_path;
    if (0 < argc)
    {
        // CLIモードでは入出力パスを必ず明示する
        if (3 != argc)
        {
            std::cerr << "使い方: CREDJXXXVII_to_mcfunction.exe 入力ファイル.csv 出力ファイル.mcfunction\n";
            return 1;
        }
        input_path = argv[1];
        output_path = argv[2];
    }

    // CSV読み込み
    std::vector<std::string> input_data;
    if (!readCSV(input_data, input_path))
    {
        return 0;
    }
    if (input_data.empty())
    {
        throw std::invalid_argument("CSVファイルが空です。");
    }
    if (4 > input_data.size())
    {
        throw std::invalid_argument("CSVファイルにヘッダーまたはROMデータがありません。");
    }

    // mcfunctionに書き込む内容
    std::vector<std::string> output_data;

    // プログラムファイルの先頭の設定値を読み込み
    std::vector<std::string> HEADER0 = comma_separate(input_data[0]);
    std::vector<std::string> HEADER1 = comma_separate(input_data[1]);
    std::vector<std::string> HEADER2 = comma_separate(input_data[2]);
    if (3 != HEADER0.size() || 2 != HEADER1.size() || 3 != HEADER2.size())
    {
        throw std::invalid_argument("CSVヘッダーの項目数が正しくありません。");
    }

    // 読んだ内容がおかしければ終了
    for (int i = 0; i < 3; i++)
    {
        if (string_to_int_check(HEADER0[i]))
        {
            continue;
        }
        else
        {
            throw std::invalid_argument("開始座標が無効です。");
        }
    }
    for (int i = 0; i < 2; i++)
    {
        if ("+X" == HEADER1[i] || "-X" == HEADER1[i] || "+Z" == HEADER1[i] || "-Z" == HEADER1[i])
        {
            continue;
        }
        else
        {
            throw std::invalid_argument("方向の指定が無効です。");
        }
    }
    for (int i = 0; i < 3; i++)
    {
        if (string_to_int_check(HEADER2[i]))
        {
            continue;
        }
        else
        {
            throw std::invalid_argument("移動間隔または折り返し回数が無効です。");
        }
    }

    // X開始座標
    int x_start_pos = std::stoi(HEADER0[0]);

    // Y開始座標
    int y_start_pos = std::stoi(HEADER0[1]);

    // Z開始座標
    int z_start_pos = std::stoi(HEADER0[2]);

    // 最初に伸ばす方角
    std::string first_direction = HEADER1[0];

    // 折り返す方角
    std::string second_direction = HEADER1[1];
    if (first_direction[1] == second_direction[1])
    {
        throw std::invalid_argument("ROMの配置方向には異なる軸を指定してください。");
    }

    // xの樽の移動距離
    int x_step_move = std::stoi(HEADER2[0]);

    // zの樽の移動距離
    int z_step_move = std::stoi(HEADER2[1]);

    // 折り返すまでの樽数
    int limit_step = std::stoi(HEADER2[2]);
    if (limit_step <= 0)
    {
        throw std::invalid_argument("折り返し回数は1以上にしてください。");
    }

    // 今から変換する行の内容
    std::vector<std::string> rom_line;

    // y座標の計算結果を入れる
    int y_pos;

    // 樽に入れるアイテムの数
    std::string barrel_item;

    // 変換後のコマンドを入れてく
    std::string output_command;


    // 内容を表示
    std::cout << "読み込んだCREDJXXXVIIプログラムファイル\n";
    for (const auto& line : input_data)
    {
        std::cout << line << '\n';
    }


    // mcfunctionに変換
    if (y_start_pos < INT_MIN + 14 || input_data.size() - 4 > INT_MAX)
    {
        throw std::out_of_range("ROMの配置座標または行番号が範囲外です。");
    }
    for (std::size_t i = 3; i < input_data.size(); i++)
    {
        std::array<int, 2> x_z_pos = pos_calculation(static_cast<int>(i - 3), first_direction, limit_step, second_direction, x_start_pos, x_step_move, z_start_pos, z_step_move);
        rom_line = comma_separate(input_data[i]);
        if (8 != rom_line.size())
        {
            throw std::invalid_argument("ROMデータの各行は8桁の16進数で記述してください。");
        }
        for (int j = 0; j < 8; j++)
        {
            y_pos = y_start_pos - j * 2;
            output_data.push_back("setblock " + std::to_string(x_z_pos[0]) + " " + std::to_string(y_pos) + " " + std::to_string(x_z_pos[1]) + " minecraft:air");

            barrel_item = item_in_barrel(rom_line[j]);
            output_command = "setblock " + std::to_string(x_z_pos[0]) + " " + std::to_string(y_pos) + " " + std::to_string(x_z_pos[1]) + " minecraft:barrel{Items:[";
            for (int k = 0; k < 27; k++)
            {
                output_command += "{Slot:" + std::to_string(k) + "b,id:\"minecraft:redstone\",Count:" + barrel_item + "b},";
            }
            output_command += "]}";
            output_data.push_back(output_command);
        }
    }


    // 出力保存
    writeCSV(output_data, output_path);

    return 0;
}
catch (const std::exception& e)
{
    std::cerr << e.what() << "\n";
    return 1;
}