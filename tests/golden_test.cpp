// golden_test.cpp : ゴールデン出力回帰テスト
//
// mua1v1_Sample/の全サンプルをコンパイルして変換し、
// その結果一式をtests/golden/の期待値と比較する。
// リファクタリング前後で機械語の生成が変わっていないかを確認するためのもの。
//
// 使い方:
// golden_test テスト実行
// golden_test --update ゴールデンを現在の出力で再生成
// ctest CMake経由でも実行できる

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <filesystem>
#include <sstream>
#include <stdexcept>

#include <windows.h>

namespace fs = std::filesystem;

// ゴールデンのディレクト名とサンプルのソースファイル
struct sample
{
    const char* name;
    const char* source;
};

// テスト対象の全サンプル
const std::vector<sample> samples = {
    { "arithmetic", "mua1v1_演算テスト.txt" },
    { "memory", "mua1v1_メモリテスト.txt" },
    { "fibonacci", "mua1v1_フィボナッチ数列.txt" },
    { "fibonacci8", "mua1v1_フィボナッチ数列8bit.txt" },
    { "bubblesort", "mua1v1_バブルソート.txt" },
    { "bouncing", "mua1v1_ずっと跳ね返る何か.txt" },
};

// UTF-8の文字列をワイド文字列に変換する
// 日本語のパスをCreateProcessWに渡すために必要
static std::wstring utf8_to_wide(const std::string& str)
{
    // 空文字列はそのまま返す
    if (str.empty())
    {
        return std::wstring();
    }
    // まず必要なバッファサイズを得る
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), nullptr, 0);
    std::wstring result(size, L'\0');
    // 実際に変換する
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &result[0], size);
    return result;
}

// 子プロセスの実行結果
struct process_result
{
    int exit_code = -1;
    std::string standard_output;
    std::string error_output;
};

// パイプで標準出力・標準エラーを受け取りながら子プロセスを実行する
static process_result run_process(const fs::path& exe, const std::vector<fs::path>& args, const fs::path& work_dir)
{
    // コマンドラインを組み立てる
    // パスに空白が入っても壊れないように引用する
    std::wstring command_line = L"\"" + exe.wstring() + L"\"";
    for (const auto& arg : args)
    {
        command_line += L" \"" + arg.wstring() + L"\"";
    }

    // 出力先のパイプを作る
    // セキュリティ属性で子プロセスへのハンドル継承を許可する
    SECURITY_ATTRIBUTES pipe_attribute{ sizeof(pipe_attribute), nullptr, TRUE };
    HANDLE standard_output_read = nullptr;
    HANDLE standard_output_write = nullptr;
    HANDLE error_output_read = nullptr;
    HANDLE error_output_write = nullptr;
    CreatePipe(&standard_output_read, &standard_output_write, &pipe_attribute, 0);
    CreatePipe(&error_output_read, &error_output_write, &pipe_attribute, 0);

    // 子プロセスの標準出力・標準エラーをパイプの書き込み側に向ける
    STARTUPINFOW startup{ sizeof(startup) };
    startup.hStdOutput = standard_output_write;
    startup.hStdError = error_output_write;
    startup.dwFlags |= STARTF_USESTDHANDLES;

    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, &command_line[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr,
                        work_dir.c_str(), &startup, &process))
    {
        throw std::runtime_error("プロセスを開始できませんでした: " + exe.string());
    }

    // 読み取りに回すので書き込み側は閉じる
    CloseHandle(standard_output_write);
    CloseHandle(error_output_write);

    // パイプから読み切る
    // 書き込み側がすべて閉じるとReadFileは0を返して終わる
    auto read_pipe = [](HANDLE handle)
    {
        std::string data;
        char buffer[4096];
        DWORD read_count = 0;
        while (ReadFile(handle, buffer, sizeof(buffer), &read_count, nullptr))
        {
            data.append(buffer, read_count);
        }
        return data;
    };
    std::string standard_output = read_pipe(standard_output_read);
    std::string error_output = read_pipe(error_output_read);

    // 子プロセスの終了を待って終了コードを得る
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exit_code = 0;
    GetExitCodeProcess(process.hProcess, &exit_code);

    // 使ったハンドルをすべて閉じる
    CloseHandle(standard_output_read);
    CloseHandle(error_output_read);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);

    return { (int)exit_code, standard_output, error_output };
}

// CRLFとLFの違いをテスト結果に影響させない
static std::string normalize(const std::string& data)
{
    std::string result;
    result.reserve(data.size());
    for (size_t i = 0; i < data.size(); i++)
    {
        // 改行はLF1文字に統一する
        if ('\r' == data[i] && i + 1 < data.size() && '\n' == data[i + 1])
        {
            continue;
        }
        result += data[i];
    }
    return result;
}

// ファイルを丸ごとバイト列として読み込む
static std::string read_file_bytes(const fs::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error("ファイルを開けませんでした: " + path.string());
    }
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

