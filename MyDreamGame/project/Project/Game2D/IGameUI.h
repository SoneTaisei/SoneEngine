#pragma once

class SpriteCommon;

/// <summary>
/// インゲームUIの共通基底クラス
/// </summary>
class IGameUI {
public:
    virtual ~IGameUI() = default;

    /// <summary>
    /// UIリソースとスプライトの初期化を行う
    /// </summary>
    /// <param name="spriteCommon">スプライト描画用の共通管理クラス（非所有、nullptrの場合は初期化しない）</param>
    virtual void Initialize(SpriteCommon *spriteCommon) = 0;

    /// <summary>
    /// 毎フレームのUI状態更新を行う
    /// </summary>
    virtual void Update() = 0;

    /// <summary>
    /// UIの描画処理を行う
    /// </summary>
    virtual void Draw() = 0;

    /// <summary>
    /// UIの状態やアニメーションを初期状態に戻す
    /// </summary>
    virtual void Reset() {};

};

