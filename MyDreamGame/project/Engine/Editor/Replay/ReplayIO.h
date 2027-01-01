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
    /// <summary>
    /// リプレイデータを .mml 形式でファイルへ保存する
    /// </summary>
    /// <param name="data">保存対象のリプレイデータ</param>
    /// <param name="filename">保存ファイル名（拡張子補完あり）</param>
    /// <returns>保存に成功した場合はtrue</returns>
    static bool SaveToFile(const ReplayData& data, const std::string& filename);

    /// <summary>
    /// 指定パスの .mml ファイルからリプレイデータを読み込む
    /// </summary>
    /// <param name="filepath">読み込む .mml ファイルのパス</param>
    /// <param name="outData">読み込んだリプレイデータの出力先</param>
    /// <returns>読み込みに成功した場合はtrue</returns>
    static bool LoadFromFile(const std::string& filepath, ReplayData& outData);

    /// <summary>
    /// 保存済みリプレイファイルの一覧を取得する
    /// </summary>
    static std::vector<std::string> GetSavedFileList();

    /// <summary>
    /// 保存済みリプレイファイルを削除する
    /// </summary>
    static void DeleteSavedFile(const std::string& filepath);

    /// <summary>
    /// 登録済みの入力マクロ一覧をファイルから読み込む
    /// </summary>
    static std::vector<ReplayMacro> LoadMacros();

    /// <summary>
    /// 入力マクロ一覧をファイルへ保存する
    /// </summary>
    static void SaveMacros(const std::vector<ReplayMacro>& macros);
};
