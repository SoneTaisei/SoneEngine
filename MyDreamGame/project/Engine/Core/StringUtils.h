#pragma once
#include <string>

/// <summary>
/// UTF-8とUTF-16の相互変換を提供する文字列ユーティリティクラス
/// </summary>
class StringUtils {
public:
    /// <summary>
    /// UTF-8文字列（std::string）をUTF-16ワイド文字列（std::wstring）に変換する
    /// </summary>
    static std::wstring ConvertString(const std::string& str);

    /// <summary>
    /// UTF-16ワイド文字列（std::wstring）をUTF-8文字列（std::string）に変換する
    /// </summary>
    static std::string ConvertString(const std::wstring& str);
};
