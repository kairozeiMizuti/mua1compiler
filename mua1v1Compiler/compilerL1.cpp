// muaL1をアセンブリL3に変換するcppファイルです
// 変数名と変数番号の管理なども行い、高級言語の皮を剥がして内部アセンブリに変換します
// エラーメッセージも出力します
// 出力はそのままassemblerL3.cppに送れるような形になっています
// 変数番号-1はゼロレジスタ、0は即値Aまたはアウトプット用一時変数、1は即値B、2と3は演算用一時変数として使用されます

#include <string>
#include <vector>

#include "Header.h"

#include <iostream>

struct reference_table
{
	// コード上の名前
	std::string code_name = "";
	// 変換後の管理番号
	int after_number = 0;
};

// トークンが指定のニーモニックか調べる
static bool token_is(const std::string& token, mnemonic op)
{
	return mnemonic_from_string(token) == op;
}

std::vector<std::vector<std::string>> compilerL1(std::vector<std::string> lexer_ed_code, std::string& error_mes)
{
	// 演算用記号
	const std::vector<std::string> math_symbol = { "+", "-", "*", "/", "%", "or", "nor", "xor", "xnor", "and", "nand" };

	// 比較用記号
	const std::vector<std::string> comparison_symbol = { "==", "!=", ">", ">=", "<", "<=" };

	// 変数に使用できない単語
	const std::vector<std::string> not_var_name = { "if", "jump", "label", "input", "output", "="};

	// 変換後のcomplete_assemblyL3を入れる
	std::vector<std::vector<std::string>> complete_assemblyL3 = {};

	// 変換中の1命令assemblyL3のメモ
	std::vector<std::string> one_assemblyL3 = {};

	// 変数の対応表
	std::vector<reference_table> variable_list = {};

	// ラベルの対応表
	std::vector<reference_table> label_list = {};

	// 変数を追加する時に使う変数番号
	int var_number = 4;

	// 正しいトークンが並んでるか調べるときに使う
	bool abnormal = false;

	// ラベルの対応表を先に作る

	// ラベル番号
	int label_num = 0;

	for (int i = 0; i < lexer_ed_code.size(); i += 2)
	{
		if (token_is(lexer_ed_code[i], mnemonic::label))
		{
			if (i + 2 < lexer_ed_code.size())
			{
				i += 2;
				// 変数名同様にラベル名に使用できない単語ならエラー
				for (int j = 0; j < math_symbol.size(); j++)
				{
					if (lexer_ed_code[i] == math_symbol[j])
					{
						error_mes = lexer_ed_code[i] + " はラベル名として使用できません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
				}
				for (int j = 0; j < comparison_symbol.size(); j++)
				{
					if (lexer_ed_code[i] == comparison_symbol[j])
					{
						error_mes = lexer_ed_code[i] + " はラベル名として使用できません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
				}
				for (int j = 0; j < not_var_name.size(); j++)
				{
					if (lexer_ed_code[i] == not_var_name[j])
					{
						error_mes = lexer_ed_code[i] + " はラベル名として使用できません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
				}
				if (lexer_ed_code[i].find_first_not_of("0123456789") == std::string::npos)
				{
					error_mes = lexer_ed_code[i] + " はラベル名として使用できません。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				for (int j = 0; j < label_list.size(); j++)
				{
					if (label_list[j].code_name == lexer_ed_code[i])
					{
						error_mes = lexer_ed_code[i] + " はラベル名として既に使用されています。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
				}
				label_list.push_back({ lexer_ed_code[i], label_num });
				label_num += 1;
			}
			else
			{
				error_mes = "ラベル名が記述されていません。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
		}
	}

	// トークンの塊をアセンブリL3に変換する

	for (int i = 0; i < lexer_ed_code.size(); i += 2)
	{
		abnormal = false;

		one_assemblyL3 = {};

		// 数字が先頭に来ている場合はおかしいのでエラー

		if (lexer_ed_code[i].find_first_not_of("0123456789") == std::string::npos)
		{
			error_mes = "変数名に数字のみは使用できません。場所は" + lexer_ed_code[i + 1] + "です。";
			return {};
		}

		// 変数名に問題が無ければ変数を新規に登録する

		// 変数名として登録する
		bool add_var = true;
		for (int j = 0; j < variable_list.size(); j++)
		{
			if (lexer_ed_code[i] == variable_list[j].code_name)
			{
				add_var = false;
			}
		}
		for (int j = 0; j < math_symbol.size(); j++)
		{
			if (lexer_ed_code[i] == math_symbol[j])
			{
				add_var = false;
			}
		}
		for (int j = 0; j < comparison_symbol.size(); j++)
		{
			if (lexer_ed_code[i] == comparison_symbol[j])
			{
				add_var = false;
			}
		}
		for (int j = 0; j < not_var_name.size(); j++)
		{
			if (lexer_ed_code[i] == not_var_name[j])
			{
				add_var = false;
			}
		}
		if (string_to_int_check(lexer_ed_code[i]))
		{
			add_var = false;
		}
		if (add_var)
		{
			variable_list.push_back({ lexer_ed_code[i], var_number });
			var_number += 1;
			// 変数の数がメモリ容量を超えたらエラーとする
			// (今後のバージョンでストレージが使用できるようになれば改善される可能性あり)
			if (255 < var_number)
			{
				error_mes = "変数の数がメモリ容量を超えています。変数を削減してください。";
				return {};
			}
		}

		// 変数に何かを入れる場合

		for (std::size_t j = 0; token_is(lexer_ed_code[i], mnemonic::output) || j < variable_list.size(); j++)
		{
			if (token_is(lexer_ed_code[i], mnemonic::output) || lexer_ed_code[i] == variable_list[j].code_name)
			{
				// 保存先がアウトプットポート
				bool output_port = false;
				// アウトプットポート番号
				std::string output_port_num = "";
				if (!token_is(lexer_ed_code[i], mnemonic::output))
				{
					one_assemblyL3.push_back(std::to_string(variable_list[j].after_number));
				}
				else if (token_is(lexer_ed_code[i], mnemonic::output))
				{
					if (i + 2 < lexer_ed_code.size())
					{
						i += 2;
					}
					else
					{
						error_mes = "アウトプットポート番号が指定されていません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
					if (string_to_int_check(lexer_ed_code[i]))
					{
						if (0 > std::stoi(lexer_ed_code[i]) || 15 < std::stoi(lexer_ed_code[i]))
						{
							error_mes = "アウトプットポート番号は0から15までです。場所は" + lexer_ed_code[i + 1] + "です。";
							return {};
						}
						one_assemblyL3.push_back("0");
						output_port_num = std::to_string(std::stoi(lexer_ed_code[i]));
						output_port = true;
					}
					else
					{
						error_mes = "アウトプットポート番号が指定されていません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
				}
				if (i + 2 < lexer_ed_code.size())
				{
					i += 2;
				}
				else
				{
					error_mes = lexer_ed_code[i] + " の後に何も書かれていません。 = を使って変数に入れる値を記述してください。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				if ("=" != lexer_ed_code[i])
				{
					error_mes = "変数名の次に = がありません。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				if (i + 2 < lexer_ed_code.size())
				{
					i += 2;
				}
				else
				{
					error_mes = lexer_ed_code[i] + " の後に何も書かれていません。1つ目の演算対象を記述してください。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				abnormal = true;	// =の次に変数か正常な範囲の数値があるか調べる
				for (int k = 0; k < variable_list.size(); k++)
				{
					if (lexer_ed_code[i] == variable_list[k].code_name)
					{
						one_assemblyL3.push_back(std::to_string(variable_list[k].after_number));
						abnormal = false;
						break;
					}
				}
				if (string_to_int_check(lexer_ed_code[i]))
				{
					if (0 > std::stoi(lexer_ed_code[i]))
					{
						error_mes = "数値が0より小さいです。このバージョンは負の数を使用できません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
					if (255 < std::stoi(lexer_ed_code[i]))
					{
						error_mes = "数値が255より大きいです。0から255の範囲内にしてください。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
					complete_assemblyL3.push_back({ "imm", "0", lexer_ed_code[i]});
					one_assemblyL3.push_back("0");
					abnormal = false;
				}
				if (token_is(lexer_ed_code[i], mnemonic::input))
				{
					if (i + 2 < lexer_ed_code.size())
					{
						i += 2;
					}
					else
					{
						error_mes = "インプットポート番号が指定されていません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
					if (string_to_int_check(lexer_ed_code[i]))
					{
						if (0 > std::stoi(lexer_ed_code[i]) || 15 < std::stoi(lexer_ed_code[i]))
						{
							error_mes = "インプットポート番号は0から15までです。場所は" + lexer_ed_code[i + 1] + "です。";
							return {};
						}
						complete_assemblyL3.push_back({ "input", "0", std::to_string(std::stoi(lexer_ed_code[i]))});
						one_assemblyL3.push_back("0");
						abnormal = false;
					}
					else
					{
						error_mes = "インプットポート番号が指定されていません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
				}
				if (abnormal)
				{
					error_mes = "変数名が無効です。変数を初期化してから使用してください。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				if (i + 2 < lexer_ed_code.size())
				{
					i += 2;
				}
				else
				{
					if (string_to_int_check(lexer_ed_code[i]))
					{
						complete_assemblyL3.push_back({ "add", one_assemblyL3[0], "0", "-1"});
					}
					else
					{
						complete_assemblyL3.push_back({ "add", one_assemblyL3[0], one_assemblyL3[1], "-1"});
					}
					if (output_port)
					{
						complete_assemblyL3.push_back({ "output", output_port_num, "0" });
					}
					break;
				}
				abnormal = true;	// 変数 = 変数or数値 の後に正しい演算記号があるか調べる　なければ次の命令として処理する
				for (int k = 0; k < math_symbol.size(); k++)
				{
					if (math_symbol[k] == lexer_ed_code[i])
					{
						abnormal = false;
					}
				}
				if (abnormal)
				{
					// 演算記号がなかったためここまでで1つの命令として処理する
					complete_assemblyL3.push_back({ "add", one_assemblyL3[0], one_assemblyL3[1], "-1" });
					if (output_port)
					{
						complete_assemblyL3.push_back({ "output", output_port_num, "0" });
					}
					i -= 2;
					break;
				}
				const std::string& operation = lexer_ed_code[i];
				if (i + 2 < lexer_ed_code.size())
				{
					i += 2;
				}
				else
				{
					error_mes = lexer_ed_code[i] + " の後に何も書かれていません。2つ目の演算対象を記述してください。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				abnormal = true;	// 演算記号の次に変数か正常な範囲の数値があるか調べる
				for (int k = 0; k < variable_list.size(); k++)
				{
					if (lexer_ed_code[i] == variable_list[k].code_name)
					{
						one_assemblyL3.push_back(std::to_string(variable_list[k].after_number));
						abnormal = false;
						break;
					}
				}
				if (string_to_int_check(lexer_ed_code[i]))
				{
					if (0 > std::stoi(lexer_ed_code[i]))
					{
						error_mes = "数値が0より小さいです。このバージョンは負の数を使用できません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
					if (255 < std::stoi(lexer_ed_code[i]))
					{
						error_mes = "数値が255より大きいです。0から255の範囲内にしてください。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
					complete_assemblyL3.push_back({ "imm", "1", lexer_ed_code[i] });
					one_assemblyL3.push_back("1");
					abnormal = false;
				}
				if (token_is(lexer_ed_code[i], mnemonic::input))
				{
					if (i + 2 < lexer_ed_code.size())
					{
						i += 2;
					}
					else
					{
						error_mes = "インプットポート番号が指定されていません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
					if (string_to_int_check(lexer_ed_code[i]))
					{
						if (0 > std::stoi(lexer_ed_code[i]) || 15 < std::stoi(lexer_ed_code[i]))
						{
							error_mes = "インプットポート番号は0から15までです。場所は" + lexer_ed_code[i + 1] + "です。";
							return {};
						}
						complete_assemblyL3.push_back({ "input", "1", std::to_string(std::stoi(lexer_ed_code[i])) });
						one_assemblyL3.push_back("1");
						abnormal = false;
					}
					else
					{
						error_mes = "インプットポート番号が指定されていません。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
				}
				if (abnormal)
				{
					error_mes = "変数名が無効です。変数を初期化してから使用してください。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				if ("+" == operation)
				{
					complete_assemblyL3.push_back({ "add", one_assemblyL3[0], one_assemblyL3[1], one_assemblyL3[2] });
				}
				else if ("-" == operation)
				{
					complete_assemblyL3.push_back({ "sub", one_assemblyL3[0], one_assemblyL3[1], one_assemblyL3[2] });
				}
				else if ("*" == operation)
				{
					complete_assemblyL3.push_back({ "mul", one_assemblyL3[0], one_assemblyL3[1], one_assemblyL3[2] });
				}
				else if ("/" == operation)
				{
					complete_assemblyL3.push_back({ "div", one_assemblyL3[0], one_assemblyL3[1], one_assemblyL3[2] });
				}
				else if ("%" == operation)
				{
					complete_assemblyL3.push_back({ "mod", one_assemblyL3[0], one_assemblyL3[1], one_assemblyL3[2] });
				}
				else if ("or" == operation)
				{
					complete_assemblyL3.push_back({ "nand", "2", one_assemblyL3[1], one_assemblyL3[1] });
					complete_assemblyL3.push_back({ "nand", "3", one_assemblyL3[2], one_assemblyL3[2] });
					complete_assemblyL3.push_back({ "nand", one_assemblyL3[0], "2", "3"});
				}
				else if ("nor" == operation)
				{
					complete_assemblyL3.push_back({ "nand", "2", one_assemblyL3[1], one_assemblyL3[1] });
					complete_assemblyL3.push_back({ "nand", "3", one_assemblyL3[2], one_assemblyL3[2] });
					complete_assemblyL3.push_back({ "nand", one_assemblyL3[0], "2", "3" });
					complete_assemblyL3.push_back({ "nand", one_assemblyL3[0], one_assemblyL3[0], one_assemblyL3[0] });
				}
				else if ("xor" == operation)
				{
					complete_assemblyL3.push_back({ "nand", "2", one_assemblyL3[1], one_assemblyL3[2] });
					complete_assemblyL3.push_back({ "nand", "3", one_assemblyL3[1], "2"});
					complete_assemblyL3.push_back({ "nand", "2", one_assemblyL3[2], "2"});
					complete_assemblyL3.push_back({ "nand", one_assemblyL3[0], "2", "3" });
				}
				else if ("xnor" == operation)
				{
					complete_assemblyL3.push_back({ "nand", "2", one_assemblyL3[1], one_assemblyL3[2] });
					complete_assemblyL3.push_back({ "nand", "3", one_assemblyL3[1], "2" });
					complete_assemblyL3.push_back({ "nand", "2", one_assemblyL3[2], "2" });
					complete_assemblyL3.push_back({ "nand", one_assemblyL3[0], "2", "3" });
					complete_assemblyL3.push_back({ "nand", one_assemblyL3[0], one_assemblyL3[0], one_assemblyL3[0] });
				}
				else if ("and" == operation)
				{
					complete_assemblyL3.push_back({ "nand", one_assemblyL3[0], one_assemblyL3[1], one_assemblyL3[2] });
					complete_assemblyL3.push_back({ "nand", one_assemblyL3[0], one_assemblyL3[0], one_assemblyL3[0] });
				}
				else if ("nand" == operation)
				{
					complete_assemblyL3.push_back({ "nand", one_assemblyL3[0], one_assemblyL3[1], one_assemblyL3[2] });
				}
				if (output_port)
				{
					complete_assemblyL3.push_back({ "output", output_port_num, "0" });
				}
				break;
			}
		}
		
		// ifの場合

		if (one_assemblyL3.empty() && !token_is(lexer_ed_code[i], mnemonic::if_) && !token_is(lexer_ed_code[i], mnemonic::jump) && !token_is(lexer_ed_code[i], mnemonic::label))
		{
			error_mes = "トークン " + lexer_ed_code[i] + " は無効です。場所は " + lexer_ed_code[i + 1] + "です。";
			return {};
		}

		if (token_is(lexer_ed_code[i], mnemonic::if_))
		{
			if (i + 2 < lexer_ed_code.size())
			{
				i += 2;
			}
			else
			{
				error_mes = lexer_ed_code[i] + " の後に何も書かれていません。ジャンプ条件を記述してください。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
			abnormal = true;	// if の後に正しい変数or数値があるか調べる　なければ次の命令として処理する
			for (int k = 0; k < variable_list.size(); k++)
			{
				if (lexer_ed_code[i] == variable_list[k].code_name)
				{
					one_assemblyL3.push_back(std::to_string(variable_list[k].after_number));
					abnormal = false;
					break;
				}
			}
			if (string_to_int_check(lexer_ed_code[i]))
			{
				if (0 > std::stoi(lexer_ed_code[i]))
				{
					error_mes = "数値が0より小さいです。このバージョンは負の数を使用できません。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				if (255 < std::stoi(lexer_ed_code[i]))
				{
					error_mes = "数値が255より大きいです。0から255の範囲内にしてください。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				complete_assemblyL3.push_back({ "imm", "0", lexer_ed_code[i] });
				one_assemblyL3.push_back("0");
				abnormal = false;
			}
			if (token_is(lexer_ed_code[i], mnemonic::input))
			{
				if (i + 2 < lexer_ed_code.size())
				{
					i += 2;
				}
				else
				{
					error_mes = "インプットポート番号が指定されていません。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				if (string_to_int_check(lexer_ed_code[i]))
				{
					if (0 > std::stoi(lexer_ed_code[i]) || 15 < std::stoi(lexer_ed_code[i]))
					{
						error_mes = "インプットポート番号は0から15までです。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
					complete_assemblyL3.push_back({ "input", "0", std::to_string(std::stoi(lexer_ed_code[i])) });
					one_assemblyL3.push_back("0");
					abnormal = false;
				}
				else
				{
					error_mes = "インプットポート番号が指定されていません。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
			}
			if (abnormal)
			{
				error_mes = "変数名が無効です。変数を初期化してから使用してください。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
			if (i + 2 < lexer_ed_code.size())
			{
				i += 2;
			}
			else
			{
				error_mes = lexer_ed_code[i] + " の後に何も書かれていません。1つ目の比較対象を記述してください。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
			abnormal = true;	// 比較対象1の次に正しい比較記号があるか調べる
			for (int j = 0; j < comparison_symbol.size(); j++)
			{
				if (comparison_symbol[j] == lexer_ed_code[i])
				{
					abnormal = false;
				}
			}
			if (abnormal)
			{
				error_mes = lexer_ed_code[i] + " は正しい比較記号ではありません。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
			const std::string& comparison = lexer_ed_code[i];
			if (i + 2 < lexer_ed_code.size())
			{
				i += 2;
			}
			else
			{
				error_mes = lexer_ed_code[i] + " の後に何も書かれていません。2つ目の比較対象を記述してください。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
			abnormal = true;	// if の後に正しい変数or数値があるか調べる　なければ次の命令として処理する
			for (int k = 0; k < variable_list.size(); k++)
			{
				if (lexer_ed_code[i] == variable_list[k].code_name)
				{
					one_assemblyL3.push_back(std::to_string(variable_list[k].after_number));
					abnormal = false;
					break;
				}
			}
			if (string_to_int_check(lexer_ed_code[i]))
			{
				if (0 > std::stoi(lexer_ed_code[i]))
				{
					error_mes = "数値が0より小さいです。このバージョンは負の数を使用できません。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				if (255 < std::stoi(lexer_ed_code[i]))
				{
					error_mes = "数値が255より大きいです。0から255の範囲内にしてください。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				complete_assemblyL3.push_back({ "imm", "1", lexer_ed_code[i] });
				one_assemblyL3.push_back("1");
				abnormal = false;
			}
			if (token_is(lexer_ed_code[i], mnemonic::input))
			{
				if (i + 2 < lexer_ed_code.size())
				{
					i += 2;
				}
				else
				{
					error_mes = "インプットポート番号が指定されていません。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
				if (string_to_int_check(lexer_ed_code[i]))
				{
					if (0 > std::stoi(lexer_ed_code[i]) || 15 < std::stoi(lexer_ed_code[i]))
					{
						error_mes = "インプットポート番号は0から15までです。場所は" + lexer_ed_code[i + 1] + "です。";
						return {};
					}
					complete_assemblyL3.push_back({ "input", "1", std::to_string(std::stoi(lexer_ed_code[i])) });
					one_assemblyL3.push_back("1");
					abnormal = false;
				}
				else
				{
					error_mes = "インプットポート番号が指定されていません。場所は" + lexer_ed_code[i + 1] + "です。";
					return {};
				}
			}
			if (abnormal)
			{
				error_mes = "変数名が無効です。変数を初期化してから使用してください。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
			if (i + 2 < lexer_ed_code.size())
			{
				i += 2;
			}
			else
			{
				error_mes = lexer_ed_code[i] + " の後に何も書かれていません。ジャンプするラベル名を記述してください。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
			// ジャンプするラベルが存在するか調べて、ラベル番号を取得する
			abnormal = true;
			for (int j = 0; j < label_list.size(); j++)
			{
				if (label_list[j].code_name == lexer_ed_code[i])
				{
					one_assemblyL3.push_back(std::to_string(label_list[j].after_number));
					abnormal = false;
				}
			}
			if (abnormal)
			{
				error_mes = "ラベル名: " + lexer_ed_code[i] + " は無効です。ラベルが見つかりませんでした。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}

			if ("==" == comparison)
			{
				complete_assemblyL3.push_back({ "sub", "-1", one_assemblyL3[0], one_assemblyL3[1] });
				complete_assemblyL3.push_back({ "if", "z", one_assemblyL3[2] });
			}
			else if ("!=" == comparison)
			{
				complete_assemblyL3.push_back({ "sub", "-1", one_assemblyL3[0], one_assemblyL3[1] });
				complete_assemblyL3.push_back({ "if", "nz", one_assemblyL3[2] });
			}
			else if (">" == comparison)
			{
				complete_assemblyL3.push_back({ "sub", "-1", one_assemblyL3[1], one_assemblyL3[0] });
				complete_assemblyL3.push_back({ "if", "nc", one_assemblyL3[2] });
			}
			else if (">=" == comparison)
			{
				complete_assemblyL3.push_back({ "sub", "-1", one_assemblyL3[0], one_assemblyL3[1] });
				complete_assemblyL3.push_back({ "if", "c", one_assemblyL3[2] });
			}
			else if ("<" == comparison)
			{
				complete_assemblyL3.push_back({ "sub", "-1", one_assemblyL3[0], one_assemblyL3[1] });
				complete_assemblyL3.push_back({ "if", "nc", one_assemblyL3[2] });
			}
			else if ("<=" == comparison)
			{
				complete_assemblyL3.push_back({ "sub", "-1", one_assemblyL3[1], one_assemblyL3[0] });
				complete_assemblyL3.push_back({ "if", "c", one_assemblyL3[2] });
			}
		}

		// jumpの場合

		if (token_is(lexer_ed_code[i], mnemonic::jump))
		{
			if (i + 2 < lexer_ed_code.size())
			{
				i += 2;
			}
			else
			{
				error_mes = lexer_ed_code[i] + " の後に何も書かれていません。ジャンプするラベルを記述してください。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
			// ジャンプするラベルが存在するか調べて、ラベル番号を取得する
			abnormal = true;
			for (int j = 0; j < label_list.size(); j++)
			{
				if (label_list[j].code_name == lexer_ed_code[i])
				{
					one_assemblyL3.push_back(std::to_string(label_list[j].after_number));
					abnormal = false;
				}
			}
			if (abnormal)
			{
				error_mes = "ラベル名: " + lexer_ed_code[i] + " は無効です。ラベルが見つかりませんでした。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
			complete_assemblyL3.push_back({ "jump", one_assemblyL3[0] });
		}

		// labelはラベル番号に変換する

		if (token_is(lexer_ed_code[i], mnemonic::label))
		{
			if (i + 2 < lexer_ed_code.size())
			{
				i += 2;
			}
			else
			{
				error_mes = lexer_ed_code[i] + " の後に何も書かれていません。ラベル名を記述してください。場所は" + lexer_ed_code[i + 1] + "です。";
				return {};
			}
			for (int j = 0; j < label_list.size(); j++)
			{
				if (lexer_ed_code[i] == label_list[j].code_name)
				{
					complete_assemblyL3.push_back({ "label", std::to_string(label_list[j].after_number)});
				}
			}
		}
	}

	// 命令の最後にCPUを停止させるhalt命令を入れて書き込まれていないROM領域を実行しないようにする
	complete_assemblyL3.push_back({ "halt" });

	std::cout << "complete_assemblyL3の中身\n";
	for (int i = 0; i < complete_assemblyL3.size(); i++)
	{
		for (int j = 0; j < complete_assemblyL3[i].size(); j++)
		{
			std::cout << complete_assemblyL3[i][j] << " ";
		}
		std::cout << "\n";
	}
	std::cout << "\n";

	return complete_assemblyL3;
}
