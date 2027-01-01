#pragma once
#ifdef USE_IMGUI
#include <Windows.h>
#include <d3d12.h>
#include <imgui.h>
#include <memory>
#include <functional>
#include <vector>
#include <string>

// UIから操作したいクラスのヘッダーをインクルード
#include "Graphics/Camera/DebugCamera.h"
#include "Graphics/Camera/GameCamera.h"
#include "Resource/Model/ModelCommon.h"
#include "Scene/SceneFactory.h"
#include "Core/Utility/Structs.h"
#include "Editor/Replay/ReplayManager.h"
#include "Editor/Animation/AnimationEditor.h"
#include "Editor/GPUParticle/GPUParticleEditor.h"
#include "Editor/MapEditor/MapEditor.h"
#include "Editor/LightEditor/LightEditor.h"
#include "Editor/Model3DEditor/Model3DEditor.h"
#include "Editor/PostEffectEditor/PostEffectEditor.h"
#include "Editor/FadeEditor/FadeEditor.h"
#include "Editor/SpriteAnimationEditor/SpriteAnimationEditor.h"
#include "Editor/Common/ModelSelectModal.h"
#include "Editor/EditorManager/EditorCommandManager.h"

class SceneManager;
class ParticleManager;
class Object3D;
class PrimitiveObject;
class IScene;
class EditorLayoutManager;
class EditorConfigManager;
class EditorCommandManager;
class EditorHierarchy;
class EditorInspector;
class EditorMenuBar;
class EditorHierarchy;
class EditorReplayUI;
class EditorCommandManager;
class EditorConfigManager;
class EditorLayoutManager;

/// <summary>
/// ゲームエンジン統合エディターのUI・各種サブエディター・再生状態を一元管理するクラス
/// </summary>
class EditorManager {
    friend class EditorInspector;
    friend class EditorMenuBar;
    friend class EditorHierarchy;
    friend class EditorReplayUI;
    friend class EditorCommandManager;
    friend class EditorConfigManager;
    friend class EditorLayoutManager;
public:
    EditorManager();
    ~EditorManager();

    /// <summary>
    /// 指定シーンに対応する3D配置モデルデータを読み込む
    /// </summary>
    void LoadPlacedModelsForScene(IScene* scene);
public:
    /// <summary>
    /// アクティブなメイン編集モード
    /// </summary>
    enum class EditorMode {
        Normal,          // 通常（ゲームビュー / マップチップ）
        Replay,          // リプレイ編集
        Animation,       // アニメーション編集
        Light,           // ライティング編集
        ModelPlacement,  // 3Dモデル配置
        GPUParticle      // GPUパーティクル編集
    };

    EditorMode GetCurrentMode() const { return currentMode_; }
    void SetCurrentMode(EditorMode mode) { currentMode_ = mode; }

    /// <summary>
    /// 2Dマップエディターの編集ツールモード
    /// </summary>
    enum class MapEditMode {
        Normal,     // 通常配置・削除
        Select,     // 範囲選択
        Copy,       // コピー
        Paste,      // ペースト
        BucketFill  // 塗りつぶし
    };

    /// <summary>
    /// ImGuiの初期化および各サブエディター・フォントのセットアップを行う
    /// </summary>
    void Initialize(HWND hwnd, ID3D12Device *device, ID3D12CommandQueue *commandQueue);

    /// <summary>
    /// 毎フレームのImGuiフレーム開始処理を行う
    /// </summary>
    void BeginFrame();

