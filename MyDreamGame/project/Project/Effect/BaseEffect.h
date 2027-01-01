#pragma once
#include <vector>

class PrimitiveObject;

/// <summary>
/// エフェクトの基底クラス（ポリモーフィズム用）
/// </summary>
class BaseEffect {
public:
    virtual ~BaseEffect() = default;

    /// <summary>
    /// 毎フレームの更新処理を行う
    /// </summary>
    /// <param name="deltaTime">前フレームからの経過時間（秒）</param>
    virtual void Update(float deltaTime) = 0;

    /// <summary>
    /// エフェクトの描画処理を行う
    /// </summary>
    virtual void Draw() = 0;

    /// <summary>
    /// 再生中のエフェクトをリセット・消去する（リトライ時など）
    /// </summary>
    virtual void Reset() {}

    /// <summary>
    /// エディタ・ヒエラルキー表示用のプリミティブ一覧を取得する
    /// </summary>
    /// <returns>保持しているプリミティブへの非所有ポインタ配列</returns>
    virtual std::vector<PrimitiveObject*> GetPrimitives() { return {}; }
};
