// muaL1をアセンブリL3に変換するcppファイルです
// 変数名と変数番号の管理なども行い、高級言語の皮を剥がして内部アセンブリに変換します
// エラーメッセージも出力します
// 出力はそのままassemblerL3.cppに送れるような形になっています
// 変数番号-1はゼロレジスタ、0は即値Aまたはアウトプット用一時変数、1は即値B、2と3は演算用一時変数として使用されます

#include <string>
#include <vector>
#include <optional>

#include "Header.h"

#include <iostream>

// コード上の名前と変換後の管理番号の対応表
struct reference_table
{
	// コード上の名前
	std::string code_name = "";
	// 変換後の管理番号
	int after_number = 0;
};

// 変数名とラベル名に使用できない単語
static const std::vector<std::string> not_var_name = { "if", "jump", "label", "input", "output", "=" };

// トークンが指定のニーモニックか調べる
static bool token_is(const std::string& token, mnemonic op)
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
	std::vector<std::vector<std::string>> output = {};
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
	bool current_token_is_number() const
	{
		return tokens[position].find_first_not_of("0123456789") == std::string::npos;
	}

	// 対応表から名前に対応する管理番号を探す
	// 見つからなければnullopt
	static std::optional<int> find_number(const std::vector<reference_table>& table, const std::string& name)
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
	bool advance(const std::string& context)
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
	bool build_label_table()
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
	bool register_variable()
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
		if (255 < var_number)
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
	std::string resolve_operand(const std::string& register_number)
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
			if (255 < std::stoi(tokens[position]))
			{
				error_mes = "数値が255より大きいです。0から255の範囲内にしてください。場所は" + tokens[position + 1] + "です。";
				return "";
			}
			output.push_back({ "imm", register_number, tokens[position] });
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
				if (0 > std::stoi(tokens[position]) || 15 < std::stoi(tokens[position]))
				{
					error_mes = "インプットポート番号は0から15までです。場所は" + tokens[position + 1] + "です。";
					return "";
				}
				output.push_back({ "input", register_number, std::to_string(std::stoi(tokens[position])) });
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
};

