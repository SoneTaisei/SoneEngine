#pragma once
#include <string>
#include "Core/Utility/Structs.h"

/// <summary>
/// 新規ブロッククラス自動生成の入力パラメータ
/// </summary>
struct BlockClassGenParams {
    // 生成するC++クラス名（識別子規則に従う）
    std::string className;
    // エディタパレット等に表示するブロック名
    std::string displayName;
    // 通常の固体ブロックとして当たり判定を持つかどうか
    bool isSolid = true;
    // 下からすり抜け可能な片面床（OneWay）として振る舞うかどうか
    bool isOneWay = false;
    // 生成コードに埋め込むデフォルト描画色（RGBA）
    Vector4 color = { 0.5f, 0.8f, 0.5f, 1.0f };
};

/// <summary>
/// ブロッククラス生成・登録処理の結果情報
/// </summary>
struct BlockClassGenResult {
    // 生成とプロジェクト登録がすべて成功したかどうか
    bool success = false;
    // 結果やエラー内容を表すメッセージ
    std::string message;
    // 生成されたヘッダファイルのパス
    std::string headerPath;
    // 生成されたソースファイルのパス
    std::string sourcePath;
};

/// <summary>
/// エディタUIからカスタムブロックのC++ソース雛形とVisual Studioプロジェクト登録を生成・削除するユーティリティクラス
/// </summary>
class BlockClassGenerator {
public:
    /// <summary>
    /// 指定文字列が有効なC++識別子であるか検証する
    /// </summary>
    /// <param name="name">検証対象のクラス名</param>
    /// <param name="outErrorMessage">無効時のエラー理由の出力先</param>
    /// <returns>有効なクラス名であればtrue</returns>
    static bool IsValidClassName(const std::string& name, std::string& outErrorMessage);

    /// <summary>
    /// 新規ブロッククラス（.h / .cpp）の生成とプロジェクトファイルへの登録を行う
    /// </summary>
    static BlockClassGenResult GenerateBlockClass(const BlockClassGenParams& params);

    /// <summary>
    /// ブロッククラス（.h / .cpp）のファイル削除およびプロジェクトファイルからの登録解除を行う
    /// </summary>
    /// <param name="className">削除対象のクラス名</param>
    /// <param name="outMessage">処理結果メッセージの出力先</param>
    /// <returns>削除処理に成功した場合はtrue</returns>
    static bool DeleteBlockClass(const std::string& className, std::string& outMessage);

private:
    /// <summary>
    /// .vcxprojファイルへ新規ソースまたはヘッダのエントリを追加する
    /// </summary>
    static bool AddFileToVcxproj(const std::string& vcxprojPath, const std::string& relativePath, bool isHeader);

    /// <summary>
    /// .vcxproj.filtersファイルへフィルタグループ付きでファイルを追加する
    /// </summary>
    static bool AddFileToFilters(const std::string& filtersPath, const std::string& relativePath, const std::string& filterGroup, bool isHeader);

    /// <summary>
    /// .vcxprojファイルから指定ファイルの登録エントリを削除する
    /// </summary>
    static bool RemoveFileFromVcxproj(const std::string& vcxprojPath, const std::string& relativePath);

    /// <summary>
    /// .vcxproj.filtersファイルから指定ファイルの登録エントリを削除する
    /// </summary>
    static bool RemoveFileFromFilters(const std::string& filtersPath, const std::string& relativePath);
};
