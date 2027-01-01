#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include "Core/Utility/Utilityfunctions.h"
#include "ParticleCommon.h"
#include "Core/Utility/BlendMode.h"
#include <list>
#include <random>

/// <summary>
/// 軸平行バウンディングボックス（ワールド空間）
/// </summary>
struct AABB {
    // 各軸の最小座標
    Vector3 min;
    // 各軸の最大座標
    Vector3 max;
};

/// <summary>
/// 指定範囲内のパーティクルに力を加える加速度フィールド
/// </summary>
struct AccelerationField {
    // 適用する加速度ベクトル（ワールド単位/秒^2）
    Vector3 acceleration;
    // 効果が及ぶ空間範囲
    AABB area;
};

/// <summary>
/// パーティクルの発生源設定
/// </summary>
struct Emitter {
    // エミッタの姿勢（発生中心座標・回転・スケール）
    EulerTransform transform;
    // 1回の発生で生成するパーティクル数
    uint32_t count;
    // 発生間隔（秒）
    float frequency;
    // 発生間隔計測用の経過タイマー（秒）
    float frequencyTime;
};

/// <summary>
/// CPU側で保持する個々のパーティクル状態
/// </summary>
struct ParticleData {
    // ワールド空間での姿勢
    EulerTransform transform;
    // 移動速度ベクトル（ワールド単位/秒）
    Vector3 velocity;
    // パーティクル色（RGBA 0.0〜1.0）
    Vector4 color;
    // 寿命時間（秒）
    float lifeTime;
    // 発生からの経過時間（秒）
    float currentTime;
};

/// <summary>
/// インスタンシング描画時にGPUの構造化バッファへ送る1パーティクル分のデータ
/// </summary>
struct ParticleForGPU {
    // ワールド・ビュー・射影合成行列
    Matrix4x4 WVP;
    // ワールド変換行列
    Matrix4x4 World;
    // 乗算カラー（RGBA 0.0〜1.0）
    Vector4 color;
};

/// <summary>
/// カスタム発生時のパラメータ範囲指定用構造体
/// </summary>
struct ParticleProperty {
    // スケール
    Vector3 scale = { 1.0f, 1.0f, 1.0f };
    // オイラー回転角（ラジアン）
    Vector3 rotate = { 0.0f, 0.0f, 0.0f };
    // 移動速度ベクトル（ワールド単位/秒）
    Vector3 velocity = { 0.0f, 0.0f, 0.0f };
    // 色（RGBA 0.0〜1.0）
    Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
    // 寿命時間（秒）
    float lifeTime = 1.0f;
};

class Renderer;

/// <summary>
/// ビルボード板ポリゴンを用いたインスタンシングパーティクルの生成・更新・描画を管理するクラス
/// </summary>
class ParticleManager {
public:
    ParticleManager() = default;
    virtual ~ParticleManager();

    /// <summary>
    /// GPUインスタンシングリソース・SRV・マテリアル・テクスチャを初期化する
    /// </summary>
    /// <param name="commandList">初期化コマンドリスト（非所有）</param>
    /// <param name="particleCommon">共通パーティクル描画管理（非所有）</param>
    /// <param name="count">確保する最大パーティクル数</param>
    /// <param name="textureFilePath">使用するテクスチャのファイルパス</param>
    /// <param name="srvIndex">SRVを作成するディスクリプタヒープ上のインデックス</param>
    /// <param name="blendMode">描画時のブレンドモード</param>
    void Initialize(ID3D12GraphicsCommandList *commandList,ParticleCommon *particleCommon, uint32_t count, const std::string &textureFilePath, int srvIndex, BlendMode blendMode = kBlendModeNormal);

    /// <summary>
    /// パーティクルの寿命と座標を毎フレーム更新する
    /// </summary>
    virtual void Update();

    /// <summary>
    /// Renderer 経由でパーティクルのインスタンシング描画を積む
    /// </summary>
    void Draw(const Matrix4x4 &viewProjection);

