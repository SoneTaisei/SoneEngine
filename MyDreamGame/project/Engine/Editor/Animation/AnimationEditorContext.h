#pragma once
#ifdef USE_IMGUI
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include <memory>
#include <optional>
#include <cmath>
#include <algorithm>
#include "Core/Utility/Vector3.h"
#include "Core/Utility/Matrix4x4.h"
#include "Core/Utility/Quaternion.h"
#include "Core/Utility/Animation.h"
#include "Core/Utility/TransformFunctions.h"
#include "Resource/Model/ModelCommon.h"

class SceneManager;
class AnimatorComponent;
class Object3D;
class GameObject;
class PrimitiveObject;
struct Skeleton;

/// <summary>
/// ボーン階層ツリー表示用のノード情報
/// </summary>
struct AnimJointTreeNode {
    // ボーン名
    std::string name;
    // スケルトン内のジョイントインデックス（未設定時は-1）
    int32_t jointIndex = -1;
    // 親ジョイントのインデックス（ルートの場合は-1）
    int32_t parentIndex = -1;
    // 子ジョイントのインデックスリスト
    std::vector<int32_t> children;
    // 階層ツリーの深さ（ルートが0）
    int depth = 0;
};

/// <summary>
/// キーフレーム未挿入時の一時プレビューポーズ用SRT上書きデータ
/// </summary>
struct TempBoneOverride {
    // 一時上書きされた平行移動量（ローカル座標）
    std::optional<Vector3> translate;
    // 一時上書きされた回転クォータニオン（ローカル空間）
    std::optional<Quaternion> rotate;
    // 一時上書きされたスケール
    std::optional<Vector3> scale;
};

/// <summary>
/// クリップボードに保持する単一ボーンのSRTデータ
/// </summary>
struct AnimJointKeyData {
    // コピーされた平行移動量
    std::optional<Vector3> translate;
    // コピーされた回転クォータニオン
    std::optional<Quaternion> rotate;
    // コピーされたスケール
    std::optional<Vector3> scale;
};

/// <summary>
/// アニメーションエディターのキーフレームクリップボードデータ
/// </summary>
struct AnimKeyframeClipboard {
    // コピー済みデータが存在するかどうかのフラグ
    bool hasData = false;
    // 全ボーン対象のコピーかどうか（true: サマリー/全体ポーズ, false: 単一ボーン）
    bool isAllJoints = false;
    // コピー元のボーン名
    std::string sourceJointName;
    // コピー元のアニメーション時刻（秒）
    float sourceTime = 0.0f;
    // ボーン名をキーとしたSRTデータのマップ
    std::unordered_map<std::string, AnimJointKeyData> jointDataMap;
};

/// <summary>
/// アニメーションエディターのUndo/Redo用スナップショット
/// </summary>
struct AnimEditorSnapshot {
    // スナップショット時点のアニメーション全体データ
    Animation animation;
    // スナップショット時点の再生/編集時刻（秒）
    float time = 0.0f;
    // 選択中だったボーン名
    std::string selectedJointName;
    // 選択中だったキーフレームインデックス（未選択時は-1）
    int selectedKeyIndex = -1;
    // 未挿入の一時ポーズ上書き状態
    std::unordered_map<std::string, TempBoneOverride> tempOverrides;
    // 操作内容の説明文字列
    std::string description;
};

// --- 対称編集ヘルパー関数 ---