    /// <summary>
    /// メインメニュー、ドッキング空間、各サブエディターのUIを構築・更新する
    /// </summary>
    /// <param name="modelCommon">ライティング設定用のModelCommon（非所有）</param>
    /// <param name="gameCamera">2Dゲームカメラ（非所有）</param>
    /// <param name="debugCamera">デバッグカメラ（非所有）</param>
    /// <param name="activeCamera">現在アクティブなカメラポインタへの参照（非所有）</param>
    /// <param name="isDebugCameraActive">デバッグカメラ有効フラグへの参照</param>
    /// <param name="renderTextureSrvHandle">ゲームビュー描画先レンダーターゲットのGPUハンドル</param>
    /// <param name="sceneManager">シーンマネージャ（非所有）</param>
    void UpdateUI(ModelCommon *modelCommon, GameCamera *gameCamera, DebugCamera *debugCamera, Camera **activeCamera, bool &isDebugCameraActive, D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle, SceneManager *sceneManager);

    /// <summary>
    /// 構築されたImGui描画コマンドをコマンドリストへ積む
    /// </summary>
    void Draw();

    /// <summary>
    /// 3Dモデル配置エディター用の配置オブジェクト描画を行う
    /// </summary>
    void Draw3D();

    /// <summary>
    /// ImGuiおよびD3D12バックエンドの終了・解放処理を行う
    /// </summary>
    void Finalize();

    /// <summary>
    /// EditorManagerのシングルトンインスタンスを取得する（未生成時はnullptr）
    /// </summary>
    static EditorManager* GetInstance() { return s_Instance; }

    // --- 再生状態の取得・設定 ---
    static bool IsPlaying() { return isPlaying_; }
    static void SetPlaying(bool isPlaying) { isPlaying_ = isPlaying; }
    static bool IsPaused() { return isPaused_; }
    static void SetPaused(bool isPaused) { isPaused_ = isPaused; }

    // --- マップエディターの表示切り替え・フォーカス制御 ---

    /// <summary>
    /// ゲームビューとマップチップ画面のフォーカスを切り替える
    /// </summary>
    void ToggleMapEditor();

    /// <summary>
    /// マップチップ画面を表示してフォーカスを移す
    /// </summary>
    void FocusMapEditor();

    /// <summary>
    /// ゲームビューを表示してフォーカスを移す
    /// </summary>
    void FocusGameView();

    /// <summary>
    /// プレイ中のマップ変更を一時保存データへ同期する（停止時の復元用）
    /// </summary>
    void SyncPlayMapData(class MapChip2D* mapChip);

    bool IsGameViewHovered() const { return isGameViewHovered_; }
    bool IsReplayEditorHovered() const { return isReplayEditorHovered_; }
    bool IsAnimationEditorHovered() const { return animationEditor_ ? animationEditor_->IsHovered() : false; }
    bool IsLightEditorHovered() const { return lightEditor_ ? lightEditor_->IsHovered() : false; }
    bool IsModel3DEditorHovered() const { return model3DEditor_ ? model3DEditor_->IsHovered() : false; }
    bool IsGPUParticleEditorHovered() const { return gpuParticleEditor_ ? gpuParticleEditor_->IsHovered() : false; }
    bool IsMapEditorVisible() const { return mapEditor_ ? mapEditor_->IsVisible() : false; }
    bool IsMapEditorHovered() const { return mapEditor_ ? mapEditor_->IsHovered() : false; }
    bool IsRoomDragging() const { return mapEditor_ ? mapEditor_->IsRoomDragging() : false; }
    const std::string& GetActiveMainTab() const { return activeMainTab_; }
    bool IsAnimationEditorActive() const;
    bool IsGPUParticleEditorActive() const;
    bool IsAnimationOrParticleEditorActive() const;

    static bool IsShowObjects() { return showObjects_; }
    static bool IsShowEffects() { return showEffects_; }

    bool UseDebugCamera() const { return useDebugCamera_; }
    void SetUseDebugCamera(bool use) { useDebugCamera_ = use; }
    class DebugCamera* GetDebugCamera() const { return currentDebugCamera_; }

    bool IsTakeoverCountdown() const { return takeoverCountdown_ > 0.0f; }

