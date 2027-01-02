// muaL1をアセンブリL3に変換するcppファイルです
// 変数名と変数番号の管理なども行い、高級言語の皮を剥がして内部アセンブリに変換します
// エラーメッセージも出力します
// 出力はそのままassemblerL3.cppに送れるような形になっています
// 変数番号-1はゼロレジスタ、0は即値Aまたはアウトプット用一時変数、1は即値B、2と3は演算用一時変数として使用されます

#include <string>
#include <vector>
#include <optional>

#include "parser.h"

#include <iostream>

std::vector<instruction> compilerL1(std::vector<std::string> lexer_ed_code, std::string& error_mes)
{
    // トークン列をアセンブリL3に変換するパーサ
    source_parser parser(lexer_ed_code, error_mes);

    // ラベルの対応表を先に作る
    if (!parser.build_label_table())
    {
        return {};
    }

    // トークンの塊をアセンブリL3に変換する
    for (parser.position = 0; parser.position < lexer_ed_code.size(); parser.position += 2)
    {
        // 変換中の1命令のオペランドをリセットする
        parser.one_output = {};

        // 現在のトークンを変数として登録する
        // 数字のみまたは変数が増えすぎる場合はエラー
        if (!parser.register_variable())
        {
            return {};
        }

        // 変数に何かを入れる場合
        // 保存先はアウトプットポートまたは登録済みの変数
        const std::optional<int> destination_number = source_parser::find_number(parser.variable_list, lexer_ed_code[parser.position]);
        if (token_is(lexer_ed_code[parser.position], mnemonic::output) || destination_number)
        {
            // 保存先がアウトプットポートか
            bool output_port = false;
            // アウトプットポート番号
            std::string output_port_num = "";
            if (!token_is(lexer_ed_code[parser.position], mnemonic::output))
            {
                // 保存先が変数なら変数番号を入れる
                parser.one_output.push_back(std::to_string(*destination_number));
            }
            else
            {
                // 保存先がアウトプットポートならポート番号を読む
                if (parser.position + 2 < lexer_ed_code.size())
                {
                    parser.position += 2;
                }
                else
                {
                    error_mes = "アウトプットポート番号が指定されていません。場所は" + lexer_ed_code[parser.position + 1] + "です。";
                    return {};
                }
                if (string_to_int_check(lexer_ed_code[parser.position]))
                {
                    if (0 > std::stoi(lexer_ed_code[parser.position]) || g_cpu_spec.output_port_count - 1 < std::stoi(lexer_ed_code[parser.position]))
                    {
                        error_mes = "アウトプットポート番号は0から" + std::to_string(g_cpu_spec.output_port_count - 1) + "までです。場所は" + lexer_ed_code[parser.position + 1] + "です。";
                        return {};
                    }
                    parser.one_output.push_back("0");
                    output_port_num = std::to_string(std::stoi(lexer_ed_code[parser.position]));
                    output_port = true;
                }
                else
                {
                    error_mes = "アウトプットポート番号が指定されていません。場所は" + lexer_ed_code[parser.position + 1] + "です。";
                    return {};
                }
            }
            // 保存先の次に = があるか調べる
            if (!parser.advance(" = を使って変数に入れる値を記述してください。"))
            {
                return {};
            }
            if ("=" != lexer_ed_code[parser.position])
            {
                error_mes = "変数名の次に = がありません。場所は" + lexer_ed_code[parser.position + 1] + "です。";
                return {};
            }
            // = の次に1つ目の演算対象があるか調べる
            if (!parser.advance("1つ目の演算対象を記述してください。"))
            {
                return {};
            }
            // 1つ目の演算対象をレジスタに入れる
            // 変数か正常な範囲の数値かインプットポートか調べる
            if (parser.resolve_operand("0").empty())
            {
                return {};
            }
            // 1つ目の演算対象の次にトークンがあるか調べる
            // なければここまでで1つの命令として処理する
            if (parser.position + 2 < lexer_ed_code.size())
            {
                parser.position += 2;
            }
            else
            {
                // 1つ目の演算対象が数値なら即値レジスタ0をそのまま使う
                if (string_to_int_check(lexer_ed_code[parser.position]))
                {
                    parser.output.push_back({ mnemonic::add, { parser.one_output[0], "0", "-1" } });
                }
                else
                {
                    parser.output.push_back({ mnemonic::add, { parser.one_output[0], parser.one_output[1], "-1" } });
                }
                if (output_port)
                {
                    parser.output.push_back({ mnemonic::output, { output_port_num, "0" } });
                }
                break;
            }
            // 1つ目の演算対象の次に演算子があるか調べる
            // なければここまでで1つの命令として処理する
            if (!math_operator_from_string(lexer_ed_code[parser.position]))
            {
                // 演算記号がなかったためここまでで1つの命令として処理する
                parser.output.push_back({ mnemonic::add, { parser.one_output[0], parser.one_output[1], "-1" } });
                if (output_port)
                {
                    parser.output.push_back({ mnemonic::output, { output_port_num, "0" } });
                }
                // 演算子の位置まで進んだので1つ戻して次の命令として処理する
                parser.position -= 2;
                continue;
            }
            // 演算子を変換する
            // 直上で演算子の対応表にあることを確認済み
            const math_operator operation = *math_operator_from_string(lexer_ed_code[parser.position]);
            // 演算子の次に2つ目の演算対象があるか調べる
            if (!parser.advance("2つ目の演算対象を記述してください。"))
            {
                return {};
            }
            // 2つ目の演算対象をレジスタに入れる
            // 変数か正常な範囲の数値かインプットポートか調べる
            if (parser.resolve_operand("1").empty())
            {
                return {};
            }
            // 演算子ごとの命令の列を作る
            // 演算用一時変数は2と3を使う
            switch (operation)
            {
                case math_operator::add:
                    parser.output.push_back({ mnemonic::add, { parser.one_output[0], parser.one_output[1], parser.one_output[2] } });
                    break;
                case math_operator::sub:
                    parser.output.push_back({ mnemonic::sub, { parser.one_output[0], parser.one_output[1], parser.one_output[2] } });
                    break;
                case math_operator::mul:
                    parser.output.push_back({ mnemonic::mul, { parser.one_output[0], parser.one_output[1], parser.one_output[2] } });
                    break;
                case math_operator::div:
                    parser.output.push_back({ mnemonic::div, { parser.one_output[0], parser.one_output[1], parser.one_output[2] } });
                    break;
                case math_operator::mod:
                    parser.output.push_back({ mnemonic::mod, { parser.one_output[0], parser.one_output[1], parser.one_output[2] } });
                    break;
                // a or b は nand で作らないと直接計算できないため nand(a,a) と nand(b,b) で反転して nand に掛ける
                case math_operator::or_:
                    parser.output.push_back({ mnemonic::nand, { "2", parser.one_output[1], parser.one_output[1] } });
                    parser.output.push_back({ mnemonic::nand, { "3", parser.one_output[2], parser.one_output[2] } });
                    parser.output.push_back({ mnemonic::nand, { parser.one_output[0], "2", "3" } });
                    break;
                // a nor b は a or b の結果を反転する
                case math_operator::nor:
                    parser.output.push_back({ mnemonic::nand, { "2", parser.one_output[1], parser.one_output[1] } });
                    parser.output.push_back({ mnemonic::nand, { "3", parser.one_output[2], parser.one_output[2] } });
                    parser.output.push_back({ mnemonic::nand, { parser.one_output[0], "2", "3" } });
                    parser.output.push_back({ mnemonic::nand, { parser.one_output[0], parser.one_output[0], parser.one_output[0] } });
                    break;
                // a xor b は nand を4つ使った回路で実現する
                case math_operator::xor_:
                    parser.output.push_back({ mnemonic::nand, { "2", parser.one_output[1], parser.one_output[2] } });
                    parser.output.push_back({ mnemonic::nand, { "3", parser.one_output[1], "2" } });
                    parser.output.push_back({ mnemonic::nand, { "2", parser.one_output[2], "2" } });
                    parser.output.push_back({ mnemonic::nand, { parser.one_output[0], "2", "3" } });
                    break;
                // a xnor b は a xor b の結果を反転する
                case math_operator::xnor:
                    parser.output.push_back({ mnemonic::nand, { "2", parser.one_output[1], parser.one_output[2] } });
                    parser.output.push_back({ mnemonic::nand, { "3", parser.one_output[1], "2" } });
                    parser.output.push_back({ mnemonic::nand, { "2", parser.one_output[2], "2" } });
                    parser.output.push_back({ mnemonic::nand, { parser.one_output[0], "2", "3" } });
                    parser.output.push_back({ mnemonic::nand, { parser.one_output[0], parser.one_output[0], parser.one_output[0] } });
                    break;
                // a and b は nand(a,b) の結果を反転する
                case math_operator::and_:
                    parser.output.push_back({ mnemonic::nand, { parser.one_output[0], parser.one_output[1], parser.one_output[2] } });
                    parser.output.push_back({ mnemonic::nand, { parser.one_output[0], parser.one_output[0], parser.one_output[0] } });
                    break;
                case math_operator::nand:
                    parser.output.push_back({ mnemonic::nand, { parser.one_output[0], parser.one_output[1], parser.one_output[2] } });
                    break;
            }
            if (output_port)
            {
                parser.output.push_back({ mnemonic::output, { output_port_num, "0" } });
            }
            continue;
        }

        // 保存先でも制御命令でもない場合は無効なトークン
        if (parser.one_output.empty() && !token_is(lexer_ed_code[parser.position], mnemonic::if_) && !token_is(lexer_ed_code[parser.position], mnemonic::jump) && !token_is(lexer_ed_code[parser.position], mnemonic::label))
        {
            error_mes = "トークン " + lexer_ed_code[parser.position] + " は無効です。場所は " + lexer_ed_code[parser.position + 1] + "です。";
            return {};
        }

        // ifの場合
        if (token_is(lexer_ed_code[parser.position], mnemonic::if_))
        {
            // if の次にジャンプ条件があるか調べる
            if (!parser.advance("ジャンプ条件を記述してください。"))
            {
                return {};
            }
            // 1つ目の比較対象をレジスタに入れる
            // 変数か正常な範囲の数値かインプットポートか調べる
            if (parser.resolve_operand("0").empty())
            {
                return {};
            }
            // 1つ目の比較対象の次に比較記号があるか調べる
            if (!parser.advance("1つ目の比較対象を記述してください。"))
            {
                return {};
            }
            // 比較記号を変換する
            // 比較記号の対応表になければエラー
            const std::optional<comparison_operator> comparison = comparison_operator_from_string(lexer_ed_code[parser.position]);
            if (!comparison)
            {
                error_mes = lexer_ed_code[parser.position] + " は正しい比較記号ではありません。場所は" + lexer_ed_code[parser.position + 1] + "です。";
                return {};
            }
            // 比較記号の次に2つ目の比較対象があるか調べる
            if (!parser.advance("2つ目の比較対象を記述してください。"))
            {
                return {};
            }
            // 2つ目の比較対象をレジスタに入れる
            // 変数か正常な範囲の数値かインプットポートか調べる
            if (parser.resolve_operand("1").empty())
            {
                return {};
            }
            // ジャンプするラベル名があるか調べる
            if (!parser.advance("ジャンプするラベル名を記述してください。"))
            {
                return {};
            }
            // ジャンプするラベルが存在するか調べて、ラベル番号を取得する
            const std::optional<int> label_number = source_parser::find_number(parser.label_list, lexer_ed_code[parser.position]);
            if (!label_number)
            {
                error_mes = "ラベル名: " + lexer_ed_code[parser.position] + " は無効です。ラベルが見つかりませんでした。場所は" + lexer_ed_code[parser.position + 1] + "です。";
                return {};
            }
            parser.one_output.push_back(std::to_string(*label_number));

            // 比較記号ごとの命令の列を作る
            // 比較は引き算の結果のゼロフラグとキャリーフラグで判定する
            // a == b は a - b == 0、 a > b は a - b にキャリーがない
            switch (*comparison)
            {
                case comparison_operator::equal:
                    parser.output.push_back({ mnemonic::sub, { "-1", parser.one_output[0], parser.one_output[1] } });
                    parser.output.push_back({ mnemonic::if_, { "z", parser.one_output[2] } });
                    break;
                case comparison_operator::not_equal:
                    parser.output.push_back({ mnemonic::sub, { "-1", parser.one_output[0], parser.one_output[1] } });
                    parser.output.push_back({ mnemonic::if_, { "nz", parser.one_output[2] } });
                    break;
                case comparison_operator::greater:
                    parser.output.push_back({ mnemonic::sub, { "-1", parser.one_output[1], parser.one_output[0] } });
                    parser.output.push_back({ mnemonic::if_, { "nc", parser.one_output[2] } });
                    break;
                case comparison_operator::greater_equal:
                    parser.output.push_back({ mnemonic::sub, { "-1", parser.one_output[0], parser.one_output[1] } });
                    parser.output.push_back({ mnemonic::if_, { "c", parser.one_output[2] } });
                    break;
                case comparison_operator::less:
                    parser.output.push_back({ mnemonic::sub, { "-1", parser.one_output[0], parser.one_output[1] } });
                    parser.output.push_back({ mnemonic::if_, { "nc", parser.one_output[2] } });
                    break;
                case comparison_operator::less_equal:
                    parser.output.push_back({ mnemonic::sub, { "-1", parser.one_output[1], parser.one_output[0] } });
                    parser.output.push_back({ mnemonic::if_, { "c", parser.one_output[2] } });
                    break;
            }
            continue;
        }

        // jumpの場合
        if (token_is(lexer_ed_code[parser.position], mnemonic::jump))
        {
            // ジャンプするラベルがあるか調べる
            if (!parser.advance("ジャンプするラベルを記述してください。"))
            {
                return {};
            }
            // ジャンプするラベルが存在するか調べて、ラベル番号を取得する
            const std::optional<int> label_number = source_parser::find_number(parser.label_list, lexer_ed_code[parser.position]);
            if (!label_number)
            {
                error_mes = "ラベル名: " + lexer_ed_code[parser.position] + " は無効です。ラベルが見つかりませんでした。場所は" + lexer_ed_code[parser.position + 1] + "です。";
                return {};
            }
            parser.one_output.push_back(std::to_string(*label_number));
            parser.output.push_back({ mnemonic::jump, { parser.one_output[0] } });
            continue;
        }

        // labelはラベル番号に変換する
        if (token_is(lexer_ed_code[parser.position], mnemonic::label))
        {
            // ラベル名があるか調べる
            if (!parser.advance("ラベル名を記述してください。"))
            {
                return {};
            }
            // ラベルの対応表からラベル番号を探す
            const std::optional<int> label_number = source_parser::find_number(parser.label_list, lexer_ed_code[parser.position]);
            if (label_number)
            {
                parser.output.push_back({ mnemonic::label, { std::to_string(*label_number) } });
            }
            continue;
        }
    }

    // 命令の最後にCPUを停止させるhalt命令を入れて書き込まれていないROM領域を実行しないようにする
    parser.output.push_back({ mnemonic::halt });

    std::cout << "complete_assemblyL3の中身\n";
    for (const auto& inst : parser.output)
    {
        const std::vector<std::string> strings = strings_from_instruction(inst);
        for (const auto& s : strings)
        {
            std::cout << s << " ";
        }
        std::cout << "\n";
    }
    std::cout << "\n";

    return parser.output;
}