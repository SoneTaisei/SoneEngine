#pragma once
#include "IComponent.h"
#include "Core/Utility/Animation.h"
#include "Core/Utility/Structs.h"
#include "Renderer/SkeletonDebugRenderer.h"
#include <memory>
#include <string>

/// <summary>
/// 特定ジョイントの姿勢をプログラム側から上書きするための設定
/// </summary>
struct JointOverride {
    // 上書きするローカル回転（クォータニオン）
    Quaternion rotate = { 0.0f, 0.0f, 0.0f, 1.0f };
    // 上書きするローカル平行移動
    Vector3 translate = { 0.0f, 0.0f, 0.0f };
    // 上書きするローカルスケール
    Vector3 scale = { 1.0f, 1.0f, 1.0f };
    // 回転の上書きを有効にするかのフラグ
    bool hasRotate = false;
    // 平行移動の上書きを有効にするかのフラグ
    bool hasTranslate = false;
    // スケールの上書きを有効にするかのフラグ
    bool hasScale = false;
    // アニメーション姿勢に対する上書きの適用率（0.0〜1.0）
    float weight = 1.0f;
};

/// <summary>
/// スケルタルアニメーションおよび単一ノードアニメーションの再生・スキニング更新を行うコンポーネント
/// </summary>
class AnimatorComponent : public IComponent {
public:
    /// <summary>
    /// 再生時刻と終了フラグを初期状態にリセットする
    /// </summary>
    void Initialize() override;
    ~AnimatorComponent() override;

    /// <summary>
    /// 再生時刻・クロスフェード遷移を進め、姿勢またはスキニング行列を更新する
    /// </summary>
    void Update() override;

    void SetAnimation(const Animation& animation) { animation_ = animation; }

    /// <summary>
    /// 現在の姿勢から指定アニメーションへ滑らかに遷移する
    /// </summary>
    /// <param name="targetAnim">遷移先のアニメーション</param>
    /// <param name="duration">遷移にかかる時間（秒、0以下またはスケルトン未使用時は即時切り替え）</param>
    void CrossFade(const Animation& targetAnim, float duration = 0.2f);

    /// <summary>
    /// アニメーション再生を開始する
    /// </summary>
    void Play() { isPlaying_ = true; isFinished_ = false; }

    /// <summary>
    /// アニメーション再生を一時停止する
    /// </summary>
    void Stop() { isPlaying_ = false; }
    void SetTime(float time) { animationTime_ = time; }
    float GetTime() const { return animationTime_; }
    void SetWrapMode(AnimationWrapMode mode) { wrapMode_ = mode; }
    AnimationWrapMode GetWrapMode() const { return wrapMode_; }
    bool IsFinished() const { return isFinished_; }
    bool IsPlaying() const { return isPlaying_; }
    void SetTargetNodeName(const std::string& name) { targetNodeName_ = name; }

    /// <summary>
    /// 指定ジョイントの回転上書きを設定または解除する
    /// </summary>
    /// <param name="name">対象ジョイント名</param>
    /// <param name="rotation">上書きするローカル回転（std::nulloptで解除）</param>
    /// <param name="weight">補間ウェイト（0.0〜1.0）</param>
    void SetJointRotationOverride(const std::string& name, const std::optional<Quaternion>& rotation, float weight = 1.0f) {
        if (rotation) {
            auto& ov = jointOverrides_[name];
            ov.rotate = *rotation;
            ov.hasRotate = true;
            ov.weight = weight;
        } else {
            auto it = jointOverrides_.find(name);
            if (it != jointOverrides_.end()) {
                it->second.hasRotate = false;
                if (!it->second.hasTranslate && !it->second.hasScale) {
                    jointOverrides_.erase(it);
                }
            }
        }
    }
    /// <summary>
    /// 指定ジョイントの平行移動上書きを設定または解除する
    /// </summary>
    /// <param name="name">対象ジョイント名</param>
    /// <param name="translation">上書きするローカル平行移動（std::nulloptで解除）</param>
    /// <param name="weight">補間ウェイト（0.0〜1.0）</param>
    void SetJointTranslationOverride(const std::string& name, const std::optional<Vector3>& translation, float weight = 1.0f) {
        if (translation) {
            auto& ov = jointOverrides_[name];
            ov.translate = *translation;
            ov.hasTranslate = true;
            ov.weight = weight;
        } else {
            auto it = jointOverrides_.find(name);
            if (it != jointOverrides_.end()) {
                it->second.hasTranslate = false;
                if (!it->second.hasRotate && !it->second.hasScale) {
                    jointOverrides_.erase(it);
                }
            }
        }
    }
    /// <summary>
    /// 指定ジョイントのスケール上書きを設定または解除する
    /// </summary>
    /// <param name="name">対象ジョイント名</param>
    /// <param name="scale">上書きするローカルスケール（std::nulloptで解除）</param>
    /// <param name="weight">補間ウェイト（0.0〜1.0）</param>
    void SetJointScaleOverride(const std::string& name, const std::optional<Vector3>& scale, float weight = 1.0f) {
        if (scale) {
            auto& ov = jointOverrides_[name];
            ov.scale = *scale;
            ov.hasScale = true;
            ov.weight = weight;
        } else {
            auto it = jointOverrides_.find(name);
            if (it != jointOverrides_.end()) {
                it->second.hasScale = false;
                if (!it->second.hasRotate && !it->second.hasTranslate) {
                    jointOverrides_.erase(it);
                }
            }
        }
    }
    /// <summary>
    /// 設定されているすべてのジョイント姿勢上書きを解除する
    /// </summary>
    void ClearJointOverrides() { jointOverrides_.clear(); }