    AnimationEditor* GetAnimationEditor() const { return animationEditor_.get(); }
    MapEditor* GetMapEditor() const { return mapEditor_.get(); }
    void SetLightEditor(LightEditor* lightEditor) { lightEditor_ = lightEditor; }
    LightEditor* GetLightEditor() const { return lightEditor_; }
    Model3DEditor* GetModel3DEditor() const { return model3DEditor_.get(); }
    PostEffectEditor* GetPostEffectEditor() const { return postEffectEditor_.get(); }
    FadeEditor* GetFadeEditor() const { return fadeEditor_.get(); }
    SpriteAnimationEditor* GetSpriteAnimationEditor() const { return spriteAnimEditor_.get(); }
    GPUParticleEditor* GetGPUParticleEditor() const { return gpuParticleEditor_.get(); }
    void SetTakeoverCountdown(float count) { takeoverCountdown_ = count; }
    void SetLoadMapDataNextFrame(const std::string& mapData) {
        mapDataStrToLoad_ = mapData;
        loadMapDataStrNextFrame_ = true;
    }
    EditorReplayUI* GetReplayUI() const { return replayUI_.get(); }
    EditorHierarchy* GetHierarchyUI() const { return hierarchyUI_.get(); }
    EditorInspector* GetInspectorUI() const { return inspectorUI_.get(); }
    EditorMenuBar* GetMenuBarUI() const { return menuBarUI_.get(); }
    EditorLayoutManager* GetLayoutManager() const { return layoutManager_.get(); }
    EditorConfigManager* GetConfigManager() const { return configManager_.get(); }
    EditorCommandManager* GetCommandManager() const { return commandManager_.get(); }
    void SetActiveMainTab(const std::string& tab) { activeMainTab_ = tab; }
    void SetStageFilename(const char* filename) { strcpy_s(stageFilename_, sizeof(stageFilename_), filename); }

    Object3D* GetSelectedObject() const { return selectedObject_; }
    void SetSelectedObject(Object3D* obj) { selectedObject_ = obj; }

    std::shared_ptr<GameObject> GetSelectedGameObject() const { return selectedGameObject_; }
    void SetSelectedGameObject(std::shared_ptr<GameObject> obj) { selectedGameObject_ = obj; }

    ParticleManager* GetSelectedParticle() const { return selectedParticle_; }
    void SetSelectedParticle(ParticleManager* p) { selectedParticle_ = p; }

    PrimitiveObject* GetSelectedPrimitive() const { return selectedPrimitive_; }
    void SetSelectedPrimitive(PrimitiveObject* p) { selectedPrimitive_ = p; }

    bool IsPlayerSelected() const { return isPlayerSelected_; }
    void SetPlayerSelected(bool b) { isPlayerSelected_ = b; }

    ModelSelectModal* GetAnimModelSelectModal() const { return animModelSelectModal_.get(); }
    bool& GetOpenAnimModelSelectModal() { return openAnimModelSelectModal_; }

    /// <summary>
    /// ウィンドウレイアウトプリセット構造体
    /// </summary>
    struct WindowLayoutPreset {
        // プリセット名
        std::string name;
        // ImGuiのINIレイアウトデータ文字列
        std::string iniData;
        // インスペクター表示フラグ
        bool showInspector = true;
        // ヒエラルキー表示フラグ
        bool showHierarchy = true;
        // ゲームビュー表示フラグ
        bool showGameView = true;
        // ポストエフェクトウィンドウ表示フラグ
        bool showPostEffect = true;
        // マップチップ画面表示フラグ
        bool showMapEditor = true;
        // マップ設定ウィンドウ表示フラグ
        bool showMapSettings = true;
        // リプレイエディター表示フラグ
        bool showReplayEditor = true;
        // アニメーションエディター表示フラグ
        bool showAnimEditor = true;
        // ライトエディター表示フラグ
        bool showLightEditor = true;
        // スポットライトパネル表示フラグ
        bool showSpotLightPanel = true;
        // 3Dモデル配置ビュー表示フラグ
        bool showModelPlacement = true;
        // 3Dモデルパレット表示フラグ
        bool showModelPalette = true;
        // スプライトアニメーション表示フラグ
        bool showSpriteAnimation = true;
    };

