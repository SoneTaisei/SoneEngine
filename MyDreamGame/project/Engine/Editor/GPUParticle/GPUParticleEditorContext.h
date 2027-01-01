#pragma once
#ifdef USE_IMGUI
#include <string>
#include <vector>
#include <memory>
#include "Effect/GPUParticle/GPUParticleSystem.h"

class SceneManager;

/// <summary>
/// GPUパーティクルエディタ全体で共有する編集対象システム・UI状態・Undo履歴を管理するコンテキストクラス
/// </summary>
class GPUParticleEditorContext {
public:
    GPUParticleEditorContext() = default;
    ~GPUParticleEditorContext() = default;

    /// <summary>
    /// パーティクルシステムを初期化し、アセットとシェーダー一覧をスキャンする
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有、nullptr不可）</param>
    void Initialize(ID3D12Device* device);

    GPUParticleSystem* GetSystem() { return system_.get(); }
    const GPUParticleSystem* GetSystem() const { return system_.get(); }

    int GetSelectedEmitterIndex() const { return selectedEmitterIndex_; }
    void SetSelectedEmitterIndex(int index) { selectedEmitterIndex_ = index; }

    /// <summary>
    /// 現在選択中のエミッターを取得する
    /// </summary>
    /// <returns>選択中のエミッター（未初期化または範囲外の場合はnullptr）</returns>
    GPUParticleEmitter* GetSelectedEmitter();

    // --- 再生コントロール ---
    float GetPlaybackSpeed() const { return playbackSpeed_; }
    void SetPlaybackSpeed(float speed) { playbackSpeed_ = speed; }

    // --- ビューポート表示オプション ---
    bool& GetShowFloorGrid() { return showFloorGrid_; }
    bool& GetIsDarkBackground() { return isDarkBackground_; }
    bool& GetShowShapeGizmo() { return showShapeGizmo_; }

    // --- ウィンドウ状態 ---
    bool& GetShowEditor() { return showEditor_; }
    void SetShowEditor(bool show) { showEditor_ = show; }
    bool IsHovered() const { return isHovered_; }
    void SetHovered(bool hovered) { isHovered_ = hovered; }

    bool IsParticleScenePushed() const { return isParticleScenePushed_; }
    void SetParticleScenePushed(bool pushed) { isParticleScenePushed_ = pushed; }

    // --- ファイルI/O ---
    const std::string& GetCurrentFilePath() const { return currentFilePath_; }
    void SetCurrentFilePath(const std::string& path) { currentFilePath_ = path; }

    /// <summary>
    /// 現在のパーティクルシステムをJSONファイルへ保存する
    /// </summary>
    /// <returns>保存に成功した場合はtrue</returns>
    bool SaveCurrentSystem();

    /// <summary>
    /// 指定されたJSONファイルからパーティクルシステムを読み込む
    /// </summary>
    /// <param name="filePath">読み込むJSONファイルのパス</param>
    /// <returns>読み込みに成功した場合はtrue</returns>
    bool LoadSystem(const std::string& filePath);

    /// <summary>
    /// 編集中のシステムを新規状態にリセットする
    /// </summary>
    void CreateNewSystem();

    // --- Undo / Redo ---

    /// <summary>
    /// 現在のシステム状態をUndoスタックへ保存する（最大32件、Redoスタックはクリアされる）
    /// </summary>
    /// <param name="desc">操作内容の説明文字列</param>
    void PushUndoState(const std::string& desc = "");
    bool CanUndo() const { return !undoStack_.empty(); }
    bool CanRedo() const { return !redoStack_.empty(); }

    /// <summary>
    /// 直前の操作を取り消してシステム状態を復元する
    /// </summary>
    void PerformUndo();

    /// <summary>
    /// 取り消した操作をやり直してシステム状態を復元する
    /// </summary>
    void PerformRedo();

    /// <summary>
    /// Undo/Redoの履歴スタックをすべて破棄する
    /// </summary>
    void ClearUndoRedo();

    // --- 利用可能なアセット一覧のスキャン ---

    /// <summary>
    /// resourcesディレクトリ配下のモデル・テクスチャ・パーティクルファイルを再スキャンする
    /// </summary>
    void ScanAvailableAssets();

    /// <summary>
    /// プロジェクト内のパーティクル設定JSONファイル一覧を再スキャンする
    /// </summary>
    void ScanParticleFiles();

    /// <summary>
    /// 使用可能な頂点・ピクセルシェーダーファイル一覧を再スキャンする
    /// </summary>
    void ScanAvailableShaders();
    const std::vector<std::string>& GetAvailableModels() const { return availableModels_; }
    const std::vector<std::string>& GetAvailableTextures() const { return availableTextures_; }
    const std::vector<std::string>& GetAvailableParticleFiles() const { return availableParticleFiles_; }
    const std::vector<std::string>& GetAvailableVsShaders() const { return availableVsShaders_; }
    const std::vector<std::string>& GetAvailablePsShaders() const { return availablePsShaders_; }

private:
    // パーティクルシステム再初期化に使用するD3D12デバイス（非所有、未初期化時はnullptr）
    ID3D12Device* device_ = nullptr;
    // 編集・プレビュー対象のGPUパーティクルシステム本体
    std::unique_ptr<GPUParticleSystem> system_;
    // 現在インスペクターで選択中のエミッターインデックス
    int selectedEmitterIndex_ = 0;

    // プレビュー再生速度倍率（1.0が等速）
    float playbackSpeed_ = 1.0f;
    // プレビュービューポートに床グリッドを表示するかどうか
    bool showFloorGrid_ = false;
    // プレビュー背景をダークテーマにするかどうか
    bool isDarkBackground_ = true;
    // 発生形状のワイヤーフレームギズモを表示するかどうか
    bool showShapeGizmo_ = true;

    // エディタウィンドウ全体の表示フラグ
    bool showEditor_ = true;
    // マウスカーソルがエディタウィンドウ上にあるかどうか
    bool isHovered_ = false;
    // プレビュー専用シーンがシーンスタックへプッシュ済みかどうか
    bool isParticleScenePushed_ = false;

    // 現在開いているパーティクルJSONファイルのパス
    std::string currentFilePath_ = "resources/json/shared/Particle/default_effect.json";

    // --- アセットリスト ---
    // 選択可能な3Dモデルファイルパス一覧
    std::vector<std::string> availableModels_;
    // 選択可能なテクスチャファイルパス一覧
    std::vector<std::string> availableTextures_;
    // 検出されたパーティクルJSONファイルパス一覧
    std::vector<std::string> availableParticleFiles_;
    // 選択可能な頂点シェーダーファイルパス一覧
    std::vector<std::string> availableVsShaders_;
    // 選択可能なピクセルシェーダーファイルパス一覧
    std::vector<std::string> availablePsShaders_;

    // --- Undo / Redo ---
    // 過去状態のシステムデータ履歴
    std::vector<GPUParticleSystemData> undoStack_;
    // やり直し用のシステムデータ履歴
    std::vector<GPUParticleSystemData> redoStack_;
};
#endif // USE_IMGUI