    /// <summary>
    /// モデルデータからスケルトン・スキンクラスタ・デバッグレンダラを構築する
    /// </summary>
    void SetModelData(const ModelData& modelData);

    /// <summary>
    /// 現在の再生時刻・クロスフェード・上書きを反映してスケルトンとスキニングパレットを更新する
    /// </summary>
    void UpdateSkeletonAndSkinCluster();

    /// <summary>
    /// スケルトンのボーン構造をワイヤーフレームでデバッグ描画する
    /// </summary>
    /// <param name="worldMatrix">オブジェクトのワールド変換行列</param>
    void DrawDebug(const Matrix4x4& worldMatrix);

    const Skeleton& GetSkeleton() const { return skeleton_; }
    const SkinCluster& GetSkinCluster() const { return skinCluster_; }
    bool HasSkinCluster() const { return hasSkinCluster_; }

private:
    // 再生対象のアニメーションデータ
    Animation animation_;
    // 現在の再生経過時間（秒）
    float animationTime_ = 0.0f;
    // 再生中かどうかのフラグ
    bool isPlaying_ = true;
    // Loop以外のモードで末尾まで再生完了したかのフラグ
    bool isFinished_ = false;
    // アニメーション末尾到達時のループ挙動
    AnimationWrapMode wrapMode_ = AnimationWrapMode::Loop;
    // スケルトン未使用時に姿勢を適用する対象ノード名
    std::string targetNodeName_ = "Cube";

    // モデルから構築したスケルトン階層データ
    Skeleton skeleton_;
    // GPUスキニング用のパレットおよび頂点ウェイトデータ
    SkinCluster skinCluster_;
    // 有効なスケルトンが構築済みかのフラグ
    bool hasSkeleton_ = false;
    // モデルにスキンクラスタ（ボーンウェイト）が存在するかのフラグ
    bool hasSkinCluster_ = false;
    // ジョイント名ごとの姿勢上書き設定マップ
    std::map<std::string, JointOverride> jointOverrides_;

    /// <summary>
    /// クロスフェード遷移開始時のジョイント姿勢スナップショット
    /// </summary>
    struct JointPoseSnapshot {
        // 遷移開始時のローカル平行移動
        Vector3 translate = { 0.0f, 0.0f, 0.0f };
        // 遷移開始時のローカル回転（クォータニオン）
        Quaternion rotate = { 0.0f, 0.0f, 0.0f, 1.0f };
        // 遷移開始時のローカルスケール
        Vector3 scale = { 1.0f, 1.0f, 1.0f };
    };
    // 遷移元ポーズの全ジョイントスナップショット
    std::vector<JointPoseSnapshot> transitionFromPose_;
    // クロスフェードの経過時間（秒）
    float transitionTimer_ = 0.0f;
    // クロスフェードの合計所要時間（秒）
    float transitionDuration_ = 0.0f;
    // クロスフェード遷移を実行中かのフラグ
    bool isTransitioning_ = false;

public:
    bool HasSkeleton() const { return hasSkeleton_; }

private:
    // スケルトン可視化用のデバッグレンダラ
    std::unique_ptr<SkeletonDebugRenderer> debugRenderer_;

};
