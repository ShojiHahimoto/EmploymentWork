#pragma once

#include <map>
#include <string>
#include <vector>

class JsonValue
{
public:
	enum class Type
	{
		Null,
		Bool,
		Number,
		String,
		Array,
		Object
	};

	using Array = std::vector<JsonValue>;
	using Object = std::map<std::string, JsonValue>;

	/// <summary>null値を作る。</summary>
	/// <returns>null型の値。</returns>
	static JsonValue MakeNull();
	/// <summary>真偽値をJSON値として保持する。</summary>
	/// <param name="value">保持する真偽値。</param>
	/// <returns>対応する型のJSON値。</returns>
	static JsonValue MakeBool(bool value);
	/// <summary>数値をJSON値として保持する。</summary>
	/// <param name="value">保持する数値。</param>
	/// <returns>対応する型のJSON値。</returns>
	static JsonValue MakeNumber(double value);
	/// <summary>文字列をJSON値として保持する。</summary>
	/// <param name="value">保持する文字列。</param>
	/// <returns>対応する型のJSON値。</returns>
	static JsonValue MakeString(const std::string& value);
	/// <summary>配列をJSON値として保持する。</summary>
	/// <param name="value">保持する要素一覧。</param>
	/// <returns>対応する型のJSON値。</returns>
	static JsonValue MakeArray(const Array& value);
	/// <summary>オブジェクトをJSON値として保持する。</summary>
	/// <param name="value">保持するキーと値の一覧。</param>
	/// <returns>対応する型のJSON値。</returns>
	static JsonValue MakeObject(const Object& value);

	/// <summary>現在保持するJSONの型を取得する。</summary>
	/// <returns>現在の型。</returns>
	Type GetType() const;
	/// <summary>null型か確認する。</summary>
	/// <returns>該当する型ならtrue。</returns>
	bool IsNull() const;
	/// <summary>真偽値型か確認する。</summary>
	/// <returns>該当する型ならtrue。</returns>
	bool IsBool() const;
	/// <summary>数値型か確認する。</summary>
	/// <returns>該当する型ならtrue。</returns>
	bool IsNumber() const;
	/// <summary>文字列型か確認する。</summary>
	/// <returns>該当する型ならtrue。</returns>
	bool IsString() const;
	/// <summary>配列型か確認する。</summary>
	/// <returns>該当する型ならtrue。</returns>
	bool IsArray() const;
	/// <summary>オブジェクト型か確認する。</summary>
	/// <returns>該当する型ならtrue。</returns>
	bool IsObject() const;

	/// <summary>真偽値を取得する。</summary>
	/// <param name="defaultValue">型が異なる場合に使う値。</param>
	/// <returns>保持する真偽値、または指定の既定値。</returns>
	bool AsBool(bool defaultValue = false) const;
	/// <summary>数値を取得する。</summary>
	/// <param name="defaultValue">型が異なる場合に使う値。</param>
	/// <returns>保持する数値、または指定の既定値。</returns>
	double AsNumber(double defaultValue = 0.0) const;
	/// <summary>文字列を読み取り専用で取得する。</summary>
	/// <returns>保持する文字列。型が異なる場合は空文字列。</returns>
	const std::string& AsString() const;
	/// <summary>配列を読み取り専用で取得する。</summary>
	/// <returns>保持する配列。型が異なる場合は空配列。</returns>
	const Array& AsArray() const;
	/// <summary>オブジェクトを読み取り専用で取得する。</summary>
	/// <returns>保持するオブジェクト。型が異なる場合は空オブジェクト。</returns>
	const Object& AsObject() const;

	/// <summary>オブジェクトから指定キーの値を探す。</summary>
	/// <param name="key">検索するプロパティ名。</param>
	/// <returns>該当する値。キーがない場合や型が異なる場合はnullptr。</returns>
	const JsonValue* Find(const std::string& key) const;

private:
	// どのメンバーをJSON値として参照するかを示す型。
	Type type = Type::Null;
	// 真偽値型の値。
	bool boolValue = false;
	// 数値型の値。
	double numberValue = 0.0;
	// 文字列型の値。
	std::string stringValue;
	// 配列型の要素。
	Array arrayValue;
	// オブジェクト型のキーと値。
	Object objectValue;
};

class JsonParser
{
public:
	/// <summary>JSON 文字列を JsonValue に変換する。</summary>
	/// <param name="text">解析する JSON 文字列。</param>
	/// <param name="outValue">解析結果を書き込む JsonValue。</param>
	/// <param name="outError">失敗時のエラー内容を書き込む文字列。</param>
	/// <returns>解析に成功した場合は true。</returns>
	static bool Parse(const std::string& text, JsonValue& outValue, std::string& outError);
};