/// <summary>
/// 回転成分を含む4x4行列から正規化済みクォータニオンを抽出する
/// </summary>
inline Quaternion MatrixToQuaternion(const Matrix4x4& m) {
    float tr = m.m[0][0] + m.m[1][1] + m.m[2][2];
    Quaternion q;
    if (tr > 0.0f) {
        float s = std::sqrt(tr + 1.0f) * 2.0f;
        q.w = 0.25f * s;
        q.x = (m.m[1][2] - m.m[2][1]) / s;
        q.y = (m.m[2][0] - m.m[0][2]) / s;
        q.z = (m.m[0][1] - m.m[1][0]) / s;
    } else if ((m.m[0][0] > m.m[1][1]) && (m.m[0][0] > m.m[2][2])) {
        float s = std::sqrt(1.0f + m.m[0][0] - m.m[1][1] - m.m[2][2]) * 2.0f;
        q.w = (m.m[1][2] - m.m[2][1]) / s;
        q.x = 0.25f * s;
        q.y = (m.m[0][1] + m.m[1][0]) / s;
        q.z = (m.m[2][0] + m.m[0][2]) / s;
    } else if (m.m[1][1] > m.m[2][2]) {
        float s = std::sqrt(1.0f + m.m[1][1] - m.m[0][0] - m.m[2][2]) * 2.0f;
        q.w = (m.m[2][0] - m.m[0][2]) / s;
        q.x = (m.m[0][1] + m.m[1][0]) / s;
        q.y = 0.25f * s;
        q.z = (m.m[1][2] + m.m[2][1]) / s;
    } else {
        float s = std::sqrt(1.0f + m.m[2][2] - m.m[0][0] - m.m[1][1]) * 2.0f;
        q.w = (m.m[0][1] - m.m[1][0]) / s;
        q.x = (m.m[2][0] + m.m[0][2]) / s;
        q.y = (m.m[1][2] + m.m[2][1]) / s;
        q.z = 0.25f * s;
    }
    float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (len > 1e-6f) {
        q.x /= len; q.y /= len; q.z /= len; q.w /= len;
    }
    return q;
}

/// <summary>
/// 4x4アフィン変換行列をスケール・回転クォータニオン・平行移動へ分解する
/// </summary>
inline void DecomposeSRT(const Matrix4x4& m, Vector3& outS, Quaternion& outR, Vector3& outT) {
    outT = { m.m[3][0], m.m[3][1], m.m[3][2] };
    outS.x = std::sqrt(m.m[0][0] * m.m[0][0] + m.m[0][1] * m.m[0][1] + m.m[0][2] * m.m[0][2]);
    outS.y = std::sqrt(m.m[1][0] * m.m[1][0] + m.m[1][1] * m.m[1][1] + m.m[1][2] * m.m[1][2]);
    outS.z = std::sqrt(m.m[2][0] * m.m[2][0] + m.m[2][1] * m.m[2][1] + m.m[2][2] * m.m[2][2]);

    Matrix4x4 rotMat = m;
    if (outS.x > 1e-6f) { rotMat.m[0][0] /= outS.x; rotMat.m[0][1] /= outS.x; rotMat.m[0][2] /= outS.x; }
    if (outS.y > 1e-6f) { rotMat.m[1][0] /= outS.y; rotMat.m[1][1] /= outS.y; rotMat.m[1][2] /= outS.y; }
    if (outS.z > 1e-6f) { rotMat.m[2][0] /= outS.z; rotMat.m[2][1] /= outS.z; rotMat.m[2][2] /= outS.z; }
    rotMat.m[3][0] = rotMat.m[3][1] = rotMat.m[3][2] = 0.0f;
    rotMat.m[3][3] = 1.0f;
    outR = MatrixToQuaternion(rotMat);
}