// 文字列をファイルに書き出す
static void write_file_bytes(const fs::path& path, const std::string& data)
{
    std::ofstream file(path, std::ios::binary);
    file.write(data.data(), static_cast<std::streamsize>(data.size()));
}

// ファイルを行ごとに読み込む
// 改行は取り除かれて各行は改行なしで格納される
static std::vector<std::string> read_lines(const fs::path& path)
{
    std::vector<std::string> lines;
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line))
    {
        lines.push_back(line);
    }
    return lines;
}

// 行をファイルに書き出す
// 行の区切りはLF
static void write_lines(const fs::path& path, const std::vector<std::string>& lines)
{
    std::ofstream file(path);
    for (const auto& line : lines)
    {
        file << line << '\n';
    }
}

// 実行したexeの位置から遡ってリポジトリのルートを探す
static fs::path find_repo_root()
{
    wchar_t module_path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, module_path, MAX_PATH);
    fs::path dir = fs::path(module_path).parent_path();
    // build/bin/Releaseなどから上ってサンプルのディレクトリを探す
    for (int i = 0; i < 8 && !fs::exists(dir / "mua1v1_Sample"); i++)
    {
        dir = dir.parent_path();
    }
    if (!fs::exists(dir / "mua1v1_Sample"))
    {
        throw std::runtime_error("mua1v1_Sample が見つかりません。リポジトリをビルドした後に実行してください。");
    }
    return dir;
}

// ビルドしたexeの場所を探す
static fs::path find_exe(const fs::path& repo_root, const std::string& name)
{
    // ビルド方法によって出力先が変わるので順に探す
    const std::vector<std::string> candidates = { "build/bin/Release", "build/bin", "build/bin/Debug" };
    for (const auto& candidate : candidates)
    {
        fs::path path = repo_root / candidate / utf8_to_wide(name);
        if (fs::exists(path))
        {
            return path;
        }
    }
    throw std::runtime_error(name + " が見つかりません。先にビルドしてください。");
}

// 成果物の一覧。ファイル名と内容の組
using artifacts = std::vector<std::pair<std::string, std::string>>;

// 各サンプルを一時ディレクトリで実行して成果物を作る
static artifacts collect_artifacts(const sample& item, const fs::path& compiler, const fs::path& converter, const fs::path& repo_root)
{
    artifacts result;

    // エラーログは実行ディレクトリに作られる
    // リポジトリを汚さないよう一時ディレクトリで実行する
    fs::path work_dir = fs::temp_directory_path() / ("golden-" + std::string(item.name) + "-" + std::to_string(GetTickCount()));
    fs::create_directories(work_dir);

    fs::path source = repo_root / "mua1v1_Sample" / utf8_to_wide(item.source);
    fs::path csv_path = work_dir / "output.csv";

    // mua1ソースコードをコンパイルする
    process_result compile = run_process(compiler, { source, csv_path }, work_dir);
    result.push_back({ "compile.exit", std::to_string(compile.exit_code) + "\n" });
    result.push_back({ "compile.stdout", normalize(compile.standard_output) });
    result.push_back({ "compile.stderr", normalize(compile.error_output) });

    // コンパイルが成功したらROMの配置方向の組み合わせごとにmcfunctionに変換する
    if (fs::exists(csv_path))
    {
        result.push_back({ "output.csv", normalize(read_file_bytes(csv_path)) });

        // コンパイラが書き出す方向ヘッダー行を置き換えて配置方向を網羅する
        const std::vector<std::string> directions = {
            "+X,+Z",
            "+X,-Z",
            "-X,+Z",
            "-X,-Z",
            "+Z,+X",
            "+Z,-X",
            "-Z,+X",
            "-Z,-X",
        };
        const std::vector<std::string> csv_lines = read_lines(csv_path);
        for (const auto& dir : directions)
        {
            // ファイル名に使う方向はカンマを省く
            std::string dir_name = dir;
            dir_name.erase(std::remove(dir_name.begin(), dir_name.end(), ','), dir_name.end());

            // 方向ヘッダー行を置き換えた変換用CSVを作る
            std::vector<std::string> dir_csv_lines = csv_lines;
            dir_csv_lines[1] = dir;
            fs::path dir_csv = work_dir / ("csv_" + dir_name + ".csv");
            write_lines(dir_csv, dir_csv_lines);

            fs::path dir_mcfunction = work_dir / ("mcfunction_" + dir_name + ".mcfunction");
            process_result convert = run_process(converter, { dir_csv, dir_mcfunction }, work_dir);
            result.push_back({ "convert_" + dir_name + ".exit", std::to_string(convert.exit_code) + "\n" });
            result.push_back({ "convert_" + dir_name + ".stderr", normalize(convert.error_output) });

            if (fs::exists(dir_mcfunction))
            {
                result.push_back({ "mcfunction_" + dir_name + ".mcfunction", normalize(read_file_bytes(dir_mcfunction)) });
            }
        }
    }

    // エラーログはコンパイラが成功時にも書く
    fs::path error_log = work_dir / "error_log.txt";
    if (fs::exists(error_log))
    {
        result.push_back({ "error_log.txt", normalize(read_file_bytes(error_log)) });
    }

    // 一時ディレクトリを掃除する
    fs::remove_all(work_dir);
    return result;
}

