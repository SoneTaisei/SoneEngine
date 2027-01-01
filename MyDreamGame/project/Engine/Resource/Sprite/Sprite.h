#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include "Core/Utility/Utilityfunctions.h"

// 前方宣言
class SpriteCommon;
class Renderer;


/// <summary>
/// スプライトシートアニメーションの設定情報を保持する構造体
/// </summary>
struct SpriteAnimationConfig {
    // テクスチャファイルのパス
    std::string texturePath = "";
    // 横の分割数（列数）
    int columns = 1;
    // 縦の分割数（行数）
    int rows = 1;
    // 総コマ数（0以下の場合は columns * rows で自動計算）
    int totalFrames = 0;
    // 再生速度（コマ/秒）
    float fps = 10.0f;
    // ループ再生するか
    bool isLoop = true;
    // 表示サイズ（仮想基準解像度上のpx、0以下で自動計算）
    Vector2 size = { 0.0f, 0.0f };
    // 表示位置（仮想基準解像度上の左上座標、px）
    Vector2 position = { 0.0f, 0.0f };
    // 表示色（RGBA、各要素 0.0〜1.0）
    Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
};

/// <summary>
/// 2Dスプライトの描画・座標変換・切り抜き・アニメーションを管理するクラス
/// </summary>
class Sprite {
public:
    Sprite();
    ~Sprite();

    /// <summary>
    /// スプライトを初期化し、SpriteCommonへ登録する
    /// </summary>
    /// <param name="spriteCommon">共通描画管理クラスへのポインタ（非所有）</param>
    /// <param name="textureIndex">使用するテクスチャのインデックス</param>
    void Initialize(SpriteCommon *spriteCommon, uint32_t textureIndex);

    /// <summary>
    /// エンジンのデルタタイムを使用してアニメーションを更新する
    /// </summary>
    void Update();

    /// <summary>
    /// 指定した経過時間でアニメーションを更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void Update(float deltaTime);

    /// <summary>
    /// レンダラー経由でスプライトを描画する
    /// </summary>
    void Draw();

    // --- アニメーション再生（パターンA：グリッド分割） ---

    /// <summary>
    /// グリッド分割パラメータを指定してアニメーションを開始する
    /// </summary>
    /// <param name="columns">横の分割数（列数）</param>
    /// <param name="rows">縦の分割数（行数）</param>
    /// <param name="fps">再生速度（コマ/秒）</param>
    /// <param name="isLoop">ループ再生するか</param>
    /// <param name="totalFrames">総コマ数（0以下の場合は columns * rows）</param>
    void SetAnimationGrid(int columns, int rows, float fps = 10.0f, bool isLoop = true, int totalFrames = 0);

    /// <summary>
    /// 設定構造体を指定してアニメーションを開始する
    /// </summary>
    void SetAnimation(const SpriteAnimationConfig &config);

    /// <summary>
    /// アニメーションを有効化して再生を開始する
    /// </summary>
    void PlayAnimation();

    /// <summary>
    /// アニメーションの再生を一時停止する
    /// </summary>
    void PauseAnimation();

    /// <summary>
    /// 一時停止中のアニメーションを再開する
    /// </summary>
    void ResumeAnimation();

    /// <summary>
    /// アニメーションを停止し、先頭コマに戻す
    /// </summary>
    void StopAnimation();

    /// <summary>
    /// 指定したコマ番号に表示を切り替える
    /// </summary>
    /// <param name="frameIndex">0始まりのコマ番号</param>
    void SetAnimationFrame(int frameIndex);

    // --- アニメーション設定 JSON 入出力 ---

    /// <summary>
    /// JSON設定ファイルを読み込み、スプライトとアニメーションを初期化して再生する
    /// </summary>
    /// <param name="spriteCommon">共通描画管理クラスへのポインタ（非所有）</param>
    /// <param name="jsonPath">アニメーション設定JSONファイルのパス</param>
    /// <returns>読み込みと初期化に成功した場合 true</returns>
    bool InitializeFromConfig(SpriteCommon *spriteCommon, const std::string &jsonPath);

    /// <summary>
    /// JSON設定ファイルからアニメーション設定を読み込んで適用する
    /// </summary>
    /// <param name="jsonPath">アニメーション設定JSONファイルのパス</param>
    /// <returns>読み込みに成功した場合 true</returns>
    bool LoadAnimationConfig(const std::string &jsonPath);

