#include "Data/JsonValue.h"

#include <cctype>
#include <cstdlib>

namespace
{
	const std::string EmptyString;
	const JsonValue::Array EmptyArray;
	const JsonValue::Object EmptyObject;

	class Parser
	{
	public:
		/// <summary>解析対象を参照してパーサーを初期化する。</summary>
		/// <param name="sourceText">解析が終わるまで保持する入力。</param>
		Parser(const std::string& sourceText)
			: source(sourceText)
		{
		}

		/// <summary>入力全体を一つのJSON値として解析する。</summary>
		/// <param name="outValue">解析した値。</param>
		/// <param name="outError">失敗時の理由。</param>
		/// <returns>値の後が空白だけであればtrue。</returns>
		bool Parse(JsonValue& outValue, std::string& outError)
		{
			SkipWhitespace();
			if (!ParseValue(outValue, outError))
			{
				return false;
			}

			SkipWhitespace();
			if (!IsEnd())
			{
				outError = "JSON has trailing characters.";
				return false;
			}

			return true;
		}

	private:
		// パーサーの呼び出し中だけ参照する入力バイト列。
		const std::string& source;
		// 次に読むバイトの位置。
		size_t position = 0;

		/// <summary>読み取り位置が入力末尾に達したか確認する。</summary>
		/// <returns>未読のバイトがなければtrue。</returns>
		bool IsEnd() const
		{
			return position >= source.size();
		}

		/// <summary>次のバイトを読み取り位置を動かさず取得する。</summary>
		/// <returns>次のバイト。末尾ならNUL。</returns>
		char Peek() const
		{
			return IsEnd() ? '\0' : source[position];
		}

		/// <summary>次のバイトを取得し読み取り位置を一つ進める。</summary>
		/// <returns>取得したバイト。末尾ならNUL。</returns>
		char Advance()
		{
			return IsEnd() ? '\0' : source[position++];
		}

		/// <summary>読み取り位置を空白の直後へ進める。</summary>
		void SkipWhitespace()
		{
			while (!IsEnd() && std::isspace(static_cast<unsigned char>(Peek())) != 0)
			{
				++position;
			}
		}

		/// <summary>現在位置で固定文字列を照合する。</summary>
		/// <param name="literal">照合するNUL終端文字列。</param>
		/// <returns>全文字が一致して位置を進めた場合はtrue。</returns>
		bool MatchLiteral(const char* literal)
		{
			size_t index = 0;
			while (literal[index] != '\0')
			{
				if (position + index >= source.size() || source[position + index] != literal[index])
				{
					return false;
				}
				++index;
			}

			position += index;
			return true;
		}

		/// <summary>現在位置にある値を型に応じて解析する。</summary>
		/// <param name="outValue">解析結果の格納先。</param>
		/// <param name="outError">解析できなかった理由の格納先。</param>
		/// <returns>対象の値を読み取れた場合はtrue。</returns>
		bool ParseValue(JsonValue& outValue, std::string& outError)
		{
			SkipWhitespace();
			if (IsEnd())
			{
				outError = "Unexpected end of JSON.";
				return false;
			}

			// 先頭文字から、入れ子の構造・文字列・数値・固定値の読み取りへ分岐する。
			const char current = Peek();
			if (current == '{')
			{
				return ParseObject(outValue, outError);
			}
			if (current == '[')
			{
				return ParseArray(outValue, outError);
			}
			if (current == '"')
			{
				std::string value;
				if (!ParseString(value, outError))
				{
					return false;
				}
				outValue = JsonValue::MakeString(value);
				return true;
			}
			if (current == '-' || std::isdigit(static_cast<unsigned char>(current)) != 0)
			{
				return ParseNumber(outValue, outError);
			}
			if (MatchLiteral("true"))
			{
				outValue = JsonValue::MakeBool(true);
				return true;
			}
			if (MatchLiteral("false"))
			{
				outValue = JsonValue::MakeBool(false);
				return true;
			}
			if (MatchLiteral("null"))
			{
				outValue = JsonValue::MakeNull();
				return true;
			}

			outError = "Unexpected token in JSON.";
			return false;
		}

