#pragma once
#include <string>
#include <vector>
#include "Core/Utility/Structs.h"
#include "Core/Utility/Vector3.h"
#include "Core/Utility/Vector4.h"

class ModelCommon;

/// <summary>
/// エディタ上で管理する個別スポットライトの設定とアニメーション状態を保持する構造体
/// </summary>
struct SpotLightItem {
    // エディタ表示用の識別名
    std::string name = "SpotLight";
    // ライトの有効・無効フラグ
    bool enabled = true;
    // ライトの色（RGBA）
    Vector4 color = {1.0f, 1.0f, 1.0f, 1.0f};
    // ワールド座標系の光源位置
    Vector3 position = {0.0f, 2.0f, 0.0f};
    // ワールド空間での照射方向ベクトル
    Vector3 direction = {0.0f, -1.0f, 0.0f};
    // 光の強さ（輝度倍率）
    float intensity = 4.0f;
    // 光が届く最大距離（ワールド単位）
    float distance = 10.0f;
    // 距離減衰の指数
    float decay = 2.0f;
    // スポットライト外周の照射半角（度）
    float angleDeg = 30.0f;
    // 光の減衰が始まる内周の角度（度）
    float falloffDeg = 20.0f;

    // --- 危険度・当たり判定設定 ---
    // プレイヤーへの当たり判定を行うかどうか（当たると即死）
    bool isDangerous = true;

    // --- シャドウマッピング設定 ---
    // このライトでシャドウマップを生成するかどうか
    bool enableShadow = true;
    // シャドウアクネ防止用の深度バイアス
    float shadowBias = 0.0005f;
    // 影の濃さ（0.0〜1.0）
    float shadowIntensity = 1.0f;

    // --- 追従・アニメーション設定 ---
    // 追従・自動回転モードの種別
    LightFollowType followType = LightFollowType::None;
    // 追従対象からの相対オフセット（ワールド座標系）
    Vector3 followOffset = {0.0f, 0.0f, 0.0f};
    // 自動回転時の回転軸ベクトル
    Vector3 rotateAxis = {0.0f, 1.0f, 0.0f};
    // 自動回転の角速度（度/秒）
    float rotateSpeed = 45.0f;
    // 現在の自動回転累積角（度）
    float currentAnimAngle = 0.0f;
    // 自動回転の基準となる初期照射方向ベクトル
    Vector3 baseDirection = {0.0f, -1.0f, 0.0f};
};

/// <summary>
/// 平行光源・点光源・スポットライトおよびシャドウ・危険判定を編集・更新するエディタクラス
/// </summary>
class LightEditor {
public:
    LightEditor();
    ~LightEditor() = default;

    /// <summary>
    /// ライト設定ディレクトリの準備とファイルスキャン・初期設定の読み込みを行う
    /// </summary>
    /// <param name="modelCommon">ライティングバッファ反映先の共通モデル管理（非所有、nullptr可）</param>
    void Initialize(ModelCommon* modelCommon);

    /// <summary>
    /// 毎フレームのライト追従・回転アニメーションを更新し、GPU定数バッファへ同期する
    /// </summary>
    /// <param name="deltaTime">フレーム経過時間（秒）</param>
    /// <param name="modelCommon">反映先の共通モデル管理（非所有、nullptr時はバッファ更新をスキップ）</param>
    /// <param name="playerPos">プレイヤー追従時に参照するワールド座標（非所有、nullptr可）</param>
    void Update(float deltaTime, ModelCommon* modelCommon, const Vector3* playerPos = nullptr);

    /// <summary>
    /// プレイヤーの代表位置と半径が危険なスポットライトの光に当たっているか判定する
    /// </summary>
    /// <param name="playerPos">プレイヤー中心のワールド座標</param>
    /// <param name="playerRadius">サンプリングに使うプレイヤー半径（ワールド単位）</param>
    /// <returns>危険なスポットライト範囲内に含まれる場合はtrue</returns>
    bool CheckPlayerHit(const Vector3& playerPos, float playerRadius = 0.4f) const;

    /// <summary>
    /// 2D AABB矩形が危険なスポットライトの光に当たっているか判定する
    /// </summary>
    /// <param name="aabb">判定対象のワールド空間AABB</param>
    /// <returns>危険なスポットライト範囲内に含まれる場合はtrue</returns>
    bool CheckAABBHit(const AABB2D& aabb) const;

