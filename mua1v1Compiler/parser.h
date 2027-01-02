// トークン列をアセンブリL3に変換するパーサのヘッダ
// 変数とラベルの対応表の管理、トークンの分類、命令の発行を行う

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "Header.h"

// コード上の名前と変換後の管理番号の対応表
struct reference_table
{
    // コード上の名前
    std::string code_name = "";
    // 変換後の管理番号
    int after_number = 0;
};

// トークンが指定のニーモニックか調べる
inline bool token_is(const std::string& token, mnemonic op)
{
    return mnemonic_from_string(token) == op;
}

// トークン列をアセンブリL3に変換するパーサ
// 変数とラベルの対応表の管理、トークンの分類、命令の発行を行う
struct source_parser
{
    // 変換中のトークン列
    // 1トークンはトークン本体と場所の2要素で構成される
    const std::vector<std::string>& tokens;
    // 現在のトークンの位置
    // トークン1つ分は2要素なので2つ飛ばしで次のトークンに動く
    int position = 0;
    // 変数の対応表
    std::vector<reference_table> variable_list = {};
    // ラベルの対応表
    std::vector<reference_table> label_list = {};
    // 変数を追加する時に使う変数番号
    int var_number = 4;
    // 変換後のアセンブリL3
    std::vector<instruction> output = {};
    // 変換中の1命令のオペランド
    std::vector<std::string> one_output = {};
    // エラーメッセージ
    std::string& error_mes;

    // 構築時にトークン列とエラーメッセージの参照を受け取る
    source_parser(const std::vector<std::string>& tokens, std::string& error_mes)
        : tokens(tokens), error_mes(error_mes)
    {
    }

    // 現在のトークンが数字のみで構成されているか調べる
    bool current_token_is_number() const;

    // 対応表から名前に対応する管理番号を探す
    // 見つからなければnullopt
    static std::optional<int> find_number(const std::vector<reference_table>& table, const std::string& name);

    // 次のトークンに動く
    // トークンがなければエラーメッセージを書いてfalse
    bool advance(const std::string& context);

    // ラベルの対応表を作る
    // エラーならエラーメッセージを書いてfalse
    bool build_label_table();

    // 現在のトークンを変数の対応表に新規登録する
    // 変数名にできないトークンなら何もしない
    // 数字のみまたはメモリ容量超過ならエラーメッセージを書いてfalse
    bool register_variable();

    // 演算対象をレジスタに入れる
    // 変数なら変数番号を、数値なら即値命令を、インプットポートなら入力命令を発行してレジスタ番号を返す
    // どれにも当てはまらなければエラーメッセージを書いて空文字を返す
    // インプットポートの場合はポート番号分もトークンを進める
    std::string resolve_operand(const std::string& register_number);
};