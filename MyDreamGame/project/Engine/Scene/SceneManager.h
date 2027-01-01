#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <any>
#include <format>
#include "IScene.h"

class Sprite;
class SpriteCommon;
class ModelCommon;
class ParticleCommon;
class GameCamera;

/// <summary>
/// 現在のシーンの更新・描画・遷移・スタック管理・シーン間データ共有を行うクラス
/// </summary>
class SceneManager {
public:
    SceneManager();
    ~SceneManager();

    /// <summary>
    /// シーンマネージャーを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// 現在のシーンを更新し、予約されているシーン遷移を実行する
    /// </summary>
    void Update();

    /// <summary>
    /// 現在のシーンの3D描画を行う
    /// </summary>
    /// <param name="viewProjectionMatrix">カメラのビュー射影行列</param>
    void Draw(const Matrix4x4 &viewProjectionMatrix);

    /// <summary>
    /// 現在のシーンの2Dスプライト・UI描画を行う
    /// </summary>
    void Draw2D();

    /// <summary>
    /// 予約されているシーン遷移のみを処理する（再生状態に関係なく毎フレーム呼ぶ）
    /// </summary>
    void ProcessSceneTransition();

    IScene *GetCurrentScene() const { return currentScene_.get(); }

    /// <summary>
    /// 次フレームでのシーン切り替えを予約する（初回のみ即時適用）
    /// </summary>
    /// <param name="nextScene">遷移先のシーンインスタンス（nullptr不可）</param>
    void ChangeScene(std::unique_ptr<IScene> nextScene);

    /// <summary>
    /// シーンタグのフェード演出を伴ってシーンを切り替える
    /// </summary>
    /// <param name="nextScene">遷移先のシーンインスタンス（nullptr不可）</param>
    void ChangeSceneWithFade(std::unique_ptr<IScene> nextScene);

    /// <summary>
    /// 指定したフェード時間でフェード演出を伴ってシーンを切り替える
    /// </summary>
    /// <param name="nextScene">遷移先のシーンインスタンス（nullptr不可）</param>
    /// <param name="duration">フェードアウトおよびフェードインの時間（秒）</param>
    void ChangeSceneWithFade(std::unique_ptr<IScene> nextScene, float duration);

    /// <summary>
    /// プリセット名を指定してフェード演出を伴いシーンを切り替える
    /// </summary>
    /// <param name="nextScene">遷移先のシーンインスタンス（nullptr不可）</param>
    /// <param name="presetName">使用するフェードプリセット名</param>
    void ChangeSceneWithFade(std::unique_ptr<IScene> nextScene, const std::string& presetName);

    /// <summary>
    /// シーンタグの設定でフェードイン演出を開始する
    /// </summary>
    void StartFadeIn();

    /// <summary>
    /// 指定した時間でフェードイン演出を開始する
    /// </summary>
    /// <param name="duration">フェードイン時間（秒）</param>
    void StartFadeIn(float duration);

    /// <summary>
    /// フェード演出が進行中かを取得する
    /// </summary>
    bool IsFading() const;

    /// <summary>
    /// フェードアウト演出が進行中かを取得する
    /// </summary>
    bool IsFadingOut() const;

    /// <summary>
    /// 現在のシーンをスタックへ退避し、新しいシーンを積む
    /// </summary>
    /// <param name="nextScene">積むシーンインスタンス（nullptr不可）</param>
    void PushScene(std::unique_ptr<IScene> nextScene);

    /// <summary>
    /// 現在のシーンを終了し、スタックから直前のシーンを復元する
    /// </summary>
    void PopScene();

    /// <summary>
    /// シーンスタックに退避中のシーンが存在するかを取得する
    /// </summary>
    bool HasSceneStack() const { return !sceneStack_.empty(); }

    void SetSpriteCommon(SpriteCommon *spriteCommon) { spriteCommon_ = spriteCommon; }

    void SetModelCommon(ModelCommon *modelCommon) {
        OutputDebugStringA(std::format("[DEBUG] SceneManager::SetModelCommon - ptr: {}\n", (void*)modelCommon).c_str());
        modelCommon_ = modelCommon;
    }
    ParticleCommon *GetParticleCommon() const { return particleCommon_; }
    void SetParticleCommon(ParticleCommon* particleCommon) {
        particleCommon_ = particleCommon;
    }

    void SetGameCamera(GameCamera* gameCamera) { gameCamera_ = gameCamera; }

    SpriteCommon *GetSpriteCommon() const { return spriteCommon_; }
    ModelCommon *GetModelCommon()const { return modelCommon_; }

    // --- ブラックボード（シーン間データ共有） ---

    /// <summary>
    /// 指定キーでシーン間の共有データを保存する
    /// </summary>
    template<typename T>
    void SetData(const std::string& key, const T& value) {
        blackboard_[key] = value;
    }

    /// <summary>
    /// 指定キーの共有データを取得する（未登録時はTのデフォルト値を返す）
    /// </summary>
    template<typename T>
    T GetData(const std::string& key) const {
        auto it = blackboard_.find(key);
        if (it != blackboard_.end()) {
            return std::any_cast<T>(it->second);
        }
        return T{};
    }

    /// <summary>
    /// 指定キーの共有データが登録されているかを取得する
    /// </summary>
    bool HasData(const std::string& key) const {
        return blackboard_.find(key) != blackboard_.end();
    }

    /// <summary>
    /// 共有データをすべて消去する
    /// </summary>
    void ClearData() { blackboard_.clear(); }

private:
    // フェードアウト完了時に予約済みのシーン遷移を確定する
    void CommitFadeSceneTransition();

    // 現在アクティブなシーン
    std::unique_ptr<IScene> currentScene_ = nullptr;

    // 2Dスプライト共通管理クラスへのポインタ（非所有、未設定時はnullptr）
    SpriteCommon *spriteCommon_ = nullptr;
    // 3Dモデル共通管理クラスへのポインタ（非所有、未設定時はnullptr）
    ModelCommon *modelCommon_ = nullptr;
    // パーティクル共通管理クラスへのポインタ（非所有、未設定時はnullptr）
    ParticleCommon* particleCommon_ = nullptr;
    // ゲームカメラへのポインタ（非所有、未設定時はnullptr）
    GameCamera* gameCamera_ = nullptr;

    // 次フレームの切り替え用に予約されたシーン
    std::unique_ptr<IScene> nextScene_ = nullptr;

    // PushScene / PopSceneで用いる退避用シーンスタック
    std::vector<std::unique_ptr<IScene>> sceneStack_;

    // シーン間で任意の型データを共有するためのブラックボード辞書
    std::unordered_map<std::string, std::any> blackboard_;

    // フェードアウト完了後に切り替える予約済みシーン
    std::unique_ptr<IScene> fadeNextScene_ = nullptr;
};