    // --- レイアウトプリセットの保存・読込み・管理 ---

    /// <summary>
    /// レイアウトプリセット保存ディレクトリを走査して一覧を更新する
    /// </summary>
    void ScanLayoutPresets();

    /// <summary>
    /// 現在のウィンドウ配置をプリセットとして保存する
    /// </summary>
    void SaveLayoutPreset(const std::string& name);

    /// <summary>
    /// 指定した名前のレイアウトプリセットを適用する
    /// </summary>
    bool ApplyLayoutPreset(const std::string& name);

    /// <summary>
    /// 指定した名前のレイアウトプリセットを削除する
    /// </summary>
    bool DeleteLayoutPreset(const std::string& name);

    /// <summary>
    /// レイアウトプリセットを外部JSONファイルへエクスポートする
    /// </summary>
    bool ExportLayoutPresetToFile(const std::string& name, const std::string& filePath);

    /// <summary>
    /// 外部JSONファイルからレイアウトプリセットをインポートする
    /// </summary>
    bool ImportLayoutPresetFromFile(const std::string& filePath);

    /// <summary>
    /// 標準のドッキングレイアウトを適用する
    /// </summary>
    void ApplyDefaultLayout(ImGuiID explicitDockspaceId = 0);
    const std::vector<WindowLayoutPreset>& GetLayoutPresets() const { return layoutPresets_; }

    // --- シーン設定のJSON保存・読込み ---

    /// <summary>
    /// エディター設定と各ウィンドウ開閉状態をローカルJSONへ保存する
    /// </summary>
    void SaveSceneConfig();

    /// <summary>
    /// ローカルJSONからエディター設定と各ウィンドウ開閉状態を読み込む
    /// </summary>
    void LoadSceneConfig();

    // --- ライティング設定のJSON保存・読込み ---

    /// <summary>
    /// ライティング設定をJSONへ保存する
    /// </summary>
    void SaveLightingConfig(ModelCommon* modelCommon);

    /// <summary>
    /// ライティング設定をJSONから読み込む
    /// </summary>
    void LoadLightingConfig(ModelCommon* modelCommon);

    // 現在選択中のシーンタイプを取得・設定
    SceneType GetCurrentSceneType() const { return currentSceneType_; }
    void SetCurrentSceneType(SceneType type) { currentSceneType_ = type; }

    // 現在選択中のステージマップファイル名を取得
    const char* GetStageFilename() const { return mapEditor_ ? mapEditor_->GetStageFilename() : ""; }

    /// <summary>
    /// 読み込み中マップから物理A*詰みチェック用のスタート・ゴール座標を自動更新する
    /// </summary>
    void UpdateAStarPositionsFromMap(class MapChip2D* mapChip, class SceneManager* sceneManager = nullptr);


    /// <summary>
    /// リプレイノード（キー入力ブロック）選択状態を表す構造体
    /// </summary>
    struct SelectedReplayBlock {
        // トラックインデックス（0〜6、未選択時は-1）
        int trackIdx = -1;
        // 開始フレーム（未選択時は-1）
        int startFrame = -1;
        // 終了フレーム（排他的上限、startFrame <= f < endFrame）
        int endFrame = -1;

        /// <summary>
        /// 選択ブロックが有効な範囲を指しているか判定する
        /// </summary>
        bool IsValid() const {
            return trackIdx >= 0 && trackIdx < 7 && startFrame >= 0 && endFrame > startFrame;
        }

        /// <summary>
        /// 指定したトラック・フレーム範囲と一致するか判定する
        /// </summary>
        bool Equals(int t, int s, int e) const {
            return trackIdx == t && startFrame == s && endFrame == e;
        }

