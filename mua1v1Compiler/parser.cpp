// トークン列をアセンブリL3に変換するパーサの実装

#include "parser.h"

// 変数名とラベル名に使用できない単語
static const std::vector<std::string> not_var_name = { "if", "jump", "label", "input", "output", "=" };

// 現在のトークンが数字のみで構成されているか調べる
bool source_parser::current_token_is_number() const
{
    return tokens[position].find_first_not_of("0123456789") == std::string::npos;
}

// 対応表から名前に対応する管理番号を探す
// 見つからなければnullopt
std::optional<int> source_parser::find_number(const std::vector<reference_table>& table, const std::string& name)
{
    for (const auto& entry : table)
    {
        if (name == entry.code_name)
        {
            return entry.after_number;
        }
    }
    return std::nullopt;
}

// 次のトークンに動く
// トークンがなければエラーメッセージを書いてfalse
bool source_parser::advance(const std::string& context)
{
    if (position + 2 < tokens.size())
    {
        position += 2;
        return true;
    }
    error_mes = tokens[position] + " の後に何も書かれていません。" + context + "場所は" + tokens[position + 1] + "です。";
    return false;
}

// ラベルの対応表を作る
// エラーならエラーメッセージを書いてfalse
bool source_parser::build_label_table()
{
    // ラベル番号
    int label_num = 0;
    for (position = 0; position < tokens.size(); position += 2)
    {
        if (!token_is(tokens[position], mnemonic::label))
        {
            continue;
        }
        if (position + 2 >= tokens.size())
        {
            error_mes = "ラベル名が記述されていません。場所は" + tokens[position + 1] + "です。";
            return false;
        }
        position += 2;
        // 変数名同様にラベル名に使用できない単語ならエラー
        // 演算子と比較記号はラベル名に使用できない
        if (math_operator_from_string(tokens[position]) || comparison_operator_from_string(tokens[position]))
        {
            error_mes = tokens[position] + " はラベル名として使用できません。場所は" + tokens[position + 1] + "です。";
            return false;
        }
        for (const auto& name : not_var_name)
        {
            if (tokens[position] == name)
            {
                error_mes = tokens[position] + " はラベル名として使用できません。場所は" + tokens[position + 1] + "です。";
                return false;
            }
        }
        if (tokens[position].find_first_not_of("0123456789") == std::string::npos)
        {
            error_mes = tokens[position] + " はラベル名として使用できません。場所は" + tokens[position + 1] + "です。";
            return false;
        }
        // ラベル名が既に使用されていないか調べる
        if (find_number(label_list, tokens[position]))
        {
            error_mes = tokens[position] + " はラベル名として既に使用されています。場所は" + tokens[position + 1] + "です。";
            return false;
        }
        label_list.push_back({ tokens[position], label_num });
        label_num += 1;
    }
    return true;
}

// 現在のトークンを変数の対応表に新規登録する
// 変数名にできないトークンなら何もしない
// 数字のみまたはメモリ容量超過ならエラーメッセージを書いてfalse
bool source_parser::register_variable()
{
    // 数字が先頭に来ている場合はおかしいのでエラー
    if (current_token_is_number())
    {
        error_mes = "変数名に数字のみは使用できません。場所は" + tokens[position + 1] + "です。";
        return false;
    }
    const std::string& name = tokens[position];
    // 登録済みの変数・演算子・比較記号・予約語・数値は変数名として登録しない
    if (find_number(variable_list, name) || math_operator_from_string(name) || comparison_operator_from_string(name))
    {
        return true;
    }
    for (const auto& reserved : not_var_name)
    {
        if (name == reserved)
        {
            return true;
        }
    }
    if (string_to_int_check(name))
    {
        return true;
    }
    // 変数を新規に登録する
    variable_list.push_back({ name, var_number });
    var_number += 1;
    // 変数の数がメモリ容量を超えたらエラーとする
    // 今後のバージョンでストレージが使用できるようになれば改善される可能性あり
    if (g_cpu_spec.data_memory_bytes <= var_number)
    {
        error_mes = "変数の数がメモリ容量を超えています。変数を削減してください。";
        return false;
    }
    return true;
}

// 演算対象をレジスタに入れる
// 変数なら変数番号を、数値なら即値命令を、インプットポートなら入力命令を発行してレジスタ番号を返す
// どれにも当てはまらなければエラーメッセージを書いて空文字を返す
// インプットポートの場合はポート番号分もトークンを進める
std::string source_parser::resolve_operand(const std::string& register_number)
{
    // 変数なら変数番号を入れる
    const std::optional<int> number = find_number(variable_list, tokens[position]);
    if (number)
    {
        one_output.push_back(std::to_string(*number));
        return register_number;
    }
    // 数値なら即値命令を発行する
    if (string_to_int_check(tokens[position]))
    {
        if (0 > std::stoi(tokens[position]))
        {
            error_mes = "数値が0より小さいです。このバージョンは負の数を使用できません。場所は" + tokens[position + 1] + "です。";
            return "";
        }
        if (g_cpu_spec.immediate_max_value() < std::stoi(tokens[position]))
        {
            error_mes = "数値が" + std::to_string(g_cpu_spec.immediate_max_value()) + "より大きいです。0から" + std::to_string(g_cpu_spec.immediate_max_value()) + "の範囲内にしてください。場所は" + tokens[position + 1] + "です。";
            return "";
        }
        output.push_back({ mnemonic::imm, { register_number, tokens[position] } });
        one_output.push_back(register_number);
        return register_number;
    }
    // インプットポートなら入力命令を発行する
    if (token_is(tokens[position], mnemonic::input))
    {
        if (position + 2 < tokens.size())
        {
            position += 2;
        }
        else
        {
            error_mes = "インプットポート番号が指定されていません。場所は" + tokens[position + 1] + "です。";
            return "";
        }
        if (string_to_int_check(tokens[position]))
        {
            if (0 > std::stoi(tokens[position]) || g_cpu_spec.input_port_count - 1 < std::stoi(tokens[position]))
            {
                error_mes = "インプットポート番号は0から" + std::to_string(g_cpu_spec.input_port_count - 1) + "までです。場所は" + tokens[position + 1] + "です。";
                return "";
            }
            output.push_back({ mnemonic::input, { register_number, std::to_string(std::stoi(tokens[position])) } });
            one_output.push_back(register_number);
            return register_number;
        }
        error_mes = "インプットポート番号が指定されていません。場所は" + tokens[position + 1] + "です。";
        return "";
    }
    // どれにも当てはまらなければ無効なトークン
    error_mes = "変数名が無効です。変数を初期化してから使用してください。場所は" + tokens[position + 1] + "です。";
    return "";
}