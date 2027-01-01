#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <list>
#include "Core/Utility/Utilityfunctions.h"

// 前方宣言
class Sprite;
class DirectXCommon;

/// <summary>
/// 全スプライトで共有する描画パイプライン・頂点バッファ・正射影行列を管理するクラス
/// </summary>
class SpriteCommon {
public:
    /// <summary>
    /// 共通リソースとグラフィックスパイプラインを初期化する
    /// </summary>
    /// <param name="dxCommon">DirectXCommonへのポインタ（非所有）</param>
    /// <param name="windowWidth">現在の描画ターゲット幅（px）</param>
    /// <param name="windowHeight">現在の描画ターゲット高さ（px）</param>
    void Initialize(DirectXCommon *dxCommon, int windowWidth, int windowHeight);

    /// <summary>
    /// 描画ターゲット解像度の変更を反映し、正射影行列を再計算する
    /// </summary>
    /// <param name="windowWidth">新しい描画ターゲット幅（px）</param>
    /// <param name="windowHeight">新しい描画ターゲット高さ（px）</param>
    void SetResolution(int windowWidth, int windowHeight);

    /// <summary>
    /// 登録済みスプライトリストをクリアし終了処理を行う
    /// </summary>
    void Finalize();

    /// <summary>
    /// スプライト描画に必要な共通パイプラインとバッファをコマンドリストへ積む
    /// </summary>
    void PreDraw();

    /// <summary>
    /// 登録されている全スプライトを順に描画する
    /// </summary>
    void DrawAll();

    /// <summary>
    /// 描画管理リストにスプライトを登録する（Sprite::Initializeから呼ばれる）
    /// </summary>
    /// <param name="sprite">登録するスプライトへの非所有ポインタ</param>
    void AddSprite(Sprite *sprite);

    /// <summary>
    /// 描画管理リストからスプライトを除外する（Sprite::~Spriteから呼ばれる）
    /// </summary>
    /// <param name="sprite">除外するスプライトへの非所有ポインタ</param>
    void RemoveSprite(Sprite *sprite);

    void ClearAll() { sprites_.clear(); }

    // --- ゲッター・セッター ---
    ID3D12Device *GetDevice() const { return device_; }
    ID3D12GraphicsCommandList *GetCommandList() const { return commandList_; }
    const Matrix4x4 &GetProjectionMatrix() const { return projectionMatrix_; }

    const Matrix4x4 &GetViewMatrix() const { return viewMatrix_; }

    void SetViewMatrix(const Matrix4x4 &matrix) { viewMatrix_ = matrix; }

    uint32_t GetIndexCount() const { return indexCount_; }

    /// <summary>
    /// UI配置の仮想基準解像度を設定し、正射影行列を更新する（デフォルト: 1280x720）
    /// </summary>
    /// <param name="width">仮想基準解像度の幅（px）</param>
    /// <param name="height">仮想基準解像度の高さ（px）</param>
    void SetBaseResolution(float width, float height);
    float GetBaseWidth() const { return baseWidth_; }
    float GetBaseHeight() const { return baseHeight_; }

private:
    // 基準解像度と現在のウィンドウ解像度に基づいて正射影行列を更新する
    void UpdateProjectionMatrix();

    // 共通の単位矩形頂点・インデックスリソースを作成する
    void CreateCommonResources();

    // スプライト描画用のルートシグネチャとPSOを作成する
    void CreateGraphicsPipeline();

private:
    // DirectXCommonへのポインタ（非所有）
    DirectXCommon *dxCommon_ = nullptr;

    // DirectX12デバイスへのポインタ（非所有）
    ID3D12Device *device_ = nullptr;
    // 描画時に使用するコマンドリストへのポインタ（非所有、PreDrawで更新）
    ID3D12GraphicsCommandList *commandList_ = nullptr;

    // 共通の単位矩形頂点バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    // 共通の頂点バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
    // 共通のインデックスバッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    // 共通のインデックスバッファビュー
    D3D12_INDEX_BUFFER_VIEW indexBufferView_{};
    // スプライト描画用ルートシグネチャ
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    // スプライト描画用パイプラインステート
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;

    // 画面アスペクト比補正済みの正射影行列
    Matrix4x4 projectionMatrix_{};

    // UIレイアウトの仮想基準解像度の幅（px）
    float baseWidth_ = 1280.0f;
    // UIレイアウトの仮想基準解像度の高さ（px）
    float baseHeight_ = 720.0f;

    // 現在のウィンドウ・描画ターゲットの幅（px）
    int windowWidth_ = 1280;
    // 現在のウィンドウ・描画ターゲットの高さ（px）
    int windowHeight_ = 720;

    // 登録されている全スプライトのリスト（非所有）
    std::list<Sprite *> sprites_;

    // 2D描画用ビュー行列（初期値は単位行列）
    Matrix4x4 viewMatrix_ = TransformFunctions::MakeIdentity4x4();

    // 1スプライトあたりの描画インデックス数
    uint32_t indexCount_ = 6;
};