/// <summary>
/// 指定軸で反転ミラーリングされた対称ボーンのローカルSRTを算出する
/// </summary>
/// <param name="skeleton">スケルトンデータ</param>
/// <param name="srcJointName">基準となる元のボーン名</param>
/// <param name="oppJointName">対称先のボーン名</param>
/// <param name="srcScale">元ボーンのローカルスケール</param>
/// <param name="srcRot">元ボーンのローカル回転</param>
/// <param name="srcTrans">元ボーンのローカル平行移動</param>
/// <param name="axisX">X軸ミラーを有効にするか</param>
/// <param name="axisY">Y軸ミラーを有効にするか</param>
/// <param name="axisZ">Z軸ミラーを有効にするか</param>
/// <param name="outOppScale">算出された対称ボーンのローカルスケール（出力）</param>
/// <param name="outOppRot">算出された対称ボーンのローカル回転（出力）</param>
/// <param name="outOppTrans">算出された対称ボーンのローカル平行移動（出力）</param>
/// <returns>両ボーンがスケルトン内に見つかり計算に成功した場合はtrue</returns>
inline bool ComputeBlenderSymmetrySRT(
    const Skeleton& skeleton,
    const std::string& srcJointName,
    const std::string& oppJointName,
    const Vector3& srcScale,
    const Quaternion& srcRot,
    const Vector3& srcTrans,
    bool axisX,
    bool axisY,
    bool axisZ,
    Vector3& outOppScale,
    Quaternion& outOppRot,
    Vector3& outOppTrans)
{
    auto itA = skeleton.jointMap.find(srcJointName);
    auto itB = skeleton.jointMap.find(oppJointName);
    if (itA == skeleton.jointMap.end() || itB == skeleton.jointMap.end()) return false;

    const auto& jA = skeleton.joints[itA->second];
    const auto& jB = skeleton.joints[itB->second];

    if (srcJointName == oppJointName) {
        outOppScale = srcScale;
        outOppTrans = srcTrans;
        if (axisX) outOppTrans.x = -outOppTrans.x;
        if (axisY) outOppTrans.y = -outOppTrans.y;
        if (axisZ) outOppTrans.z = -outOppTrans.z;

        outOppRot = srcRot;
        if (axisX) { outOppRot.y = -outOppRot.y; outOppRot.z = -outOppRot.z; }
        if (axisY) { outOppRot.x = -outOppRot.x; outOppRot.z = -outOppRot.z; }
        if (axisZ) { outOppRot.x = -outOppRot.x; outOppRot.y = -outOppRot.y; }
        return true;
    }

    Matrix4x4 M_S = TransformFunctions::MakeAffineMatrix(srcScale, srcRot, srcTrans);
    Matrix4x4 M_P = (jA.parent) ? skeleton.joints[*jA.parent].skeletonSpaceMatrix : TransformFunctions::MakeIdentity4x4();
    Matrix4x4 M_local = TransformFunctions::Multiply(M_S, M_P);

    Vector3 mx = { axisX ? -1.0f : 1.0f, axisY ? -1.0f : 1.0f, axisZ ? -1.0f : 1.0f };
    Matrix4x4 M_refl = TransformFunctions::MakeScaleMatrix(mx);

    Matrix4x4 M_mirrored = TransformFunctions::Multiply(TransformFunctions::Multiply(M_refl, M_local), M_refl);

    Matrix4x4 M_P_B = (jB.parent) ? skeleton.joints[*jB.parent].skeletonSpaceMatrix : TransformFunctions::MakeIdentity4x4();
    Matrix4x4 inv_M_P_B = TransformFunctions::Inverse(M_P_B);
    Matrix4x4 M_opp_local = TransformFunctions::Multiply(M_mirrored, inv_M_P_B);

    DecomposeSRT(M_opp_local, outOppScale, outOppRot, outOppTrans);
    return true;
}

/// <summary>
/// アニメーションエディターの編集状態・Undo履歴・クリップボードを管理するコンテキストクラス
/// </summary>
class AnimationEditorContext {
public:
    AnimationEditorContext();
    ~AnimationEditorContext() = default;

    /// <summary>
    /// コンテキストを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// 現在の編集時刻と一時ポーズ上書きをスケルトンへ反映しプレビューを更新する
    /// </summary>
    void UpdateAnimationPosePreview(SceneManager* sceneManager);

    /// <summary>
    /// 対象モデルのスケルトンからボーン一覧と階層ツリーを再構築する
    /// </summary>
    void RefreshAnimationJointList(SceneManager* sceneManager);

    /// <summary>
    /// 対象モデルのアニメーションディレクトリから利用可能なJSONファイル一覧を走査する
    /// </summary>
    void ScanAnimationFiles();

    // --- ターゲットオブジェクト ---