    /// <summary>
    /// エミッタ設定に基づいてパーティクルを発生させる
    /// </summary>
    void Emit(const Emitter &emitter);

    /// <summary>
    /// 最小〜最大プロパティ範囲でランダム補間したパーティクルを指定位置へ発生させる
    /// </summary>
    /// <param name="position">発生中心のワールド座標</param>
    /// <param name="minProp">パラメータの下限値</param>
    /// <param name="maxProp">パラメータの上限値</param>
    /// <param name="count">生成個数</param>
    void EmitCustom(const Vector3& position, const ParticleProperty& minProp, const ParticleProperty& maxProp, uint32_t count);

    void SetBlendMode(BlendMode blendMode) { blendMode_ = blendMode; }

    const std::string &GetName() const { return name_; }
    void SetName(const std::string &name) { name_ = name; }

    /// <summary>
    /// ImGui上にデバッグパラメータ調整UIを描画する
    /// </summary>
    virtual void DrawImGui();

    // --- 描画・Renderer用公開インターフェース ---
    /// <summary>
    /// 生存パーティクルの行列と色を計算し、GPUインスタンシングバッファへ転送する
    /// </summary>
    void TransferToGPU(const Matrix4x4 &viewProjection);
    ParticleCommon *GetParticleCommon() const { return particleCommon_; }
    ID3D12Resource *GetMaterialResource() const { return materialResource_.Get(); }
    D3D12_GPU_DESCRIPTOR_HANDLE GetInstancingSrvHandleGPU() const { return instancingSrvHandleGPU_; }
    uint32_t GetTextureIndex() const { return textureIndex_; }
    uint32_t GetNumActiveParticles() const { return numActiveParticles_; }

protected:
    // --- 派生クラス用ヘルパー関数 ---
    ParticleData MakeNewParticle(const Vector3 &translate);
    std::list<ParticleData> EmitInternal(const Emitter &emitter);
    ParticleData MakeNewParticle();
    bool IsCollision(const AABB &aabb, const Vector3 &point);
    // --- 派生クラス用アクセサ ---
    Emitter &GetEmitter() { return emitter_; }
    const Emitter &GetEmitter() const { return emitter_; }
    std::list<ParticleData> &GetParticles() { return particles_; }
    const std::list<ParticleData> &GetParticles() const { return particles_; }
    std::mt19937 &GetRandomEngine() { return randomEngine_; }
    const AccelerationField &GetAccelerationField() const { return accelerationField_; }

private:
    // インスタンス識別名
    std::string name_ = "ParticleSystem";
    // 現在生存しているパーティクルのリスト
    std::list<ParticleData> particles_{};
    // 共通パーティクル描画管理への参照（非所有、未初期化時はnullptr）
    ParticleCommon *particleCommon_ = nullptr;
    // GPUバッファ上に確保した最大パーティクル数
    uint32_t kParticleCount_ = 0;
    // 直近のGPU転送で有効となった生存パーティクル数
    uint32_t numActiveParticles_ = 0;
    // 描画に使用するブレンドモード
    BlendMode blendMode_ = kBlendModeNormal;
    // GPUインスタンシング用構造化バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource_{};
    // インスタンシングバッファ用SRVのGPUハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU_{};
    // インスタンシングバッファへのマップ済みポインタ
    ParticleForGPU *instancingData_ = nullptr;
    // マテリアル用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_{};
    // マテリアル定数バッファへのマップ済みポインタ
    Material *materialData_ = nullptr;
    // TextureManagerから取得したテクスチャハンドル
    uint32_t textureIndex_ = 0;
    // 加速度フィールド設定
    AccelerationField accelerationField_;
    // デフォルトのエミッタ設定
    Emitter emitter_;
    // パーティクル生成用乱数エンジン
    std::mt19937 randomEngine_;
    // カメラ方向へビルボード回転させるかのフラグ
    bool isBillboard_ = true;
};