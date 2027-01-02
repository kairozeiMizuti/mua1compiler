// コンパイラの字句解析を行うcppファイルです
// ソースコードをトークンに分割します
// トークンの1文字目がソースコードのどの行、どの列にあったかもセットで出力します
// トークンの位置とトークンは交互に出力されます


#include <string>
#include <vector>
#include <array>
#include <tuple>
#include <sstream>

#include "Header.h"


// 字句解析を行う
std::vector<std::string> lexer(std::vector<std::string> source_code)
{
    // 出力するトークン変換後のコード
	std::vector<std::string> lexer_ed;

    // 1文字ずつ分割する
    std::vector<char> one_char;

    // 文字の行と列
    std::vector<std::string> one_char_place;

    // 文字合体中のトークン
    std::string token = "";

    // トークンとして分割する文字
    std::array<char, 15> token_trigger1 = { ',' , '+', '-' , '*' , '/' , '%' , '(' , ')' , '{' , '}' , '[' , ']' , '=' , '>' , '<' };
    std::array<std::string, 4> token_trigger2 = { "==" , "!=" , ">=" , "<=" };

    // 溜まっているトークンを出力する
    auto flush_token = [&](int position)
    {
        if ("" != token)
        {
            lexer_ed.push_back(token);
            lexer_ed.push_back(one_char_place[position - token.size()]);
            token = "";
        }
    };

    // 1文字ずつ分割して文字と場所を入れてく
    for (int i = 0; i < source_code.size(); i++)
    {
        for (int j = 0; j < source_code[i].size(); j++)
        {
            // コメントの場合は登録しない
            if (j + 1 < source_code[i].size())
            {
                if ('/' == source_code[i][j] && '/' == source_code[i][j + 1])
                {
                    break;
                }
            }

            one_char.push_back(source_code[i][j]);
            one_char_place.push_back("行:" + std::to_string(i + 1) + " 列:" + std::to_string(j + 1));
        }
        one_char.push_back(' ');
        one_char_place.push_back("行:" + std::to_string(i + 1) + " 列:" + std::to_string(source_code[i].size() + 1));
    }

    // トークン単位に変換する
    for (int i = 0; i < one_char.size(); i++)
    {
        // 分割する文字だったなら token に1文字を追加する前にcontinueする
        bool token_hit = false;

        if (' ' == one_char[i])
        {
            flush_token(i);
            token_hit = true;
        }
        if (token_hit)
        {
            continue;
        }
        for (int j = 0; j < token_trigger2.size(); j++)
        {
            if (i + 1 < one_char.size())
            {
                char two_char[] = {one_char[i], one_char[i + 1]};
                if (token_trigger2[j] == std::string(two_char, 2))
                {
                    flush_token(i);
                    lexer_ed.push_back(token_trigger2[j]);
                    lexer_ed.push_back(one_char_place[i]);
                    token_hit = true;
                    //このfor内では==などの2文字の演算子を扱っているため、2文字分iを動かすためにここでi++する
                    i++;
                }
            }
        }
        if (token_hit)
        {
            continue;
        }
        for (int j = 0; j < token_trigger1.size(); j++)
        {
            if (token_trigger1[j] == one_char[i])
            {
                flush_token(i);
                lexer_ed.push_back(std::string(1, token_trigger1[j]));
                lexer_ed.push_back(one_char_place[i]);
                token_hit = true;
            }
        }
        if (token_hit)
        {
            continue;
        }
        token += one_char[i];
    }

    return lexer_ed;
}