    /// <summary>
    /// シャドウマップ描画用の代表スポットライトのビュー射影行列を計算する
    /// </summary>
    /// <param name="outViewProj">計算結果の書き出し先（nullptr不可）</param>
    /// <returns>シャドウ有効なライトが存在し算出に成功した場合はtrue</returns>
    bool GetPrimaryShadowViewProjection(Matrix4x4* outViewProj) const;

#ifdef USE_IMGUI
    // --- UI描画 ---

    /// <summary>
    /// メインビューポートタブ内にライトプレビュー画面を描画する
    /// </summary>
    /// <param name="renderTextureSrvHandle">描画結果テクスチャのSRVハンドル</param>
    /// <param name="viewProjMatrix">オーバーレイ投影用のビュー射影行列（非所有、nullptr可）</param>
    /// <param name="pOpen">ウィンドウ開閉フラグへのポインタ（非所有、nullptr可）</param>
    void DrawViewport(D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle, const Matrix4x4* viewProjMatrix = nullptr, bool* pOpen = nullptr);

    /// <summary>
    /// ビューポート内部のテクスチャとオーバーレイを描画する
    /// </summary>
    void DrawViewportContent(D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle, const Matrix4x4* viewProjMatrix = nullptr);

    /// <summary>
    /// スポットライトコーン・Z=0平面の危険円・プレイヤー判定などのデバッグオーバーレイを描画する
    /// </summary>
    /// <param name="viewProjMatrix">カメラのビュー射影行列</param>
    /// <param name="viewportPos">ビューポート左上スクリーン座標（ピクセル）</param>
    /// <param name="viewportSize">ビューポート表示サイズ（ピクセル）</param>
    /// <param name="playerAABB">表示するプレイヤーのAABB（非所有、nullptr可）</param>
    void DrawOverlay(const Matrix4x4& viewProjMatrix, ImVec2 viewportPos, ImVec2 viewportSize, const AABB2D* playerAABB = nullptr);

    /// <summary>
    /// 下部パネルにスポットライト等のライティング設定パネルを描画する
    /// </summary>
    /// <param name="modelCommon">ライティング適用先の共通モデル管理（非所有、nullptr可）</param>
    /// <param name="pOpen">パネル開閉フラグへのポインタ（非所有、nullptr可）</param>
    void DrawBottomPanel(ModelCommon* modelCommon, bool* pOpen = nullptr);

    /// <summary>
    /// 平行光源・点光源・スポットライトの各種編集UIを描画する
    /// </summary>
    /// <param name="modelCommon">ライティング適用先の共通モデル管理（非所有、nullptr可）</param>
    void DrawLightEditorUI(ModelCommon* modelCommon);
#endif // USE_IMGUI

    // --- スポットライト操作 ---

    /// <summary>
    /// デフォルト設定の新しいスポットライトを末尾に追加する
    /// </summary>
    void AddSpotLight();

    /// <summary>
    /// 指定インデックスのスポットライトを削除する
    /// </summary>
    void RemoveSpotLight(int index);

    /// <summary>
    /// 指定インデックスのスポットライトを複製して追加する
    /// </summary>
    void DuplicateSpotLight(int index);

    // --- 設定の保存・読み込み・ファイル管理 ---

    /// <summary>
    /// 現在のライティング設定をJSONファイルへ保存する
    /// </summary>
    /// <param name="filePath">保存先パス（空文字時は現在のファイルパスを使用）</param>
    /// <returns>保存に成功した場合はtrue</returns>
    bool SaveToFile(const std::string& filePath = "");

    /// <summary>
    /// JSONファイルからライティング設定を読み込む
    /// </summary>
    /// <param name="filePath">読み込み元パス（空文字時は現在のファイルパスを使用）</param>
    /// <returns>読み込みに成功した場合はtrue</returns>
    bool LoadFromFile(const std::string& filePath = "");

    /// <summary>
    /// 指定したライティング設定ファイルを削除する
    /// </summary>
    /// <param name="filePath">削除対象のパス（空文字時は現在のファイルパスを使用）</param>
    /// <returns>削除に成功した場合はtrue</returns>
    bool DeleteFile(const std::string& filePath = "");

    /// <summary>
    /// ライティング設定を初期状態へリセットする
    /// </summary>
    void NewConfig();

    /// <summary>
    /// Lightingディレクトリ内のJSON設定ファイル一覧を再スキャンする
    /// </summary>
    void ScanLightFiles();

