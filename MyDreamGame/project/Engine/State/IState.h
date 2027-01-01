#pragma once

/// <summary>
/// 汎用ステートパターンの基底クラス（エンジン共通）
/// TOwner: ステートを持つオーナー型（例: Player2D, Enemy など）
/// </summary>
template <typename TOwner>
class IState {
public:
    virtual ~IState() = default;

    /// <summary>
    /// ステートへ遷移した直後に一度だけ呼ばれる開始処理
    /// </summary>
    /// <param name="owner">ステートを所有するオーナーへのポインタ（非所有）</param>
    virtual void Enter(TOwner* owner) {}

    /// <summary>
    /// 毎フレームのステート更新処理を行う
    /// </summary>
    /// <param name="owner">ステートを所有するオーナーへのポインタ（非所有）</param>
    /// <param name="deltaTime">前フレームからの経過時間（秒）</param>
    virtual void Update(TOwner* owner, float deltaTime) = 0;

    /// <summary>
    /// 他のステートへ遷移する直前に呼ばれる終了処理
    /// </summary>
    /// <param name="owner">ステートを所有するオーナーへのポインタ（非所有）</param>
    virtual void Exit(TOwner* owner) {}
};
