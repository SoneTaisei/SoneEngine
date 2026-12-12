#pragma once
#include <string>
#include <vector>

struct ReplayData;
struct ReplayMacro;

/// <summary>
/// リプレイデータ(.mml)と入力マクロのファイル入出力を担当するクラス
/// </summary>
class ReplayIO {
public:
    /// <summary>リプレイデータを .mml 形式でファイル保存する</summary>
    static bool SaveToFile(const ReplayData& data, const std::string& filename);
    /// <summary>.mml ファイルからリプレイデータを読み込む</summary>
    static bool LoadFromFile(const std::string& filepath, ReplayData& outData);
    /// <summary>保存済みリプレイファイルの一覧を取得する</summary>
    static std::vector<std::string> GetSavedFileList();
    /// <summary>保存済みリプレイファイルを削除する</summary>
    static void DeleteSavedFile(const std::string& filepath);

    /// <summary>登録済み入力マクロ一覧を読み込む</summary>
    static std::vector<ReplayMacro> LoadMacros();
    /// <summary>入力マクロ一覧をファイルへ保存する</summary>
    static void SaveMacros(const std::vector<ReplayMacro>& macros);
};