    /// <summary>
    /// 現在のスプライトおよびアニメーション設定をJSONファイルへ保存する
    /// </summary>
    /// <param name="jsonPath">保存先のJSONファイルパス</param>
    /// <returns>保存に成功した場合 true</returns>
    bool SaveAnimationConfig(const std::string &jsonPath) const;

    bool IsAnimationActive() const { return isAnimationActive_; }
    bool IsAnimationPlaying() const { return isAnimPlaying_; }
    int GetCurrentAnimationFrame() const { return animCurrentFrame_; }
    int GetAnimationTotalFrames() const { return animTotalFrames_; }
    const SpriteAnimationConfig &GetAnimationConfig() const { return animConfig_; }

    // --- セッター ---
    void SetPosition(const Vector2 &position) { transform_.translate = { position.x, position.y, 0.0f }; }
    void SetRotation(float rotation) { transform_.rotate.z = rotation; }
    void SetSize(const Vector2 &size) { transform_.scale = { size.x, size.y, 1.0f }; }
    void SetColor(const Vector4 &color) { if (materialData_) materialData_->color = color; }
    Vector4 GetColor() const { return materialData_ ? materialData_->color : Vector4{ 1.0f, 1.0f, 1.0f, 1.0f }; }
    const Material* GetMaterial() const { return materialData_; }

    // --- ゲッター ---
    Vector2 GetPosition() const { return { transform_.translate.x, transform_.translate.y }; }
    float GetRotation() const { return transform_.rotate.z; }
    Vector2 GetSize() const { return { transform_.scale.x, transform_.scale.y }; }
    const Vector2 &GetTexBaseSize() const { return texBaseSize_; }
    uint32_t GetTextureIndex() const { return textureIndex_; }

    /// <summary>
    /// テクスチャ上の切り抜き範囲を指定する
    /// </summary>
    /// <param name="x">切り抜き左上のX座標（px）</param>
    /// <param name="y">切り抜き左上のY座標（px）</param>
    /// <param name="w">切り抜き幅（px）</param>
    /// <param name="h">切り抜き高さ（px）</param>
    void SetTextureRect(float x, float y, float w, float h);

    /// <summary>
    /// テクスチャの切り抜き指定を解除し、全体表示に戻す
    /// </summary>
    void ResetTextureRect();

    // --- 描画用Getter（カプセル化用） ---
    SpriteCommon *GetSpriteCommon() const { return spriteCommon_; }
    bool IsCutMode() const { return isCutMode_; }
    const Vector2 &GetTexSize() const { return texSize_; }
    const Vector2 &GetTexPos() const { return texPos_; }
    Material *GetMaterialData() const { return materialData_; }
    const EulerTransform &GetTransform() const { return transform_; }
    TransformMatrix *GetMappedTransform() const { return mappedTransform_; }
    ID3D12Resource *GetMaterialResource() const { return materialResource_.Get(); }
    ID3D12Resource *GetTransformResource() const { return transformResource_.Get(); }

private:
    // 共通描画管理クラスへのポインタ（非所有、未初期化時はnullptr）
    SpriteCommon *spriteCommon_ = nullptr;

    // マテリアル用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    // マテリアルデータのマップ先ポインタ（非所有）
    Material *materialData_ = nullptr;
    // 座標変換行列用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> transformResource_;
    // 座標変換行列のマップ先ポインタ（非所有）
    TransformMatrix *mappedTransform_ = nullptr;

    // スプライトの座標変換情報（scale: px、rotate.z: rad、translate: スクリーンpx）
    EulerTransform transform_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };

    // 使用するテクスチャのインデックス
    uint32_t textureIndex_ = 0;

    // テクスチャ全体の基準サイズ（px）
    Vector2 texBaseSize_ = { 100.0f, 100.0f };
    // 切り抜き開始位置（テクスチャ座標、px）
    Vector2 texPos_ = { 0.0f, 0.0f };
    // 切り抜きサイズ（テクスチャ座標、px）
    Vector2 texSize_ = { 100.0f, 100.0f };
    // SetTextureRectによる切り抜き範囲指定が有効か
    bool isCutMode_ = false;

    // 現在のアニメーション設定
    SpriteAnimationConfig animConfig_{};
    // アニメーション機能が有効化されているか
    bool isAnimationActive_ = false;
    // アニメーションが現在再生中か
    bool isAnimPlaying_ = false;
    // 現在のコマ経過時間タイマー（秒）
    float animTimer_ = 0.0f;
    // 現在表示中のコマ番号（0始まり）
    int animCurrentFrame_ = 0;
    // アニメーションの総コマ数
    int animTotalFrames_ = 1;
};