		/// <summary>キーと値の組をオブジェクトとして解析する。</summary>
		/// <param name="outValue">解析結果の格納先。</param>
		/// <param name="outError">解析できなかった理由の格納先。</param>
		/// <returns>対象の値を読み取れた場合はtrue。</returns>
		bool ParseObject(JsonValue& outValue, std::string& outError)
		{
			// 開き括弧を消費し、すぐに閉じる場合は空のオブジェクトを返す。
			JsonValue::Object object;
			Advance();
			SkipWhitespace();

			if (Peek() == '}')
			{
				Advance();
				outValue = JsonValue::MakeObject(object);
				return true;
			}

			while (!IsEnd())
			{
				SkipWhitespace();
				// 文字列のキーとコロンを確認してから、値を再帰的に解析する。
				std::string key;
				if (!ParseString(key, outError))
				{
					return false;
				}

				SkipWhitespace();
				if (Advance() != ':')
				{
					outError = "Expected ':' after object key.";
					return false;
				}

				JsonValue value;
				if (!ParseValue(value, outError))
				{
					return false;
				}
				object[key] = value;

				SkipWhitespace();
				const char delimiter = Advance();
				if (delimiter == '}')
				{
					outValue = JsonValue::MakeObject(object);
					return true;
				}
				if (delimiter != ',')
				{
					outError = "Expected ',' or '}' in object.";
					return false;
				}
			}

			outError = "Unterminated object.";
			return false;
		}

		/// <summary>要素を入力順に配列として解析する。</summary>
		/// <param name="outValue">解析結果の格納先。</param>
		/// <param name="outError">解析できなかった理由の格納先。</param>
		/// <returns>対象の値を読み取れた場合はtrue。</returns>
		bool ParseArray(JsonValue& outValue, std::string& outError)
		{
			// 開き括弧を消費し、すぐに閉じる場合は空配列を返す。
			JsonValue::Array array;
			Advance();
			SkipWhitespace();

			if (Peek() == ']')
			{
				Advance();
				outValue = JsonValue::MakeArray(array);
				return true;
			}

			while (!IsEnd())
			{
				JsonValue value;
				if (!ParseValue(value, outError))
				{
					return false;
				}
				// 要素を入力順に蓄積し、区切り文字で継続か終了かを判定する。
				array.push_back(value);

				SkipWhitespace();
				const char delimiter = Advance();
				if (delimiter == ']')
				{
					outValue = JsonValue::MakeArray(array);
					return true;
				}
				if (delimiter != ',')
				{
					outError = "Expected ',' or ']' in array.";
					return false;
				}
			}

			outError = "Unterminated array.";
			return false;
		}

		/// <summary>引用符で囲まれた文字列を解析する。</summary>
		/// <param name="outValue">解析結果の格納先。</param>
		/// <param name="outError">解析できなかった理由の格納先。</param>
		/// <returns>対象の値を読み取れた場合はtrue。</returns>
		bool ParseString(std::string& outValue, std::string& outError)
		{
			if (Advance() != '"')
			{
				outError = "Expected string.";
				return false;
			}

			// 終端の引用符まで読み、対応するエスケープを実際のバイトへ変換する。
			outValue.clear();
			while (!IsEnd())
			{
				const char current = Advance();
				if (current == '"')
				{
					return true;
				}

				if (current == '\\')
				{
					if (IsEnd())
					{
						outError = "Unterminated escape sequence.";
						return false;
					}

					const char escaped = Advance();
					switch (escaped)
					{
					case '"': outValue.push_back('"'); break;
					case '\\': outValue.push_back('\\'); break;
					case '/': outValue.push_back('/'); break;
					case 'b': outValue.push_back('\b'); break;
					case 'f': outValue.push_back('\f'); break;
					case 'n': outValue.push_back('\n'); break;
					case 'r': outValue.push_back('\r'); break;
					case 't': outValue.push_back('\t'); break;
					default:
						outError = "Unsupported escape sequence.";
						return false;
					}
					continue;
				}

				outValue.push_back(current);
			}

			outError = "Unterminated string.";
			return false;
		}