    /// <summary>
    /// 編集対象のオブジェクトを設定する（非所有ポインタは未設定時nullptr）
    /// </summary>
    void SetSelectedTargets(Object3D* obj, std::shared_ptr<GameObject> gameObj, PrimitiveObject* prim) {
        selectedObject_ = obj;
        selectedGameObject_ = gameObj;
        selectedPrimitive_ = prim;
    }
    Object3D* GetSelectedObject() const { return selectedObject_; }
    std::shared_ptr<GameObject> GetSelectedGameObject() const { return selectedGameObject_; }
    PrimitiveObject* GetSelectedPrimitive() const { return selectedPrimitive_; }

    /// <summary>
    /// 現在対象となっているAnimatorComponentを取得する（見つからない場合はnullptr）
    /// </summary>
    AnimatorComponent* GetTargetAnimator(SceneManager* sceneManager);

    // --- Undo / Redo ---

    /// <summary>
    /// 現在の編集状態をUndoスタックへ保存する
    /// </summary>
    void PushAnimUndoState(const std::string& desc = "");

    /// <summary>
    /// ドラッグ操作開始前のスナップショットを記録する
    /// </summary>
    void BeginDragSnapshot(const std::string& desc = "");

    /// <summary>
    /// Undoを実行して1つ前の状態へ戻す
    /// </summary>
    void PerformAnimUndo(SceneManager* sceneManager);

    /// <summary>
    /// Redoを実行して取り消した操作をやり直す
    /// </summary>
    void PerformAnimRedo(SceneManager* sceneManager);

    /// <summary>
    /// Undo/Redo履歴をすべてクリアする
    /// </summary>
    void ClearAnimUndoRedo();
    bool CanUndo() const { return !animUndoStack_.empty(); }
    bool CanRedo() const { return !animRedoStack_.empty(); }
    std::vector<AnimEditorSnapshot>& GetUndoStack() { return animUndoStack_; }
    std::vector<AnimEditorSnapshot>& GetRedoStack() { return animRedoStack_; }

    // --- キーフレーム挿入 ---

    /// <summary>
    /// 選択中ボーンの現在時刻におけるSRTキーフレームを挿入する
    /// </summary>
    void InsertSelectedJointSRTKey(SceneManager* sceneManager);

    /// <summary>
    /// 全ボーンの現在時刻におけるSRTキーフレームを一括挿入する
    /// </summary>
    void InsertAllJointsSRTKey(SceneManager* sceneManager);

    // --- キーフレーム コピー & ペースト ---

    /// <summary>
    /// 現在時刻のキーフレームまたはポーズをクリップボードへコピーする
    /// </summary>
    /// <param name="forceAllJoints">trueの場合、単一ボーン選択中でも全ボーンをコピーする</param>
    /// <param name="sceneManager">現在のポーズ取得用シーンマネージャ（非所有、省略時はnullptr）</param>
    void CopyKeyframe(bool forceAllJoints = false, SceneManager* sceneManager = nullptr);

    /// <summary>
    /// クリップボードのキーフレームまたはポーズを現在時刻へペーストする
    /// </summary>
    void PasteKeyframe(SceneManager* sceneManager);
    bool HasKeyframeClipboard() const { return keyframeClipboard_.hasData; }
    const AnimKeyframeClipboard& GetKeyframeClipboard() const { return keyframeClipboard_; }

    // --- ステータスメッセージ (UI通知) ---

    /// <summary>
    /// UI上に一時通知メッセージを表示する
    /// </summary>
    /// <param name="msg">表示するメッセージ</param>
    /// <param name="durationSec">表示継続時間（秒）</param>
    void SetStatusMessage(const std::string& msg, float durationSec = 2.5f) {
        statusMessage_ = msg;
        statusMessageTimer_ = durationSec;
    }
    const std::string& GetStatusMessage() const { return statusMessage_; }

    /// <summary>
    /// ステータスメッセージの残り表示時間を減算し、期限切れ時に消去する
    /// </summary>
    /// <param name="dt">経過時間（秒）</param>
    void UpdateStatusMessage(float dt) {
        if (statusMessageTimer_ > 0.0f) {
            statusMessageTimer_ -= dt;
            if (statusMessageTimer_ <= 0.0f) statusMessage_.clear();
        }
    }

    // --- 対称編集 ---

