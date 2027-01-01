#pragma once
#include <d3d12.h>
#include <memory>
#include <vector>
#include <string>
#include "GPUParticleData.h"
#include "GPUParticleEmitter.h"

/// <summary>
/// 複数のエミッターを統合し、再生・停止・ループ・JSON入出力を管理するパーティクルシステムクラス
/// </summary>
class GPUParticleSystem {
public:
    GPUParticleSystem() = default;
    ~GPUParticleSystem() = default;

    /// <summary>
    /// デフォルトエミッター構成で初期化する（停止状態で開始）
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// 指定されたシステム設定データを用いて初期化する（停止状態で開始）
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    /// <param name="data">システム設定データ</param>
    void Initialize(ID3D12Device* device, const GPUParticleSystemData& data);

    /// <summary>
    /// システム全体の再生時間と配下の各エミッターを更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void Update(float deltaTime);

    /// <summary>
    /// 配下の全エミッターを描画する（ソロモード有効時は対象のみ描画）
    /// </summary>
    void Draw(ID3D12GraphicsCommandList* commandList, const Matrix4x4& viewProjection, const Matrix4x4& cameraMatrix, ParticleCommon* particleCommon, ModelManager* modelManager);

    // --- 再生コントロール ---
    /// <summary>
    /// 再生を開始する（非ループで完了済みの場合は先頭からリスタート）
    /// </summary>
    void Play() {
        if (!systemData_.isLoop && systemData_.duration > 0.0f && systemTime_ >= systemData_.duration) {
            Restart();
        }
        isPlaying_ = true;
    }

    /// <summary>
    /// 再生を一時停止する
    /// </summary>
    void Pause() { isPlaying_ = false; }

    /// <summary>
    /// システム時刻と全エミッターの状態を先頭にリセットする
    /// </summary>
    void Restart();

    /// <summary>
    /// 全エミッターでバースト発生を即時実行する
    /// </summary>
    void TriggerBurstAll();

    /// <summary>
    /// 指定ワールド座標へ移動し、先頭から再生を開始する
    /// </summary>
    void PlayAt(const Vector3& position) {
        SetPosition(position);
        Restart();
        Play();
    }

    // --- 位置設定 ---
    /// <summary>
    /// システムおよび配下の全エミッターのワールド座標を設定する
    /// </summary>
    void SetPosition(const Vector3& position);
    const Vector3& GetPosition() const { return position_; }

    // --- 放出（エミット）制御 ---
    void SetEmitting(bool emitting) { isEmitting_ = emitting; }
    bool IsEmitting() const { return isEmitting_; }

    bool IsPlaying() const { return isPlaying_; }
    float GetCurrentTime() const { return systemTime_; }

    /// <summary>
    /// システム時刻（秒）を設定し、全エミッターの時刻を同期する
    /// </summary>
    void SetCurrentTime(float t) {
        systemTime_ = t;
        for (auto& emitter : emitters_) {
            if (emitter) emitter->SetCurrentTime(t);
        }
    }

    // --- エミッター管理 ---
    size_t GetEmitterCount() const { return emitters_.size(); }

    /// <summary>
    /// 指定インデックスのエミッターを取得する（範囲外時はnullptr）
    /// </summary>
    GPUParticleEmitter* GetEmitter(size_t index);

    /// <summary>
    /// 指定インデックスのエミッターを取得する（const版、範囲外時はnullptr）
    /// </summary>
    const GPUParticleEmitter* GetEmitter(size_t index) const;

    /// <summary>
    /// 新しいエミッターを追加して初期化する
    /// </summary>
    void AddEmitter(const GPUParticleEmitterData& emitterData);

    /// <summary>
    /// 指定インデックスのエミッターを複製して追加する
    /// </summary>
    void DuplicateEmitter(size_t index);

    /// <summary>
    /// 指定インデックスのエミッターを削除する
    /// </summary>
    void RemoveEmitter(size_t index);

    /// <summary>
    /// 指定インデックスのエミッターを配列の先頭側へ1つ移動する
    /// </summary>
    void MoveEmitterUp(size_t index);

    /// <summary>
    /// 指定インデックスのエミッターを配列の末尾側へ1つ移動する
    /// </summary>
    void MoveEmitterDown(size_t index);

    // --- システムデータ ---
    GPUParticleSystemData& GetData() { return systemData_; }
    const GPUParticleSystemData& GetData() const { return systemData_; }

    /// <summary>
    /// システム設定を差し替え、エミッターを再構築する
    /// </summary>
    void SetData(const GPUParticleSystemData& data);

    // --- ループ・再生時間制御 ---
    void SetIsLoop(bool isLoop) { systemData_.isLoop = isLoop; }
    bool IsLoop() const { return systemData_.isLoop; }
    void SetDuration(float duration) { systemData_.duration = duration; }
    float GetDuration() const { return systemData_.duration; }

    // --- JSON I/O ---
    /// <summary>
    /// 現在の設定をJSONファイルへ保存する
    /// </summary>
    bool SaveToFile(const std::string& filePath);

    /// <summary>
    /// JSONファイルから設定を読み込み、エミッターを再構築する
    /// </summary>
    bool LoadFromFile(const std::string& filePath);

    // --- 統計 ---
    /// <summary>
    /// 全エミッターの現在生存パーティクル数の合計を返す
    /// </summary>
    uint32_t GetTotalActiveParticles() const;

    /// <summary>
    /// 全エミッターの最大パーティクル数の合計を返す
    /// </summary>
    uint32_t GetTotalMaxParticles() const;

private:
    void SyncDataFromEmitters();
    void RebuildEmitters();

private:
    // D3D12デバイス（非所有、未初期化時はnullptr）
    ID3D12Device* device_ = nullptr;
    // システム全体および各エミッターの設定データ
    GPUParticleSystemData systemData_;
    // 実行中のエミッターインスタンス配列
    std::vector<std::unique_ptr<GPUParticleEmitter>> emitters_;
    // システム基準のワールド座標
    Vector3 position_ = { 0.0f, 0.0f, 0.0f };

    // 再生経過時間（秒）
    float systemTime_ = 0.0f;
    // 再生中フラグ
    bool isPlaying_ = false;
    // 新規発生許可フラグ（false時は既存パーティクルの更新のみ継続）
    bool isEmitting_ = true;
};
