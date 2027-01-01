#pragma once

#include "Vector3.h"
#include "Quaternion.h"
#include <vector>
#include <map>
#include <string>
#include <optional>
#include <algorithm>
#include <cmath>
#include <d3d12.h>
#include <wrl.h>
#include "Core/Utility/Structs.h"

/// <summary>
/// 指定時刻におけるアニメーションキーフレーム
/// </summary>
template <typename tValue>
struct Keyframe {
    // キーフレームの時刻（秒）
    float time;
    // その時刻における補間値
    tValue value;
};

using KeyframeVector3 = Keyframe<Vector3>;
using KeyframeQuaternion = Keyframe<Quaternion>;

/// <summary>
/// 1ノード分の平行移動・回転・スケールキーフレーム列
/// </summary>
struct NodeAnimation {
    // 平行移動のキーフレーム列
    std::vector<KeyframeVector3> translate;
    // 回転（クォータニオン）のキーフレーム列
    std::vector<KeyframeQuaternion> rotate;
    // スケールのキーフレーム列
    std::vector<KeyframeVector3> scale;
};

/// <summary>
/// 複数ノードのアニメーションデータをまとめたクリップ
/// </summary>
struct Animation {
    // アニメーション全体の尺（秒）
    float duration;
    // ノード名をキーとしたノードアニメーションのマップ
    std::map<std::string, NodeAnimation> nodeAnimations;
};

/// <summary>
/// Vector3キーフレーム列から指定時刻の補間値を計算する
/// </summary>
/// <param name="keyframes">時刻順に並んだキーフレーム列</param>
/// <param name="time">評価時刻（秒）</param>
Vector3 CalculateValue(const std::vector<KeyframeVector3>& keyframes, float time);

/// <summary>
/// クォータニオンキーフレーム列から指定時刻の球面線形補間値を計算する
/// </summary>
/// <param name="keyframes">時刻順に並んだキーフレーム列</param>
/// <param name="time">評価時刻（秒）</param>
Quaternion CalculateValue(const std::vector<KeyframeQuaternion>& keyframes, float time);

/// <summary>
/// 任意軸と回転角からクォータニオンを生成する
/// </summary>
/// <param name="axis">正規化された回転軸</param>
/// <param name="angle">回転角（ラジアン）</param>
inline Quaternion MakeRotHelper(const Vector3& axis, float angle) {
    float sinH = std::sin(angle / 2.0f);
    float cosH = std::cos(angle / 2.0f);
    return Quaternion{ axis.x * sinH, axis.y * sinH, axis.z * sinH, cosH };
}

/// <summary>
/// X→Y→Zの順のオイラー角からクォータニオンを生成する
/// </summary>
/// <param name="x">X軸回転角（ラジアン）</param>
/// <param name="y">Y軸回転角（ラジアン）</param>
/// <param name="z">Z軸回転角（ラジアン）</param>
inline Quaternion MakeEulerQuat(float x, float y, float z) {
    return MakeRotHelper(Vector3{ 1.0f, 0.0f, 0.0f }, x) *
           MakeRotHelper(Vector3{ 0.0f, 1.0f, 0.0f }, y) *
           MakeRotHelper(Vector3{ 0.0f, 0.0f, 1.0f }, z);
}

/// <summary>
/// アニメーション再生が末尾に達したときの振る舞い
/// </summary>
enum class AnimationWrapMode {
    Loop,          // ループ再生（末尾に達したら先頭に戻って繰り返す）
    Once,          // 1回再生（末尾に達したら先頭に戻って停止）
    HoldLastFrame  // 最後のフレームで停止（末尾に達したら最終フレームの姿勢を維持）
};