    /// <summary>
    /// 指定されたボーン名に対応する左右（または軸対称）の反対側ボーン名を検索する
    /// </summary>
    /// <param name="jointName">基準となるボーン名</param>
    /// <param name="axisX">X軸対称で検索するか</param>
    /// <param name="axisY">Y軸対称で検索するか</param>
    /// <param name="axisZ">Z軸対称で検索するか</param>
    /// <param name="skeleton">位置ベースの検索に使うスケルトン（非所有、省略時はnullptr）</param>
    /// <returns>対称ボーン名（見つからない場合は空文字列）</returns>
    std::string FindOppositeJointName(const std::string& jointName, bool axisX = true, bool axisY = false, bool axisZ = false, const Skeleton* skeleton = nullptr);

    // --- ゲッター / セッター ---
    const Animation& GetEditingAnimation() const { return editingAnimation_; }
    Animation& GetEditingAnimationMutable() { return editingAnimation_; }
    void SetEditingAnimation(const Animation& anim) { editingAnimation_ = anim; }

    float GetAnimEditorTime() const { return animEditorTime_; }
    void SetAnimEditorTime(float t) { animEditorTime_ = t; }

    bool GetAnimEditorPlaying() const { return animEditorPlaying_; }
    void SetAnimEditorPlaying(bool p) { animEditorPlaying_ = p; }

    AnimationWrapMode GetAnimEditorWrapMode() const { return animEditorWrapMode_; }
    void SetAnimEditorWrapMode(AnimationWrapMode mode) { animEditorWrapMode_ = mode; }

    bool GetAnimEditorLoop() const { return animEditorWrapMode_ == AnimationWrapMode::Loop; }
    void SetAnimEditorLoop(bool loop) { animEditorWrapMode_ = loop ? AnimationWrapMode::Loop : AnimationWrapMode::Once; }

    float GetAnimEditorFps() const { return animEditorFps_; }
    void SetAnimEditorFps(float fps) { animEditorFps_ = fps; }

    /// <summary>
    /// 指定ボーンが階層ツリー内で表示されるよう親ノードの展開フラグを有効にする
    /// </summary>
    void EnsureJointVisibleInTree(const std::string& jointName);

    const std::string& GetSelectedJointName() const { return animEditorSelectedJointName_; }
    void SetSelectedJointName(const std::string& name) {
        animEditorSelectedJointName_ = name;
        animEditorSelectedKeyIndex_ = -1;
        isSummarySelected_ = false;
        EnsureJointVisibleInTree(name);
    }

    bool GetIsSummarySelected() const { return isSummarySelected_; }
    void SetIsSummarySelected(bool s) { isSummarySelected_ = s; }

    int GetSelectedProperty() const { return animEditorSelectedProperty_; }
    void SetSelectedProperty(int prop) { animEditorSelectedProperty_ = prop; }

    int GetSelectedKeyIndex() const { return animEditorSelectedKeyIndex_; }
    void SetSelectedKeyIndex(int idx) { animEditorSelectedKeyIndex_ = idx; }

    int GetTargetAnim() const { return animEditorTargetAnim_; }
    void SetTargetAnim(int target) { animEditorTargetAnim_ = target; }

    const std::vector<std::string>& GetCurrentJointList() const { return currentJointList_; }
    const std::vector<AnimJointTreeNode>& GetAnimJointTreeNodes() const { return animJointTreeNodes_; }
    const std::vector<int32_t>& GetAnimJointRootIndices() const { return animJointRootIndices_; }
    std::unordered_map<std::string, bool>& GetAnimJointExpanded() { return animJointExpanded_; }

    std::vector<std::string>& GetAvailableAnimationFiles() { return availableAnimationFiles_; }
    std::string& GetCurrentAnimFilePath() { return currentAnimFilePath_; }
    std::string GetCurrentModelName() const;
    std::string GetModelAnimationDirectory() const;

    std::unordered_map<std::string, TempBoneOverride>& GetTempOverrides() { return animTempOverrides_; }