        /// <summary>
        /// 選択状態をリセットする
        /// </summary>
        void Clear() {
            trackIdx = -1;
            startFrame = -1;
            endFrame = -1;
        }
    };

    /// <summary>
    /// タイムライン上のリプレイブロックに対するドラッグ操作種別
    /// </summary>
    enum class ReplayBlockDragMode {
        None,         // 操作なし
        Move,         // ノード全体の移動
        ResizeLeft,   // 左端リサイズ（開始フレーム変更）
        ResizeRight   // 右端リサイズ（終了フレーム変更）
    };

    /// <summary>
    /// シーン再生成時のダングリングポインタ防止のため選択状態と履歴をクリアする
    /// </summary>
    void ClearSelection() {
        selectedObject_ = nullptr;
        selectedGameObject_ = nullptr;
        selectedParticle_ = nullptr;
        selectedPrimitive_ = nullptr;
        selectedReplayBlock_.Clear();
        if (animationEditor_) {
            animationEditor_->SetSelectedTargets(nullptr, nullptr, nullptr);
        }
        sceneJustReset_ = true;
        ClearHistory();
    }

    /// <summary>
    /// 値編集コマンドをUndo履歴へ積む
    /// </summary>
    template <typename T>
    void PushCommand(T *target, const T &oldVal, const T &newVal, std::function<void()> onUpdate = nullptr) {
        if (commandManager_)
            commandManager_->PushValueCommand(target, oldVal, newVal, onUpdate);
    }

    /// <summary>
    /// 汎用アクションコマンドをUndo履歴へ積む
    /// </summary>
    void PushActionCommand(std::function<void()> undo, std::function<void()> redo) {
        if (commandManager_)
            commandManager_->PushActionCommand(undo, redo);
    }

    /// <summary>
    /// コマンドオブジェクトをUndo履歴へ積む
    /// </summary>
    void PushCommand(std::shared_ptr<IEditorCommand> cmd) {
        if (commandManager_)
            commandManager_->PushCommand(cmd);
    }

    /// <summary>
    /// 直近の編集コマンドを取り消す
    /// </summary>
    void Undo();

    /// <summary>
    /// 直前に取り消した編集コマンドをやり直す
    /// </summary>
    void Redo();

    /// <summary>
    /// コマンド履歴をすべてクリアする
    /// </summary>
    void ClearHistory() {
        if (commandManager_)
            commandManager_->Clear();
    }

    /// <summary>
    /// マップチップ編集前の状態をUndo履歴用にキャプチャする
    /// </summary>
    void BeginMapHistoryCapture(class MapChip2D* mapChip) { if (mapEditor_) mapEditor_->BeginMapHistoryCapture(mapChip); }

    /// <summary>
    /// マップチップ編集後の差分をUndo履歴へ確定する
    /// </summary>
    void EndMapHistoryCapture(class MapChip2D* mapChip) { if (mapEditor_) mapEditor_->EndMapHistoryCapture(mapChip); }
    
    /// <summary>
    /// ルーム境界編集前の状態をUndo履歴用にキャプチャする
    /// </summary>
    void BeginRoomHistoryCapture(class MapChip2D* mapChip) { if (mapEditor_) mapEditor_->BeginRoomHistoryCapture(mapChip); }

    /// <summary>
    /// ルーム境界編集後の差分をUndo履歴へ確定する
    /// </summary>
    void EndRoomHistoryCapture(class MapChip2D* mapChip) { if (mapEditor_) mapEditor_->EndRoomHistoryCapture(mapChip); }

    static ImVec2 GetGameViewPos() { return gameViewPos_; }
    static ImVec2 GetGameViewSize() { return gameViewSize_; }

private:
    // ゲームビュー描画領域のスクリーン左上座標（px）
    static ImVec2 gameViewPos_;
    // ゲームビュー描画領域のサイズ（px）
    static ImVec2 gameViewSize_;