std::vector<std::vector<std::string>> compilerL1(std::vector<std::string> lexer_ed_code, std::string& error_mes)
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
					if (0 > std::stoi(lexer_ed_code[parser.position]) || 15 < std::stoi(lexer_ed_code[parser.position]))
					{
						error_mes = "アウトプットポート番号は0から15までです。場所は" + lexer_ed_code[parser.position + 1] + "です。";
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
					parser.output.push_back({ "add", parser.one_output[0], "0", "-1" });
				}
				else
				{
					parser.output.push_back({ "add", parser.one_output[0], parser.one_output[1], "-1" });
				}
				if (output_port)
				{
					parser.output.push_back({ "output", output_port_num, "0" });
				}
				break;
			}
			// 1つ目の演算対象の次に演算子があるか調べる
			// なければここまでで1つの命令として処理する
			if (!math_operator_from_string(lexer_ed_code[parser.position]))
			{
				// 演算記号がなかったためここまでで1つの命令として処理する
				parser.output.push_back({ "add", parser.one_output[0], parser.one_output[1], "-1" });
				if (output_port)
				{
					parser.output.push_back({ "output", output_port_num, "0" });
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
				parser.output.push_back({ "add", parser.one_output[0], parser.one_output[1], parser.one_output[2] });
				break;
			case math_operator::sub:
				parser.output.push_back({ "sub", parser.one_output[0], parser.one_output[1], parser.one_output[2] });
				break;
			case math_operator::mul:
				parser.output.push_back({ "mul", parser.one_output[0], parser.one_output[1], parser.one_output[2] });
				break;
			case math_operator::div:
				parser.output.push_back({ "div", parser.one_output[0], parser.one_output[1], parser.one_output[2] });
				break;
			case math_operator::mod:
				parser.output.push_back({ "mod", parser.one_output[0], parser.one_output[1], parser.one_output[2] });
				break;
			// a or b は nand で作らないと直接計算できないため nand(a,a) と nand(b,b) で反転して nand に掛ける
			case math_operator::or_:
				parser.output.push_back({ "nand", "2", parser.one_output[1], parser.one_output[1] });
				parser.output.push_back({ "nand", "3", parser.one_output[2], parser.one_output[2] });
				parser.output.push_back({ "nand", parser.one_output[0], "2", "3"});
				break;
			// a nor b は a or b の結果を反転する
			case math_operator::nor:
				parser.output.push_back({ "nand", "2", parser.one_output[1], parser.one_output[1] });
				parser.output.push_back({ "nand", "3", parser.one_output[2], parser.one_output[2] });
				parser.output.push_back({ "nand", parser.one_output[0], "2", "3" });
				parser.output.push_back({ "nand", parser.one_output[0], parser.one_output[0], parser.one_output[0] });
				break;
			// a xor b は nand を4つ使った回路で実現する
			case math_operator::xor_:
				parser.output.push_back({ "nand", "2", parser.one_output[1], parser.one_output[2] });
				parser.output.push_back({ "nand", "3", parser.one_output[1], "2"});
				parser.output.push_back({ "nand", "2", parser.one_output[2], "2"});
				parser.output.push_back({ "nand", parser.one_output[0], "2", "3" });
				break;
			// a xnor b は a xor b の結果を反転する
			case math_operator::xnor:
				parser.output.push_back({ "nand", "2", parser.one_output[1], parser.one_output[2] });
				parser.output.push_back({ "nand", "3", parser.one_output[1], "2" });
				parser.output.push_back({ "nand", "2", parser.one_output[2], "2" });
				parser.output.push_back({ "nand", parser.one_output[0], "2", "3" });
				parser.output.push_back({ "nand", parser.one_output[0], parser.one_output[0], parser.one_output[0] });
				break;
			// a and b は nand(a,b) の結果を反転する
			case math_operator::and_:
				parser.output.push_back({ "nand", parser.one_output[0], parser.one_output[1], parser.one_output[2] });
				parser.output.push_back({ "nand", parser.one_output[0], parser.one_output[0], parser.one_output[0] });
				break;
			case math_operator::nand:
				parser.output.push_back({ "nand", parser.one_output[0], parser.one_output[1], parser.one_output[2] });
				break;
			}
			if (output_port)
			{
				parser.output.push_back({ "output", output_port_num, "0" });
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
				parser.output.push_back({ "sub", "-1", parser.one_output[0], parser.one_output[1] });
				parser.output.push_back({ "if", "z", parser.one_output[2] });
				break;
			case comparison_operator::not_equal:
				parser.output.push_back({ "sub", "-1", parser.one_output[0], parser.one_output[1] });
				parser.output.push_back({ "if", "nz", parser.one_output[2] });
				break;
			case comparison_operator::greater:
				parser.output.push_back({ "sub", "-1", parser.one_output[1], parser.one_output[0] });
				parser.output.push_back({ "if", "nc", parser.one_output[2] });
				break;
			case comparison_operator::greater_equal:
				parser.output.push_back({ "sub", "-1", parser.one_output[0], parser.one_output[1] });
				parser.output.push_back({ "if", "c", parser.one_output[2] });
				break;
			case comparison_operator::less:
				parser.output.push_back({ "sub", "-1", parser.one_output[0], parser.one_output[1] });
				parser.output.push_back({ "if", "nc", parser.one_output[2] });
				break;
			case comparison_operator::less_equal:
				parser.output.push_back({ "sub", "-1", parser.one_output[1], parser.one_output[0] });
				parser.output.push_back({ "if", "c", parser.one_output[2] });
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
			parser.output.push_back({ "jump", parser.one_output[0] });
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
				parser.output.push_back({ "label", std::to_string(*label_number) });
			}
			continue;
		}
	}

	// 命令の最後にCPUを停止させるhalt命令を入れて書き込まれていないROM領域を実行しないようにする
	parser.output.push_back({ "halt" });

	std::cout << "complete_assemblyL3の中身\n";
	for (int i = 0; i < parser.output.size(); i++)
	{
		for (int j = 0; j < parser.output[i].size(); j++)
		{
			std::cout << parser.output[i][j] << " ";
		}
		std::cout << "\n";
	}
	std::cout << "\n";

	return parser.output;
}