/// <summary>
/// 経過時間を加算し、WrapModeに応じた次の再生時刻を計算する
/// </summary>
/// <param name="currentTime">現在の再生時刻（秒）</param>
/// <param name="duration">アニメーション全体の尺（秒）</param>
/// <param name="deltaTime">加算する経過時間（秒）</param>
/// <param name="wrapMode">末尾到達時の再生挙動</param>
/// <param name="outFinished">末尾へ到達したかを受け取る出力ポインタ（不要時はnullptr可）</param>
/// <returns>更新後の再生時刻（秒）</returns>
inline float AdvanceAnimationTime(float currentTime, float duration, float deltaTime, AnimationWrapMode wrapMode, bool* outFinished = nullptr) {
    if (outFinished) *outFinished = false;
    if (duration <= 0.0f) return 0.0f;

    float newTime = currentTime + deltaTime;
    switch (wrapMode) {
    case AnimationWrapMode::Loop:
        if (newTime >= duration) {
            newTime = std::fmod(newTime, duration);
            if (outFinished) *outFinished = true;
        }
        break;
    case AnimationWrapMode::Once:
        if (newTime >= duration) {
            newTime = 0.0f;
            if (outFinished) *outFinished = true;
        }
        break;
    case AnimationWrapMode::HoldLastFrame:
        if (newTime >= duration) {
            newTime = duration;
            if (outFinished) *outFinished = true;
        }
        break;
    }
    return newTime;
}

/// <summary>
/// アニメーションデータをJSONファイルへ保存する
/// </summary>
bool SaveAnimationToJsonFile(const Animation& animation, const std::string& filepath);

/// <summary>
/// JSONファイルからアニメーションデータを読み込む
/// </summary>
bool LoadAnimationFromJsonFile(Animation& outAnimation, const std::string& filepath);

/// <summary>
/// 時刻順にソートしたうえで、近接する重複キーフレームを除去する
/// </summary>
/// <param name="keyframes">整理対象のキーフレーム列</param>
/// <param name="epsilon">同一時刻とみなす許容誤差（秒）</param>
/// <param name="keepLast">重複時に後ろのキーを残すか（falseなら先頭を残す）</param>
template <typename KeyframeT>
inline void DeduplicateKeyframes(std::vector<KeyframeT>& keyframes, float epsilon = 0.0005f, bool keepLast = false) {
    if (keyframes.size() <= 1) return;
    std::stable_sort(keyframes.begin(), keyframes.end(), [](const KeyframeT& a, const KeyframeT& b) {
        return a.time < b.time;
    });
    std::vector<KeyframeT> uniqueKeys;
    uniqueKeys.reserve(keyframes.size());
    for (const auto& kf : keyframes) {
        if (!uniqueKeys.empty() && std::abs(kf.time - uniqueKeys.back().time) < epsilon) {
            if (keepLast) {
                uniqueKeys.back() = kf;
            }
        } else {
            uniqueKeys.push_back(kf);
        }
    }
    keyframes = std::move(uniqueKeys);
}

/// <summary>
/// アニメーション内の全ノード・全トラックに対して重複キーフレームを除去する
/// </summary>
/// <param name="animation">整理対象のアニメーション</param>
/// <param name="epsilon">同一時刻とみなす許容誤差（秒）</param>
/// <param name="keepLast">重複時に後ろのキーを残すか</param>
inline void DeduplicateAnimationKeyframes(Animation& animation, float epsilon = 0.0005f, bool keepLast = false) {
    for (auto& [nodeName, nodeAnim] : animation.nodeAnimations) {
        (void)nodeName;
        DeduplicateKeyframes(nodeAnim.translate, epsilon, keepLast);
        DeduplicateKeyframes(nodeAnim.rotate, epsilon, keepLast);
        DeduplicateKeyframes(nodeAnim.scale, epsilon, keepLast);
    }
}