    // シーンリセット直後にマップ復元をトリガーするためのフラグ
    bool sceneJustReset_ = false;
    // 次フレームに文字列からマップデータを再読み込みする要求フラグ
    bool loadMapDataStrNextFrame_ = false;
    // プレイ停止時の復元用として一時退避したマップデータ文字列
    std::string mapDataStrToLoad_ = "";
    // プレイ停止時の復元用として一時退避したルーム境界データ
    std::vector<StageRoom> savedRoomsForPlay_;
    // 現在編集中のステージマップファイル名
    char stageFilename_[128] = "map_data.txt";

    // ゲーム再生中かどうかのフラグ
    static bool isPlaying_;
    // ゲーム再生中の一時停止フラグ
    static bool isPaused_;
    // デバッグカメラを使用するかのフラグ（false時はゲームカメラ）
    bool useDebugCamera_ = true;
    // リプレイから手動操作へ引き継ぐ際のカウントダウン残り時間（秒）
    float takeoverCountdown_ = 0.0f;

    // 選択中のObject3D（非所有、未選択時はnullptr）
    Object3D *selectedObject_ = nullptr;
    // 選択中のGameObject（未選択時はnullptr）
    std::shared_ptr<GameObject> selectedGameObject_ = nullptr;
    // 選択中のパーティクルマネージャ（非所有、未選択時はnullptr）
    ParticleManager *selectedParticle_ = nullptr;
    // 選択中のプリミティブオブジェクト（非所有、未選択時はnullptr）
    PrimitiveObject *selectedPrimitive_ = nullptr;
    // 2Dプレイヤーが選択中かどうかのフラグ
    bool isPlayerSelected_ = false;
    // リプレイのシークバー・全体設定が選択されているかのフラグ
    bool selectedReplaySeekbar_ = false;


    // ゲームビューウィンドウがマウスホバーされているかのフラグ
    bool isGameViewHovered_ = false;
    // リプレイエディターウィンドウがマウスホバーされているかのフラグ
    bool isReplayEditorHovered_ = false;

    // エディター上で選択されているシーン種別
    SceneType currentSceneType_ = SceneType::kTitle;

    // --- グローバルライティング設定状態 ---

    // アクティブなライト種別インデックス
    int activeLightType_ = 2;
    // フォグエフェクトの有効フラグ
    bool enableFog_ = false;
    // 平行光源の輝度
    float dIntensity_ = 1.0f;
    // 点光源の輝度
    float pIntensity_ = 1.0f;
    // スポットライトの輝度
    float sIntensity_ = 4.0f;
    // スポットライトの照射角度（度）
    float spotAngleDeg_ = 30.0f;
    // スポットライトのフォールオフ開始角度（度）
    float spotFalloffDeg_ = 20.0f;
    // フラットシェーディングの有効フラグ
    bool enableFlatShading_ = false;

    // 現在のエディターメイン編集モード
    EditorMode currentMode_ = EditorMode::Normal;

    // --- 各ウィンドウの表示状態フラグ ---

    // インスペクター表示フラグ
    bool showInspector_ = true;
    // ヒエラルキー表示フラグ
    bool showHierarchy_ = true;
    // ゲームビュー表示フラグ
    bool showGameView_ = true;
    // ポストエフェクトウィンドウ表示フラグ
    bool showPostEffect_ = true;
    // フェードエディター表示フラグ
    bool showFadeEditor_ = false;
    // リプレイエディター表示フラグ
    bool showReplayEditor_ = true;
    // マップチップ画面表示フラグ
    bool showMapEditor_ = true;
    // マップ設定ウィンドウ表示フラグ
    bool showMapSettings_ = true;
    // アニメーションエディター表示フラグ
    bool showAnimEditor_ = true;
    // GPUパーティクルエディター表示フラグ
    bool showGPUParticleEditor_ = true;
    // GPUパーティクルタイムライン表示フラグ
    bool showGPUParticleTimeline_ = true;
    // ライトエディター表示フラグ
    bool showLightEditor_ = true;
    // スポットライトパネル表示フラグ
    bool showSpotLightPanel_ = true;
    // 3Dモデル配置ビュー表示フラグ
    bool showModelPlacementEditor_ = true;
    // 3Dモデルパレット表示フラグ
    bool showModelPalette_ = true;
    // スプライトアニメーション表示フラグ
    bool showSpriteAnimation_ = true;
    // パラメータ調整ウィンドウ表示フラグ
    bool showParameterManager_ = false;