		/// <summary>符号・小数・指数を含む数値を読み取る。</summary>
		/// <param name="outValue">解析結果の格納先。</param>
		/// <param name="outError">解析できなかった理由の格納先。</param>
		/// <returns>対象の値を読み取れた場合はtrue。</returns>
		bool ParseNumber(JsonValue& outValue, std::string& outError)
		{
			// 符号、整数部、小数部、指数部の順に数値の範囲を切り出す。
			const size_t start = position;
			if (Peek() == '-')
			{
				Advance();
			}

			while (!IsEnd() && std::isdigit(static_cast<unsigned char>(Peek())) != 0)
			{
				Advance();
			}

			if (Peek() == '.')
			{
				Advance();
				while (!IsEnd() && std::isdigit(static_cast<unsigned char>(Peek())) != 0)
				{
					Advance();
				}
			}

			if (Peek() == 'e' || Peek() == 'E')
			{
				Advance();
				if (Peek() == '+' || Peek() == '-')
				{
					Advance();
				}
				while (!IsEnd() && std::isdigit(static_cast<unsigned char>(Peek())) != 0)
				{
					Advance();
				}
			}

			// 切り出した文字列をdoubleへ変換し、先頭から変換できた場合に結果を格納する。
			char* endPointer = nullptr;
			const std::string numberText = source.substr(start, position - start);
			const double value = std::strtod(numberText.c_str(), &endPointer);
			if (endPointer == numberText.c_str())
			{
				outError = "Invalid number.";
				return false;
			}

			outValue = JsonValue::MakeNumber(value);
			return true;
		}
	};
}

JsonValue JsonValue::MakeNull()
{
	return JsonValue();
}

JsonValue JsonValue::MakeBool(bool value)
{
	JsonValue jsonValue;
	jsonValue.type = Type::Bool;
	jsonValue.boolValue = value;
	return jsonValue;
}

JsonValue JsonValue::MakeNumber(double value)
{
	JsonValue jsonValue;
	jsonValue.type = Type::Number;
	jsonValue.numberValue = value;
	return jsonValue;
}

JsonValue JsonValue::MakeString(const std::string& value)
{
	JsonValue jsonValue;
	jsonValue.type = Type::String;
	jsonValue.stringValue = value;
	return jsonValue;
}

JsonValue JsonValue::MakeArray(const Array& value)
{
	JsonValue jsonValue;
	jsonValue.type = Type::Array;
	jsonValue.arrayValue = value;
	return jsonValue;
}

JsonValue JsonValue::MakeObject(const Object& value)
{
	JsonValue jsonValue;
	jsonValue.type = Type::Object;
	jsonValue.objectValue = value;
	return jsonValue;
}

JsonValue::Type JsonValue::GetType() const
{
	return type;
}

bool JsonValue::IsNull() const
{
	return type == Type::Null;
}

bool JsonValue::IsBool() const
{
	return type == Type::Bool;
}

bool JsonValue::IsNumber() const
{
	return type == Type::Number;
}

bool JsonValue::IsString() const
{
	return type == Type::String;
}

bool JsonValue::IsArray() const
{
	return type == Type::Array;
}

bool JsonValue::IsObject() const
{
	return type == Type::Object;
}

bool JsonValue::AsBool(bool defaultValue) const
{
	return IsBool() ? boolValue : defaultValue;
}

double JsonValue::AsNumber(double defaultValue) const
{
	return IsNumber() ? numberValue : defaultValue;
}

const std::string& JsonValue::AsString() const
{
	return IsString() ? stringValue : EmptyString;
}

const JsonValue::Array& JsonValue::AsArray() const
{
	return IsArray() ? arrayValue : EmptyArray;
}

const JsonValue::Object& JsonValue::AsObject() const
{
	return IsObject() ? objectValue : EmptyObject;
}

const JsonValue* JsonValue::Find(const std::string& key) const
{
	if (!IsObject())
	{
		return nullptr;
	}

	const auto found = objectValue.find(key);
	return found == objectValue.end() ? nullptr : &found->second;
}

bool JsonParser::Parse(const std::string& text, JsonValue& outValue, std::string& outError)
{
	Parser parser(text);
	return parser.Parse(outValue, outError);
}