    bool& GetIsAnimLocked() { return isAnimLocked_; }
    bool GetIsAnimLocked() const { return isAnimLocked_; }

    bool& GetIsAnimHudMinimized() { return isAnimHudMinimized_; }
    bool GetIsAnimHudMinimized() const { return isAnimHudMinimized_; }

    bool& GetAnimSymmetryMode() { return animSymmetryMode_; }
    bool GetAnimSymmetryMode() const { return animSymmetryMode_; }

    bool& GetAnimSymmetryAxisX() { return animSymmetryAxisX_; }
    bool& GetAnimSymmetryAxisY() { return animSymmetryAxisY_; }
    bool& GetAnimSymmetryAxisZ() { return animSymmetryAxisZ_; }

    std::map<std::string, std::string>& GetCustomSymmetryMap() { return customSymmetryMap_; }

    bool& GetIsAnimScenePushed() { return isAnimationScenePushed_; }
    bool IsAnimScenePushed() const { return isAnimationScenePushed_; }
    void SetAnimScenePushed(bool pushed) { isAnimationScenePushed_ = pushed; }

    bool& GetShowAnimEditor() { return showAnimEditor_; }
    bool GetShowAnimEditor() const { return showAnimEditor_; }
    void SetShowAnimEditor(bool show) { showAnimEditor_ = show; }

    bool& GetIsHovered() { return isHovered_; }
    bool IsHovered() const { return isHovered_; }
    void SetHovered(bool h) { isHovered_ = h; }

    AnimEditorSnapshot& GetAnimDragPreSnapshot() { return animDragPreSnapshot_; }
    bool& GetHasAnimDragPreSnapshot() { return hasAnimDragPreSnapshot_; }

    int& GetGizmoMode() { return animGizmoMode_; }
    int GetGizmoMode() const { return animGizmoMode_; }
    void SetGizmoMode(int mode) { animGizmoMode_ = mode; }

    int& GetGizmoSpace() { return animGizmoSpace_; }
    int GetGizmoSpace() const { return animGizmoSpace_; }
    void SetGizmoSpace(int space) { animGizmoSpace_ = space; }

    // 新規アニメーション保存名入力バッファの最大サイズ
    static constexpr size_t kMaxAnimNameBufSize = 256;
    char* GetNewAnimSaveNameBuf() { return newAnimSaveNameBuf_; }
    size_t GetNewAnimSaveNameBufSize() const { return sizeof(newAnimSaveNameBuf_); }
    bool& GetOpenSaveAnimModal() { return openSaveAnimModal_; }
    bool& GetOpenDeleteAnimModal() { return openDeleteAnimModal_; }

    bool& GetAnimEditorInitialized() { return animEditorInitialized_; }
    bool GetAnimEditorInitialized() const { return animEditorInitialized_; }
    void SetAnimEditorInitialized(bool init) { animEditorInitialized_ = init; }

private:
    // 編集対象のObject3D（非所有、未選択時はnullptr）
    Object3D* selectedObject_ = nullptr;
    // 編集対象のGameObject（未選択時はnullptr）
    std::shared_ptr<GameObject> selectedGameObject_ = nullptr;
    // 編集対象のPrimitiveObject（非所有、未選択時はnullptr）
    PrimitiveObject* selectedPrimitive_ = nullptr;

    // ビューポートがマウスホバーされているかどうかのフラグ
    bool isHovered_ = false;
    // アニメーションエディターの表示フラグ
    bool showAnimEditor_ = true;
    // プレビュー専用シーンがSceneManagerへプッシュされているかどうかのフラグ
    bool isAnimationScenePushed_ = false;

    // 編集対象のアニメーションスロットインデックス
    int animEditorTargetAnim_ = 0;
    // 現在の編集・再生時刻（秒）
    float animEditorTime_ = 0.0f;
    // アニメーションをプレビュー再生中かどうかのフラグ
    bool animEditorPlaying_ = false;
    // アニメーション再生終了時のラップモード
    AnimationWrapMode animEditorWrapMode_ = AnimationWrapMode::Loop;
    // タイムライン表示およびフレームスナップ用の基準FPS（フレーム/秒）
    float animEditorFps_ = 60.0f;
    // 現在選択中のボーン名
    std::string animEditorSelectedJointName_ = "Hips_01";
    // 選択中のプロパティ種別インデックス
    int animEditorSelectedProperty_ = 0;
    // 選択中のキーフレームインデックス（未選択時は-1）
    int animEditorSelectedKeyIndex_ = -1;