    // アクティブなメインタブ名（次回起動時の復元にも使用）
    std::string activeMainTab_ = "ゲームビュー";
    // プログラム側からメインタブへフォーカスを移す残りフレームカウンタ
    int focusActiveTabCountdown_ = 0;
    // スポットライトパネルへフォーカスを移す残りフレームカウンタ
    int focusSpotLightTabCountdown_ = 0;

    // --- サブエディターおよびUIコンポーネント ---

    // アニメーションエディター本体
    std::unique_ptr<AnimationEditor> animationEditor_;
    // GPUパーティクルエディター本体
    std::unique_ptr<GPUParticleEditor> gpuParticleEditor_;
    // 2Dマップチップエディター本体
    std::unique_ptr<MapEditor> mapEditor_;
    // 内部生成したLightEditorの所有ポインタ（外部設定時は未使用）
    std::unique_ptr<LightEditor> ownedLightEditor_;
    // 使用中のLightEditorへのポインタ（ownedLightEditor_または外部所有、非所有）
    LightEditor* lightEditor_ = nullptr;
    // 3Dモデル配置エディター本体
    std::unique_ptr<Model3DEditor> model3DEditor_;
    // ポストエフェクトエディター本体
    std::unique_ptr<PostEffectEditor> postEffectEditor_;
    // フェード演出エディター本体
    std::unique_ptr<FadeEditor> fadeEditor_;
    // スプライトアニメーションエディター本体
    std::unique_ptr<SpriteAnimationEditor> spriteAnimEditor_;
    // アニメーション用モデル追加モーダル
    std::unique_ptr<ModelSelectModal> animModelSelectModal_;
    // ドッキングレイアウト管理クラス
    std::unique_ptr<EditorLayoutManager> layoutManager_;
    // エディター設定のJSON保存・復元管理クラス
    std::unique_ptr<EditorConfigManager> configManager_;
    // Undo/Redoコマンド管理クラス
    std::unique_ptr<EditorCommandManager> commandManager_;
    // ヒエラルキーウィンドウ描画クラス
    std::unique_ptr<EditorHierarchy> hierarchyUI_;
    // インスペクターウィンドウ描画クラス
    std::unique_ptr<EditorInspector> inspectorUI_;
    // メニューバー・DockSpace描画クラス
    std::unique_ptr<EditorMenuBar> menuBarUI_;
    // リプレイエディターUI描画クラス
    std::unique_ptr<EditorReplayUI> replayUI_;
    // アニメーション用モデル選択モーダルを開く要求フラグ
    bool openAnimModelSelectModal_ = false;
    // アニメーションモード中でも一時的にグローバル設定を表示するフラグ
    bool forceShowGlobalSettings_ = false;

    // --- タイムライン（リプレイエディター）用パラメータ ---

    // タイムラインの横ズーム倍率（1フレームあたりのピクセル幅、px/frame）
    float timelineZoom_ = 4.0f;
    // タイムラインの横スクロールオフセット（px）
    float timelineScrollX_ = 0.0f;

    // --- リプレイノード選択・ドラッグ状態 ---

