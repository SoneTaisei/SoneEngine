#pragma once
#include <memory>
#include <string>
#include "IScene.h"

/// <summary>
/// シーンの種類を定義する列挙型
/// </summary>
enum class SceneType {
    kTitle = 0,          // タイトルシーン
    kStageSelect,        // ステージセレクトシーン
    kGame,               // ゲーム本編シーン
    kBlenderLevelTest,   // Blenderレベルデータ検証用シーン

    kCount // シーンの数を取得するための末尾要素
};

// シーン名の文字列配列（UI表示・JSON保存用）
static const char* kSceneTypeNames[] = {
    "Title",
    "StageSelect",
    "Game",
    "BlenderLevelTest"
};

/// <summary>
/// SceneTypeに応じたシーンインスタンスを生成・名前変換するファクトリクラス
/// </summary>
class SceneFactory {
public:
    /// <summary>
    /// 指定されたシーン種別に対応するシーンインスタンスを生成する
    /// </summary>
    /// <param name="type">生成するシーン種別（該当なし時はTitleSceneを生成）</param>
    /// <returns>生成されたシーンインスタンス</returns>
    static std::unique_ptr<IScene> CreateScene(SceneType type);

    /// <summary>
    /// シーン名文字列から対応するSceneTypeを取得する
    /// </summary>
    /// <param name="name">シーン名文字列</param>
    /// <returns>対応するSceneType（一致しない場合はSceneType::kTitle）</returns>
    static SceneType GetSceneTypeFromName(const std::string& name);

    /// <summary>
    /// SceneTypeに対応するシーン名文字列を取得する
    /// </summary>
    /// <param name="type">シーン種別</param>
    /// <returns>シーン名文字列（範囲外時は"Title"）</returns>
    static const char* GetSceneTypeName(SceneType type);
};