/// <summary>
/// 指定時刻付近のキーフレームを更新し、存在しない場合は時刻順に挿入する
/// </summary>
/// <param name="keyframes">更新対象のキーフレーム列</param>
/// <param name="time">挿入・更新する時刻（秒）</param>
/// <param name="value">設定する値</param>
/// <param name="epsilon">既存キーと同一時刻とみなす許容誤差（秒）</param>
/// <returns>更新または挿入されたキーフレームのインデックス</returns>
template <typename KeyframeT, typename ValueT>
inline size_t UpsertKeyframe(std::vector<KeyframeT>& keyframes, float time, const ValueT& value, float epsilon = 0.005f) {
    std::optional<size_t> matchedIdx;
    for (size_t idx = 0; idx < keyframes.size(); ++idx) {
        if (std::abs(keyframes[idx].time - time) < epsilon) {
            if (!matchedIdx) {
                keyframes[idx].value = value;
                matchedIdx = idx;
            }
        }
    }
    if (matchedIdx) {
        // 同一時刻付近に重複キーが既に存在していた場合は最初の1つを残して除去
        size_t keepIdx = *matchedIdx;
        std::vector<KeyframeT> cleaned;
        cleaned.reserve(keyframes.size());
        size_t finalIdx = 0;
        for (size_t idx = 0; idx < keyframes.size(); ++idx) {
            if (idx == keepIdx || std::abs(keyframes[idx].time - time) >= epsilon) {
                if (idx == keepIdx) {
                    finalIdx = cleaned.size();
                }
                cleaned.push_back(keyframes[idx]);
            }
        }
        keyframes = std::move(cleaned);
        return finalIdx;
    }

    KeyframeT newKf{ time, value };
    auto itK = keyframes.begin();
    while (itK != keyframes.end() && itK->time < newKf.time) {
        ++itK;
    }
    auto ins = keyframes.insert(itK, newKf);
    return static_cast<size_t>(std::distance(keyframes.begin(), ins));
}
/// <summary>
/// デフォルトの壁登りアニメーションデータを生成する
/// </summary>
Animation CreateDefaultWallClimbAnimation();

/// <summary>
/// デフォルトの空中ダッシュアニメーションデータを生成する
/// </summary>
Animation CreateDefaultAirDashAnimation();

/// <summary>
/// Assimp経由でモデルファイル内の先頭アニメーションを読み込む
/// </summary>
Animation LoadAnimationFile(const std::string& directoryPath, const std::string& filename);

/// <summary>
/// Assimp経由でモデルファイル内の指定名アニメーションを読み込む（見つからない場合は先頭を使用）
/// </summary>
Animation LoadAnimationFile(const std::string& directoryPath, const std::string& filename, const std::string& animationName);

/// <summary>
/// ノード階層からジョイントを再帰的に生成して配列へ登録する
/// </summary>
/// <param name="node">変換元のノード</param>
/// <param name="parent">親ジョイントのインデックス（ルート時はstd::nullopt）</param>
/// <param name="joints">生成されたジョイントを格納する配列</param>
/// <returns>生成したジョイントのインデックス</returns>
int32_t CreateJoint(const Node& node, const std::optional<int32_t>& parent, std::vector<Joint>& joints);

/// <summary>
/// ルートノードからスケルトン階層を構築する
/// </summary>
Skeleton CreateSkeleton(const Node& rootNode);

/// <summary>
/// スケルトン内の全ジョイントのローカル行列とスケルトン空間行列を再計算する
/// </summary>
void Update(Skeleton& skeleton);

/// <summary>
/// 指定時刻のアニメーション姿勢をスケルトンの各ジョイントへ適用する
/// </summary>
/// <param name="skeleton">適用先のスケルトン</param>
/// <param name="animation">適用するアニメーション</param>
/// <param name="animationTime">評価時刻（秒）</param>
void ApplyAnimation(Skeleton& skeleton, const Animation& animation, float animationTime);

/// <summary>
/// スケルトンとモデルデータからGPUスキニング用のSkinClusterを生成する
/// </summary>
SkinCluster CreateSkinCluster(Microsoft::WRL::ComPtr<ID3D12Device> device, const Skeleton& skeleton, const ModelData& modelData);

/// <summary>
/// スケルトンの最新姿勢からSkinClusterのGPUパレット行列を更新する
/// </summary>
void Update(SkinCluster& skinCluster, const Skeleton& skeleton);