    // 現在選択中のリプレイ入力ブロック
    SelectedReplayBlock selectedReplayBlock_;
    // 実行中のブロックドラッグ操作モード
    ReplayBlockDragMode replayBlockDragMode_ = ReplayBlockDragMode::None;
    // ドラッグ開始しきい値判定用の予備操作モード
    ReplayBlockDragMode pendingBlockDragMode_ = ReplayBlockDragMode::None;
    // ドラッグ開始時のマウス座標（スクリーン座標、px）
    ImVec2 dragStartMousePos_ = ImVec2(0.0f, 0.0f);
    // ドラッグ開始時点での元ブロック範囲
    SelectedReplayBlock draggingBlockOriginal_;
    // ドラッグ開始時のマウス位置に対応するフレーム番号
    int dragStartMouseFrame_ = 0;
    // ルーラー上でのシークドラッグ中フラグ
    bool isRulerScrubbing_ = false;

    // Undo用に退避するドラッグ開始前のリプレイデータ
    ReplayData replayDragOldReplayData_;
    // Undo用に退避するドラッグ開始前の選択ブロック情報
    SelectedReplayBlock replayDragOldSelectedBlock_;

    // リプレイ保存ダイアログの対象履歴インデックス（未指定時は-1）
    int saveTargetHistoryIdx_ = -1;
    // リプレイ保存用のファイル名入力バッファ
    char saveFileNameBuf_[128] = "replay_1";

    // 物理A*詰みチェック用のスタート座標（ワールド座標 X, Y）
    float aStarStartPos_[2] = { 0.0f, 0.0f };
    // 物理A*詰みチェック用のゴール座標（ワールド座標 X, Y）
    float aStarGoalPos_[2] = { 30.0f, 0.0f };
    // 初回のマップ・A*座標初期化が完了したかどうかのフラグ
    bool isAStarPosInitialized_ = false;

    // --- レイアウトプリセット用メンバ変数 ---

    // 読み込み済みのレイアウトプリセット一覧
    std::vector<WindowLayoutPreset> layoutPresets_;
    // レイアウトプリセット保存モーダルの表示フラグ
    bool showSavePresetWindow_ = false;
    // 新規レイアウトプリセット名の入力バッファ
    char newPresetNameBuf_[128] = "";
    // プリセット操作結果の通知メッセージ文字列
    std::string presetStatusMessage_ = "";
    // 通知メッセージの残り表示時間（秒）
    float presetStatusMessageTimer_ = 0.0f;
    // 最新のデバッグカメラへのポインタ（非所有、未設定時はnullptr）
    DebugCamera* currentDebugCamera_ = nullptr;

    // 3Dオブジェクト表示のグローバル切り替えフラグ
    static bool showObjects_;
    // パーティクル・プリミティブエフェクト表示のグローバル切り替えフラグ
    static bool showEffects_;
    // シングルトンインスタンスへのポインタ（非所有）
    static EditorManager* s_Instance;

    /// <summary>
    /// プッシュ中のプレビュー専用シーン（アニメーション/GPUパーティクル）をすべてポップする
    /// </summary>
    void PopPreviewScenes(SceneManager* sceneManager);

    /// <summary>
    /// アスペクト比を維持してゲームビューのレンダーテクスチャを描画する
    /// </summary>
    void DrawGameViewportTexture(D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle);

    /// <summary>
    /// フォーカス指定カウントダウン中であれば対象メインタブへ次フレームフォーカスを要求する
    /// </summary>
    void PrepareMainTabFocus(const char* tabName);

    /// <summary>
    /// メインタブのフォーカスや出現を検知し、アクティブタブと編集モードを切り替える
    /// </summary>
    bool TryActivateMainTab(const char* tabName, EditorMode mode, bool isTriggered);

    /// <summary>
    /// メインタブウィンドウを開始し、アクティブタブ切替の判定を行う
    /// </summary>
    bool BeginMainTab(const char* tabName, bool* pOpen, EditorMode mode, ImGuiWindowFlags flags = 0);
};
#endif // USE_IMGUI