    // 編集中アニメーションのデータ本体
    Animation editingAnimation_;
    // 初回アニメーション読み込みが完了しているかどうかのフラグ
    bool animEditorInitialized_ = false;
    // 対象モデルの全ボーン名リスト
    std::vector<std::string> currentJointList_;
    // ボーン階層ツリー表示用のノード配列
    std::vector<AnimJointTreeNode> animJointTreeNodes_;
    // ツリーのルートに位置するノードのインデックス一覧
    std::vector<int32_t> animJointRootIndices_;
    // ボーン名をキーとした階層ツリーの展開状態マップ
    std::unordered_map<std::string, bool> animJointExpanded_;
    // 対象モデルディレクトリから検出されたアニメーションファイルパス一覧
    std::vector<std::string> availableAnimationFiles_;
    // 現在開いているアニメーションJSONファイルのパス
    std::string currentAnimFilePath_ = "resources/json/shared/Player/wall_climb_animation.json";
    // モデル切り替え検出用に保持する前回のターゲットモデル名
    std::string lastTargetModelName_ = "";

    // 新規アニメーション保存モーダル用のファイル名入力バッファ
    char newAnimSaveNameBuf_[kMaxAnimNameBufSize] = "";
    // 新規保存モーダルを開く要求フラグ
    bool openSaveAnimModal_ = false;
    // 削除確認モーダルを開く要求フラグ
    bool openDeleteAnimModal_ = false;

    // キー未挿入のボーン編集を一時保持するオーバーライドマップ
    std::unordered_map<std::string, TempBoneOverride> animTempOverrides_;

    // 操作ギズモのモード（0: 移動, 1: 回転, 2: スケール）
    int animGizmoMode_ = 1;
    // 操作ギズモの座標空間（0: ローカル, 1: ワールド）
    int animGizmoSpace_ = 0;

    // 誤操作防止のためボーン選択変更をロックするフラグ
    bool isAnimLocked_ = false;
    // ビューポート内HUDを最小化表示にするかどうかのフラグ
    bool isAnimHudMinimized_ = false;

    // Undo操作用のスナップショット履歴スタック
    std::vector<AnimEditorSnapshot> animUndoStack_;
    // Redo操作用のスナップショット履歴スタック
    std::vector<AnimEditorSnapshot> animRedoStack_;
    // ドラッグ開始前に退避したUndo確定待ちスナップショット
    AnimEditorSnapshot animDragPreSnapshot_;
    // ドラッグ確定待ちのスナップショットが有効かどうかのフラグ
    bool hasAnimDragPreSnapshot_ = false;

    // 対称（ミラー）編集機能の有効フラグ
    bool animSymmetryMode_ = true;
    // 対称編集でX軸反転を行うかどうかのフラグ
    bool animSymmetryAxisX_ = true;
    // 対称編集でY軸反転を行うかどうかのフラグ
    bool animSymmetryAxisY_ = false;
    // 対称編集でZ軸反転を行うかどうかのフラグ
    bool animSymmetryAxisZ_ = false;
    // ユーザー定義の対称ボーンペア対応表（ボーン名 -> 対称ボーン名）
    std::map<std::string, std::string> customSymmetryMap_;

    // キーフレーム・ポーズのコピーデータ保持用クリップボード
    AnimKeyframeClipboard keyframeClipboard_;
    // ドープシート上のサマリー行が選択中かどうかのフラグ
    bool isSummarySelected_ = false;
    // UI通知用のステータスメッセージ文字列
    std::string statusMessage_;
    // ステータスメッセージの残り表示時間（秒）
    float statusMessageTimer_ = 0.0f;
};
#endif // USE_IMGUI