// ゴールデンを現在の出力で作り直す
static void update_golden(const fs::path& golden, const std::string& name, const artifacts& actual)
{
    // 古いゴールデンをすべて消してから書き直す
    fs::remove_all(golden);
    for (const auto& [file_name, content] : actual)
    {
        fs::path path = golden / utf8_to_wide(file_name);
        fs::create_directories(path.parent_path());
        write_file_bytes(path, content);
    }
    std::cout << "[更新] " << name << ": " << actual.size() << " ファイル\n";
}

// どこから違ったか一行目を表示する
static void report_difference(const std::string& name, const std::string& file_name, const std::string& actual, const std::string& expected)
{
    // 行ごとに進めて最初に違う行で止める
    std::istringstream actual_stream(actual);
    std::istringstream expected_stream(expected);
    std::string actual_line;
    std::string expected_line;
    int line_number = 1;
    while (std::getline(actual_stream, actual_line) && std::getline(expected_stream, expected_line))
    {
        if (actual_line != expected_line)
        {
            break;
        }
        line_number++;
    }
    std::cout << "[失敗] " << name << "/" << file_name << ": " << line_number << " 行目で違います ("
              << actual.size() << " バイト / 期待 " << expected.size() << " バイト)\n";
    std::cout << "        実際  : " << actual_line.substr(0, 120) << "\n";
    std::cout << "        期待値: " << expected_line.substr(0, 120) << "\n";
}

// 実際の出力とゴールデンを比較する
static bool check_golden(const fs::path& golden, const std::string& name, const artifacts& actual)
{
    // ゴールデンディレクトリ内のファイルを相対パスで集める
    std::map<std::string, std::string> expected;
    for (const auto& entry : fs::recursive_directory_iterator(golden))
    {
        if (entry.is_regular_file())
        {
            std::string file_name = fs::relative(entry.path(), golden).generic_string();
            expected[file_name] = normalize(read_file_bytes(entry.path()));
        }
    }
    std::map<std::string, std::string> actual_map(actual.begin(), actual.end());

    bool ok = true;
    // 実際にできたファイルごとに比較する
    for (const auto& [file_name, actual_content] : actual_map)
    {
        auto it = expected.find(file_name);
        if (expected.end() == it)
        {
            std::cout << "[失敗] " << name << "/" << file_name << ": ゴールデンにありません\n";
            ok = false;
            continue;
        }
        if (actual_content != it->second)
        {
            report_difference(name, file_name, actual_content, it->second);
            ok = false;
        }
    }
    // ゴールデンにあって実際にできないファイルも報告する
    for (const auto& [file_name, expected_content] : expected)
    {
        if (actual_map.end() == actual_map.find(file_name))
        {
            std::cout << "[失敗] " << name << "/" << file_name << ": 実際にはありません\n";
            ok = false;
        }
    }

    if (ok)
    {
        std::cout << "[成功] " << name << "\n";
    }
    return ok;
}

int main(int argc, char* argv[])
{
    // 引数の処理
    bool update = false;
    for (int i = 1; i < argc; i++)
    {
        if ("--update" == std::string(argv[i]))
        {
            update = true;
        }
        else
        {
            std::cerr << "使い方: golden_test [--update]\n";
            return 1;
        }
    }

    try
    {
        // リポジトリのルートと実行するexeを探す
        fs::path repo_root = find_repo_root();
        fs::path compiler = find_exe(repo_root, "mua1v1Compiler.exe");
        fs::path converter = find_exe(repo_root, "CREDJXXXVII_to_mcfunction.exe");

        bool all_ok = true;
        for (const auto& item : samples)
        {
            // ソースがないサンプルは失敗として報告する
            fs::path source = repo_root / "mua1v1_Sample" / utf8_to_wide(item.source);
            if (!fs::exists(source))
            {
                std::cout << "[失敗] " << item.name << ": ソースがありません (" << item.source << ")\n";
                all_ok = false;
                continue;
            }

            // サンプルを実行して成果物を作る
            artifacts actual = collect_artifacts(item, compiler, converter, repo_root);
            fs::path golden = repo_root / "tests" / "golden" / item.name;

            if (update)
            {
                // 指定があれば常に作り直す
                update_golden(golden, item.name, actual);
            }
            else if (!fs::exists(golden))
            {
                // ゴールデンは再生成可能なためリポジトリには含めない
                // 無いときは現在の出力でベースラインを生成する
                update_golden(golden, item.name, actual);
                std::cout << "[生成] " << item.name << ": ベースラインを作成しました。再実行で検証できます。\n";
            }
            else
            {
                // ゴールデンと比較する
                all_ok = check_golden(golden, item.name, actual) && all_ok;
            }
        }

        // 1つでも失敗があれば終了コード1
        if (!all_ok)
        {
            return 1;
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << "\n";
        return 1;
    }
    return 0;
}
