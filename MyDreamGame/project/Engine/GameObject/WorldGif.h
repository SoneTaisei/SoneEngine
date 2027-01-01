#pragma once
#include <string>
#include <vector>
#include <memory>
#include <d3d12.h>
#include <nlohmann/json.hpp>
#include "Core/Utility/Structs.h"
#include "Core/MathConstants.h"
#include "GameObject/PrimitiveObject.h"

/// <summary>
/// ワールド配置GIF（スプライトシート板ポリゴン）の設定構造体
/// </summary>
struct WorldGifConfig {
    // オブジェクト識別名
    std::string name = "GifPlane";
    // スプライトシートテクスチャのファイルパス
    std::string texturePath = "resources/Sprite/Original/gif/test_gif.png";
    // シートの横方向分割数
    int columns = 4;
    // シートの縦方向分割数
    int rows = 4;
    // アニメーションの総フレーム数
    int totalFrames = 16;
    // 再生速度（フレーム/秒）
    float fps = 15.0f;
    // ループ再生フラグ
    bool isLoop = true;

    // ワールド座標
    Vector3 translation = { 0.0f, 0.0f, 0.0f };
    // オイラー回転角（ラジアン、2.5Dゲーム視点向けにX-Y平面へ垂直初期化）
    Vector3 rotation = { -MathConstants::kHalfPi, 0.0f, 0.0f };
    // ワールドスケール
    Vector3 scale = { 1.0f, 1.0f, 1.0f };
    // 乗算カラー（RGBA 0.0〜1.0）
    Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };

    // カメラ方向へビルボード回転させるか
    bool isBillboard = false;
    // 両面描画（カリング無効）フラグ
    bool isDoubleSided = true;
    // 全ステージ共通で表示するフラグ
    bool showInAllStages = false;
};

/// <summary>
/// 3Dワールド空間上に配置されるアニメーション付き板ポリGIFオブジェクト
/// </summary>
class WorldGifObject {
public:
    WorldGifObject();
    ~WorldGifObject() = default;

    /// <summary>
    /// 板ポリPrimitiveObjectとテクスチャを初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    /// <param name="config">GIF配置・アニメーション設定</param>
    /// <returns>初期化に成功したら true</returns>
    bool Initialize(ID3D12Device* device, const WorldGifConfig& config);

    /// <summary>
    /// アニメーション経過時間を進め、UV変換とワールド行列を更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void Update(float deltaTime);

    /// <summary>
    /// 内部の PrimitiveObject を描画する
    /// </summary>
    void Draw();

    WorldGifConfig& GetConfig() { return config_; }
    const WorldGifConfig& GetConfig() const { return config_; }

    /// <summary>
    /// 設定を差し替え、テクスチャ変更時は再読み込みしてTransform・マテリアルを更新する
    /// </summary>
    void SetConfig(const WorldGifConfig& config, ID3D12Device* device = nullptr);

    const Vector3& GetTranslation() const { return config_.translation; }
    void SetTranslation(const Vector3& translation) { config_.translation = translation; UpdateMaterialAndTransform(); }

    const Vector3& GetRotation() const { return config_.rotation; }
    void SetRotation(const Vector3& rotation) { config_.rotation = rotation; UpdateMaterialAndTransform(); }

    const Vector3& GetScale() const { return config_.scale; }
    void SetScale(const Vector3& scale) { config_.scale = scale; UpdateMaterialAndTransform(); }

    const Vector4& GetColor() const { return config_.color; }
    void SetColor(const Vector4& color) { config_.color = color; UpdateMaterialAndTransform(); }

    bool IsBillboard() const { return config_.isBillboard; }
    void SetBillboard(bool isBillboard) { config_.isBillboard = isBillboard; UpdateMaterialAndTransform(); }

    bool IsDoubleSided() const { return config_.isDoubleSided; }
    void SetDoubleSided(bool isDoubleSided) { config_.isDoubleSided = isDoubleSided; UpdateMaterialAndTransform(); }

    /// <summary>
    /// UV切り抜き位置とTransform・マテリアルを即時再計算して反映する
    /// </summary>
    void ForceUpdate() { UpdateMaterialAndTransform(); }

    /// <summary>
    /// 現在フレームのUV変換・Transform・マテリアル設定を PrimitiveObject へ適用する
    /// </summary>
    void UpdateMaterialAndTransform();

    PrimitiveObject* GetPrimitiveObject() { return primitiveObj_.get(); }
    const PrimitiveObject* GetPrimitiveObject() const { return primitiveObj_.get(); }

