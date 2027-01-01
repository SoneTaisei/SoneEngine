#pragma once

#include "GameObject/PrimitiveObject.h"
#include "Core/Utility/Structs.h"
#include <vector>
#include <memory>

/// <summary>
/// スケルトンのボーン構造をシリンダーメッシュでデバッグ描画するクラス
/// </summary>
class SkeletonDebugRenderer {
public:
    /// <summary>
    /// 保持しているデバッグ描画用オブジェクトをクリアして初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// 指定したスケルトンの各ボーンをワールド空間に描画する
    /// </summary>
    /// <param name="skeleton">描画対象のスケルトン</param>
    /// <param name="worldMatrix">モデル本体のワールド変換行列</param>
    void Draw(const Skeleton& skeleton, const Matrix4x4& worldMatrix);

private:
    // 関節描画用の球プリミティブ配列（現在は未使用）
    std::vector<std::unique_ptr<PrimitiveObject>> jointSpheres_;
    // 親子ジョイント間を結ぶボーン表示用シリンダープリミティブ配列
    std::vector<std::unique_ptr<PrimitiveObject>> boneCylinders_;
};
