#pragma once
#include "Effect/ParticleCommon.h"
#include "Effect/ParticleManager.h"
#include "GPUParticleData.h"
#include "ISpawnShapeStrategy.h"
#include "IBillboardStrategy.h"
#include "Resource/Model/ModelManager.h"
#include <d3d12.h>
#include <random>
#include <vector>
#include <wrl.h>

/// <summary>
/// CPU側でシミュレーションする1パーティクルの実行時状態
/// </summary>
struct GPUParticleInstance {
    // ワールド座標
    Vector3 position = {0.0f, 0.0f, 0.0f};
    // 移動速度ベクトル（ワールド単位/秒）
    Vector3 velocity = {0.0f, 0.0f, 0.0f};
    // 発生時の初期スケール
    Vector3 initialScale = {1.0f, 1.0f, 1.0f};
    // 現在のスケール
    Vector3 scale = {1.0f, 1.0f, 1.0f};
    // 現在の回転角（ラジアン）
    Vector3 rotate = {0.0f, 0.0f, 0.0f};
    // 回転角速度（ラジアン/秒）
    Vector3 rotateSpeed = {0.0f, 0.0f, 0.0f};
    // 発生時の色（RGBA 0.0〜1.0）
    Vector4 startColor = {1.0f, 1.0f, 1.0f, 1.0f};
    // 寿命終了時の色（RGBA 0.0〜1.0）
    Vector4 endColor = {1.0f, 1.0f, 1.0f, 0.0f};
    // 現在の描画色（RGBA 0.0〜1.0）
    Vector4 currentColor = {1.0f, 1.0f, 1.0f, 1.0f};
    // 設定された寿命時間（秒）
    float lifeTime = 1.0f;
    // 発生からの経過時間（秒）
    float currentTime = 0.0f;
};

/// <summary>
/// 単一エミッターのパーティクル発生・更新・GPUインスタンシング描画を管理するクラス
/// </summary>
class GPUParticleEmitter {
public:
    GPUParticleEmitter();
    ~GPUParticleEmitter();

    /// <summary>
    /// GPUバッファを割り当ててエミッターを初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    /// <param name="data">エミッター設定データ</param>
    void Initialize(ID3D12Device *device, const GPUParticleEmitterData &data);

    /// <summary>
    /// パーティクルの発生・移動・寿命を更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    /// <param name="allowEmit">新規パーティクル発生を許可するか</param>
    void Update(float deltaTime, bool allowEmit = true);

    /// <summary>
    /// 生存パーティクルをGPUへ転送してインスタンシング描画を実行する
    /// </summary>
    /// <param name="commandList">描画先コマンドリスト（非所有）</param>
    /// <param name="viewProjection">ビュー射影行列</param>
    /// <param name="cameraMatrix">ビルボード計算用のカメラワールド行列</param>
    /// <param name="particleCommon">パーティクル共通描画管理（非所有）</param>
    /// <param name="modelManager">メッシュ描画用モデル管理（非所有、スプライトのみ時はnullptr可）</param>
    void Draw(ID3D12GraphicsCommandList *commandList, const Matrix4x4 &viewProjection, const Matrix4x4 &cameraMatrix, ParticleCommon *particleCommon, ModelManager *modelManager);

    /// <summary>
    /// 生存中パーティクルと経過時間をすべてリセットする
    /// </summary>
    void Reset();

    /// <summary>
    /// ループ周回時に生存パーティクルを残したまま発生タイマーとバースト状態を巻き戻す
    /// </summary>
    void OnLoopCycle();

    /// <summary>
    /// 指定個数のパーティクルを即座にバースト発生させる
    /// </summary>
    void EmitBurst(uint32_t count);

    // --- データ設定 & 取得 ---
    GPUParticleEmitterData &GetData() { return data_; }
    const GPUParticleEmitterData &GetData() const { return data_; }

    /// <summary>
    /// エミッター設定を反映し、最大数変更時はGPUバッファを再確保する
    /// </summary>
    void SetData(const GPUParticleEmitterData &data);

    void SetIsLoop(bool isLoop) { data_.isLoop = isLoop; }
    bool IsLoop() const { return data_.isLoop; }

    /// <summary>
    /// 最大パーティクル数を変更し、必要に応じてGPUリソースを再確保する
    /// </summary>
    void SetMaxParticles(uint32_t maxCount);

    uint32_t GetActiveParticleCount() const { return numActiveParticles_; }
    float GetCurrentTime() const { return systemTime_; }

    /// <summary>
    /// 再生時刻（秒）を設定し、バースト発火済みフラグを同期する
    /// </summary>
    void SetCurrentTime(float t);

    // --- 位置設定 ---
    void SetPosition(const Vector3 &position) { position_ = position; }
    const Vector3 &GetPosition() const { return position_; }

private:
    void ReallocateGpuResources(ID3D12Device *device, uint32_t maxCount);
    void SpawnParticle(uint32_t burstIndex = 0, uint32_t burstTotal = 0);
    void TransferToGPU(const Matrix4x4 &viewProjection, const Matrix4x4 &cameraMatrix);
    Vector4 EvaluateColor(const GPUParticleInstance &p, float normalizedTime) const;
    void UpdateShapeStrategy();
    void UpdateBillboardStrategy();

private:
    // D3D12デバイス（非所有、未初期化時はnullptr）
    ID3D12Device *device_ = nullptr;
    // エミッターの設定パラメータ
    GPUParticleEmitterData data_;
    // エミッター中心のワールド座標
    Vector3 position_ = {0.0f, 0.0f, 0.0f};

    // パーティクル状態配列（最大数分を事前確保）
    std::vector<GPUParticleInstance> particles_;
    // 現在生存しているパーティクル数
    uint32_t numActiveParticles_ = 0;

    // エミッター経過時間（秒）
    float systemTime_ = 0.0f;
    // spawnRate に基づく発生間隔タイマー（秒）
    float spawnTimer_ = 0.0f;
    // Radial2D モードで順次放射する際の連番カウンタ
    uint32_t radialSpawnIndex_ = 0;
    // 各バースト設定の現周回での発火済みフラグ
    std::vector<bool> burstTriggered_;

    // GPU Instancing 用構造化バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource_;
    // インスタンシングバッファ用SRVのCPUハンドル
    D3D12_CPU_DESCRIPTOR_HANDLE instancingSrvHandleCPU_{};
    // インスタンシングバッファ用SRVのGPUハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU_{};
    // インスタンシングバッファへのマップ済み書き込みポインタ
    ParticleForGPU *mappedInstancingData_ = nullptr;
    // 現在確保済みのGPUバッファ要素数
    uint32_t allocatedCapacity_ = 0;

    // マテリアル用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    // マテリアルバッファへのマップ済みポインタ
    Material *mappedMaterial_ = nullptr;

    // パーティクル生成用の乱数エンジン
    std::mt19937 randomEngine_;

    // 発生形状の計算戦略インスタンス
    std::unique_ptr<ISpawnShapeStrategy> shapeStrategy_;
    // Strategy再生成が必要か判定するための前回形状タイプ
    GPUParticleSpawnShape cachedShape_ = GPUParticleSpawnShape::Point;

    // ビルボード行列の計算戦略インスタンス
    std::unique_ptr<IBillboardStrategy> billboardStrategy_;
    // Strategy再生成が必要か判定するための前回ビルボード種別
    GPUParticleBillboardType cachedBillboard_ = GPUParticleBillboardType::None;
};