    void Play() { isPlaying_ = true; }
    void Pause() { isPlaying_ = false; }
    void Stop() { isPlaying_ = false; currentFrame_ = 0; animTimer_ = 0.0f; }
    bool IsPlaying() const { return isPlaying_; }

    /// <summary>
    /// 現在の設定をJSONオブジェクトへ変換する
    /// </summary>
    nlohmann::json ToJson() const;

    /// <summary>
    /// JSONオブジェクトから設定を読み込み、初期化する
    /// </summary>
    bool FromJson(const nlohmann::json& j, ID3D12Device* device);

private:
    // GIF配置・アニメーション設定
    WorldGifConfig config_;
    // 描画用の板ポリPrimitiveObject
    std::unique_ptr<PrimitiveObject> primitiveObj_;
    // 読み込み済みテクスチャのハンドル
    uint32_t textureHandle_ = 0;

    // アニメーション再生中フラグ
    bool isPlaying_ = true;
    // フレーム切り替え計測用タイマー（秒）
    float animTimer_ = 0.0f;
    // 現在表示中のフレーム番号
    int currentFrame_ = 0;
};

/// <summary>
/// ステージ別のワールドGIF配置データを管理・永続化するシングルトンクラス
/// </summary>
class StageGifManager {
public:
    static StageGifManager* GetInstance();

    /// <summary>
    /// D3D12デバイスを登録して初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// 管理中の全ワールドGIFオブジェクトを更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void Update(float deltaTime);

    /// <summary>
    /// 管理中の全ワールドGIFオブジェクトを描画する
    /// </summary>
    void Draw();

    // --- ステージごとのJSON保存・読み込み ---
    /// <summary>
    /// 指定ステージのGIF配置JSONを読み込む
    /// </summary>
    bool LoadForStage(const std::string& stagePathOrName);

    /// <summary>
    /// 指定ステージのGIF配置JSONへ保存する
    /// </summary>
    bool SaveForStage(const std::string& stagePathOrName);

    const std::string& GetCurrentStageName() const { return currentStageName_; }
    void SetCurrentStageName(const std::string& name) { currentStageName_ = name; }

    // --- オブジェクト管理 ---
    /// <summary>
    /// 新しいGIFオブジェクトを生成・初期化して登録する
    /// </summary>
    /// <returns>生成されたオブジェクトへの非所有ポインタ（失敗時はnullptr）</returns>
    WorldGifObject* AddGifObject(const WorldGifConfig& config);

    /// <summary>
    /// 指定GIFオブジェクトをリストから削除する
    /// </summary>
    void RemoveGifObject(WorldGifObject* target);

    /// <summary>
    /// 指定GIFオブジェクトの設定を少しずらして複製・追加する
    /// </summary>
    WorldGifObject* DuplicateGifObject(WorldGifObject* target);

    /// <summary>
    /// 配置中の全GIFオブジェクトを破棄する
    /// </summary>
    void Clear();

    std::vector<std::unique_ptr<WorldGifObject>>& GetObjects() { return objects_; }
    const std::vector<std::unique_ptr<WorldGifObject>>& GetObjects() const { return objects_; }

    /// <summary>
    /// ファイルパスまたはステージ名から正規化されたステージ名を解決する
    /// </summary>
    std::string ResolveStageName(const std::string& stagePathOrName) const;

    /// <summary>
    /// ステージ名に対応するGIF配置JSONファイルパスを返す
    /// </summary>
    std::string GetStageJsonPath(const std::string& stageName) const;

    /// <summary>
    /// 配置用フォルダ・マップフォルダから利用可能なステージ名一覧を走査して返す
    /// </summary>
    std::vector<std::string> ScanAvailableStages() const;

    /// <summary>
    /// 別ステージのGIF配置を現在のステージへインポートして追加する
    /// </summary>
    bool ImportFromStage(const std::string& sourceStageName);
    bool GetShowAllStages() const { return showAllStages_; }
    void SetShowAllStages(bool enable) { showAllStages_ = enable; }

private:
    StageGifManager() = default;
    ~StageGifManager() = default;
    StageGifManager(const StageGifManager&) = delete;
    StageGifManager& operator=(const StageGifManager&) = delete;

private:
    // D3D12デバイス（非所有、未初期化時はnullptr）
    ID3D12Device* device_ = nullptr;
    // 現在ロードされているワールドGIFオブジェクト一覧
    std::vector<std::unique_ptr<WorldGifObject>> objects_;
    // 現在選択中のステージ名
    std::string currentStageName_ = "tutorial";
    // ステージに関わらず全GIFを表示するフラグ
    bool showAllStages_ = false;
};