    /// <summary>
    /// ファイル名またはパスを保存先基準のフルパスへ解決する
    /// </summary>
    std::string ResolveFilePath(const std::string& fileNameOrPath) const;
    const std::string& GetCurrentFilePath() const { return currentFilePath_; }
    void SetCurrentFilePath(const std::string& path);
    std::string GetCurrentFileName() const;
    std::string GetCurrentBaseName() const;
    static std::string StripJsonExtension(const std::string& filename);
    const std::vector<std::string>& GetAvailableLightFiles() const { return availableLightFiles_; }

    const std::string& GetStatusMessage() const { return statusMessage_; }
    float GetStatusMessageTimer() const { return statusMessageTimer_; }
    void SetStatusMessage(const std::string& msg, float duration = 3.0f) {
        statusMessage_ = msg;
        statusMessageTimer_ = duration;
    }

    // --- 互換用インターフェース ---

    /// <summary>
    /// 現在のライティング設定を既定パスへ保存する（互換用）
    /// </summary>
    void SaveLightingConfig(ModelCommon* modelCommon = nullptr);

    /// <summary>
    /// 既定パスからライティング設定を読み込む（互換用）
    /// </summary>
    void LoadLightingConfig(ModelCommon* modelCommon = nullptr);

    // --- ウィンドウ表示制御 ---
    bool IsVisible() const { return isVisible_; }
    void SetVisible(bool visible) { isVisible_ = visible; }
    bool IsHovered() const { return isHovered_; }

    // --- 当たり判定デバッグ表示 ---
    bool IsShowDebugCollision() const { return showDebugCollision_; }
    void SetShowDebugCollision(bool show) { showDebugCollision_ = show; }

    // --- 環境光・グローバルライトのゲッター/セッター ---
    float GetAmbientIntensity() const { return ambientIntensity_; }
    void SetAmbientIntensity(float intensity) { ambientIntensity_ = intensity; }

    const std::vector<SpotLightItem>& GetSpotLights() const { return spotLights_; }

private:
    // エディタウィンドウの表示フラグ
    bool isVisible_ = true;
    // マウスカーソルがエディタウィンドウ上にあるかどうか
    bool isHovered_ = false;
    // 当たり判定とライトコーンのデバッグ可視化を行うかどうか
    bool showDebugCollision_ = true;
    // 現在インスペクターで選択中のスポットライトインデックス
    int selectedLightIndex_ = 0;

    // --- ファイル管理 ---
    // 現在読み書き対象としているライティングJSONパス
    std::string currentFilePath_ = "resources/json/shared/Lighting/lighting_config.json";
    // Lightingディレクトリ内で検出されたJSONファイル一覧
    std::vector<std::string> availableLightFiles_;
    // UI上の保存ファイル名入力バッファ
    char saveFileNameBuf_[128] = "lighting_config.json";
    // ファイル選択コンボボックスの現在選択インデックス（未選択時は-1）
    int selectedFileComboIdx_ = -1;
    // 操作結果通知用のステータスメッセージ
    std::string statusMessage_ = "";
    // ステータスメッセージの残り表示時間（秒）
    float statusMessageTimer_ = 0.0f;

    // 環境光の強さ（0.0fで完全な暗闇）
    float ambientIntensity_ = 1.0f;

    // --- 平行光源 & 点光源 ---
    // 平行光源の有効フラグ
    bool enableDirectional_ = true;
    // 平行光源の色（RGBA）
    Vector4 directionalColor_ = {1.0f, 1.0f, 1.0f, 1.0f};
    // 平行光源の照射方向ベクトル（ワールド空間）
    Vector3 directionalDir_ = {-0.038f, -0.962f, 0.268f};
    // 平行光源の輝度倍率
    float directionalIntensity_ = 1.0f;
    // フラットシェーディングを有効にするかどうか
    bool enableFlatShading_ = false;

    // 点光源の有効フラグ
    bool enablePoint_ = false;
    // 点光源の色（RGBA）
    Vector4 pointColor_ = {1.0f, 1.0f, 1.0f, 1.0f};
    // 点光源のワールド座標
    Vector3 pointPos_ = {0.0f, 2.0f, 0.0f};
    // 点光源の輝度倍率
    float pointIntensity_ = 1.0f;
    // 点光源の到達半径（ワールド単位）
    float pointRadius_ = 10.0f;
    // 点光源の距離減衰率
    float pointDecay_ = 1.0f;

    // 登録されているスポットライトのリスト
    std::vector<SpotLightItem> spotLights_;
};
