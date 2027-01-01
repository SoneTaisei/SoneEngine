#pragma once
#include "Core/Utility/Structs.h"

class DirectXCommon;
class Primitive;
class Sprite;
class Model;
class ParticleManager;
class Object3D;
class PrimitiveObject;
class MeshRendererComponent;
class PrimitiveRendererComponent;

/// <summary>
/// 各種描画対象（3Dモデル、スプライト、パーティクル、コンポーネント等）の描画コマンド発行を統括するシングルトンクラス
/// </summary>
class Renderer {
public:
    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    static Renderer* GetInstance();

    /// <summary>
    /// レンダラーを初期化する
    /// </summary>
    /// <param name="dxCommon">DirectXCommonへのポインタ（非所有）</param>
    void Initialize(DirectXCommon* dxCommon);
    
    // --- 描画フレーム管理 ---
    /// <summary>
    /// フレーム描画前処理を実行する
    /// </summary>
    void PreDraw();

    /// <summary>
    /// フレーム描画後処理を実行する
    /// </summary>
    void PostDraw();

    // --- 描画メソッド ---
    /// <summary>
    /// プリミティブ単体を描画する
    /// </summary>
    void DrawPrimitive(Primitive* primitive);

    /// <summary>
    /// 2Dスプライトを描画する
    /// </summary>
    void DrawSprite(Sprite* sprite);

    /// <summary>
    /// 3Dモデル単体を描画する
    /// </summary>
    void DrawModel(Model* model);

    /// <summary>
    /// インスタンシングパーティクルを描画する
    /// </summary>
    /// <param name="particleManager">描画対象のパーティクルマネージャー（非所有）</param>
    /// <param name="viewProjection">ビュー射影行列</param>
    void DrawParticle(ParticleManager* particleManager, const Matrix4x4& viewProjection);

    /// <summary>
    /// 3Dオブジェクト（トレイル・スキニング・アウトライン・シャドウパス対応）を描画する
    /// </summary>
    void DrawObject3D(Object3D* obj);

    /// <summary>
    /// プリミティブオブジェクト（ビルボード・階層・アウトライン・シャドウパス対応）を描画する
    /// </summary>
    void DrawPrimitiveObject(PrimitiveObject* obj);

    /// <summary>
    /// プリミティブオブジェクトの残像（ゴースト）を指定トランスフォームとマテリアルで描画する
    /// </summary>
    void DrawPrimitiveGhost(PrimitiveObject* obj, const EulerTransform& transform, const Material& material);

    /// <summary>
    /// 当フレームで描画するMeshRendererComponentを登録する（非所有、RenderComponents後にリストはクリアされる）
    /// </summary>
    void AddMeshComponent(MeshRendererComponent* comp);

    /// <summary>
    /// 当フレームで描画するPrimitiveRendererComponentを登録する（非所有、RenderComponents後にリストはクリアされる）
    /// </summary>
    void AddPrimitiveComponent(PrimitiveRendererComponent* comp);
    
    /// <summary>
    /// 登録されたすべてのメッシュ・プリミティブコンポーネントを描画し、登録リストをクリアする
    /// </summary>
    void RenderComponents();

    // --- シャドウパス制御 ---
    /// <summary>
    /// シャドウマップ生成用の深度書き込みパスを開始する
    /// </summary>
    /// <param name="lightViewProj">ライト視点のビュー射影行列</param>
    void BeginShadowPass(const Matrix4x4& lightViewProj);

    /// <summary>
    /// シャドウマップ生成パスを終了し、メインのレンダーターゲットへ復帰する
    /// </summary>
    void EndShadowPass();

    bool IsShadowPass() const { return isShadowPass_; }

private:
    // MeshRendererComponent1件分の描画処理
    void DrawMeshRendererComponent(MeshRendererComponent* comp);
    // PrimitiveRendererComponent1件分の描画処理
    void DrawPrimitiveRendererComponent(PrimitiveRendererComponent* comp);

private:
    // フレーム内で描画予定のMeshRendererComponentリスト（非所有）
    std::vector<MeshRendererComponent*> meshComponents_;
    // フレーム内で描画予定のPrimitiveRendererComponentリスト（非所有）
    std::vector<PrimitiveRendererComponent*> primitiveComponents_;

private:
    Renderer() = default;
    ~Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // DirectXCommonへの非所有ポインタ（未初期化時はnullptr）
    DirectXCommon* dxCommon_ = nullptr;
    // 現在シャドウマップ生成パス中か
    bool isShadowPass_ = false;
};
